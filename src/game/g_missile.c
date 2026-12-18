/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software Foundation, Inc.,
51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
//
#include "g_local.h"

#define	MISSILE_PRESTEP_TIME	50

void BFG10K_ExplodeDamage( gentity_t *ent );
void G_SpawnBFGParticles( gentity_t *ent, int seed );
void DoomBFGFlashThink( gentity_t *ent );

/*
================
G_UnhideBarrel
================
*/
void G_UnhideBarrel( gentity_t *ent ) {
	ent->s.eFlags &= ~EF_NODRAW;
}

/*
================
G_ExplodeBarrelThink
================
*/
void G_ExplodeBarrelThink( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;
	vec3_t	size;
	int		splashDamage;
	int		splashRadius;

	dir[0] = dir[1] = 0;
	dir[2] = 1;

	VectorSubtract( ent->r.maxs, ent->r.mins, size );
	VectorScale( size, 0.5f, size );
	VectorAdd( ent->r.mins, size, origin );

	splashDamage = ent->splashDamage;
	splashRadius = ent->splashRadius;

	G_FreeEntity( ent );

	ent->splashDamage = splashDamage;
	ent->splashRadius = splashRadius;

	G_SetOrigin( ent, origin );

	ent->parent = ent;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->methodOfDeath = MOD_BARREL;
	ent->splashMethodOfDeath = MOD_BARREL;
	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_EXPLODE_BARREL, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	if ( ent->splashDamage ) {
		if ( G_RadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_ExplodeBarrel
================
*/
void G_ExplodeBarrel( gentity_t *ent, vec3_t point, int mod, vec3_t dir ) {
	if ( ent->health <= 0 ) {
		ent->think = G_ExplodeBarrelThink;
		ent->nextthink = level.time + 400 + rand() % 25;
		trap_LinkEntity( ent );
	}
}

/*
================
G_AddGravity
================
*/
void G_AddGravity( gentity_t *ent, float frametime ) {
	if ( ent->s.groundEntityNum <= 0 ) {
		ent->s.pos.trDelta[2] -= g_gravity.value * frametime;
	}
}

/*
================
G_TouchImpact
================
*/
void G_TouchImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;

	other = &g_entities[trace->entityNum];
	if ( ent->touch )
		ent->touch( ent, other, trace );
	if ( other->touch )
		other->touch( other, ent, NULL );
}

/*
================
G_PushEntity
================
*/
trace_t G_PushEntity( gentity_t *ent, vec3_t push ) {
	trace_t	trace;
	vec3_t	start;
	vec3_t	end;
	int		mask;
	int		passent;

	VectorCopy( ent->s.pos.trBase, start );
	VectorAdd( start, push, end );

retry:
	if ( ent->clipmask ) {
		mask = ent->clipmask;
	} else {
		mask = MASK_SOLID;
	}

	passent = ent->r.ownerNum;

	if ( ent->s.groundEntityNum > 0 ) {
		VectorCopy( start, end );
		end[2] += 1;
		trap_Trace( &trace, start, ent->r.mins, ent->r.maxs, end, passent, mask );
	} else {
		trap_Trace( &trace, start, ent->r.mins, ent->r.maxs, end, passent, mask );
		VectorCopy( trace.endpos, ent->s.pos.trBase );
	}

	trap_LinkEntity( ent );

	if ( trace.fraction != 1.0 ) {
		if ( trace.surfaceFlags & SURF_NOIMPACT ) {
			G_FreeEntity( ent );
			return trace;
		}
		G_TouchImpact( ent, &trace );

		// if the pushed entity went away and the pusher is still there
		if ( !&g_entities[trace.entityNum].inuse && ent->inuse ) {
			// move the pusher back and try again
			VectorCopy( start, ent->s.pos.trBase );
			trap_LinkEntity( ent );
			goto retry;
		}
	}

	if ( ent->inuse ) {
		G_TouchTriggers( ent );
	}

	return trace;
}

/*
================
G_RunStroggMissile
================
*/
void G_RunStroggMissile( gentity_t *ent ) {
	trace_t		trace;
	vec3_t		move;
	float		backoff;
	int			wasinwater;
	int			isinwater;
	vec3_t		point;
	vec3_t		velocity;
	float		frametime;
	int			sv_fps;
	gentity_t	*te;

	G_RunThink( ent );

	if ( level.next100Time > level.time && ent->s.eType == ET_STROGGMISSILE ) {
		return;
	}
	if ( level.next50Time > level.time && ent->s.eType == ET_SLIPGATEMISSILE ) {
		return;
	}

	sv_fps = trap_Cvar_VariableIntegerValue( "sv_fps" );

	if ( ent->s.eType == ET_STROGGMISSILE ) {
		frametime = 0.1f;
	} else {
		frametime = 0.05f;
	}

	if ( ent->flags & FL_TEAMSLAVE ) {
		return;
	}

	if ( ent->s.pos.trDelta[2] > 0 ) {
		ent->s.groundEntityNum = 0;
	}

	if ( ent->s.groundEntityNum > 0 ) {
		if ( !&g_entities[ent->s.groundEntityNum].inuse ) {
			ent->s.groundEntityNum = 0;
		}
		VectorCopy( ent->s.pos.trBase, point );
		point[2] -= 1;
		trap_Trace( &trace, ent->s.pos.trBase, ent->r.mins, ent->r.maxs, point, ent->s.number, MASK_SOLID );
		if ( trace.fraction == 1.0 ) {
			ent->s.groundEntityNum = 0;
		}
	}

	ent->s.time2 = level.time;

	if ( ent->s.pos.trType == TR_GRAVITY ) {
		G_AddGravity( ent, frametime );
	}

	VectorScale( ent->s.pos.trDelta, frametime, move );
	trace = G_PushEntity( ent, move );
	VectorCopy( ent->s.pos.trBase, ent->r.currentOrigin );

	if ( !ent->inuse ) {
		return;
	}
	if ( ent->s.groundEntityNum > 0 ) {
		return;
	}
	if ( !G_IsMissile( ent->s.eType ) ) {
		return;
	}

	if ( trace.fraction < 1 ) {
		if ( ent->s.eFlags == EF_BOUNCE_HALF ) {
			if ( ent->s.eType == ET_SLIPGATEMISSILE ) {
				te = G_TempEntity( ent->s.pos.trBase, EV_SLIPGATE_BOUNCE );
			} else {
				te = G_TempEntity( ent->s.pos.trBase, EV_GRENADE_BOUNCE );
			}
			backoff = 1.5;
		} else {
			backoff = 1;
		}

		ClipVelocity( ent->s.pos.trDelta, trace.plane.normal, velocity, backoff );
		VectorCopy( velocity, ent->s.pos.trDelta );
		VectorCopy( ent->s.pos.trBase, ent->r.currentOrigin );
		ent->s.pos.trTime = level.time;

		// stop if on ground
		if ( trace.plane.normal[2] > 0.7 ) {
			if ( velocity[2] < 60 || ent->s.eFlags != EF_BOUNCE_HALF ) {
				ent->s.groundEntityNum = trace.entityNum;
				VectorCopy( vec3_origin, ent->s.pos.trDelta );
				VectorCopy( ent->s.pos.trBase, ent->s.origin2 );
			}
		}
	}

	// check for water transition
	wasinwater = ( ent->watertype & MASK_WATER );
	ent->watertype = trap_PointContents( ent->s.origin, -1 );
	isinwater = ent->watertype & MASK_WATER;

	if ( isinwater ) {
		ent->waterlevel = 1;
	} else {
		ent->waterlevel = 0;
	}
}

/*
================
G_CrushMissile
================
*/
void G_CrushMissile( gentity_t *ent ) {
	vec3_t		dir;
	vec3_t		end;
	trace_t		tr;
	gentity_t	*te;

	dir[0] = dir[1] = 0;
	dir[2] = 1;

	VectorCopy( ent->r.currentOrigin, end );
	end[2] -= 32;
	trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, end, ent->s.number, MASK_SOLID );

	te = G_TempEntity( tr.endpos, EV_STROGG_MISSILEMISS );
	te->s.eventParm = DirToByte( dir );
	te->s.weapon = WP_ROCKET_LAUNCHER;

	G_FreeEntity( ent );
}

/*
================
G_BounceEarthMissile
================
*/
void G_BounceEarthMissile( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	G_Printf( "G_BounceEarthMissile\n" );

	// reflect the velocity on the trace plane
	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity, g_gravity.integer );
	dot = DotProduct( velocity, trace->plane.normal );
	VectorMA( velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta );

	if ( ent->s.eFlags & EF_BOUNCE_HALF ) {
		VectorScale( ent->s.pos.trDelta, 0.65, ent->s.pos.trDelta );
		// check for stop
		if ( trace->plane.normal[2] > 0.2 && VectorLength( ent->s.pos.trDelta ) < 40 ) {
			if ( strcmp( ent->classname, "grenade" ) == 0 ) {
				ent->s.groundEntityNum = trace->entityNum;
				VectorCopy( vec3_origin, ent->s.pos.trDelta );
				VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
				VectorCopy( ent->s.pos.trBase, ent->s.origin2 );
				return;
			}
		}
	}

	VectorAdd( ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin );
	VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
	ent->s.pos.trTime = level.time;
}

/*
================
G_BounceEarthRifle
================
*/
void G_BounceEarthRifle( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	if ( strcmp( ent->classname, "bouncedearthrifle" ) != 0 ) {
		G_Printf( "WRONG ENT CLASSNAME:[%s]\n", ent->classname );
	}

	// reflect the velocity on the trace plane
	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	ent->s.pos.trType = TR_GRAVITY;
	BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity, g_gravity.integer / 2 );
	dot = DotProduct( velocity, trace->plane.normal );

	VectorMA( trace->endpos, 2, trace->plane.normal, ent->r.currentOrigin );
	VectorCopy( trace->endpos, ent->s.pos.trBase );
	ent->s.pos.trTime = hitTime;
	ent->methodOfDeath = MOD_EARTH_RIFLE_RICOCHET;
	ent->damage *= 0.5;
	ent->s.eType = ET_EARTHMISSILE;

	VectorMA( velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta );

	if ( ent->s.eFlags & EF_BOUNCE_HALF ) {
		VectorScale( ent->s.pos.trDelta, 0.65, ent->s.pos.trDelta );
		// check for stop
		if ( trace->plane.normal[2] > 0.2 && VectorLength( ent->s.pos.trDelta ) < 40 ) {
			G_SetOrigin( ent, trace->endpos );
			return;
		}
	}
}

/*
================
G_BounceEarthHandGrenade
================
*/
void G_BounceEarthHandGrenade( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	vec3_t	normal;
	float	dot;
	int		hitTime;

	// reflect the velocity on the trace plane
	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity, g_gravity.integer );
	dot = DotProduct( velocity, trace->plane.normal );
	VectorScale( trace->plane.normal, 0.75, normal );
	VectorMA( velocity, -2 * dot, normal, ent->s.pos.trDelta );

	if ( trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 60 ) {
		ent->s.groundEntityNum = trace->entityNum;
		VectorCopy( vec3_origin, ent->s.pos.trDelta );
		VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
		VectorCopy( ent->s.pos.trBase, ent->s.origin2 );
		return;
	}

	VectorAdd( ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin );
	VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
	ent->s.pos.trTime = level.time;
}

