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
// g_combat.c

#include "g_local.h"


/*
============
ScorePlum
============
*/
void ScorePlum( gentity_t *ent, vec3_t origin, int score ) {
	gentity_t *plum;

	plum = G_TempEntity( origin, EV_SCOREPLUM );
	// only send this temp entity to a single client
	plum->r.svFlags |= SVF_SINGLECLIENT;
	plum->r.singleClient = ent->s.number;
	//
	plum->s.otherEntityNum = ent->s.number;
	plum->s.time = score;
}

/*
============
AddScore

Adds score to both the client and his team
============
*/
void AddScore( gentity_t *ent, vec3_t origin, int score ) {
	if ( !ent->client ) {
		return;
	}
	// no scoring during pre-match warmup
	if ( level.warmupTime ) {
		return;
	}
	// show score plum
	ScorePlum(ent, origin, score);
	//
	ent->client->ps.persistant[PERS_SCORE] += score;
	if ( g_gametype.integer == GT_TEAM )
		level.teamScores[ ent->client->ps.persistant[PERS_TEAM] ] += score;
	CalculateRanks();
}

/*
=================
TossClientItems

Toss the weapon and powerups for the killed player
=================
*/
void TossClientItems( gentity_t *self, qboolean disconnect ) {
	gitem_t		*item;
	int			weapon;
	float		angle;
	int			i;
	gentity_t	*drop;

	// drop the weapon if not a gauntlet or machinegun
	weapon = self->s.weapon;

	// make a special check to see if they are changing to a new
	// weapon that isn't the mg or gauntlet.  Without this, a client
	// can pick up a weapon, be killed, and not drop the weapon because
	// their weapon change hasn't completed yet and they are still holding the MG.
	if ( weapon == WP_GRAPPLING_HOOK ) {
		if ( self->client->ps.weaponstate == WEAPON_DROPPING ) {
			weapon = self->client->pers.cmd.weapon;
		}
		if ( !( self->client->ps.stats[STAT_WEAPONS] & ( 1 << weapon ) ) ) {
			weapon = WP_NONE;
		}
	}

	if ( self->client->ps.stats[STAT_PLAYERCLASS] == CLASS_SLIPGATE &&
		( !disconnect || self->client->ps.pm_type != PM_DEAD ) &&
		!( g_dmflags.integer & DF_FULLY_LOADED ) ) {
		item = BG_FindItem( "Backpack" );
		drop = Drop_Item( self, item, 10 );
		drop->bpShells = self->client->ps.ammo[WP_SHOTGUN];
		drop->bpCells = self->client->ps.ammo[WP_LIGHTNING];
		drop->bpRockets = self->client->ps.ammo[WP_ROCKET_LAUNCHER];
		drop->bpBullets = self->client->ps.ammo[WP_MACHINEGUN];
		if ( self->client->ps.ammo[weapon] ) {
			switch ( weapon ) {
			case WP_SHOTGUN:
			case WP_BOOMSTICK:
				drop->bpShells -= 5;
				if ( drop->bpShells < 0 ) {
					drop->bpShells = 0;
				}
				break;
			case WP_LIGHTNING:
				drop->bpCells -= 15;
				if ( drop->bpCells < 0 ) {
					drop->bpCells = 0;
				}
				break;
			case WP_GRENADE_LAUNCHER:
			case WP_ROCKET_LAUNCHER:
				drop->bpRockets -= 5;
				if ( drop->bpRockets < 0 ) {
					drop->bpRockets = 0;
				}
				break;
			case WP_MACHINEGUN:
			case WP_PLASMAGUN:
				drop->bpBullets -= 30;
				if ( drop->bpBullets < 0 ) {
					drop->bpBullets = 0;
				}
				break;
			}
		}
	}

	if ( weapon > WP_GAUNTLET && weapon != WP_GRAPPLING_HOOK && weapon != WP_PISTOL &&
		self->client->ps.ammo[ weapon ] && !( g_dmflags.integer & DF_FULLY_LOADED ) ) {
		if ( weapon == WP_HANDGRENADES && self->client->ps.ammo[ weapon ] ) {
			item = BG_FindItem( "Grenades" );
		} else {
			// find the item type for this weapon
			item = BG_FindItemForWeapon( weapon );
		}

		// spawn the item
		Drop_Item( self, item, 0 );
	}

	if ( self->client->ps.stats[STAT_PERSISTANT_POWERUP] ) {
		item = BG_FindItemForPowerup( bg_itemlist[ self->client->ps.stats[STAT_PERSISTANT_POWERUP] ].giTag );
		Drop_Item( self, item, 0 );
	}

	// drop all the powerups if not in teamplay
	if ( g_gametype.integer != GT_TEAM || ( g_dmflags.integer & DF_POWERUPS_DROP ) || ( g_dmflags.integer & DF_CTF_TECHS ) ) {
		angle = 45;
		for ( i = 0 ; i < PW_NUM_POWERUPS ; i++ ) {
			if ( i == PW_BATTLESUIT && ( self->client->ps.pm_flags & PMF_SPAWNPROTECT ) ) {
				continue;
			}
			if ( self->client->ps.powerups[ i ] > level.time ||
				( self->client->ps.powerups[ i ] == -1 &&
				( i == PW_AUTODOC || i == PW_DISRUPTOR || i == PW_AMPLIFIER || i == PW_TIMEACCEL ) ) ) {
				item = BG_FindItemForPowerup( i );
				if ( !item ) {
					continue;
				}
				if ( ( g_dmflags.integer & DF_POWERUPS_DROP ) ||
					item->giTag == PW_NEUTRALFLAG || item->giTag == PW_REDFLAG || item->giTag == PW_BLUEFLAG ||
					( ( g_dmflags.integer & DF_CTF_TECHS ) &&
					( item->giTag == PW_AUTODOC || item->giTag == PW_DISRUPTOR || item->giTag == PW_AMPLIFIER || item->giTag == PW_TIMEACCEL ) ) ) {
					drop = Drop_Item( self, item, angle );
					// decide how many seconds it has left
					drop->count = ( self->client->ps.powerups[ i ] - level.time ) / 1000;
					if ( drop->count < 1 ) {
						drop->count = 1;
					}
					angle += 45;
				}
			}
		}
	}
}

#ifdef MISSIONPACK

/*
=================
TossClientCubes
=================
*/
extern gentity_t	*neutralObelisk;

void TossClientCubes( gentity_t *self ) {
	gitem_t		*item;
	gentity_t	*drop;
	vec3_t		velocity;
	vec3_t		angles;
	vec3_t		origin;

	self->client->ps.generic1 = 0;

	// this should never happen but we should never
	// get the server to crash due to skull being spawned in
	if (!G_EntitiesFree()) {
		return;
	}

	if( self->client->sess.sessionTeam == TEAM_RED ) {
		item = BG_FindItem( "Red Cube" );
	}
	else {
		item = BG_FindItem( "Blue Cube" );
	}

	angles[YAW] = (float)(level.time % 360);
	angles[PITCH] = 0;	// always forward
	angles[ROLL] = 0;

	AngleVectors( angles, velocity, NULL, NULL );
	VectorScale( velocity, 150, velocity );
	velocity[2] += 200 + crandom() * 50;

	if( neutralObelisk ) {
		VectorCopy( neutralObelisk->s.pos.trBase, origin );
		origin[2] += 44;
	} else {
		VectorClear( origin ) ;
	}

	drop = LaunchItem( item, origin, velocity );

	drop->nextthink = level.time + g_cubeTimeout.integer * 1000;
	drop->think = G_FreeEntity;
	drop->spawnflags = self->client->sess.sessionTeam;
}
#endif

