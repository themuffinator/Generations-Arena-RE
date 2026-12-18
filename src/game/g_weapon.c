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
// g_weapon.c
// perform the server side effects of a weapon firing

#include "g_local.h"

static	float	s_quadFactor = 1.0f;
static	vec3_t	forward, right, up;
static	vec3_t	muzzle;

void CalcMuzzlePoint2( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up, float offsetU, float offsetR, vec3_t muzzlePoint );
void CalcMuzzlePointSafe( gentity_t *ent, vec3_t forward, float dist, vec3_t muzzlePoint );

/*
================
G_IsMissile
================
*/
qboolean G_IsMissile( int eType ) {
	if ( eType == ET_EARTHMISSILE || eType == ET_DOOMMISSILE || eType == ET_SLIPGATEMISSILE ||
		eType == ET_STROGGMISSILE || eType == ET_MISSILE || eType == ET_GENERICMISSILE1 ||
		eType == ET_VENGEANCEMISSILE ) {
		return qtrue;
	}
	return qfalse;
}

/*
================
G_CheckGround
================
*/
void G_CheckGround( gentity_t *ent ) {
	vec3_t	point;
	trace_t	tr;

	VectorCopy( ent->s.pos.trBase, point );
	point[2] -= 1;
	trap_Trace( &tr, ent->s.pos.trBase, ent->r.mins, ent->r.maxs, point, ent->s.number, MASK_SOLID );
	if ( tr.fraction == 1.0f ) {
		ent->s.groundEntityNum = -1;
	} else {
		ent->s.groundEntityNum = tr.entityNum;
	}
}

/*
================
G_ProjectSource
================
*/
void G_ProjectSource( gentity_t *ent, vec3_t point, vec3_t distance, vec3_t forward, vec3_t right, vec3_t result ) {
	vec3_t	_distance;
	int		passent;
	int		unused = 0;
	trace_t	tr;

	VectorCopy( distance, _distance );
	if ( ent->client->ps.stats[STAT_PLAYERCLASS] == CLASS_STROGG ) {
		if ( ent->client->pers.hand == 1 ) {
			_distance[1] *= -1;
		} else if ( ent->client->pers.hand >= 2 ) {
			_distance[1] = 0;
		}
	}

	passent = ent->s.number;

	result[0] = point[0] + forward[0] * _distance[0] + right[0] * _distance[1];
	result[1] = point[1] + forward[1] * _distance[0] + right[1] * _distance[1];
	result[2] = point[2] + forward[2] * _distance[0] + right[2] * _distance[1] + _distance[2];
	SnapVector( result );
}

/*
================
G_BounceProjectile
================
*/
void G_BounceProjectile( vec3_t start, vec3_t impact, vec3_t dir, vec3_t endout ) {
	vec3_t	v, newv;
	float	dot;

	VectorSubtract( impact, start, v );
	dot = DotProduct( v, dir );
	VectorMA( v, -2 * dot, dir, newv );

	VectorNormalize( newv );
	VectorMA( impact, 8192, newv, endout );
}

/*
======================================================================

SHOTGUN

======================================================================
*/

/*
================
ShotgunPellet
================
*/
qboolean ShotgunPellet( vec3_t start, vec3_t end, gentity_t *ent, int damage, int mod ) {
	trace_t		tr;
	int			i, passent;
	gentity_t	*traceEnt;
	vec3_t		tr_start, tr_end;

	passent = ent->s.number;
	VectorCopy( start, tr_start );
	VectorCopy( end, tr_end );
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, tr_start, NULL, NULL, tr_end, passent, MASK_SHOT );
		traceEnt = &g_entities[tr.entityNum];

		// send bullet impact
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return qfalse;
		}

		if ( traceEnt->takedamage ) {
			damage *= s_quadFactor;
			if ( ent->damagefactor && ent->isShooter ) {
				damage *= ent->damagefactor;
			}
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, mod );
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				return qtrue;
			}
		}
		return qfalse;
	}
	return qfalse;
}

/*
================
ShotgunPattern
================
*/
void ShotgunPattern( vec3_t origin, vec3_t origin2, int seed, gentity_t *ent, int spreadH, int spreadV, int count, int damage, int mod ) {
	int			i;
	float		r, u;
	vec3_t		end;
	vec3_t		forward, right, up;
	int			oldScore;
	qboolean	hitClient = qfalse;
	vec3_t		start;

	// derive the right and up vectors from the forward vector, because
	// the client won't have any other information
	AngleVectors( origin2, forward, right, up );

	oldScore = ent->client->ps.persistant[PERS_SCORE];

	VectorMA( origin, -12, forward, start );

	// generate the "random" spread pattern
	for ( i = 0; i < count; i++ ) {
		r = Q_crandom( &seed ) * spreadH * 16;
		u = Q_crandom( &seed ) * spreadV * 16;
		VectorMA( origin, 8192 * 16, forward, end );
		VectorMA( end, r, right, end );
		VectorMA( end, u, up, end );
		if ( ShotgunPellet( start, end, ent, damage, mod ) && !hitClient ) {
			hitClient = qtrue;
			ent->client->accuracy_hits++;
		}
	}
}

/*
================
weapon_supershotgun_fire
================
*/
void weapon_supershotgun_fire( gentity_t *ent, vec3_t angles, int spreadH, int spreadV, int count, int damage, int offsetR, int offsetU, int offsetAng, int barrels, int mod, int event, int dual ) {
	gentity_t	*tent;
	int			i;
	int			side;
	vec3_t		ang;
	gentity_t	*tent2;
	vec3_t		ang2;
	vec3_t		muzzle2;

	VectorCopy( angles, ang );
	AngleVectors( ang, forward, right, up );

	if ( ent->isShooter ) {
		offsetU = 0;
		if ( ent->s.eType == ET_STROGG_SHOOTER ) {
			offsetR = 0;
		}
	}

	if ( !dual ) {
		if ( !ent->isShooter && ent->client->ps.stats[STAT_PLAYERCLASS] == CLASS_STROGG ) {
			if ( ent->client->ps.weapon == WP_LIGHTNING ) {
				vec3_t	offset;
				float	r, u;

				r = 7 + crandom() * 4;
				u = crandom() * 4;
				offset[0] = 0;
				offset[1] = r;
				offset[2] = u + ent->client->ps.viewheight - 8;
				G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
			} else {
				vec3_t	offset;

				offset[0] = 0;
				offset[1] = 8;
				offset[2] = ent->client->ps.viewheight - 8;
				G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
			}
		} else if ( !ent->isShooter && ent->client->ps.stats[STAT_PLAYERCLASS] == CLASS_SLIPGATE ) {
			vec3_t	offset;

			offset[1] = offset[0] = 0;
			offset[2] = ent->client->ps.viewheight - 6;
			G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
		} else {
			CalcMuzzlePoint2( ent, forward, right, up, offsetU, offsetR, muzzle );
		}

		if ( barrels > 1 ) {
			VectorCopy( muzzle, muzzle2 );
			VectorCopy( ang, ang2 );
			ang[1] += offsetAng;
			ang2[1] -= offsetAng;
		}

		// send shotgun blast
		tent = G_TempEntity( muzzle, event );
		VectorCopy( ang, tent->s.origin2 );
		SnapVector( tent->s.origin2 );

		tent->s.eventParm = rand() & 255;		// seed for spread pattern
		tent->s.otherEntityNum = ent->s.number;
		if ( ent->isShooter ) {
			tent->s.weapon = ent->s.weapon;
		} else {
			tent->s.weapon = ent->client->ps.weapon;
		}

		ShotgunPattern( tent->s.pos.trBase, tent->s.origin2, tent->s.eventParm, ent, spreadH, spreadV, count, damage, mod );

		if ( barrels > 1 ) {
			tent2 = G_TempEntity( muzzle2, event );
			VectorCopy( ang2, tent2->s.origin2 );
			SnapVector( tent->s.origin2 );

			tent2->s.eventParm = rand() & 255;
			tent2->s.otherEntityNum = ent->s.number;
			if ( ent->isShooter ) {
				tent2->s.weapon = ent->s.weapon;
			} else {
				tent2->s.weapon = ent->client->ps.weapon;
			}

			ShotgunPattern( tent2->s.pos.trBase, tent2->s.origin2, tent2->s.eventParm, ent, spreadH, spreadV, count, damage, mod );
		}
	} else {
		side = offsetR;
		for ( i = 0; i < 2; i++ ) {
			CalcMuzzlePoint2( ent, forward, right, up, 0, side, muzzle );
			side *= -1;

			tent = G_TempEntity( muzzle, event );
			VectorCopy( ang, tent->s.origin2 );
			SnapVector( tent->s.origin2 );

			tent->s.eventParm = rand() & 255;
			tent->s.otherEntityNum = ent->s.number;
			if ( ent->isShooter ) {
				tent->s.weapon = ent->s.weapon;
			} else {
				tent->s.weapon = ent->client->ps.weapon;
			}

			ShotgunPattern( tent->s.pos.trBase, tent->s.origin2, tent->s.eventParm, ent, spreadH, spreadV, count, damage, mod );
		}
	}
}