/*
================
G_StickEarthFlame
================
*/
void G_StickEarthFlame( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	if ( strcmp( ent->classname, "flame" ) == 0 ) {
		vec3_t	dir;

		dir[1] = dir[0] = 0;
		dir[2] = 1;

		hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
		BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity, g_gravity.integer );
		dot = DotProduct( velocity, trace->plane.normal );

		G_SetOrigin( ent, trace->endpos );
		ent->s.pos.trTime = level.time;
	}
}

/*
================
G_EarthMissileImpact
================
*/
void G_EarthMissileImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;
	qboolean	hitClient = qfalse;
	int			quad;
	gentity_t	*te;

	other = &g_entities[trace->entityNum];

	// check for bounce
	if ( !other->takedamage &&
		( ent->s.eFlags & ( EF_BOUNCE | EF_BOUNCE_HALF | EF_BOUNCE_STICK ) ) ) {
		if ( strcmp( ent->classname, "flame" ) == 0 ) {
			G_StickEarthFlame( ent, trace );
			ent->classname = "bouncedflame";
			return;
		}
		if ( strcmp( ent->classname, "bouncedflame" ) == 0 ) {
			return;
		}
		if ( strcmp( ent->classname, "handgrenade" ) == 0 ) {
			G_BounceEarthHandGrenade( ent, trace );
			te = G_TempEntity( ent->r.currentOrigin, EV_GRENADE_BOUNCE );
			return;
		}
	}

	// is it cheaper in bandwidth to just remove this ent and create a new
	// one, rather than changing the missile into the explosion?
	if ( ent->s.weapon == WP_RAILGUN && !ent->s.generic1 ) {
		if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
			G_AddEvent( ent, EV_EARTH_MISSILEHIT, DirToByte( trace->plane.normal ) );
			ent->s.otherEntityNum = other->s.number;
		}
	} else {
		if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
			G_AddEvent( ent, EV_EARTH_MISSILEHIT, DirToByte( trace->plane.normal ) );
			ent->s.otherEntityNum = other->s.number;
		} else if ( trace->surfaceFlags & SURF_METALSTEPS ) {
			G_AddEvent( ent, EV_EARTH_MISSILEMISSMETAL, DirToByte( trace->plane.normal ) );
		} else {
			G_AddEvent( ent, EV_EARTH_MISSILEMISS, DirToByte( trace->plane.normal ) );
		}
	}

	// impact damage
	if ( other->takedamage ) {
		if ( strcmp( ent->classname, "shrapnel" ) == 0 ) {
			quad = 1;
			if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
				quad = g_quadfactor.value;
			} else {
				quad = 1;
			}
			ent->damage = 9 * quad;
		}

		// FIXME: wrong damage direction?
		if ( ent->damage ) {
			vec3_t	velocity;

			if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
				hitClient = qtrue;
			}
			BG_EvaluateTrajectoryDelta( &ent->s.pos, level.time, velocity, g_gravity.integer );
			if ( VectorLength( velocity ) == 0 ) {
				velocity[2] = 1;	// stepped on a grenade
			}

			if ( ent->s.weapon == WP_RAILGUN && !ent->parent->isShooter &&
				( !strcmp( ent->classname, "bouncedearthrifle" ) || !strcmp( ent->classname, "earthrifle" ) ) ) {
				if ( hitClient ) {
					ent->parent->client->accurateCount++;
				}
				if ( other == ent->parent ) {
					ent->parent->client->accurateCount = 0;
				}
				if ( ent->parent->client->accurateCount >= 2 ) {
					ent->parent->client->accurateCount -= 2;
					ent->parent->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
					ent->parent->client->ps.eFlags &= ~( EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
					ent->parent->client->ps.eFlags |= EF_AWARD_IMPRESSIVE;
					ent->parent->client->rewardTime = level.time + REWARD_SPRITE_TIME;
				}
			}

			G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity,
				ent->s.origin, ent->damage, 0, ent->methodOfDeath );
		}
	} else {
		if ( ent->s.weapon == WP_RAILGUN && !ent->parent->isShooter && !hitClient &&
			!strcmp( ent->classname, "bouncedearthrifle" ) ) {
			ent->parent->client->accurateCount = 0;
		}
		if ( !other->takedamage && ent->s.weapon == WP_RAILGUN && !ent->s.generic1 ) {
			vec3_t	dir;

			VectorCopy( ent->s.pos.trDelta, dir );
			VectorNormalize( dir );
			if ( ent->damage > 0 ) {
				gentity_t	*tent;
				float		speed;

				tent = G_TempEntity( trace->endpos, EV_EARTH_BULLET_HIT_WALL );
				tent->s.eventParm = DirToByte( trace->plane.normal );
				tent->s.otherEntityNum = ent->s.number;
				tent->s.weapon = ent->s.weapon;
				tent->s.clientNum = ent->s.clientNum;
				tent->s.powerups = ent->s.powerups;
				tent->s.pos.trType = TR_GRAVITY;
				VectorCopy( trace->endpos, tent->s.origin );

				if ( level.time - ent->s.pos.trTime < 100 ) {
					VectorCopy( ent->s.pos.trBase, tent->s.origin2 );
				} else {
					BG_EvaluateTrajectory( &ent->s.pos, level.time - 100, tent->s.origin2, g_gravity.integer );
				}

				ent->classname = "bouncedearthrifle";
				G_BounceEarthRifle( ent, trace );

				speed = VectorNormalize( ent->s.pos.trDelta );
				speed /= 4;
				ent->s.generic1 = 1;

				ent->s.pos.trDelta[0] *= ( speed / 1000 ) + random();
				ent->s.pos.trDelta[1] *= ( speed / 1000 ) + random();
				ent->s.pos.trDelta[2] *= ( speed / 1000 ) + random();

				ent->s.pos.trDelta[0] += trace->plane.normal[0];
				ent->s.pos.trDelta[1] += trace->plane.normal[1];
				ent->s.pos.trDelta[2] += trace->plane.normal[2];

				ent->s.pos.trDelta[0] += bytedirs[rand() % 162][0];
				ent->s.pos.trDelta[1] += bytedirs[rand() % 162][1];
				ent->s.pos.trDelta[2] += bytedirs[rand() % 162][2];

				VectorNormalize( ent->s.pos.trDelta );

				ent->s.pos.trDelta[0] *= speed;
				ent->s.pos.trDelta[1] *= speed;
				ent->s.pos.trDelta[2] *= speed;
				return;
			}
		}
	}

	ent->freeAfterEvent = qtrue;

	// change over to a normal entity right at the point of impact
	ent->s.eType = ET_GENERAL;

	SnapVectorTowards( trace->endpos, ent->s.pos.trBase );	// save net bandwidth

	G_SetOrigin( ent, trace->endpos );

	// splash damage (doesn't apply to person directly hit)
	if ( ent->splashDamage ) {
		if ( G_EarthRadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
			other, ent->splashMethodOfDeath ) ) {
			if ( !hitClient ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_ExplodeEarthMissile
================
*/
void G_ExplodeEarthMissile( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;
	int		quad;

	G_SetOrigin( ent, ent->r.currentOrigin );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	if ( strcmp( ent->classname, "shrapnelgrenade" ) == 0 ||
		strcmp( ent->classname, "blownshrapnelgrenade" ) == 0 ) {
		if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
			quad = g_quadfactor.value;
		} else {
			quad = 1;
		}
		ent->splashDamage = 100 * quad;
		ent->splashRadius = 150;
	}

	ent->freeAfterEvent = qtrue;
	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_EARTH_MISSILEMISS, DirToByte( dir ) );

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_EarthRadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_RunEarthMissile
================
*/
void G_RunEarthMissile( gentity_t *ent ) {
	vec3_t	origin;
	trace_t	tr;
	int		passent;

	// get current position
	if ( strcmp( ent->classname, "mortar" ) == 0 ) {
		BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, (int)( g_gravity.integer * 0.8f ) );
	} else {
		BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );
	}

	// if this missile bounced off an invulnerability sphere
	if ( ent->target_ent ) {
		passent = ent->target_ent->s.number;
	} else if ( strcmp( ent->classname, "bouncedearthrifle" ) == 0 ) {
		passent = ENTITYNUM_NONE;
	} else if ( strcmp( ent->classname, "shrapnel" ) == 0 ) {
		passent = ENTITYNUM_NONE;
	} else {
		// ignore interactions with the missile owner
		passent = ent->r.ownerNum;
	}

	if ( ent->s.pos.trDelta[2] > 0 ) {
		ent->s.groundEntityNum = 0;
	}

	if ( ent->s.groundEntityNum > 0 ) {
		if ( !&g_entities[ent->s.groundEntityNum].inuse ) {
			ent->s.groundEntityNum = 0;
		}
		VectorCopy( ent->r.currentOrigin, origin );
		origin[2] -= 1;
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->s.number, MASK_SOLID );
		if ( tr.fraction == 1.0 ) {
			ent->s.groundEntityNum = 0;
		}
	}

	if ( ent->s.groundEntityNum > 0 ) {
		G_RunThink( ent );
		VectorCopy( ent->r.currentOrigin, origin );
		origin[2] += 1;
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );
		if ( tr.fraction != 1 ) {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				G_FreeEntity( ent );
				return;
			}
			G_EarthMissileImpact( ent, &tr );
			if ( ent->s.eType != ET_EARTHMISSILE ) {
				return;
			}
		}
		return;
	}

	// trace a line from the previous position to the current position
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );

	if ( tr.startsolid || tr.allsolid ) {
		// make sure the tr.entityNum is set to the entity we're stuck in
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, passent, ent->clipmask );
		tr.fraction = 0;
	} else {
		VectorCopy( tr.endpos, ent->r.currentOrigin );
	}

	trap_LinkEntity( ent );

	if ( tr.fraction != 1 ) {
		// never explode or bounce on sky
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			// If grapple, reset owner
			if ( ent->parent && ent->parent->client && ent->parent->client->hook == ent ) {
				ent->parent->client->hook = NULL;
			}
			if ( strcmp( ent->classname, "bouncedearthrifle" ) == 0 ||
				strcmp( ent->classname, "earthrifle" ) == 0 ) {
				ent->parent->client->accurateCount = 0;
			}
			if ( strcmp( ent->classname, "flame" ) == 0 ||
				strcmp( ent->classname, "bouncedflame" ) == 0 ) {
				if ( !( tr.contents & ( CONTENTS_SOLID | CONTENTS_SLIME | CONTENTS_WATER ) ) ) {
					G_FreeEntity( ent );
					return;
				}
			} else {
				G_FreeEntity( ent );
				return;
			}
		}
		G_EarthMissileImpact( ent, &tr );
		if ( ent->s.eType != ET_EARTHMISSILE ) {
			return;		// exploded
		}
	}

	// check think function after bouncing
	G_RunThink( ent );
}

/*
================
G_IgnitePlayerFromMissile
================
*/
void G_IgnitePlayerFromMissile( gentity_t *ent, gentity_t *other ) {
	if ( ( other->client->ps.pm_flags & PMF_SPAWNPROTECT ) ||
		other->client->ps.powerups[PW_BATTLESUIT] ) {
		return;
	}
	other->burnAttacker = ent->parent;
	if ( other->client->ps.powerups[PW_BURNING] <= 5000 ) {
		other->client->ps.powerups[PW_BURNING] = level.time + 5000;
	} else {
		other->client->ps.powerups[PW_BURNING] += 500;
	}
	if ( other->client->ps.powerups[PW_BURNING] > level.time + 30000 ) {
		other->client->ps.powerups[PW_BURNING] = level.time + 30000;
	}
}

