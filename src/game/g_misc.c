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
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
//
// g_misc.c

#include "g_local.h"


/*QUAKED func_group (0 0 0) ?
Used to group brushes together just for editor convenience.  They are turned into normal brushes by the utilities.
*/


/*QUAKED info_camp (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for calculations in the utilities (spotlights, etc), but removed during gameplay.
*/
void SP_info_camp( gentity_t *self ) {
	G_SetOrigin( self, self->s.origin );
}


/*QUAKED info_null (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for calculations in the utilities (spotlights, etc), but removed during gameplay.
*/
void SP_info_null( gentity_t *self ) {
	G_FreeEntity( self );
}


/*QUAKED info_notnull (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for in-game calculation, like jumppad targets.
target_position does the same thing
*/
void SP_info_notnull( gentity_t *self ){
	G_SetOrigin( self, self->s.origin );
}


/*QUAKED light (0 1 0) (-8 -8 -8) (8 8 8) linear
Non-displayed light.
"light" overrides the default 300 intensity.
Linear checbox gives linear falloff instead of inverse square
Lights pointed at a target will be spotlights.
"radius" overrides the default 64 unit radius of a spotlight at the target point.
*/
void SP_light( gentity_t *self ) {
	G_FreeEntity( self );
}



/*
=================================================================================

TELEPORTERS

=================================================================================
*/

void TeleportPlayer( gentity_t *player, vec3_t origin, vec3_t angles ) {
	gentity_t	*tent;

	if ( player->client->hook ) {
		Weapon_HookFree( player->client->hook );
	}

	// use temp events at source and destination to prevent the effect
	// from getting dropped by a second player event
	if ( player->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		tent = G_TempEntity( player->client->ps.origin, EV_PLAYER_TELEPORT_OUT );
		tent->s.clientNum = player->s.clientNum;

		tent = G_TempEntity( origin, EV_PLAYER_TELEPORT_IN );
		tent->s.clientNum = player->s.clientNum;
	}

	// unlink to make sure it can't possibly interfere with G_KillBox
	trap_UnlinkEntity (player);

	VectorCopy ( origin, player->client->ps.origin );
	player->client->ps.origin[2] += 1;

	// spit the player out
	AngleVectors( angles, player->client->ps.velocity, NULL, NULL );
	VectorScale( player->client->ps.velocity, 400, player->client->ps.velocity );
	player->client->ps.pm_time = 160;		// hold time
	player->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;

	// toggle the teleport bit so the client knows to not lerp
	player->client->ps.eFlags ^= EF_TELEPORT_BIT;

	// set angles
	SetClientViewAngle( player, angles );

	// kill anything at the destination
	if ( player->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		G_KillBox (player);
	}

	// save results of pmove
	BG_PlayerStateToEntityState( &player->client->ps, &player->s, qtrue );

	// use the precise origin for linking
	VectorCopy( player->client->ps.origin, player->r.currentOrigin );

	if ( player->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		trap_LinkEntity (player);
	}
}


/*QUAKED misc_teleporter_dest (1 0 0) (-32 -32 -24) (32 32 -16)
Point teleporters at these.
Now that we don't have teleport destination pads, this is just
an info_notnull
*/
void SP_misc_teleporter_dest( gentity_t *ent ) {
}


//===========================================================

/*QUAKED misc_model (1 0 0) (-16 -16 -16) (16 16 16)
"model"		arbitrary .md3 file to display
*/
void SP_misc_model( gentity_t *ent ) {

#if 0
	ent->s.modelindex = G_ModelIndex( ent->model );
	VectorSet (ent->mins, -16, -16, -16);
	VectorSet (ent->maxs, 16, 16, 16);
	trap_LinkEntity (ent);

	G_SetOrigin( ent, ent->s.origin );
	VectorCopy( ent->s.angles, ent->s.apos.trBase );
#else
	G_FreeEntity( ent );
#endif
}

//===========================================================

void locateCamera( gentity_t *ent ) {
	vec3_t		dir;
	gentity_t	*target;
	gentity_t	*owner;

	owner = G_PickTarget( ent->target );
	if ( !owner ) {
		G_Printf( "Couldn't find target for misc_partal_surface\n" );
		G_FreeEntity( ent );
		return;
	}
	ent->r.ownerNum = owner->s.number;

	// frame holds the rotate speed
	if ( owner->spawnflags & 1 ) {
		ent->s.frame = 25;
	} else if ( owner->spawnflags & 2 ) {
		ent->s.frame = 75;
	}

	// swing camera ?
	if ( owner->spawnflags & 4 ) {
		// set to 0 for no rotation at all
		ent->s.powerups = 0;
	}
	else {
		ent->s.powerups = 1;
	}

	// clientNum holds the rotate offset
	ent->s.clientNum = owner->s.clientNum;

	VectorCopy( owner->s.origin, ent->s.origin2 );

	// see if the portal_camera has a target
	target = G_PickTarget( owner->target );
	if ( target ) {
		VectorSubtract( target->s.origin, owner->s.origin, dir );
		VectorNormalize( dir );
	} else {
		G_SetMovedir( owner->s.angles, dir );
	}

	ent->s.eventParm = DirToByte( dir );
}