/*
======================================================================

GAUNTLET

======================================================================
*/

void Weapon_Gauntlet( gentity_t *ent ) {

}

/*
===============
CheckGauntletAttack
===============
*/
qboolean CheckGauntletAttack( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			damage;

	// set aiming directions
	AngleVectors( ent->client->ps.viewangles, forward, right, up );

	CalcMuzzlePoint( ent, forward, right, up, muzzle );

	VectorMA( muzzle, 32, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	trap_Trace( &tr, muzzle, NULL, NULL, end, ent->s.number, MASK_SHOT );
	if ( tr.surfaceFlags & SURF_NOIMPACT ) {
		return qfalse;
	}

	traceEnt = &g_entities[tr.entityNum];

	// send blood impact
	if ( traceEnt->takedamage && ( traceEnt->client || traceEnt->r.contents == CONTENTS_CORPSE ) ) {
		tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
		tent->s.otherEntityNum = traceEnt->s.number;
		tent->s.eventParm = DirToByte( tr.plane.normal );
		tent->s.weapon = ent->s.weapon;
	}

	if ( !traceEnt->takedamage ) {
		return qfalse;
	}

	if ( ent->client->ps.powerups[PW_QUAD] ) {
		G_AddEvent( ent, EV_POWERUP_QUAD, 0 );
		s_quadFactor = g_quadfactor.value;
	} else {
		s_quadFactor = 1;
	}

	damage = 50 * s_quadFactor;
	G_Damage( traceEnt, ent, ent, forward, tr.endpos,
		damage, 0, MOD_GAUNTLET );

	return qtrue;
}

/*
======================================================================

MACHINEGUN

======================================================================
*/

/*
======================
SnapVectorTowards

Round a vector to integers for more efficient network
transmission, but make sure that it rounds towards a given point
rather than blindly truncating.  This prevents it from truncating
into a wall.
======================
*/
void SnapVectorTowards( vec3_t v, vec3_t to ) {
	int		i;

	for ( i = 0; i < 3; i++ ) {
		if ( to[i] <= v[i] ) {
			v[i] = (int)v[i];
		} else {
			v[i] = (int)v[i] + 1;
		}
	}
}

#define MACHINEGUN_SPREAD		200
#define	MACHINEGUN_DAMAGE		7
#define	MACHINEGUN_TEAM_DAMAGE	5		// wimpier MG in teamplay

void Bullet_Fire( gentity_t *ent, float spread, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spread * 16;
	r = cos( r ) * crandom() * spread * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		// snap the endpos to integers, but nudged towards the line
		SnapVectorTowards( tr.endpos, muzzle );

		// send bullet impact
		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_MACHINEGUN );
		}
		break;
	}
}

/*
======================================================================

GRENADE LAUNCHER

======================================================================
*/

void weapon_grenadelauncher_fire( gentity_t *ent ) {
	gentity_t	*m;

	// extra vertical velocity
	forward[2] += 0.2f;
	VectorNormalize( forward );

	m = fire_grenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

ROCKET

======================================================================
*/

void Weapon_RocketLauncher_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_rocket( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

LIGHTNING GUN

======================================================================
*/

void Weapon_LightningFire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			damage, i, passent;

	damage = 8 * s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	VectorMA( muzzle, LIGHTNING_RANGE, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_LIGHTNING );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_MISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}

		break;
	}
}

/*
======================================================================

RAILGUN

======================================================================
*/

/*
=================
weapon_railgun_fire
=================
*/
#define	MAX_RAIL_HITS	4
void weapon_railgun_fire( gentity_t *ent ) {
	vec3_t		end;
	trace_t		trace;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			damage;
	int			i;
	int			hits;
	int			unlinked;
	int			passent;
	gentity_t	*unlinkedEntities[MAX_RAIL_HITS];

	damage = 100 * s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	VectorMA( muzzle, 8192, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	// trace only against the solids, so the railgun will go through people
	unlinked = 0;
	hits = 0;
	passent = ent->s.number;
	do {
		trap_Trace( &trace, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( trace.entityNum >= ENTITYNUM_MAX_NORMAL ) {
			break;
		}
		traceEnt = &g_entities[trace.entityNum];
		if ( traceEnt->takedamage ) {
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				hits++;
			}
			G_Damage( traceEnt, ent, ent, forward, trace.endpos, damage, 0, MOD_RAILGUN );
		}
		if ( trace.contents & CONTENTS_SOLID ) {
			break;		// we hit something solid enough to stop the beam
		}
		// unlink this entity, so the next trace will go past it
		trap_UnlinkEntity( traceEnt );
		unlinkedEntities[unlinked] = traceEnt;
		unlinked++;
	} while ( unlinked < MAX_RAIL_HITS );

	// link back in any entities we unlinked
	for ( i = 0; i < unlinked; i++ ) {
		trap_LinkEntity( unlinkedEntities[i] );
	}

	// the final trace endpos will be the terminal point of the rail trail

	// snap the endpos to integers to save net bandwidth, but nudged towards the line
	SnapVectorTowards( trace.endpos, muzzle );

	// send railgun beam effect
	tent = G_TempEntity( trace.endpos, EV_RAILTRAIL );

	// set player number for custom colors on the railtrail
	tent->s.clientNum = ent->s.clientNum;

	VectorCopy( muzzle, tent->s.origin2 );
	// move origin a bit to come closer to the drawn gun muzzle
	VectorMA( tent->s.origin2, 4, right, tent->s.origin2 );
	VectorMA( tent->s.origin2, -1, up, tent->s.origin2 );

	// no explosion at end if SURF_NOIMPACT, but still make the trail
	if ( trace.surfaceFlags & SURF_NOIMPACT ) {
		tent->s.eventParm = 255;	// don't make the explosion at the end
	} else {
		tent->s.eventParm = DirToByte( trace.plane.normal );
	}
	tent->s.clientNum = ent->s.clientNum;

	if ( ent->isShooter ) {
		tent->s.generic1 = 1;
	}

	if ( !ent->isShooter ) {
		// give the shooter a reward sound if they have made two railgun hits in a row
		if ( hits == 0 ) {
			// complete miss
			ent->client->accurateCount = 0;
		} else {
			// check for "impressive" reward sound
			ent->client->accurateCount += hits;
			if ( ent->client->accurateCount >= 2 ) {
				ent->client->accurateCount -= 2;
				ent->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
				// add the sprite over the player's head
				ent->client->ps.eFlags &= ~( EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
				ent->client->ps.eFlags |= EF_AWARD_IMPRESSIVE;
				ent->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			ent->client->accuracy_hits++;
		}
	}
}

/*
======================================================================

PLASMA GUN

======================================================================
*/

void Weapon_Plasmagun_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_plasma( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

BFG

======================================================================
*/

void BFG_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_bfg( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void NewBFG_Fire( gentity_t *ent ) {
	gentity_t	*m;

	CalcMuzzlePointSafe( ent, forward, 12, muzzle );
	m = fire_newbfg( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

EARTH WEAPONS

======================================================================
*/

void Weapon_Knife_Fire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			damage, i, passent;
	vec3_t		mins, maxs;
	gentity_t	*te;

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;

	damage = 30 * s_quadFactor;
	passent = ent->s.number;

	VectorMA( muzzle, 64, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			if ( ent->client->ps.powerups[PW_BERSERKER] ) {
				te = G_TempEntity( tr.endpos, EV_POWERUP_BERSERKER );
				te->s.otherEntityNum = ent->s.number;
			}
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_EARTH_KNIFE );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_MISSILEMISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		}

		break;
	}
}

void EarthBullet_Fire( gentity_t *ent, float spread, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spread * 16;
	r = cos( r ) * crandom() * spread * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		SnapVectorTowards( tr.endpos, muzzle );

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_EARTH_LUGER );
		}
		break;
	}
}

void EarthMG_Fire( gentity_t *ent, float spreadH, float spreadV, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spreadV * 16;
	r = cos( r ) * crandom() * spreadH * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		SnapVectorTowards( tr.endpos, muzzle );

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_EARTH_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_EARTH_MACHINEGUN );
		}
		break;
	}
}