/*
================
G_IgnitePlayer
================
*/
void G_IgnitePlayer( gentity_t *attacker, gentity_t *targ ) {
	if ( ( targ->client->ps.pm_flags & PMF_SPAWNPROTECT ) ||
		targ->client->ps.powerups[PW_BATTLESUIT] ) {
		return;
	}
	targ->burnAttacker = attacker;
	if ( targ->client->ps.powerups[PW_BURNING] <= 5000 ) {
		targ->client->ps.powerups[PW_BURNING] = level.time + 5000;
	} else {
		targ->client->ps.powerups[PW_BURNING] += 500;
	}
	if ( targ->client->ps.powerups[PW_BURNING] > level.time + 30000 ) {
		targ->client->ps.powerups[PW_BURNING] = level.time + 30000;
	}
}

/*
================
EarthFlameThink
================
*/
void EarthFlameThink( gentity_t *ent ) {
	gentity_t	*target;
	vec3_t		start, end, dir;
	float		radius;
	gentity_t	*traceEnt;
	trace_t		tr;
	int			passent;
	int			dmg;
	int			quad;
	float		endTime;
	int			chance;

	endTime = ent->timestamp;
	radius = 64 - ( endTime - level.time ) / 50;

	if ( strcmp( ent->classname, "flame" ) == 0 ) {
		ent->r.mins[0] = 0 - ( 2 * radius ) / 3;
		ent->r.mins[1] = 0 - ( 2 * radius ) / 3;
		ent->r.mins[2] = 0 - ( 2 * radius ) / 3;
		ent->r.maxs[0] = ( 2 * radius ) / 3;
		ent->r.maxs[1] = ( 2 * radius ) / 3;
		ent->r.maxs[2] = ( 2 * radius ) / 3;
	}

	if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
		quad = g_quadfactor.value;
	} else {
		quad = 1;
	}

	target = NULL;
	while ( ( target = findradius( target, ent->r.currentOrigin, radius + 4 ) ) != NULL ) {
		if ( target == ent ) {
			continue;
		}
		if ( !target->client && !target->shootable ) {
			continue;
		}
		if ( target->s.eType == ET_INVISIBLE ) {
			continue;
		}
		if ( strcmp( ent->classname, "bouncedflame" ) == 0 ) {
		} else if ( radius < 40 && target == ent->parent ) {
			continue;
		}
		if ( !target->takedamage ) {
			continue;
		}
		if ( OnSameTeam( target, ent->parent ) && !g_friendlyFire.integer && target != ent->parent ) {
			continue;
		}

		VectorCopy( target->r.currentOrigin, end );
		VectorCopy( ent->r.currentOrigin, start );
		VectorSubtract( end, start, dir );
		VectorNormalize( dir );

		VectorCopy( ent->r.currentOrigin, start );
		VectorMA( start, radius, dir, end );

		passent = ent->s.number;
		trap_Trace( &tr, start, target->r.mins, target->r.maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum != ENTITYNUM_NONE ) {
			traceEnt = &g_entities[tr.entityNum];
			SnapVectorTowards( tr.endpos, ent->r.currentOrigin );

			if ( traceEnt->takedamage && ( traceEnt->shootable || traceEnt->client ) ) {
				if ( traceEnt->client ) {
					if ( !bg_events[traceEnt->client->ps.clientNum].singeHit ) {
						bg_events[traceEnt->client->ps.clientNum].singeTime = level.time;
						bg_events[traceEnt->client->ps.clientNum].singeHit = 1;
					}
				}

				if ( radius <= 40 ) {
					dmg = 4;
				} else if ( radius <= 48 && radius > 40 ) {
					dmg = 3;
				} else {
					dmg = 2;
				}

				dmg *= quad;

				if ( ent->parent->damagefactor && ent->parent->isShooter ) {
					dmg *= ent->parent->damagefactor;
				}

				G_Damage( traceEnt, ent->parent, ent->parent, dir, tr.endpos, dmg, DAMAGE_NO_KNOCKBACK, MOD_EARTH_NAPALM );

				if ( traceEnt->s.eType == ET_PLAYER && traceEnt->health > 0 ) {
					chance = ( rand() & 7 ) + dmg - ( traceEnt->client->ps.stats[STAT_ARMOR] / 50 );
					if ( chance > 8 ) {
						G_IgnitePlayerFromMissile( ent, traceEnt );
					}
				}
			}
		}
	}

	if ( level.time < endTime ) {
		ent->nextthink = level.time + 100;
	} else {
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
	}
}

/*
================
EarthShooterFlameThink
================
*/
void EarthShooterFlameThink( gentity_t *ent ) {
	gentity_t	*target;
	vec3_t		start, end, dir;
	float		radius;
	gentity_t	*traceEnt;
	trace_t		tr;
	int			passent;
	int			dmg;
	int			quad;
	float		endTime;
	int			chance;

	endTime = ent->timestamp;
	radius = 64 - ( endTime - level.time ) / 50;

	if ( strcmp( ent->classname, "flame" ) == 0 ) {
		ent->r.mins[0] = 0 - ( 2 * radius ) / 3;
		ent->r.mins[1] = 0 - ( 2 * radius ) / 3;
		ent->r.mins[2] = 0 - ( 2 * radius ) / 3;
		ent->r.maxs[0] = ( 2 * radius ) / 3;
		ent->r.maxs[1] = ( 2 * radius ) / 3;
		ent->r.maxs[2] = ( 2 * radius ) / 3;
	}

	if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
		quad = g_quadfactor.value;
	} else {
		quad = 1;
	}

	target = NULL;
	while ( ( target = findradius( target, ent->r.currentOrigin, radius + 4 ) ) != NULL ) {
		if ( target == ent ) {
			continue;
		}
		if ( !target->client && !target->shootable ) {
			continue;
		}
		if ( target->s.eType == ET_INVISIBLE ) {
			continue;
		}
		if ( strcmp( ent->classname, "bouncedflame" ) == 0 ) {
		} else if ( radius < 40 && target == ent->parent ) {
			continue;
		}
		if ( !target->takedamage ) {
			continue;
		}
		if ( OnSameTeam( target, ent->parent ) && !g_friendlyFire.integer && target != ent->parent ) {
			continue;
		}

		VectorCopy( target->r.currentOrigin, end );
		VectorCopy( ent->r.currentOrigin, start );
		VectorSubtract( end, start, dir );
		VectorNormalize( dir );

		VectorCopy( ent->r.currentOrigin, start );
		VectorMA( start, radius, dir, end );

		passent = ent->s.number;
		trap_Trace( &tr, start, target->r.mins, target->r.maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum != ENTITYNUM_NONE ) {
			traceEnt = &g_entities[tr.entityNum];
			SnapVectorTowards( tr.endpos, ent->r.currentOrigin );

			if ( traceEnt->takedamage && ( traceEnt->shootable || traceEnt->client ) ) {
				if ( traceEnt->client ) {
					if ( !bg_events[traceEnt->client->ps.clientNum].singeHit ) {
						bg_events[traceEnt->client->ps.clientNum].singeTime = level.time;
						bg_events[traceEnt->client->ps.clientNum].singeHit = 1;
					}
				}

				if ( radius <= 40 ) {
					dmg = 20;
				} else if ( radius <= 48 && radius > 40 ) {
					dmg = 15;
				} else {
					dmg = 10;
				}

				dmg *= quad;

				if ( ent->parent->damagefactor && ent->parent->isShooter ) {
					dmg *= ent->parent->damagefactor;
				}

				G_Damage( traceEnt, ent->parent, ent->parent, dir, tr.endpos, dmg, DAMAGE_NO_KNOCKBACK, MOD_EARTH_NAPALM );

				if ( traceEnt->s.eType == ET_PLAYER && traceEnt->health > 0 ) {
					chance = ( rand() & 7 ) + dmg - ( traceEnt->client->ps.stats[STAT_ARMOR] / 50 );
					if ( chance > 8 ) {
						G_IgnitePlayerFromMissile( ent, traceEnt );
					}
				}
			}
		}
	}

	if ( level.time < endTime ) {
		ent->nextthink = level.time + 500;
	} else {
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
	}
}