/*
=================
TossClientPersistantPowerups
=================
*/
void TossClientPersistantPowerups( gentity_t *ent ) {
	gentity_t	*powerup;

	if( !ent->client ) {
		return;
	}

	if( !ent->client->holdableEnt ) {
		return;
	}

	powerup = ent->client->holdableEnt;

	powerup->r.svFlags &= ~SVF_NOCLIENT;
	powerup->s.eFlags &= ~EF_NODRAW;
	powerup->r.contents = CONTENTS_TRIGGER;
	powerup->think = TechRespawnThink;
	powerup->nextthink = level.time + 30000 + crandom() * 5000;
	trap_LinkEntity( powerup );

	ent->client->ps.stats[STAT_PERSISTANT_POWERUP] = 0;
	ent->client->holdableEnt = NULL;
}


/*
==================
LookAtKiller
==================
*/
void LookAtKiller( gentity_t *self, gentity_t *inflictor, gentity_t *attacker ) {
	vec3_t		dir;
	vec3_t		angles;

	if ( attacker && attacker != self ) {
		VectorSubtract (attacker->s.pos.trBase, self->s.pos.trBase, dir);
	} else if ( inflictor && inflictor != self ) {
		VectorSubtract (inflictor->s.pos.trBase, self->s.pos.trBase, dir);
	} else {
		self->client->ps.stats[STAT_DEAD_YAW] = self->s.angles[YAW];
		return;
	}

	self->client->ps.stats[STAT_DEAD_YAW] = vectoyaw ( dir );

	angles[YAW] = vectoyaw ( dir );
	angles[PITCH] = 0; 
	angles[ROLL] = 0;
}

/*
==================
GibEntity
==================
*/
void GibEntity( gentity_t *self, int killer ) {
	G_AddEvent( self, EV_GIB_PLAYER, killer );
	self->takedamage = qfalse;
	self->s.eType = ET_INVISIBLE;
	self->r.contents = 0;
}

/*
==================
body_die
==================
*/
void body_die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath ) {
	if ( self->health > GIB_HEALTH ) {
		return;
	}
	if ( !g_blood.integer ) {
		self->health = GIB_HEALTH+1;
		return;
	}

	GibEntity( self, 0 );
}


// these are just for logging, the client prints its own messages
char	*modNames[] = {
	"MOD_UNKNOWN",
	"MOD_SHOTGUN",
	"MOD_GAUNTLET",
	"MOD_MACHINEGUN",
	"MOD_GRENADE",
	"MOD_GRENADE_SPLASH",
	"MOD_ROCKET",
	"MOD_ROCKET_SPLASH",
	"MOD_PLASMA",
	"MOD_PLASMA_SPLASH",
	"MOD_RAILGUN",
	"MOD_LIGHTNING",
	"MOD_BFG",
	"MOD_BFG_SPLASH",
	"MOD_WATER",
	"MOD_SLIME",
	"MOD_LAVA",
	"MOD_CRUSH",
	"MOD_TELEFRAG",
	"MOD_FALLING",
	"MOD_SUICIDE",
	"MOD_TARGET_LASER",
	"MOD_TRIGGER_HURT",
	"MOD_GRAPPLE",
	"MOD_EARTH_KNIFE",
	"MOD_EARTH_LUGER",
	"MOD_EARTH_MACHINEGUN",
	"MOD_EARTH_GATLING_GUN",
	"MOD_EARTH_DUALGATS",
	"MOD_EARTH_MORTAR",
	"MOD_EARTH_MORTAR_GIB",
	"MOD_EARTH_MORTAR_SPLASH",
	"MOD_EARTH_RIFLE",
	"MOD_EARTH_RIFLE_RICOCHET",
	"MOD_EARTH_FLAMETHROWER",
	"MOD_EARTH_NAPALM",
	"MOD_EARTH_BURN",
	"MOD_EARTH_HG",
	"MOD_EARTH_HG_SPLASH",
	"MOD_EARTH_HG_HOLD",
	"MOD_EARTH_HG_SHRAPNEL",
	"MOD_FIST",
	"MOD_CHAINSAW",
	"MOD_DOOM_PISTOL",
	"MOD_DOOM_BOOMSTICK",
	"MOD_DOOM_SHOTGUN",
	"MOD_DOOM_CHAINGUN",
	"MOD_DOOM_ROCKET",
	"MOD_DOOM_ROCKET_GIB",
	"MOD_DOOM_ROCKET_SPLASH",
	"MOD_DOOM_PLASMA",
	"MOD_BFG9000",
	"MOD_BFG9000_FLASH",
	"MOD_SLIPGATE_LIGHTNING_DISCHARGE_LAVA",
	"MOD_SLIPGATE_LIGHTNING_DISCHARGE_SLIME",
	"MOD_SLIPGATE_LIGHTNING_DISCHARGE",
	"MOD_SLIPGATE_AXE",
	"MOD_SLIPGATE_SHOTGUN",
	"MOD_SLIPGATE_SSG",
	"MOD_SLIPGATE_NAILGUN",
	"MOD_SLIPGATE_SNG",
	"MOD_SLIPGATE_GRENADE",
	"MOD_SLIPGATE_GRENADE_GIB",
	"MOD_SLIPGATE_GRENADE_SPLASH",
	"MOD_SLIPGATE_ROCKET",
	"MOD_SLIPGATE_ROCKET_GIB",
	"MOD_SLIPGATE_ROCKET_SPLASH",
	"MOD_SLIPGATE_SHAFT",
	"MOD_STROGG_BLASTER",
	"MOD_STROGG_SHOTGUN",
	"MOD_STROGG_SSG",
	"MOD_STROGG_MACHINEGUN",
	"MOD_STROGG_CHAINGUN",
	"MOD_STROGG_GRENADE",
	"MOD_STROGG_GRENADE_SPLASH",
	"MOD_STROGG_ROCKET",
	"MOD_STROGG_ROCKET_SPLASH",
	"MOD_STROGG_RAILGUN",
	"MOD_STROGG_HYPERBLASTER",
	"MOD_BFG10K",
	"MOD_BFG10K_SPLASH",
	"MOD_BFG10K_LASER",
	"MOD_BFG10K_FLASH",
	"MOD_STROGG_HG",
	"MOD_STROGG_HG_SPLASH",
	"MOD_STROGG_HG_HOLD",
	"MOD_VENGEANCE",
	"MOD_VENGEANCE_SPLASH",
	"MOD_VENGEANCE_SUICIDE",
	"MOD_KEEN_BFG",
	"MOD_KEEN_BFG_SPLASH",
	"MOD_BARREL",
	"MOD_LAVABALL",
	"MOD_BFG_PARTICLE",
	"MOD_Q3BFG_FLASH"
};

#ifdef MISSIONPACK
/*
==================
Kamikaze_DeathActivate
==================
*/
void Kamikaze_DeathActivate( gentity_t *ent ) {
	G_StartKamikaze(ent);
	G_FreeEntity(ent);
}

/*
==================
Kamikaze_DeathTimer
==================
*/
void Kamikaze_DeathTimer( gentity_t *self ) {
	gentity_t *ent;

	ent = G_Spawn();
	ent->classname = "kamikaze timer";
	VectorCopy(self->s.pos.trBase, ent->s.pos.trBase);
	ent->r.svFlags |= SVF_NOCLIENT;
	ent->think = Kamikaze_DeathActivate;
	ent->nextthink = level.time + 5 * 1000;

	ent->activator = self;
}