/*QUAKED misc_portal_surface (0 0 1) (-8 -8 -8) (8 8 8)
The portal surface nearest this entity will show a view from the targeted misc_portal_camera, or a mirror view if untargeted.
This must be within 64 world units of the surface!
*/
void SP_misc_portal_surface(gentity_t *ent) {
	VectorClear( ent->r.mins );
	VectorClear( ent->r.maxs );
	trap_LinkEntity (ent);

	ent->r.svFlags = SVF_PORTAL;
	ent->s.eType = ET_PORTAL;

	if ( !ent->target ) {
		VectorCopy( ent->s.origin, ent->s.origin2 );
	} else {
		ent->think = locateCamera;
		ent->nextthink = level.time + 100;
	}
}

/*QUAKED misc_portal_camera (0 0 1) (-8 -8 -8) (8 8 8) slowrotate fastrotate noswing
The target for a misc_portal_director.  You can set either angles or target another entity to determine the direction of view.
"roll" an angle modifier to orient the camera around the target vector;
*/
void SP_misc_portal_camera(gentity_t *ent) {
	float	roll;

	VectorClear( ent->r.mins );
	VectorClear( ent->r.maxs );
	trap_LinkEntity (ent);

	G_SpawnFloat( "roll", "0", &roll );

	ent->s.clientNum = roll/360.0 * 256;
}

/*
======================================================================

  SHOOTERS

======================================================================
*/

static void Shooter_ScanTarget( gentity_t *ent ) {
	gentity_t	*other = NULL;
	gentity_t	*target = NULL;
	vec3_t		mid, b, a, diff, scanOrg;
	int			i;
	float		bestDist;
	qboolean	found;

	bestDist = ent->scanrange;
	if ( ent->scanlock ) {
		target = G_PickTarget( ent->target );
		VectorCopy( target->s.origin, scanOrg );
	} else {
		VectorCopy( ent->s.origin, scanOrg );
	}

	found = qfalse;
	while ( ( other = findradius( other, scanOrg, ent->scanrange ) ) != NULL ) {
		if ( other == ent ) {
			continue;
		}
		if ( !other->takedamage ) {
			continue;
		}
		if ( !( other->s.eType & ET_PLAYER ) && !other->shootable ) {
			continue;
		}
		if ( other->s.eFlags & EF_DEAD ) {
			continue;
		}
		if ( OnSameTeam( ent, other ) ) {
			continue;
		}
		if ( !visible( ent, other ) ) {
			continue;
		}
		if ( other->client->sess.sessionTeam == TEAM_SPECTATOR ) {
			continue;
		}
		for ( i = 0; i < 3; i++ ) {
			mid[i] = other->r.absmin[i] + 0.5f * ( other->r.absmax[i] - other->r.absmin[i] );
		}
		VectorCopy( mid, a );
		VectorCopy( scanOrg, b );
		VectorSubtract( a, b, diff );
		if ( VectorLength( diff ) < bestDist ) {
			bestDist = VectorLength( diff );
			ent->enemy = other;
			found = qtrue;
		}
	}

	if ( !found ) {
		if ( ent->target ) {
			ent->enemy = G_PickTarget( ent->target );
		} else {
			ent->enemy = NULL;
		}
	}
}

static qboolean Shooter_CheckTarget( gentity_t *ent ) {
	Shooter_ScanTarget( ent );
	if ( !ent->enemy ) {
		return qfalse;
	}
	if ( !ent->constantscan ) {
		return qfalse;
	}
	if ( !( ent->enemy->s.eType & ET_PLAYER ) && !ent->enemy->shootable ) {
		return qfalse;
	}
	if ( ent->enemy->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		return qfalse;
	}
	if ( ent->enemy->s.eFlags & EF_DEAD ) {
		return qfalse;
	}
	if ( ent->enemy->health < 0 ) {
		return qfalse;
	}
	return qtrue;
}