/*
================
fire_earthflame
================
*/
gentity_t *fire_earthflame( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "flame";
	bolt->nextthink = level.time;
	bolt->think = EarthFlameThink;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->timestamp = level.time + 1600;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->s.eFlags = EF_BOUNCE_STICK;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 16;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_EARTH_FLAMETHROWER;
	bolt->splashMethodOfDeath = MOD_EARTH_FLAMETHROWER;
	bolt->clipmask = CONTENTS_SOLID | CONTENTS_SLIME | CONTENTS_WATER;
	VectorSet( bolt->r.mins, -8, -8, -8 );
	VectorSet( bolt->r.maxs, 8, 8, 8 );
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 650, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_earthshooterflame
================
*/
gentity_t *fire_earthshooterflame( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "flame";
	bolt->nextthink = level.time;
	bolt->think = EarthShooterFlameThink;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->timestamp = level.time + 1600;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->s.eFlags = EF_BOUNCE_STICK;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 16;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_EARTH_FLAMETHROWER;
	bolt->splashMethodOfDeath = MOD_EARTH_FLAMETHROWER;
	bolt->clipmask = CONTENTS_SOLID | CONTENTS_SLIME | CONTENTS_WATER;
	VectorSet( bolt->r.mins, -8, -8, -8 );
	VectorSet( bolt->r.maxs, 8, 8, 8 );
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 650, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_mortar
================
*/
gentity_t *fire_mortar( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "mortar";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeEarthMissile;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->s.pos.trDuration = 1500;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100 + (int)( random() * 20.0 );
	bolt->splashDamage = 75;
	bolt->splashRadius = 160;
	bolt->methodOfDeath = MOD_EARTH_MORTAR;
	bolt->splashMethodOfDeath = MOD_EARTH_MORTAR_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1200, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_earthrifle
================
*/
gentity_t *fire_earthrifle( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "earthrifle";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeEarthMissile;
	bolt->s.eType = ET_EARTHMISSILE;
	VectorSet( bolt->r.mins, -1, -1, -1 );
	VectorSet( bolt->r.maxs, 1, 1, 1 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_RAILGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_EARTH_RIFLE;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 10000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_earthhandgrenade
================
*/
gentity_t *fire_earthhandgrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;
	int			speed;

	VectorNormalize( dir );

	if ( self->isShooter ) {
		speed = 400;
	} else {
		if ( bg_events[self->client->ps.clientNum].grenadeTime > 2600 ) {
			speed = 20;
		} else {
			speed = ( 3000 - bg_events[self->client->ps.clientNum].grenadeTime ) * 0.5f;
			if ( speed < 200 ) {
				speed = 200;
			}
			if ( speed >= 900 ) {
				speed = 900;
			}
		}
	}

	bolt = G_Spawn();
	bolt->think = G_ExplodeEarthMissile;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_HANDGRENADES;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	if ( self->isShooter ) {
		bolt->nextthink = level.time + 3000;
	} else {
		bolt->nextthink = level.time + bg_events[self->client->ps.clientNum].grenadeTime;
	}

	bolt->classname = "handgrenade";
	bolt->damage = 120;
	bolt->splashDamage = 100;
	bolt->splashRadius = 150;
	bolt->methodOfDeath = MOD_EARTH_HG;
	bolt->splashMethodOfDeath = MOD_EARTH_HG_SPLASH;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, speed, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_earthblownshrapnelgrenade
================
*/
gentity_t *fire_earthblownshrapnelgrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->think = G_ExplodeEarthMissile;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_HANDGRENADES;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;
	bolt->classname = "blownshrapnelgrenade";
	bolt->nextthink = level.time;
	VectorCopy( self->client->ps.origin, start );
	bolt->damage = 100;
	bolt->splashDamage = 100;
	bolt->splashRadius = 150;
	bolt->methodOfDeath = MOD_EARTH_HG_HOLD;
	bolt->splashMethodOfDeath = MOD_EARTH_HG_HOLD;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 0, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_shrapnel
================
*/
gentity_t *fire_shrapnel( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	bolt = G_Spawn();
	bolt->classname = "shrapnel";
	bolt->nextthink = level.time + 300;
	bolt->think = G_FreeEntity;
	bolt->s.eType = ET_EARTHMISSILE;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_RAILGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 9;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_EARTH_HG_SHRAPNEL;
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	start[2] += 2;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 2000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
G_DoomMissileImpact
================
*/
void G_DoomMissileImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;
	gentity_t	*bfgflash;
	qboolean	hitClient = qfalse;
	gentity_t	*te;

	other = &g_entities[trace->entityNum];

	if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
		G_AddEvent( ent, EV_DOOM_MISSILEHIT, DirToByte( trace->plane.normal ) );
		ent->s.otherEntityNum = other->s.number;
	} else if ( trace->surfaceFlags & SURF_METALSTEPS ) {
		G_AddEvent( ent, EV_DOOM_MISSILEMISSMETAL, DirToByte( trace->plane.normal ) );
	} else {
		G_AddEvent( ent, EV_DOOM_MISSILEMISS, DirToByte( trace->plane.normal ) );
	}

	// impact damage
	if ( other->takedamage ) {
		if ( ent->damage ) {
			vec3_t	velocity;

			if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
				hitClient = qtrue;
			}
			BG_EvaluateTrajectoryDelta( &ent->s.pos, level.time, velocity, g_gravity.integer );
			if ( VectorLength( velocity ) == 0 ) {
				velocity[2] = 1;	// stepped on a grenade
			}
			G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity,
				ent->s.origin, ent->damage, 0, ent->methodOfDeath );
		}
	}

	ent->freeAfterEvent = qtrue;

	// change over to a normal entity right at the point of impact
	ent->s.eType = ET_GENERAL;

	SnapVectorTowards( trace->endpos, ent->s.pos.trBase );	// save net bandwidth

	G_SetOrigin( ent, trace->endpos );

	if ( strcmp( ent->classname, "bfg9000" ) == 0 ) {
		bfgflash = G_Spawn();
		bfgflash->bfgAngles[0] = ent->bfgAngles[0];
		bfgflash->bfgAngles[1] = ent->bfgAngles[1];
		bfgflash->bfgAngles[2] = ent->bfgAngles[2];
		bfgflash->parent = ent->parent;
		bfgflash->think = DoomBFGFlashThink;
		bfgflash->classname = "bfgFLASH";
		bfgflash->nextthink = level.time + 400;
		trap_LinkEntity( bfgflash );
	}

	// splash damage (doesn't apply to person directly hit)
	if ( ent->splashDamage ) {
		if ( G_DoomRadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
			other, ent->splashMethodOfDeath ) ) {
			if ( !hitClient ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_RunDoomMissile
================
*/
void G_RunDoomMissile( gentity_t *ent ) {
	vec3_t	origin;
	trace_t	tr;
	int		passent;

	// get current position
	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );

	// if this missile bounced off an invulnerability sphere
	if ( ent->target_ent ) {
		passent = ent->target_ent->s.number;
	} else {
		// ignore interactions with the missile owner
		passent = ent->r.ownerNum;
	}

	// trace a line from the previous position to the current position
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );

	if ( tr.startsolid || tr.allsolid ) {
		// make sure the tr.entityNum is set to the entity we're stuck in
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, passent, ent->clipmask );
		tr.fraction = 0;
	} else {
		VectorCopy( tr.endpos, ent->r.currentOrigin );
	}

	trap_LinkEntity( ent );

	if ( tr.fraction != 1 ) {
		// never explode or bounce on sky
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			// If grapple, reset owner
			if ( ent->parent && ent->parent->client && ent->parent->client->hook == ent ) {
				ent->parent->client->hook = NULL;
			}
			G_FreeEntity( ent );
			return;
		}
		G_DoomMissileImpact( ent, &tr );
		if ( ent->s.eType != ET_DOOMMISSILE ) {
			return;		// exploded
		}
	}

	// check think function after bouncing
	G_RunThink( ent );
}

/*
================
G_ExplodeDoomMissile
================
*/
void G_ExplodeDoomMissile( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;

	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );
	SnapVector( origin );
	G_SetOrigin( ent, origin );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_DOOM_MISSILEMISS, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_RadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
DoomBFGFlashThink
================
*/
void DoomBFGFlashThink( gentity_t *ent ) {
	vec3_t	dir;

	VectorCopy( ent->bfgAngles, dir );
	DoomBFG_FireFlash( ent, dir );
}

/*
================
G_ExplodeDoomBFG
================
*/
void G_ExplodeDoomBFG( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;

	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );
	SnapVector( origin );
	G_SetOrigin( ent, origin );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_DOOM_MISSILEMISS, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_RadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
fire_doomrocket
================
*/
gentity_t *fire_doomrocket( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "doomrocket";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeDoomMissile;
	bolt->s.eType = ET_DOOMMISSILE;
	VectorSet( bolt->r.mins, -7, -7, -4 );
	VectorSet( bolt->r.maxs, 7, 7, 4 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 125;
	bolt->splashDamage = 128;
	bolt->splashRadius = 128;
	bolt->methodOfDeath = MOD_DOOM_ROCKET;
	bolt->splashMethodOfDeath = MOD_DOOM_ROCKET_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 700, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_doomplasma
================
*/
gentity_t *fire_doomplasma( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "doomplasma";
	bolt->nextthink = level.time + 10000;
	bolt->think = G_ExplodeDoomMissile;
	bolt->s.eType = ET_DOOMMISSILE;
	VectorSet( bolt->r.mins, -13, -13, -4 );
	VectorSet( bolt->r.maxs, 13, 13, 4 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 20;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_DOOM_PLASMA;
	bolt->splashMethodOfDeath = MOD_PLASMA_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	if ( bolt->parent->isShooter ) {
		bolt->s.generic1 = 255;
	} else {
		bolt->s.generic1 = self->s.clientNum;
	}
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 875, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_bfg9000
================
*/
gentity_t *fire_bfg9000( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "bfg9000";
	bolt->nextthink = level.time + 10000;
	bolt->think = G_ExplodeDoomBFG;
	bolt->s.eType = ET_DOOMMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_BFG;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 400;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_BFG9000;
	bolt->splashMethodOfDeath = MOD_BFG_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	VectorSet( bolt->r.mins, -12, -12, -8 );
	VectorSet( bolt->r.maxs, 12, 12, 8 );
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 875, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
G_ExplodeSlipgateMissile
================
*/
void G_ExplodeSlipgateMissile( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;

	G_SetOrigin( ent, ent->s.pos.trBase );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_SLIPGATE_MISSILEMISS, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_SlipgateRadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_SlipgateMissileImpact
================
*/
void G_SlipgateMissileImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;
	qboolean	hitClient = qfalse;
	gentity_t	*te;

	other = &g_entities[trace->entityNum];

	if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
		G_AddEvent( ent, EV_SLIPGATE_MISSILEHIT, DirToByte( trace->plane.normal ) );
		ent->s.otherEntityNum = other->s.number;
	} else if ( trace->surfaceFlags & SURF_METALSTEPS ) {
		G_AddEvent( ent, EV_SLIPGATE_MISSILEMISSMETAL, DirToByte( trace->plane.normal ) );
	} else {
		G_AddEvent( ent, EV_SLIPGATE_MISSILEMISS, DirToByte( trace->plane.normal ) );
	}

	// impact damage
	if ( other->takedamage ) {
		if ( ent->damage ) {
			vec3_t	velocity;

			VectorCopy( ent->s.pos.trDelta, velocity );
			if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
				hitClient = qtrue;
			}
			G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity,
				ent->r.currentOrigin, ent->damage, 0, ent->methodOfDeath );
		}
	}

	ent->freeAfterEvent = qtrue;

	// change over to a normal entity right at the point of impact
	ent->s.eType = ET_GENERAL;

	SnapVectorTowards( trace->endpos, ent->r.currentOrigin );	// save net bandwidth

	G_SetOrigin( ent, trace->endpos );

	// splash damage (doesn't apply to person directly hit)
	if ( ent->splashDamage ) {
		if ( G_SlipgateRadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
			other, ent->splashMethodOfDeath ) ) {
			if ( !hitClient ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}
	}

	trap_LinkEntity( ent );
}

/*
================
Touch_SlipgateMissile
================
*/
void Touch_SlipgateMissile( gentity_t *ent, gentity_t *other, trace_t *trace ) {
	if ( other->s.number == ent->r.ownerNum ) {
		return;
	}
	ent->enemy = other;
	G_SlipgateMissileImpact( ent, trace );
}

/*
================
Touch_SlipgateGrenade
================
*/
void Touch_SlipgateGrenade( gentity_t *ent, gentity_t *other, trace_t *trace ) {
	if ( other->s.number == ent->r.ownerNum ) {
		return;
	}
	if ( !other->takedamage ) {
		return;
	}
	ent->enemy = other;
	G_SlipgateMissileImpact( ent, trace );
}

/*
================
fire_nail
================
*/
gentity_t *fire_nail( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "nail";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_FreeEntity;
	bolt->touch = Touch_SlipgateMissile;
	bolt->s.eType = ET_SLIPGATEMISSILE;
	VectorSet( bolt->r.mins, -2, -2, -2 );
	VectorSet( bolt->r.maxs, 2, 2, 2 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_MACHINEGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 9;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_SLIPGATE_NAILGUN;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_supernail
================
*/
gentity_t *fire_supernail( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "supernail";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_FreeEntity;
	bolt->touch = Touch_SlipgateMissile;
	bolt->s.eType = ET_SLIPGATEMISSILE;
	VectorSet( bolt->r.mins, -2, -2, -2 );
	VectorSet( bolt->r.maxs, 2, 2, 2 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 18;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_SLIPGATE_SNG;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
fire_slipgategrenade
================
*/
gentity_t *fire_slipgategrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;
	vec3_t		right, up, angles, forward;

	VectorNormalize( dir );
	vectoangles( dir, angles );
	AngleVectors( angles, forward, right, up );

	bolt = G_Spawn();
	bolt->classname = "slipgategrenade";
	bolt->nextthink = level.time + 2500;
	bolt->think = G_ExplodeSlipgateMissile;
	bolt->s.eType = ET_SLIPGATEMISSILE;
	bolt->touch = Touch_SlipgateGrenade;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_GRENADE_LAUNCHER;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100 + (int)( random() * 20.0 );
	bolt->splashDamage = 120;
	bolt->splashRadius = 120;
	bolt->methodOfDeath = MOD_SLIPGATE_GRENADE;
	bolt->splashMethodOfDeath = MOD_SLIPGATE_GRENADE_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 600, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, 200 + crandom() * 10.0, up, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, crandom() * 10.0, right, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_slipgaterocket
================
*/
gentity_t *fire_slipgaterocket( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "slipgate_rocket";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeSlipgateMissile;
	bolt->touch = Touch_SlipgateMissile;
	bolt->s.eType = ET_SLIPGATEMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100 + (int)( random() * 20.0 );
	bolt->splashDamage = 120;
	bolt->splashRadius = 120;
	bolt->methodOfDeath = MOD_SLIPGATE_ROCKET;
	bolt->splashMethodOfDeath = MOD_SLIPGATE_ROCKET_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
G_StroggMissileImpact
================
*/
void G_StroggMissileImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;
	qboolean	hitClient = qfalse;
	gentity_t	*te;

	other = &g_entities[trace->entityNum];

	if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
		G_AddEvent( ent, EV_STROGG_MISSILEHIT, DirToByte( trace->plane.normal ) );
		ent->s.otherEntityNum = other->s.number;
	} else if ( trace->surfaceFlags & SURF_METALSTEPS ) {
		G_AddEvent( ent, EV_STROGG_MISSILEMISSMETAL, DirToByte( trace->plane.normal ) );
	} else {
		G_AddEvent( ent, EV_STROGG_MISSILEMISS, DirToByte( trace->plane.normal ) );
	}

	// impact damage
	if ( other->takedamage ) {
		if ( ent->damage ) {
			vec3_t	velocity;

			VectorCopy( ent->s.pos.trDelta, velocity );
			if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
				hitClient = qtrue;
			}
			G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity,
				ent->r.currentOrigin, ent->damage, 0, ent->methodOfDeath );
		}
	}

	ent->freeAfterEvent = qtrue;

	// change over to a normal entity right at the point of impact
	ent->s.eType = ET_GENERAL;

	SnapVectorTowards( trace->endpos, ent->r.currentOrigin );	// save net bandwidth

	G_SetOrigin( ent, trace->endpos );

	// splash damage (doesn't apply to person directly hit)
	if ( ent->splashDamage ) {
		if ( G_StroggRadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
			other, ent->splashMethodOfDeath ) ) {
			if ( !hitClient ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}
	}

	if ( strcmp( ent->classname, "q2bfg" ) == 0 ) {
		BFG10K_ExplodeDamage( ent );
	}

	trap_LinkEntity( ent );
}

/*
================
Touch_StroggMissile
================
*/
void Touch_StroggMissile( gentity_t *ent, gentity_t *other, trace_t *trace ) {
	if ( other->s.number == ent->r.ownerNum ) {
		return;
	}
	ent->enemy = other;
	G_StroggMissileImpact( ent, trace );
}

/*
================
Touch_StroggGrenade
================
*/
void Touch_StroggGrenade( gentity_t *ent, gentity_t *other, trace_t *trace ) {
	if ( other->s.number == ent->r.ownerNum ) {
		return;
	}
	if ( !other->takedamage ) {
		return;
	}
	ent->enemy = other;
	G_StroggMissileImpact( ent, trace );
}

/*
================
G_ExplodeStroggMissile
================
*/
void G_ExplodeStroggMissile( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;
	int		quad;

	G_SetOrigin( ent, ent->s.pos.trBase );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_STROGG_MISSILEMISS, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	if ( strcmp( ent->classname, "handgrenade" ) == 0 ||
		strcmp( ent->classname, "strogghandgrenade" ) == 0 ||
		strcmp( ent->classname, "blownhandgrenade" ) == 0 ) {
		if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
			quad = g_quadfactor.value;
		} else {
			quad = 1;
		}
		ent->splashDamage = 125 * quad;
		ent->splashRadius = 165;
	}

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_StroggRadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
fire_blaster
================
*/
gentity_t *fire_blaster( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "blaster";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeStroggMissile;
	bolt->touch = Touch_StroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	VectorSet( bolt->r.mins, -2, -2, -2 );
	VectorSet( bolt->r.maxs, 2, 2, 2 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PISTOL;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 15;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_STROGG_BLASTER;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_hyperblaster
================
*/
gentity_t *fire_hyperblaster( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "hyperblaster";
	bolt->nextthink = level.time + 15000;
	bolt->touch = Touch_StroggMissile;
	bolt->think = G_ExplodeStroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	VectorSet( bolt->r.mins, -2, -2, -2 );
	VectorSet( bolt->r.maxs, 2, 2, 2 );
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 15;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_STROGG_HYPERBLASTER;
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 1000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_strogggrenade
================
*/
gentity_t *fire_strogggrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;
	vec3_t		right, up, angles, forward;

	VectorNormalize( dir );
	vectoangles( dir, angles );
	AngleVectors( angles, forward, right, up );

	bolt = G_Spawn();
	bolt->classname = "strogggrenade";
	bolt->nextthink = level.time + 2500;
	bolt->think = G_ExplodeStroggMissile;
	bolt->touch = Touch_StroggGrenade;
	bolt->s.eType = ET_STROGGMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_GRENADE_LAUNCHER;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 120;
	bolt->splashDamage = 120;
	bolt->splashRadius = 160;
	bolt->methodOfDeath = MOD_STROGG_GRENADE;
	bolt->splashMethodOfDeath = MOD_STROGG_GRENADE_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.time = level.time;
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 600, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, 200 + crandom() * 10.0, up, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, crandom() * 10.0, right, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_stroggrocket
================
*/
gentity_t *fire_stroggrocket( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "strogg_rocket";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeStroggMissile;
	bolt->touch = Touch_StroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100 + (int)( random() * 20.0 );
	bolt->splashDamage = 120;
	bolt->splashRadius = 120;
	bolt->methodOfDeath = MOD_STROGG_ROCKET;
	bolt->splashMethodOfDeath = MOD_STROGG_ROCKET_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 650, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
BFG10K_ExplodeDamage
================
*/
void BFG10K_ExplodeDamage( gentity_t *ent ) {
	gentity_t	*target;
	vec3_t		dir;
	vec3_t		start, end;
	float		points;
	int			bfg_radius = 1000;
	float		dist;
	gentity_t	*te;

	target = NULL;
	while ( ( target = findradius( target, ent->r.currentOrigin, bfg_radius ) ) != NULL ) {
		if ( target == ent ) {
			continue;
		}
		if ( !target->client && !target->shootable ) {
			continue;
		}
		if ( target->s.eType == ET_INVISIBLE ) {
			continue;
		}
		if ( target == ent->parent ) {
			continue;
		}
		if ( !target->takedamage ) {
			continue;
		}
		if ( !visible( target, ent ) ) {
			continue;
		}
		if ( !visible( target, ent->parent ) ) {
			continue;
		}
		if ( target->client->sess.sessionTeam == TEAM_SPECTATOR ) {
			continue;
		}

		VectorCopy( target->r.currentOrigin, end );
		VectorCopy( ent->r.currentOrigin, start );
		VectorSubtract( end, start, dir );
		dist = VectorLength( dir );
		points = ent->splashDamage * ( 1.0 - sqrt( dist / bfg_radius ) );

		if ( ent->parent->damagefactor && ent->parent->isShooter ) {
			points *= ent->parent->damagefactor;
		}

		te = G_TempEntity( target->r.currentOrigin, EV_BFG10K_FLASH );
		G_Damage( target, ent->parent, ent->parent, dir, target->r.currentOrigin, (int)points, 0, MOD_BFG10K_FLASH );
	}
}

/*
================
BFG10K_LaserThink
================
*/
void BFG10K_LaserThink( gentity_t *ent ) {
	gentity_t	*target;
	vec3_t		start, end, dir;
	trace_t		tr;
	gentity_t	*te;
	gentity_t	*traceEnt;
	int			passent;
	vec3_t		mins, maxs;
	int			dmg;
	int			quad;

	mins[0] = -4;
	mins[1] = -4;
	mins[2] = -4;
	maxs[0] = 4;
	maxs[1] = 4;
	maxs[2] = 4;

	target = NULL;
	while ( ( target = findradius( target, ent->r.currentOrigin, 256 ) ) != NULL ) {
		if ( target == ent ) {
			continue;
		}
		if ( !target->client && !target->shootable ) {
			continue;
		}
		if ( target->s.eType == ET_INVISIBLE ) {
			continue;
		}
		if ( target == ent->parent ) {
			continue;
		}
		if ( !target->takedamage ) {
			continue;
		}
		if ( OnSameTeam( target, ent->parent ) && !g_friendlyFire.integer ) {
			continue;
		}

		VectorCopy( target->r.currentOrigin, end );
		VectorCopy( ent->r.currentOrigin, start );
		VectorSubtract( end, start, dir );
		VectorNormalize( dir );

		VectorCopy( ent->r.currentOrigin, start );
		VectorMA( start, 2048, dir, end );

		if ( ent->parent->isShooter ) {
			passent = ENTITYNUM_NONE;
		} else {
			passent = ent->parent->s.clientNum;
		}

		trap_Trace( &tr, start, mins, maxs, end, passent, MASK_SHOT );
		SnapVectorTowards( tr.endpos, ent->r.currentOrigin );

		if ( tr.entityNum != ENTITYNUM_NONE ) {
			traceEnt = &g_entities[tr.entityNum];
			te = G_TempEntity( traceEnt->r.currentOrigin, EV_BFGLASER );
			te->s.clientNum = ent->parent->s.clientNum;
			te->s.weapon = WP_LIGHTNING;
			VectorCopy( ent->r.currentOrigin, te->s.origin2 );
			te->s.eventParm = DirToByte( tr.plane.normal );

			if ( traceEnt->takedamage && traceEnt->client ) {
				if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
					quad = g_quadfactor.value;
				} else {
					quad = 1;
				}
				dmg = 5;
				dmg *= quad;
				if ( ent->parent->damagefactor && ent->parent->isShooter ) {
					dmg *= ent->parent->damagefactor;
				}
				G_Damage( traceEnt, ent->parent, ent->parent, dir, tr.endpos, dmg, 0, MOD_BFG10K_LASER );
			}
		}
	}

	ent->nextthink = level.time + 100;
}

/*
================
fire_bfg10k
================
*/
gentity_t *fire_bfg10k( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "q2bfg";
	bolt->nextthink = level.time + 100;
	bolt->think = BFG10K_LaserThink;
	bolt->touch = Touch_StroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_BFG;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 200;
	bolt->splashDamage = 200;
	bolt->splashRadius = 100;
	bolt->methodOfDeath = MOD_BFG10K;
	bolt->splashMethodOfDeath = MOD_BFG10K_SPLASH;
	bolt->clipmask = MASK_SHOT;
	if ( self->isShooter ) {
		bolt->s.generic1 = -1;
	} else {
		bolt->s.generic1 = self->s.clientNum;
	}

	VectorSet( bolt->r.mins, -12, -12, -12 );
	VectorSet( bolt->r.maxs, 12, 12, 12 );

	bolt->s.time = level.time;
	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 450, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_strogghandgrenade
================
*/
gentity_t *fire_strogghandgrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;
	int			speed;
	vec3_t		right, up, angles, forward;

	VectorNormalize( dir );
	vectoangles( dir, angles );
	AngleVectors( angles, forward, right, up );

	if ( self->isShooter ) {
		speed = 400;
	} else {
		speed = 400.0f * ( ( 2800 - bg_events[self->client->ps.clientNum].grenadeTime ) / 3000.0f ) + 400.0f;
		if ( speed <= 400 ) {
			speed = 400;
		}
		if ( speed >= 800 ) {
			speed = 800;
		}
	}

	bolt = G_Spawn();
	if ( self->isShooter ) {
		bolt->nextthink = level.time + 3000;
	} else {
		bolt->nextthink = level.time + bg_events[self->client->ps.clientNum].grenadeTime;
	}
	bolt->touch = Touch_StroggGrenade;
	bolt->classname = "strogghandgrenade";
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_HANDGRENADES;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 120;
	bolt->splashDamage = 120;
	bolt->splashRadius = 160;
	bolt->methodOfDeath = MOD_STROGG_HG;
	bolt->splashMethodOfDeath = MOD_STROGG_HG_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;
	bolt->s.loopSound = G_SoundIndex( "sound/weapons/grenades/tick.wav" );
	bolt->think = G_ExplodeStroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, speed, bolt->s.pos.trDelta );
	vectoangles( dir, bolt->s.angles );
	VectorMA( bolt->s.pos.trDelta, 200 + crandom() * 10.0, up, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, crandom() * 10.0, right, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
fire_stroggblownhandgrenade
================
*/
gentity_t *fire_stroggblownhandgrenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;
	vec3_t		right, up, angles, forward;

	VectorNormalize( dir );
	vectoangles( dir, angles );
	AngleVectors( angles, forward, right, up );

	bolt = G_Spawn();
	bolt->nextthink = level.time;
	bolt->classname = "blownhandgrenade";
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_HANDGRENADES;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 120;
	bolt->splashDamage = 120;
	bolt->splashRadius = 160;
	bolt->methodOfDeath = MOD_STROGG_HG_HOLD;
	bolt->splashMethodOfDeath = MOD_STROGG_HG_HOLD;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;
	bolt->s.loopSound = G_SoundIndex( "sound/weapons/grenades/tick.wav" );
	bolt->think = G_ExplodeStroggMissile;
	bolt->s.eType = ET_STROGGMISSILE;
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	bolt->s.time = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	vectoangles( dir, bolt->s.angles );
	VectorScale( dir, 600, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, 200 + crandom() * 10.0, up, bolt->s.pos.trDelta );
	VectorMA( bolt->s.pos.trDelta, crandom() * 10.0, right, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( start, bolt->s.origin );

	return bolt;
}

/*
================
G_BounceMissile
================
*/
void G_BounceMissile( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	// reflect the velocity on the trace plane
	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity, g_gravity.integer );
	dot = DotProduct( velocity, trace->plane.normal );
	VectorMA( velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta );

	if ( ent->s.eFlags & EF_BOUNCE_HALF ) {
		VectorScale( ent->s.pos.trDelta, 0.65, ent->s.pos.trDelta );
		// check for stop
		if ( trace->plane.normal[2] > 0.2 && VectorLength( ent->s.pos.trDelta ) < 40 ) {
			if ( strcmp( ent->classname, "grenade" ) == 0 ) {
				ent->s.groundEntityNum = trace->entityNum;
				VectorCopy( vec3_origin, ent->s.pos.trDelta );
				VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
				VectorCopy( ent->s.pos.trBase, ent->s.origin2 );
				return;
			}
			G_SetOrigin( ent, trace->endpos );
		}
	}

	VectorAdd( ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin );
	VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
	ent->s.pos.trTime = level.time;
}

/*
================
G_ExplodeMissile

Explode a missile without an impact
================
*/
void G_ExplodeMissile( gentity_t *ent ) {
	vec3_t	dir;
	vec3_t	origin;

	G_SetOrigin( ent, ent->r.currentOrigin );

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent( ent, EV_MISSILE_MISS, DirToByte( dir ) );

	ent->freeAfterEvent = qtrue;

	// splash damage
	if ( ent->splashDamage ) {
		if ( G_RadiusDamage( ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent->splashMethodOfDeath ) ) {
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	trap_LinkEntity( ent );
}

/*
================
G_MissileImpact
================
*/
void G_MissileImpact( gentity_t *ent, trace_t *trace ) {
	gentity_t	*other;
	qboolean	hitClient = qfalse;
	gentity_t	*te;

	other = &g_entities[trace->entityNum];

	// check for bounce
	if ( !other->takedamage &&
		( ent->s.eFlags & ( EF_BOUNCE | EF_BOUNCE_HALF | EF_BOUNCE_STICK ) ) ) {
		G_BounceMissile( ent, trace );
		te = G_TempEntity( ent->r.currentOrigin, EV_GRENADE_BOUNCE );
		return;
	}

	// impact damage
	if ( other->takedamage ) {
		// FIXME: wrong damage direction?
		if ( ent->damage ) {
			vec3_t	velocity;

			if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
				hitClient = qtrue;
			}
			BG_EvaluateTrajectoryDelta( &ent->s.pos, level.time, velocity, g_gravity.integer );
			if ( VectorLength( velocity ) == 0 ) {
				velocity[2] = 1;	// stepped on a grenade
			}
			G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity,
				ent->s.origin, ent->damage, 0, ent->methodOfDeath );
		}
	}

	if ( !strcmp( ent->classname, "hook" ) ) {
		gentity_t	*nent;
		vec3_t		v;

		nent = G_Spawn();
		nent->classname = "G_MissileImpact()::HookLING639";
		nent->s.weapon = WP_GRAPPLING_HOOK;
		if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
			G_AddEvent( nent, EV_MISSILE_HIT, DirToByte( trace->plane.normal ) );
			nent->s.otherEntityNum = other->s.number;

			ent->enemy = other;

			v[0] = other->r.currentOrigin[0] + ( other->r.mins[0] + other->r.maxs[0] ) * 0.5;
			v[1] = other->r.currentOrigin[1] + ( other->r.mins[1] + other->r.maxs[1] ) * 0.5;
			v[2] = other->r.currentOrigin[2] + ( other->r.mins[2] + other->r.maxs[2] ) * 0.5;

			SnapVectorTowards( v, ent->s.pos.trBase );	// save net bandwidth
		} else {
			VectorCopy( trace->endpos, v );
			G_AddEvent( nent, EV_MISSILE_MISS, DirToByte( trace->plane.normal ) );
			ent->enemy = NULL;
		}

		SnapVectorTowards( v, ent->s.pos.trBase );	// save net bandwidth

		nent->freeAfterEvent = qtrue;
		// change over to a normal entity right at the point of impact
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GRAPPLE;

		G_SetOrigin( ent, v );
		G_SetOrigin( nent, v );

		ent->think = Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
		VectorCopy( ent->r.currentOrigin, ent->parent->client->ps.grapplePoint );

		trap_LinkEntity( ent );
		trap_LinkEntity( nent );

		return;
	}

	if ( !strcmp( ent->classname, "hook" ) ) {
		gentity_t	*nent;
		vec3_t		v;

		nent = G_Spawn();
		nent->classname = "G_MissileImpact()::hookLINE715";
		if ( other->takedamage && other->client ) {
			G_AddEvent( nent, EV_MISSILE_HIT, DirToByte( trace->plane.normal ) );
			nent->s.otherEntityNum = other->s.number;

			ent->enemy = other;

			v[0] = other->r.currentOrigin[0] + ( other->r.mins[0] + other->r.maxs[0] ) * 0.5;
			v[1] = other->r.currentOrigin[1] + ( other->r.mins[1] + other->r.maxs[1] ) * 0.5;
			v[2] = other->r.currentOrigin[2] + ( other->r.mins[2] + other->r.maxs[2] ) * 0.5;

			SnapVectorTowards( v, ent->s.pos.trBase );	// save net bandwidth
		} else {
			VectorCopy( trace->endpos, v );
			G_AddEvent( nent, EV_MISSILE_MISS, DirToByte( trace->plane.normal ) );
			ent->enemy = NULL;
		}

		SnapVectorTowards( v, ent->s.pos.trBase );	// save net bandwidth

		nent->freeAfterEvent = qtrue;
		// change over to a normal entity right at the point of impact
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GRAPPLE;

		G_SetOrigin( ent, v );
		G_SetOrigin( nent, v );

		ent->think = Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
		VectorCopy( ent->r.currentOrigin, ent->parent->client->ps.grapplePoint );

		trap_LinkEntity( ent );
		trap_LinkEntity( nent );

		return;
	}

	if ( !strcmp( ent->classname, "vengence" ) ) {
		gentity_t	*tent;

		tent = G_TempEntity( ent->r.currentOrigin, EV_KAMIKAZE );
		tent->s.otherEntityNum = other->s.number;
		tent->s.weapon = WP_ROCKET_LAUNCHER;
		tent->s.generic1 = ent->s.generic1;
		tent->s.eventParm = DirToByte( trace->plane.normal );

		ent->freeAfterEvent = qtrue;
		ent->s.eType = ET_GENERAL;

		SnapVectorTowards( trace->endpos, ent->s.pos.trBase );
		G_SetOrigin( ent, trace->endpos );

		if ( ent->splashDamage ) {
			if ( G_RadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
				other, ent->splashMethodOfDeath ) ) {
				if ( !hitClient ) {
					g_entities[ent->r.ownerNum].client->accuracy_hits++;
				}
			}
		}

		trap_LinkEntity( ent );
		return;
	}

	// is it cheaper in bandwidth to just remove this ent and create a new
	// one, rather than changing the missile into the explosion?
	if ( strcmp( ent->classname, "lavaball" ) != 0 ) {
		if ( other->takedamage && ( other->client || other->r.contents == CONTENTS_CORPSE ) ) {
			G_AddEvent( ent, EV_MISSILE_HIT, DirToByte( trace->plane.normal ) );
			ent->s.otherEntityNum = other->s.number;
		} else if ( trace->surfaceFlags & SURF_METALSTEPS ) {
			G_AddEvent( ent, EV_MISSILE_MISS_METAL, DirToByte( trace->plane.normal ) );
		} else {
			G_AddEvent( ent, EV_MISSILE_MISS, DirToByte( trace->plane.normal ) );
		}
	}

	ent->freeAfterEvent = qtrue;

	if ( !strcmp( ent->classname, "newbfg" ) ) {
		ent->s.generic1 = 1;
	}

	// change over to a normal entity right at the point of impact
	ent->s.eType = ET_GENERAL;

	SnapVectorTowards( trace->endpos, ent->s.pos.trBase );	// save net bandwidth

	G_SetOrigin( ent, trace->endpos );

	// splash damage (doesn't apply to person directly hit)
	if ( ent->splashDamage ) {
		if ( G_RadiusDamage( trace->endpos, ent->parent, ent->splashDamage, ent->splashRadius,
			other, ent->splashMethodOfDeath ) ) {
			if ( !hitClient ) {
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}
	}

	if ( !strcmp( ent->classname, "newbfg" ) ) {
		gentity_t	*tent;

		tent = G_TempEntity( ent->r.currentOrigin, EV_BFG_PARTICLE_BLAST );
		tent->s.eventParm = rand() & 255;
		tent->s.otherEntityNum = ent->s.number;
		tent->r.svFlags |= SVF_BROADCAST;
		G_SpawnBFGParticles( ent, tent->s.eventParm );
	}

	trap_LinkEntity( ent );
}

/*
================
G_RunMissile
================
*/
void G_RunMissile( gentity_t *ent ) {
	vec3_t	origin;
	trace_t	tr;
	int		passent;

	// get current position
	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );

	// if this missile bounced off an invulnerability sphere
	if ( ent->target_ent ) {
		passent = ent->target_ent->s.number;
	} else {
		// ignore interactions with the missile owner
		passent = ent->r.ownerNum;
	}

	if ( ent->s.pos.trDelta[2] > 0 ) {
		ent->s.groundEntityNum = 0;
	}

	if ( ent->s.groundEntityNum > 0 ) {
		if ( !&g_entities[ent->s.groundEntityNum].inuse ) {
			ent->s.groundEntityNum = 0;
		}
		VectorCopy( ent->r.currentOrigin, origin );
		origin[2] -= 1;
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->s.number, MASK_SOLID );
		if ( tr.fraction == 1.0 ) {
			ent->s.groundEntityNum = 0;
		}
	}

	if ( ent->s.groundEntityNum > 0 ) {
		G_RunThink( ent );
		VectorCopy( ent->r.currentOrigin, origin );
		origin[2] += 1;
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );
		if ( tr.fraction != 1 ) {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				G_FreeEntity( ent );
				return;
			}
			G_MissileImpact( ent, &tr );
			if ( ent->s.eType != ET_MISSILE ) {
				return;
			}
		}
		return;
	}

	// trace a line from the previous position to the current position
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );

	if ( tr.startsolid || tr.allsolid ) {
		// make sure the tr.entityNum is set to the entity we're stuck in
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, passent, ent->clipmask );
		tr.fraction = 0;
	} else {
		VectorCopy( tr.endpos, ent->r.currentOrigin );
	}

	trap_LinkEntity( ent );

	if ( tr.fraction != 1 ) {
		// never explode or bounce on sky
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			if ( ( g_dmflags.integer & DF_SKY_GRAPPLE ) && strcmp( ent->classname, "hook" ) == 0 ) {
			} else {
				// If grapple, reset owner
				if ( g_dmflags.integer & DF_OFFHAND_GRAPPLE ) {
					if ( ent->parent && ent->parent->client->hook == ent ) {
						ent->parent->client->hook = NULL;
						ent->parent->client->hookOut = qfalse;
						ent->parent->client->fireHeld = qfalse;
					}
				} else {
					if ( ent->parent && ent->parent->client && ent->parent->client->hook == ent ) {
						ent->parent->client->hook = NULL;
					}
				}
				G_FreeEntity( ent );
				return;
			}
		}
		G_MissileImpact( ent, &tr );
		if ( ent->s.eType != ET_MISSILE ) {
			return;		// exploded
		}
	}

	// check think function after bouncing
	G_RunThink( ent );
}

