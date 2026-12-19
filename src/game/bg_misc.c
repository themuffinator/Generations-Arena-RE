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
// bg_misc.c -- both games misc functions, all completely stateless

#include "q_shared.h"
#include "bg_public.h"

gitem_t	bg_itemlist[] = 
{
	{
		NULL,
		NULL,
		{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL },
		NULL,
		NULL,
		0,
		0,
		0,
		"",
		""
	},	// leave index 0 alone

	{
		"item_armor_shard",
		"sound/misc/ar1_pkup.wav",
		{
			"models/powerups/armor/shard.md3",
			"models/powerups/armor/shard_sphere.md3",
			"models/powerups/armor/shardearth.md3",
			"models/powerups/armor/shard_sphereearth.md3",
			"models/powerups/armor/sharddoom.md3",
			"models/powerups/armor/shard_spheredoom.md3",
			"models/powerups/armor/shardslip.md3",
			"models/powerups/armor/shard_sphereslip.md3",
			"models/powerups/armor/shardstrogg.md3",
			"models/powerups/armor/shard_spherestrogg.md3"
		},
/* icon */		"icons/iconr_shard",
/* pickup */	"Armor Shard",
		5,
		IT_ARMOR,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_armor_combat",
		"sound/misc/ar2_pkup.wav",
		{
			"models/powerups/armor/armor_yel.md3",
			0,
			"models/powerups/armor/armor_yellowearth.md3",
			0,
			"models/powerups/armor/armor_yellowdoom.md3",
			0,
			"models/powerups/armor/armor_yellowslip.md3",
			0,
			"models/powerups/armor/armor_yellowstrogg.md3",
			0
		},
/* icon */		"icons/iconr_yellow",
/* pickup */	"Armor",
		50,
		IT_ARMOR,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_armor_body",
		"sound/misc/ar2_pkup.wav",
		{
			"models/powerups/armor/armor_red.md3",
			0,
			"models/powerups/armor/armor_redearth.md3",
			0,
			"models/powerups/armor/armor_reddoom.md3",
			0,
			"models/powerups/armor/armor_redslip.md3",
			0,
			"models/powerups/armor/armor_redstrogg.md3",
			0
		},
/* icon */		"icons/iconr_red",
/* pickup */	"Heavy Armor",
		100,
		IT_ARMOR,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_health_small",
		"sound/items/s_health.wav",
		{
			"models/powerups/health/small_cross.md3",
			"models/powerups/health/small_sphere.md3",
			"models/powerups/health/small_crossearth.md3",
			0,
			"models/powerups/health/small_crossdoom.md3",
			0,
			"models/powerups/health/small_crossslip.md3",
			0,
			"models/powerups/health/small_crossstrogg.md3",
			0
		},
/* icon */		"icons/iconh_green",
/* pickup */	"5 Health",
		5,
		IT_HEALTH,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_health",
		"sound/items/n_health.wav",
		{
			"models/powerups/health/medium_cross.md3",
			"models/powerups/health/medium_sphere.md3",
			"models/powerups/health/medium_crossearth.md3",
			0,
			"models/powerups/health/medium_crossdoom.md3",
			0,
			"models/powerups/health/medium_crossslip.md3",
			0,
			"models/powerups/health/medium_crossstrogg.md3",
			0
		},
/* icon */		"icons/iconh_yellow",
/* pickup */	"25 Health",
		25,
		IT_HEALTH,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_health_large",
		"sound/items/l_health.wav",
		{
			"models/powerups/health/large_cross.md3",
			"models/powerups/health/large_sphere.md3",
			"models/powerups/health/large_crossearth.md3",
			0,
			"models/powerups/health/large_crossdoom.md3",
			0,
			"models/powerups/health/large_crossslip.md3",
			0,
			"models/powerups/health/large_crossstrogg.md3",
			0
		},
/* icon */		"icons/iconh_red",
/* pickup */	"50 Health",
		50,
		IT_HEALTH,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_health_mega",
		"sound/items/m_health.wav",
		{
			"models/powerups/health/mega_cross.md3",
			"models/powerups/health/mega_sphere.md3",
			"models/powerups/health/mega_crossearth.md3",
			0,
			"models/powerups/health/mega_crossdoom.md3",
			0,
			"models/powerups/health/mega_crossslip.md3",
			0,
			"models/powerups/health/mega_crossstrogg.md3",
			0
		},
/* icon */		"icons/iconh_mega",
/* pickup */	"Mega Health",
		100,
		IT_HEALTH,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_gauntlet",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/gauntlet/gauntlet.md3",
			0,
			"models/weapons2/gauntlet/gauntletearth.md3",
			0,
			"models/weapons2/gauntlet/gauntletdoom.md3",
			0,
			"models/weapons2/gauntlet/gauntletslip.md3",
			0,
			"models/weapons2/gauntlet/gauntletstrogg.md3",
			0
		},
/* icon */		"icons/iconw_gauntlet",
/* pickup */	"Gauntlet",
		0,
		IT_WEAPON,
		WP_GAUNTLET,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_shotgun",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/shotgun/shotgun.md3",
			0,
			"models/weapons2/shotgun/shotgunearth.md3",
			0,
			"models/weapons2/shotgun/shotgundoom.md3",
			0,
			"models/weapons2/shotgun/shotgunslip.md3",
			0,
			"models/weapons2/shotgun/shotgunstrogg.md3",
			0
		},
/* icon */		"icons/iconw_shotgun",
/* pickup */	"Shotgun",
		10,
		IT_WEAPON,
		WP_SHOTGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_machinegun",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/machinegun/machinegun.md3",
			0,
			"models/weapons2/machinegun/machinegunearth.md3",
			0,
			"models/weapons2/machinegun/machinegundoom.md3",
			0,
			"models/weapons2/machinegun/machinegunslip.md3",
			0,
			"models/weapons2/machinegun/machinegunstrogg.md3",
			0
		},
/* icon */		"icons/iconw_machinegun",
/* pickup */	"Machinegun",
		50,
		IT_WEAPON,
		WP_MACHINEGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_grenadelauncher",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/grenadel/grenadel.md3",
			0,
			"models/weapons2/grenadel/grenadelearth.md3",
			0,
			"models/weapons2/grenadel/grenadeldoom.md3",
			0,
			"models/weapons2/grenadel/grenadelslip.md3",
			0,
			"models/weapons2/grenadel/grenadelstrogg.md3",
			0
		},