static void Shooter_Aim( gentity_t *ent ) {
	vec3_t		dir, up, right;
	float		deg;

	if ( !ent->constantscan ) {
		if ( ( ent->constantfire && ent->scanlock && ent->scanrange ) || ( ent->constantfire && ent->scanrange ) ) {
			Shooter_ScanTarget( ent );
		} else if ( ent->enemy->health <= 0 ) {
			if ( ( ent->scanlock && ent->scanrange ) || ent->scanrange ) {
				Shooter_ScanTarget( ent );
				if ( ( ent->enemy->s.eType != ET_PLAYER && !ent->enemy->shootable ) || ent->enemy->health < 0 || ( ent->enemy->s.eFlags & EF_DEAD ) ) {
					ent->timestamp = 0;
				}
			}
		}
	}

	if ( ent->enemy ) {
		VectorSubtract( ent->enemy->r.currentOrigin, ent->s.origin, dir );
		VectorNormalize( dir );
	} else {
		VectorCopy( ent->movedir, dir );
	}

	if ( !ent->enemy || visible( ent, ent->enemy ) ) {
		vectoangles( dir, ent->s.angles );
	}

	if ( ent->shooterArc ) {
	}

	if ( ent->random ) {
		AngleVectors( ent->s.angles, dir, right, up );
		deg = crandom() * ent->random;
		VectorMA( dir, deg, up, dir );
		deg = crandom() * ent->random;
		VectorMA( dir, deg, right, dir );
		VectorNormalize( dir );
		vectoangles( dir, ent->s.angles );
	}
}

static void Shooter_Refire( gentity_t *ent, qboolean forceRate ) {
	int		rndDuration = 0;
	int		rndIdle = 0;

	if ( ent->randomidle ) {
		rndIdle = rand() % (int)( 1000.0f * ent->randomidle );
	}
	if ( ent->randomduration ) {
		rndDuration = rand() % (int)( 1000.0f * ent->randomidle );
	}

	if ( level.time >= ent->timestamp ) {
		if ( ent->constantfire ) {
			if ( ent->fireduration ) {
				ent->s.eFlags &= ~EF_FIRING;
				if ( ent->idleduration ) {
					ent->nextthink = ( 1000.0f * ent->idleduration ) + level.time + rndIdle;
					ent->timestamp = ( 1000.0f * ent->fireduration ) + rndDuration + ent->nextthink;
				} else {
					ent->nextthink = ( 1000.0f * ent->fireduration ) + level.time;
					ent->timestamp = ( 2000.0f * ent->fireduration ) + level.time;
				}
			} else {
				ent->timestamp = level.time + 60000;
				if ( ent->refiredelay && !forceRate ) {
					ent->nextthink = level.time + ( 1000.0f * ent->refiredelay );
				} else {
					ent->nextthink = level.time + ent->shooterRate;
				}
				if ( !Q_stricmp( ent->classname, "shooter_doom_bfg9000" ) || !Q_stricmp( ent->classname, "shooter_strogg_bfg10k" ) ) {
					ent->s.eFlags &= ~EF_FIRING;
				}
			}
		} else {
			ent->s.eFlags &= ~EF_FIRING;
			ent->nextthink = 0;
			ent->timestamp = 0;
		}
	} else {
		if ( ent->refiredelay && !forceRate ) {
			ent->nextthink = level.time + ( 1000.0f * ent->refiredelay ) + ( 1000.0f * ent->randomdelay );
		} else {
			ent->nextthink = level.time + ent->shooterRate + ( 1000.0f * ent->randomdelay );
		}
		if ( !Q_stricmp( ent->classname, "shooter_doom_bfg9000" ) || !Q_stricmp( ent->classname, "shooter_strogg_bfg10k" ) ) {
			ent->s.eFlags &= ~EF_FIRING;
		}
	}
}