/*
=================
fire_grenade
=================
*/
gentity_t *fire_grenade( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "grenade";
	bolt->nextthink = level.time + 2500;
	bolt->think = G_ExplodeMissile;
	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_GRENADE_LAUNCHER;
	bolt->s.eFlags = EF_BOUNCE_HALF;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100;
	bolt->splashDamage = 100;
	bolt->splashRadius = 150;
	bolt->methodOfDeath = MOD_GRENADE;
	bolt->splashMethodOfDeath = MOD_GRENADE_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 700, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );			// save net bandwidth

	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
=================
fire_rocket
=================
*/
gentity_t *fire_rocket( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "rocket";
	bolt->nextthink = level.time + 15000;
	bolt->think = G_ExplodeMissile;
	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100;
	bolt->splashDamage = 100;
	bolt->splashRadius = 120;
	bolt->methodOfDeath = MOD_ROCKET;
	bolt->splashMethodOfDeath = MOD_ROCKET_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 900, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );			// save net bandwidth
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
=================
fire_plasma
=================
*/
gentity_t *fire_plasma( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "plasma";
	bolt->nextthink = level.time + 10000;
	bolt->think = G_ExplodeMissile;
	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_PLASMAGUN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 20;
	bolt->splashDamage = 15;
	bolt->splashRadius = 20;
	bolt->methodOfDeath = MOD_PLASMA;
	bolt->splashMethodOfDeath = MOD_PLASMA_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 2000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );			// save net bandwidth

	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