#endif

/*
==================
CheckAlmostCapture
==================
*/
void CheckAlmostCapture( gentity_t *self, gentity_t *attacker ) {
	gentity_t	*ent;
	vec3_t		dir;
	char		*classname;
	int			unused1, unused2;

	// if this player was carrying a flag
	if ( self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG] ||
		self->client->ps.powerups[PW_NEUTRALFLAG] ) {
		// get the goal flag this player should have been going for
		if ( g_gametype.integer == GT_CTF ) {
			if ( self->client->sess.sessionTeam == TEAM_BLUE ) {
				classname = "team_CTF_blueflag";
			}
			else {
				classname = "team_CTF_redflag";
			}
		}
		else {
			if ( self->client->sess.sessionTeam == TEAM_BLUE ) {
				classname = "team_CTF_redflag";
			}
			else {
				classname = "team_CTF_blueflag";
			}
		}
		ent = NULL;
		do
		{
			ent = G_Find(ent, FOFS(classname), classname);
		} while (ent && (ent->flags & FL_DROPPED_ITEM));
		// if we found the destination flag and it's not picked up
		if (ent && !(ent->r.svFlags & SVF_NOCLIENT) ) {
			// if the player was *very* close
			VectorSubtract( self->client->ps.origin, ent->s.origin, dir );
			if ( VectorLength(dir) < 200 ) {
				gentity_t *te;
				te = G_TempEntity( ent->s.pos.trBase, EV_HOLYSHIT );
				te->r.svFlags |= SVF_BROADCAST;
			}
		}
	}
}

/*
==================
CheckAlmostScored
==================
*/
void CheckAlmostScored( gentity_t *self, gentity_t *attacker ) {
	gentity_t	*ent;
	vec3_t		dir;
	char		*classname;

	// if the player was carrying cubes
	if ( self->client->ps.generic1 ) {
		if ( self->client->sess.sessionTeam == TEAM_BLUE ) {
			classname = "team_redobelisk";
		}
		else {
			classname = "team_blueobelisk";
		}
		ent = G_Find(NULL, FOFS(classname), classname);
		// if we found the destination obelisk
		if ( ent ) {
			// if the player was *very* close
			VectorSubtract( self->client->ps.origin, ent->s.origin, dir );
			if ( VectorLength(dir) < 200 ) {
				self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_HOLYSHIT;
				if ( attacker->client ) {
					attacker->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_HOLYSHIT;
				}
			}
		}
	}
}

