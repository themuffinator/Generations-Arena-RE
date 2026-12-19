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
// cg_event.c -- handle entity events at snapshot or playerstate transitions

#include "cg_local.h"

//==========================================================================

/*
===================
CG_PlaceString

Also called by scoreboard drawing
===================
*/
const char	*CG_PlaceString( int rank ) {
	static char	str[64];
	char	*s, *t;

	if ( rank & RANK_TIED_FLAG ) {
		rank &= ~RANK_TIED_FLAG;
		t = "Tied for ";
	} else {
		t = "";
	}

	if ( rank == 1 ) {
		s = S_COLOR_BLUE "1st" S_COLOR_WHITE;		// draw in blue
	} else if ( rank == 2 ) {
		s = S_COLOR_RED "2nd" S_COLOR_WHITE;		// draw in red
	} else if ( rank == 3 ) {
		s = S_COLOR_YELLOW "3rd" S_COLOR_WHITE;		// draw in yellow
	} else if ( rank == 11 ) {
		s = "11th";
	} else if ( rank == 12 ) {
		s = "12th";
	} else if ( rank == 13 ) {
		s = "13th";
	} else if ( rank % 10 == 1 ) {
		s = va("%ist", rank);
	} else if ( rank % 10 == 2 ) {
		s = va("%ind", rank);
	} else if ( rank % 10 == 3 ) {
		s = va("%ird", rank);
	} else {
		s = va("%ith", rank);
	}

	Com_sprintf( str, sizeof( str ), "%s%s", t, s );
	return str;
}