static void Think_Shooter( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_FIRE_WEAPON, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_Shooter3( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon3( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_FIRE_WEAPON, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterLaser( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon3( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_FIRE_WEAPON, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterDouble( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon2( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_DOUBLE_FIRE, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qtrue );
}

static void Think_ShooterDouble2( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon2( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_DOUBLE_FIRE, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qtrue );
}

static void Think_ShooterSilent( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterSilent2( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon2( ent, ent->s.angles, ent->s.eType - 20 );
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterSilent3( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon3( ent, ent->s.angles, ent->s.eType - 20 );
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterDoomBFG( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	if ( !( ent->s.eFlags & EF_FIRING ) ) {
		if ( !ent->silenced ) {
			G_AddEvent( ent, EV_DOOM_BFG_CHARGE, 0 );
		}
		ent->nextthink = level.time + 1000;
		ent->s.eFlags |= EF_FIRING;
		return;
	}
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterShaft( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	if ( trap_PointContents( ent->s.origin, -1 ) & MASK_WATER ) {
		FireWeapon2( ent, ent->s.angles, ent->s.eType - 20 );
	} else {
		FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	}
	if ( !( ent->s.eFlags & EF_FIRING ) && !ent->silenced ) {
		G_AddEvent( ent, EV_FIRE_WEAPON, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterTriple( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon3( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !ent->silenced ) {
		G_AddEvent( ent, EV_TRIPLE_FIRE, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qtrue );
}

static void Think_ShooterStroggBFG( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	if ( !( ent->s.eFlags & EF_FIRING ) ) {
		if ( !ent->silenced ) {
			G_AddEvent( ent, EV_BFGCHARGE, 0 );
		}
		ent->nextthink = level.time + 1000;
		ent->s.eFlags |= EF_FIRING;
		return;
	}
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterLightning( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	if ( !( ent->s.eFlags & EF_FIRING ) && !ent->silenced ) {
		G_AddEvent( ent, EV_FIRE_WEAPON, 0 );
	}
	ent->s.eFlags |= EF_FIRING;
	Shooter_Refire( ent, qfalse );
}

static void Think_ShooterBFG( gentity_t *ent ) {
	if ( ent->constantscan ) {
		if ( !Shooter_CheckTarget( ent ) ) {
			ent->s.eFlags &= ~EF_FIRING;
			Shooter_Refire( ent, qfalse );
			return;
		}
	}
	Shooter_Aim( ent );
	if ( !( ent->s.eFlags & EF_FIRING ) ) {
		if ( !ent->silenced ) {
			G_AddEvent( ent, EV_BFGCHARGE, 0 );
		}
		ent->nextthink = level.time + 1000;
		ent->s.eFlags |= EF_FIRING;
		return;
	}
	FireWeapon( ent, ent->s.angles, ent->s.eType - 20 );
	Shooter_Refire( ent, qfalse );
}

void Use_Shooter( gentity_t *ent, gentity_t *other, gentity_t *activator ) {
	vec3_t		dir;
	float		deg;
	vec3_t		up, right;
	int			i;

	VectorCopy( ent->s.origin, ent->r.currentOrigin );
	ent->s.eFlags = 0;

	// see if we have a target
	if ( ent->enemy ) {
		VectorSubtract( ent->enemy->r.currentOrigin, ent->s.origin, dir );
		VectorNormalize( dir );
	} else {
		VectorCopy( ent->movedir, dir );
	}

	if ( ent->scanlock || ent->scanrange ) {
		Shooter_ScanTarget( ent );
	}

	vectoangles( dir, ent->s.angles );

	if ( ent->shooterArc ) {
	}

	if ( ent->random < 0.05f ) {
		ent->random = 0;
	}
	if ( ent->fireduration < 0.05f ) {
		ent->fireduration = 0;
	}
	if ( ent->refiredelay < 0.05f ) {
		ent->refiredelay = 0;
	}
	if ( ent->speed < 0.05f ) {
		ent->speed = 0;
	}
	if ( ent->scanrange < 0.05f ) {
		ent->scanrange = 0;
	}

	// randomize a bit
	if ( ent->random ) {
		AngleVectors( ent->s.angles, dir, right, up );
		deg = crandom() * ent->random;
		VectorMA( dir, deg, up, dir );
		deg = crandom() * ent->random;
		VectorMA( dir, deg, right, dir );
		VectorNormalize( dir );
		vectoangles( dir, ent->s.angles );
	}

	for ( i = 0; i < MAX_POWERUPS; i++ ) {
		ent->client->ps.powerups[i] = 0;
	}

	if ( ent->toggle == 1 ) {
		if ( !ent->constantfire ) {
			ent->constantfire = 1;
			ent->nextthink = level.time;
		} else {
			ent->constantfire = 0;
			ent->nextthink = 0;
		}
	} else if ( ent->toggle == 2 ) {
		ent->constantfire = 0;
		ent->nextthink = 0;
	} else if ( ent->toggle == 3 ) {
		ent->constantfire = 1;
		ent->nextthink = level.time;
	} else {
		ent->nextthink = level.time;
	}

	if ( ent->toggle < 0 ) {
		ent->toggle *= -1;
	}

	if ( ent->fireduration ) {
		ent->timestamp = ( 1000.0f * ent->fireduration ) + level.time;
	} else {
		ent->timestamp = level.time;
	}
}

static void InitShooter_Finish( gentity_t *ent ) {
	if ( ent->parent->target ) {
		ent->parent->enemy = G_PickTarget( ent->parent->target );
	}
	if ( ent->parent->constantfire ) {
		ent->parent->toggle *= -1;
		Use_Shooter( ent->parent, NULL, NULL );
	}
	ent->think = 0;
	ent->nextthink = 0;
}

void InitShooter( gentity_t *ent ) {
	gentity_t	*thinker;

	ent->isShooter = qtrue;
	ent->enemy = NULL;

	if ( !ent->speed && ent->shooterSpeed ) {
		ent->speed = ent->shooterSpeed;
	}

	RegisterItem( BG_FindItemForWeapon( ent->s.weapon ) );

	G_SetMovedir( ent->s.angles, ent->movedir );

	if ( !ent->random ) {
		ent->random = 1.0f;
	}
	ent->random = sin( M_PI * ent->random / 180 );

	thinker = G_Spawn();
	thinker->parent = ent;
	thinker->classname = "shooterThinker";
	VectorCopy( ent->s.origin, thinker->r.currentOrigin );
	thinker->think = InitShooter_Finish;
	if ( ent->timeoffset ) {
		thinker->nextthink = level.time + ( 1000.0f * ent->timeoffset );
	} else {
		thinker->nextthink = level.time + 500;
	}

	ent->use = Use_Shooter;
	trap_LinkEntity( ent );
}

void SP_shooter_earth_pistol( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 400.0f;
	ent->s.weapon = WP_PISTOL;
	InitShooter( ent );
}

void SP_shooter_earth_mp40( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_MACHINEGUN;
	InitShooter( ent );
}

void SP_shooter_earth_gat( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_ShooterDouble;
	ent->shooterRate = 140.0f;
	ent->s.weapon = WP_SHOTGUN;
	InitShooter( ent );
}

void SP_shooter_earth_dualgats( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_ShooterDouble2;
	ent->shooterRate = 140.0f;
	ent->s.weapon = WP_BFG;
	InitShooter( ent );
}

void SP_shooter_earth_mortar( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1000.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterArc = 1;
	ent->shooterSpeed = 1500.0f;
	InitShooter( ent );
}

void SP_shooter_earth_rifle( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 400.0f;
	ent->s.weapon = WP_RAILGUN;
	ent->shooterArc = 1;
	ent->shooterSpeed = 10000.0f;
	InitShooter( ent );
}

void SP_shooter_earth_napalm( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_ShooterSilent;
	ent->shooterRate = 60.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 650.0f;
	InitShooter( ent );
}

void SP_shooter_earth_handgrenade( gentity_t *ent ) {
	ent->s.eType = ET_EARTH_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 900.0f;
	ent->s.weapon = WP_HANDGRENADES;
	ent->shooterArc = 1;
	ent->shooterSpeed = 600.0f;
	InitShooter( ent );
}

void SP_shooter_doom_pistol( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 450.0f;
	ent->s.weapon = WP_PISTOL;
	InitShooter( ent );
}

void SP_shooter_doom_12gauge( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1034.0f;
	ent->s.weapon = WP_BOOMSTICK;
	InitShooter( ent );
}

void SP_shooter_doom_combat_shotgun( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1395.0f;
	ent->s.weapon = WP_SHOTGUN;
	InitShooter( ent );
}

void SP_shooter_doom_heavy_chaingun( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 114.0f;
	ent->s.weapon = WP_LIGHTNING;
	InitShooter( ent );
}

void SP_shooter_doom_rocket( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 500.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterSpeed = 700.0f;
	InitShooter( ent );
}

void SP_shooter_doom_plasma( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 84.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 875.0f;
	InitShooter( ent );
}

void SP_shooter_doom_bfg9000( gentity_t *ent ) {
	ent->s.eType = ET_DOOM_SHOOTER;
	ent->think = Think_ShooterDoomBFG;
	ent->shooterRate = 71.0f;
	ent->s.weapon = WP_BFG;
	ent->shooterSpeed = 875.0f;
	InitShooter( ent );
}

void SP_shooter_slipgate_boomstick( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 510.0f;
	ent->s.weapon = WP_BOOMSTICK;
	InitShooter( ent );
}

void SP_shooter_slipgate_double_shotgun( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 714.0f;
	ent->s.weapon = WP_SHOTGUN;
	InitShooter( ent );
}

void SP_shooter_slipgate_nailgun( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_MACHINEGUN;
	ent->shooterSpeed = 1000.0f;
	InitShooter( ent );
}

void SP_shooter_slipgate_super_nailgun( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 1000.0f;
	InitShooter( ent );
}

void SP_shooter_slipgate_grenade( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 600.0f;
	ent->s.weapon = WP_GRENADE_LAUNCHER;
	ent->shooterArc = 1;
	ent->shooterSpeed = 600.0f;
	InitShooter( ent );
}

void SP_shooter_slipgate_rocket( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 800.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterSpeed = 1000.0f;
	InitShooter( ent );
}

void SP_shooter_slipgate_shaft( gentity_t *ent ) {
	ent->s.eType = ET_SLIPGATE_SHOOTER;
	ent->think = Think_ShooterShaft;
	ent->shooterRate = 50.0f;
	ent->s.weapon = WP_LIGHTNING;
	InitShooter( ent );
}

void SP_shooter_strogg_blaster( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 500.0f;
	ent->s.weapon = WP_PISTOL;
	ent->shooterSpeed = 1000.0f;
	InitShooter( ent );
}

void SP_shooter_strogg_shotgun( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1175.0f;
	ent->s.weapon = WP_BOOMSTICK;
	InitShooter( ent );
}

void SP_shooter_strogg_super_shotgun( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1175.0f;
	ent->s.weapon = WP_SHOTGUN;
	InitShooter( ent );
}

void SP_shooter_strogg_machinegun( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_MACHINEGUN;
	InitShooter( ent );
}

void SP_shooter_strogg_chaingun( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_ShooterTriple;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_LIGHTNING;
	InitShooter( ent );
}

void SP_shooter_strogg_grenade( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1150.0f;
	ent->s.weapon = WP_GRENADE_LAUNCHER;
	ent->shooterArc = 1;
	ent->shooterSpeed = 600.0f;
	InitShooter( ent );
}

void SP_shooter_strogg_rocket( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 880.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterSpeed = 650.0f;
	InitShooter( ent );
}

void SP_shooter_strogg_hyperblaster( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 1000.0f;
	InitShooter( ent );
}

void SP_shooter_strogg_railgun( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1650.0f;
	ent->s.weapon = WP_RAILGUN;
	InitShooter( ent );
}

void SP_shooter_strogg_bfg10k( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_ShooterStroggBFG;
	ent->shooterRate = 1500.0f;
	ent->s.weapon = WP_BFG;
	ent->shooterSpeed = 450.0f;
	InitShooter( ent );
}

void SP_shooter_strogg_handgrenade( gentity_t *ent ) {
	ent->s.eType = ET_STROGG_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 900.0f;
	ent->s.weapon = WP_HANDGRENADES;
	ent->shooterArc = 1;
	ent->shooterSpeed = 600.0f;
	InitShooter( ent );
}

void SP_shooter_machinegun( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_MACHINEGUN;
	InitShooter( ent );
}

void SP_shooter_shotgun( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1000.0f;
	ent->s.weapon = WP_SHOTGUN;
	InitShooter( ent );
}

void SP_shooter_grenade( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 800.0f;
	ent->s.weapon = WP_GRENADE_LAUNCHER;
	ent->shooterArc = 1;
	ent->shooterSpeed = 700.0f;
	InitShooter( ent );
}

void SP_shooter_rocket( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 800.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterSpeed = 900.0f;
	InitShooter( ent );
}

void SP_shooter_lightning( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_ShooterLightning;
	ent->shooterRate = 50.0f;
	ent->s.weapon = WP_LIGHTNING;
	InitShooter( ent );
}

void SP_shooter_railgun( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 1500.0f;
	ent->s.weapon = WP_RAILGUN;
	InitShooter( ent );
}

void SP_shooter_plasma( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 100.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 2000.0f;
	InitShooter( ent );
}

void SP_shooter_old_bfg( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_Shooter;
	ent->shooterRate = 200.0f;
	ent->s.weapon = WP_BFG;
	ent->shooterSpeed = 2000.0f;
	ent->newBfg = qfalse;
	InitShooter( ent );
}

void SP_shooter_bfg( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER;
	ent->think = Think_ShooterBFG;
	ent->shooterRate = 1200.0f;
	ent->s.weapon = WP_BFG;
	ent->shooterSpeed = 600.0f;
	ent->newBfg = qtrue;
	InitShooter( ent );
}

void SP_shooter_lavaball( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER2;
	ent->think = Think_Shooter;
	ent->shooterRate = 1000.0f;
	ent->s.weapon = WP_ROCKET_LAUNCHER;
	ent->shooterSpeed = 500.0f;
	ent->silenced = 1;
	InitShooter( ent );
}

void SP_shooter_laser( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER2;
	ent->think = Think_ShooterLaser;
	ent->shooterRate = 50.0f;
	ent->s.weapon = WP_RAILGUN;
	if ( !ent->color ) {
		ent->color = 0;
	}
	if ( !ent->radius ) {
		ent->radius = 1;
	}
	ent->s.time = ent->color;
	ent->s.time2 = ent->radius;
	ent->silenced = 1;
	InitShooter( ent );
}

void SP_shooter_napalm( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER2;
	ent->think = Think_ShooterSilent2;
	ent->shooterRate = 60.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 650.0f;
	InitShooter( ent );
}

void SP_shooter_napalm2( gentity_t *ent ) {
	ent->s.eType = ET_SHOOTER2;
	ent->think = Think_ShooterSilent3;
	ent->shooterRate = 60.0f;
	ent->s.weapon = WP_PLASMAGUN;
	ent->shooterSpeed = 650.0f;
	InitShooter( ent );
}

static qboolean G_CheckRandomPoint( gentity_t *ent ) {
	trace_t	tr;
	vec3_t	dest;
	int		contents;

	VectorCopy( ent->s.origin, dest );
	dest[2] -= 8192;
	trap_Trace( &tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID );
	contents = trap_PointContents( tr.endpos, -1 );
	if ( ( contents & CONTENTS_NODROP ) || ( contents & CONTENTS_LAVA ) || ( contents & CONTENTS_SLIME ) || ( contents & CONTENTS_SOLID ) ) {
		return qfalse;
	}
	if ( tr.surfaceFlags & SURF_NOIMPACT ) {
		return qfalse;
	}
	if ( tr.endpos[2] < level.mapMins[2] ) {
		return qfalse;
	}
	return qtrue;
}

qboolean G_FindRandomPoint( gentity_t *ent ) {
	int		contents;
	char	i, tries;

	VectorSet( ent->r.mins, -15, -15, -15 );
	VectorSet( ent->r.maxs, 15, 15, 15 );

	for ( tries = 0; tries < 99; tries++ ) {
		for ( i = 0; i < 3; i++ )
			ent->s.origin[i] = rand() % (int)( abs( (int)level.mapMins[i] ) + level.mapMaxs[i] ) + (int)level.mapMins[i];
		contents = trap_PointContents( ent->s.origin, -1 );
		if ( ( contents & CONTENTS_FOG ) || contents == 0 || ( contents & CONTENTS_WATER ) ) {
			if ( G_CheckRandomPoint( ent ) == qtrue ) {
				VectorCopy( ent->s.origin, ent->s.pos.trBase );
				if ( contents & CONTENTS_SOLID ) {
					continue;
				}
				if ( !G_TestEntityPosition( ent ) ) {
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

void SP_func_breakable( gentity_t *ent ) {
	int		health;

	trap_SetBrushModel( ent, ent->model );
	G_SpawnInt( "health", "0", &health );
	if ( health <= 0 ) {
		health = 5;
	}
	ent->health = health;
	ent->takedamage = qtrue;
	ent->s.eType = ET_BREAKABLE;
	if ( ent->model2 ) {
		ent->s.modelindex2 = G_ModelIndex( ent->model2 );
	}
	trap_LinkEntity( ent );
}

void G_BreakGlass( gentity_t *ent, vec3_t point, int mod ) {
	gentity_t	*tent;
	vec3_t		size, center;
	int			type;

	VectorSubtract( ent->r.maxs, ent->r.mins, size );
	VectorScale( size, 0.5f, size );
	VectorAdd( ent->r.mins, size, center );

	if ( ent->health <= 0 ) {
		G_FreeEntity( ent );
		switch ( mod ) {
		case MOD_GAUNTLET:
			type = 0;
			break;
		case MOD_SHOTGUN:
			type = 0;
			break;
		case MOD_MACHINEGUN:
			type = 0;
			break;
		case MOD_RAILGUN:
			type = 0;
			break;
		case MOD_LIGHTNING:
			type = 0;
			break;
		default:
			type = 1;
			break;
		}
		switch ( type ) {
			int unused;
		case 1:
			tent = G_TempEntity( center, EV_BREAK_GLASS );
			break;
		case 0:
		default:
			tent = G_TempEntity( point, EV_BREAK_GLASS );
			break;
		}
		tent->s.eventParm = 0;
	}
}

void SP_func_explodebarrel( gentity_t *ent ) {
	int		health, damage, splashradius;

	trap_SetBrushModel( ent, ent->model );
	G_SpawnInt( "health", "5", &health );
	G_SpawnInt( "damage", "25", &damage );
	G_SpawnInt( "splashradius", "100", &splashradius );
	ent->splashDamage = damage;
	ent->splashRadius = splashradius;
	ent->health = health;
	ent->takedamage = qtrue;
	ent->s.eType = ET_EXPLODEBARREL;
	if ( ent->model2 ) {
		ent->s.modelindex2 = G_ModelIndex( ent->model2 );
	}
	trap_LinkEntity( ent );
}


#ifdef MISSIONPACK
static void PortalDie (gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod) {
	G_FreeEntity( self );
	//FIXME do something more interesting
}


void DropPortalDestination( gentity_t *player ) {
	gentity_t	*ent;
	vec3_t		snapped;

	// create the portal destination
	ent = G_Spawn();
	ent->s.modelindex = G_ModelIndex( "models/powerups/teleporter/tele_exit.md3" );

	VectorCopy( player->s.pos.trBase, snapped );
	SnapVector( snapped );
	G_SetOrigin( ent, snapped );
	VectorCopy( player->r.mins, ent->r.mins );
	VectorCopy( player->r.maxs, ent->r.maxs );

	ent->classname = "hi_portal destination";
	ent->s.pos.trType = TR_STATIONARY;

	ent->r.contents = CONTENTS_CORPSE;
	ent->takedamage = qtrue;
	ent->health = 200;
	ent->die = PortalDie;

	VectorCopy( player->s.apos.trBase, ent->s.angles );

	ent->think = G_FreeEntity;
	ent->nextthink = level.time + 2 * 60 * 1000;

	trap_LinkEntity( ent );

	player->client->portalID = ++level.portalSequence;
	ent->count = player->client->portalID;

	// give the item back so they can drop the source now
	player->client->ps.stats[STAT_HOLDABLE_ITEM] = BG_FindItem( "Portal" ) - bg_itemlist;
}


static void PortalTouch( gentity_t *self, gentity_t *other, trace_t *trace) {
	gentity_t	*destination;

	// see if we will even let other try to use it
	if( other->health <= 0 ) {
		return;
	}
	if( !other->client ) {
		return;
	}
//	if( other->client->ps.persistant[PERS_TEAM] != self->spawnflags ) {
//		return;
//	}

	if ( other->client->ps.powerups[PW_NEUTRALFLAG] ) {		// only happens in One Flag CTF
		Drop_Item( other, BG_FindItemForPowerup( PW_NEUTRALFLAG ), 0 );
		other->client->ps.powerups[PW_NEUTRALFLAG] = 0;
	}
	else if ( other->client->ps.powerups[PW_REDFLAG] ) {		// only happens in standard CTF
		Drop_Item( other, BG_FindItemForPowerup( PW_REDFLAG ), 0 );
		other->client->ps.powerups[PW_REDFLAG] = 0;
	}
	else if ( other->client->ps.powerups[PW_BLUEFLAG] ) {	// only happens in standard CTF
		Drop_Item( other, BG_FindItemForPowerup( PW_BLUEFLAG ), 0 );
		other->client->ps.powerups[PW_BLUEFLAG] = 0;
	}

	// find the destination
	destination = NULL;
	while( (destination = G_Find(destination, FOFS(classname), "hi_portal destination")) != NULL ) {
		if( destination->count == self->count ) {
			break;
		}
	}

	// if there is not one, die!
	if( !destination ) {
		if( self->pos1[0] || self->pos1[1] || self->pos1[2] ) {
			TeleportPlayer( other, self->pos1, self->s.angles );
		}
		G_Damage( other, other, other, NULL, NULL, 100000, DAMAGE_NO_PROTECTION, MOD_TELEFRAG );
		return;
	}

	TeleportPlayer( other, destination->s.pos.trBase, destination->s.angles );
}


static void PortalEnable( gentity_t *self ) {
	self->touch = PortalTouch;
	self->think = G_FreeEntity;
	self->nextthink = level.time + 2 * 60 * 1000;
}


void DropPortalSource( gentity_t *player ) {
	gentity_t	*ent;
	gentity_t	*destination;
	vec3_t		snapped;

	// create the portal source
	ent = G_Spawn();
	ent->s.modelindex = G_ModelIndex( "models/powerups/teleporter/tele_enter.md3" );

	VectorCopy( player->s.pos.trBase, snapped );
	SnapVector( snapped );
	G_SetOrigin( ent, snapped );
	VectorCopy( player->r.mins, ent->r.mins );
	VectorCopy( player->r.maxs, ent->r.maxs );

	ent->classname = "hi_portal source";
	ent->s.pos.trType = TR_STATIONARY;

	ent->r.contents = CONTENTS_CORPSE | CONTENTS_TRIGGER;
	ent->takedamage = qtrue;
	ent->health = 200;
	ent->die = PortalDie;

	trap_LinkEntity( ent );

	ent->count = player->client->portalID;
	player->client->portalID = 0;

//	ent->spawnflags = player->client->ps.persistant[PERS_TEAM];

	ent->nextthink = level.time + 1000;
	ent->think = PortalEnable;

	// find the destination
	destination = NULL;
	while( (destination = G_Find(destination, FOFS(classname), "hi_portal destination")) != NULL ) {
		if( destination->count == ent->count ) {
			VectorCopy( destination->s.pos.trBase, ent->pos1 );
			break;
		}
	}

}
#endif