void Weapon_Mortar_Fire( gentity_t *ent ) {
	gentity_t	*m;

	VectorNormalize( forward );

	m = fire_mortar( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_EarthRifle_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_earthrifle( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_Flamethrower_Fire( gentity_t *ent ) {
	int			i;
	trace_t		tr;
	vec3_t		delta;
	gentity_t	*traceEnt;
	vec3_t		spawnPos;
	vec3_t		end;
	int			rad;
	int			dmg;
	vec3_t		mins, maxs;
	int			loop;
	int			passent;
	qboolean	inWater = qfalse;
	gentity_t	*m;
	vec3_t		vel;
	vec3_t		halfVel;

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;

	if ( !ent->isShooter ) {
		CalcMuzzlePoint2( ent, forward, right, up, -8, 0, muzzle );
	}

	if ( ent->isShooter ) {
		if ( trap_PointContents( muzzle, -1 ) & ( CONTENTS_WATER | CONTENTS_SLIME ) ) {
			return;
		}
	} else if ( trap_PointContents( muzzle, -1 ) & MASK_WATER ) {
		return;
	}

	passent = ent->s.number;
	VectorMA( muzzle, 132, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	for ( loop = 0; loop < 10; loop++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_WATER );
		if ( tr.fraction < 1.0f ) {
			inWater = qtrue;
		} else {
			inWater = qfalse;
		}
		VectorCopy( tr.endpos, end );

		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );
		for ( i = 0; i < 3; i++ ) {
			delta[i] = tr.endpos[i] - muzzle[i];
		}

		VectorCopy( tr.endpos, spawnPos );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			VectorMA( tr.endpos, -32, forward, spawnPos );
			continue;
		} else {
			inWater = qfalse;
		}
		VectorCopy( tr.endpos, spawnPos );
		traceEnt = &g_entities[tr.entityNum];
		rad = (int)( ( 1.0f - ( VectorLength( delta ) / 132.0f ) ) * 16.0f + 8.0f );
		dmg = (int)( ( rad / 2 ) * s_quadFactor );
		if ( ent->damagefactor && ent->isShooter ) {
			dmg *= ent->damagefactor;
		}
		if ( G_RadiusDamage( tr.endpos, ent, dmg, rad, NULL, MOD_EARTH_FLAMETHROWER ) ) {
			ent->client->accuracy_hits++;
		}
		if ( traceEnt->takedamage && traceEnt->client ) {
			if ( traceEnt == ent || !OnSameTeam( traceEnt, ent ) || g_friendlyFire.integer ) {
				if ( !bg_events[traceEnt->client->ps.clientNum].singeHit ) {
					bg_events[traceEnt->client->ps.clientNum].singeTime = level.time;
					bg_events[traceEnt->client->ps.clientNum].singeHit = 1;
				}
			}
		}
		break;
	}

	VectorCopy( ent->client->ps.velocity, vel );
	VectorScale( vel, 0.5f, halfVel );
	forward[2] += 0.1f;
	VectorNormalize( forward );

	if ( !inWater ) {
		VectorMA( spawnPos, -16, forward, spawnPos );
		m = fire_earthflame( ent, spawnPos, forward );
		m->damage *= s_quadFactor;
		m->splashDamage *= s_quadFactor;
		m->s.generic1 = 1;

		if ( ent->isShooter ) {
			if ( ent->speed ) {
				VectorScale( forward, ent->speed, m->s.pos.trDelta );
				SnapVector( m->s.pos.trDelta );
			}
			if ( ent->damagefactor ) {
				m->damage *= ent->damagefactor;
				m->splashDamage *= ent->damagefactor;
			}
		} else {
			VectorAdd( m->s.pos.trDelta, halfVel, m->s.pos.trDelta );
		}
	}
}

void Weapon_EarthHandGrenade_Fire( gentity_t *ent ) {
	vec3_t		end;
	gentity_t	*m;

	if ( !ent->isShooter ) {
		VectorMA( muzzle, 64, forward, end );
		VectorMA( end, 15, up, end );
		VectorSubtract( end, muzzle, forward );
	}

	m = fire_earthhandgrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_EarthBlownHandGrenade_Fire( gentity_t *ent ) {
	vec3_t		end;
	gentity_t	*m;

	if ( !ent->isShooter ) {
		VectorMA( muzzle, 64, forward, end );
		VectorMA( end, 15, up, end );
		VectorSubtract( end, muzzle, forward );
	}

	m = fire_earthblownshrapnelgrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

DOOM WEAPONS

======================================================================
*/

void Weapon_Fist_Fire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			damage, i, passent;
	vec3_t		mins, maxs;
	gentity_t	*te;

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;

	damage = 15 * s_quadFactor;

	VectorMA( muzzle, 64, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			if ( ent->client->ps.powerups[PW_BERSERKER] ) {
				te = G_TempEntity( tr.endpos, EV_POWERUP_BERSERKER );
				te->s.otherEntityNum = ent->s.number;
			}
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_FIST );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_MISSILEMISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		}

		break;
	}
}

void Weapon_Chainsaw_Fire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			i;
	vec3_t		dir;
	vec3_t		mins, maxs;
	int			passent;
	int			yaw;
	float		r;
	int			damage;
	float		u;

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;

	damage = ( ( ( rand() % 10 ) * 2 + 2 ) * s_quadFactor ) / 2;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	CalcMuzzlePoint2( ent, forward, right, up, -4, 0, muzzle );

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * 2;
	r = cos( r ) * crandom() * 8;

	VectorMA( muzzle, 64, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_CHAINSAW );

			if ( traceEnt->shootable || traceEnt->client || traceEnt->s.eType == ET_PLAYER ) {
				VectorSubtract( traceEnt->r.currentOrigin, ent->r.currentOrigin, dir );
				VectorNormalize( dir );
				vectoangles( dir, dir );
				yaw = ANGLE2SHORT( dir[YAW] );
				yaw += ( rand() % 10 ) - 5;
				ent->client->ps.delta_angles[YAW] = yaw - ent->client->pers.cmd.angles[YAW];
				VectorCopy( dir, ent->s.angles );
				VectorCopy( ent->s.angles, ent->client->ps.viewangles );
			}
		}

		if ( traceEnt->takedamage && ( ent->shootable || ent->client || ent->s.eType == ET_PLAYER ) ) {
			tent = G_TempEntity( tr.endpos, EV_DOOMSAW_HITFLESH );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_DOOMSAW_MISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		}

		break;
	}
}