=================
fire_bfg
=================
*/
gentity_t *fire_bfg( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "bfg";
	bolt->nextthink = level.time + 10000;
	bolt->think = G_ExplodeMissile;
	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_BFG;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 100;
	bolt->splashDamage = 100;
	bolt->splashRadius = 120;
	bolt->methodOfDeath = MOD_BFG;
	bolt->splashMethodOfDeath = MOD_BFG_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 2000, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );			// save net bandwidth
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
=================
fire_newbfg
=================
*/
gentity_t *fire_newbfg( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "newbfg";
	bolt->nextthink = level.time + 10000;
	bolt->think = G_ExplodeMissile;
	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_BFG;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 200;
	bolt->splashDamage = 200;
	bolt->splashRadius = 100;
	bolt->methodOfDeath = MOD_BFG;
	bolt->splashMethodOfDeath = MOD_BFG_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;
	VectorSet( bolt->r.mins, -12, -12, -12 );
	VectorSet( bolt->r.maxs, 12, 12, 12 );
	bolt->s.generic1 = 1;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 600, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );			// save net bandwidth
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}

/*
================
G_BounceBFGParticle
================
*/
void G_BounceBFGParticle( gentity_t *ent, trace_t *trace, int num ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	BG_EvaluateTrajectoryDelta( &ent->shrapnel[num].pos, hitTime, velocity, (int)( g_gravity.integer * 0.5f ) );
	dot = DotProduct( velocity, trace->plane.normal );
	VectorMA( velocity, -2 * dot, trace->plane.normal, ent->shrapnel[num].pos.trDelta );

	VectorScale( ent->shrapnel[num].pos.trDelta, 0.75, ent->shrapnel[num].pos.trDelta );
	if ( trace->plane.normal[2] > 0.2 && VectorLength( ent->shrapnel[num].pos.trDelta ) < 40 ) {
		VectorClear( ent->shrapnel[num].pos.trDelta );
		VectorCopy( ent->shrapnel[num].origin, ent->shrapnel[num].pos.trBase );
		ent->shrapnel[num].pos.trType = TR_STATIONARY;
		ent->shrapnel[num].pos.trTime = 0;
		ent->shrapnel[num].pos.trDuration = 0;
		return;
	}

	VectorAdd( ent->shrapnel[num].origin, trace->plane.normal, ent->shrapnel[num].origin );
	VectorCopy( ent->shrapnel[num].origin, ent->shrapnel[num].pos.trBase );
	ent->shrapnel[num].pos.trTime = level.time;
}

