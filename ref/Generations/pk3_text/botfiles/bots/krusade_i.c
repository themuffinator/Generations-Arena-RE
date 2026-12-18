//===========================================================================
//
// Name:			krusade_i.c
// Function:		
// Programmer:		Phoenix
// Last update:		2004-04-30
// Tab Size:		4 (real tabs)
//===========================================================================

#include "inv.h"

//initial health/armor states
#define FS_HEALTH				1
#define FS_ARMOR				2

//initial weapon weights
#define W_SHOTGUN				65
#define W_MACHINEGUN			65
#define W_GRENADELAUNCHER		100
#define W_ROCKETLAUNCHER		100
#define W_RAILGUN				150
#define W_BFG10K				75
#define W_LIGHTNING			65
#define W_PLASMAGUN			50

//the bot has the weapons, so the weights change a little bit
#define GWW_SHOTGUN			30
#define GWW_MACHINEGUN			25
#define GWW_GRENADELAUNCHER		40
#define GWW_ROCKETLAUNCHER		40
#define GWW_RAILGUN			15
#define GWW_BFG10K			35
#define GWW_LIGHTNING			35
#define GWW_PLASMAGUN			40

//initial powerup weights
#define W_TELEPORTER			40
#define W_MEDKIT				40
#define W_QUAD					75
#define W_ENVIRO				200
#define W_HASTE					400
#define W_INVISIBILITY			100
#define W_REGEN					50
#define W_FLIGHT				40

//flag weight
#define FLAG_WEIGHT				50

//
#include "fw_items.c"