/*
==================
player_die
==================
*/
void player_die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath ) {
	gentity_t	*ent;
	int			anim;
	int			contents;
	int			killer;
	int			i;
	char		*killerName, *obit;

	if ( self->client->ps.pm_type == PM_DEAD ) {
		return;
	}

	if ( level.intermissiontime ) {
		return;
	}

	if ( attacker != self && self->client->ps.powerups[PW_VENGEANCE] &&
		meansOfDeath != MOD_UNKNOWN && meansOfDeath != MOD_WATER && meansOfDeath != MOD_SLIME &&
		meansOfDeath != MOD_LAVA && meansOfDeath != MOD_CRUSH && meansOfDeath != MOD_FALLING &&
		meansOfDeath != MOD_SUICIDE && meansOfDeath != MOD_TARGET_LASER && meansOfDeath != MOD_TRIGGER_HURT &&
		meansOfDeath != MOD_LAVABALL ) {
		vec3_t		dir, start;
		gentity_t	*spawner;
		vec3_t		end;
		trace_t		tr;
		vec3_t		start2;
		float		dist, h;

		VectorCopy( self->client->ps.origin, start );
		VectorCopy( self->client->ps.origin, start2 );
		start[2] += 16;
		start2[2] += 32;
		VectorCopy( start, dir );
		dir[2] += 128;
		VectorSubtract( dir, self->client->ps.origin, dir );
		VectorNormalize( dir );
		VectorMA( start, 128, dir, end );
		trap_Trace( &tr, start, NULL, NULL, end, self->s.number, MASK_SOLID );
		if ( tr.fraction != 1.0f ) {
			VectorSubtract( tr.endpos, start, end );
			dist = VectorLength( end );
			h = sqrt( 16384 - dist * dist );
			VectorSubtract( attacker->client->ps.origin, start2, dir );
			VectorNormalize( dir );
			dir[2] = 0;
			VectorMA( tr.endpos, h, dir, end );
			VectorSubtract( end, start2, dir );
			VectorNormalize( dir );
		}
		spawner = G_Spawn();
		spawner->parent = self;
		spawner->classname = "skullSpawner";
		spawner->vengTarget = attacker;
		VectorCopy( start, spawner->r.currentOrigin );
		VectorCopy( dir, spawner->r.currentAngles );
		spawner->think = Vengeance_SkullSpawner;
		spawner->nextthink = level.time + 200;
		trap_LinkEntity( spawner );
	} else if ( meansOfDeath != MOD_VENGEANCE_SUICIDE ) {
		self->client->ps.eFlags &= ~EF_KAMIKAZE;
	}

	if ( self->client->sess.playerClass == CLASS_EARTH && self->client->ps.weaponstate == WEAPON_PRIME ) {
		gentity_t	*bolt;
		vec3_t		dir;

		VectorSet( dir, 0, 0, -1 );
		bolt = G_Spawn();
		bolt->think = G_ExplodeEarthMissile;
		bolt->nextthink = level.time + self->client->ps.weaponTime;
		bolt->s.eType = ET_EARTHMISSILE;
		bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
		bolt->s.weapon = WP_HANDGRENADES;
		bolt->s.eFlags = EF_BOUNCE_HALF;
		bolt->r.ownerNum = self->s.number;
		bolt->parent = self;
		bolt->clipmask = MASK_SHOT;
		bolt->target_ent = NULL;
		bolt->classname = "handgrenade";
		bolt->damage = 100;
		bolt->splashDamage = 100;
		bolt->splashRadius = 150;
		bolt->methodOfDeath = MOD_EARTH_HG;
		bolt->splashMethodOfDeath = MOD_EARTH_HG_SPLASH;
		bolt->s.pos.trType = TR_GRAVITY;
		bolt->s.pos.trTime = level.time;
		VectorCopy( self->client->ps.origin, bolt->s.pos.trBase );
		VectorScale( dir, 0, bolt->s.pos.trDelta );
		SnapVector( bolt->s.pos.trDelta );
		VectorCopy( self->client->ps.origin, bolt->r.currentOrigin );
		trap_LinkEntity( bolt );
	}

	if ( self->client->sess.playerClass == CLASS_STROGG && self->client->ps.weaponstate == WEAPON_PRIME ) {
		gentity_t	*bolt;
		vec3_t		dir;

		VectorSet( dir, 0, 0, 1 );
		bolt = G_Spawn();
		bolt->classname = "blownhandgrenade";
		bolt->nextthink = level.time;
		bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
		bolt->s.weapon = WP_HANDGRENADES;
		bolt->s.eFlags = EF_BOUNCE_HALF;
		bolt->r.ownerNum = self->s.number;
		bolt->parent = self;
		bolt->damage = 120;
		bolt->splashDamage = 120;
		bolt->splashRadius = 160;
		bolt->methodOfDeath = MOD_STROGG_HG;
		bolt->splashMethodOfDeath = MOD_STROGG_HG_HOLD;
		bolt->clipmask = MASK_SHOT;
		bolt->target_ent = NULL;
		bolt->think = G_ExplodeStroggMissile;
		bolt->s.eType = ET_STROGGMISSILE;
		bolt->s.pos.trType = TR_GRAVITY;
		bolt->s.pos.trTime = level.time;
		VectorCopy( self->client->ps.origin, bolt->s.pos.trBase );
		VectorScale( dir, 0, bolt->s.pos.trDelta );
		SnapVector( bolt->s.pos.trDelta );
		VectorCopy( self->client->ps.origin, bolt->r.currentOrigin );
		trap_LinkEntity( bolt );
	}

	// check for an almost capture
	CheckAlmostCapture( self, attacker );

	if (self->client && self->client->hook) {
		Weapon_HookFree(self->client->hook);
	}
	self->client->ps.pm_type = PM_DEAD;

	if ( attacker ) {
		killer = attacker->s.number;
		if ( attacker->client ) {
			killerName = attacker->client->pers.netname;
		} else {
			killerName = "<non-client>";
		}
	} else {
		killer = ENTITYNUM_WORLD;
		killerName = "<world>";
	}

	if ( killer < 0 || killer >= MAX_CLIENTS ) {
		killer = ENTITYNUM_WORLD;
		killerName = "<world>";
	}

	if ( self->client->ps.stats[STAT_HEALTH] <= GIB_HEALTH ) {
		if ( meansOfDeath == MOD_SLIPGATE_ROCKET || meansOfDeath == MOD_SLIPGATE_ROCKET_SPLASH ) {
			meansOfDeath = MOD_SLIPGATE_ROCKET_GIB;
		} else if ( meansOfDeath == MOD_SLIPGATE_GRENADE || meansOfDeath == MOD_SLIPGATE_GRENADE_SPLASH ) {
			meansOfDeath = MOD_SLIPGATE_GRENADE_GIB;
		} else if ( meansOfDeath == MOD_DOOM_ROCKET || meansOfDeath == MOD_DOOM_ROCKET_SPLASH ) {
			meansOfDeath = MOD_DOOM_ROCKET_GIB;
		} else if ( meansOfDeath == MOD_EARTH_MORTAR || meansOfDeath == MOD_EARTH_MORTAR_SPLASH ) {
			meansOfDeath = MOD_EARTH_MORTAR_GIB;
		}
	}

	if ( meansOfDeath < 0 || meansOfDeath >= sizeof( modNames ) / sizeof( modNames[0] ) ) {
		obit = "<bad obituary>";
	} else {
		obit = modNames[ meansOfDeath ];
	}

	G_LogPrintf("Kill: %i %i %i: %s killed %s by %s\n", 
		killer, self->s.number, meansOfDeath, killerName, 
		self->client->pers.netname, obit );

	// broadcast the death event to everyone
	if ( attacker->isShooter && attacker->obituary ) {
		trap_SendServerCommand( -1, va( "print \"%s" S_COLOR_WHITE " %s\n\"", self->client->pers.netname, attacker->obituary ) );
	} else {
		ent = G_TempEntity( self->r.currentOrigin, EV_OBITUARY );
		ent->s.eventParm = meansOfDeath;
		ent->s.otherEntityNum = self->s.number;
		ent->s.otherEntityNum2 = killer;
		ent->r.svFlags = SVF_BROADCAST;	// send to everyone
	}

	self->enemy = attacker;

	self->client->ps.persistant[PERS_KILLED]++;

	if (attacker && attacker->client) {
		attacker->client->lastkilled_client = self->s.number;

		if ( attacker == self || OnSameTeam (self, attacker ) ) {
			AddScore( attacker, self->r.currentOrigin, -1 );
		} else {
			AddScore( attacker, self->r.currentOrigin, 1 );

			if( meansOfDeath == MOD_GAUNTLET || meansOfDeath == MOD_FIST ||
				meansOfDeath == MOD_EARTH_KNIFE || meansOfDeath == MOD_SLIPGATE_AXE ||
				meansOfDeath == MOD_STROGG_BLASTER ) {
				
				// play humiliation on player
				attacker->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;

				// add the sprite over the player's head
				attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
				attacker->client->ps.eFlags |= EF_AWARD_GAUNTLET;
				attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

				// also play humiliation on target
				self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_GAUNTLETREWARD;
			}

			// check for two kills in a short amount of time
			// if this is close enough to the last kill, give a reward sound
			if ( level.time - attacker->client->lastKillTime < CARNAGE_REWARD_TIME ) {
				// play excellent on player
				attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;

				// add the sprite over the player's head
				attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
				attacker->client->ps.eFlags |= EF_AWARD_EXCELLENT;
				attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			attacker->client->lastKillTime = level.time;

		}
	} else {
		AddScore( self, self->r.currentOrigin, -1 );
	}

	// Add team bonuses
	Team_FragBonuses(self, inflictor, attacker);

	// if I committed suicide, the flag does not fall, it returns.
	if (meansOfDeath == MOD_SUICIDE) {
		if ( self->client->ps.powerups[PW_NEUTRALFLAG] ) {		// only happens in One Flag CTF
			Team_ReturnFlag( TEAM_FREE );
			self->client->ps.powerups[PW_NEUTRALFLAG] = 0;
		}
		else if ( self->client->ps.powerups[PW_REDFLAG] ) {		// only happens in standard CTF
			Team_ReturnFlag( TEAM_RED );
			self->client->ps.powerups[PW_REDFLAG] = 0;
		}
		else if ( self->client->ps.powerups[PW_BLUEFLAG] ) {	// only happens in standard CTF
			Team_ReturnFlag( TEAM_BLUE );
			self->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
	}

	if ( meansOfDeath == MOD_TELEFRAG && self->client->ps.powerups[PW_BATTLESUIT] ) {
		gentity_t *te;
		te = G_TempEntity( self->s.pos.trBase, EV_HOLYSHIT );
		te->r.svFlags |= SVF_BROADCAST;
	}

	// if client is in a nodrop area, don't drop anything (but return CTF flags!)
	contents = trap_PointContents( self->r.currentOrigin, -1 );
	if ( !( contents & CONTENTS_NODROP )) {
		TossClientItems( self, qfalse );
	}
	else {
		if ( self->client->ps.powerups[PW_NEUTRALFLAG] ) {		// only happens in One Flag CTF
			Team_ReturnFlag( TEAM_FREE );
		}
		else if ( self->client->ps.powerups[PW_REDFLAG] ) {		// only happens in standard CTF
			Team_ReturnFlag( TEAM_RED );
		}
		else if ( self->client->ps.powerups[PW_BLUEFLAG] ) {	// only happens in standard CTF
			Team_ReturnFlag( TEAM_BLUE );
		}
	}

	Cmd_Score_f( self );		// show scores
	// send updated scores to any clients that are following this one,
	// or they would get stale scoreboards
	for ( i = 0 ; i < level.maxclients ; i++ ) {
		gclient_t	*client;

		client = &level.clients[i];
		if ( client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( client->sess.sessionTeam != TEAM_SPECTATOR ) {
			continue;
		}
		if ( client->sess.spectatorClient == self->s.number ) {
			Cmd_Score_f( g_entities + i );
		}
	}

	self->takedamage = qtrue;	// can still be gibbed

	self->s.weapon = WP_NONE;
	self->s.powerups = 0;
	self->r.contents = CONTENTS_CORPSE;

	self->s.angles[0] = 0;
	self->s.angles[2] = 0;
	LookAtKiller (self, inflictor, attacker);

	VectorCopy( self->s.angles, self->client->ps.viewangles );

	self->s.loopSound = 0;

	self->r.maxs[2] = -8;

	// don't allow respawn until the death anim is done
	// g_forcerespawn may force spawning at some later time
	self->client->respawnTime = level.time + 1700;

	// remove powerups
	memset( self->client->ps.powerups, 0, sizeof(self->client->ps.powerups) );

	// never gib in a nodrop
	if ( self->health <= GIB_HEALTH && !(contents & CONTENTS_NODROP) && g_blood.integer ) {
		// gib death
		GibEntity( self, killer );
	} else {
		// normal death
		static int i;

		switch ( i ) {
		case 0:
			anim = BOTH_DEATH1;
			break;
		case 1:
			anim = BOTH_DEATH2;
			break;
		case 2:
		default:
			anim = BOTH_DEATH3;
			break;
		}

		// for the no-blood option, we need to prevent the health
		// from going to gib level
		if ( self->health <= GIB_HEALTH ) {
			self->health = GIB_HEALTH+1;
		}

		self->client->ps.legsAnim = 
			( ( self->client->ps.legsAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;
		self->client->ps.torsoAnim = 
			( ( self->client->ps.torsoAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;

		if ( meansOfDeath == MOD_WATER ) {
			G_AddEvent( self, EV_DROWN, killer );
		} else {
			G_AddEvent( self, EV_DEATH1 + i, killer );
		}

		// the body can still be gibbed
		self->die = body_die;

		// globally cycle through the different death animations
		i = ( i + 1 ) % 3;
	}

	if ( self->client && self->client->hook ) {
		Weapon_HookFree( self->client->hook );
	}

	self->client->ps.stats[STAT_ARMOR] &= ~ARMOR_GREEN;
	self->client->ps.stats[STAT_ARMOR] &= ~ARMOR_YELLOW;
	self->client->ps.stats[STAT_ARMOR] &= ~ARMOR_RED;
	self->client->ps.stats[STAT_ARMOR] &= ~ARMOR_SHARD;
	self->client->ps.stats[STAT_ARMOR] &= ~256;
	self->client->ps.stats[STAT_11] = 0;
	self->client->ps.stats[STAT_TIME] = 0;
	self->client->ps.stats[STAT_TIME2] = 0;

	trap_LinkEntity (self);

}


/*
================
CheckArmor
================
*/
int CheckArmor (gentity_t *ent, int damage, int dflags)
{
	gclient_t	*client;
	int			save = 0;
	int			count = 0;

	if (!damage)
		return 0;

	client = ent->client;

	if (!client)
		return 0;

	if (dflags & DAMAGE_NO_ARMOR)
		return 0;

	// armor
	count = client->ps.stats[STAT_ARMOR];
	switch ( client->sess.playerClass ) {
	case CLASS_EARTH:
		save = ceil( damage * 0.9 );
		break;
	case CLASS_DOOM:
		if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_SHARD ) {
			save = ceil( damage * 0.5 );
		} else if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_GREEN ) {
			save = ceil( damage * 0.33 );
		}
		break;
	case CLASS_SLIPGATE:
		if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_RED ) {
			save = ceil( damage * 0.8 );
		} else if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_YELLOW ) {
			save = ceil( damage * 0.6 );
		} else {
			save = ceil( damage * 0.3 );
		}
		break;
	case CLASS_STROGG:
		if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_RED ) {
			save = ceil( damage * 0.85 );
		} else if ( client->ps.stats[STAT_ARMORTYPE] & ARMOR_YELLOW ) {
			save = ceil( damage * 0.75 );
		} else {
			save = ceil( damage * 0.66 );
		}
		break;
	default:
		save = ceil( damage * ARMOR_PROTECTION );
		break;
	}
	if (save >= count)
		save = count;

	if (!save)
		return 0;

	client->ps.stats[STAT_ARMOR] -= save;
	if ( client->ps.stats[STAT_ARMOR] <= 0 ) {
		client->ps.stats[STAT_ARMORTYPE] &= ~ARMOR_GREEN;
		client->ps.stats[STAT_ARMORTYPE] &= ~ARMOR_YELLOW;
		client->ps.stats[STAT_ARMORTYPE] &= ~ARMOR_RED;
		client->ps.stats[STAT_ARMORTYPE] &= ~ARMOR_SHARD;
		client->ps.stats[STAT_ARMORTYPE] &= ~256;
	}

	return save;
}

/*
================
RaySphereIntersections
================
*/
int RaySphereIntersections( vec3_t origin, float radius, vec3_t point, vec3_t dir, vec3_t intersections[2] ) {
	float b, c, d, t;

	//	| origin - (point + t * dir) | = radius
	//	a = dir[0]^2 + dir[1]^2 + dir[2]^2;
	//	b = 2 * (dir[0] * (point[0] - origin[0]) + dir[1] * (point[1] - origin[1]) + dir[2] * (point[2] - origin[2]));
	//	c = (point[0] - origin[0])^2 + (point[1] - origin[1])^2 + (point[2] - origin[2])^2 - radius^2;

	// normalize dir so a = 1
	VectorNormalize(dir);
	b = 2 * (dir[0] * (point[0] - origin[0]) + dir[1] * (point[1] - origin[1]) + dir[2] * (point[2] - origin[2]));
	c = (point[0] - origin[0]) * (point[0] - origin[0]) +
		(point[1] - origin[1]) * (point[1] - origin[1]) +
		(point[2] - origin[2]) * (point[2] - origin[2]) -
		radius * radius;

	d = b * b - 4 * c;
	if (d > 0) {
		t = (- b + sqrt(d)) / 2;
		VectorMA(point, t, dir, intersections[0]);
		t = (- b - sqrt(d)) / 2;
		VectorMA(point, t, dir, intersections[1]);
		return 2;
	}
	else if (d == 0) {
		t = (- b ) / 2;
		VectorMA(point, t, dir, intersections[0]);
		return 1;
	}
	return 0;
}

#ifdef MISSIONPACK
/*
================
G_InvulnerabilityEffect
================
*/
int G_InvulnerabilityEffect( gentity_t *targ, vec3_t dir, vec3_t point, vec3_t impactpoint, vec3_t bouncedir ) {
	gentity_t	*impact;
	vec3_t		intersections[2], vec;
	int			n;

	if ( !targ->client ) {
		return qfalse;
	}
	VectorCopy(dir, vec);
	VectorInverse(vec);
	// sphere model radius = 42 units
	n = RaySphereIntersections( targ->client->ps.origin, 42, point, vec, intersections);
	if (n > 0) {
		impact = G_TempEntity( targ->client->ps.origin, EV_INVUL_IMPACT );
		VectorSubtract(intersections[0], targ->client->ps.origin, vec);
		vectoangles(vec, impact->s.angles);
		impact->s.angles[0] += 90;
		if (impact->s.angles[0] > 360)
			impact->s.angles[0] -= 360;
		if ( impactpoint ) {
			VectorCopy( intersections[0], impactpoint );
		}
		if ( bouncedir ) {
			VectorCopy( vec, bouncedir );
			VectorNormalize( bouncedir );
		}
		return qtrue;
	}
	else {
		return qfalse;
	}
}
#endif
/*
============
T_Damage

targ		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: targ=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted
knockback	force to be applied against targ as a result of the damage

inflictor, attacker, dir, and point can be NULL for environmental effects

dflags		these flags are used to control how T_Damage works
	DAMAGE_RADIUS			damage was indirect (from a nearby explosion)
	DAMAGE_NO_ARMOR			armor does not protect from this damage
	DAMAGE_NO_KNOCKBACK		do not affect velocity, just view angles
	DAMAGE_NO_PROTECTION	kills godmode, armor, everything
============
*/

void G_Damage( gentity_t *targ, gentity_t *inflictor, gentity_t *attacker,
			   vec3_t dir, vec3_t point, int damage, int dflags, int mod ) {
	gclient_t	*client;
	int			take;
	int			save;
	int			asave;
	int			knockback;
	int			max;
#ifdef MISSIONPACK
	vec3_t		bouncedir, impactpoint;
#endif

	if (!targ->takedamage) {
		return;
	}

	if ( targ->client && targ->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		return;
	}

	// the intermission has allready been qualified for, so don't
	// allow any extra scoring
	if ( level.intermissionQueued ) {
		return;
	}
	if ( !inflictor ) {
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if ( !attacker ) {
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	// shootable doors / buttons don't actually have any health
	if ( targ->s.eType == ET_MOVER ) {
		if ( targ->use && targ->moverState == MOVER_POS1 ) {
			targ->use( targ, inflictor, attacker );
		}
		return;
	}
	if ( targ->s.eType == ET_BREAKABLE ) {
		targ->health -= damage;
		G_BreakGlass( targ, point, mod );
		return;
	}
	if ( targ->s.eType == ET_EXPLODEBARREL ) {
		targ->health -= damage;
		G_ExplodeBarrel( targ, point, mod, inflictor->s.pos.trDelta );
		return;
	}

	if ( attacker->client && attacker->client->ps.powerups[PW_AMPLIFIER] ) {
		if ( attacker->client->ps.powerups[PW_QUAD] ) {
			damage *= 1.5;
		} else {
			damage *= 2;
		}
	}

	client = targ->client;

	if ( client ) {
		if ( client->noclip ) {
			return;
		}
	}

	if ( !dir ) {
		dflags |= DAMAGE_NO_KNOCKBACK;
	} else {
		VectorNormalize(dir);
	}

	knockback = damage;

	// reduce damage by the attacker's handicap value
	// unless they are rocket jumping
	if ( attacker->client && attacker != targ ) {
		max = attacker->client->pers.maxHealth;
		damage = damage * max / 100;
	}

	if ( knockback > 200 ) {
		knockback = 200;
	}
	if ( attacker->client->sess.playerClass == CLASS_DOOM && attacker->client->ps.weapon == WP_MACHINEGUN ) {
		knockback = -15;
	}
	if ( targ->flags & FL_NO_KNOCKBACK ) {
		knockback = 0;
	}
	if ( dflags & DAMAGE_NO_KNOCKBACK ) {
		knockback = 0;
	}

	// figure momentum add, even if the damage won't be taken
	if ( knockback && targ->client ) {
		vec3_t	kvel;
		float	mass;

		mass = 200;

		if ( attacker->client->sess.playerClass == CLASS_EARTH ) {
			if ( attacker->client->ps.weapon == WP_ROCKET_LAUNCHER ) {
				if ( targ->client && targ == attacker ) {
					knockback *= 1.5;
				} else {
					knockback *= 1.3;
				}
			}
			VectorScale (dir, g_knockback.value * (float)knockback / mass, kvel);
			VectorAdd (targ->client->ps.velocity, kvel, targ->client->ps.velocity);
		} else if ( attacker->client->sess.playerClass == CLASS_DOOM ) {
			if ( attacker->client->ps.weapon == WP_MACHINEGUN ) {
				VectorScale (dir, g_knockback.value * (float)knockback / mass, kvel);
				VectorSubtract (attacker->client->ps.velocity, kvel, attacker->client->ps.velocity);
				targ->client->ps.pm_flags |= PMF_TIME_NOACCEL;
				targ->client->ps.pm_time = 35;
				knockback = 50;
			} else {
				if ( mod == MOD_DOOM_ROCKET_SPLASH ) {
					knockback *= 0.95;
				} else {
					knockback *= 1.25;
				}
				VectorScale (dir, g_knockback.value * (float)knockback / mass, kvel);
				VectorAdd (targ->client->ps.velocity, kvel, targ->client->ps.velocity);
			}
		} else if ( attacker->client->sess.playerClass == CLASS_SLIPGATE ) {
			if ( targ->client && targ == attacker ) {
				VectorScale (dir, g_knockback.value / 220.0f * (float)knockback, kvel);
			} else {
				if ( mod == MOD_SLIPGATE_GRENADE_SPLASH || mod == MOD_SLIPGATE_ROCKET_SPLASH ) {
					if ( attacker->client->ps.powerups[PW_QUAD] ) {
						knockback = G_SlipgateSplashKnockback( damage, g_quadfactor.value );
					} else {
						knockback = G_SlipgateSplashKnockback( damage, 0 );
					}
					if ( knockback > 200 ) {
						knockback = 200;
					}
				}
				VectorScale (dir, g_knockback.value / 125.0f * (float)knockback, kvel);
			}
			VectorAdd (targ->client->ps.velocity, kvel, targ->client->ps.velocity);
		} else if ( attacker->client->sess.playerClass == CLASS_STROGG ) {
			if ( targ->client && targ == attacker ) {
				VectorScale (dir, g_knockback.value * (float)knockback / mass, kvel);
			} else {
				VectorScale (dir, g_knockback.value / 2.0f * (float)knockback / mass, kvel);
			}
			VectorAdd (targ->client->ps.velocity, kvel, targ->client->ps.velocity);
		} else {
			VectorScale (dir, g_knockback.value * (float)knockback / mass, kvel);
			VectorAdd (targ->client->ps.velocity, kvel, targ->client->ps.velocity);
		}

		// set the timer so that the other client can't cancel
		// out the movement immediately
		if ( !targ->client->ps.pm_time ) {
			int		t;

			t = knockback * 2;
			if ( t < 50 ) {
				t = 50;
			}
			if ( t > 200 ) {
				t = 200;
			}
			targ->client->ps.pm_time = t;
			targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		}
	}

	// check for completely getting out of the damage
	if ( !(dflags & DAMAGE_NO_PROTECTION) ) {

		// if TF_NO_FRIENDLY_FIRE is set, don't do damage to the target
		// if the attacker was on the same team
		if ( targ != attacker && OnSameTeam (targ, attacker)  ) {
			if ( !g_friendlyFire.integer ) {
				return;
			}
		}

		// check for godmode
		if ( targ->flags & FL_GODMODE ) {
			return;
		}
	}

	// battlesuit protects from all radius damage (but takes knockback)
	// and protects 50% against all damage
	if ( client && client->ps.powerups[PW_BATTLESUIT] ) {
		if ( !( dflags & DAMAGE_NO_PROTECTION ) ) {
			G_AddEvent( targ, EV_POWERUP_BATTLESUIT, 0 );
			if ( ( mod == MOD_FALLING ) || ( client->ps.pm_flags & PMF_SPAWNPROTECT ) || ( targ == attacker ) ) {
				return;
			}
			if ( dflags & DAMAGE_RADIUS ) {
				if ( g_invulnSplashFactor.integer >= 100 ) {
					return;
				}
				damage = damage * ( ( 100.0f - g_invulnSplashFactor.integer ) / 100.0f );
			} else {
				if ( g_invulnFactor.integer >= 100 ) {
					return;
				}
				damage = damage * ( ( 100.0f - g_invulnFactor.integer ) / 100.0f );
			}
		}
	}

	if ( client && client->ps.powerups[PW_DISRUPTOR] && !( dflags & DAMAGE_NO_PROTECTION ) ) {
		damage *= 0.5;
	}

	// add to the attacker's hit counter (if the target isn't a general entity like a prox mine)
	if ( attacker->client && targ != attacker && targ->health > 0
			&& targ->s.eType != ET_MISSILE
			&& targ->s.eType != ET_GENERAL) {
		if ( OnSameTeam( targ, attacker ) ) {
			attacker->client->ps.persistant[PERS_HITS]--;
		} else {
			attacker->client->ps.persistant[PERS_HITS]++;
		}
		attacker->client->ps.persistant[PERS_ATTACKEE_ARMOR] = (targ->health<<8)|(client->ps.stats[STAT_ARMOR]);
	}

	// always give half damage if hurting self
	// calculated after knockback, so rocket jumping works
	if ( targ == attacker && mod != MOD_SUICIDE && mod != MOD_EARTH_RIFLE_RICOCHET ) {
		damage *= 0.5;
	}

	if ( damage < 1 ) {
		damage = 1;
	}
	take = damage;
	save = 0;

	// save some from armor
	if ( !( dflags & DAMAGE_NO_PROTECTION ) ) {
		asave = CheckArmor (targ, take, dflags);
		take -= asave;
	}

	if ( g_debugDamage.integer ) {
		G_Printf( "%i: client:%i health:%i damage:%i armor:%i\n", level.time, targ->s.number,
			targ->health, take, asave );
	}

	// add to the damage inflicted on a player this frame
	// the total will be turned into screen blends and view angle kicks
	// at the end of the frame
	if ( client ) {
		if ( attacker ) {
			client->ps.persistant[PERS_ATTACKER] = attacker->s.number;
		} else {
			client->ps.persistant[PERS_ATTACKER] = ENTITYNUM_WORLD;
		}
		client->damage_armor += asave;
		client->damage_blood += take;
		client->damage_knockback += knockback;
		if ( dir ) {
			VectorCopy ( dir, client->damage_from );
			client->damage_fromWorld = qfalse;
		} else {
			VectorCopy ( targ->r.currentOrigin, client->damage_from );
			client->damage_fromWorld = qtrue;
		}
	}

	// See if it's the player hurting the emeny flag carrier
#ifdef MISSIONPACK
	if( g_gametype.integer == GT_CTF || g_gametype.integer == GT_1FCTF ) {
#else	
	if( g_gametype.integer == GT_CTF) {
#endif
		Team_CheckHurtCarrier(targ, attacker);
	}

	if (targ->client) {
		// set the last client who damaged the target
		targ->client->lasthurt_client = attacker->s.number;
		targ->client->lasthurt_mod = mod;
	}

	// do the damage
	if (take) {
		targ->health = targ->health - take;
		if ( targ->client ) {
			targ->client->ps.stats[STAT_HEALTH] = targ->health;
		}
			
		if ( targ->health <= 0 ) {
			if ( client )
				targ->flags |= FL_NO_KNOCKBACK;

			if (targ->health < -999)
				targ->health = -999;

			targ->enemy = attacker;
			targ->die (targ, inflictor, attacker, take, mod);
			return;
		} else if ( targ->pain ) {
			targ->pain (targ, attacker, take);
		}
	}

}


/*
============
CanDamage

Returns qtrue if the inflictor can directly damage the target.  Used for
explosions and melee attacks.
============
*/
qboolean CanDamage (gentity_t *targ, vec3_t origin) {
	vec3_t	dest;
	trace_t	tr;
	vec3_t	midpoint;

	// use the midpoint of the bounds instead of the origin, because
	// bmodels may have their origin is 0,0,0
	VectorAdd (targ->r.absmin, targ->r.absmax, midpoint);
	VectorScale (midpoint, 0.5, midpoint);

	VectorCopy (midpoint, dest);
	trap_Trace ( &tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.fraction == 1.0 || tr.entityNum == targ->s.number)
		return qtrue;

	// this should probably check in the plane of projection, 
	// rather than in world coordinate, and also include Z
	VectorCopy (midpoint, dest);
	dest[0] += 15.0;
	dest[1] += 15.0;
	trap_Trace ( &tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.fraction == 1.0)
		return qtrue;

	VectorCopy (midpoint, dest);
	dest[0] += 15.0;
	dest[1] -= 15.0;
	trap_Trace ( &tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.fraction == 1.0)
		return qtrue;

	VectorCopy (midpoint, dest);
	dest[0] -= 15.0;
	dest[1] += 15.0;
	trap_Trace ( &tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.fraction == 1.0)
		return qtrue;

	VectorCopy (midpoint, dest);
	dest[0] -= 15.0;
	dest[1] -= 15.0;
	trap_Trace ( &tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.fraction == 1.0)
		return qtrue;


	return qfalse;
}


/*
============
G_RadiusDamage
============
*/
qboolean G_RadiusDamage ( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod) {
	float		points, dist;
	gentity_t	*ent;
	int			entityList[MAX_GENTITIES];
	int			numListedEntities;
	vec3_t		mins, maxs;
	vec3_t		v;
	vec3_t		dir;
	int			i, e;
	qboolean	hitClient = qfalse;

	if ( radius < 1 ) {
		radius = 1;
	}

	for ( i = 0 ; i < 3 ; i++ ) {
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	numListedEntities = trap_EntitiesInBox( mins, maxs, entityList, MAX_GENTITIES );

	for ( e = 0 ; e < numListedEntities ; e++ ) {
		ent = &g_entities[entityList[ e ]];

		if (ent == ignore)
			continue;
		if (!ent->takedamage)
			continue;
		if ( mod == MOD_VENGEANCE_SPLASH && ent->s.eType == ET_VENGEANCEMISSILE )
			continue;

		// find the distance from the edge of the bounding box
		for ( i = 0 ; i < 3 ; i++ ) {
			if ( origin[i] < ent->r.absmin[i] ) {
				v[i] = ent->r.absmin[i] - origin[i];
			} else if ( origin[i] > ent->r.absmax[i] ) {
				v[i] = origin[i] - ent->r.absmax[i];
			} else {
				v[i] = 0;
			}
		}

		dist = VectorLength( v );
		if ( dist >= radius ) {
			continue;
		}

		points = damage * ( 1.0 - dist / radius );

		if( CanDamage (ent, origin) ) {
			if( LogAccuracyHit( ent, attacker ) ) {
				hitClient = qtrue;
			}
			VectorSubtract (ent->r.currentOrigin, origin, dir);
			// push the center of mass higher than the origin so players
			// get knocked into the air more
			dir[2] += 24;
			G_Damage (ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod);
			if ( mod == MOD_EARTH_FLAMETHROWER ) {
				if ( ent == attacker || !OnSameTeam( ent, attacker ) || g_friendlyFire.integer ) {
					G_IgnitePlayer( attacker, ent );
				}
			}
		}
	}

	return hitClient;
}

/*
============
G_DoomRadiusDamage
============
*/
qboolean G_DoomRadiusDamage( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod ) {
	float		points, dist;
	gentity_t	*ent = NULL;
	vec3_t		v;
	vec3_t		dir;
	vec3_t		point;
	int			i;
	qboolean	hitClient = qfalse;

	while ( ( ent = findradius( ent, origin, radius ) ) != NULL ) {
		if ( ent == ignore )
			continue;
		if ( !ent->takedamage )
			continue;

		for ( i = 0 ; i < 3 ; i++ ) {
			v[i] = ent->r.absmin[i] + ( ent->r.absmax[i] - ent->r.absmin[i] ) * 0.5;
		}
		VectorSubtract( origin, v, v );
		dist = VectorLength( v ) - 11;
		if ( dist < 0 ) {
			dist = 0;
		}
		points = damage - dist;
		if ( attacker->client->ps.powerups[PW_QUAD] ) {
			points *= g_quadfactor.value;
		}
		if ( attacker->damagefactor ) {
			points *= attacker->damagefactor;
		}
		if ( points > 0 ) {
			if ( CanDamage( ent, origin ) ) {
				if ( LogAccuracyHit( ent, attacker ) ) {
					hitClient = qtrue;
				}
				VectorSubtract( ent->r.currentOrigin, origin, dir );
				VectorMA( origin, -11, dir, point );
				G_Damage( ent, NULL, attacker, dir, point, (int)points, DAMAGE_RADIUS, mod );
			}
		}
	}

	return hitClient;
}

/*
============
G_EarthRadiusDamage
============
*/
qboolean G_EarthRadiusDamage( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod ) {
	float		points, dist;
	gentity_t	*ent = NULL;
	vec3_t		v;
	vec3_t		dir;
	int			i;
	qboolean	hitClient = qfalse;

	while ( ( ent = findradius( ent, origin, radius ) ) != NULL ) {
		if ( ent == ignore )
			continue;
		if ( !ent->takedamage )
			continue;

		for ( i = 0 ; i < 3 ; i++ ) {
			v[i] = ent->r.absmin[i] + ( ent->r.absmax[i] - ent->r.absmin[i] ) * 0.5;
		}
		VectorSubtract( origin, v, v );
		dist = VectorLength( v );
		if ( radius <= 0 ) {
			radius = 1;
		}
		points = damage * ( 1.0 - ( dist / radius ) * 0.75 );
		if ( points > 0 ) {
			if ( CanDamage( ent, origin ) ) {
				if ( LogAccuracyHit( ent, attacker ) ) {
					hitClient = qtrue;
				}
				VectorSubtract( ent->r.currentOrigin, origin, dir );
				G_Damage( ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod );
			}
		}
	}

	return hitClient;
}

/*
============
G_SlipgateRadiusDamage
============
*/
qboolean G_SlipgateRadiusDamage( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod ) {
	float		points;
	gentity_t	*ent = NULL;
	vec3_t		v;
	vec3_t		dir;
	int			i;
	qboolean	hitClient = qfalse;

	while ( ( ent = findradius( ent, origin, radius + 20 ) ) != NULL ) {
		if ( ent == ignore )
			continue;
		if ( !ent->takedamage )
			continue;

		for ( i = 0 ; i < 3 ; i++ ) {
			v[i] = ent->r.absmin[i] + ( ent->r.absmax[i] - ent->r.absmin[i] ) * 0.5;
		}
		VectorSubtract( origin, v, v );
		if ( attacker == ent ) {
			points = damage - 0.5 * VectorLength( v );
		} else {
			points = damage - 0.75 * ( VectorLength( v ) - 10 );
		}
		if ( attacker->client->ps.powerups[PW_QUAD] ) {
			points *= g_quadfactor.value;
		}
		if ( attacker->damagefactor ) {
			points *= attacker->damagefactor;
		}
		if ( points > 0 ) {
			if ( CanDamage( ent, origin ) ) {
				if ( LogAccuracyHit( ent, attacker ) ) {
					hitClient = qtrue;
				}
				VectorSubtract( ent->r.currentOrigin, origin, dir );
				G_Damage( ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod );
			}
		}
	}

	return hitClient;
}

/*
============
G_SlipgateSplashKnockback
============
*/
int G_SlipgateSplashKnockback( int damage, int quad ) {
	int kb;
	int dist;
	int base;

	base = 120;
	dist = ( 120 - damage ) / 0.75 + 10;
	kb = base - 0.5 * dist;
	if ( quad ) {
		kb *= quad;
	}
	return kb;
}

/*
============
G_StroggRadiusDamage
============
*/
qboolean G_StroggRadiusDamage( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod ) {
	float		points;
	gentity_t	*ent = NULL;
	vec3_t		v;
	vec3_t		dir;
	int			i;
	qboolean	hitClient = qfalse;

	while ( ( ent = findradius( ent, origin, radius ) ) != NULL ) {
		if ( ent == ignore )
			continue;
		if ( !ent->takedamage )
			continue;

		for ( i = 0 ; i < 3 ; i++ ) {
			v[i] = ent->r.absmin[i] + ( ent->r.absmax[i] - ent->r.absmin[i] ) * 0.5;
		}
		VectorSubtract( origin, v, v );
		points = damage - 0.5 * VectorLength( v );
		if ( attacker->damagefactor ) {
			points *= attacker->damagefactor;
		}
		if ( points > 0 ) {
			if ( CanDamage( ent, origin ) ) {
				if ( LogAccuracyHit( ent, attacker ) ) {
					hitClient = qtrue;
				}
				VectorSubtract( ent->r.currentOrigin, origin, dir );
				G_Damage( ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod );
			}
		}
	}

	return hitClient;
}

/*
============
G_WaterRadiusDamage
============
*/
qboolean G_WaterRadiusDamage( vec3_t origin, gentity_t *attacker, float damage, float radius,
					 gentity_t *ignore, int mod ) {
	float		points, dist;
	gentity_t	*ent;
	int			entityList[MAX_GENTITIES];
	int			numListedEntities;
	vec3_t		mins, maxs;
	vec3_t		v;
	vec3_t		dir;
	int			i, e;
	qboolean	hitClient = qfalse;

	if ( radius < 1 ) {
		radius = 1;
	}

	for ( i = 0 ; i < 3 ; i++ ) {
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	numListedEntities = trap_EntitiesInBox( mins, maxs, entityList, MAX_GENTITIES );

	for ( e = 0 ; e < numListedEntities ; e++ ) {
		ent = &g_entities[entityList[ e ]];

		if (ent == ignore)
			continue;
		if (!ent->takedamage)
			continue;

		// find the distance from the edge of the bounding box
		for ( i = 0 ; i < 3 ; i++ ) {
			if ( origin[i] < ent->r.absmin[i] )
				v[i] = ent->r.absmin[i] - origin[i];
			else if ( origin[i] > ent->r.absmax[i] )
				v[i] = origin[i] - ent->r.absmax[i];
			else
				v[i] = 0;
		}

		dist = VectorLength( v );
		if ( dist >= radius ) {
			continue;
		}

		points = damage * ( 1.0 - dist / radius );

		if( CanDamage (ent, origin) && ent->waterlevel ) {
			if( LogAccuracyHit( ent, attacker ) ) {
				hitClient = qtrue;
			}
			VectorSubtract (ent->r.currentOrigin, origin, dir);
			// push the center of mass higher than the origin so players
			// get knocked into the air more
			dir[2] += 24;
			G_Damage (ent, NULL, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod);
		}
	}

	return hitClient;
}