/*
================
G_BFGParticleHitEvent
================
*/
void G_BFGParticleHitEvent( gentity_t *ent, int num, int owner, vec3_t origin ) {
	gentity_t	*te;

	te = G_TempEntity( origin, EV_BFG_PARTICLE_HIT );
	te->s.eventParm = num;
	te->s.otherEntityNum = owner;
	VectorCopy( origin, te->s.pos.trBase );
}

/*
================
G_BFGParticlesThink
================
*/
void G_BFGParticlesThink( gentity_t *ent ) {
	int			i;
	trace_t		tr;
	gentity_t	*other;
	int			passent;
	vec3_t		origin;
	vec3_t		mins, maxs;
	qboolean	hitClient = qfalse;
	int			dmg;
	int			quad;

	VectorSet( mins, -3, -3, -3 );
	VectorSet( maxs, 3, 3, 3 );

	if ( ent->parent->client->ps.powerups[PW_QUAD] ) {
		quad = g_quadfactor.value;
	} else {
		quad = 1;
	}
	dmg = 20 * quad;

	for ( i = 0; i < 125; i++ ) {
		if ( ent->shrapnel[i].hit ) {
			continue;
		}
		BG_EvaluateTrajectory( &ent->shrapnel[i].pos, level.time, origin, (int)( g_gravity.integer * 0.5f ) );
		passent = ent->r.ownerNum;

		trap_Trace( &tr, ent->shrapnel[i].origin, mins, maxs, origin, passent, MASK_SHOT );

		if ( tr.startsolid || tr.allsolid ) {
			trap_Trace( &tr, ent->shrapnel[i].origin, mins, maxs, ent->shrapnel[i].origin, passent, MASK_SHOT );
			tr.fraction = 0;
		} else {
			VectorCopy( tr.endpos, ent->shrapnel[i].origin );
		}

		if ( tr.fraction != 1 ) {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				ent->shrapnel[i].hit = qtrue;
				continue;
			}
			other = &g_entities[tr.entityNum];
			if ( !other->takedamage || ( other->s.eType != ET_PLAYER && !other->shootable && !other->client ) ) {
				G_BounceBFGParticle( ent, &tr, i );
			}
			if ( other->takedamage && ( other->s.eType == ET_PLAYER || other->shootable || other->client ) ) {
				vec3_t	velocity;

				if ( LogAccuracyHit( other, &g_entities[ent->r.ownerNum] ) && !hitClient ) {
					g_entities[ent->r.ownerNum].client->accuracy_hits++;
					hitClient = qtrue;
				}
				BG_EvaluateTrajectoryDelta( &ent->shrapnel[i].pos, level.time, velocity, g_gravity.integer );
				if ( VectorLength( velocity ) == 0 ) {
					velocity[2] = 1;
				}
				G_BFGParticleHitEvent( ent, i, ent->shrapnel[i].owner, ent->shrapnel[i].origin );
				ent->shrapnel[i].hit = qtrue;
				G_Damage( other, ent, &g_entities[ent->r.ownerNum], velocity, ent->shrapnel[i].origin, dmg, DAMAGE_NO_KNOCKBACK, MOD_BFG_PARTICLE );
			}
		}
	}

	if ( level.time < ent->timestamp ) {
		ent->nextthink = level.time + 50;
	} else {
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
	}
}

/*
================
G_SpawnBFGParticles
================
*/
void G_SpawnBFGParticles( gentity_t *ent, int seed ) {
	gentity_t	*thinker;
	int			i;
	vec3_t		dir;
	int			speed;

	thinker = G_Spawn();
	thinker->r.svFlags = SVF_USE_CURRENT_ORIGIN | SVF_NOCLIENT;
	thinker->classname = "bfg_thinker";
	thinker->nextthink = level.time + 50;
	thinker->think = G_BFGParticlesThink;
	thinker->parent = ent->parent;
	thinker->r.ownerNum = ent->parent->s.number;
	thinker->timestamp = level.time + 2500 + 50;
	VectorCopy( ent->r.currentOrigin, thinker->s.pos.trBase );
	VectorCopy( thinker->s.pos.trBase, thinker->r.currentOrigin );

	VectorClear( dir );
	for ( i = 0; i < 125; i++ ) {
		dir[0] = Q_crandom( &seed );
		dir[1] = Q_crandom( &seed );
		dir[2] = Q_crandom( &seed );
		speed = fabs( Q_crandom( &seed ) ) * 300 + 300;
		VectorNormalize( dir );

		thinker->shrapnel[i].owner = ent->s.number;
		thinker->shrapnel[i].pos.trType = TR_GRAVITY;
		thinker->shrapnel[i].pos.trTime = level.time;
		VectorCopy( thinker->s.pos.trBase, thinker->shrapnel[i].pos.trBase );
		VectorCopy( thinker->shrapnel[i].pos.trBase, thinker->shrapnel[i].origin );
		VectorScale( dir, speed, thinker->shrapnel[i].pos.trDelta );
		thinker->shrapnel[i].hit = qfalse;
	}

	trap_LinkEntity( thinker );
}