void DoomBullet_Fire( gentity_t *ent, float spread, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spread * 16;
	r = cos( r ) * crandom() * spread * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		SnapVectorTowards( tr.endpos, muzzle );

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_DOOM_PISTOL );
		}
		break;
	}
}

void DoomChaingun_Fire( gentity_t *ent, float spread, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spread * 3;
	r = cos( r ) * crandom() * spread * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		SnapVectorTowards( tr.endpos, muzzle );

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_DOOM_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_DOOM_CHAINGUN );
		}
		break;
	}
}

void Weapon_DoomRocket_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_doomrocket( ent, muzzle, forward );
	m->damage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_DoomPlasma_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		CalcMuzzlePoint2( ent, forward, right, up, -14, 0, muzzle );
	}

	m = fire_doomplasma( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_BFG9000_Fire( gentity_t *ent, vec3_t angles ) {
	gentity_t	*m;

	if ( ent->isShooter ) {
		CalcMuzzlePointSafe( ent, forward, 30, muzzle );
	}

	m = fire_bfg9000( ent, muzzle, forward );
	VectorCopy( angles, m->bfgAngles );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

qboolean DoomBFG_TraceRay( vec3_t start, vec3_t end, gentity_t *ent ) {
	vec3_t		dir;
	gentity_t	*traceEnt;
	vec3_t		tr_end;
	vec3_t		mins, maxs;
	trace_t		tr;
	int			passent;
	vec3_t		tr_start;
	int			damage;
	gentity_t	*tent;
	vec3_t		unused;

	mins[0] = -12;
	mins[1] = -12;
	mins[2] = -12;
	maxs[0] = 12;
	maxs[1] = 12;
	maxs[2] = 12;

	passent = ent->s.number;
	VectorCopy( start, tr_start );

	VectorSubtract( end, start, dir );
	VectorNormalize( dir );
	VectorMA( start, 1024, dir, tr_end );

	trap_Trace( &tr, tr_start, mins, maxs, tr_end, passent, MASK_SHOT );
	traceEnt = &g_entities[tr.entityNum];

	if ( tr.surfaceFlags & SURF_NOIMPACT ) {
		return qfalse;
	}

	if ( traceEnt->bfgHits >= 8 ) {
		return qfalse;
	}

	if ( traceEnt->takedamage ) {
		if ( bg_events[traceEnt->client->ps.clientNum].weaponState != 1 ) {
			tent = G_TempEntity( traceEnt->r.currentOrigin, EV_DOOM_BFG_FLASH );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
			bg_events[traceEnt->client->ps.clientNum].weaponState = 1;
		}
		traceEnt->bfgHits++;
		damage = 30 * s_quadFactor;
		if ( ent->damagefactor && ent->isShooter ) {
			damage *= ent->damagefactor;
		}
		G_Damage( traceEnt, ent, ent, dir, tr.endpos,
			damage, 0, MOD_BFG9000_FLASH );
		if ( LogAccuracyHit( traceEnt, ent ) ) {
			return qtrue;
		}
	}
	return qfalse;
}

void DoomBFG_Cone( vec3_t origin, vec3_t angles, gentity_t *ent ) {
	float		u;
	vec3_t		end;
	int			j;
	vec3_t		colEnd;
	vec3_t		up;
	gentity_t	*other;
	int			v;
	float		vAng;
	qboolean	hitClient = qfalse;
	vec3_t		start;
	float		r;
	vec3_t		baseEnd;
	vec3_t		right;
	int			h;
	float		hAng;
	int			clientNum;
	vec3_t		forward;
	int			oldScore;

	AngleVectors( angles, forward, right, up );
	oldScore = ent->client->ps.persistant[PERS_SCORE];

	hAng = -45.0f;
	VectorNormalize( forward );
	VectorMA( origin, 1000, forward, baseEnd );
	VectorMA( origin, -12, forward, start );

	for ( h = 0; h < 21; h++ ) {
		r = tan( hAng * M_PI / 180.0f ) * 1000.0f;
		VectorMA( baseEnd, r, right, colEnd );
		vAng = -45.0f;
		for ( v = 0; v < 21; v++ ) {
			u = tan( vAng * M_PI / 180.0f ) * 1000.0f;
			VectorMA( colEnd, u, up, end );
			if ( DoomBFG_TraceRay( start, end, ent ) && !hitClient ) {
				hitClient = qtrue;
				ent->client->accuracy_hits++;
			}
			vAng += 4.5f;
		}
		hAng += 4.5f;
		other = NULL;
		for ( j = 0; j < level.maxclients; j++ ) {
			other = &g_entities[j];
			other->bfgHits = 0;
		}
	}

	other = NULL;
	for ( j = 0; j < level.maxclients; j++ ) {
		other = &g_entities[j];
		clientNum = j;
		if ( bg_events[other->client->ps.clientNum].weaponState == 1 ) {
			bg_events[other->client->ps.clientNum].weaponState = 0;
		}
	}
}

void DoomBFG_FireFlash( gentity_t *ent, vec3_t dir ) {
	vec3_t	origin;

	VectorCopy( ent->parent->r.currentOrigin, origin );
	if ( !ent->isShooter ) {
		origin[2] += ent->parent->client->ps.viewheight;
	}
	SnapVector( origin );
	DoomBFG_Cone( origin, dir, ent->parent );
	G_FreeEntity( ent );
}

/*
======================================================================

SLIPGATE WEAPONS

======================================================================
*/

void Weapon_Axe_Fire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			damage, i, passent;
	vec3_t		mins, maxs;
	gentity_t	*te;
	vec3_t		offset;

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;

	damage = 25 * s_quadFactor;

	offset[1] = offset[0] = 0;
	offset[2] = ent->client->ps.viewheight - 6;
	G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );

	VectorMA( muzzle, 64, forward, end );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			if ( ent->client->ps.powerups[PW_BERSERKER] ) {
				te = G_TempEntity( tr.endpos, EV_POWERUP_BERSERKER );
				te->s.otherEntityNum = ent->s.number;
			}
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_SLIPGATE_AXE );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_SLIPGATE_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_SLIPGATE_MISSILEHIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_SLIPGATE_MISSILEMISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		}

		break;
	}
}