/* icon */		"icons/iconw_grenade",
/* pickup */	"Grenade Launcher",
		10,
		IT_WEAPON,
		WP_GRENADE_LAUNCHER,
/* precache */	"",
/* sounds */	"sound/weapons/grenade/hgrenb1a.wav sound/weapons/grenade/hgrenb2a.wav"
	},

	{
		"weapon_rocketlauncher",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/rocketl/rocketl.md3",
			0,
			"models/weapons2/rocketl/rocketlearth.md3",
			0,
			"models/weapons2/rocketl/rocketldoom.md3",
			0,
			"models/weapons2/rocketl/rocketlslip.md3",
			0,
			"models/weapons2/rocketl/rocketlstrogg.md3",
			0
		},
/* icon */		"icons/iconw_rocket",
/* pickup */	"Rocket Launcher",
		10,
		IT_WEAPON,
		WP_ROCKET_LAUNCHER,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_lightning",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/lightning/lightning.md3",
			0,
			"models/weapons2/lightning/lightningearth.md3",
			0,
			"models/weapons2/lightning/lightningdoom.md3",
			0,
			"models/weapons2/lightning/lightningslip.md3",
			0,
			"models/weapons2/lightning/lightningstrogg.md3",
			0
		},
/* icon */		"icons/iconw_lightning",
/* pickup */	"Lightning Gun",
		100,
		IT_WEAPON,
		WP_LIGHTNING,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_railgun",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/railgun/railgun.md3",
			0,
			"models/weapons2/railgun/railgunearth.md3",
			0,
			"models/weapons2/railgun/railgundoom.md3",
			0,
			"models/weapons2/railgun/railgunslip.md3",
			0,
			"models/weapons2/railgun/railgunstrogg.md3",
			0
		},
/* icon */		"icons/iconw_railgun",
/* pickup */	"Railgun",
		10,
		IT_WEAPON,
		WP_RAILGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_plasmagun",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/plasma/plasma.md3",
			0,
			"models/weapons2/plasma/plasmaearth.md3",
			0,
			"models/weapons2/plasma/plasmadoom.md3",
			0,
			"models/weapons2/plasma/plasmaslip.md3",
			0,
			"models/weapons2/plasma/plasmastrogg.md3",
			0
		},
/* icon */		"icons/iconw_plasma",
/* pickup */	"Plasma Gun",
		50,
		IT_WEAPON,
		WP_PLASMAGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_bfg",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/bfg/bfg.md3",
			0,
			"models/weapons2/bfg/bfgearth.md3",
			0,
			"models/weapons2/bfg/bfgdoom.md3",
			0,
			"models/weapons2/bfg/bfgslip.md3",
			0,
			"models/weapons2/bfg/bfgstrogg.md3",
			0
		},
/* icon */		"icons/iconw_bfg",
/* pickup */	"BFG",
		20,
		IT_WEAPON,
		WP_BFG,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_grapplinghook",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/grapple/grapple.md3",
			0,
			"models/weapons2/grapple/grappleearth.md3",
			0,
			"models/weapons2/grapple/grappledoom.md3",
			0,
			"models/weapons2/grapple/grappleslip.md3",
			0,
			"models/weapons2/grapple/grapplestrogg.md3",
			0
		},
/* icon */		"icons/iconw_grapple",
/* pickup */	"Grappling Hook",
		0,
		IT_WEAPON,
		WP_GRAPPLING_HOOK,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_shells",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/shotgunam.md3",
			0,
			"models/powerups/ammo/shotgunamearth.md3",
			0,
			"models/powerups/ammo/shotgunamdoom.md3",
			0,
			"models/powerups/ammo/shotgunamslip.md3",
			0,
			"models/powerups/ammo/shotgunamstrogg.md3",
			0
		},
/* icon */		"icons/icona_shotgun",
/* pickup */	"Shells",
		10,
		IT_AMMO,
		WP_SHOTGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_bullets",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/machinegunam.md3",
			0,
			"models/powerups/ammo/machinegunamearth.md3",
			0,
			"models/powerups/ammo/machinegunamdoom.md3",
			0,
			"models/powerups/ammo/machinegunamslip.md3",
			0,
			"models/powerups/ammo/machinegunamstrogg.md3",
			0
		},
/* icon */		"icons/icona_machinegun",
/* pickup */	"Bullets",
		50,
		IT_AMMO,
		WP_MACHINEGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_grenades",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/grenadeam.md3",
			0,
			"models/powerups/ammo/grenadeamearth.md3",
			0,
			"models/powerups/ammo/grenadeamdoom.md3",
			0,
			"models/powerups/ammo/grenadeamslip.md3",
			0,
			"models/powerups/ammo/grenadeamstrogg.md3",
			0
		},
/* icon */		"icons/icona_grenade",
/* pickup */	"Grenades",
		5,
		IT_AMMO,
		WP_GRENADE_LAUNCHER,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_cells",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/plasmaam.md3",
			0,
			"models/powerups/ammo/plasmaamearth.md3",
			0,
			"models/powerups/ammo/plasmaamdoom.md3",
			0,
			"models/powerups/ammo/plasmaamslip.md3",
			0,
			"models/powerups/ammo/plasmaamstrogg.md3",
			0
		},
/* icon */		"icons/icona_plasma",
/* pickup */	"Cells",
		30,
		IT_AMMO,
		WP_PLASMAGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_lightning",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/lightningam.md3",
			0,
			"models/powerups/ammo/lightningamearth.md3",
			0,
			"models/powerups/ammo/lightningamdoom.md3",
			0,
			"models/powerups/ammo/lightningamslip.md3",
			0,
			"models/powerups/ammo/lightningamstrogg.md3",
			0
		},
/* icon */		"icons/icona_lightning",
/* pickup */	"Lightning",
		60,
		IT_AMMO,
		WP_LIGHTNING,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_rockets",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/rocketam.md3",
			0,
			"models/powerups/ammo/rocketamearth.md3",
			0,
			"models/powerups/ammo/rocketamdoom.md3",
			0,
			"models/powerups/ammo/rocketamslip.md3",
			0,
			"models/powerups/ammo/rocketamstrogg.md3",
			0
		},
/* icon */		"icons/icona_rocket",
/* pickup */	"Rockets",
		5,
		IT_AMMO,
		WP_ROCKET_LAUNCHER,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_slugs",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/railgunam.md3",
			0,
			"models/powerups/ammo/railgunamearth.md3",
			0,
			"models/powerups/ammo/railgunamdoom.md3",
			0,
			"models/powerups/ammo/railgunamslip.md3",
			0,
			"models/powerups/ammo/railgunamstrogg.md3",
			0
		},