/*
================
G_NewBFGFlash
================
*/
void G_NewBFGFlash( gentity_t *ent ) {
	gentity_t	*target;
	vec3_t		dir;
	vec3_t		start, end;
	float		points;
	int			bfg_radius = 1000;
	float		dist;
	gentity_t	*te;

	target = NULL;
	while ( ( target = findradius( target, ent->r.currentOrigin, bfg_radius ) ) != NULL ) {
		if ( target == ent ) {
			continue;
		}
		if ( !target->client && !target->shootable ) {
			continue;
		}
		if ( target->s.eType == ET_INVISIBLE ) {
			continue;
		}
		if ( target == ent->parent ) {
			continue;
		}
		if ( !target->takedamage ) {
			continue;
		}
		if ( !visible( target, ent ) ) {
			continue;
		}
		if ( !visible( ent, ent->parent ) ) {
			continue;
		}
		if ( target->client->sess.sessionTeam == TEAM_SPECTATOR ) {
			continue;
		}

		VectorCopy( target->r.currentOrigin, end );
		VectorCopy( ent->r.currentOrigin, start );
		VectorSubtract( end, start, dir );
		dist = VectorLength( dir );
		points = 100 * ( 1.0 - sqrt( dist / bfg_radius ) );

		if ( ent->parent->damagefactor && ent->parent->isShooter ) {
			points *= ent->parent->damagefactor;
		}

		te = G_TempEntity( target->r.currentOrigin, EV_Q3BFG_FLASH );
		G_Damage( target, ent->parent, ent->parent, dir, target->r.currentOrigin, (int)points, 0, MOD_Q3BFG_FLASH );
	}
}

/*
=================
fire_grapple
=================
*/
gentity_t *fire_grapple( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*hook;

	VectorNormalize( dir );

	hook = G_Spawn();
	hook->classname = "hook";
	hook->nextthink = level.time + 100000;
	hook->think = Weapon_HookFree;
	hook->s.eType = ET_MISSILE;
	hook->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	hook->s.weapon = WP_GRAPPLING_HOOK;
	hook->r.ownerNum = self->s.number;
	hook->methodOfDeath = MOD_GRAPPLE;
	hook->clipmask = MASK_SHOT;
	hook->parent = self;
	hook->hookDamageTime = level.time;
	hook->target_ent = NULL;

	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;		// move a bit on the very first frame
	hook->s.otherEntityNum = self->s.number; // use to match beam in client
	VectorCopy( start, hook->s.pos.trBase );
	VectorScale( dir, g_hookthrow.integer, hook->s.pos.trDelta );
	SnapVector( hook->s.pos.trDelta );			// save net bandwidth
	VectorCopy( start, hook->r.currentOrigin );

	self->client->hook = hook;

	return hook;
}

/*
================
G_RunGenericMissile
================
*/
void G_RunGenericMissile( gentity_t *ent ) {
	vec3_t	origin;
	trace_t	tr;
	int		passent;

	// get current position
	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );

	if ( !ent->vengTarget->client->pers.connected ) {
		ent->vengState = 2;
	}

	// if this missile bounced off an invulnerability sphere
	if ( ent->target_ent ) {
		passent = ent->target_ent->s.number;
	} else {
		// ignore interactions with the missile owner
		passent = ent->r.ownerNum;
	}

	// trace a line from the previous position to the current position
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );

	if ( tr.startsolid || tr.allsolid ) {
		// make sure the tr.entityNum is set to the entity we're stuck in
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, passent, ent->clipmask );
		tr.fraction = 0;
	} else {
		VectorCopy( tr.endpos, ent->r.currentOrigin );
	}

	trap_LinkEntity( ent );

	if ( ent->vengState == 1 ) {
		tr.fraction = 0.5f;
		tr.entityNum = ent->vengTarget->s.number;
	}
	if ( ent->vengState == 2 ) {
		tr.fraction = 0.5f;
		tr.entityNum = ENTITYNUM_NONE;
	}

	if ( tr.fraction != 1 ) {
		// never explode or bounce on sky
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			// If grapple, reset owner
			if ( ent->parent && ent->parent->client && ent->parent->client->hook == ent ) {
				ent->parent->client->hook = NULL;
			}
			ent->parent->client->ps.eFlags &= ~EF_KAMIKAZE;
			G_FreeEntity( ent );
			return;
		}
		G_MissileImpact( ent, &tr );
		if ( ent->s.eType != ET_VENGEANCEMISSILE ) {
			return;		// exploded
		}
	}

	// check think function after bouncing
	G_RunThink( ent );
}

/*
================
Vengeance_SkullSpawner
================
*/
void Vengeance_SkullSpawner( gentity_t *ent ) {
	gentity_t	*skull;

	skull = fire_vengeance( ent->parent, ent->r.currentOrigin, ent->r.currentAngles, ent->vengTarget );
}

/*
================
Vengeance_Think
================
*/
void Vengeance_Think( gentity_t *ent ) {
	vec3_t		dir, newdir;
	gentity_t	*target;
	float		dist;

	target = ent->vengTarget;
	ent->parent->client->respawnTime = level.time + 1700;

	if ( ent->vengExpireTime <= level.time ) {
		ent->parent->client->ps.eFlags &= ~EF_KAMIKAZE;
		G_ExplodeMissile( ent );
	}

	VectorSubtract( target->r.currentOrigin, ent->r.currentOrigin, dir );
	dir[2] += 16;
	dist = VectorLength( dir );
	if ( dist <= 48 && target->s.eType != ET_INVISIBLE ) {
		ent->vengState = 1;
	}

	VectorNormalize( dir );
	VectorAdd( dir, ent->r.currentAngles, newdir );
	VectorNormalize( newdir );
	VectorScale( newdir, 1.85f, newdir );
	VectorAdd( newdir, ent->r.currentAngles, newdir );
	VectorNormalize( newdir );

	VectorCopy( newdir, ent->r.currentAngles );
	VectorCopy( newdir, ent->s.angles );
	VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
	VectorScale( newdir, 700, ent->s.pos.trDelta );
	ent->s.pos.trTime = level.time;
	SnapVector( ent->s.pos.trDelta );

	ent->nextthink = level.time + 100;
}

/*
================
Vengeance_Die
================
*/
void Vengeance_Die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod ) {
	if ( inflictor == self ) {
		return;
	}
	self->vengTarget = self;
	self->takedamage = qfalse;
	self->vengState = 1;
}

/*
================
fire_vengeance
================
*/
gentity_t *fire_vengeance( gentity_t *self, vec3_t start, vec3_t dir, gentity_t *target ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "vengence";
	bolt->vengTarget = target;
	bolt->vengExpireTime = level.time + 45000;
	bolt->health = 60;
	bolt->takedamage = qtrue;
	bolt->die = Vengeance_Die;
	bolt->r.contents = CONTENTS_BODY;
	bolt->s.generic1 = self->s.clientNum;
	bolt->shootable = qtrue;
	VectorSet( bolt->r.mins, -10, -10, -10 );
	VectorSet( bolt->r.maxs, 10, 10, 10 );
	VectorCopy( bolt->r.mins, bolt->r.absmin );
	VectorCopy( bolt->r.maxs, bolt->r.absmax );
	bolt->vengState = 0;
	bolt->nextthink = level.time;
	bolt->think = Vengeance_Think;
	bolt->s.eType = ET_VENGEANCEMISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 400;
	bolt->splashDamage = 300;
	bolt->splashRadius = 300;
	bolt->methodOfDeath = MOD_VENGEANCE;
	bolt->splashMethodOfDeath = MOD_VENGEANCE_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->target_ent = NULL;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 700, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );
	VectorCopy( dir, bolt->r.currentAngles );
	VectorCopy( dir, bolt->s.angles );

	return bolt;
}

/*
================
G_RunVengeanceMissile
================
*/
void G_RunVengeanceMissile( gentity_t *ent ) {
	vec3_t	origin;
	trace_t	tr;
	int		passent;

	// get current position
	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin, g_gravity.integer );

	// if this missile bounced off an invulnerability sphere
	if ( ent->target_ent ) {
		passent = ent->target_ent->s.number;
	} else {
		// ignore interactions with the missile owner
		passent = ent->r.ownerNum;
	}

	// trace a line from the previous position to the current position
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask );

	if ( tr.startsolid || tr.allsolid ) {
		// make sure the tr.entityNum is set to the entity we're stuck in
		trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, passent, ent->clipmask );
		tr.fraction = 0;
	} else {
		VectorCopy( tr.endpos, ent->r.currentOrigin );
	}

	trap_LinkEntity( ent );

	if ( tr.fraction != 1 ) {
		// never explode or bounce on sky
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			if ( ( g_dmflags.integer & DF_SKY_GRAPPLE ) && strcmp( ent->classname, "hook" ) == 0 ) {
			} else {
				// If grapple, reset owner
				if ( g_dmflags.integer & DF_OFFHAND_GRAPPLE ) {
					if ( ent->parent && ent->parent->client->hook == ent ) {
						ent->parent->client->hook = NULL;
						ent->parent->client->hookOut = qfalse;
						ent->parent->client->fireHeld = qfalse;
					}
				} else {
					if ( ent->parent && ent->parent->client && ent->parent->client->hook == ent ) {
						ent->parent->client->hook = NULL;
					}
				}
				G_FreeEntity( ent );
				return;
			}
		}
		G_MissileImpact( ent, &tr );
		if ( ent->s.eType != ET_GENERICMISSILE1 ) {
			return;		// exploded
		}
	}

	// check think function after bouncing
	G_RunThink( ent );
}

/*
================
fire_lavaball
================
*/
gentity_t *fire_lavaball( gentity_t *self, vec3_t start, vec3_t dir ) {
	gentity_t	*bolt;

	VectorNormalize( dir );

	bolt = G_Spawn();
	bolt->classname = "lavaball";
	bolt->nextthink = 0;
	bolt->s.eType = ET_GENERICMISSILE1;
	bolt->s.weapon = WP_ROCKET_LAUNCHER;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->r.ownerNum = self->s.number;
	bolt->parent = self;
	bolt->damage = 20;
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_LAVABALL;
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_GRAVITY;
	bolt->s.pos.trTime = level.time;
	VectorCopy( start, bolt->s.pos.trBase );
	VectorScale( dir, 500, bolt->s.pos.trDelta );
	SnapVector( bolt->s.pos.trDelta );
	VectorCopy( start, bolt->r.currentOrigin );

	return bolt;
}