void Weapon_Nailgun_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->nailSide ) {
		ent->nailSide = -4;
	}

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[0] = 0;
		offset[1] = ent->nailSide;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	SnapVector( muzzle );
	ent->nailSide *= -1;

	m = fire_nail( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_SuperNailgun_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_supernail( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_Nailgun2_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	} else {
		VectorMA( muzzle, -10, forward, muzzle );
	}

	SnapVector( muzzle );
	ent->nailSide *= -1;

	m = fire_nail( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_SlipgateGrenade_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_slipgategrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_SlipgateRocket_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_slipgaterocket( ent, muzzle, forward );
	m->damage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_ShaftDischarge( gentity_t *ent ) {
	int			cells;
	vec3_t		end;
	gentity_t	*tent;
	int			mod;
	int			damage;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	damage = 30 * s_quadFactor;
	VectorMA( muzzle, LIGHTNING_RANGE, forward, end );

	if ( ent->client->ps.ammo[WP_LIGHTNING] <= -1 || ent->isShooter ) {
		cells = 100;
	} else {
		cells = ent->client->ps.ammo[WP_LIGHTNING];
	}

	if ( !cells ) {
		return;
	}

	SnapVectorTowards( muzzle, ent->s.origin );

	tent = G_TempEntity( muzzle, EV_LIGHTNING_DISCHARGE );
	tent->s.eventParm = cells;

	if ( ent->client->ps.ammo[WP_LIGHTNING] >= 0 ) {
		ent->client->ps.ammo[WP_LIGHTNING] = 0;
	}

	if ( ent->damagefactor && ent->isShooter ) {
		cells *= ent->damagefactor;
	}

	if ( ent->watertype & CONTENTS_LAVA ) {
		mod = MOD_SLIPGATE_LIGHTNING_DISCHARGE_LAVA;
	} else if ( ent->watertype & CONTENTS_SLIME ) {
		mod = MOD_SLIPGATE_LIGHTNING_DISCHARGE_SLIME;
	} else {
		mod = MOD_SLIPGATE_LIGHTNING_DISCHARGE;
	}

	G_WaterRadiusDamage( muzzle, ent, cells * 35, cells * 35, NULL, mod );
}

void Weapon_Shaft_Fire( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		end;
	gentity_t	*traceEnt, *tent;
	int			damage, i, passent;

	damage = 30 * s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 0;
		offset[2] = ent->client->ps.viewheight - 6;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	VectorMA( muzzle, LIGHTNING_RANGE, forward, end );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_SLIPGATE_SHAFT );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
		} else if ( !( tr.surfaceFlags & SURF_NOIMPACT ) ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_MISS );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}

		break;
	}
}

/*
======================================================================

STROGG WEAPONS

======================================================================
*/

void Weapon_Blaster_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 8;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_blaster( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void StroggMG_Fire( gentity_t *ent, float spreadH, float spreadV, int damage ) {
	trace_t		tr;
	vec3_t		end;
	float		r;
	float		u;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			i, passent;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[0] = 0;
		offset[1] = 8;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	damage *= s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	r = random() * M_PI * 2.0f;
	u = sin( r ) * crandom() * spreadV * 16;
	r = cos( r ) * crandom() * spreadH * 16;
	VectorMA( muzzle, 8192 * 16, forward, end );
	VectorMA( end, r, right, end );
	VectorMA( end, u, up, end );
	VectorMA( muzzle, -10, forward, muzzle );

	passent = ent->s.number;
	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( tr.surfaceFlags & SURF_NOIMPACT ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		SnapVectorTowards( tr.endpos, muzzle );

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_STROGG_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				ent->client->accuracy_hits++;
			}
		} else if ( traceEnt->takedamage && traceEnt->r.contents == CONTENTS_CORPSE ) {
			tent = G_TempEntity( tr.endpos, EV_STROGG_BULLET_HIT_FLESH );
			tent->s.eventParm = traceEnt->s.number;
		} else {
			tent = G_TempEntity( tr.endpos, EV_STROGG_BULLET_HIT_WALL );
			tent->s.eventParm = DirToByte( tr.plane.normal );
		}
		tent->s.otherEntityNum = ent->s.number;

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, 0, MOD_STROGG_MACHINEGUN );
		}
		break;
	}
}