/*
=============
CG_Obituary
=============
*/
static void CG_Obituary( entityState_t *ent ) {
	int			mod;
	int			target, attacker;
	char		*message;
	char		*message2;
	const char	*targetInfo;
	const char	*attackerInfo;
	char		targetName[32];
	char		attackerName[32];
	gender_t	gender;
	clientInfo_t	*ci;
	int			r;

	gender = GENDER_NEUTER;
	target = ent->otherEntityNum;
	attacker = ent->otherEntityNum2;
	mod = ent->eventParm;

	if ( target < 0 || target >= MAX_CLIENTS ) {
		CG_Error( "CG_Obituary: target out of range" );
	}
	ci = &cgs.clientinfo[target];
	gender = ci->gender;

	if ( attacker < 0 || attacker >= MAX_CLIENTS ) {
		attacker = ENTITYNUM_WORLD;
		attackerInfo = NULL;
	} else {
		attackerInfo = CG_ConfigString( CS_PLAYERS + attacker );
	}

	targetInfo = CG_ConfigString( CS_PLAYERS + target );
	if ( !targetInfo ) {
		return;
	}
	Q_strncpyz( targetName, Info_ValueForKey( targetInfo, "n" ), sizeof(targetName) - 2);
	strcat( targetName, S_COLOR_WHITE );

	message2 = "";

	// check for single client messages

	switch( mod ) {
	case MOD_SUICIDE:
		message = "suicides";
		break;
	case MOD_FALLING:
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			message = "hit the ground too hard";
			break;
		case CLASS_DOOM:
			message = "needs new boots";
			break;
		case CLASS_SLIPGATE:
			if ( gender == GENDER_FEMALE )
				message = "fell to her death";
			else if ( gender == GENDER_NEUTER )
				message = "fell to its death";
			else
				message = "fell to his death";
			break;
		case CLASS_STROGG:
		case CLASS_ARENA:
		default:
			message = "cratered";
			break;
		}
		break;
	case MOD_CRUSH:
		message = "was squished";
		break;
	case MOD_WATER:
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			r = rand() & 10;
			if ( r < 5 ) {
				if ( gender == GENDER_FEMALE )
					message = "held her breath too long";
				else if ( gender == GENDER_NEUTER )
					message = "held its breath too long";
				else
					message = "held his breath too long";
			} else {
				message = "drowned";
			}
			break;
		case CLASS_DOOM:
			r = rand() & 10;
			if ( r < 5 )
				message = "tried to walk on water";
			else
				message = "went for a swim";
			break;
		case CLASS_SLIPGATE:
			r = rand() & 10;
			if ( r < 5 )
				message = "sleeps with the fishes";
			else
				message = "sucks it down";
			break;
		case CLASS_STROGG:
		case CLASS_ARENA:
		default:
			message = "sank like a rock";
			break;
		}
		break;
	case MOD_SLIME:
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			r = rand() & 10;
			if ( r < 5 )
				message = "dissolved";
			else
				message = "became one with the slime";
			break;
		case CLASS_DOOM:
			r = rand() & 10;
			if ( r < 5 )
				message = "mutated";
			else
				message = "tried to hide in the nukeage";
			break;
		case CLASS_SLIPGATE:
			r = rand() & 10;
			if ( r < 2 )
				message = "gulped a load of slime";
			else
				message = "can't exist on slime alone";
			break;
		case CLASS_STROGG:
		case CLASS_ARENA:
		default:
			message = "melted";
			break;
		}
		break;
	case MOD_LAVA:
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			message = "fried to a crisp";
			break;
		case CLASS_DOOM:
			r = rand() & 10;
			if ( r < 5 )
				message = "likes it hot";
			else
				message = "went lava diving";
			break;
		case CLASS_SLIPGATE:
			r = rand() & 12;
			if ( r > 8 )
				message = "burst into flames";
			else if ( r < 4 )
				message = "turned into hot slag";
			else
				message = "visits the Volcano God";
			break;
		case CLASS_STROGG:
		case CLASS_ARENA:
		default:
			message = "does a back flip into the lava";
			break;
		}
		break;
	case MOD_TARGET_LASER:
		message = "saw the light";
		break;
	case MOD_TRIGGER_HURT:
		message = "was in the wrong place";
		break;
	case MOD_LAVABALL:
		message = "ate a lavaball";
		break;
	default:
		message = NULL;
		break;
	}

	if (attacker == target) {
		switch (mod) {
		case MOD_GRENADE_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "tripped on her own grenade";
			else if ( gender == GENDER_NEUTER )
				message = "tripped on its own grenade";
			else
				message = "tripped on his own grenade";
			break;
		case MOD_ROCKET_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "blew herself up";
			else if ( gender == GENDER_NEUTER )
				message = "blew itself up";
			else
				message = "blew himself up";
			break;
		case MOD_PLASMA_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "melted herself";
			else if ( gender == GENDER_NEUTER )
				message = "melted itself";
			else
				message = "melted himself";
			break;
		case MOD_BFG_SPLASH:
			message = "should have used a smaller gun";
			break;
		case MOD_EARTH_MORTAR_GIB:
			if ( gender == GENDER_FEMALE )
				message = "blew herself to kibble";
			else if ( gender == GENDER_NEUTER )
				message = "blew itself itself to kibble";
			else
				message = "blew himself to kibble";
			break;
		case MOD_EARTH_MORTAR_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "bombed herself";
			else if ( gender == GENDER_NEUTER )
				message = "bombed itself";
			else
				message = "bombed himself";
			break;
		case MOD_EARTH_HG_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "found her own grenade";
			else if ( gender == GENDER_NEUTER )
				message = "found its own grenade";
			else
				message = "found his own grenade";
			break;
		case MOD_EARTH_RIFLE_RICOCHET:
			if ( gender == GENDER_FEMALE )
				message = "should watch where she points her big gun";
			else if ( gender == GENDER_NEUTER )
				message = "should watch where it points it's big gun";
			else
				message = "should watch where he points his big gun";
			break;
		case MOD_EARTH_NAPALM:
			if ( gender == GENDER_FEMALE )
				message = "thought she could rise from her own ashes";
			else if ( gender == GENDER_NEUTER )
				message = "thought it could rise from its own ashes";
			else
				message = "thought he could rise from his own ashes";
			break;
		case MOD_EARTH_BURN:
			if ( gender == GENDER_FEMALE )
				message = "set herself on fire";
			else if ( gender == GENDER_NEUTER )
				message = "set itself on fire";
			else
				message = "set himself on fire";
			break;
		case MOD_EARTH_HG_HOLD:
			if ( gender == GENDER_FEMALE )
				message = "thought her grenade had a 5 second fuse";
			else if ( gender == GENDER_NEUTER )
				message = "thought its grenade had a 5 second fuse";
			else
				message = "thought his grenade had a 5 second fuse";
			break;
		case MOD_EARTH_HG_SHRAPNEL:
			if ( gender == GENDER_FEMALE )
				message = "was shredded by her own shrapnel";
			else if ( gender == GENDER_NEUTER )
				message = "was shredded by its own shrapnel";
			else
				message = "was shredded by his own shrapnel";
			break;
		case MOD_EARTH_FLAMETHROWER:
			message = "shouldn't play with fire";
			break;
		case MOD_DOOM_ROCKET_GIB:
			message = "should have stood back";
			break;
		case MOD_DOOM_ROCKET_SPLASH:
			message = "hasn't played DOOM in a while";
			break;
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE_LAVA:
			message = "discharges into the lava";
			break;
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE_SLIME:
			message = "discharges into the slime";
			break;
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE:
			message = "discharges into the water";
			break;
		case MOD_SLIPGATE_GRENADE_GIB:
			if ( gender == GENDER_FEMALE )
				message = "gibbed herself";
			else if ( gender == GENDER_NEUTER )
				message = "gibbed itself";
			else
				message = "gibbed himself";
			break;
		case MOD_SLIPGATE_GRENADE_SPLASH:
			message = "tried to put the pin back in";
			break;
		case MOD_SLIPGATE_ROCKET_GIB:
			if ( gender == GENDER_FEMALE )
				message = "gibbed herself";
			else if ( gender == GENDER_NEUTER )
				message = "gibbed itself";
			else
				message = "gibbed himself";
			break;
		case MOD_SLIPGATE_ROCKET_SPLASH:
			message = "becomes bored with life";
			break;
		case MOD_STROGG_GRENADE_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "tripped on her own grenade";
			else if ( gender == GENDER_NEUTER )
				message = "tripped on its own grenade";
			else
				message = "tripped on his own grenade";
			break;
		case MOD_STROGG_ROCKET_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "blew herself up";
			else if ( gender == GENDER_NEUTER )
				message = "blew itself up";
			else
				message = "blew himself up";
			break;
		case MOD_BFG10K_SPLASH:
			message = "should have used a smaller gun";
			break;
		case MOD_STROGG_HG_SPLASH:
			if ( gender == GENDER_FEMALE )
				message = "tripped on her own grenade";
			else if ( gender == GENDER_NEUTER )
				message = "tripped on its own grenade";
			else
				message = "tripped on his own grenade";
			break;
		case MOD_STROGG_HG_HOLD:
			message = "tried to put the pin back in";
			break;
		case MOD_VENGEANCE:
		case MOD_VENGEANCE_SPLASH:
		case MOD_VENGEANCE_SUICIDE:
			if ( gender == GENDER_FEMALE )
				message = "lost her own soul to Vengeance";
			else if ( gender == GENDER_NEUTER )
				message = "lost its own soul to Vengeance";
			else
				message = "lost his own soul to Vengeance";
			break;
		default:
			if ( gender == GENDER_FEMALE )
				message = "killed herself";
			else if ( gender == GENDER_NEUTER )
				message = "killed itself";
			else
				message = "killed himself";
			break;
		}
	}

	if (message) {
		CG_Printf( "%s %s.\n", targetName, message);
		return;
	}

	// check for kill messages from the current clientNum
	if ( attacker == cg.snap->ps.clientNum ) {
		char	*s;

		if ( cgs.gametype < GT_TEAM ) {
			s = va("You fragged %s\n%s place with %i", targetName, 
				CG_PlaceString( cg.snap->ps.persistant[PERS_RANK] + 1 ),
				cg.snap->ps.persistant[PERS_SCORE] );
		} else {
			s = va("You fragged %s", targetName );
		}
		CG_CenterPrint( s, SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );

		// print the text message as well
	}

	// check for double client messages
	if ( !attackerInfo ) {
		attacker = ENTITYNUM_WORLD;
		strcpy( attackerName, "noname" );
	} else {
		Q_strncpyz( attackerName, Info_ValueForKey( attackerInfo, "n" ), sizeof(attackerName) - 2);
		strcat( attackerName, S_COLOR_WHITE );
		// check for kill messages about the current clientNum
		if ( target == cg.snap->ps.clientNum ) {
			Q_strncpyz( cg.killerName, attackerName, sizeof( cg.killerName ) );
		}
	}

	if ( attacker != ENTITYNUM_WORLD ) {
		switch (mod) {
		case MOD_GRAPPLE:
			message = "was caught by";
			break;
		case MOD_GAUNTLET:
			message = "was pummeled by";
			break;
		case MOD_MACHINEGUN:
			message = "was machinegunned by";
			break;
		case MOD_SHOTGUN:
			message = "was gunned down by";
			break;
		case MOD_GRENADE:
			message = "ate";
			message2 = "'s grenade";
			break;
		case MOD_GRENADE_SPLASH:
			message = "was shredded by";
			message2 = "'s shrapnel";
			break;
		case MOD_ROCKET:
			message = "ate";
			message2 = "'s rocket";
			break;
		case MOD_ROCKET_SPLASH:
			message = "almost dodged";
			message2 = "'s rocket";
			break;
		case MOD_PLASMA:
			message = "was melted by";
			message2 = "'s plasmagun";
			break;
		case MOD_PLASMA_SPLASH:
			message = "was melted by";
			message2 = "'s plasmagun";
			break;
		case MOD_RAILGUN:
			message = "was railed by";
			break;
		case MOD_LIGHTNING:
			message = "was electrocuted by";
			break;
		case MOD_BFG:
		case MOD_BFG_SPLASH:
			message = "was blasted by";
			message2 = "'s BFG";
			break;
		case MOD_BFG_PARTICLE:
			message = "saw the pretty sparkles from";
			message2 = "'s BFG";
			break;
		case MOD_Q3BFG_FLASH:
			message = "couldn't hide from";
			message2 = "'s BFG";
			break;
		case MOD_BARREL:
			message = "went boom.";
			break;
		case MOD_EARTH_KNIFE:
			message = "was stabbed to death by";
			break;
		case MOD_EARTH_LUGER:
			message = "was shot up by";
			message2 = "'s Luger";
			break;
		case MOD_EARTH_MACHINEGUN:
			message = "was perforated by";
			message2 = "'s MP-40";
			break;
		case MOD_EARTH_GATLING_GUN:
			message = "was cut to ribbons by";
			message2 = "'s gatling gun";
			break;
		case MOD_EARTH_DUALGATS:
			message = "ate flaming death from";
			message2 = "'s dual gatling guns";
			break;
		case MOD_EARTH_MORTAR:
			message = "got hammered by";
			message2 = "'s mortar";
			break;
		case MOD_EARTH_MORTAR_GIB:
			message = "was blown to kibble by";
			message2 = "'s mortar";
			break;
		case MOD_EARTH_MORTAR_SPLASH:
			message = "was pounded flat by";
			message2 = "'s mortar";
			break;
		case MOD_EARTH_RIFLE:
			message = "was shot dead by";
			break;
		case MOD_EARTH_RIFLE_RICOCHET:
			message = "caught a stray bullet from";
			break;
		case MOD_EARTH_FLAMETHROWER:
			message = "was torched by";
			break;
		case MOD_EARTH_NAPALM:
			message = "was incinerated by";
			break;
		case MOD_EARTH_BURN:
			message = "was set ablaze by";
			break;
		case MOD_EARTH_HG:
			message = "was popped by";
			message2 = "'s pineapple";
			break;
		case MOD_EARTH_HG_SPLASH:
			message = "stood too close to";
			message2 = "'s hand grenade";
			break;
		case MOD_EARTH_HG_SHRAPNEL:
			message = "took too much shrapnel from";
			message2 = "'s pineapple";
			break;
		case MOD_EARTH_HG_HOLD:
			message = "shares";
			message2 = "'s agony";
			break;
		case MOD_FIST:
			message = "chewed on";
			message2 = "'s Fist";
			break;
		case MOD_CHAINSAW:
			message = "was ripped to shreds by";
			message2 = "'s Chainsaw";
			break;
		case MOD_DOOM_PISTOL:
			message = "was shot full of holes by";
			message2 = "'s Pistol";
			break;
		case MOD_DOOM_BOOMSTICK:
			message = "was blown away by";
			message2 = "'s 12 Gauge";
			break;
		case MOD_DOOM_SHOTGUN:
			message = "was splattered by";
			message2 = "'s Combat Shotgun";
			break;
		case MOD_DOOM_CHAINGUN:
			message = "was mowed down by by";
			message2 = "'s Heavy Chaingun";
			break;
		case MOD_DOOM_ROCKET_GIB:
			message = "was blown apart by";
			message2 = "'s rocket";
			break;
		case MOD_DOOM_ROCKET:
		case MOD_DOOM_ROCKET_SPLASH:
			message = "was doomed by";
			message2 = "'s rocket";
			break;
		case MOD_DOOM_PLASMA:
			message = "was fried by";
			message2 = "'s Plasma Rifle";
			break;
		case MOD_BFG9000:
			message = "was disintegrated by";
			message2 = "'s BFG9000";
			break;
		case MOD_BFG9000_FLASH:
			message = "couldn't hide from";
			message2 = "'s BFG9000";
			break;
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE_LAVA:
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE_SLIME:
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE:
			message = "accepts";
			message2 = "'s discharge";
			break;
		case MOD_SLIPGATE_AXE:
			message = "was axe-murdered by";
			break;
		case MOD_SLIPGATE_SSG:
			message = "chewed on";
			message2 = "'s boomstick";
			break;
		case MOD_SLIPGATE_SHOTGUN:
			message = "ate 2 loads of";
			message2 = "'s buckshot";
			break;
		case MOD_SLIPGATE_NAILGUN:
			message = "was nailed by";
			break;
		case MOD_SLIPGATE_SNG:
			message = "was punctured by";
			break;
		case MOD_SLIPGATE_GRENADE:
			message = "eats";
			message2 = "'s pineapple";
			break;
		case MOD_SLIPGATE_GRENADE_GIB:
			message = "was gibbed by";
			message2 = "'s grenade";
			break;
		case MOD_SLIPGATE_GRENADE_SPLASH:
			message = "was blown up by";
			message2 = "'s pineapple";
			break;
		case MOD_SLIPGATE_ROCKET:
			message = "rides";
			message2 = "'s rocket";
			break;
		case MOD_SLIPGATE_ROCKET_GIB:
			message = "was gibbed by";
			message2 = "'s rocket";
			break;
		case MOD_SLIPGATE_ROCKET_SPLASH:
			message = "was blown up by";
			message2 = "'s rocket";
			break;
		case MOD_SLIPGATE_SHAFT:
			message = "accepts";
			message2 = "'s shaft";
			break;
		case MOD_STROGG_BLASTER:
			message = "was blasted by";
			break;
		case MOD_STROGG_SSG:
			message = "was gunned down by";
			break;
		case MOD_STROGG_SHOTGUN:
			message = "was blown away by";
			message2 = "'s super shotgun";
			break;
		case MOD_STROGG_MACHINEGUN:
			message = "was machinegunned by";
			break;
		case MOD_STROGG_CHAINGUN:
			message = "was shredded by";
			message2 = "'s chaingun";
			break;
		case MOD_STROGG_GRENADE:
			message = "was popped by";
			message2 = "'s grenade";
			break;
		case MOD_STROGG_GRENADE_SPLASH:
			message = "was shredded by";
			message2 = "'s shrapnel";
			break;
		case MOD_STROGG_ROCKET:
			message = "ate";
			message2 = "'s rocket";
			break;
		case MOD_STROGG_ROCKET_SPLASH:
			message = "almost dodged";
			message2 = "'s rocket";
			break;
		case MOD_STROGG_RAILGUN:
			message = "was railed by";
			break;
		case MOD_STROGG_HYPERBLASTER:
			message = "was melted by";
			message2 = "'s hyperblaster";
			break;
		case MOD_BFG10K:
			message = "bows to the almighty power of";
			message2 = "'s BFG10K";
			break;
		case MOD_BFG10K_SPLASH:
			message = "was disintegrated by";
			message2 = "'s BFG10K blast";
			break;
		case MOD_BFG10K_FLASH:
			message = "couldn't hide from";
			message2 = "'s BFG10K";
			break;
		case MOD_BFG10K_LASER:
			message = "saw the pretty lights from";
			message2 = "'s BFG10K";
			break;
		case MOD_STROGG_HG:
			message = "caught";
			message2 = "'s grenade";
			break;
		case MOD_STROGG_HG_SPLASH:
			message = "didn't see";
			message2 = "'s grenade";
			break;
		case MOD_STROGG_HG_HOLD:
			message = "feels";
			message2 = "'s pain";
			break;
		case MOD_VENGEANCE:
			if ( gender == GENDER_FEMALE )
				message = "'s soul was torn from her body by";
			else if ( gender == GENDER_NEUTER )
				message = "'s soul was torn from its body by";
			else
				message = "'s soul was torn from his body by";
			message2 = "'s Lost Soul of Vengeance";
			break;
		case MOD_VENGEANCE_SPLASH:
			message = " caught the fury of";
			message2 = "'s Lost Soul of Vengeance";
			break;
		case MOD_KEEN_BFG:
			message = " is blasted by";
			message2 = "'s Commander Keen Pistol";
			break;
		case MOD_TELEFRAG:
			message = "tried to invade";
			message2 = "'s personal space";
			break;
		default:
			message = "was killed by";
			break;
		}

		if (message) {
			CG_Printf( "%s %s %s%s\n", 
				targetName, message, attackerName, message2);
			return;
		}
	}

	if ( attacker == ENTITYNUM_WORLD ) {
		switch (mod) {
		case MOD_GRAPPLE:
			message = "was caught";
			break;
		case MOD_GAUNTLET:
			message = "was pummeled";
			break;
		case MOD_MACHINEGUN:
			message = "was machinegunned";
			break;
		case MOD_SHOTGUN:
			message = "was gunned down";
			break;
		case MOD_GRENADE:
			message = "ate a grenade";
			break;
		case MOD_GRENADE_SPLASH:
			message = "was shredded by grenade shrapnel";
			break;
		case MOD_ROCKET:
			message = "ate a rocket";
			break;
		case MOD_ROCKET_SPLASH:
			message = "was blown up";
			break;
		case MOD_PLASMA:
			message = "was melted by a plasmagun";
			break;
		case MOD_PLASMA_SPLASH:
			message = "was melted by a plasmagun";
			break;
		case MOD_RAILGUN:
			message = "was railed";
			break;
		case MOD_LIGHTNING:
			message = "was electrocuted";
			break;
		case MOD_BFG:
		case MOD_BFG_SPLASH:
			message = "was blasted by a BFG";
			break;
		case MOD_BFG_PARTICLE:
			message = "saw the pretty sparkles from a BFG";
			break;
		case MOD_Q3BFG_FLASH:
			message = "couldn't hide from a BFG";
			break;
		case MOD_BARREL:
			message = "got too close to the barrels'o'fun";
			break;
		case MOD_EARTH_KNIFE:
			message = "was stabbed to death";
			break;
		case MOD_EARTH_LUGER:
			message = "was shot up";
			break;
		case MOD_EARTH_MACHINEGUN:
			message = "was perforated by an MP-40";
			break;
		case MOD_EARTH_GATLING_GUN:
			message = "was cut to ribbons by a gatling gun";
			break;
		case MOD_EARTH_DUALGATS:
			message = "ate flaming death from dual gatling guns";
			break;
		case MOD_EARTH_MORTAR:
			message = "got hammered by a mortar round";
			break;
		case MOD_EARTH_MORTAR_GIB:
			message = "was kibbled by a mortar round";
			break;
		case MOD_EARTH_MORTAR_SPLASH:
			message = "should have taken cover from a mortar bombardment";
			break;
		case MOD_EARTH_RIFLE:
			message = "was shot dead";
			break;
		case MOD_EARTH_RIFLE_RICOCHET:
			message = "caught a stray bullet";
			break;
		case MOD_EARTH_FLAMETHROWER:
			message = "was torched";
			break;
		case MOD_EARTH_NAPALM:
			message = "was incinerated";
			break;
		case MOD_EARTH_BURN:
			message = "was set ablaze";
			break;
		case MOD_EARTH_HG:
			message = "was popped by a pineapple";
			break;
		case MOD_EARTH_HG_SPLASH:
			message = "stood too close to a handgrenade";
			break;
		case MOD_EARTH_HG_SHRAPNEL:
			message = "took too much shrapnel";
			break;
		case MOD_EARTH_HG_HOLD:
			message = "was blown up";
			break;
		case MOD_FIST:
			message = "was fisted to death";
			break;
		case MOD_CHAINSAW:
			message = "was ripped to shreds by a Chainsaw";
			break;
		case MOD_DOOM_PISTOL:
			message = "was shot full of holes";
			break;
		case MOD_DOOM_BOOMSTICK:
			message = "was blown away by a 12 Gauge";
			break;
		case MOD_DOOM_SHOTGUN:
			message = "was splattered by a Combat Shotgun";
			break;
		case MOD_DOOM_CHAINGUN:
			message = "was mowed down by a Heavy Chaingun";
			break;
		case MOD_DOOM_ROCKET_GIB:
			message = "was blown apart by a rocket";
			break;
		case MOD_DOOM_ROCKET:
		case MOD_DOOM_ROCKET_SPLASH:
			message = "was doomed by a rocket";
			break;
		case MOD_DOOM_PLASMA:
			message = "was fried by a Plasma Rifle";
			break;
		case MOD_BFG9000:
			message = "was disintegrated by a BFG9000";
			break;
		case MOD_BFG9000_FLASH:
			message = "couldn't hide from a BFG9000";
			break;
		case MOD_SLIPGATE_LIGHTNING_DISCHARGE:
			message = "accepts a discharge";
			break;
		case MOD_SLIPGATE_AXE:
			message = "was axe-murdered";
			break;
		case MOD_SLIPGATE_SSG:
			message = "chewed on a boomstick";
			break;
		case MOD_SLIPGATE_SHOTGUN:
			message = "ate 2 loads of buckshot";
			break;
		case MOD_SLIPGATE_NAILGUN:
			message = "was nailed";
			break;
		case MOD_SLIPGATE_SNG:
			message = "was spiked";
			break;
		case MOD_SLIPGATE_GRENADE:
			message = "eats a pineapple";
			break;
		case MOD_SLIPGATE_GRENADE_GIB:
			message = "was gibbed by a grenade";
			break;
		case MOD_SLIPGATE_GRENADE_SPLASH:
			message = "was blown up by a pineapple";
			break;
		case MOD_SLIPGATE_ROCKET:
			message = "rides a rocket";
			break;
		case MOD_SLIPGATE_ROCKET_GIB:
			message = "was gibbed a rocket";
			break;
		case MOD_SLIPGATE_ROCKET_SPLASH:
			message = "was blown up by a rocket";
			break;
		case MOD_SLIPGATE_SHAFT:
			message = "was shafted";
			break;
		case MOD_STROGG_BLASTER:
			message = "was blasted";
			break;
		case MOD_STROGG_SSG:
			message = "was gunned down";
			break;
		case MOD_STROGG_SHOTGUN:
			message = "was blown away by a super shotgun";
			break;
		case MOD_STROGG_MACHINEGUN:
			message = "was machinegunned";
			break;
		case MOD_STROGG_CHAINGUN:
			message = "was shredded by a chaingun";
			break;
		case MOD_STROGG_GRENADE:
			message = "was popped by a grenade";
			break;
		case MOD_STROGG_GRENADE_SPLASH:
			message = "was shredded by grenade shrapnel";
			break;
		case MOD_STROGG_ROCKET:
			message = "ate a rocket";
			break;
		case MOD_STROGG_ROCKET_SPLASH:
			message = "almost dodged a rocket";
			break;
		case MOD_STROGG_RAILGUN:
			message = "was railed";
			break;
		case MOD_STROGG_HYPERBLASTER:
			message = "was melted by a hyperblaster";
			break;
		case MOD_BFG10K:
			message = "bows to the almighty power of a BFG10K";
			break;
		case MOD_BFG10K_SPLASH:
			message = "was disintegrated by a BFG10K blast";
			break;
		case MOD_BFG10K_FLASH:
			message = "couldn't hide from a BFG10K";
			break;
		case MOD_BFG10K_LASER:
			message = "saw some pretty lights from a BFG10K";
			break;
		case MOD_STROGG_HG:
			message = "caught a grenade";
			break;
		case MOD_STROGG_HG_SPLASH:
			message = "didn't see a grenade";
			break;
		case MOD_STROGG_HG_HOLD:
			message = "was blown up";
			break;
		case MOD_VENGEANCE:
			if ( gender == GENDER_FEMALE )
				message = "'s soul was torn from her body by a Lost Soul of Vengeance";
			else if ( gender == GENDER_NEUTER )
				message = "'s soul was torn from its body by a Lost Soul of Vengeance";
			else
				message = "'s soul was torn from his body by a Lost Soul of Vengeance";
			break;
		case MOD_VENGEANCE_SPLASH:
			message = " caught the fury of a Lost Soul of Vengeance";
			break;
		case MOD_KEEN_BFG:
			message = " was blasted by a Keen Pistol";
			break;
		case MOD_TELEFRAG:
			message = "was telefragged";
			break;
		case MOD_LAVABALL:
			message = "ate a lavaball";
			break;
		default:
			message = "was killed";
			break;
		}

		if (message) {
			CG_Printf( "%s %s\n", targetName, message);
			return;
		}
	}

	// we don't know what it was
	CG_Printf( "%s died.\n", targetName );
}