/* icon */		"icons/icona_railgun",
/* pickup */	"Slugs",
		10,
		IT_AMMO,
		WP_RAILGUN,
/* precache */	"",
/* sounds */	""
	},

	{
		"ammo_bfg",
		"sound/misc/am_pkup.wav",
		{
			"models/powerups/ammo/bfgam.md3",
			0,
			"models/powerups/ammo/bfgamearth.md3",
			0,
			"models/powerups/ammo/bfgamdoom.md3",
			0,
			"models/powerups/ammo/bfgamslip.md3",
			0,
			"models/powerups/ammo/bfgamstrogg.md3",
			0
		},
/* icon */		"icons/icona_bfg",
/* pickup */	"Bfg Ammo",
		15,
		IT_AMMO,
		WP_BFG,
/* precache */	"",
/* sounds */	""
	},

	{
		"holdable_teleporter",
		"sound/items/holdable.wav",
		{
			"models/powerups/holdable/teleporter.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/teleporter",
/* pickup */	"Personal Teleporter",
		60,
		IT_HOLDABLE,
		HI_TELEPORTER,
/* precache */	"",
/* sounds */	""
	},

	{
		"holdable_medkit",
		"sound/items/holdable.wav",
		{
			"models/powerups/holdable/medkit.md3",
			"models/powerups/holdable/medkit_sphere.md3",
			"models/powerups/holdable/medkitearth.md3",
			0,
			"models/powerups/holdable/medkitdoom.md3",
			0,
			"models/powerups/holdable/medkitslip.md3",
			0,
			"models/powerups/holdable/medkitstrogg.md3",
			0
		},
/* icon */		"icons/medkit",
/* pickup */	"Medkit",
		60,
		IT_HOLDABLE,
		HI_MEDKIT,
/* precache */	"",
/* sounds */	"sound/items/use_medkit.wav"
	},

	{
		"item_quad",
		"sound/items/quaddamage.wav",
		{
			"models/powerups/instant/quad.md3",
			"models/powerups/instant/quad_ring.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/quad",
/* pickup */	"Quad Damage",
		30,
		IT_POWERUP,
		PW_QUAD,
/* precache */	"",
/* sounds */	"sound/items/damage2.wav sound/items/damage3.wav"
	},

	{
		"item_enviro",
		"sound/items/protect.wav",
		{
			"models/powerups/instant/enviro.md3",
			"models/powerups/instant/enviro_ring.md3",
			"models/powerups/instant/enviroearth.md3",
			0,
			"models/powerups/instant/envirodoom.md3",
			0,
			"models/powerups/instant/enviroslip.md3",
			0,
			"models/powerups/instant/envirostrogg.md3",
			0
		},
/* icon */		"icons/envirosuit",
/* pickup */	"Invulnerability",
		30,
		IT_POWERUP,
		PW_BATTLESUIT,
/* precache */	"",
/* sounds */	"sound/items/airout.wav sound/items/protect3.wav"
	},

	{
		"item_haste",
		"sound/items/haste.wav",
		{
			"models/powerups/instant/haste.md3",
			"models/powerups/instant/haste_ring.md3",
			"models/powerups/instant/hasteearth.md3",
			0,
			"models/powerups/instant/hastedoom.md3",
			0,
			"models/powerups/instant/hasteslip.md3",
			0,
			"models/powerups/instant/hastestrogg.md3",
			0
		},
/* icon */		"icons/haste",
/* pickup */	"Speed",
		30,
		IT_POWERUP,
		PW_HASTE,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_invis",
		"sound/items/invisibility.wav",
		{
			"models/powerups/instant/invis.md3",
			"models/powerups/instant/invis_ring.md3",
			"models/powerups/instant/invisearth.md3",
			0,
			"models/powerups/instant/invisdoom.md3",
			0,
			"models/powerups/instant/invisslip.md3",
			0,
			"models/powerups/instant/invisstrogg.md3",
			0
		},
/* icon */		"icons/invis",
/* pickup */	"Invisibility",
		30,
		IT_POWERUP,
		PW_INVIS,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_regen",
		"sound/items/regeneration.wav",
		{
			"models/powerups/instant/regen.md3",
			"models/powerups/instant/regen_ring.md3",
			"models/powerups/instant/regenearth.md3",
			0,
			"models/powerups/instant/regendoom.md3",
			0,
			"models/powerups/instant/regenslip.md3",
			0,
			"models/powerups/instant/regenstrogg.md3",
			0
		},
/* icon */		"icons/regen",
/* pickup */	"Regeneration",
		30,
		IT_POWERUP,
		PW_REGEN,
/* precache */	"",
/* sounds */	"sound/items/regen.wav"
	},

	{
		"item_flight",
		"sound/items/flight.wav",
		{
			"models/powerups/instant/flight.md3",
			"models/powerups/instant/flight_ring.md3",
			"models/powerups/instant/flightearth.md3",
			0,
			"models/powerups/instant/flightdoom.md3",
			0,
			"models/powerups/instant/flightslip.md3",
			0,
			"models/powerups/instant/flightstrogg.md3",
			0
		},
/* icon */		"icons/flight",
/* pickup */	"Flight",
		60,
		IT_POWERUP,
		PW_FLIGHT,
/* precache */	"",
/* sounds */	"sound/items/flight.wav"
	},

	{
		"team_CTF_redflag",
		NULL,
		{
			"models/flags/r_flag.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/iconf_red1",
/* pickup */	"Red Flag",
		0,
		IT_TEAM,
		PW_REDFLAG,
/* precache */	"",
/* sounds */	""
	},

	{
		"team_CTF_blueflag",
		NULL,
		{
			"models/flags/b_flag.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/iconf_blu1",
/* pickup */	"Blue Flag",
		0,
		IT_TEAM,
		PW_BLUEFLAG,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_boomstick",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/boomstick/boomstick.md3",
			0,
			"models/weapons2/boomstick/boomstickearth.md3",
			0,
			"models/weapons2/boomstick/boomstickdoom.md3",
			0,
			"models/weapons2/boomstick/boomstickslip.md3",
			0,
			"models/weapons2/boomstick/boomstickstrogg.md3",
			0
		},
/* icon */		"icons/iconw_shotgun",
/* pickup */	"Boomstick",
		10,
		IT_WEAPON,
		WP_BOOMSTICK,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_pistol",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/pistol/pistol.md3",
			0,
			"models/weapons2/pistol/pistolearth.md3",
			0,
			"models/weapons2/pistol/pistoldoom.md3",
			0,
			"models/weapons2/pistol/pistolslip.md3",
			0,
			"models/weapons2/pistol/pistolstrogg.md3",
			0
		},
/* icon */		"icons/doom/iconw_pistol",
/* pickup */	"Pistol",
		0,
		IT_WEAPON,
		WP_PISTOL,
/* precache */	"",
/* sounds */	""
	},

	{
		"weapon_grenades",
		"sound/misc/w_pkup.wav",
		{
			"models/weapons2/grenades/grenades.md3",
			0,
			"models/weapons2/grenades/grenadesearth.md3",
			0,
			"models/weapons2/grenades/grenadesdoom.md3",
			0,
			"models/weapons2/grenades/grenadesslip.md3",
			0,
			"models/weapons2/grenades/grenadesstrogg.md3",
			0
		},
/* icon */		"icons/iconw_grenade",
/* pickup */	"Hand Grenades",
		0,
		IT_WEAPON,
		WP_HANDGRENADES,
/* precache */	"",
/* sounds */	""
	},

	{
		"",
		"sound/misc/am_pkup.wav",
		{
			"models/backpack/backpack.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/slipgate/backpack",
/* pickup */	"Backpack",
		0,
		IT_BACKPACK,
		0,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_amplifier",
		"sound/misc/am_pkup.wav",
		{
			"models/techs/poweramp.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/poweramp",
/* pickup */	"Power Amplifier",
		30,
		IT_PERSISTANT_POWERUP,
		PW_AMPLIFIER,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_autodoc",
		"sound/misc/am_pkup.wav",
		{
			"models/techs/autodoc.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/autodoc",
/* pickup */	"AutoDoc",
		30,
		IT_PERSISTANT_POWERUP,
		PW_AUTODOC,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_timeaccel",
		"sound/misc/am_pkup.wav",
		{
			"models/techs/timeaccel.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/timeaccel",
/* pickup */	"Time Accelerator",
		30,
		IT_PERSISTANT_POWERUP,
		PW_TIMEACCEL,
/* precache */	"",
/* sounds */	""
	},

	{
		"item_disruptor",
		"sound/misc/am_pkup.wav",
		{
			"models/techs/disruptor.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/disruptor",
/* pickup */	"Disruptor Shield",
		30,
		IT_PERSISTANT_POWERUP,
		PW_DISRUPTOR,
/* precache */	"",
/* sounds */	""
	},

	{
		"holdable_kamikaze",
		"sound/items/holdable.wav",
		{
			"models/powerups/holdable/vengeance.md3",
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0,
			0
		},
/* icon */		"icons/vengeance",
/* pickup */	"Vengeance",
		30,
		IT_HOLDABLE,
		HI_KAMIKAZE,
/* precache */	"",
/* sounds */	""
	},

	// end of list marker
	{NULL}
};

int		bg_numItems = sizeof(bg_itemlist) / sizeof(bg_itemlist[0]) - 1;


/*
==============
BG_FindItemForPowerup
==============
*/
gitem_t	*BG_FindItemForPowerup( powerup_t pw ) {
	int		i;

	for ( i = 0 ; i < bg_numItems ; i++ ) {
		if ( (bg_itemlist[i].giType == IT_POWERUP || 
					bg_itemlist[i].giType == IT_TEAM ||
					bg_itemlist[i].giType == IT_PERSISTANT_POWERUP) && 
			bg_itemlist[i].giTag == pw ) {
			return &bg_itemlist[i];
		}
	}

	return NULL;
}


/*
==============
BG_FindItemForHoldable
==============
*/
gitem_t	*BG_FindItemForHoldable( holdable_t pw ) {
	int		i;

	for ( i = 0 ; i < bg_numItems ; i++ ) {
		if ( bg_itemlist[i].giType == IT_HOLDABLE && bg_itemlist[i].giTag == pw ) {
			return &bg_itemlist[i];
		}
	}

	Com_Error( ERR_DROP, "HoldableItem not found" );

	return NULL;
}


/*
===============
BG_FindItemForWeapon

===============
*/
gitem_t	*BG_FindItemForWeapon( weapon_t weapon ) {
	gitem_t	*it;
	
	for ( it = bg_itemlist + 1 ; it->classname ; it++) {
		if ( it->giType == IT_WEAPON && it->giTag == weapon ) {
			return it;
		}
	}

	Com_Error( ERR_DROP, "Couldn't find item for weapon %i", weapon);
	return NULL;
}

/*
===============
BG_FindItem

===============
*/
gitem_t	*BG_FindItem( const char *pickupName ) {
	gitem_t	*it;
	
	for ( it = bg_itemlist + 1 ; it->classname ; it++ ) {
		if ( !Q_stricmp( it->pickup_name, pickupName ) )
			return it;
	}

	return NULL;
}

/*
============
BG_PlayerTouchesItem

Items can be picked up without actually touching their physical bounds to make
grabbing them easier
============
*/
qboolean	BG_PlayerTouchesItem( playerState_t *ps, entityState_t *item, int atTime, int gravity ) {
	vec3_t		origin;

	BG_EvaluateTrajectory( &item->pos, atTime, origin, gravity );

	// we are ignoring ducked differences here
	if ( ps->origin[0] - origin[0] > 44
		|| ps->origin[0] - origin[0] < -50
		|| ps->origin[1] - origin[1] > 36
		|| ps->origin[1] - origin[1] < -36
		|| ps->origin[2] - origin[2] > 36
		|| ps->origin[2] - origin[2] < -36 ) {
		return qfalse;
	}

	return qtrue;
}



/*
================
BG_CanItemBeGrabbed

Returns false if the item should not be picked up.
This needs to be the same for client side prediction and server use.
================
*/
qboolean BG_CanItemBeGrabbed( int gametype, int dmflags, const entityState_t *ent, const playerState_t *ps ) {
	gitem_t	*item;
#if defined(MISSIONPACK) && defined(UI)
	int		upperBound;
#endif

	if ( ent->modelindex < 1 || ent->modelindex >= bg_numItems ) {
		Com_Error( ERR_DROP, "BG_CanItemBeGrabbed: index out of range" );
	}

	item = &bg_itemlist[ent->modelindex];

	switch( item->giType ) {
	case IT_WEAPON:
	case IT_BACKPACK:
		if ( dmflags & 16 ) {
			return qfalse;
		}
		if ( ps->stats[STAT_PLAYERCLASS] == CLASS_SPECTATOR ) {
			return qfalse;
		}
		return qtrue;

	case IT_AMMO:
		if ( (dmflags & 16) || (dmflags & 32) ) {
			return qfalse;
		}
		if ( ps->stats[STAT_PLAYERCLASS] == CLASS_SPECTATOR ) {
			return qfalse;
		}
		if ( ps->stats[STAT_PLAYERCLASS] == CLASS_EARTH ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				if ( ps->ammo[WP_MACHINEGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_SHOTGUN:
				if ( ps->ammo[WP_SHOTGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_GRENADE_LAUNCHER:
				if ( ps->ammo[WP_HANDGRENADES] >= 50 ) {
					return qfalse;
				}
				return qtrue;
			case WP_ROCKET_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_LIGHTNING:
				if ( ps->ammo[WP_SHOTGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_RAILGUN:
				if ( ps->ammo[WP_RAILGUN] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_PLASMAGUN:
				if ( ps->ammo[WP_PLASMAGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_BFG:
				if ( ps->ammo[WP_BFG] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			}
		} else if ( ps->stats[STAT_PLAYERCLASS] == CLASS_DOOM ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				if ( ps->ammo[WP_LIGHTNING] >= 400 ) {
					return qfalse;
				}
				return qtrue;
			case WP_SHOTGUN:
				if ( ps->ammo[WP_SHOTGUN] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_GRENADE_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_ROCKET_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_LIGHTNING:
				if ( ps->ammo[WP_LIGHTNING] >= 400 ) {
					return qfalse;
				}
				return qtrue;
			case WP_RAILGUN:
				if ( ps->ammo[WP_LIGHTNING] >= 400 ) {
					return qfalse;
				}
				return qtrue;
			case WP_PLASMAGUN:
				if ( ps->ammo[WP_PLASMAGUN] >= 600 ) {
					return qfalse;
				}
				return qtrue;
			case WP_BFG:
				if ( ps->ammo[WP_BFG] >= 600 ) {
					return qfalse;
				}
				return qtrue;
			}
		} else if ( ps->stats[STAT_PLAYERCLASS] == CLASS_SLIPGATE ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				if ( ps->ammo[WP_MACHINEGUN] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			case WP_SHOTGUN:
				if ( ps->ammo[WP_SHOTGUN] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_GRENADE_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_ROCKET_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_LIGHTNING:
				if ( ps->ammo[WP_LIGHTNING] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			case WP_RAILGUN:
				if ( ps->ammo[WP_PLASMAGUN] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			case WP_PLASMAGUN:
				if ( ps->ammo[WP_PLASMAGUN] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			case WP_BFG:
				if ( ps->ammo[WP_LIGHTNING] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			}
		} else if ( ps->stats[STAT_PLAYERCLASS] == CLASS_STROGG ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				if ( ps->ammo[WP_MACHINEGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_SHOTGUN:
				if ( ps->ammo[WP_SHOTGUN] >= 200 ) {
					return qfalse;
				}
				return qtrue;
			case WP_GRENADE_LAUNCHER:
				if ( ps->ammo[WP_GRENADE_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_ROCKET_LAUNCHER:
				if ( ps->ammo[WP_ROCKET_LAUNCHER] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_LIGHTNING:
				if ( ps->ammo[WP_LIGHTNING] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_RAILGUN:
				if ( ps->ammo[WP_RAILGUN] >= 100 ) {
					return qfalse;
				}
				return qtrue;
			case WP_PLASMAGUN:
				if ( ps->ammo[WP_PLASMAGUN] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			case WP_BFG:
				if ( ps->ammo[WP_BFG] >= 300 ) {
					return qfalse;
				}
				return qtrue;
			}
		} else {
			if ( ps->ammo[ item->giTag ] >= 200 ) {
				return qfalse;
			}
			return qtrue;
		}
		// intentional fallthrough matching retail QVM

	case IT_ARMOR:
		if ( dmflags & 16 ) {
			return qfalse;
		}
		switch ( ps->stats[STAT_PLAYERCLASS] ) {
		default:
		case CLASS_ARENA:
			if ( ps->stats[STAT_ARMOR] >= 200 ) {
				return qfalse;
			}
			return qtrue;

		case CLASS_SLIPGATE:
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_GREEN) && ps->stats[STAT_ARMOR] >= 50 && !strcmp( item->classname, "item_armor_shard" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_YELLOW) && ps->stats[STAT_ARMOR] >= 150 && !strcmp( item->classname, "item_armor_shard" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_RED) && ps->stats[STAT_ARMOR] >= 200 && !strcmp( item->classname, "item_armor_shard" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_RED) && ps->stats[STAT_ARMOR] >= 50 && !strcmp( item->classname, "item_armor_combat" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_YELLOW) && ps->stats[STAT_ARMOR] >= 150 && !strcmp( item->classname, "item_armor_combat" ) ) {
				return qfalse;
			}
			if ( ps->stats[STAT_ARMOR] >= 200 ) {
				return qfalse;
			}
			return qtrue;

		case CLASS_DOOM:
			if ( ps->stats[STAT_ARMOR] >= 200 && !strcmp( item->classname, "item_armor_shard" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_SHARD) && ps->stats[STAT_ARMOR] >= 50 && !strcmp( item->classname, "item_armor_combat" ) ) {
				return qfalse;
			}
			if ( (ps->stats[STAT_ARMORTYPE] & ARMOR_GREEN) && ps->stats[STAT_ARMOR] >= 100 && !strcmp( item->classname, "item_armor_combat" ) ) {
				return qfalse;
			}
			if ( ps->stats[STAT_ARMOR] >= 200 ) {
				return qfalse;
			}
			return qtrue;

		case CLASS_EARTH:
			if ( !strcmp( item->classname, "item_armor_shard" ) && ps->stats[STAT_ARMOR] < 200 ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_combat" ) && ps->stats[STAT_ARMOR] < 200 ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_body" ) && ps->stats[STAT_ARMOR] < 200 ) {
				return qtrue;
			}
			return qfalse;

		case CLASS_STROGG:
			if ( !strcmp( item->classname, "item_armor_shard" ) ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_combat" ) && (ps->stats[STAT_ARMORTYPE] & ARMOR_YELLOW) && ps->stats[STAT_ARMOR] < 100 ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_combat" ) && (ps->stats[STAT_ARMORTYPE] & ARMOR_RED) && ps->stats[STAT_ARMOR] < 200 ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_combat" ) && (ps->stats[STAT_ARMORTYPE] & ARMOR_GREEN) ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_combat" ) && ps->stats[STAT_ARMOR] < 100 ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_body" ) && (ps->stats[STAT_ARMORTYPE] & ARMOR_GREEN) ) {
				return qtrue;
			}
			if ( !strcmp( item->classname, "item_armor_body" ) && ps->stats[STAT_ARMOR] < 200 ) {
				return qtrue;
			}
			return qfalse;
		}

	case IT_HEALTH:
		if ( dmflags & 16 ) {
			return qfalse;
		}
		if ( item->quantity == 5 || item->quantity == 100 ) {
			if ( ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH] * 2 ) {
				return qfalse;
			}
			return qtrue;
		}

		if ( ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH] ) {
			if ( ps->powerups[PW_BURNING] ) {
				return qtrue;
			}
			if ( ps->powerups[PW_AUTODOC] ) {
				if ( ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH] * 2 ) {
					return qfalse;
				}
				return qtrue;
			}
			return qfalse;
		}
		return qtrue;

	case IT_POWERUP:
		if ( dmflags & 16 ) {
			return qfalse;
		}
		return qtrue;

	case IT_PERSISTANT_POWERUP:
		if ( ps->powerups[PW_DISRUPTOR] || ps->powerups[PW_AMPLIFIER] || ps->powerups[PW_TIMEACCEL] || ps->powerups[PW_AUTODOC] ) {
			return qfalse;
		}
		return qtrue;

	case IT_TEAM:
		if ( gametype == GT_1FCTF ) {
			if ( item->giTag == PW_NEUTRALFLAG ) {
				return qtrue;
			}
			if ( ps->persistant[PERS_TEAM] == TEAM_RED ) {
				if ( item->giTag == PW_BLUEFLAG && ps->powerups[PW_NEUTRALFLAG] ) {
					return qtrue;
				}
			} else if ( ps->persistant[PERS_TEAM] == TEAM_BLUE ) {
				if ( item->giTag == PW_REDFLAG && ps->powerups[PW_NEUTRALFLAG] ) {
					return qtrue;
				}
			}
		}
		if ( gametype == GT_CTF ) {
			if ( ps->persistant[PERS_TEAM] == TEAM_RED ) {
				if ( item->giTag == PW_BLUEFLAG ||
					(item->giTag == PW_REDFLAG && ent->modelindex2) ||
					(item->giTag == PW_REDFLAG && ps->powerups[PW_BLUEFLAG]) )
					return qtrue;
			} else if ( ps->persistant[PERS_TEAM] == TEAM_BLUE ) {
				if ( item->giTag == PW_REDFLAG ||
					(item->giTag == PW_BLUEFLAG && ent->modelindex2) ||
					(item->giTag == PW_BLUEFLAG && ps->powerups[PW_REDFLAG]) )
					return qtrue;
			}
		}
#if defined(MISSIONPACK) && defined(UI)
		if ( gametype == GT_HARVESTER ) {
			return qtrue;
		}
#endif
		return qfalse;

	case IT_HOLDABLE:
		if ( dmflags & 16 ) {
			return qfalse;
		}
		if ( ps->stats[STAT_HOLDABLE_ITEM] ) {
			return qfalse;
		}
		if ( ps->powerups[PW_VENGEANCE] && item->giTag == HI_KAMIKAZE ) {
			return qfalse;
		}
		return qtrue;

	case IT_BAD:
		Com_Error( ERR_DROP, "BG_CanItemBeGrabbed: IT_BAD" );
	default:
#ifndef Q3_VM
#ifndef NDEBUG
		Com_Printf("BG_CanItemBeGrabbed: unknown enum %d\n", item->giType );
#endif
#endif
		break;
	}

	return qfalse;
}

//======================================================================

/*
================
BG_EvaluateTrajectory

================
*/
void BG_EvaluateTrajectory( const trajectory_t *tr, int atTime, vec3_t result, int gravity ) {
	float		deltaTime;
	float		phase;

	switch( tr->trType ) {
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorCopy( tr->trBase, result );
		break;
	case TR_LINEAR:
		deltaTime = ( atTime - tr->trTime ) * 0.001;	// milliseconds to seconds
		VectorMA( tr->trBase, deltaTime, tr->trDelta, result );
		break;
	case TR_SINE:
		deltaTime = ( atTime - tr->trTime ) / (float) tr->trDuration;
		phase = sin( deltaTime * M_PI * 2 );
		VectorMA( tr->trBase, phase, tr->trDelta, result );
		break;
	case TR_LINEAR_STOP:
		if ( atTime > tr->trTime + tr->trDuration ) {
			atTime = tr->trTime + tr->trDuration;
		}
		deltaTime = ( atTime - tr->trTime ) * 0.001;	// milliseconds to seconds
		if ( deltaTime < 0 ) {
			deltaTime = 0;
		}
		VectorMA( tr->trBase, deltaTime, tr->trDelta, result );
		break;
	case TR_GRAVITY:
		deltaTime = ( atTime - tr->trTime ) * 0.001;	// milliseconds to seconds
		VectorMA( tr->trBase, deltaTime, tr->trDelta, result );
		result[2] -= 0.5 * gravity * deltaTime * deltaTime;
		break;
	default:
		Com_Error( ERR_DROP, "BG_EvaluateTrajectory: unknown trType: %i", tr->trTime );
		break;
	}
}

/*
================
BG_EvaluateTrajectoryDelta

For determining velocity at a given time
================
*/
void BG_EvaluateTrajectoryDelta( const trajectory_t *tr, int atTime, vec3_t result, int gravity ) {
	float	deltaTime;
	float	phase;

	switch( tr->trType ) {
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorClear( result );
		break;
	case TR_LINEAR:
		VectorCopy( tr->trDelta, result );
		break;
	case TR_SINE:
		deltaTime = ( atTime - tr->trTime ) / (float) tr->trDuration;
		phase = cos( deltaTime * M_PI * 2 );	// derivative of sin = cos
		phase *= 0.5;
		VectorScale( tr->trDelta, phase, result );
		break;
	case TR_LINEAR_STOP:
		if ( atTime > tr->trTime + tr->trDuration ) {
			VectorClear( result );
			return;
		}
		VectorCopy( tr->trDelta, result );
		break;
	case TR_GRAVITY:
		deltaTime = ( atTime - tr->trTime ) * 0.001;	// milliseconds to seconds
		VectorCopy( tr->trDelta, result );
		result[2] -= gravity * deltaTime;
		break;
	default:
		Com_Error( ERR_DROP, "BG_EvaluateTrajectoryDelta: unknown trType: %i", tr->trTime );
		break;
	}
}

char *eventnames[] = {
	"EV_NONE",

	"EV_FOOTSTEP",
	"EV_FOOTSTEP_METAL",
	"EV_FOOTSPLASH",
	"EV_FOOTWADE",
	"EV_SWIM",

	"EV_STEP_4",
	"EV_STEP_8",
	"EV_STEP_12",
	"EV_STEP_16",

	"EV_FALL_SHORT",
	"EV_FALL_MEDIUM",
	"EV_FALL_FAR",

	"EV_JUMP_PAD",			// boing sound at origin", jump sound on player

	"EV_JUMP",
	"EV_WATER_TOUCH",	// foot touches
	"EV_WATER_LEAVE",	// foot leaves
	"EV_WATER_UNDER",	// head touches
	"EV_WATER_CLEAR",	// head leaves

	"EV_ITEM_PICKUP",			// normal item pickups are predictable
	"EV_GLOBAL_ITEM_PICKUP",	// powerup / team sounds are broadcast to everyone

	"EV_NOAMMO",
	"EV_CHANGE_WEAPON",
	"EV_FIRE_WEAPON",

	"EV_USE_ITEM0",
	"EV_USE_ITEM1",
	"EV_USE_ITEM2",
	"EV_USE_ITEM3",
	"EV_USE_ITEM4",
	"EV_USE_ITEM5",
	"EV_USE_ITEM6",
	"EV_USE_ITEM7",
	"EV_USE_ITEM8",
	"EV_USE_ITEM9",
	"EV_USE_ITEM10",
	"EV_USE_ITEM11",
	"EV_USE_ITEM12",
	"EV_USE_ITEM13",
	"EV_USE_ITEM14",
	"EV_USE_ITEM15",

	"EV_ITEM_RESPAWN",
	"EV_ITEM_POP",
	"EV_PLAYER_TELEPORT_IN",
	"EV_PLAYER_TELEPORT_OUT",

	"EV_GRENADE_BOUNCE",		// eventParm will be the soundindex

	"EV_GENERAL_SOUND",
	"EV_GLOBAL_SOUND",		// no attenuation
	"EV_GLOBAL_TEAM_SOUND",

	"EV_BULLET_HIT_FLESH",
	"EV_BULLET_HIT_WALL",

	"EV_MISSILE_HIT",
	"EV_MISSILE_MISS",
	"EV_MISSILE_MISS_METAL",
	"EV_RAILTRAIL",
	"EV_SHOTGUN",
	"EV_BULLET",				// otherEntity is the shooter

	"EV_PAIN",
	"EV_DEATH1",
	"EV_DEATH2",
	"EV_DEATH3",
	"EV_GURP",
	"EV_DROWN",
	"EV_OBITUARY",

	"EV_POWERUP_QUAD",
	"EV_POWERUP_BATTLESUIT",
	"EV_POWERUP_REGEN",
	"EV_POWERUP_BERSERKER",

	"EV_GIB_PLAYER",			// gib a previously living player
	"EV_SCOREPLUM",			// score plum

//#ifdef MISSIONPACK
	"EV_PROXIMITY_MINE_STICK",
	"EV_PROXIMITY_MINE_TRIGGER",
	"EV_KAMIKAZE",			// kamikaze explodes
	"EV_OBELISKEXPLODE",		// obelisk explodes
	"EV_INVUL_IMPACT",		// invulnerability sphere impact
	"EV_JUICED",				// invulnerability juiced effect
	"EV_LIGHTNINGBOLT",		// lightning bolt bounced of invulnerability sphere
//#endif

	"EV_DEBUG_LINE",
	"EV_STOPLOOPINGSOUND",
	"EV_TAUNT"

};

/*
===============
BG_AddPredictableEventToPlayerstate

Handles the sequence numbers
===============
*/

void	trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );

void BG_AddPredictableEventToPlayerstate( int newEvent, int eventParm, playerState_t *ps ) {

#ifdef _DEBUG
	{
		char buf[256];
		trap_Cvar_VariableStringBuffer("showevents", buf, sizeof(buf));
		if ( atof(buf) != 0 ) {
#ifdef QAGAME
			Com_Printf(" game event svt %5d -> %5d: num = %20s parm %d\n", ps->pmove_framecount/*ps->commandTime*/, ps->eventSequence, eventnames[newEvent], eventParm);
#else
			Com_Printf("Cgame event svt %5d -> %5d: num = %20s parm %d\n", ps->pmove_framecount/*ps->commandTime*/, ps->eventSequence, eventnames[newEvent], eventParm);
#endif
		}
	}
#endif
	ps->events[ps->eventSequence & (MAX_PS_EVENTS-1)] = newEvent;
	ps->eventParms[ps->eventSequence & (MAX_PS_EVENTS-1)] = eventParm;
	ps->eventSequence++;
}

/*
===============
BG_AddBGEvent
===============
*/
void BG_AddBGEvent( int newEvent, playerState_t *ps ) {
	bg_events[ps->clientNum].processed = 0;
	bg_events[ps->clientNum].event = newEvent;
}

/*
========================
BG_TouchJumpPad
========================
*/
void BG_TouchJumpPad( playerState_t *ps, entityState_t *jumppad ) {
	vec3_t	angles;
	float p;
	int effectNum;

	// spectators don't use jump pads
	if ( ps->pm_type != PM_NORMAL ) {
		return;
	}

	// flying characters don't hit bounce pads
	if ( ps->powerups[PW_FLIGHT] ) {
		return;
	}

	// if we didn't hit this same jumppad the previous frame
	// then don't play the event sound again if we are in a fat trigger
	if ( ps->jumppad_ent != jumppad->number ) {

		vectoangles( jumppad->origin2, angles);
		p = fabs( AngleNormalize180( angles[PITCH] ) );
		if( p < 45 ) {
			effectNum = 0;
		} else {
			effectNum = 1;
		}
		ps->pm_flags |= PMF_JUMPPAD;
		BG_AddPredictableEventToPlayerstate( EV_JUMP_PAD, effectNum, ps );
	}
	// remember hitting this jumppad this frame
	ps->jumppad_ent = jumppad->number;
	ps->jumppad_frame = ps->pmove_framecount;
	// give the player the velocity from the jumppad
	VectorCopy( jumppad->origin2, ps->velocity );
}

/*
========================
BG_PlayerStateToEntityState

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
void BG_PlayerStateToEntityState( playerState_t *ps, entityState_t *s, qboolean snap ) {
	int		i;

	if ( ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPECTATOR ) {
		s->eType = ET_INVISIBLE;
	} else if ( ps->stats[STAT_HEALTH] <= GIB_HEALTH ) {
		s->eType = ET_INVISIBLE;
	} else {
		s->eType = ET_PLAYER;
	}

	s->number = ps->clientNum;

	s->pos.trType = TR_INTERPOLATE;
	VectorCopy( ps->origin, s->pos.trBase );
	if ( snap ) {
		SnapVector( s->pos.trBase );
	}
	// set the trDelta for flag direction
	VectorCopy( ps->velocity, s->pos.trDelta );

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy( ps->viewangles, s->apos.trBase );
	if ( snap ) {
		SnapVector( s->apos.trBase );
	}

	s->angles2[YAW] = ps->movementDir;
	s->legsAnim = ps->legsAnim;
	s->torsoAnim = ps->torsoAnim;
	s->clientNum = ps->clientNum;		// ET_PLAYER looks here instead of at number
										// so corpses can also reference the proper config
	s->eFlags = ps->eFlags;
	if ( ps->stats[STAT_HEALTH] <= 0 ) {
		s->eFlags |= EF_DEAD;
	} else {
		s->eFlags &= ~EF_DEAD;
	}

	if ( ps->externalEvent ) {
		s->event = ps->externalEvent;
		s->eventParm = ps->externalEventParm;
	} else if ( ps->entityEventSequence < ps->eventSequence ) {
		int		seq;

		if ( ps->entityEventSequence < ps->eventSequence - MAX_PS_EVENTS) {
			ps->entityEventSequence = ps->eventSequence - MAX_PS_EVENTS;
		}
		seq = ps->entityEventSequence & (MAX_PS_EVENTS-1);
		s->event = ps->events[ seq ] | ( ( ps->entityEventSequence & 3 ) << 8 );
		s->eventParm = ps->eventParms[ seq ];
		ps->entityEventSequence++;
	}

	s->weapon = ps->weapon;
	s->groundEntityNum = ps->groundEntityNum;

	s->powerups = 0;
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
		if ( ps->powerups[ i ] ) {
			s->powerups |= 1 << i;
		}
	}

	s->time = ps->stats[STAT_TIME];
	s->time2 = ps->stats[STAT_TIME2];
	s->otherEntityNum = ps->weaponstate;
	s->loopSound = ps->loopSound;
	s->generic1 = ps->generic1;
}

/*
========================
BG_PlayerStateToEntityStateExtraPolate

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
void BG_PlayerStateToEntityStateExtraPolate( playerState_t *ps, entityState_t *s, int time, qboolean snap ) {
	int		i;

	if ( ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPECTATOR ) {
		s->eType = ET_INVISIBLE;
	} else if ( ps->stats[STAT_HEALTH] <= GIB_HEALTH ) {
		s->eType = ET_INVISIBLE;
	} else {
		s->eType = ET_PLAYER;
	}

	s->number = ps->clientNum;

	s->pos.trType = TR_LINEAR_STOP;
	VectorCopy( ps->origin, s->pos.trBase );
	if ( snap ) {
		SnapVector( s->pos.trBase );
	}
	// set the trDelta for flag direction and linear prediction
	VectorCopy( ps->velocity, s->pos.trDelta );
	// set the time for linear prediction
	s->pos.trTime = time;
	// set maximum extra polation time
	s->pos.trDuration = 50; // 1000 / sv_fps (default = 20)

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy( ps->viewangles, s->apos.trBase );
	if ( snap ) {
		SnapVector( s->apos.trBase );
	}

	s->angles2[YAW] = ps->movementDir;
	s->legsAnim = ps->legsAnim;
	s->torsoAnim = ps->torsoAnim;
	s->clientNum = ps->clientNum;		// ET_PLAYER looks here instead of at number
										// so corpses can also reference the proper config
	s->eFlags = ps->eFlags;
	if ( ps->stats[STAT_HEALTH] <= 0 ) {
		s->eFlags |= EF_DEAD;
	} else {
		s->eFlags &= ~EF_DEAD;
	}

	if ( ps->externalEvent ) {
		s->event = ps->externalEvent;
		s->eventParm = ps->externalEventParm;
	} else if ( ps->entityEventSequence < ps->eventSequence ) {
		int		seq;

		if ( ps->entityEventSequence < ps->eventSequence - MAX_PS_EVENTS) {
			ps->entityEventSequence = ps->eventSequence - MAX_PS_EVENTS;
		}
		seq = ps->entityEventSequence & (MAX_PS_EVENTS-1);
		s->event = ps->events[ seq ] | ( ( ps->entityEventSequence & 3 ) << 8 );
		s->eventParm = ps->eventParms[ seq ];
		ps->entityEventSequence++;
	}

	s->weapon = ps->weapon;
	s->groundEntityNum = ps->groundEntityNum;

	s->powerups = 0;
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
		if ( ps->powerups[ i ] ) {
			s->powerups |= 1 << i;
		}
	}

	s->time = ps->stats[STAT_TIME];
	s->time2 = ps->stats[STAT_TIME2];
	s->otherEntityNum = ps->weaponstate;
	s->loopSound = ps->loopSound;
	s->generic1 = ps->generic1;
}

/*
========================
BG_CalcNormal
========================
*/
void BG_CalcNormal( vec3_t a, vec3_t b, vec3_t c, vec3_t out ) {
	vec3_t	v1, v2;

	VectorSubtract( a, b, v1 );
	VectorNormalize( v1 );
	VectorSubtract( a, c, v2 );
	VectorNormalize( v2 );
	CrossProduct( v1, v2, out );
	VectorNormalize( out );
}

/*
========================
BG_ProjectPointOnLine
========================
*/
void BG_ProjectPointOnLine( vec3_t p, vec3_t a, vec3_t b, vec3_t out ) {
	vec3_t	v1, v2;

	VectorSubtract( p, a, v1 );
	VectorSubtract( b, a, v2 );
	VectorNormalize( v2 );
	VectorMA( a, DotProduct( v1, v2 ), v2, out );
}

/*
========================
BG_Distance
========================
*/
float BG_Distance( vec3_t a, vec3_t b ) {
	vec3_t	v;

	VectorSubtract( b, a, v );
	return VectorLength( v );
}
