//===========================================================================
//
// Name:			swine_i.c
// Function:		
// Programmer:		Phoenix
// Last update:		2004-04-03
// Tab Size:		4 (real tabs)
//===========================================================================

#include "inv.h"

//initial health/armor states
#define FS_HEALTH			1
#define FS_ARMOR			1

//initial weapon weights
#define W_SHOTGUN				100
#define W_MACHINEGUN			40
#define W_GRENADELAUNCHER		70
#define W_ROCKETLAUNCHER		70
#define W_RAILGUN				50
#define W_BFG10K				200
#define W_LIGHTNING				100
#define W_PLASMAGUN				60

//the bot has the weapons, so the weights change a little bit
#define GWW_SHOTGUN				55
#define GWW_MACHINEGUN			50
#define GWW_GRENADELAUNCHER		30
#define GWW_ROCKETLAUNCHER		30
#define GWW_RAILGUN				25
#define GWW_BFG10K				65
#define GWW_LIGHTNING			55
#define GWW_PLASMAGUN			35

//initial powerup weights
#define W_TELEPORTER			40
#define W_MEDKIT				40
#define W_QUAD					100
#define W_ENVIRO				35
#define W_HASTE					50
#define W_INVISIBILITY			40
#define W_REGEN					40
#define W_FLIGHT				40

//flag weight
#define FLAG_WEIGHT				50

//
#include "fw_items.c"