//==========================================================================

/*
===============
CG_UseItem
===============
*/
static void CG_UseItem( centity_t *cent ) {
	clientInfo_t *ci;
	int			itemNum, clientNum;
	entityState_t *es;

	es = &cent->currentState;
	
	itemNum = (es->event & ~EV_EVENT_BITS) - EV_USE_ITEM0;
	if ( itemNum < 0 || itemNum > HI_NUM_HOLDABLE ) {
		itemNum = 0;
	}

	// print a message if the local player
	if ( es->number == cg.snap->ps.clientNum ) {
		if ( !itemNum ) {
			CG_CenterPrint( "No item to use", SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
		}
	}

	switch ( itemNum ) {
	default:
	case HI_NONE:
		trap_S_StartSound (NULL, es->number, CHAN_BODY, cgs.media.useNothingSound );
		break;

	case HI_TELEPORTER:
		if ( es->number == cg.snap->ps.clientNum ) {
			CG_CenterPrint( va("Use Personal Teleporter"), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
		}
		break;

	case HI_MEDKIT:
		clientNum = cent->currentState.clientNum;
		if ( clientNum >= 0 && clientNum < MAX_CLIENTS ) {
			ci = &cgs.clientinfo[ clientNum ];
			ci->medkitUsageTime = cg.time;
		}
		trap_S_StartSound (NULL, es->number, CHAN_BODY, cgs.media.medkitSound );
		if ( cgs.clientinfo[es->number].playerClass == CLASS_DOOM || cgs.clientinfo[es->number].playerClass == CLASS_EARTH || cgs.clientinfo[es->number].playerClass == CLASS_SLIPGATE ) {
			cent->berserkTime = cg.time + 30000;
			if ( clientNum == cg.predictedPlayerState.clientNum ) {
				cg_entities[cg.predictedPlayerState.clientNum].berserkTime = cg.time + 30000;
			}
		}
		if ( es->number == cg.snap->ps.clientNum ) {
			if ( cgs.clientinfo[es->number].playerClass == CLASS_DOOM || cgs.clientinfo[es->number].playerClass == CLASS_EARTH || cgs.clientinfo[es->number].playerClass == CLASS_SLIPGATE ) {
				CG_CenterPrint( va("Use Berserker"), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
			} else if ( cgs.clientinfo[es->number].playerClass == CLASS_STROGG ) {
				CG_CenterPrint( va("Use Adrenaline"), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
			} else {
				CG_CenterPrint( va("Use Medkit"), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
			}
		}
		break;

	case HI_KAMIKAZE:
		if ( es->number == cg.snap->ps.clientNum ) {
			CG_CenterPrint( va("Vengeance has been summoned"), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
		}
		break;
	}

}

/*
================
CG_ItemPickup

A new item was picked up this frame
================
*/
static void CG_ItemPickup( int itemNum ) {
	int				clientNum = cg.snap->ps.clientNum;
	clientInfo_t	*ci = &cgs.clientinfo[clientNum];

	cg.itemPickup = itemNum;
	cg.itemPickupTime = cg.time;
	cg.itemPickupBlendTime = cg.time;

	if ( cg.snap->ps.weaponstate == WEAPON_COOLDOWN ) {
		return;
	}
	if ( cg.snap->ps.weaponstate == WEAPON_PRIME ) {
		return;
	}
	if ( cg.snap->ps.weaponstate == WEAPON_CHARGING ) {
		return;
	}
	if ( cg.snap->ps.weaponstate == WEAPON_FIRING && cg.snap->ps.ammo[cg.snap->ps.weapon] ) {
		return;
	}

	// see if it should be the grabbed weapon
	if ( bg_itemlist[itemNum].giType == IT_WEAPON ) {
		// select it immediately
		if ( cg_autoswitch.integer && bg_itemlist[itemNum].giTag != WP_GRAPPLING_HOOK ) {
			cg.weaponSelectTime = cg.time;
			switch ( ci->playerClass ) {
			case CLASS_EARTH:
				switch ( bg_itemlist[itemNum].giTag ) {
				case WP_MACHINEGUN:
				case WP_BOOMSTICK:
					cg.weaponSelect = WP_MACHINEGUN;
					break;
				case WP_SHOTGUN:
					cg.weaponSelect = WP_SHOTGUN;
					break;
				case WP_GRENADE_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_ROCKET_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_LIGHTNING:
					cg.weaponSelect = WP_SHOTGUN;
					break;
				case WP_RAILGUN:
					cg.weaponSelect = WP_RAILGUN;
					break;
				case WP_PLASMAGUN:
					cg.weaponSelect = WP_PLASMAGUN;
					break;
				case WP_BFG:
					cg.weaponSelect = WP_BFG;
					break;
				}
				break;
			case CLASS_DOOM:
				switch ( bg_itemlist[itemNum].giTag ) {
				case WP_MACHINEGUN:
					cg.weaponSelect = WP_MACHINEGUN;
					break;
				case WP_BOOMSTICK:
					cg.weaponSelect = WP_BOOMSTICK;
					break;
				case WP_SHOTGUN:
					cg.weaponSelect = WP_SHOTGUN;
					break;
				case WP_GRENADE_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_ROCKET_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_LIGHTNING:
					cg.weaponSelect = WP_LIGHTNING;
					break;
				case WP_RAILGUN:
					cg.weaponSelect = WP_LIGHTNING;
					break;
				case WP_PLASMAGUN:
					cg.weaponSelect = WP_PLASMAGUN;
					break;
				case WP_BFG:
					cg.weaponSelect = WP_BFG;
					break;
				}
				break;
			case CLASS_SLIPGATE:
				switch ( bg_itemlist[itemNum].giTag ) {
				case WP_MACHINEGUN:
					cg.weaponSelect = WP_MACHINEGUN;
					break;
				case WP_BOOMSTICK:
					cg.weaponSelect = WP_BOOMSTICK;
					break;
				case WP_SHOTGUN:
					cg.weaponSelect = WP_SHOTGUN;
					break;
				case WP_GRENADE_LAUNCHER:
					cg.weaponSelect = WP_GRENADE_LAUNCHER;
					break;
				case WP_ROCKET_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_LIGHTNING:
					cg.weaponSelect = WP_LIGHTNING;
					break;
				case WP_RAILGUN:
					cg.weaponSelect = WP_PLASMAGUN;
					break;
				case WP_PLASMAGUN:
					cg.weaponSelect = WP_PLASMAGUN;
					break;
				case WP_BFG:
					cg.weaponSelect = WP_LIGHTNING;
					break;
				default:
					cg.weaponSelect = WP_GAUNTLET;
					break;
				}
				break;
			case CLASS_STROGG:
				switch ( bg_itemlist[itemNum].giTag ) {
				case WP_MACHINEGUN:
					cg.weaponSelect = WP_MACHINEGUN;
					break;
				case WP_BOOMSTICK:
					cg.weaponSelect = WP_BOOMSTICK;
					break;
				case WP_SHOTGUN:
					cg.weaponSelect = WP_SHOTGUN;
					break;
				case WP_GRENADE_LAUNCHER:
					cg.weaponSelect = WP_GRENADE_LAUNCHER;
					break;
				case WP_ROCKET_LAUNCHER:
					cg.weaponSelect = WP_ROCKET_LAUNCHER;
					break;
				case WP_LIGHTNING:
					cg.weaponSelect = WP_LIGHTNING;
					break;
				case WP_RAILGUN:
					cg.weaponSelect = WP_RAILGUN;
					break;
				case WP_PLASMAGUN:
					cg.weaponSelect = WP_PLASMAGUN;
					break;
				case WP_BFG:
					cg.weaponSelect = WP_BFG;
					break;
				default:
					cg.weaponSelect = WP_PISTOL;
					break;
				}
				break;
			case CLASS_ARENA:
			default:
				if ( bg_itemlist[itemNum].giTag == WP_BOOMSTICK ) {
					cg.weaponSelect = WP_MACHINEGUN;
				} else {
					cg.weaponSelect = bg_itemlist[itemNum].giTag;
				}
				break;
			}
		}
	}

}


/*
================
CG_PainEvent

Also called by playerstate transition
================
*/
void CG_PainEvent( centity_t *cent, int health ) {
	char	*snd;

	// don't do more than two pain sounds a second
	if ( cg.time - cent->pe.painTime < 500 ) {
		return;
	}

	if ( health < 25 ) {
		snd = "*pain25_1.wav";
	} else if ( health < 50 ) {
		snd = "*pain50_1.wav";
	} else if ( health < 75 ) {
		snd = "*pain75_1.wav";
	} else {
		snd = "*pain100_1.wav";
	}
	trap_S_StartSound( NULL, cent->currentState.number, CHAN_VOICE, 
		CG_CustomSound( cent->currentState.number, snd ) );

	// save pain time for programitic twitch animation
	cent->pe.painTime = cg.time;
	cent->pe.painDirection ^= 1;
}



/*
==============
CG_EntityEvent

An entity has an event value
also called by CG_CheckPlayerstateEvents
==============
*/
#define	DEBUGNAME(x) if(cg_debugEvents.integer){CG_Printf(x"\n");}
void CG_EntityEvent( centity_t *cent, vec3_t position ) {
	entityState_t	*es;
	int				event;
	vec3_t			dir;
	const char		*s;
	int				clientNum;
	clientInfo_t	*ci;

	es = &cent->currentState;
	event = es->event & ~EV_EVENT_BITS;

	if ( cg_debugEvents.integer ) {
		CG_Printf( "ent:%3i  event:%3i ", es->number, event );
	}

	if ( !event ) {
		DEBUGNAME("ZEROEVENT");
		return;
	}

	clientNum = es->clientNum;
	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}
	ci = &cgs.clientinfo[ clientNum ];

	switch ( event ) {
	//
	// movement generated events
	//
	case EV_FOOTSTEP:
		DEBUGNAME("EV_FOOTSTEP");
		if (cg_footsteps.integer) {
			trap_S_StartSound (NULL, es->number, CHAN_BODY, 
				cgs.media.footsteps[ ci->footsteps ][rand()&3] );
		}
		break;
	case EV_FOOTSTEP_METAL:
		DEBUGNAME("EV_FOOTSTEP_METAL");
		if (cg_footsteps.integer) {
			trap_S_StartSound (NULL, es->number, CHAN_BODY, 
				cgs.media.footsteps[ FOOTSTEP_METAL ][rand()&3] );
		}
		break;
	case EV_FOOTSPLASH:
		DEBUGNAME("EV_FOOTSPLASH");
		if (cg_footsteps.integer) {
			trap_S_StartSound (NULL, es->number, CHAN_BODY, 
				cgs.media.footsteps[ FOOTSTEP_SPLASH ][rand()&3] );
		}
		break;
	case EV_FOOTWADE:
		DEBUGNAME("EV_FOOTWADE");
		if (cg_footsteps.integer) {
			trap_S_StartSound (NULL, es->number, CHAN_BODY, 
				cgs.media.footsteps[ FOOTSTEP_SPLASH ][rand()&3] );
		}
		break;
	case EV_SWIM:
		DEBUGNAME("EV_SWIM");
		if (cg_footsteps.integer) {
			trap_S_StartSound (NULL, es->number, CHAN_BODY, 
				cgs.media.footsteps[ FOOTSTEP_SPLASH ][rand()&3] );
		}
		break;


	case EV_FALL_SHORT:
		DEBUGNAME("EV_FALL_SHORT");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.landSound );
		if ( clientNum == cg.predictedPlayerState.clientNum ) {
			// smooth landing z changes
			cg.landChange = -8;
			cg.landTime = cg.time;
		}
		break;
	case EV_FALL_MEDIUM:
		DEBUGNAME("EV_FALL_MEDIUM");
		// use normal pain sound
		trap_S_StartSound( NULL, es->number, CHAN_VOICE, CG_CustomSound( es->number, "*pain100_1.wav" ) );
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.landSound );
		if ( clientNum == cg.predictedPlayerState.clientNum ) {
			// smooth landing z changes
			cg.landChange = -16;
			cg.landTime = cg.time;
		}
		break;
	case EV_FALL_FAR:
		DEBUGNAME("EV_FALL_FAR");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, CG_CustomSound( es->number, "*fall1.wav" ) );
		cent->pe.painTime = cg.time;	// don't play a pain sound right after this
		if ( clientNum == cg.predictedPlayerState.clientNum ) {
			// smooth landing z changes
			cg.landChange = -24;
			cg.landTime = cg.time;
		}
		break;

	case EV_STEP_4:
	case EV_STEP_8:
	case EV_STEP_12:
	case EV_STEP_16:		// smooth out step up transitions
		DEBUGNAME("EV_STEP");
	{
		float	oldStep;
		int		delta;
		int		step;

		if ( clientNum != cg.predictedPlayerState.clientNum ) {
			break;
		}
		// if we are interpolating, we don't need to smooth steps
		if ( cg.demoPlayback || (cg.snap->ps.pm_flags & PMF_FOLLOW) ||
			cg_nopredict.integer || cg_synchronousClients.integer ) {
			break;
		}
		// check for stepping up before a previous step is completed
		delta = cg.time - cg.stepTime;
		if (delta < STEP_TIME) {
			oldStep = cg.stepChange * (STEP_TIME - delta) / STEP_TIME;
		} else {
			oldStep = 0;
		}

		// add this amount
		step = 4 * (event - EV_STEP_4 + 1 );
		cg.stepChange = oldStep + step;
		if ( cg.stepChange > MAX_STEP_CHANGE ) {
			cg.stepChange = MAX_STEP_CHANGE;
		}
		cg.stepTime = cg.time;
		break;
	}

	case EV_JUMP_PAD:
		DEBUGNAME("EV_JUMP_PAD");
	{
		localEntity_t	*smoke;
		vec3_t			up = {0, 0, 1};

		smoke = CG_SmokePuff( cent->lerpOrigin, up, 
					  32, 
					  1, 1, 1, 0.33f,
					  1000, 
					  cg.time, 0,
					  LEF_PUFF_DONT_SCALE, 
					  cgs.media.smokePuffShader );
	}

		// boing sound at origin, jump sound on player
		trap_S_StartSound ( cent->lerpOrigin, -1, CHAN_VOICE, cgs.media.jumpPadSound );
		trap_S_StartSound (NULL, es->number, CHAN_VOICE, CG_CustomSound( es->number, "*jump1.wav" ) );
		break;

	case EV_JUMP:
		DEBUGNAME("EV_JUMP");
		trap_S_StartSound (NULL, es->number, CHAN_VOICE, CG_CustomSound( es->number, "*jump1.wav" ) );
		break;
	case EV_TAUNT:
		DEBUGNAME("EV_TAUNT");
		trap_S_StartSound (NULL, es->number, CHAN_VOICE, CG_CustomSound( es->number, "*taunt.wav" ) );
		break;
	case EV_WATER_TOUCH:
		DEBUGNAME("EV_WATER_TOUCH");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.watrInSound );
		break;
	case EV_WATER_LEAVE:
		DEBUGNAME("EV_WATER_LEAVE");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.watrOutSound );
		break;
	case EV_WATER_UNDER:
		DEBUGNAME("EV_WATER_UNDER");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.watrUnSound );
		break;
	case EV_WATER_CLEAR:
		DEBUGNAME("EV_WATER_CLEAR");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, CG_CustomSound( es->number, "*gasp.wav" ) );
		break;

	case EV_ITEM_PICKUP:
		DEBUGNAME("EV_ITEM_PICKUP");
		{
			gitem_t	*item;
			int		index;

			index = es->eventParm;		// player predicted

			if ( index < 1 || index >= bg_numItems ) {
				break;
			}
			item = &bg_itemlist[ index ];

			// powerups and team items will have a separate global sound, this one
			// will be played at prediction time
			if ( item->giType == IT_POWERUP || item->giType == IT_TEAM) {
				trap_S_StartSound (NULL, es->number, CHAN_AUTO,	cgs.media.n_healthSound );
			} else if (item->giType == IT_PERSISTANT_POWERUP) {
				trap_S_StartSound (NULL, es->number, CHAN_AUTO,	trap_S_RegisterSound( item->pickup_sound, qfalse ) );
			} else {
				trap_S_StartSound (NULL, es->number, CHAN_AUTO,	trap_S_RegisterSound( item->pickup_sound, qfalse ) );
			}

			// show icon and name on status bar
			if ( es->number == cg.snap->ps.clientNum ) {
				CG_ItemPickup( index );
			}
		}
		break;

	case EV_GLOBAL_ITEM_PICKUP:
		DEBUGNAME("EV_GLOBAL_ITEM_PICKUP");
		{
			gitem_t	*item;
			int		index;

			index = es->eventParm;		// player predicted

			if ( index < 1 || index >= bg_numItems ) {
				break;
			}
			item = &bg_itemlist[ index ];
			// powerup pickups are global
			if( item->pickup_sound ) {
				trap_S_StartSound (NULL, cg.snap->ps.clientNum, CHAN_AUTO, trap_S_RegisterSound( item->pickup_sound, qfalse ) );
			}

			// show icon and name on status bar
			if ( es->number == cg.snap->ps.clientNum ) {
				CG_ItemPickup( index );
			}
		}
		break;

	//
	// weapon events
	//
	case EV_NOAMMO:
		DEBUGNAME("EV_NOAMMO");
		if ( es->number == cg.snap->ps.clientNum ) {
			CG_OutOfAmmoChange();
		}
		break;
	case EV_CHANGE_WEAPON:
		DEBUGNAME("EV_CHANGE_WEAPON");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.selectSound );
		break;
	case EV_FIRE_WEAPON:
		DEBUGNAME("EV_FIRE_WEAPON");
		CG_FireWeapon( cent, 0 );
		break;
	case EV_DOUBLE_FIRE:
		DEBUGNAME("EV_DOUBLE_FIRE");
		if ( ci->playerClass == CLASS_EARTH || es->eType == ET_EARTH_SHOOTER ) {
			if ( ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) && ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) ) {
				CG_SetBurstFire( cent, clientNum, 26, 1 );
			} else if ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) {
				CG_SetBurstFire( cent, clientNum, 35, 1 );
			} else if ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) {
				CG_SetBurstFire( cent, clientNum, 54, 1 );
			} else {
				CG_SetBurstFire( cent, clientNum, 70, 1 );
			}
		}
		if ( ci->playerClass == CLASS_STROGG || es->eType == ET_STROGG_SHOOTER ) {
			if ( ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) && ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) ) {
				CG_SetBurstFire( cent, clientNum, 19, 1 );
			} else if ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) {
				CG_SetBurstFire( cent, clientNum, 25, 1 );
			} else if ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) {
				CG_SetBurstFire( cent, clientNum, 38, 1 );
			} else {
				CG_SetBurstFire( cent, clientNum, 50, 1 );
			}
		}
		if ( ci->playerClass == CLASS_SLIPGATE ) {
			CG_FireWeapon( cent, 1 );
		} else {
			CG_FireWeapon( cent, 0 );
		}
		break;
	case EV_TRIPLE_FIRE:
		DEBUGNAME("EV_TRIPLE_FIRE");
		if ( ci->playerClass == CLASS_STROGG || es->eType == ET_STROGG_SHOOTER ) {
			if ( ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) && ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) ) {
				CG_SetBurstFire( cent, clientNum, 13, 2 );
			} else if ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) {
				CG_SetBurstFire( cent, clientNum, 16, 2 );
			} else if ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) {
				CG_SetBurstFire( cent, clientNum, 24, 2 );
			} else {
				CG_SetBurstFire( cent, clientNum, 33, 2 );
			}
		}
		CG_FireWeapon( cent, 0 );
		break;
	case EV_MUZZLE_FLASH:
		DEBUGNAME("EV_MUZZLE_FLASH");
		CG_FireWeapon( cent, 0 );
		break;

	case EV_USE_ITEM0:
		DEBUGNAME("EV_USE_ITEM0");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM1:
		DEBUGNAME("EV_USE_ITEM1");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM2:
		DEBUGNAME("EV_USE_ITEM2");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM3:
		DEBUGNAME("EV_USE_ITEM3");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM4:
		DEBUGNAME("EV_USE_ITEM4");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM5:
		DEBUGNAME("EV_USE_ITEM5");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM6:
		DEBUGNAME("EV_USE_ITEM6");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM7:
		DEBUGNAME("EV_USE_ITEM7");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM8:
		DEBUGNAME("EV_USE_ITEM8");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM9:
		DEBUGNAME("EV_USE_ITEM9");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM10:
		DEBUGNAME("EV_USE_ITEM10");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM11:
		DEBUGNAME("EV_USE_ITEM11");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM12:
		DEBUGNAME("EV_USE_ITEM12");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM13:
		DEBUGNAME("EV_USE_ITEM13");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM14:
		DEBUGNAME("EV_USE_ITEM14");
		CG_UseItem( cent );
		break;
	case EV_USE_ITEM15:
		DEBUGNAME("EV_USE_ITEM15");
		CG_UseItem( cent );
		break;

	//=================================================================

	//
	// other events
	//
	case EV_PLAYER_TELEPORT_IN:
		DEBUGNAME("EV_PLAYER_TELEPORT_IN");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.teleInSound );
		CG_SpawnEffect( position);
		break;

	case EV_PLAYER_TELEPORT_OUT:
		DEBUGNAME("EV_PLAYER_TELEPORT_OUT");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.teleOutSound );
		CG_SpawnEffect(  position);
		break;

	case EV_ITEM_POP:
		DEBUGNAME("EV_ITEM_POP");
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.respawnSound );
		break;
	case EV_ITEM_RESPAWN:
		DEBUGNAME("EV_ITEM_RESPAWN");
		cent->miscTime = cg.time;	// scale up from this
		trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.respawnSound );
		break;

	case EV_GRENADE_BOUNCE:
		DEBUGNAME("EV_GRENADE_BOUNCE");
		if ( rand() & 1 ) {
			trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.hgrenb1aSound );
		} else {
			trap_S_StartSound (NULL, es->number, CHAN_AUTO, cgs.media.hgrenb2aSound );
		}
		break;

	case EV_SCOREPLUM:
		DEBUGNAME("EV_SCOREPLUM");
		CG_ScorePlum( cent->currentState.otherEntityNum, cent->lerpOrigin, cent->currentState.time );
		break;

	//
	// missile impacts
	//
	case EV_MISSILE_HIT:
		DEBUGNAME("EV_MISSILE_HIT");
		ByteToDir( es->eventParm, dir );
		CG_ArenaMissileHitPlayer( es->weapon, position, dir, es->otherEntityNum, es->generic1 );
		break;

	case EV_MISSILE_MISS:
		DEBUGNAME("EV_MISSILE_MISS");
		ByteToDir( es->eventParm, dir );
		CG_ArenaMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT, es->generic1 );
		break;

	case EV_MISSILE_MISS_METAL:
		DEBUGNAME("EV_MISSILE_MISS_METAL");
		ByteToDir( es->eventParm, dir );
		CG_ArenaMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_METAL, es->generic1 );
		break;

	case EV_RAILTRAIL:
		DEBUGNAME("EV_RAILTRAIL");
		cent->currentState.weapon = WP_RAILGUN;
		// if the end was on a nomark surface, don't make an explosion
		if ( cg_oldRail.integer || es->generic1 ) {
			CG_RailTrail( ci, es->origin2, es->pos.trBase, es );
		} else {
			CG_RailTrailNew( ci, es->origin2, es->pos.trBase, es );
		}
		if ( es->eventParm != 255 ) {
			ByteToDir( es->eventParm, dir );
			if ( es->generic1 ) {
				CG_RailHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT );
			} else {
				CG_ArenaMissileHitWall( es->weapon, es->clientNum, position, dir, IMPACTSOUND_DEFAULT, 0 );
			}
		}
		break;

	case EV_BULLET_HIT_WALL:
		DEBUGNAME("EV_BULLET_HIT_WALL");
		ByteToDir( es->eventParm, dir );
		CG_ArenaBullet( es->pos.trBase, es->otherEntityNum, dir, qfalse, ENTITYNUM_WORLD );
		break;

	case EV_BULLET_HIT_FLESH:
		DEBUGNAME("EV_BULLET_HIT_FLESH");
		CG_ArenaBullet( es->pos.trBase, es->otherEntityNum, dir, qtrue, es->eventParm );
		break;

	case EV_SHOTGUN:
		DEBUGNAME("EV_SHOTGUN");
		CG_ShotgunFire( es, CLASS_ARENA, 11, 700, 700 );
		break;

	case EV_EXPLODE_BARREL:
		DEBUGNAME("EV_EXPLODE_BARREL");
		CG_ExplodeBarrel( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT );
		break;

	case EV_DOOM_FIRE_WEAPON:
		DEBUGNAME("EV_DOOM_FIRE_WEAPON");
		break;

	case EV_DOOMSAW_HITFLESH:
		DEBUGNAME("EV_DOOMSAW_HITFLESH");
		ByteToDir( es->eventParm, dir );
		CG_DoomMissileHitPlayer( es->weapon, position, dir, es->otherEntityNum, 0 );
		break;

	case EV_DOOMSAW_MISS:
		DEBUGNAME("EV_DOOMSAW_MISS");
		ByteToDir( es->eventParm, dir );
		CG_DoomMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT );
		break;

	case EV_DOOM_BULLET_HIT_WALL:
		DEBUGNAME("EV_DOOM_BULLET_HIT_WALL");
		ByteToDir( es->eventParm, dir );
		CG_DoomBullet( es->pos.trBase, es->otherEntityNum, dir, qfalse, ENTITYNUM_WORLD );
		break;

	case EV_DOOM_BULLET_HIT_FLESH:
		DEBUGNAME("EV_DOOM_BULLET_HIT_FLESH");
		CG_DoomBullet( es->pos.trBase, es->otherEntityNum, dir, qtrue, es->eventParm );
		break;

	case EV_DOOM_SHOTPELLET_HIT_WALL:
		DEBUGNAME("EV_DOOM_SHOTPELLET_HIT_WALL");
		ByteToDir( es->eventParm, dir );
		CG_DoomShotPellet( es->pos.trBase, es->otherEntityNum, dir, qfalse, ENTITYNUM_WORLD );
		break;

	case EV_DOOM_SHOTPELLET_HIT_FLESH:
		DEBUGNAME("EV_DOOM_SHOTPELLET_HIT_FLESH");
		CG_DoomShotPellet( es->pos.trBase, es->otherEntityNum, dir, qtrue, es->eventParm );
		break;

	case EV_DOOM_BOOMSTICK:
		DEBUGNAME("EV_DOOM_BOOMSTICK");
		CG_ShotgunFire( es, CLASS_DOOM, 9, 550, 110 );
		break;

	case EV_DOOM_SHOTGUN:
		DEBUGNAME("EV_DOOM_SHOTGUN");
		CG_ShotgunFire( es, CLASS_DOOM, 22, 900, 750 );
		break;

	case EV_DOOM_MISSILEHIT:
		DEBUGNAME("EV_DOOM_MISSILEHIT");
		ByteToDir( es->eventParm, dir );
		CG_DoomMissileHitPlayer( es->weapon, position, dir, es->otherEntityNum, es->generic1 );
		break;

	case EV_DOOM_MISSILEMISS:
		DEBUGNAME("EV_DOOM_MISSILEMISS");
		ByteToDir( es->eventParm, dir );
		CG_DoomMissileHitWall( es->weapon, es->generic1, position, dir, IMPACTSOUND_DEFAULT );
		break;

	case EV_DOOM_MISSILEMISSMETAL:
		DEBUGNAME("EV_DOOM_MISSILEMISSMETAL");
		ByteToDir( es->eventParm, dir );
		CG_DoomMissileHitWall( es->weapon, es->generic1, position, dir, IMPACTSOUND_METAL );
		break;

	case EV_PRIME_GRENADE:
		DEBUGNAME("EV_PRIME_GRENADE");
		trap_S_StartSound( NULL, es->number, CHAN_WEAPON, cgs.media.handGrenadeFireSound );
		break;

	case EV_DOOM_BFG_CHARGE:
		DEBUGNAME("EV_DOOM_BFG_CHARGE");
		trap_S_StartSound( NULL, es->number, CHAN_WEAPON, cgs.media.doomBfgChargeSound );
		break;

	case EV_DOOM_BFG_FLASH:
		DEBUGNAME("EV_DOOM_BFG_FLASH");
		CG_BFG9000Flash( position );
		break;

	case EV_TICK_GRENADE:
		DEBUGNAME("EV_TICK_GRENADE");
		trap_S_StartSound( NULL, es->number, CHAN_WEAPON, cgs.media.handGrenadeTickSound );
		break;

	case EV_STROGG_BULLET_HIT_WALL:
		DEBUGNAME("EV_STROGG_BULLET_HIT_WALL");
		ByteToDir( es->eventParm, dir );
		CG_Bullet( es->pos.trBase, es->otherEntityNum, dir, qfalse, ENTITYNUM_WORLD );
		break;

	case EV_STROGG_BULLET_HIT_FLESH:
		DEBUGNAME("EV_STROGG_BULLET_HIT_FLESH");
		CG_Bullet( es->pos.trBase, es->otherEntityNum, dir, qtrue, es->eventParm );
		break;

	case EV_STROGG_BOUNCE:
		DEBUGNAME("EV_STROGG_BOUNCE");
		CG_Printf( "Bouncy grenade!\n" );
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.stroggGrenadeBounceSound );
		break;

	case EV_STROGG_MISSILEHIT:
		DEBUGNAME("EV_STROGG_MISSILEHIT");
		ByteToDir( es->eventParm, dir );
		CG_MissileHitPlayer( es->weapon, position, dir, es->otherEntityNum );
		if ( es->weapon == WP_BFG ) {
			CG_ParticleBFGExplosion( position );
		}
		break;

	case EV_STROGG_MISSILEMISS:
		DEBUGNAME("EV_Strogg_MISSILEMISS");
		ByteToDir( es->eventParm, dir );
		CG_MissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT );
		if ( es->weapon == WP_BFG ) {
			CG_ParticleBFGExplosion( position );
		}
		break;

	case EV_STROGG_MISSILEMISSMETAL:
		DEBUGNAME("EV_STROGG_MISSILEMISSMETAL");
		ByteToDir( es->eventParm, dir );
		CG_MissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_METAL );
		if ( es->weapon == WP_BFG ) {
			CG_ParticleBFGExplosion( position );
		}
		break;

	case EV_SLIPGATE_BOUNCE:
		DEBUGNAME("EV_SLIPGATE_BOUNCE");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.slipGrenadeBounceSound );
		break;

	case EV_SLIPGATE_MISSILEHIT:
		DEBUGNAME("EV_SLIPGATE_MISSILEHIT");
		ByteToDir( es->eventParm, dir );
		CG_SlipgateMissileHitPlayer( es->weapon, position, dir, es->otherEntityNum );
		break;

	case EV_SLIPGATE_MISSILEMISS:
		DEBUGNAME("EV_Slipgate_MISSILEMISS");
		ByteToDir( es->eventParm, dir );
		CG_SlipgateMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT );
		break;

	case EV_LIGHTNING_DISCHARGE:
		DEBUGNAME("EV_LIGHTNING_DISCHARGE");
		CG_Lightning_Discharge( position, es->eventParm );
		break;

	case EV_SLIPGATE_MISSILEMISSMETAL:
		DEBUGNAME("EV_SLIPGATE_MISSILEMISSMETAL");
		ByteToDir( es->eventParm, dir );
		CG_SlipgateMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_METAL );
		break;

	case EV_SLIPGATE_BOOMSTICK:
		DEBUGNAME("EV_SLIPGATE_BOOMSTICK");
		CG_ShotgunFire( es, CLASS_SLIPGATE, 6, 300, 300 );
		break;

	case EV_SLIPGATE_SHOTGUN:
		DEBUGNAME("EV_SLIPGATE_SHOTGUN");
		CG_ShotgunFire( es, CLASS_SLIPGATE, 14, 1050, 600 );
		break;

	case EV_STROGG_SHOTGUN:
		DEBUGNAME("EV_STROGG_SHOTGUN");
		CG_ShotgunFire( es, CLASS_STROGG, 10, 750, 375 );
		break;

	case EV_STROGG_BOOMSTICK:
		DEBUGNAME("EV_STROGG_BOOMSTICK");
		CG_ShotgunFire( es, CLASS_STROGG, 12, 375, 375 );
		break;

	case EV_STROGG_RAILTRAIL:
		DEBUGNAME("EV_STROGG_RAILTRAIL");
		cent->currentState.weapon = WP_RAILGUN;
		if ( es->eventParm != 255 ) {
			ByteToDir( es->eventParm, dir );
			if ( es->generic1 ) {
				CG_RailHitWall( es->weapon, 1, position, dir, IMPACTSOUND_DEFAULT );
			} else {
				CG_MissileHitWall( es->weapon, es->clientNum, position, dir, IMPACTSOUND_DEFAULT );
			}
		}
		CG_StroggRailTrail( ci, es->origin2, es->pos.trBase, es );
		break;

	case EV_BFG10K_FLASH:
		DEBUGNAME("EV_BFG10K_FLASH");
		CG_BFG10kFlash( position );
		break;

	case EV_BFGLASER:
		DEBUGNAME("EV_BFGLASER");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.stroggBfgLaserSound );
		break;

	case EV_BFGCHARGE:
		DEBUGNAME("EV_BFGCHARGE");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.stroggBfgSound );
		break;

	case EV_STROGG_CHAINGUN_3:
		DEBUGNAME("EV_STROGG_CHAINGUN_3");
		CG_ShotgunFire( es, CLASS_STROGG, 3, 225, 375 );
		break;

	case EV_STROGG_CHAINGUN_2:
		DEBUGNAME("EV_STROGG_CHAINGUN_2");
		CG_ShotgunFire( es, CLASS_STROGG, 2, 225, 375 );
		break;

	case EV_STROGG_CHAINGUN_1:
		DEBUGNAME("EV_STROGG_CHAINGUN_1");
		CG_ShotgunFire( es, CLASS_STROGG, 1, 225, 375 );
		break;

	case EV_EARTH_BULLET_HIT_WALL:
		DEBUGNAME("EV_EARTH_BULLET_HIT_WALL");
		ByteToDir( es->eventParm, dir );
		CG_EarthBullet( es->pos.trBase, es->otherEntityNum, dir, qfalse, ENTITYNUM_WORLD );
		break;

	case EV_EARTH_BULLET_HIT_FLESH:
		DEBUGNAME("EV_EARTH_BULLET_HIT_FLESH");
		CG_EarthBullet( es->pos.trBase, es->otherEntityNum, dir, qtrue, es->eventParm );
		break;

	case EV_EARTH_MISSILEHIT:
		DEBUGNAME("EV_EARTH_MISSILEHIT");
		ByteToDir( es->eventParm, dir );
		CG_EarthMissileHitPlayer( es->weapon, position, dir, es->otherEntityNum );
		break;

	case EV_EARTH_MISSILEMISS:
		DEBUGNAME("EV_EARTH_MISSILEMISS");
		ByteToDir( es->eventParm, dir );
		CG_EarthMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_DEFAULT, 0 );
		break;

	case EV_EARTH_MISSILEMISSMETAL:
		DEBUGNAME("EV_EARTH_MISSILEMISSMETAL");
		ByteToDir( es->eventParm, dir );
		CG_EarthMissileHitWall( es->weapon, 0, position, dir, IMPACTSOUND_METAL, 0 );
		break;

	case EV_EARTH_FLAME:
		DEBUGNAME("EV_EARTH_FLAME");
		ByteToDir( es->eventParm, dir );
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.onFireSound );
		break;

	case EV_EARTH_SINGE:
		DEBUGNAME("EV_EARTH_SINGE");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.airHissSound );
		break;

	case EV_GATLING_2:
		DEBUGNAME("EV_GATLING_2");
		CG_ShotgunFire( es, CLASS_EARTH, 2, 275, 350 );
		break;

	case EV_GATLING_1:
		DEBUGNAME("EV_GATLING_1");
		CG_ShotgunFire( es, CLASS_EARTH, 1, 275, 350 );
		break;

	case EV_DUALGATS_2:
		DEBUGNAME("EV_DUALGATS_2");
		CG_ShotgunFire( es, CLASS_EARTH, 2, 500, 500 );
		break;

	case EV_DUALGATS_1:
		DEBUGNAME("EV_DUALGATS_1");
		CG_ShotgunFire( es, CLASS_EARTH, 1, 500, 500 );
		break;

	case EV_AUTODOC:
		DEBUGNAME("EV_AUTODOC");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.techAutoDocSound );
		break;

	case EV_TIMEACCEL:
		DEBUGNAME("EV_TIMEACCEL");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.techTimeAccelSound );
		break;

	case EV_DISRUPTOR:
		DEBUGNAME("EV_DISRUPTOR");
		trap_S_StartSound( NULL, es->number, CHAN_AUTO, cgs.media.techDisruptorSound );
		CG_DisruptorEffect( es->clientNum );
		break;

	case EV_RANDOMCLASS:
		DEBUGNAME("EV_RANDOMCLASS");
		trap_Cvar_Set( "randomclass", va( "%i", es->eventParm ) );
		break;

	case EV_KAMIKAZE:
		DEBUGNAME("EV_KAMIKAZE");
		CG_KamikazeEffect( cent->lerpOrigin, es->generic1 );
		break;

	case EV_GENERAL_SOUND:
		DEBUGNAME("EV_GENERAL_SOUND");
		if ( cgs.gameSounds[ es->eventParm ] ) {
			trap_S_StartSound (NULL, es->number, CHAN_VOICE, cgs.gameSounds[ es->eventParm ] );
		} else {
			s = CG_ConfigString( CS_SOUNDS + es->eventParm );
			trap_S_StartSound (NULL, es->number, CHAN_VOICE, CG_CustomSound( es->number, s ) );
		}
		break;

	case EV_GLOBAL_SOUND:	// play from the player's head so it never diminishes
		DEBUGNAME("EV_GLOBAL_SOUND");
		if ( cgs.gameSounds[ es->eventParm ] ) {
			trap_S_StartSound (NULL, cg.snap->ps.clientNum, CHAN_AUTO, cgs.gameSounds[ es->eventParm ] );
		} else {
			s = CG_ConfigString( CS_SOUNDS + es->eventParm );
			trap_S_StartSound (NULL, cg.snap->ps.clientNum, CHAN_AUTO, CG_CustomSound( es->number, s ) );
		}
		break;

	case EV_GLOBAL_TEAM_SOUND:	// play from the player's head so it never diminishes
		{
			DEBUGNAME("EV_GLOBAL_TEAM_SOUND");
			switch( es->eventParm ) {
				case GTS_RED_CAPTURE: // CTF: red team captured the blue flag, 1FCTF: red team captured the neutral flag
					if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
						switch ( cg_announcer.integer ) {
						case 0:
						default:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						case 1:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						case 2:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						}
					} else {
						switch ( cg_announcer.integer ) {
						case 0:
						default:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						case 1:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						case 2:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						}
					}
					break;
				case GTS_BLUE_CAPTURE: // CTF: blue team captured the red flag, 1FCTF: blue team captured the neutral flag
					if ( cgs.clientinfo[cg.clientNum].team == TEAM_BLUE ) {
						switch ( cg_announcer.integer ) {
						case 0:
						default:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						case 1:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						case 2:
							CG_AddBufferedSound( cgs.media.captureYourTeamSound );
							break;
						}
					} else {
						switch ( cg_announcer.integer ) {
						case 0:
						default:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						case 1:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						case 2:
							CG_AddBufferedSound( cgs.media.captureOpponentSound );
							break;
						}
					}
					break;
				case GTS_RED_RETURN: // CTF: blue flag returned, 1FCTF: never used
					if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
						CG_AddBufferedSound( cgs.media.returnYourTeamSound );
						break;
					} else {
						CG_AddBufferedSound( cgs.media.returnOpponentSound );
						switch ( cg_announcer.integer ) {
						case 0:
						default:
							CG_AddBufferedSound( cgs.media.blueFlagReturnedSound );
							break;
						case 1:
							CG_AddBufferedSound( cgs.media.blueFlagReturnedSoundM );
							break;
						case 2:
							CG_AddBufferedSound( cgs.media.blueFlagReturnedSoundF );
							break;
						}
					}
					break;
				case GTS_BLUE_RETURN: // CTF red flag returned, 1FCTF: neutral flag returned
					if ( cgs.clientinfo[cg.clientNum].team == TEAM_BLUE ) {
						CG_AddBufferedSound( cgs.media.returnYourTeamSound );
					} else {
						CG_AddBufferedSound( cgs.media.returnOpponentSound );
					}
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.redFlagReturnedSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.redFlagReturnedSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.redFlagReturnedSoundF );
						break;
					}
					break;

				case GTS_RED_TAKEN: // CTF: red team took blue flag, 1FCTF: blue team took the neutral flag
					// if this player picked up the flag then a sound is played in CG_CheckLocalSounds
					if (cg.snap->ps.powerups[PW_BLUEFLAG] || cg.snap->ps.powerups[PW_NEUTRALFLAG]) {
					}
					else {
						if (cgs.clientinfo[cg.clientNum].team == TEAM_BLUE) {
							switch ( cg_announcer.integer ) {
							case 0:
							default:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSound );
								break;
							case 1:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSoundM );
								break;
							case 2:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSoundF );
								break;
							}
						}
						else if (cgs.clientinfo[cg.clientNum].team == TEAM_RED) {
							switch ( cg_announcer.integer ) {
							case 0:
							default:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSound );
								break;
							case 1:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSoundM );
								break;
							case 2:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSoundF );
								break;
							}
						}
					}
					break;
				case GTS_BLUE_TAKEN: // CTF: blue team took the red flag, 1FCTF red team took the neutral flag
					// if this player picked up the flag then a sound is played in CG_CheckLocalSounds
					if (cg.snap->ps.powerups[PW_REDFLAG] || cg.snap->ps.powerups[PW_NEUTRALFLAG]) {
					}
					else {
						if (cgs.clientinfo[cg.clientNum].team == TEAM_RED) {
							switch ( cg_announcer.integer ) {
							case 0:
							default:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSound );
								break;
							case 1:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSoundM );
								break;
							case 2:
								CG_AddBufferedSound( cgs.media.enemyTookYourFlagSoundF );
								break;
							}
						}
						else if (cgs.clientinfo[cg.clientNum].team == TEAM_BLUE) {
							switch ( cg_announcer.integer ) {
							case 0:
							default:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSound );
								break;
							case 1:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSoundM );
								break;
							case 2:
								CG_AddBufferedSound( cgs.media.yourTeamTookEnemyFlagSoundF );
								break;
							}
						}
					}
					break;
				case GTS_REDOBELISK_ATTACKED: // Overload: red obelisk is being attacked
					if (cgs.clientinfo[cg.clientNum].team == TEAM_RED) {
						CG_AddBufferedSound( cgs.media.yourBaseIsUnderAttackSound );
					}
					break;
				case GTS_BLUEOBELISK_ATTACKED: // Overload: blue obelisk is being attacked
					if (cgs.clientinfo[cg.clientNum].team == TEAM_BLUE) {
						CG_AddBufferedSound( cgs.media.yourBaseIsUnderAttackSound );
					}
					break;

				case GTS_REDTEAM_SCORED:
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.redScoredSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.redScoredSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.redScoredSoundF );
						break;
					}
					break;
				case GTS_BLUETEAM_SCORED:
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.blueScoredSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.blueScoredSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.blueScoredSoundF );
						break;
					}
					break;
				case GTS_REDTEAM_TOOK_LEAD:
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.redLeadsSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.redLeadsSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.redLeadsSoundF );
						break;
					}
					break;
				case GTS_BLUETEAM_TOOK_LEAD:
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.blueLeadsSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.blueLeadsSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.blueLeadsSoundF );
						break;
					}
					break;
				case GTS_TEAMS_ARE_TIED:
					switch ( cg_announcer.integer ) {
					case 0:
					default:
						CG_AddBufferedSound( cgs.media.teamsTiedSound );
						break;
					case 1:
						CG_AddBufferedSound( cgs.media.teamsTiedSoundM );
						break;
					case 2:
						CG_AddBufferedSound( cgs.media.teamsTiedSoundF );
						break;
					}
					break;
				default:
					break;
			}
			break;
		}

	case EV_PAIN:
		// local player sounds are triggered in CG_CheckLocalSounds,
		// so ignore events on the player
		DEBUGNAME("EV_PAIN");
		CG_PainEvent( cent, es->eventParm );
		break;

	case EV_DROWN:
		DEBUGNAME("EV_WATERDEATH");
		trap_S_StartSound( NULL, es->number, CHAN_VOICE,
			CG_CustomSound( es->number, va("*drown.wav") ) );
		break;

	case EV_GURP:
		DEBUGNAME("EV_GURP");
		if ( rand() & 1 ) {
			trap_S_StartSound( NULL, es->number, CHAN_VOICE,
				CG_CustomSound( es->number, va("sound/player/gurp1.wav") ) );
		} else {
			trap_S_StartSound( NULL, es->number, CHAN_VOICE,
				CG_CustomSound( es->number, va("sound/player/gurp2.wav") ) );
		}
		break;

	case EV_DEATH1:
	case EV_DEATH2:
	case EV_DEATH3:
		DEBUGNAME("EV_DEATHx");
		trap_S_StartSound( NULL, es->number, CHAN_VOICE, 
				CG_CustomSound( es->number, va("*death%i.wav", event - EV_DEATH1 + 1) ) );
		break;


	case EV_OBITUARY:
		DEBUGNAME("EV_OBITUARY");
		CG_Obituary( es );
		break;

	//
	// powerup events
	//
	case EV_POWERUP_QUAD:
		DEBUGNAME("EV_POWERUP_QUAD");
		if ( es->number == cg.snap->ps.clientNum ) {
			cg.powerupActive = PW_QUAD;
			cg.powerupTime = cg.time;
		}
		trap_S_StartSound (NULL, es->number, CHAN_ITEM, cgs.media.quadSound );
		break;
	case EV_POWERUP_BERSERKER:
		DEBUGNAME("EV_POWERUP_BERSERKER");
		if ( es->number ) {
			vec3_t org;

			VectorCopy( cg_entities[es->otherEntityNum].lerpOrigin, org );
			trap_S_StartSound (org, es->number, CHAN_ITEM, cgs.media.quadSound );
		}
		break;
	case EV_POWERUP_BATTLESUIT:
		DEBUGNAME("EV_POWERUP_BATTLESUIT");
		if ( es->number == cg.snap->ps.clientNum ) {
			cg.powerupActive = PW_BATTLESUIT;
			cg.powerupTime = cg.time;
		}
		trap_S_StartSound (NULL, es->number, CHAN_ITEM, cgs.media.protectSound );
		break;
	case EV_POWERUP_REGEN:
		DEBUGNAME("EV_POWERUP_REGEN");
		if ( es->number == cg.snap->ps.clientNum ) {
			cg.powerupActive = PW_REGEN;
			cg.powerupTime = cg.time;
		}
		trap_S_StartSound (NULL, es->number, CHAN_ITEM, cgs.media.regenSound );
		break;

	case EV_GIB_PLAYER:
		DEBUGNAME("EV_GIB_PLAYER");
		// don't play gib sound when using the kamikaze because it interferes
		// with the kamikaze sound, downside is that the gib sound will also
		// not be played when someone is gibbed while just carrying the kamikaze
		trap_S_StartSound( NULL, es->number, CHAN_BODY, cgs.media.gibSound );
		CG_GibPlayer( cent->lerpOrigin );
		break;

	case EV_BREAK_GLASS:
		DEBUGNAME("EV_BREAK_GLASS");
		trap_S_StartSound( NULL, es->number, CHAN_BODY, cgs.media.breakGlassSound );
		CG_BreakGlass( cent->lerpOrigin );
		break;

	case EV_STOPLOOPINGSOUND:
		DEBUGNAME("EV_STOPLOOPINGSOUND");
		trap_S_StopLoopingSound( es->number );
		es->loopSound = 0;
		break;

	case EV_DEBUG_LINE:
		DEBUGNAME("EV_DEBUG_LINE");
		CG_Beam( cent );
		break;

	case EV_HOLYSHIT:
		DEBUGNAME("EV_HOLYSHIT");
		switch ( cg_announcer.integer ) {
		case 0:
		default:
			CG_AddBufferedSound( cgs.media.holyShitSound );
			break;
		case 1:
			CG_AddBufferedSound( cgs.media.holyShitSoundM );
			break;
		case 2:
			CG_AddBufferedSound( cgs.media.holyShitSoundF );
			break;
		}
		break;

	case EV_VENGEANCE_SUMMON:
		DEBUGNAME("EV_VENGEANCE_SUMMON");
		trap_S_StartSound( NULL, es->otherEntityNum, CHAN_AUTO, cgs.media.vengeanceSound );
		break;

	case EV_BFG_PARTICLE_BLAST:
		DEBUGNAME("EV_BFG_PARTICLE_BLAST");
		CG_ParticleShrapnel( es );
		break;

	case EV_BFG_PARTICLE_HIT:
		DEBUGNAME("EV_BFG_PARTICLE_HIT");
		CG_PlasmaFlashSmall( position );
		CG_KillShrapnelParticle( es->otherEntityNum, es->eventParm );
		break;

	case EV_Q3BFG_FLASH:
		DEBUGNAME("EV_Q3BFG_FLASH");
		CG_PlasmaFlashBig( position );
		break;

	default:
		DEBUGNAME("UNKNOWN");
		CG_Error( "Unknown event: %i", event );
		break;
	}

}


/*
==============
CG_CheckEvents

==============
*/
void CG_CheckEvents( centity_t *cent ) {
	// check for event-only entities
	if ( cent->currentState.eType > ET_EVENTS ) {
		if ( cent->previousEvent ) {
			return;	// already fired
		}
		// if this is a player event set the entity number of the client entity number
		if ( cent->currentState.eFlags & EF_PLAYER_EVENT ) {
			cent->currentState.number = cent->currentState.otherEntityNum;
		}

		cent->previousEvent = 1;

		cent->currentState.event = cent->currentState.eType - ET_EVENTS;
	} else {
		// check for events riding with another entity
		if ( cent->currentState.event == cent->previousEvent ) {
			return;
		}
		cent->previousEvent = cent->currentState.event;
		if ( ( cent->currentState.event & ~EV_EVENT_BITS ) == 0 ) {
			return;
		}
	}

	// calculate the position at exactly the frame time
	BG_EvaluateTrajectory( &cent->currentState.pos, cg.snap->serverTime, cent->lerpOrigin, cgs.gravity );
	CG_SetEntitySoundPosition( cent );

	CG_EntityEvent( cent, cent->lerpOrigin );
}
