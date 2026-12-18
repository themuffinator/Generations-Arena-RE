//===========================================================================
//
// Name:			deathknight_i.c
// Function:		
// Programmer:		Phoenix
// Last update:		2004-04-04
// Tab Size:		4 (real tabs)
//===========================================================================

#include "inv.h"

//initial health/armor states
#define FS_HEALTH			1
#define FS_ARMOR			3

//initial weapon weights
#define W_SHOTGUN				30
#define W_MACHINEGUN			20
#define W_GRENADELAUNCHER		40
#define W_ROCKETLAUNCHER		100
#define W_RAILGUN				75
#define W_BFG10K				200
#define W_LIGHTNING			200
#define W_PLASMAGUN			75

//the bot has the weapons, so the weights change a little bit
#define GWW_SHOTGUN			20
#define GWW_MACHINEGUN			35
#define GWW_GRENADELAUNCHER		30
#define GWW_ROCKETLAUNCHER		60
#define GWW_RAILGUN			75
#define GWW_BFG10K			100
#define GWW_LIGHTNING			100
#define GWW_PLASMAGUN			75

//initial powerup weights
#define W_TELEPORTER			65
#define W_MEDKIT				15
#define W_QUAD				150
#define W_ENVIRO				75
#define W_HASTE				55
#define W_INVISIBILITY			90
#define W_REGEN				35
#define W_FLIGHT				10

//flag weight
#define FLAG_WEIGHT				50

//
#include "fw_items.c"