void Weapon_StroggGrenade_Fire( gentity_t *ent ) {
	gentity_t	*m;
	vec3_t		unused;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 8;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_strogggrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_StroggRocket_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( !ent->isShooter ) {
		if ( ent->client->ps.viewangles[PITCH] > 30 ) {
			vec3_t	end;
			trace_t	tr;

			VectorMA( muzzle, 120, forward, end );
			trap_Trace( &tr, muzzle, NULL, NULL, end, ent->s.number, MASK_SHOT );
			if ( tr.fraction == 1.0f ) {
				CalcMuzzlePoint2( ent, forward, right, up, -8, 8, muzzle );
			}
		} else {
			vec3_t	offset;

			offset[1] = offset[0] = 8;
			offset[2] = ent->client->ps.viewheight - 8;
			G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
		}
	}

	m = fire_stroggrocket( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_Hyperblaster_Fire( gentity_t *ent ) {
	gentity_t	*m;
	float		rotation;

	if ( !ent->isShooter ) {
		vec3_t	offset;
		vec3_t	baseOffset;

		baseOffset[1] = baseOffset[0] = 8;
		baseOffset[2] = ent->client->ps.viewheight - 8;
		rotation = ( ent->client->ps.stats[STAT_TIME] * 2 ) * M_PI / 6.0f;
		offset[0] = -4 * sin( rotation );
		offset[1] = 0;
		offset[2] = 4 * cos( rotation );
		VectorAdd( offset, baseOffset, offset );
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_hyperblaster( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_StroggRailgun_Fire( gentity_t *ent ) {
	vec3_t		end;
	trace_t		trace;
	gentity_t	*tent;
	gentity_t	*traceEnt;
	int			damage;
	int			i;
	int			hits;
	int			unlinked;
	int			passent;
	gentity_t	*unlinkedEntities[8];
	vec3_t		down;

	VectorNegate( up, down );
	damage = 100 * s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[0] = 0;
		offset[1] = 7;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	VectorMA( muzzle, 8192, forward, end );

	unlinked = 0;
	hits = 0;
	passent = ent->s.number;
	do {
		trap_Trace( &trace, muzzle, NULL, NULL, end, passent, MASK_SHOT );
		if ( trace.entityNum >= ENTITYNUM_MAX_NORMAL ) {
			break;
		}
		traceEnt = &g_entities[trace.entityNum];
		if ( traceEnt->takedamage ) {
			if ( LogAccuracyHit( traceEnt, ent ) ) {
				hits++;
			}
			G_Damage( traceEnt, ent, ent, forward, trace.endpos, damage, 0, MOD_STROGG_RAILGUN );
		}
		if ( trace.contents & CONTENTS_SOLID ) {
			break;
		}
		trap_UnlinkEntity( traceEnt );
		unlinkedEntities[unlinked] = traceEnt;
		unlinked++;
	} while ( unlinked < 8 );

	for ( i = 0; i < unlinked; i++ ) {
		trap_LinkEntity( unlinkedEntities[i] );
	}

	SnapVectorTowards( trace.endpos, muzzle );

	tent = G_TempEntity( trace.endpos, EV_STROGG_RAILTRAIL );
	if ( ent->isShooter ) {
		tent->s.generic1 = 1;
	}
	tent->s.clientNum = ent->s.clientNum;
	VectorCopy( muzzle, tent->s.origin2 );

	if ( trace.surfaceFlags & SURF_NOIMPACT ) {
		tent->s.eventParm = 255;
	} else {
		tent->s.eventParm = DirToByte( trace.plane.normal );
	}
	tent->s.clientNum = ent->s.clientNum;

	if ( hits == 0 && !ent->isShooter ) {
		ent->client->accurateCount = 0;
	} else if ( !ent->isShooter ) {
		ent->client->accurateCount += hits;
		if ( ent->client->accurateCount >= 2 ) {
			ent->client->accurateCount -= 2;
			ent->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
			ent->client->ps.eFlags &= ~( EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
			ent->client->ps.eFlags |= EF_AWARD_IMPRESSIVE;
			ent->client->rewardTime = level.time + REWARD_SPRITE_TIME;
		}
		ent->client->accuracy_hits++;
	}
}

void Weapon_BFG10K_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( ent->isShooter ) {
		CalcMuzzlePointSafe( ent, forward, 30, muzzle );
	} else {
		if ( ent->client->ps.viewangles[PITCH] > 30 ) {
			vec3_t	end;
			trace_t	tr;

			VectorMA( muzzle, 120, forward, end );
			trap_Trace( &tr, muzzle, NULL, NULL, end, ent->s.number, MASK_SHOT );
			if ( tr.fraction == 1.0f ) {
				CalcMuzzlePoint2( ent, forward, right, up, -8, 8, muzzle );
			}
		} else {
			vec3_t	offset;

			offset[1] = offset[0] = 8;
			offset[2] = ent->client->ps.viewheight - 8;
			G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
		}
	}

	m = fire_bfg10k( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_StroggHandGrenade_Fire( gentity_t *ent ) {
	gentity_t	*m;
	vec3_t		unused;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 8;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_strogghandgrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

void Weapon_StroggBlownHandGrenade_Fire( gentity_t *ent ) {
	gentity_t	*m;
	vec3_t		unused;

	if ( !ent->isShooter ) {
		vec3_t	offset;

		offset[1] = offset[0] = 8;
		offset[2] = ent->client->ps.viewheight - 8;
		G_ProjectSource( ent, ent->r.currentOrigin, offset, forward, right, muzzle );
	}

	m = fire_stroggblownhandgrenade( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
		}
	}
}

/*
======================================================================

SHOOTER / MISC WEAPONS

======================================================================
*/

void Weapon_Lavaball_Fire( gentity_t *ent ) {
	gentity_t	*m;

	m = fire_lavaball( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_Laser_Fire( gentity_t *ent ) {
	int			i;
	gentity_t	*traceEnt;
	trace_t		tr;
	vec3_t		mins, maxs;
	gentity_t	*tent;
	vec3_t		end;
	int			passent;
	int			damage;

	damage = 100 * s_quadFactor;
	if ( ent->damagefactor && ent->isShooter ) {
		damage *= ent->damagefactor;
	}

	for ( i = 0; i < 2; i++ ) {
		mins[i] = ent->radius * -1;
		maxs[i] = ent->radius;
		if ( !ent->radius ) {
			mins[i] = -5;
			maxs[i] = 5;
		}
	}

	passent = ent->s.number;
	VectorMA( muzzle, 8192, forward, end );
	VectorMA( muzzle, -10, forward, muzzle );

	for ( i = 0; i < 10; i++ ) {
		trap_Trace( &tr, muzzle, mins, maxs, end, passent, MASK_SHOT );

		if ( tr.entityNum == ENTITYNUM_NONE ) {
			return;
		}

		traceEnt = &g_entities[tr.entityNum];

		if ( traceEnt->takedamage ) {
			G_Damage( traceEnt, ent, ent, forward, tr.endpos,
				damage, DAMAGE_NO_KNOCKBACK, MOD_TARGET_LASER );
		}

		if ( traceEnt->takedamage && traceEnt->client ) {
			tent = G_TempEntity( tr.endpos, EV_MISSILE_HIT );
			tent->s.otherEntityNum = traceEnt->s.number;
			tent->s.eventParm = DirToByte( tr.plane.normal );
			tent->s.weapon = ent->s.weapon;
			break;
		}
	}
}

void Weapon_EarthFlame2_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( ent->isShooter ) {
		if ( trap_PointContents( muzzle, -1 ) & ( CONTENTS_WATER | CONTENTS_SLIME ) ) {
			return;
		}
	} else if ( trap_PointContents( muzzle, -1 ) & MASK_WATER ) {
		return;
	}

	VectorNormalize( forward );
	m = fire_earthflame( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;
	m->s.generic1 = 1;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

void Weapon_EarthShooterFlame_Fire( gentity_t *ent ) {
	gentity_t	*m;

	if ( ent->isShooter ) {
		if ( trap_PointContents( muzzle, -1 ) & ( CONTENTS_WATER | CONTENTS_SLIME ) ) {
			return;
		}
	} else if ( trap_PointContents( muzzle, -1 ) & MASK_WATER ) {
		return;
	}

	VectorNormalize( forward );
	m = fire_earthshooterflame( ent, muzzle, forward );
	m->damage *= s_quadFactor;
	m->splashDamage *= s_quadFactor;
	m->s.generic1 = 1;

	if ( ent->isShooter ) {
		if ( ent->speed ) {
			VectorScale( forward, ent->speed, m->s.pos.trDelta );
			SnapVector( m->s.pos.trDelta );
		}
		if ( ent->damagefactor ) {
			m->damage *= ent->damagefactor;
			m->splashDamage *= ent->damagefactor;
		}
	}
}

/*
===============
CalcMuzzlePoint2
===============
*/
void CalcMuzzlePoint2( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up, float offsetU, float offsetR, vec3_t muzzlePoint ) {
	trace_t	tr;
	vec3_t	end;
	int		passent;

	passent = ent->s.number;
	VectorCopy( ent->s.pos.trBase, muzzlePoint );
	muzzlePoint[2] += ent->client->ps.viewheight;
	VectorMA( muzzlePoint, 2, forward, muzzlePoint );
	VectorMA( muzzlePoint, offsetU, up, muzzlePoint );
	VectorMA( muzzle, offsetR, right, muzzle );

	if ( ent->isShooter ) {
		VectorMA( muzzlePoint, -2, forward, muzzlePoint );
	} else {
		VectorMA( muzzle, 12, forward, end );
		trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SOLID );
		VectorMA( tr.endpos, -2, forward, muzzlePoint );
	}

	// snap to integer coordinates for more efficient network bandwidth usage
	SnapVector( muzzlePoint );
}

/*
===============
CalcMuzzlePointSafe
===============
*/
void CalcMuzzlePointSafe( gentity_t *ent, vec3_t forward, float dist, vec3_t muzzlePoint ) {
	vec3_t	end;
	trace_t	tr;
	int		passent;

	passent = ent->s.number;
	VectorCopy( ent->s.pos.trBase, muzzlePoint );
	muzzlePoint[2] += ent->client->ps.viewheight;
	VectorMA( muzzlePoint, 14, forward, muzzlePoint );
	VectorMA( muzzle, dist + 14, forward, end );
	trap_Trace( &tr, muzzle, NULL, NULL, end, passent, MASK_SOLID );
	if ( tr.fraction != 1.0f ) {
		VectorMA( tr.endpos, -dist, forward, muzzlePoint );
	}
	SnapVector( muzzlePoint );
}

/*
===============
LogAccuracyHit
===============
*/
qboolean LogAccuracyHit( gentity_t *target, gentity_t *attacker ) {
	if ( !target->takedamage ) {
		return qfalse;
	}

	if ( target == attacker ) {
		return qfalse;
	}

	if ( !target->client ) {
		return qfalse;
	}

	if ( !attacker->client ) {
		return qfalse;
	}

	if ( target->client->ps.stats[STAT_HEALTH] <= 0 ) {
		return qfalse;
	}

	if ( OnSameTeam( target, attacker ) ) {
		return qfalse;
	}

	return qtrue;
}

/*
===============
CalcMuzzlePoint

set muzzle location relative to pivoting eye
===============
*/
void CalcMuzzlePoint( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up, vec3_t muzzlePoint ) {
	VectorCopy( ent->s.pos.trBase, muzzlePoint );
	muzzlePoint[2] += ent->client->ps.viewheight;
	VectorMA( muzzlePoint, 14, forward, muzzlePoint );
	// snap to integer coordinates for more efficient network bandwidth usage
	SnapVector( muzzlePoint );
}

/*
===============
CalcMuzzlePointOrigin

set muzzle location relative to pivoting eye
===============
*/
void CalcMuzzlePointOrigin( gentity_t *ent, vec3_t origin, vec3_t forward, vec3_t right, vec3_t up, vec3_t muzzlePoint ) {
	VectorCopy( ent->s.pos.trBase, muzzlePoint );
	muzzlePoint[2] += ent->client->ps.viewheight;
	VectorMA( muzzlePoint, 14, forward, muzzlePoint );
	// snap to integer coordinates for more efficient network bandwidth usage
	SnapVector( muzzlePoint );
}

/*
======================================================================

GRAPPLING HOOK

======================================================================
*/

void Weapon_GrapplingHook_Fire( gentity_t *ent ) {
	AngleVectors( ent->client->ps.viewangles, forward, right, up );
	CalcMuzzlePoint( ent, forward, right, up, muzzle );

	if ( !ent->client->hook ) {
		fire_grapple( ent, muzzle, forward );
	}
}

void Weapon_HookFree( gentity_t *ent ) {
	ent->parent->client->hookFire = 0;
	ent->parent->client->hookOut = qfalse;
	ent->parent->client->hook = NULL;
	ent->parent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
	G_FreeEntity( ent );
}

void Weapon_HookThink( gentity_t *ent ) {
	vec3_t	v, oldorigin;

	if ( ent->parent->client->hook != ent ) {
		G_FreeEntity( ent );
		return;
	}

	if ( ent->enemy ) {
		if ( Distance( ent->r.currentOrigin, ent->enemy->r.currentOrigin ) > 200 ) {
			Weapon_HookFree( ent );
			return;
		}
		if ( ent->enemy->health >= 1 ) {
			VectorCopy( ent->r.currentOrigin, oldorigin );
			v[0] = ent->enemy->r.currentOrigin[0] + ( ent->enemy->r.mins[0] + ent->enemy->r.maxs[0] ) * 4;
			v[1] = ent->enemy->r.currentOrigin[1] + ( ent->enemy->r.mins[1] + ent->enemy->r.maxs[1] ) * 4;
			v[2] = ent->enemy->r.currentOrigin[2] + ( ent->enemy->r.mins[2] + ent->enemy->r.maxs[2] ) * 0.5;
			SnapVectorTowards( v, oldorigin );	// save net bandwidth

			if ( g_hookdamage.integer && ent->hookDamageTime < level.time ) {
				ent->hookDamageTime = level.time + 10000;
				G_Damage( ent->enemy, ent, ent->parent, NULL, NULL, g_hookdamage.integer, 0, MOD_GRAPPLE );
			}

			G_SetOrigin( ent, v );
		} else {
			Weapon_HookFree( ent );
			return;
		}
	}

	VectorCopy( ent->r.currentOrigin, ent->parent->client->ps.grapplePoint );
	ent->nextthink = level.time + FRAMETIME;
}

/*
===============
FireWeapon
===============
*/
void FireWeapon( gentity_t *ent, vec3_t angles, int playerClass ) {
	if ( ent->client->ps.powerups[PW_QUAD] ) {
		s_quadFactor = g_quadfactor.value;
	} else {
		s_quadFactor = 1;
	}

	if ( ent->client->ps.weapon == WP_GAUNTLET && ent->client->ps.powerups[PW_BERSERKER] ) {
		if ( playerClass == CLASS_DOOM ) {
			s_quadFactor += 10;
		} else if ( playerClass == CLASS_SLIPGATE ) {
			s_quadFactor += 5;
		} else {
			s_quadFactor += 4;
		}
	}

	// track shots taken for accuracy tracking.  Grapple is not a weapon and gauntlet is just not tracked
	if ( ent->s.weapon != WP_GRAPPLING_HOOK && ent->s.weapon != WP_GAUNTLET &&
		!( playerClass == CLASS_DOOM && ent->s.weapon == WP_MACHINEGUN ) ) {
		ent->client->accuracy_shots++;
	}

	// set aiming directions
	AngleVectors( angles, forward, right, up );

	if ( ent->isShooter ) {
		VectorCopy( ent->s.origin, muzzle );
	} else {
		CalcMuzzlePointOrigin( ent, ent->client->oldOrigin, forward, right, up, muzzle );
	}

	// fire the specific weapon
	switch ( ent->s.weapon ) {
	case WP_GAUNTLET:
		if ( playerClass == CLASS_DOOM ) {
			Weapon_Fist_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_Knife_Fire( ent );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_Axe_Fire( ent );
		} else {
			Weapon_Gauntlet( ent );
		}
		break;
	case WP_LIGHTNING:
		if ( playerClass == CLASS_DOOM ) {
			DoomChaingun_Fire( ent, 500, 15 );
		} else if ( playerClass == CLASS_STROGG ) {
			weapon_supershotgun_fire( ent, angles, 225, 375, 1, 8, (int)( 7 + crandom() * 4 ), (int)-( 8 + crandom() * 4 ), 0, 0, MOD_STROGG_CHAINGUN, EV_STROGG_CHAINGUN_1, 0 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_Shaft_Fire( ent );
		} else {
			Weapon_LightningFire( ent );
		}
		break;
	case WP_PISTOL:
		if ( playerClass == CLASS_DOOM ) {
			DoomBullet_Fire( ent, 200, 12 );
		} else if ( playerClass == CLASS_STROGG ) {
			Weapon_Blaster_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			EarthBullet_Fire( ent, 100, 10 );
		} else {
			Bullet_Fire( ent, 100, 7 );
		}
		break;
	case WP_HANDGRENADES:
		if ( playerClass == CLASS_STROGG ) {
			Weapon_StroggHandGrenade_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_EarthHandGrenade_Fire( ent );
		}
		break;
	case WP_SHOTGUN:
		if ( playerClass == CLASS_DOOM ) {
			weapon_supershotgun_fire( ent, angles, 900, 750, 22, 8, 0, 0, 0, 0, MOD_DOOM_SHOTGUN, EV_DOOM_SHOTGUN, 0 );
		} else if ( playerClass == CLASS_EARTH ) {
			weapon_supershotgun_fire( ent, angles, 275, 350, 1, 10, 0, 0, 0, 0, MOD_EARTH_GATLING_GUN, EV_GATLING_1, 0 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			weapon_supershotgun_fire( ent, angles, 1050, 600, 14, 4, 0, -8, 0, 0, MOD_SLIPGATE_SHOTGUN, EV_SLIPGATE_SHOTGUN, 0 );
		} else if ( playerClass == CLASS_STROGG ) {
			weapon_supershotgun_fire( ent, angles, 750, 375, 10, 6, 8, -8, 5, 2, MOD_STROGG_SHOTGUN, EV_STROGG_SHOTGUN, 0 );
		} else {
			weapon_supershotgun_fire( ent, angles, 700, 700, 11, 10, 0, 0, 0, 0, MOD_SHOTGUN, EV_SHOTGUN, 0 );
		}
		break;
	case WP_BOOMSTICK:
		if ( playerClass == CLASS_DOOM ) {
			weapon_supershotgun_fire( ent, angles, 550, 110, 9, 8, 0, 0, 0, 0, MOD_DOOM_BOOMSTICK, EV_DOOM_BOOMSTICK, 0 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			weapon_supershotgun_fire( ent, angles, 300, 300, 6, 4, 0, -8, 0, 0, MOD_SLIPGATE_SSG, EV_SLIPGATE_BOOMSTICK, 0 );
		} else if ( playerClass == CLASS_STROGG ) {
			weapon_supershotgun_fire( ent, angles, 375, 375, 12, 4, 8, -8, 0, 0, MOD_STROGG_SSG, EV_STROGG_BOOMSTICK, 0 );
		}
		break;
	case WP_MACHINEGUN:
		if ( playerClass == CLASS_DOOM ) {
			Weapon_Chainsaw_Fire( ent );
		} else if ( playerClass == CLASS_STROGG ) {
			StroggMG_Fire( ent, 225, 375, 8 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_Nailgun_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			EarthMG_Fire( ent, 350, 250, 8 );
		} else {
			if ( g_gametype.integer != GT_TEAM ) {
				Bullet_Fire( ent, MACHINEGUN_SPREAD, MACHINEGUN_DAMAGE );
			} else {
				Bullet_Fire( ent, MACHINEGUN_SPREAD, MACHINEGUN_TEAM_DAMAGE );
			}
		}
		break;
	case WP_GRENADE_LAUNCHER:
		if ( playerClass == CLASS_STROGG ) {
			Weapon_StroggGrenade_Fire( ent );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_SlipgateGrenade_Fire( ent );
		} else {
			weapon_grenadelauncher_fire( ent );
		}
		break;
	case WP_ROCKET_LAUNCHER:
		if ( playerClass == CLASS_DOOM ) {
			Weapon_DoomRocket_Fire( ent );
		} else if ( playerClass == CLASS_STROGG ) {
			Weapon_StroggRocket_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_Mortar_Fire( ent );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_SlipgateRocket_Fire( ent );
		} else if ( playerClass == CLASS_RANDOM ) {
			Weapon_Lavaball_Fire( ent );
		} else {
			Weapon_RocketLauncher_Fire( ent );
		}
		break;
	case WP_PLASMAGUN:
		if ( playerClass == CLASS_DOOM ) {
			Weapon_DoomPlasma_Fire( ent );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_SuperNailgun_Fire( ent );
		} else if ( playerClass == CLASS_STROGG ) {
			Weapon_Hyperblaster_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_Flamethrower_Fire( ent );
		} else {
			Weapon_Plasmagun_Fire( ent );
		}
		break;
	case WP_RAILGUN:
		if ( playerClass == CLASS_STROGG ) {
			Weapon_StroggRailgun_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_EarthRifle_Fire( ent );
		} else {
			weapon_railgun_fire( ent );
		}
		break;
	case WP_BFG:
		if ( playerClass == CLASS_DOOM ) {
			Weapon_BFG9000_Fire( ent, angles );
		} else if ( playerClass == CLASS_STROGG ) {
			Weapon_BFG10K_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			weapon_supershotgun_fire( ent, angles, 500, 500, 1, 10, 10, 0, 0, 0, MOD_EARTH_DUALGATS, EV_DUALGATS_1, 1 );
		} else {
			if ( ( g_dmflags.integer & DF_OLD_Q3_BFG ) || ( ent->isShooter && !ent->newBfg ) ) {
				BFG_Fire( ent );
			} else {
				NewBFG_Fire( ent );
			}
		}
		break;
	case WP_GRAPPLING_HOOK:
		Weapon_GrapplingHook_Fire( ent );
		break;
	default:
		break;
	}
}

/*
===============
FireWeapon2
===============
*/
void FireWeapon2( gentity_t *ent, vec3_t angles, int playerClass ) {
	if ( ent->client->ps.powerups[PW_QUAD] ) {
		s_quadFactor = g_quadfactor.value;
	} else {
		s_quadFactor = 1;
	}

	if ( ent->s.weapon != WP_GRAPPLING_HOOK && ent->s.weapon != WP_GAUNTLET ) {
		ent->client->accuracy_shots++;
	}

	AngleVectors( angles, forward, right, up );

	if ( ent->isShooter ) {
		VectorCopy( ent->s.origin, muzzle );
	} else {
		CalcMuzzlePointOrigin( ent, ent->client->oldOrigin, forward, right, up, muzzle );
	}

	switch ( ent->s.weapon ) {
	case WP_GAUNTLET:
		break;
	case WP_LIGHTNING:
		if ( playerClass == CLASS_DOOM ) {
			DoomChaingun_Fire( ent, 0, 15 );
		} else if ( playerClass == CLASS_STROGG ) {
			weapon_supershotgun_fire( ent, angles, 225, 375, 2, 8, (int)( 7 + crandom() * 4 ), (int)-( 8 + crandom() * 4 ), 0, 0, MOD_STROGG_CHAINGUN, EV_STROGG_CHAINGUN_2, 0 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_ShaftDischarge( ent );
		}
		break;
	case WP_PISTOL:
		if ( playerClass == CLASS_DOOM ) {
			DoomBullet_Fire( ent, 0, 12 );
		}
		break;
	case WP_HANDGRENADES:
		if ( playerClass == CLASS_STROGG ) {
			Weapon_StroggBlownHandGrenade_Fire( ent );
		} else if ( playerClass == CLASS_EARTH ) {
			Weapon_EarthBlownHandGrenade_Fire( ent );
		}
		break;
	case WP_SHOTGUN:
		if ( playerClass == CLASS_EARTH ) {
			weapon_supershotgun_fire( ent, angles, 275, 350, 2, 10, 0, 0, 0, 0, MOD_EARTH_GATLING_GUN, EV_GATLING_2, 0 );
		} else if ( playerClass == CLASS_SLIPGATE ) {
			weapon_supershotgun_fire( ent, angles, 300, 300, 6, 4, 0, -8, 0, 0, MOD_SLIPGATE_SSG, EV_SLIPGATE_BOOMSTICK, 0 );
		}
		break;
	case WP_BOOMSTICK:
		break;
	case WP_MACHINEGUN:
		break;
	case WP_GRENADE_LAUNCHER:
		break;
	case WP_ROCKET_LAUNCHER:
		break;
	case WP_PLASMAGUN:
		if ( playerClass == CLASS_SLIPGATE ) {
			Weapon_Nailgun2_Fire( ent );
		} else {
			Weapon_EarthFlame2_Fire( ent );
		}
		break;
	case WP_RAILGUN:
		break;
	case WP_BFG:
		if ( playerClass == CLASS_EARTH ) {
			weapon_supershotgun_fire( ent, angles, 500, 500, 2, 10, 10, 0, 0, 0, MOD_EARTH_DUALGATS, EV_DUALGATS_2, 1 );
		}
		break;
	case WP_GRAPPLING_HOOK:
		break;
	default:
		break;
	}
}

/*
===============
FireWeapon3
===============
*/
void FireWeapon3( gentity_t *ent, vec3_t angles, int playerClass ) {
	if ( ent->client->ps.powerups[PW_QUAD] ) {
		s_quadFactor = g_quadfactor.value;
	} else {
		s_quadFactor = 1;
	}

	if ( ent->s.weapon != WP_GRAPPLING_HOOK && ent->s.weapon != WP_GAUNTLET ) {
		ent->client->accuracy_shots++;
	}

	AngleVectors( angles, forward, right, up );

	if ( ent->isShooter ) {
		VectorCopy( ent->s.origin, muzzle );
	} else {
		CalcMuzzlePointOrigin( ent, ent->client->oldOrigin, forward, right, up, muzzle );
	}

	switch ( ent->s.weapon ) {
	case WP_GAUNTLET:
		break;
	case WP_LIGHTNING:
		if ( playerClass == CLASS_STROGG ) {
			weapon_supershotgun_fire( ent, angles, 225, 375, 3, 8, (int)( 7 + crandom() * 4 ), (int)-( 8 + crandom() * 4 ), 0, 0, MOD_STROGG_CHAINGUN, EV_STROGG_CHAINGUN_3, 0 );
		}
		break;
	case WP_PISTOL:
		break;
	case WP_HANDGRENADES:
		break;
	case WP_SHOTGUN:
		break;
	case WP_BOOMSTICK:
		break;
	case WP_MACHINEGUN:
		break;
	case WP_GRENADE_LAUNCHER:
		break;
	case WP_ROCKET_LAUNCHER:
		break;
	case WP_PLASMAGUN:
		Weapon_EarthShooterFlame_Fire( ent );
		break;
	case WP_RAILGUN:
		Weapon_Laser_Fire( ent );
		break;
	case WP_BFG:
		if ( playerClass == CLASS_EARTH ) {
			weapon_supershotgun_fire( ent, angles, 500, 500, 1, 10, 10, 0, 0, 0, MOD_EARTH_DUALGATS, EV_DUALGATS_1, 0 );
		}
		break;
	case WP_GRAPPLING_HOOK:
		break;
	default:
		break;
	}
}
