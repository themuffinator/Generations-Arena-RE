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
// cg_weapons.c -- events and effects dealing with weapons
#include "cg_local.h"

static vec3_t	forward, right, up;
static vec3_t	muzzle;

static int earthWeaponOrder[10] = {
	WP_GAUNTLET,
	WP_PISTOL,
	WP_MACHINEGUN,
	WP_ROCKET_LAUNCHER,
	WP_SHOTGUN,
	WP_BFG,
	WP_RAILGUN,
	WP_PLASMAGUN,
	WP_HANDGRENADES,
	WP_GRAPPLING_HOOK
};

static int doomWeaponOrder[10] = {
	WP_GAUNTLET,
	WP_MACHINEGUN,
	WP_PISTOL,
	WP_BOOMSTICK,
	WP_SHOTGUN,
	WP_LIGHTNING,
	WP_ROCKET_LAUNCHER,
	WP_PLASMAGUN,
	WP_BFG,
	WP_GRAPPLING_HOOK
};

static int slipWeaponOrder[9] = {
	WP_GAUNTLET,
	WP_BOOMSTICK,
	WP_SHOTGUN,
	WP_MACHINEGUN,
	WP_PLASMAGUN,
	WP_GRENADE_LAUNCHER,
	WP_ROCKET_LAUNCHER,
	WP_LIGHTNING,
	WP_GRAPPLING_HOOK
};

static int stroggWeaponOrder[12] = {
	WP_PISTOL,
	WP_BOOMSTICK,
	WP_SHOTGUN,
	WP_MACHINEGUN,
	WP_LIGHTNING,
	WP_GRENADE_LAUNCHER,
	WP_ROCKET_LAUNCHER,
	WP_PLASMAGUN,
	WP_RAILGUN,
	WP_BFG,
	WP_HANDGRENADES,
	WP_GRAPPLING_HOOK
};

static int arenaHasBarrel[WP_NUM_WEAPONS] = {
	0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0
};

static int earthHasBarrel[WP_NUM_WEAPONS] = {
	0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0
};

static int doomHasBarrel[WP_NUM_WEAPONS] = {
	0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0
};

static int slipHasBarrel[WP_NUM_WEAPONS] = {
	0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0
};

static int stroggHasBarrel[WP_NUM_WEAPONS] = {
	0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0
};

/*
==========================
CG_CalcMuzzlePoint2
==========================
*/
static void CG_CalcMuzzlePoint2( centity_t *ent, vec3_t forwardIn, vec3_t rightIn, vec3_t upIn, float upOffset, float rightOffset, vec3_t muzzlePoint ) {
	trace_t		tr;
	vec3_t		end;
	int			anim;
	clientInfo_t	*ci;
	int			entityNum;

	ci = &cgs.clientinfo[ ent->currentState.clientNum ];

	if ( ent->currentState.number == cg.snap->ps.clientNum ) {
		VectorCopy( cg.snap->ps.origin, muzzlePoint );
		anim = cg.snap->ps.legsAnim & ~ANIM_TOGGLEBIT;
		entityNum = cg.snap->ps.clientNum;
	} else {
		VectorCopy( ent->currentState.pos.trBase, muzzlePoint );
		anim = ent->currentState.legsAnim & ~ANIM_TOGGLEBIT;
		entityNum = ent->currentState.number;
	}

	if ( ci->playerClass == CLASS_STROGG || ci->playerClass == CLASS_SLIPGATE ) {
		if ( anim == LEGS_WALKCR || anim == LEGS_IDLECR ) {
			muzzlePoint[2] += 8;
		} else {
			muzzlePoint[2] += 22;
		}
	} else {
		if ( anim == LEGS_WALKCR || anim == LEGS_IDLECR ) {
			muzzlePoint[2] += 12;
		} else {
			muzzlePoint[2] += 26;
		}
	}

	VectorMA( muzzlePoint, 2, forward, muzzlePoint );
	VectorMA( muzzlePoint, upOffset, up, muzzlePoint );
	VectorMA( muzzlePoint, rightOffset, right, muzzlePoint );

	VectorMA( muzzlePoint, 12, forward, end );
	CG_Trace( &tr, muzzlePoint, vec3_origin, vec3_origin, end, entityNum, MASK_SOLID );
	VectorMA( tr.endpos, -2, forward, muzzlePoint );

	SnapVector( muzzlePoint );
}

/*
==========================
CG_MachineGunEjectBrass
==========================
*/
static void CG_MachineGunEjectBrass( centity_t *cent ) {
	localEntity_t	*le;
	refEntity_t		*re;
	vec3_t			velocity, xvelocity;
	vec3_t			offset, xoffset;
	float			waterScale = 1.0f;
	vec3_t			v[3];

	if ( cg_brassTime.integer <= 0 ) {
		return;
	}

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	velocity[0] = 0;
	velocity[1] = -50 + 40 * crandom();
	velocity[2] = 100 + 50 * crandom();

	le->leType = LE_FRAGMENT;
	le->startTime = cg.time;
	le->endTime = le->startTime + cg_brassTime.integer + ( cg_brassTime.integer / 4 ) * random();

	le->pos.trType = TR_GRAVITY;
	le->pos.trTime = cg.time - (rand()&15);

	AnglesToAxis( cent->lerpAngles, v );

	offset[0] = 8;
	offset[1] = -4;
	offset[2] = 24;

	xoffset[0] = offset[0] * v[0][0] + offset[1] * v[1][0] + offset[2] * v[2][0];
	xoffset[1] = offset[0] * v[0][1] + offset[1] * v[1][1] + offset[2] * v[2][1];
	xoffset[2] = offset[0] * v[0][2] + offset[1] * v[1][2] + offset[2] * v[2][2];
	VectorAdd( cent->lerpOrigin, xoffset, re->origin );

	VectorCopy( re->origin, le->pos.trBase );

	if ( CG_PointContents( re->origin, -1 ) & CONTENTS_WATER ) {
		waterScale = 0.10f;
	}

	xvelocity[0] = velocity[0] * v[0][0] + velocity[1] * v[1][0] + velocity[2] * v[2][0];
	xvelocity[1] = velocity[0] * v[0][1] + velocity[1] * v[1][1] + velocity[2] * v[2][1];
	xvelocity[2] = velocity[0] * v[0][2] + velocity[1] * v[1][2] + velocity[2] * v[2][2];
	VectorScale( xvelocity, waterScale, le->pos.trDelta );

	AxisCopy( axisDefault, re->axis );
	re->hModel = cgs.media.machinegunBrassModel;

	le->bounceFactor = 0.4 * waterScale;

	le->angles.trType = TR_LINEAR;
	le->angles.trTime = cg.time;
	le->angles.trBase[0] = rand()&31;
	le->angles.trBase[1] = rand()&31;
	le->angles.trBase[2] = rand()&31;
	le->angles.trDelta[0] = 2;
	le->angles.trDelta[1] = 1;
	le->angles.trDelta[2] = 0;

	le->leFlags = LEF_TUMBLE;
	le->leBounceSoundType = LEBS_BRASS;
	le->leMarkType = LEMT_NONE;
}

/*
==========================
CG_ShotgunEjectBrass
==========================
*/
static void CG_ShotgunEjectBrass( centity_t *cent ) {
	localEntity_t	*le;
	refEntity_t		*re;
	vec3_t			velocity, xvelocity;
	vec3_t			offset, xoffset;
	vec3_t			v[3];
	int				i;

	if ( cg_brassTime.integer <= 0 ) {
		return;
	}

	for ( i = 0; i < 2; i++ ) {
		float	waterScale = 1.0f;

		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		velocity[0] = 60 + 60 * crandom();
		if ( i == 0 ) {
			velocity[1] = 40 + 10 * crandom();
		} else {
			velocity[1] = -40 + 10 * crandom();
		}
		velocity[2] = 100 + 50 * crandom();

		le->leType = LE_FRAGMENT;
		le->startTime = cg.time;
		le->endTime = le->startTime + cg_brassTime.integer*3 + cg_brassTime.integer * random();

		le->pos.trType = TR_GRAVITY;
		le->pos.trTime = cg.time;

		AnglesToAxis( cent->lerpAngles, v );

		offset[0] = 8;
		offset[1] = 0;
		offset[2] = 24;

		xoffset[0] = offset[0] * v[0][0] + offset[1] * v[1][0] + offset[2] * v[2][0];
		xoffset[1] = offset[0] * v[0][1] + offset[1] * v[1][1] + offset[2] * v[2][1];
		xoffset[2] = offset[0] * v[0][2] + offset[1] * v[1][2] + offset[2] * v[2][2];
		VectorAdd( cent->lerpOrigin, xoffset, re->origin );
		VectorCopy( re->origin, le->pos.trBase );
		if ( CG_PointContents( re->origin, -1 ) & CONTENTS_WATER ) {
			waterScale = 0.10f;
		}

		xvelocity[0] = velocity[0] * v[0][0] + velocity[1] * v[1][0] + velocity[2] * v[2][0];
		xvelocity[1] = velocity[0] * v[0][1] + velocity[1] * v[1][1] + velocity[2] * v[2][1];
		xvelocity[2] = velocity[0] * v[0][2] + velocity[1] * v[1][2] + velocity[2] * v[2][2];
		VectorScale( xvelocity, waterScale, le->pos.trDelta );

		AxisCopy( axisDefault, re->axis );
		re->hModel = cgs.media.shotgunBrassModel;
		le->bounceFactor = 0.3f;

		le->angles.trType = TR_LINEAR;
		le->angles.trTime = cg.time;
		le->angles.trBase[0] = rand()&31;
		le->angles.trBase[1] = rand()&31;
		le->angles.trBase[2] = rand()&31;
		le->angles.trDelta[0] = 1;
		le->angles.trDelta[1] = 0.5;
		le->angles.trDelta[2] = 0;

		le->leFlags = LEF_TUMBLE;
		le->leBounceSoundType = LEBS_BRASS;
		le->leMarkType = LEMT_NONE;
	}
}

/*
==========================
CG_FlameSmoke
==========================
*/
static void CG_FlameSmoke( centity_t *cent, vec3_t origin, vec3_t dir ) {
	vec3_t			vel;
	localEntity_t	*smoke;

	if ( cent->trailTime > cg.time ) {
		return;
	}
	cent->trailTime += 50;
	if ( cent->trailTime < cg.time ) {
		cent->trailTime = cg.time;
	}

	VectorScale( dir, 100, vel );

	smoke = CG_SmokePuff( origin, vel,
		20,
		1, 1, 1, 1,
		500,
		cg.time,
		0,
		0,
		cgs.media.hastePuffShader );
}

/*
==========================
CG_SlipRocketSparkTrail
==========================
*/
static void CG_SlipRocketSparkTrail( vec3_t origin, vec3_t dir, trType_t trType ) {
	localEntity_t	*le;

	le = CG_AllocLocalEntity();
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * ( 200 + random() * 400 );
	le->pos.trDelta[1] = dir[1] * ( 200 + random() * 400 );
	le->pos.trDelta[2] = dir[2] * ( 200 + random() * 400 );

	le->pos.trType = trType;
	le->pos.trTime = cg.time;
	le->leType = LE_LINE_TRAIL;
	le->startTime = cg.time;
	if ( trType == TR_LINEAR ) {
		le->endTime = cg.time + random() * 500;
	} else {
		le->endTime = cg.time + random() * 5000;
	}
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );
	le->radius = 3;
	le->leFlags = cgs.media.tracerShader;
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_RocketSpark
==========================
*/
void CG_RocketSpark( vec3_t origin, vec3_t dir, int type ) {
	localEntity_t	*le;

	le = CG_AllocLocalEntity();
	VectorCopy( origin, le->pos.trBase );

	if ( type ) {
		vec3_t	vel;

		le->endTime = cg.time + random() * 600;
		le->startTime = cg.time;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );
		vel[1] = vel[0] = 0;
		vel[2] = -( le->lifeRate * 1000 ) - random() * 200;

		le->pos.trDelta[0] = dir[0] * ( random() * 50 );
		le->pos.trDelta[1] = dir[1] * ( random() * 50 );
		le->pos.trDelta[2] = dir[2] * ( random() * 50 );

		VectorAdd( le->pos.trDelta, vel, le->pos.trDelta );

		CG_SmokePuff( le->pos.trBase, le->pos.trDelta,
			5,
			1, 1, 1, 0.33f,
			random() * 600,
			cg.time,
			0,
			LEF_PUFF_DONT_SCALE,
			cgs.media.tracerShader );
		le->bounceFactor = 1.0f;
	} else {
		vec3_t	vel;

		vel[1] = vel[0] = 0;
		vel[2] = 75;

		le->pos.trDelta[0] = dir[0] * ( random() * 50 );
		le->pos.trDelta[1] = dir[1] * ( random() * 50 );
		le->pos.trDelta[2] = dir[2] * ( random() * 50 );

		VectorAdd( le->pos.trDelta, vel, le->pos.trDelta );

		CG_SmokePuff( le->pos.trBase, le->pos.trDelta,
			5,
			1, 1, 1, 0.33f,
			random() * 1200,
			cg.time,
			0,
			LEF_PUFF_DONT_SCALE,
			cgs.media.shotgunSmokePuffShader );
	}
}

/*
==========================
CG_MortarSpark
==========================
*/
void CG_MortarSpark( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	vec3_t			vel;

	le = CG_AllocLocalEntity();
	VectorCopy( origin, le->pos.trBase );

	le->endTime = cg.time + 200;
	le->startTime = cg.time;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );
	vel[1] = vel[0] = 0;
	vel[2] = random() * 50;

	le->pos.trDelta[0] = dir[0] * ( random() * 50 );
	le->pos.trDelta[1] = dir[1] * ( random() * 50 );
	le->pos.trDelta[2] = dir[2] * ( random() * 50 );

	VectorAdd( le->pos.trDelta, vel, le->pos.trDelta );

	CG_SmokePuff( le->pos.trBase, le->pos.trDelta,
		5,
		0.7f, 0.7f, 0.7f, 0.33f,
		random() * 200,
		cg.time,
		0,
		LEF_PUFF_DONT_SCALE,
		cgs.media.tracerShader );
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_SlipRocketSmoke
==========================
*/
static void CG_SlipRocketSmoke( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	vec3_t			vel;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * ( random() * 100 );
	le->pos.trDelta[1] = dir[1] * ( random() * 100 );
	le->pos.trDelta[2] = dir[2] * ( random() * 100 );

	vel[1] = vel[0] = 0;
	vel[2] = 75;

	le->pos.trDelta[0] = dir[0] * ( crandom() * 500 );
	le->pos.trDelta[1] = dir[1] * ( crandom() * 500 );
	le->pos.trDelta[2] = dir[2] * ( crandom() * 500 );

	CG_SmokePuff( le->pos.trBase, le->pos.trDelta,
		30,
		1, 1, 1, 0.33f,
		random() * 1200,
		cg.time,
		0,
		LEF_PUFF_DONT_SCALE,
		cgs.media.shotgunSmokePuffShader );
}

/*
==========================
CG_StroggBoom
==========================
*/
static void CG_StroggBoom( vec3_t origin ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_ANIM_FRAGMENT;
	le->startTime = cg.time;
	le->endTime = le->startTime + 2000;

	VectorCopy( origin, re->origin );
	AxisCopy( axisDefault, re->axis );
	re->hModel = cgs.media.stroggBoomModel;
	re->frame = 0;

	le->pos.trType = TR_LINEAR;
	VectorCopy( origin, le->pos.trBase );
	le->pos.trTime = cg.time;

	le->bounceFactor = 0.6f;
}

/*
==========================
CG_BlasterSpark
==========================
*/
void CG_BlasterSpark( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * 12;
	le->pos.trDelta[1] = dir[1] * 12;
	le->pos.trDelta[2] = dir[2] * 12;

	le->pos.trType = TR_LINEAR;
	le->pos.trTime = cg.time;
	le->leType = LE_LINE_TRAIL;
	le->startTime = cg.time;
	le->endTime = cg.time + random() * 500;
	le->lifeRate = 1.0f;
	le->radius = 2;
	le->leFlags = cgs.media.tracerShader;
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_UnusedSpark516
==========================
*/
static void CG_UnusedSpark516( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * ( random() * 300 );
	le->pos.trDelta[1] = dir[1] * ( random() * 300 );
	le->pos.trDelta[2] = dir[2] * ( random() * 300 );

	le->pos.trType = TR_GRAVITY;
	le->pos.trTime = cg.time;
	le->leType = LE_LINE_TRAIL;
	le->startTime = cg.time;
	le->endTime = cg.time + random() * 5000;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );
	le->radius = 5;
	le->leFlags = cgs.media.tracerShader;
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_SlipRocketSpark
==========================
*/
void CG_SlipRocketSpark( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * 12;
	le->pos.trDelta[1] = dir[1] * 12;
	le->pos.trDelta[2] = dir[2] * 12;

	le->pos.trType = TR_LINEAR;
	le->pos.trTime = cg.time;
	le->leType = LE_LINE_TRAIL;
	le->startTime = cg.time;
	le->endTime = cg.time + random() * 750;
	le->lifeRate = 1.0f;
	le->radius = 2;
	le->leFlags = cgs.media.tracerShader;
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_UnusedSpark518
==========================
*/
static void CG_UnusedSpark518( vec3_t origin, vec3_t dir ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;
	VectorCopy( origin, le->pos.trBase );

	le->pos.trDelta[0] = dir[0] * ( random() * 300 );
	le->pos.trDelta[1] = dir[1] * ( random() * 300 );
	le->pos.trDelta[2] = dir[2] * ( random() * 300 );

	le->pos.trType = TR_GRAVITY;
	le->pos.trTime = cg.time;
	le->leType = LE_LINE_TRAIL;
	le->startTime = cg.time;
	le->endTime = cg.time + random() * 1000;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );
	le->radius = 2;
	le->leFlags = cgs.media.tracerShader;
	le->bounceFactor = 1.0f;
}

/*
==========================
CG_RailTrail
==========================
*/
void CG_RailTrail( clientInfo_t *ci, vec3_t start, vec3_t end, entityState_t *es ) {
	localEntity_t	*le;
	refEntity_t		*re;

	// rings
	if ( cg_oldRail.integer == 1 || es->generic1 ) {
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		le->leType = LE_FADE_RGB;
		le->startTime = cg.time;
		le->endTime = cg.time + cg_railTrailTime.value;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );

		re->shaderTime = cg.time / 1000.0f;
		re->reType = RT_RAIL_RINGS;
		re->customShader = cgs.media.railRingsShader;
		re->renderfx = RF_NOSHADOW;

		VectorCopy( start, re->origin );
		VectorCopy( end, re->oldorigin );

		if ( es->generic1 ) {
			if ( cgs.gametype >= GT_TEAM ) {
				le->color[0] = 0;
				le->color[1] = 0.75f;
				le->color[2] = 0;
				le->color[3] = 1.0f;
			} else {
				le->color[0] = 0.75f;
				le->color[1] = 0;
				le->color[2] = 0;
				le->color[3] = 1.0f;
			}
		} else {
			// nudge down a bit so it isn't exactly in center
			re->origin[2] -= 8;
			re->oldorigin[2] -= 8;

			if ( cgs.gametype >= GT_TEAM ) {
				switch ( ci->team ) {
				case TEAM_BLUE:
					le->color[0] = 0;
					le->color[1] = 0;
					le->color[2] = 0.75f;
					le->color[3] = 1.0f;
					break;
				default:
					le->color[0] = 0.75f;
					le->color[1] = 0;
					le->color[2] = 0;
					le->color[3] = 1.0f;
					break;
				}
			} else {
				le->color[0] = ci->color2[0] * 0.75;
				le->color[1] = ci->color2[1] * 0.75;
				le->color[2] = ci->color2[2] * 0.75;
				le->color[3] = 1.0f;
			}
		}

		AxisClear( re->axis );
	}

	// core
	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FADE_RGB;
	le->startTime = cg.time;
	le->endTime = cg.time + cg_railTrailTime.value;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );

	re->shaderTime = cg.time / 1000.0f;
	re->reType = RT_RAIL_CORE;
	re->customShader = cgs.media.railCoreShader;
	re->renderfx = RF_NOSHADOW;

	VectorCopy( start, re->origin );
	VectorCopy( end, re->oldorigin );

	if ( es->generic1 ) {
		le->color[0] = 0.75f;
		le->color[1] = 0.75f;
		le->color[2] = 0.75f;
		le->color[3] = 1.0f;
	} else {
		// nudge down a bit so it isn't exactly in center
		re->origin[2] -= 8;
		re->oldorigin[2] -= 8;

		if ( cgs.gametype >= GT_TEAM ) {
			if ( cg_oldRail.integer == 1 ) {
				le->color[0] = 0.75f;
				le->color[1] = 0.75f;
				le->color[2] = 0.75f;
				le->color[3] = 1.0f;
			} else {
				switch ( ci->team ) {
				case TEAM_BLUE:
					le->color[0] = 0;
					le->color[1] = 0;
					le->color[2] = 0.75f;
					le->color[3] = 1.0f;
					break;
				default:
					le->color[0] = 0.75f;
					le->color[1] = 0;
					le->color[2] = 0;
					le->color[3] = 1.0f;
					break;
				}
			}
		} else {
			le->color[0] = ci->color1[0] * 0.75;
			le->color[1] = ci->color1[1] * 0.75;
			le->color[2] = ci->color1[2] * 0.75;
			le->color[3] = 1.0f;
		}
	}

	AxisClear( re->axis );
}

/*
==========================
CG_RailTrailNew
==========================
*/
void CG_RailTrailNew( clientInfo_t *ci, vec3_t start, vec3_t end, entityState_t *es ) {
	vec3_t axis[36], move, move2, next_move, vec, temp;
	float  len;
	int    i, j, skip;

	localEntity_t *le;
	refEntity_t   *re;

#define RADIUS   4
#define ROTATION 1
#define SPACING  5

	if ( !es->generic1 ) {
		start[2] -= 4;
	}
	VectorCopy( start, move );
	VectorSubtract( end, start, vec );
	len = VectorNormalize( vec );
	PerpendicularVector( temp, vec );
	for ( i = 0 ; i < 36; i++ ) {
		RotatePointAroundVector( axis[i], vec, temp, i * 10 );
	}

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FADE_RGB;
	le->startTime = cg.time;
	le->endTime = cg.time + cg_railTrailTime.value;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );

	re->shaderTime = cg.time / 1000.0f;
	re->reType = RT_RAIL_CORE;
	re->customShader = cgs.media.railCoreShader;

	VectorCopy( start, re->origin );
	VectorCopy( end, re->oldorigin );

	if ( cgs.gametype >= GT_TEAM ) {
		re->shaderRGBA[0] = 255;
		re->shaderRGBA[1] = 255;
		re->shaderRGBA[2] = 255;
		re->shaderRGBA[3] = 255;

		le->color[0] = 0.75f;
		le->color[1] = 0.75f;
		le->color[2] = 0.75f;
		le->color[3] = 1.0f;
	} else {
		re->shaderRGBA[0] = ci->color1[0] * 255;
		re->shaderRGBA[1] = ci->color1[1] * 255;
		re->shaderRGBA[2] = ci->color1[2] * 255;
		re->shaderRGBA[3] = 255;

		le->color[0] = ci->color1[0] * 0.75;
		le->color[1] = ci->color1[1] * 0.75;
		le->color[2] = ci->color1[2] * 0.75;
		le->color[3] = 1.0f;
	}

	AxisClear( re->axis );

	VectorMA( move, 20, vec, move );
	VectorCopy( move, next_move );
	VectorScale( vec, 10, vec );

	if ( cg_oldRail.integer != 0 ) {
		if ( !es->generic1 ) {
			re->origin[2] -= 8;
			re->oldorigin[2] -= 8;
		}
		return;
	}
	skip = -1;

	j = 18;
	for ( i = 0; i < len; i += SPACING ) {
		if ( i != skip ) {
			skip = i + SPACING;
			le = CG_AllocLocalEntity();
			re = &le->refEntity;
			le->leFlags = LEF_PUFF_DONT_SCALE;
			le->leType = LE_MOVE_SCALE_FADE;
			le->startTime = cg.time;
			le->endTime = cg.time + ( i >> 1 ) + 600;
			le->lifeRate = 1.0 / ( le->endTime - le->startTime );

			re->shaderTime = cg.time / 1000.0f;
			re->reType = RT_SPRITE;
			re->radius = 1.1f;
			re->customShader = cgs.media.railRingsShader;

			if ( cgs.gametype >= GT_TEAM ) {
				switch ( ci->team ) {
				case TEAM_BLUE:
					re->shaderRGBA[0] = 0;
					re->shaderRGBA[1] = 0;
					re->shaderRGBA[2] = 255;
					re->shaderRGBA[3] = 255;

					le->color[0] = 0;
					le->color[1] = 0;
					le->color[2] = 0.75f;
					le->color[3] = 1.0f;
					break;
				default:
					re->shaderRGBA[0] = 255;
					re->shaderRGBA[1] = 0;
					re->shaderRGBA[2] = 0;
					re->shaderRGBA[3] = 255;

					le->color[0] = 0.75f;
					le->color[1] = 0;
					le->color[2] = 0;
					le->color[3] = 1.0f;
					break;
				}
			} else {
				re->shaderRGBA[0] = ci->color2[0] * 255;
				re->shaderRGBA[1] = ci->color2[1] * 255;
				re->shaderRGBA[2] = ci->color2[2] * 255;
				re->shaderRGBA[3] = 255;

				le->color[0] = ci->color2[0] * 0.75;
				le->color[1] = ci->color2[1] * 0.75;
				le->color[2] = ci->color2[2] * 0.75;
				le->color[3] = 1.0f;
			}

			le->pos.trType = TR_LINEAR;
			le->pos.trTime = cg.time;

			VectorCopy( move, move2 );
			VectorMA( move2, RADIUS, axis[j], move2 );
			VectorCopy( move2, le->pos.trBase );

			le->pos.trDelta[0] = axis[j][0] * 6;
			le->pos.trDelta[1] = axis[j][1] * 6;
			le->pos.trDelta[2] = axis[j][2] * 6;
		}

		VectorAdd( move, vec, move );

		j = j + ROTATION < 36 ? j + ROTATION : ( j + ROTATION ) % 36;
	}
}

/*
==========================
CG_UnusedRailBurst
==========================
*/
static void CG_UnusedRailBurst( entityState_t *es ) {
	localEntity_t	*le;
	refEntity_t		*re;
	vec3_t			dir;
	vec3_t			end;
	int				i;

	dir[0] = dir[1] = dir[2] = 0;

	for ( i = 0; i < 256; i++ ) {
		dir[0] += Q_crandom( &es->eventParm );
		dir[1] += Q_crandom( &es->eventParm );
		dir[2] += Q_crandom( &es->eventParm );
		VectorNormalize( dir );
		VectorMA( es->pos.trBase, 1000, dir, end );

		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		le->leType = LE_FADE_RGB;
		le->startTime = cg.time;
		le->endTime = cg.time + cg_railTrailTime.value;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );

		re->shaderTime = cg.time / 1000.0f;
		re->reType = RT_RAIL_CORE;
		re->customShader = cgs.media.railCoreShader;
		re->renderfx = RF_NOSHADOW;

		VectorCopy( es->pos.trBase, re->origin );
		VectorCopy( end, re->oldorigin );

		le->color[0] = 0.75f;
		le->color[1] = 0;
		le->color[2] = 0;
		le->color[3] = 1.0f;

		AxisClear( re->axis );
	}
}

/*
==========================
CG_StroggRailTrail
==========================
*/
void CG_StroggRailTrail( clientInfo_t *ci, vec3_t start, vec3_t end, entityState_t *es ) {
	int				j;
	refEntity_t		*re;
	float			segLen;
	float			len;
	int				i;
	vec3_t			vec;
	localEntity_t	*le;
	vec3_t			rightVec;
	vec3_t			upVec;
	float			scale;
	char			buf[16];
	int				overbright;
	int				fullscreen;

	trap_Cvar_VariableStringBuffer( "r_overbrightbits", buf, sizeof( buf ) );
	overbright = atof( buf );
	trap_Cvar_VariableStringBuffer( "r_fullscreen", buf, sizeof( buf ) );
	fullscreen = atof( buf );

	if ( fullscreen > 0 && overbright > 0 ) {
		scale = 0.75f;
	} else {
		scale = 0.9f;
	}

	VectorSubtract( end, start, vec );
	len = VectorNormalize( vec );
	segLen = 64.0f;

	PerpendicularVector( rightVec, vec );
	CrossProduct( vec, rightVec, upVec );

	for ( i = 0; i < len / segLen; i++ ) {
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		le->leType = LE_FLAME_SCALE_FADE;
		le->startTime = cg.time;
		le->endTime = cg.time + 1200;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );

		re->shaderTime = cg.time / 1000.0f;
		re->origin[0] = start[0] + vec[0] * ( i * segLen );
		re->origin[1] = start[1] + vec[1] * ( i * segLen );
		re->origin[2] = start[2] + vec[2] * ( i * segLen );

		re->reType = RT_MODEL;
		re->hModel = cgs.media.railShellModel;
		re->customShader = cgs.media.stroggRailShader;

		for ( j = 0; j < 3; j++ ) {
			re->axis[0][j] = upVec[j];
			re->axis[1][j] = rightVec[j];
			re->axis[2][j] = ( vec[j] * segLen ) / 124.25f;
			if ( i == (int)len / segLen ) {
				re->axis[2][j] *= ( (int)len % (int)segLen ) / segLen;
			}
		}

		if ( es->generic1 ) {
			if ( cgs.gametype >= GT_TEAM ) {
				le->color[0] = 0;
				le->color[1] = scale;
				le->color[2] = 0;
				le->color[3] = 1.0f;
			} else {
				le->color[0] = 0;
				le->color[1] = 0;
				le->color[2] = scale;
				le->color[3] = 1.0f;
			}
		} else if ( cgs.gametype >= GT_TEAM ) {
			switch ( ci->team ) {
			case TEAM_BLUE:
				le->color[0] = 0;
				le->color[1] = 0;
				le->color[2] = 0.75f * scale;
				le->color[3] = 1.0f;
				break;
			default:
				le->color[0] = 0.75f * scale;
				le->color[1] = 0;
				le->color[2] = 0;
				le->color[3] = 1.0f;
				break;
			}
		} else {
			le->color[0] = ci->color2[0] * 0.75 * scale;
			le->color[1] = ci->color2[1] * 0.75 * scale;
			le->color[2] = ci->color2[2] * 0.75 * scale;
			le->color[3] = 1.0f;
		}
	}

	for ( i = 0; i < len / segLen; i++ ) {
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		le->leType = LE_FLAME_SCALE_FADE;
		le->startTime = cg.time;
		le->endTime = cg.time + 800;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );

		re->shaderTime = cg.time / 1000.0f;
		re->origin[0] = start[0] + vec[0] * ( i * segLen );
		re->origin[1] = start[1] + vec[1] * ( i * segLen );
		re->origin[2] = start[2] + vec[2] * ( i * segLen );

		re->reType = RT_MODEL;
		re->hModel = cgs.media.railCoreModel;
		re->customShader = cgs.media.stroggRailCoreShader;

		for ( j = 0; j < 3; j++ ) {
			re->axis[0][j] = upVec[j];
			re->axis[1][j] = rightVec[j];
			re->axis[2][j] = ( vec[j] * segLen ) / 124.25f;
			if ( i == (int)len / segLen ) {
				re->axis[2][j] *= ( (int)len % (int)segLen ) / segLen;
			}
		}

		if ( es->generic1 ) {
			le->color[0] = scale;
			le->color[1] = scale;
			le->color[2] = scale;
			le->color[3] = 1.0f;
		} else if ( cgs.gametype >= GT_TEAM ) {
			le->color[0] = scale;
			le->color[1] = scale;
			le->color[2] = scale;
			le->color[3] = 1.0f;
		} else {
			le->color[0] = ci->color1[0] * scale;
			le->color[1] = ci->color1[1] * scale;
			le->color[2] = ci->color1[2] * scale;
			le->color[3] = 1.0f;
		}
	}
}

/*
==========================
CG_SlipgateLightning
==========================
*/
static void CG_SlipgateLightning( centity_t *cent, vec3_t origin ) {
	refEntity_t		beam;
	int				i;
	vec3_t			dir;
	vec3_t			start;
	float			frac;
	float			step;
	float			segLen;
	float			len;
	int				flip;
	float			roll;
	vec3_t			muzzlePoint;
	int				flip2;
	vec3_t			end;
	vec3_t			endPoint;
	trace_t			trace;
	vec3_t			waterCheck;
	clientInfo_t	*ci;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cent->currentState.weapon != WP_LIGHTNING ) {
		return;
	}

	flip = 1;
	flip2 = 1;
	memset( &beam, 0, sizeof( beam ) );

	if ( cent->currentState.eType == ET_SLIPGATE_SHOOTER ) {
		AngleVectors( cent->currentState.angles, forward, right, up );
		VectorCopy( origin, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorCopy( muzzlePoint, waterCheck );
		VectorMA( muzzlePoint, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzlePoint, vec3_origin, vec3_origin, end, cent->currentState.number, MASK_SHOT );
		VectorCopy( trace.endpos, beam.oldorigin );
		VectorCopy( muzzlePoint, beam.origin );
	} else if ( cent->currentState.clientNum == cg.snap->ps.clientNum && cg_nopredictshaft.integer == 1 ) {
		AngleVectors( cg.snap->ps.viewangles, forward, right, up );
		VectorCopy( cg.snap->ps.origin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzlePoint );
		VectorCopy( muzzlePoint, waterCheck );
		VectorMA( muzzlePoint, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzlePoint, vec3_origin, vec3_origin, end, cg.snap->ps.clientNum, MASK_SHOT );
		VectorCopy( trace.endpos, beam.oldorigin );
		VectorMA( muzzlePoint, -8, up, beam.origin );
	} else if ( cent->currentState.number == cg.predictedPlayerState.clientNum && cg_trueLightning.value ) {
		int		k;
		vec3_t	angle;

		for ( k = 0; k < 3; k++ ) {
			float	a;

			a = cent->lerpAngles[k] - cg.predictedPlayerState.viewangles[k];
			if ( a > 180 ) {
				a -= 360;
			}
			if ( a < -180 ) {
				a += 360;
			}
			angle[k] = cg.predictedPlayerState.viewangles[k] + a * ( 1.0 - cg_trueLightning.value );
			if ( angle[k] < 0 ) {
				angle[k] += 360;
			}
			if ( angle[k] > 360 ) {
				angle[k] -= 360;
			}
		}

		AngleVectors( cg.predictedPlayerState.viewangles, forward, right, up );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzlePoint );
		VectorCopy( cent->lerpOrigin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzle );
		VectorCopy( muzzle, waterCheck );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzle, vec3_origin, vec3_origin, end, cg.predictedPlayerState.clientNum, MASK_SHOT );
		VectorCopy( trace.endpos, beam.oldorigin );
		VectorCopy( origin, beam.origin );
	} else {
		AngleVectors( cent->lerpAngles, forward, right, up );
		VectorCopy( cent->lerpOrigin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, -8, 0, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, waterCheck );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzle, vec3_origin, vec3_origin, end, cent->currentState.number, MASK_SHOT );
		VectorCopy( trace.endpos, beam.oldorigin );
		VectorCopy( origin, beam.origin );
	}

	VectorCopy( beam.oldorigin, endPoint );
	VectorCopy( beam.origin, start );

	if ( CG_PointContents( waterCheck, -1 ) & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		ci->weaponInWater = 1;
		return;
	} else {
		ci->weaponInWater = 0;
	}

	VectorSubtract( endPoint, start, dir );
	len = VectorNormalize( dir );
	segLen = 20.0f;
	frac = ( len / segLen ) / ( (int)( len / segLen ) + 1 );
	step = segLen * frac;

	for ( i = 0; i < len / segLen; i++ ) {
		flip *= -1;
		beam.hModel = cgs.media.slipBoltModel;
		beam.origin[0] = start[0] + dir[0] * ( i * step );
		beam.origin[1] = start[1] + dir[1] * ( i * step );
		beam.origin[2] = start[2] + dir[2] * ( i * step );

		roll = rand() % 360;

		if ( cg_dlightLightning.integer == 1 ) {
			if ( flip == 1 ) {
				flip2 *= -1;
				if ( flip2 == 1 ) {
					if ( cg_dlighttype.integer >= 1 ) {
						CG_AddDLight( beam.origin, 120 + ( rand() & 31 ), 0.3f, 0.3f, 0.5f );
					} else {
						CG_AddDLight( beam.origin, 120 + ( rand() & 31 ), 0.6f, 0.6f, 1.0f );
					}
				}
			}
		}

		if ( cg_dlightLightning.integer >= 2 ) {
			if ( flip == 1 ) {
				if ( cg_dlighttype.integer >= 1 ) {
					CG_AddDLight( beam.origin, 100 + ( rand() & 31 ), 0.3f, 0.3f, 0.5f );
				} else {
					CG_AddDLight( beam.origin, 100 + ( rand() & 31 ), 0.5f, 0.5f, 1.0f );
				}
			}
		}

		VectorCopy( dir, beam.axis[0] );
		VectorCopy( right, beam.axis[1] );
		VectorCopy( up, beam.axis[2] );
		VectorScale( beam.axis[0], frac, beam.axis[0] );
		RotateAroundDirection( beam.axis, roll );

		if ( len / segLen > 1.0f ) {
			trap_R_AddRefEntityToScene( &beam );
		}
	}
}

/*
==========================
CG_RocketTrail
==========================
*/
static void CG_RocketTrail( centity_t *ent, const weaponInfo_t *wi ) {
	int		step;
	vec3_t	origin, lastPos;
	int		t;
	int		startTime, contents;
	int		lastContents;
	entityState_t	*es;
	vec3_t	upVec;
	localEntity_t	*smoke;

	if ( cg_noProjectileTrail.integer ) {
		return;
	}

	upVec[0] = 0;
	upVec[1] = 0;
	upVec[2] = 0;

	step = 50;

	es = &ent->currentState;
	startTime = ent->trailTime;
	t = step * ( ( startTime + step ) / step );

	BG_EvaluateTrajectory( &es->pos, cg.time, origin, cgs.gravity );
	contents = CG_PointContents( origin, -1 );

	// if object (e.g. grenade) is stationary, don't toss up smoke
	if ( es->pos.trType == TR_STATIONARY ) {
		ent->trailTime = cg.time;
		return;
	}

	BG_EvaluateTrajectory( &es->pos, ent->trailTime, lastPos, cgs.gravity );
	lastContents = CG_PointContents( lastPos, -1 );

	ent->trailTime = cg.time;

	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		if ( contents & lastContents & CONTENTS_WATER ) {
			CG_BubbleTrail( lastPos, origin, 8 );
		}
		return;
	}

	for ( ; t <= ent->trailTime ; t += step ) {
		BG_EvaluateTrajectory( &es->pos, t, lastPos, cgs.gravity );

		smoke = CG_SmokePuff( lastPos, upVec,
					  wi->trailRadius,
					  1, 1, 1, 0.33f,
					  wi->wiTrailTime,
					  t,
					  0,
					  0,
					  cgs.media.smokePuffShader );
		// use the optimized local entity add
		smoke->leType = LE_SCALE_FADE;
	}
}

/*
==========================
CG_MortarTrail
==========================
*/
static void CG_MortarTrail( centity_t *ent, const weaponInfo_t *wi ) {
	int		step;
	vec3_t	origin, lastPos;
	int		t;
	int		startTime, contents;
	int		lastContents;
	entityState_t	*es;
	vec3_t	upVec;
	localEntity_t	*smoke;

	if ( cg_noProjectileTrail.integer ) {
		return;
	}

	upVec[0] = 0;
	upVec[1] = 0;
	upVec[2] = 0;

	step = 50;

	es = &ent->currentState;
	startTime = ent->trailTime;
	t = step * ( ( startTime + step ) / step );

	BG_EvaluateTrajectory( &es->pos, cg.time, origin, (int)( cgs.gravity * 0.8f ) );
	contents = CG_PointContents( origin, -1 );

	if ( es->pos.trType == TR_STATIONARY ) {
		ent->trailTime = cg.time;
		return;
	}

	BG_EvaluateTrajectory( &es->pos, ent->trailTime, lastPos, (int)( cgs.gravity * 0.8f ) );
	lastContents = CG_PointContents( lastPos, -1 );

	ent->trailTime = cg.time;

	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		if ( contents & lastContents & CONTENTS_WATER ) {
			CG_BubbleTrail( lastPos, origin, 8 );
		}
		return;
	}

	for ( ; t <= ent->trailTime ; t += step ) {
		BG_EvaluateTrajectory( &es->pos, t, lastPos, (int)( cgs.gravity * 0.8f ) );

		smoke = CG_SmokePuff( lastPos, upVec,
					  wi->trailRadius,
					  1, 1, 1, 0.33f,
					  wi->wiTrailTime,
					  t,
					  0,
					  0,
					  cgs.media.smokePuffShader );
		smoke->leType = LE_SCALE_FADE;
	}
}

/*
==========================
CG_GrappleTrail
==========================
*/
void CG_GrappleTrail( centity_t *ent, const weaponInfo_t *wi ) {
	refEntity_t		beam;
	centity_t		*owner;
	vec3_t			origin;
	entityState_t	*es;
	burstFire_t		*bf;
	vec3_t			fwd, upVec;

	owner = &cg_entities[ ent->currentState.otherEntityNum ];
	if ( owner->currentState.weapon != WP_GRAPPLING_HOOK ) {
		return;
	}

	bf = &cg_burstFire[ ent->currentState.otherEntityNum ];
	es = &ent->currentState;

	BG_EvaluateTrajectory( &es->pos, cg.time, origin, cgs.gravity );
	ent->trailTime = cg.time;

	memset( &beam, 0, sizeof( beam ) );
	AngleVectors( cg_entities[ ent->currentState.otherEntityNum ].lerpAngles, fwd, NULL, upVec );
	VectorCopy( origin, beam.oldorigin );

	if ( cgs.dmflags & DF_OFFHAND_GRAPPLE ) {
		AngleVectors( owner->lerpAngles, forward, right, up );
		CG_CalcMuzzlePoint2( owner, forward, right, up, -8, -8, beam.origin );
		VectorMA( beam.origin, -14, forward, beam.origin );
	} else {
		VectorCopy( bf->muzzleOrigin, beam.origin );
	}

	if ( Distance( beam.origin, beam.oldorigin ) < 16 ) {
		return;
	}

	beam.reType = RT_LIGHTNING;
	beam.customShader = cgs.media.grappleCableShader;

	AxisClear( beam.axis );
	beam.shaderRGBA[0] = 0xff;
	beam.shaderRGBA[1] = 0xff;
	beam.shaderRGBA[2] = 0xff;
	beam.shaderRGBA[3] = 0xff;
	trap_R_AddRefEntityToScene( &beam );
}

/*
==========================
CG_StroggGrenadeTrail
==========================
*/
static void CG_StroggGrenadeTrail( centity_t *ent, const weaponInfo_t *wi ) {
	vec3_t			dir;
	int				d;
	int				i;
	int				idx;
	vec3_t			zero;
	entityState_t	*es;

	es = &ent->currentState;
	if ( es->pos.trType == TR_STATIONARY ) {
		ent->trailTime = cg.time;
		return;
	}

	zero[0] = zero[1] = zero[2] = 0;

	for ( i = 0; i < 1; i++ ) {
		idx = rand() & 255;
		VectorCopy( bytedirs[idx], dir );
		d = DotProduct( ent->lerpOrigin, dir );
		if ( d < 0 ) {
			VectorMA( dir, -2 * d, ent->lerpOrigin, dir );
		}
		VectorNormalize( dir );
		CG_RocketSpark( ent->lerpOrigin, dir, 0 );
		CG_RocketSpark( ent->lerpOrigin, dir, 0 );
		CG_RocketSpark( ent->lerpOrigin, dir, 0 );
	}
}

/*
==========================
CG_GrenadeTrail
==========================
*/
static void CG_GrenadeTrail( centity_t *ent, const weaponInfo_t *wi ) {
	CG_RocketTrail( ent, wi );
}

/*
==========================
CG_BFGLaser
==========================
*/
void CG_BFGLaser( vec3_t start, vec3_t end ) {
	refEntity_t	beam;
	vec3_t		dir;
	vec3_t		dest;
	trace_t		tr;

	memset( &beam, 0, sizeof( beam ) );

	VectorSubtract( end, start, dir );
	VectorNormalize( dir );
	VectorMA( start, 448, dir, dest );

	CG_Trace( &tr, start, NULL, NULL, dest, 0, MASK_SOLID );

	VectorCopy( tr.endpos, beam.oldorigin );
	VectorCopy( start, beam.origin );

	beam.reType = RT_LIGHTNING;
	beam.customShader = cgs.media.bfgLaserShader;

	trap_R_AddRefEntityToScene( &beam );
}

/*
=================
CG_RegisterWeapon

The server says this item is used on this level
=================
*/
void CG_RegisterWeapon( int weaponNum ) {
	weaponInfo_t	*weaponInfo;
	gitem_t			*item, *ammo;
	char			path[MAX_QPATH];
	vec3_t			mins, maxs;
	int				i;

	weaponInfo = &cg_weapons[weaponNum];

	if ( weaponNum == 0 ) {
		return;
	}

	if ( weaponInfo->registered ) {
		return;
	}

	memset( weaponInfo, 0, sizeof( *weaponInfo ) );
	weaponInfo->registered = qtrue;

	for ( item = bg_itemlist + 1 ; item->classname ; item++ ) {
		if ( item->giType == IT_WEAPON && item->giTag == weaponNum ) {
			weaponInfo->item = item;
			break;
		}
	}
	if ( !item->classname ) {
		CG_Error( "Couldn't find weapon %i", weaponNum );
	}
	CG_RegisterItemVisuals( item - bg_itemlist );

	// load cmodel before model so filecache works
	for ( ammo = bg_itemlist + 1 ; ammo->classname ; ammo++ ) {
		if ( ammo->giType == IT_AMMO && ammo->giTag == weaponNum ) {
			break;
		}
	}

	weaponInfo->weaponIcon = trap_R_RegisterShader( item->icon );
	weaponInfo->ammoIcon = trap_R_RegisterShader( item->icon );

	if ( ammo->classname && ammo->world_model[0] ) {
		weaponInfo->ammoModel = trap_R_RegisterModel( ammo->world_model[0] );
	}
	if ( ammo->classname && ammo->world_model[0] ) {
		weaponInfo->ammoModelClass[0] = trap_R_RegisterModel( ammo->world_model[2] );
	}
	if ( ammo->classname && ammo->world_model[0] ) {
		weaponInfo->ammoModelClass[1] = trap_R_RegisterModel( ammo->world_model[4] );
	}
	if ( ammo->classname && ammo->world_model[0] ) {
		weaponInfo->ammoModelClass[2] = trap_R_RegisterModel( ammo->world_model[6] );
	}
	if ( ammo->classname && ammo->world_model[0] ) {
		weaponInfo->ammoModelClass[3] = trap_R_RegisterModel( ammo->world_model[8] );
	}

	// Arena weapon models
	weaponInfo->weaponModel = trap_R_RegisterModel( item->world_model[0] );

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "_flash.md3" );
	weaponInfo->flashModel = trap_R_RegisterModel( path );

	if ( arenaHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[0] );
		COM_StripExtension( path, path );
		strcat( path, "_barrel.md3" );
		weaponInfo->barrelModel = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "_hand.md3" );
	weaponInfo->handsModel = trap_R_RegisterModel( path );

	// calc midpoint for rotation
	trap_R_ModelBounds( weaponInfo->weaponModel, mins, maxs );
	for ( i = 0 ; i < 3 ; i++ ) {
		weaponInfo->weaponMidpoint[i] = mins[i] + 0.5 * ( maxs[i] - mins[i] );
	}

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "earth_hand.md3" );
	weaponInfo->handsModelEarth = trap_R_RegisterModel( path );

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "doom_hand.md3" );
	weaponInfo->handsModelDoom = trap_R_RegisterModel( path );

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "slip_hand.md3" );
	weaponInfo->handsModelSlip = trap_R_RegisterModel( path );

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "strogg_hand.md3" );
	weaponInfo->handsModelStrogg = trap_R_RegisterModel( path );

	if ( !weaponInfo->handsModel ) {
		weaponInfo->handsModel = trap_R_RegisterModel( "models/weapons2/shotgun/shotgun_hand.md3" );
	}

	// Earth weapon models
	weaponInfo->weaponModelEarth = trap_R_RegisterModel( item->world_model[2] );

	if ( weaponNum == WP_ROCKET_LAUNCHER ) {
		strcpy( path, item->world_model[2] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_flash.md3" );
		weaponInfo->flashModelEarth = trap_R_RegisterModel( path );
	} else {
		strcpy( path, item->world_model[2] );
		COM_StripExtension( path, path );
		strcat( path, "_flash.md3" );
		weaponInfo->flashModelEarth = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[2] );
	COM_StripExtension( path, path );
	strcat( path, "3rd.md3" );
	weaponInfo->thirdModelEarth[0] = trap_R_RegisterModel( path );

	if ( earthHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[2] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_barrel.md3" );
		weaponInfo->barrelModelEarth = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[2] );
	COM_StripExtension( path, path );
	strcat( path, "view.md3" );
	weaponInfo->viewModelEarth[0] = trap_R_RegisterModel( path );

	if ( !weaponInfo->weaponModelEarth ) {
		weaponInfo->weaponModelEarth = weaponInfo->weaponModel;
		weaponInfo->flashModelEarth = weaponInfo->flashModel;
		weaponInfo->barrelModelEarth = weaponInfo->barrelModel;
	}
	if ( !weaponInfo->thirdModelEarth[0] ) {
		weaponInfo->thirdModelEarth[0] = weaponInfo->weaponModelEarth;
	}
	if ( !weaponInfo->viewModelEarth[0] ) {
		if ( !weaponInfo->thirdModelEarth[0] ) {
			weaponInfo->viewModelEarth[0] = weaponInfo->weaponModelEarth;
		} else {
			weaponInfo->viewModelEarth[0] = weaponInfo->thirdModelEarth[0];
		}
	}

	trap_R_ModelBounds( weaponInfo->weaponModelEarth, mins, maxs );
	for ( i = 0 ; i < 3 ; i++ ) {
		weaponInfo->weaponMidpointEarth[i] = mins[i] + 0.5 * ( maxs[i] - mins[i] );
	}

	// Doom weapon models
	weaponInfo->weaponModelDoom = trap_R_RegisterModel( item->world_model[4] );

	if ( weaponNum == WP_PISTOL ) {
		strcpy( path, item->world_model[4] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_flash.md3" );
		weaponInfo->flashModelDoom = trap_R_RegisterModel( path );
	} else {
		strcpy( path, item->world_model[4] );
		COM_StripExtension( path, path );
		strcat( path, "_flash.md3" );
		weaponInfo->flashModelDoom = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[4] );
	COM_StripExtension( path, path );
	strcat( path, "view.md3" );
	weaponInfo->viewModelDoom[0] = trap_R_RegisterModel( path );

	if ( doomHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[4] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_barrel.md3" );
		weaponInfo->barrelModelDoom = trap_R_RegisterModel( path );
	}
	if ( doomHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[4] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_barrel2.md3" );
		weaponInfo->barrel2ModelDoom = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[4] );
	COM_StripExtension( path, path );
	strcat( path, "3rd.md3" );
	weaponInfo->thirdModelDoom[0] = trap_R_RegisterModel( path );

	if ( !weaponInfo->weaponModelDoom ) {
		weaponInfo->weaponModelDoom = weaponInfo->weaponModel;
		weaponInfo->flashModelDoom = weaponInfo->flashModel;
		weaponInfo->barrelModelDoom = weaponInfo->barrelModel;
	}
	if ( !weaponInfo->thirdModelDoom[0] ) {
		weaponInfo->thirdModelDoom[0] = weaponInfo->weaponModelDoom;
	}
	if ( !weaponInfo->viewModelDoom[0] ) {
		if ( !weaponInfo->thirdModelDoom[0] ) {
			weaponInfo->viewModelDoom[0] = weaponInfo->weaponModelDoom;
		} else {
			weaponInfo->viewModelDoom[0] = weaponInfo->thirdModelDoom[0];
		}
	}

	trap_R_ModelBounds( weaponInfo->weaponModelDoom, mins, maxs );
	for ( i = 0 ; i < 3 ; i++ ) {
		weaponInfo->weaponMidpointDoom[i] = mins[i] + 0.5 * ( maxs[i] - mins[i] );
	}

	// Slipgate weapon models
	weaponInfo->weaponModelSlip = trap_R_RegisterModel( item->world_model[6] );

	if ( weaponNum == WP_PLASMAGUN ) {
		strcpy( path, item->world_model[6] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_flash.md3" );
		weaponInfo->flashModelSlip = trap_R_RegisterModel( path );
	} else {
		strcpy( path, item->world_model[6] );
		COM_StripExtension( path, path );
		strcat( path, "_flash.md3" );
		weaponInfo->flashModelSlip = trap_R_RegisterModel( path );
	}

	if ( weaponNum == WP_MACHINEGUN ) {
		strcpy( path, item->world_model[6] );
		COM_StripExtension( path, path );
		strcat( path, "_flash2.md3" );
		weaponInfo->flash2ModelSlip = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[6] );
	COM_StripExtension( path, path );
	strcat( path, "view.md3" );
	weaponInfo->viewModelSlip[0] = trap_R_RegisterModel( path );

	strcpy( path, item->world_model[6] );
	COM_StripExtension( path, path );
	strcat( path, "3rd.md3" );
	weaponInfo->thirdModelSlip[0] = trap_R_RegisterModel( path );

	if ( slipHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[6] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_barrel.md3" );
		weaponInfo->barrelModelSlip = trap_R_RegisterModel( path );
	}

	if ( !weaponInfo->weaponModelSlip ) {
		weaponInfo->weaponModelSlip = weaponInfo->weaponModel;
		weaponInfo->flashModelSlip = weaponInfo->flashModel;
		weaponInfo->barrelModelSlip = weaponInfo->barrelModel;
	}
	if ( !weaponInfo->thirdModelSlip[0] ) {
		weaponInfo->thirdModelSlip[0] = weaponInfo->weaponModelSlip;
	}
	if ( !weaponInfo->viewModelSlip[0] ) {
		if ( !weaponInfo->thirdModelSlip[0] ) {
			weaponInfo->viewModelSlip[0] = weaponInfo->weaponModelSlip;
		} else {
			weaponInfo->viewModelSlip[0] = weaponInfo->thirdModelSlip[0];
		}
	}

	trap_R_ModelBounds( weaponInfo->weaponModelSlip, mins, maxs );
	for ( i = 0 ; i < 3 ; i++ ) {
		weaponInfo->weaponMidpointSlip[i] = mins[i] + 0.5 * ( maxs[i] - mins[i] );
	}

	// Strogg weapon models
	weaponInfo->weaponModelStrogg = trap_R_RegisterModel( item->world_model[8] );

	if ( weaponNum == WP_LIGHTNING || weaponNum == WP_PLASMAGUN ) {
		strcpy( path, item->world_model[8] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_flash.md3" );
		weaponInfo->flashModelStrogg = trap_R_RegisterModel( path );
	} else {
		strcpy( path, item->world_model[8] );
		COM_StripExtension( path, path );
		strcat( path, "_flash.md3" );
		weaponInfo->flashModelStrogg = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[8] );
	COM_StripExtension( path, path );
	strcat( path, "view.md3" );
	weaponInfo->viewModelStrogg[0] = trap_R_RegisterModel( path );

	if ( stroggHasBarrel[weaponNum] ) {
		strcpy( path, item->world_model[8] );
		COM_StripExtension( path, path );
		strcat( path, "3rd_barrel.md3" );
		weaponInfo->barrelModelStrogg = trap_R_RegisterModel( path );

		if ( weaponNum == WP_LIGHTNING ) {
			strcpy( path, item->world_model[8] );
			COM_StripExtension( path, path );
			strcat( path, "view_barrel.md3" );
			weaponInfo->viewModelStrogg[1] = trap_R_RegisterModel( path );
		}
	}

	strcpy( path, item->world_model[8] );
	COM_StripExtension( path, path );
	strcat( path, "3rd.md3" );
	weaponInfo->thirdModelStrogg[0] = trap_R_RegisterModel( path );

	if ( !weaponInfo->weaponModelStrogg ) {
		weaponInfo->weaponModelStrogg = weaponInfo->weaponModel;
		weaponInfo->flashModelStrogg = weaponInfo->flashModel;
		weaponInfo->barrelModelStrogg = weaponInfo->barrelModel;
	}
	if ( !weaponInfo->thirdModelStrogg[0] ) {
		weaponInfo->thirdModelStrogg[0] = weaponInfo->weaponModelStrogg;
	}
	if ( !weaponInfo->viewModelStrogg[0] ) {
		if ( !weaponInfo->thirdModelStrogg[0] ) {
			weaponInfo->viewModelStrogg[0] = weaponInfo->weaponModelStrogg;
		} else {
			weaponInfo->viewModelStrogg[0] = weaponInfo->thirdModelStrogg[0];
		}
	}

	trap_R_ModelBounds( weaponInfo->weaponModelStrogg, mins, maxs );
	for ( i = 0 ; i < 3 ; i++ ) {
		weaponInfo->weaponMidpointStrogg[i] = mins[i] + 0.5 * ( maxs[i] - mins[i] );
	}

	if ( !weaponInfo->handsModel ) {
		weaponInfo->handsModel = trap_R_RegisterModel( "models/weapons2/shotgun/shotgun_hand.md3" );
	}

	weaponInfo->loopFireSound = qfalse;

	switch ( weaponNum ) {
	case WP_GAUNTLET:
		MAKERGB( weaponInfo->flashDlightColor, 0.6f, 0.6f, 0.6f );
		weaponInfo->firingSound = trap_S_RegisterSound( "sound/weapons/melee/fstrun.wav", qfalse );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/melee/fstatck.wav", qfalse );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/knife/swing3.wav", qfalse );
		weaponInfo->earth.flashSound[1] = trap_S_RegisterSound( "sound/weapons/knife/swing2.wav", qfalse );
		weaponInfo->earth.flashSound[2] = trap_S_RegisterSound( "sound/weapons/knife/swing1.wav", qfalse );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenades/throw.wav", qfalse );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/axe/axe_swing.wav", qfalse );
		break;

	case WP_MACHINEGUN:
		MAKERGB( weaponInfo->flashDlightColor, 1, 1, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf1b.wav", qfalse );
		weaponInfo->flashSound[1] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf2b.wav", qfalse );
		weaponInfo->flashSound[2] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf3b.wav", qfalse );
		weaponInfo->flashSound[3] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf4b.wav", qfalse );
		weaponInfo->ejectBrassFunc = CG_MachineGunEjectBrass;
		cgs.media.bulletExplosionShader = trap_R_RegisterShader( "bulletExplosion" );
		MAKERGB( weaponInfo->earth.flashDlightColor, 0.6f, 0.6f, 0.6f );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/machinegun/mp-40.wav", qfalse );
		weaponInfo->doom.readySound = trap_S_RegisterSound( "sound/weapons/machinegun/doomsaw_idle.wav", qfalse );
		weaponInfo->doom.firingSound = trap_S_RegisterSound( "sound/weapons/machinegun/doomsaw_fire.wav", qfalse );
		weaponInfo->slip.missileModel = trap_R_RegisterModel( "models/weaphits/nail/nail.md3" );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/machinegun/slipnailgun.wav", qfalse );
		weaponInfo->slip.missileRenderfx = 1;
		MAKERGB( weaponInfo->slip.flashDlightColor, 0.6f, 0.6f, 0 );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/machinegun/mp-40.wav", qfalse );
		break;

	case WP_SHOTGUN:
		MAKERGB( weaponInfo->flashDlightColor, 1, 1, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/sshotf1b.wav", qfalse );
		weaponInfo->ejectBrassFunc = CG_ShotgunEjectBrass;
		MAKERGB( weaponInfo->earth.flashDlightColor, 0.7f, 0.7f, 0.7f );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/gatgun.wav", qfalse );
		MAKERGB( weaponInfo->doom.flashDlightColor, 0.8f, 0.8f, 0.8f );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/doomfire.wav", qfalse );
		MAKERGB( weaponInfo->slip.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/slipssg.wav", qfalse );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/stroggssg.wav", qfalse );
		break;

	case WP_BOOMSTICK:
		MAKERGB( weaponInfo->flashDlightColor, 1, 1, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/shotgun/sshotf1b.wav", qfalse );
		weaponInfo->ejectBrassFunc = CG_ShotgunEjectBrass;
		MAKERGB( weaponInfo->doom.flashDlightColor, 0.7f, 0.7f, 0.7f );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/boomstick/doomshotgun.wav", qfalse );
		MAKERGB( weaponInfo->slip.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/boomstick/slipboomstick.wav", qfalse );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/boomstick/stroggshotgun.wav", qfalse );
		break;

	case WP_GRENADE_LAUNCHER:
		weaponInfo->missileModel = trap_R_RegisterModel( "models/ammo/grenade1.md3" );
		weaponInfo->missileTrailFunc = CG_GrenadeTrail;
		weaponInfo->wiTrailTime = 700;
		weaponInfo->trailRadius = 32;
		MAKERGB( weaponInfo->flashDlightColor, 1, 0.70f, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenade/grenlf1a.wav", qfalse );
		cgs.media.grenadeExplosionShader = trap_R_RegisterShader( "grenadeExplosion" );
		weaponInfo->slip.missileModel = trap_R_RegisterModel( "models/ammo/slipgate_grenade.md3" );
		weaponInfo->slip.missileTrailFunc = CG_StroggGrenadeTrail;
		MAKERGB( weaponInfo->slip.flashDlightColor, 1, 0.70f, 0 );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenade/slipgategrenade.wav", qfalse );
		cgs.media.slipGrenadeBounceSound = trap_S_RegisterSound( "sound/weapons/grenade/slipbounce.wav", qfalse );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/ammo/strogg_grenade2.md3" );
		weaponInfo->strogg.missileTrailFunc = CG_StroggGrenadeTrail;
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.75f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenade/grenlf1a.wav", qfalse );
		cgs.media.grenadeExplosionShader = trap_R_RegisterShader( "grenadeExplosion" );
		cgs.media.stroggGrenadeBounceSound = trap_S_RegisterSound( "sound/weapons/grenade/slipbounce.wav", qfalse );
		break;

	case WP_ROCKET_LAUNCHER:
		weaponInfo->missileModel = trap_R_RegisterModel( "models/ammo/rocket/rocket.md3" );
		weaponInfo->missileSound = trap_S_RegisterSound( "sound/weapons/rocket/rockfly.wav", qfalse );
		weaponInfo->missileTrailFunc = CG_RocketTrail;
		weaponInfo->missileDlight = 200;
		weaponInfo->wiTrailTime = 2000;
		weaponInfo->trailRadius = 64;
		MAKERGB( weaponInfo->missileDlightColor, 1, 0.75f, 0 );
		MAKERGB( weaponInfo->flashDlightColor, 1, 0.75f, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/rocket/rocklf1a.wav", qfalse );
		cgs.media.rocketExplosionShader = trap_R_RegisterShader( "rocketExplosion" );

		weaponInfo->earth.missileModel = trap_R_RegisterModel( "models/ammo/rocket/mortarshell.md3" );
		weaponInfo->earth.missileSound = weaponInfo->missileSound = trap_S_RegisterSound( "sound/weapons/rocket/earthmortarflying.wav", qfalse );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/mortar/earthmortarfire.wav", qfalse );
		weaponInfo->earth.missileTrailFunc = CG_MortarTrail;
		weaponInfo->earth.missileDlight = 200;
		weaponInfo->earth.wiTrailTime = 1000;
		weaponInfo->earth.trailRadius = 32;
		MAKERGB( weaponInfo->earth.missileDlightColor, 0.7f, 0.3f, 0 );
		MAKERGB( weaponInfo->earth.flashDlightColor, 0.7f, 0.3f, 0 );

		MAKERGB( weaponInfo->doom.flashDlightColor, 1, 0, 0 );
		cgs.media.doomRocketExplosionShader = trap_R_RegisterShader( "doomrocketExplosion" );
		weaponInfo->doom.missileModel = trap_R_RegisterModel( "models/weaphits/rocket/doomrocket.md3" );
		weaponInfo->doom.missileSound = trap_S_RegisterSound( "sound/weapons/rocket/doomrocketfly.wav", qfalse );
		weaponInfo->doom.missileDlight = 200;
		MAKERGB( weaponInfo->doom.missileDlightColor, 1, 0, 0 );
		weaponInfo->doom.missileDlight2 = 125;
		MAKERGB( weaponInfo->doom.missileDlightColor2, 0.7f, 0.7f, 0 );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/rocket/doomrocket.wav", qfalse );

		weaponInfo->slip.missileModel = trap_R_RegisterModel( "models/ammo/rocket/slipgate_rocket.md3" );
		weaponInfo->slip.missileSound = trap_S_RegisterSound( "sound/weapons/rocket/rockfly.wav", qfalse );
		weaponInfo->slip.missileDlight = 200;
		MAKERGB( weaponInfo->slip.missileDlightColor, 1, 0.75f, 0 );
		MAKERGB( weaponInfo->slip.flashDlightColor, 1, 0.75f, 0 );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/rocket/sliprocket.wav", qfalse );
		cgs.media.slipRocketExplosionShader = trap_R_RegisterShader( "rocketExplosion" );

		cgs.media.stroggExplosionShader = trap_R_RegisterShader( "stroggexplode2" );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/ammo/rocket/strogg_rocket.md3" );
		weaponInfo->strogg.missileSound = trap_S_RegisterSound( "sound/weapons/rocket/rockfly.wav", qfalse );
		weaponInfo->strogg.missileDlight = 125;
		MAKERGB( weaponInfo->strogg.missileDlightColor, 0.5f, 0.5f, 0 );
		weaponInfo->strogg.missileDlight2 = 200;
		MAKERGB( weaponInfo->strogg.missileDlightColor2, 0.7f, 0.1f, 0 );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.75f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/rocket/stroggrocket.wav", qfalse );

		weaponInfo->vengeance.missileModel = trap_R_RegisterModel( "models/powerups/holdable/vengeance.md3" );
		weaponInfo->vengeance.missileSound = trap_S_RegisterSound( "sound/weapons/rocket/rockfly.wav", qfalse );
		weaponInfo->vengeance.missileTrailFunc = CG_RocketTrail;
		weaponInfo->vengeance.missileDlight = 200;
		weaponInfo->vengeance.wiTrailTime = 1000;
		weaponInfo->vengeance.trailRadius = 32;
		MAKERGB( weaponInfo->vengeance.missileDlightColor, 1, 0, 0 );
		MAKERGB( weaponInfo->vengeance.flashDlightColor, 1, 0, 0 );

		weaponInfo->generic1.missileModel = trap_R_RegisterModel( "models/ammo/rocket/lavaball.md3" );
		weaponInfo->generic1.missileTrailFunc = CG_RocketTrail;
		weaponInfo->generic1.missileDlight = 200;
		weaponInfo->generic1.wiTrailTime = 2000;
		weaponInfo->generic1.trailRadius = 64;
		MAKERGB( weaponInfo->generic1.missileDlightColor, 1, 0.75f, 0 );
		break;

	case WP_LIGHTNING:
		MAKERGB( weaponInfo->flashDlightColor, 0.6f, 1.0f, 1.0f );
		weaponInfo->readySound = trap_S_RegisterSound( "sound/weapons/melee/fsthum.wav", qfalse );
		weaponInfo->firingSound = trap_S_RegisterSound( "sound/weapons/lightning/lg_hum.wav", qfalse );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/lightning/lg_fire.wav", qfalse );
		cgs.media.lightningShader = trap_R_RegisterShader( "lightningBolt" );
		cgs.media.lightningExplosionModel = trap_R_RegisterModel( "models/weaphits/crackle.md3" );
		cgs.media.sfx_lghit1 = trap_S_RegisterSound( "sound/weapons/lightning/lg_hit.wav", qfalse );
		cgs.media.sfx_lghit2 = trap_S_RegisterSound( "sound/weapons/lightning/lg_hit2.wav", qfalse );
		cgs.media.sfx_lghit3 = trap_S_RegisterSound( "sound/weapons/lightning/lg_hit3.wav", qfalse );

		MAKERGB( weaponInfo->doom.flashDlightColor, 0.6f, 0.6f, 0.6f );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/lightning/Doomchaingun.wav", qfalse );
		weaponInfo->doom.ejectBrassFunc = CG_MachineGunEjectBrass;

		MAKERGB( weaponInfo->slip.flashDlightColor, 0.6f, 0.6f, 1.0f );
		cgs.media.slipBoltModel = trap_R_RegisterModel( "models/weaphits/bolt/bolt.md3" );
		weaponInfo->slip.firingSound = trap_S_RegisterSound( "sound/weapons/lightning/shafthum.wav", qfalse );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/lightning/shaft.wav", qfalse );

		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.7f, 0 );
		weaponInfo->strogg.firingSound = trap_S_RegisterSound( "sound/weapons/lightning/stroggchainhum.wav", qfalse );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/lightning/stroggchain1.wav", qfalse );
		weaponInfo->strogg.flashSound[1] = trap_S_RegisterSound( "sound/weapons/lightning/stroggchain2.wav", qfalse );
		weaponInfo->strogg.flashSound[2] = trap_S_RegisterSound( "sound/weapons/lightning/stroggchain3.wav", qfalse );
		weaponInfo->strogg.flashSound[3] = trap_S_RegisterSound( "sound/weapons/lightning/stroggchain4.wav", qfalse );
		weaponInfo->strogg.missileRenderfx = trap_S_RegisterSound( "sound/weapons/lightning/stroggchain5.wav", qfalse );
		weaponInfo->strogg.ejectBrassFunc = CG_MachineGunEjectBrass;
		break;

	case WP_RAILGUN:
		weaponInfo->readySound = trap_S_RegisterSound( "sound/weapons/railgun/rg_hum.wav", qfalse );
		MAKERGB( weaponInfo->flashDlightColor, 1, 0.5f, 0 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/railgun/railgf1a.wav", qfalse );
		cgs.media.railExplosionShader = trap_R_RegisterShader( "railExplosion" );
		cgs.media.railRingsShader = trap_R_RegisterShader( "railDisc" );
		cgs.media.railCoreShader = trap_R_RegisterShader( "railCore" );

		MAKERGB( weaponInfo->earth.flashDlightColor, 1, 1, 1 );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/railgun/m82.wav", qfalse );
		weaponInfo->earth.missileSound = trap_S_RegisterSound( "sound/weapons/plasma/null.wav", qfalse );

		weaponInfo->strogg.readySound = trap_S_RegisterSound( "sound/weapons/railgun/stroggrail_hum.wav", qfalse );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/railgun/stroggrail.wav", qfalse );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 1, 0.5f, 0 );
		cgs.media.stroggRailPartsModel = trap_R_RegisterModel( "models/weapons2/railgun/railgunstrogg_parts.md3" );
		break;

	case WP_PLASMAGUN:
		weaponInfo->missileSound = trap_S_RegisterSound( "sound/weapons/plasma/lasfly.wav", qfalse );
		MAKERGB( weaponInfo->flashDlightColor, 0.6f, 1.0f, 1.0f );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/plasma/hyprbf1a.wav", qfalse );
		cgs.media.plasmaExplosionShader = trap_R_RegisterShader( "plasmaExplosion" );

		MAKERGB( weaponInfo->earth.flashDlightColor, 1, 0.3f, 0 );
		weaponInfo->earth.readySound = trap_S_RegisterSound( "sound/weapons/flamethrower/ft_hum.wav", qfalse );
		weaponInfo->earth.firingSound = trap_S_RegisterSound( "sound/weapons/flamethrower/fireloop.wav", qfalse );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/flamethrower/ft_fire.wav", qfalse );
		cgs.media.flameStreamModel = trap_R_RegisterModel( "models/weaphits/napalm/flamestream.md3" );
		cgs.media.flameStreamFlareModel = trap_R_RegisterModel( "models/weaphits/napalm/flamestream_flare.md3" );
		cgs.media.onFireViewShader = trap_R_RegisterShader( "onfire2" );
		cgs.media.onFireShader = trap_R_RegisterShader( "onfire" );
		cgs.media.flameShader[0] = trap_R_RegisterShader( "flame1" );
		cgs.media.flameShader[1] = trap_R_RegisterShader( "flame2" );
		cgs.media.flameShader[2] = trap_R_RegisterShader( "flame3" );
		cgs.media.flameShader[3] = trap_R_RegisterShader( "flame4" );
		cgs.media.flameShader[4] = trap_R_RegisterShader( "flame5" );
		cgs.media.flameShader[5] = trap_R_RegisterShader( "flame6" );
		cgs.media.flameShader[6] = trap_R_RegisterShader( "flame7" );
		cgs.media.flameShader[7] = trap_R_RegisterShader( "flame8" );
		cgs.media.flameShader[8] = trap_R_RegisterShader( "flame9" );
		cgs.media.flameShader[9] = trap_R_RegisterShader( "flame10" );
		cgs.media.flameShader[10] = trap_R_RegisterShader( "flame11" );
		cgs.media.flameShader[11] = trap_R_RegisterShader( "flame12" );
		cgs.media.flameShader[12] = trap_R_RegisterShader( "flame13" );
		cgs.media.flameShader[13] = trap_R_RegisterShader( "flame14" );
		cgs.media.flameShader[14] = trap_R_RegisterShader( "flame15" );
		cgs.media.flameShader[15] = trap_R_RegisterShader( "flame16" );
		cgs.media.flameShader[16] = trap_R_RegisterShader( "flame17" );
		cgs.media.flameShader[17] = trap_R_RegisterShader( "flame18" );
		cgs.media.flameShader[18] = trap_R_RegisterShader( "flame19" );
		cgs.media.flameShader[19] = trap_R_RegisterShader( "flame20" );
		cgs.media.flameShader[20] = trap_R_RegisterShader( "flame21" );
		cgs.media.flameShader[21] = trap_R_RegisterShader( "flame22" );
		cgs.media.flameShader[22] = trap_R_RegisterShader( "flame23" );
		cgs.media.flameShader[23] = trap_R_RegisterShader( "flame24" );
		cgs.media.flameShader[24] = trap_R_RegisterShader( "flame25" );
		cgs.media.flameShader[25] = trap_R_RegisterShader( "flame26" );
		cgs.media.flameShader[26] = trap_R_RegisterShader( "flame27" );
		cgs.media.flameShader[27] = trap_R_RegisterShader( "flame28" );
		cgs.media.flameShader[28] = trap_R_RegisterShader( "flame29" );
		cgs.media.flameShader[29] = trap_R_RegisterShader( "flame30" );

		weaponInfo->doom.missileModel = cgs.media.doomPlasmaModel[0];
		MAKERGB( weaponInfo->doom.flashDlightColor, 0, 0, 1 );
		cgs.media.doomPlasmaExplosionShader[0] = trap_R_RegisterShader( "doomplasmaExplosion" );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/plasma/doomplasma.wav", qfalse );
		weaponInfo->doom.missileDlight = 250;
		MAKERGB( weaponInfo->doom.missileDlightColor, 0, 0, 1 );
		weaponInfo->doom.missileDlight2 = 120;
		MAKERGB( weaponInfo->doom.missileDlightColor2, 0, 0, 0.7f );

		weaponInfo->slip.missileModel = trap_R_RegisterModel( "models/weaphits/nail/nail.md3" );
		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/plasma/slipsupernailgun.wav", qfalse );
		weaponInfo->slip.missileRenderfx = 1;
		MAKERGB( weaponInfo->slip.flashDlightColor, 1, 1, 0 );

		weaponInfo->strogg.missileSound = trap_S_RegisterSound( "sound/weapons/plasma/lasfly2.wav", qfalse );
		weaponInfo->strogg.firingSound = trap_S_RegisterSound( "sound/weapons/plasma/strogghyperhum.wav", qfalse );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/plasma/strogghyper.wav", qfalse );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/weaphits/blasterbolt/blasterbolt.md3" );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 0.7f, 0.7f, 0 );
		weaponInfo->strogg.missileDlight = 200;
		MAKERGB( weaponInfo->strogg.missileDlightColor, 0.6f, 0.3f, 0 );
		break;

	case WP_BFG:
		weaponInfo->readySound = trap_S_RegisterSound( "sound/weapons/bfg/bfg_hum.wav", qfalse );
		MAKERGB( weaponInfo->flashDlightColor, 0.3f, 0.7f, 0.3f );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/bfg/bfg_fire.wav", qfalse );
		cgs.media.bfgExplosionShader = trap_R_RegisterShader( "bfgExplosion" );
		weaponInfo->missileModel = trap_R_RegisterModel( "models/weaphits/bfg.md3" );
		weaponInfo->missileSound = trap_S_RegisterSound( "sound/weapons/rocket/rockfly.wav", qfalse );
		weaponInfo->missileDlight = 375;
		MAKERGB( weaponInfo->missileDlightColor, 0, 0.75f, 0.1f );

		MAKERGB( weaponInfo->earth.flashDlightColor, 0.7f, 0.7f, 0.7f );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/bfg/dualgats.wav", qfalse );

		weaponInfo->doom.missileModel = trap_R_RegisterModel( "models/weaphits/bfg9000/doombfgball.md3" );
		weaponInfo->doom.missileSound = trap_S_RegisterSound( "sound/weapons/bfg/bfgfly.wav", qfalse );
		cgs.media.doomBfgHitModel = trap_R_RegisterModel( "models/weaphits/bfg9000/doombfghit.md3" );
		weaponInfo->doom.readySound = trap_S_RegisterSound( "sound/weapons/bfg/doombfg_hum.wav", qfalse );
		cgs.media.doomBfgExplosionShader = trap_R_RegisterShader( "doombfgExplosion" );
		cgs.media.doomBfgFlashModel = trap_R_RegisterModel( "models/weaphits/bfg9000/bfg_flash.md3" );
		MAKERGB( weaponInfo->doom.flashDlightColor, 0, 1, 0 );
		weaponInfo->doom.missileDlight = 375;
		MAKERGB( weaponInfo->doom.missileDlightColor, 0, 0.7f, 0 );
		weaponInfo->doom.missileDlight2 = 250;
		MAKERGB( weaponInfo->doom.missileDlightColor2, 0, 0.5f, 0 );
		cgs.media.doomBfgChargeSound = trap_S_RegisterSound( "sound/weapons/bfg/doombfg_charge.wav", qfalse );
		weaponInfo->doom.readySound = trap_S_RegisterSound( "sound/weapons/bfg/bfg_hum.wav", qfalse );

		weaponInfo->strogg.readySound = trap_S_RegisterSound( "sound/weapons/bfg/stroggbfg_hum.wav", qfalse );
		cgs.media.bfgLaserShader = trap_R_RegisterShader( "bfgLaser" );
		cgs.media.stroggBfgExplosionShader = trap_R_RegisterShader( "stroggbfgExplosion" );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 0.3f, 1, 0.3f );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/weaphits/bfg10k/bfgball.md3" );
		weaponInfo->strogg.missileSound = trap_S_RegisterSound( "sound/weapons/bfg/stroggbfg_fly.wav", qfalse );
		weaponInfo->strogg.missileDlight = 375;
		MAKERGB( weaponInfo->strogg.missileDlightColor, 0, 0.7f, 0 );
		weaponInfo->strogg.missileDlight2 = 250;
		MAKERGB( weaponInfo->strogg.missileDlightColor2, 0, 0.5f, 0 );
		break;

	case WP_GRAPPLING_HOOK:
		cgs.media.grappleCableShader = trap_R_RegisterShader( "grappleCable" );
		weaponInfo->missileModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hook.md3" );
		weaponInfo->missileTrailFunc = CG_GrappleTrail;
		weaponInfo->wiTrailTime = 2000;
		weaponInfo->trailRadius = 64;
		weaponInfo->firingSound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_pull.wav", qfalse );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/grapple/grapple_fire.wav", qfalse );
		weaponInfo->readySound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_hum.wav", qfalse );

		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grapple/grapple_fire.wav", qfalse );
		weaponInfo->earth.firingSound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_pull.wav", qfalse );
		weaponInfo->earth.missileModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hook.md3" );
		weaponInfo->earth.missileTrailFunc = CG_GrappleTrail;
		weaponInfo->earth.readySound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_hum.wav", qfalse );

		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grapple/grapple_fire.wav", qfalse );
		weaponInfo->doom.firingSound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_pull.wav", qfalse );
		weaponInfo->doom.missileModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hook.md3" );
		weaponInfo->doom.missileTrailFunc = CG_GrappleTrail;
		weaponInfo->doom.readySound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_hum.wav", qfalse );

		weaponInfo->slip.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grapple/grapple_fire.wav", qfalse );
		weaponInfo->slip.firingSound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_pull.wav", qfalse );
		weaponInfo->slip.missileModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hook.md3" );
		weaponInfo->slip.missileTrailFunc = CG_GrappleTrail;
		weaponInfo->slip.readySound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_hum.wav", qfalse );

		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grapple/grapple_fire.wav", qfalse );
		weaponInfo->strogg.firingSound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_pull.wav", qfalse );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hook.md3" );
		weaponInfo->strogg.missileTrailFunc = CG_GrappleTrail;
		weaponInfo->strogg.readySound = trap_S_RegisterSound( "sound/weapons/grapple/grapple_hum.wav", qfalse );
		break;

	case WP_PISTOL:
		MAKERGB( weaponInfo->doom.flashDlightColor, 0.6f, 0.6f, 0.6f );
		weaponInfo->doom.flashSound[0] = trap_S_RegisterSound( "sound/weapons/pistol/doomfire.wav", qfalse );
		weaponInfo->strogg.missileSound = trap_S_RegisterSound( "sound/weapons/plasma/lasfly2.wav", qfalse );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/weaphits/blasterbolt/blasterbolt.md3" );
		MAKERGB( weaponInfo->strogg.flashDlightColor, 0.7f, 0.7f, 0 );
		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/pistol/stroggfire.wav", qfalse );
		cgs.media.stroggBlasterExpSound = trap_S_RegisterSound( "sound/weapons/pistol/stroggexplode.wav", qfalse );
		weaponInfo->strogg.missileDlight = 200;
		MAKERGB( weaponInfo->strogg.missileDlightColor, 0.6f, 0.3f, 0 );
		MAKERGB( weaponInfo->earth.flashDlightColor, 0.5f, 0.5f, 0.5f );
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/pistol/luger.wav", qfalse );
		break;

	case WP_HANDGRENADES:
		weaponInfo->earth.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenades/throw.wav", qfalse );
		weaponInfo->earth.missileModel = trap_R_RegisterModel( "models/ammo/earthhg.md3" );
		weaponInfo->wiTrailTime = 100;
		weaponInfo->trailRadius = 32;
		cgs.media.grenadeExplosionShader = trap_R_RegisterShader( "grenadeExplosion" );

		weaponInfo->strogg.flashSound[0] = trap_S_RegisterSound( "sound/weapons/grenades/throw.wav", qfalse );
		cgs.media.handGrenadeExpSound = trap_S_RegisterSound( "sound/weapons/grenades/explode.wav", qfalse );
		cgs.media.handGrenadeFireSound = trap_S_RegisterSound( "sound/weapons/grenades/fire.wav", qfalse );
		cgs.media.handGrenadeTickSound = trap_S_RegisterSound( "sound/weapons/grenades/tick.wav", qfalse );
		weaponInfo->strogg.missileModel = trap_R_RegisterModel( "models/ammo/q2nade.md3" );
		weaponInfo->strogg.missileTrailFunc = CG_StroggGrenadeTrail;
		weaponInfo->wiTrailTime = 100;
		weaponInfo->trailRadius = 32;
		cgs.media.grenadeExplosionShader = trap_R_RegisterShader( "grenadeExplosion" );
		break;

	default:
		MAKERGB( weaponInfo->flashDlightColor, 1, 1, 1 );
		weaponInfo->flashSound[0] = trap_S_RegisterSound( "sound/weapons/rocket/rocklf1a.wav", qfalse );
		break;
	}
}

/*
=================
CG_RegisterItemVisuals

The server says this item is used on this level
=================
*/
void CG_RegisterItemVisuals( int itemNum ) {
	itemInfo_t		*itemInfo;
	gitem_t			*item;
	int				i;
	char			name[MAX_QPATH];

	if ( itemNum < 0 || itemNum >= bg_numItems ) {
		CG_Error( "CG_RegisterItemVisuals: itemNum %d out of range [0-%d]", itemNum, bg_numItems - 1 );
	}

	itemInfo = &cg_items[ itemNum ];
	if ( itemInfo->registered ) {
		return;
	}

	item = &bg_itemlist[ itemNum ];

	memset( itemInfo, 0, sizeof( itemInfo ) );
	itemInfo->registered = qtrue;

	itemInfo->models[0] = trap_R_RegisterModel( item->world_model[0] );

	for ( i = 2; i < 10; i++ ) {
		if ( item->world_model[i] ) {
			itemInfo->models[i] = trap_R_RegisterModel( item->world_model[i] );
		}
	}

	itemInfo->icon = trap_R_RegisterShader( item->icon );

	if ( item->giType == IT_WEAPON ) {
		CG_RegisterWeapon( item->giTag );
	}

	//
	// powerups have an accompanying ring or sphere
	//
	if ( item->giType == IT_POWERUP || item->giType == IT_HEALTH ||
		item->giType == IT_ARMOR || item->giType == IT_HOLDABLE ) {
		if ( item->world_model[1] ) {
			itemInfo->models[1] = trap_R_RegisterModel( item->world_model[1] );
		}
	}
}


/*
========================================================================================

VIEW WEAPON

========================================================================================
*/

/*
=================
CG_MapTorsoToWeaponFrame

=================
*/
static int CG_MapTorsoToWeaponFrame( clientInfo_t *ci, int frame ) {

	// change weapon
	if ( frame >= ci->animations[TORSO_DROP].firstFrame
		&& frame < ci->animations[TORSO_DROP].firstFrame + 9 ) {
		return frame - ci->animations[TORSO_DROP].firstFrame + 6;
	}

	// stand attack
	if ( frame >= ci->animations[TORSO_ATTACK].firstFrame
		&& frame < ci->animations[TORSO_ATTACK].firstFrame + 6 ) {
		return 1 + frame - ci->animations[TORSO_ATTACK].firstFrame;
	}

	// stand attack 2
	if ( frame >= ci->animations[TORSO_ATTACK2].firstFrame
		&& frame < ci->animations[TORSO_ATTACK2].firstFrame + 6 ) {
		return 1 + frame - ci->animations[TORSO_ATTACK2].firstFrame;
	}

	return 0;
}


/*
==============
CG_CalculateWeaponPosition
==============
*/
static void CG_CalculateWeaponPosition( vec3_t origin, vec3_t angles ) {
	float	scale;
	int		delta;
	float	fracsin;

	VectorCopy( cg.refdef.vieworg, origin );
	VectorCopy( cg.refdefViewAngles, angles );

	// on odd legs, invert some angles
	if ( cg.bobcycle & 1 ) {
		scale = -cg.xyspeed;
	} else {
		scale = cg.xyspeed;
	}

	// gun angles from bobbing
	angles[ROLL] += scale * cg.bobfracsin * 0.005;
	angles[YAW] += scale * cg.bobfracsin * 0.01;
	angles[PITCH] += cg.xyspeed * cg.bobfracsin * 0.005;

	// drop the weapon when landing
	delta = cg.time - cg.landTime;
	if ( delta < LAND_DEFLECT_TIME ) {
		origin[2] += cg.landChange*0.25 * delta / LAND_DEFLECT_TIME;
	} else if ( delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME ) {
		origin[2] += cg.landChange*0.25 *
			(LAND_DEFLECT_TIME + LAND_RETURN_TIME - delta) / LAND_RETURN_TIME;
	}

#if 0
	// drop the weapon when stair climbing
	delta = cg.time - cg.stepTime;
	if ( delta < STEP_TIME/2 ) {
		origin[2] -= cg.stepChange*0.25 * delta / (STEP_TIME/2);
	} else if ( delta < STEP_TIME ) {
		origin[2] -= cg.stepChange*0.25 * (STEP_TIME - delta) / (STEP_TIME/2);
	}
#endif

	// idle drift
	scale = cg.xyspeed + 40;
	fracsin = sin( cg.time * 0.001 );
	angles[ROLL] += scale * fracsin * 0.01;
	angles[YAW] += scale * fracsin * 0.01;
	angles[PITCH] += scale * fracsin * 0.01;
}

/*
======================
CG_LaserBeam
======================
*/
static void CG_LaserBeam( centity_t *cent, vec3_t origin ) {
	refEntity_t		beam;
	int				i;
	vec3_t			dir;
	vec3_t			start;
	float			frac;
	float			step;
	float			segLen;
	float			len;
	vec3_t			endPoint;
	vec3_t			viewVec;
	float			dist;
	vec3_t			end;
	vec3_t			mins;
	vec3_t			maxs;
	float			offset;
	vec3_t			soundOrg;
	float			side;
	trace_t			trace;
	vec3_t			viewAngles;
	vec3_t			muzzlePoint;

	if ( cent->currentState.weapon != WP_RAILGUN ) {
		return;
	}

	mins[0] = cent->currentState.time2 * -1;
	mins[1] = cent->currentState.time2 * -1;
	mins[2] = cent->currentState.time2 * -1;
	maxs[0] = cent->currentState.time2;
	maxs[1] = cent->currentState.time2;
	maxs[2] = cent->currentState.time2;

	AngleVectors( cent->currentState.angles, forward, right, up );
	VectorCopy( origin, muzzle );
	VectorCopy( origin, muzzlePoint );
	VectorMA( muzzle, 8192, forward, end );
	CG_Trace( &trace, muzzle, mins, maxs, end, cent->currentState.number, MASK_SHOT );
	VectorCopy( trace.endpos, endPoint );
	VectorCopy( origin, start );

	VectorSubtract( endPoint, start, dir );
	len = VectorNormalize( dir );

	VectorSubtract( cg.refdef.vieworg, start, viewVec );
	vectoangles( viewVec, viewAngles );
	dist = VectorLength( viewVec );
	side = cos( viewAngles[1] ) * dist;
	if ( dist != 0.0f && dist >= side ) {
		offset = sqrt( dist * dist - side * side );
	} else {
		offset = 0;
	}
	VectorMA( start, offset, forward, soundOrg );

	trap_S_AddLoopingSound( cent->currentState.number, start, vec3_origin, cgs.media.laserHumSound );

	segLen = 10.0f;
	memset( &beam, 0, sizeof( beam ) );

	switch ( cent->currentState.time ) {
	case 0:
		beam.shaderRGBA[0] = 191;
		beam.shaderRGBA[1] = 0;
		beam.shaderRGBA[2] = 0;
		break;
	case 1:
		beam.shaderRGBA[0] = 0;
		beam.shaderRGBA[1] = 0;
		beam.shaderRGBA[2] = 191;
		break;
	case 2:
		beam.shaderRGBA[0] = 0;
		beam.shaderRGBA[1] = 191;
		beam.shaderRGBA[2] = 0;
		break;
	case 3:
		beam.shaderRGBA[0] = 191;
		beam.shaderRGBA[1] = 191;
		beam.shaderRGBA[2] = 0;
		break;
	}
	beam.shaderRGBA[3] = 255;

	VectorCopy( start, beam.origin );
	VectorCopy( endPoint, beam.oldorigin );

	frac = ( len / segLen ) / ( (int)( len / segLen ) + 1 );
	step = segLen * frac;

	for ( i = 0; i < len / segLen; i++ ) {
		beam.hModel = cgs.media.laserModel;
		beam.renderfx = RF_NOSHADOW;
		beam.origin[0] = start[0] + dir[0] * ( i * step );
		beam.origin[1] = start[1] + dir[1] * ( i * step );
		beam.origin[2] = start[2] + dir[2] * ( i * step );

		VectorCopy( dir, beam.axis[0] );
		VectorCopy( right, beam.axis[1] );
		VectorCopy( up, beam.axis[2] );
		VectorScale( beam.axis[0], frac, beam.axis[0] );
		VectorScale( beam.axis[1], cent->currentState.time2, beam.axis[1] );
		VectorScale( beam.axis[2], cent->currentState.time2, beam.axis[2] );

		trap_R_AddRefEntityToScene( &beam );
	}
}

/*
======================
CG_EarthFlame
======================
*/
static void CG_EarthFlame( centity_t *cent, vec3_t origin ) {
	int				i;
	vec3_t			pos;
	vec3_t			dir;
	vec3_t			start;
	refEntity_t		flame;
	int				flip;
	float			len;
	vec3_t			endPoint;
	vec3_t			end;
	vec3_t			mins;
	vec3_t			maxs;
	float			scale;
	vec3_t			muzzlePoint;
	trace_t			trace;
	float			dist;
	clientInfo_t	*ci;
	int				unused;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cent->currentState.weapon != WP_PLASMAGUN ) {
		return;
	}

	mins[0] = -2;
	mins[1] = -2;
	mins[2] = -2;
	maxs[0] = 2;
	maxs[1] = 2;
	maxs[2] = 2;
	flip = 1;
	unused = 1;

	if ( cent->currentState.eType == ET_EARTH_SHOOTER ) {
		AngleVectors( cent->currentState.angles, forward, right, up );
		VectorCopy( origin, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, 132, forward, end );
		CG_Trace( &trace, muzzle, mins, maxs, end, cent->currentState.number, MASK_SHOT | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( origin, start );
	} else if ( cent->currentState.clientNum == cg.snap->ps.clientNum && cg_nopredictflame.integer == 1 ) {
		AngleVectors( cg.snap->ps.viewangles, forward, right, up );
		VectorCopy( cg.snap->ps.origin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, -8, 0, muzzlePoint );
		VectorMA( muzzlePoint, -8, forward, muzzlePoint );
		VectorMA( muzzlePoint, 132, forward, end );
		CG_Trace( &trace, muzzlePoint, mins, maxs, end, cg.snap->ps.clientNum, MASK_SHOT | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( muzzlePoint, start );
	} else {
		AngleVectors( cent->lerpAngles, forward, right, up );
		VectorCopy( cent->lerpOrigin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, -8, 0, muzzle );
		VectorMA( muzzle, -8, forward, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, 132, forward, end );
		CG_Trace( &trace, muzzle, mins, maxs, end, cent->currentState.number, MASK_SHOT | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( origin, start );
	}

	if ( CG_PointContents( start, -1 ) & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		ci->weaponInWater = 1;
		return;
	} else {
		ci->weaponInWater = 0;
	}

	VectorSubtract( endPoint, start, dir );
	dist = VectorNormalize( dir );
	len = dist;

	memset( &flame, 0, sizeof( flame ) );
	flame.hModel = cgs.media.flameStreamModel;
	VectorCopy( start, flame.origin );
	VectorCopy( endPoint, flame.oldorigin );
	scale = len / 132.0f;

	VectorCopy( dir, flame.axis[0] );
	VectorCopy( right, flame.axis[1] );
	VectorCopy( up, flame.axis[2] );
	VectorScale( flame.axis[0], scale, flame.axis[0] );

	trap_R_AddRefEntityToScene( &flame );

	if ( trace.fraction < 1.0f ) {
		VectorSubtract( flame.oldorigin, flame.origin, dir );
		VectorNormalize( dir );

		memset( &flame, 0, sizeof( flame ) );
		flame.hModel = cgs.media.flameStreamFlareModel;
		VectorCopy( trace.endpos, flame.origin );
		VectorCopy( dir, flame.axis[0] );
		VectorCopy( right, flame.axis[1] );
		VectorCopy( up, flame.axis[2] );
		RotateAroundDirection( flame.axis, crandom() * 10 );
		VectorScale( flame.axis[1], ( ( 132.0f - len ) / 132.0f ) + 0.5f, flame.axis[1] );
		VectorScale( flame.axis[2], ( ( 132.0f - len ) / 132.0f ) + 0.5f, flame.axis[2] );
		trap_R_AddRefEntityToScene( &flame );
	}

	for ( i = 0; i < len / 20.0f; i++ ) {
		flip *= -1;
		VectorMA( start, i * 20, dir, pos );

		if ( cg_dlightFlame.integer == 1 ) {
			if ( flip == 1 ) {
				CG_AddDLight( pos, ( i * 10 / 2 ) + 40 + ( rand() & 31 ), 0.6f, 0.4f, 0 );
			}
		}
		if ( cg_dlightLightning.integer >= 2 ) {
			CG_AddDLight( pos, ( i * 10 / 2 ) + 20 + ( rand() & 31 ), 0.5f, 0.3f, 0 );
		}
	}
}

/*
======================
CG_LightningBolt
======================
*/
static void CG_LightningBolt( centity_t *cent, vec3_t origin ) {
	refEntity_t	beam;
	vec3_t		muzzlePoint;
	trace_t		trace;
	vec3_t		end;
	vec3_t		start;
	vec3_t		endPoint;

	if ( cent->currentState.weapon != WP_LIGHTNING ) {
		return;
	}

	memset( &beam, 0, sizeof( beam ) );

	if ( cent->currentState.eType == ET_SHOOTER ) {
		AngleVectors( cent->currentState.angles, forward, right, up );
		VectorCopy( origin, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzlePoint, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzlePoint, vec3_origin, vec3_origin, end, cent->currentState.number, MASK_SHOT );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( muzzlePoint, start );
	} else if ( cent->currentState.clientNum == cg.snap->ps.clientNum && cg_nopredictlightning.integer == 1 ) {
		AngleVectors( cg.snap->ps.viewangles, forward, right, up );
		VectorCopy( cg.snap->ps.origin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzlePoint );
		VectorMA( muzzlePoint, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzlePoint, vec3_origin, vec3_origin, end, cg.snap->ps.clientNum, MASK_SHOT );
		VectorCopy( trace.endpos, endPoint );
		VectorMA( muzzlePoint, -8, up, start );
	} else if ( cent->currentState.number == cg.predictedPlayerState.clientNum && cg_trueLightning.value ) {
		int		k;
		vec3_t	angle;

		for ( k = 0; k < 3; k++ ) {
			float	a;

			a = cent->lerpAngles[k] - cg.predictedPlayerState.viewangles[k];
			if ( a > 180 ) {
				a -= 360;
			}
			if ( a < -180 ) {
				a += 360;
			}
			angle[k] = cg.predictedPlayerState.viewangles[k] + a * ( 1.0 - cg_trueLightning.value );
			if ( angle[k] < 0 ) {
				angle[k] += 360;
			}
			if ( angle[k] > 360 ) {
				angle[k] -= 360;
			}
		}

		AngleVectors( cg.predictedPlayerState.viewangles, forward, right, up );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzlePoint );
		VectorCopy( cent->lerpOrigin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzle, vec3_origin, vec3_origin, end, cg.predictedPlayerState.clientNum, MASK_SHOT );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( origin, start );
	} else {
		AngleVectors( cent->lerpAngles, forward, right, up );
		VectorCopy( cent->lerpOrigin, muzzle );
		CG_CalcMuzzlePoint2( cent, forward, right, up, 0, 0, muzzle );
		VectorCopy( origin, muzzlePoint );
		VectorMA( muzzle, LIGHTNING_RANGE, forward, end );
		CG_Trace( &trace, muzzle, vec3_origin, vec3_origin, end, cent->currentState.number, MASK_SHOT );
		VectorCopy( trace.endpos, endPoint );
		VectorCopy( origin, start );
	}

	VectorCopy( start, beam.origin );
	VectorCopy( endPoint, beam.oldorigin );

	beam.reType = RT_LIGHTNING;
	beam.customShader = cgs.media.lightningShader;
	trap_R_AddRefEntityToScene( &beam );

	// add the impact flare if it hit something
	if ( trace.fraction < 1.0 ) {
		vec3_t	angles;
		vec3_t	dir;

		VectorSubtract( beam.oldorigin, beam.origin, dir );
		VectorNormalize( dir );

		memset( &beam, 0, sizeof( beam ) );
		beam.hModel = cgs.media.lightningExplosionModel;

		VectorMA( trace.endpos, -16, dir, beam.origin );

		// make a random orientation
		angles[0] = rand() % 360;
		angles[1] = rand() % 360;
		angles[2] = rand() % 360;
		AnglesToAxis( angles, beam.axis );
		trap_R_AddRefEntityToScene( &beam );
	}
}

/*
======================
CG_RailBeam
======================
*/
static void CG_RailBeam( centity_t *cent, vec3_t origin ) {
	clientInfo_t	*ci;

	if ( cent->currentState.weapon != WP_RAILGUN ) {
		return;
	}
	if ( !cent->pe.railgunFlash ) {
		return;
	}

	cent->pe.railgunFlash = qtrue;
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	if ( cg_oldRail.integer ) {
		CG_RailTrail( ci, origin, cent->pe.railgunImpact, &cent->currentState );
	} else {
		CG_RailTrailNew( ci, origin, cent->pe.railgunImpact, &cent->currentState );
	}
}

/*
===============
CG_MachinegunSpinAngle
===============
*/
#define		SPIN_SPEED	0.9
#define		COAST_TIME	1000
static float CG_MachinegunSpinAngle( centity_t *cent ) {
	int		delta;
	float	angle;
	float	speed;

	delta = cg.time - cent->pe.barrelTime;
	if ( cent->pe.barrelSpinning ) {
		angle = cent->pe.barrelAngle + delta * SPIN_SPEED;
	} else {
		if ( delta > COAST_TIME ) {
			delta = COAST_TIME;
		}

		speed = 0.5 * ( SPIN_SPEED + (float)( COAST_TIME - delta ) / COAST_TIME );
		angle = cent->pe.barrelAngle + delta * speed;
	}

	if ( cent->pe.barrelSpinning == !( cent->currentState.eFlags & EF_FIRING ) ) {
		cent->pe.barrelTime = cg.time;
		cent->pe.barrelAngle = AngleMod( angle );
		cent->pe.barrelSpinning = !!( cent->currentState.eFlags & EF_FIRING );
	}

	return angle;
}

/*
===============
CG_StroggChaingunSpinAngle
===============
*/
static float CG_StroggChaingunSpinAngle( centity_t *cent ) {
	clientInfo_t	*ci;
	float			spinSpeed;
	float			angle;
	float			speed;
	float			delta;

	spinSpeed = 0;
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	delta = cg.time - cent->pe.barrelTime;

	if ( ci->genTime ) {
		if ( ci->genTime <= 5 ) {
			if ( ci->barrelSpinStarted != 1 ) {
				trap_S_StartSound( NULL, cent->currentState.number, CHAN_WEAPON, cgs.media.stroggChainSpinUpSound );
				ci->barrelSpinStarted = 1;
			}
			spinSpeed = 0.6f;
			cent->pe.barrelSpinning = qtrue;
		} else if ( ci->genTime <= 9 ) {
			if ( cent->currentState.eFlags & EF_FIRING ) {
				spinSpeed = 1.2f;
			} else {
				spinSpeed = 0.6f;
			}
			cent->pe.barrelSpinning = qtrue;
		} else if ( ci->genTime <= 15 ) {
			spinSpeed = 1.8f;
			cent->pe.barrelSpinning = qtrue;
		} else if ( !ci->genTime && ci->genTime2 == 9 ) {
			spinSpeed = 0.5 * ( 1.2f + ( 200.0f - delta ) / 200.0f );
			if ( delta > 200.0f ) {
				delta = 200.0f;
			}
			cent->pe.barrelSpinning = qfalse;
		} else if ( ci->genTime >= 16 ) {
			if ( delta > 1100.0f ) {
				delta = 1100.0f;
			}
			spinSpeed = 0.5 * ( 1.8f + ( (float)ci->barrelSpinDownTime - delta ) / (float)ci->barrelSpinDownTime );
			cent->pe.barrelSpinning = qfalse;
		}

		speed = spinSpeed;
		angle = cent->pe.barrelAngle + delta * speed;
		if ( speed <= 0.0f ) {
			cent->pe.barrelAngle = angle;
		}

		if ( ci->genTime >= 16 && ci->barrelSpinDown != 1 ) {
			cent->pe.barrelTime = cg.time;
			cent->pe.barrelAngle = AngleMod( angle );
			ci->barrelSpinDownTime = 1100 - ( ci->genTime * 100 - 1600 );
			ci->barrelSpinDown = 1;
			trap_S_StartSound( NULL, cent->currentState.number, CHAN_WEAPON, cgs.media.stroggChainSpinDownSound );
		}
	} else {
		spinSpeed = 0;
		cent->pe.barrelSpinning = qfalse;
		ci->barrelSpinDown = 0;
		ci->barrelSpinStarted = 0;
		speed = spinSpeed;
		angle = cent->pe.barrelAngle + delta * speed;
	}

	return angle;
}

/*
===============
CG_StroggHyperblasterSpinAngle
===============
*/
static float CG_StroggHyperblasterSpinAngle( centity_t *cent ) {
	clientInfo_t	*ci;
	float			angle;
	float			spinSpeed;
	float			speed;
	float			delta;

	spinSpeed = 0;
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	delta = cg.time - cent->pe.barrelTime;

	if ( ci->genTime ) {
		if ( ci->genTime >= 7 && ci->barrelSpinDown != 1 ) {
			cent->pe.barrelTime = cg.time;
			cent->pe.barrelAngle = ci->barrelStopAngle;
			ci->barrelSpinDownTime = 1300 - ( ci->genTime * 100 - 600 );
			ci->barrelSpinDown = 1;
			trap_S_StartSound( NULL, cent->currentState.number, CHAN_WEAPON, cgs.media.stroggHyperSpinDownSound );
		}

		if ( ci->genTime <= 6 ) {
			spinSpeed = 0.9f;
			cent->pe.barrelSpinning = qtrue;
		} else if ( ci->genTime >= 7 ) {
			if ( delta > 1100.0f ) {
				delta = 1100.0f;
			}
			spinSpeed = 0.5 * ( 0.9f + ( (float)ci->barrelSpinDownTime - delta ) / (float)ci->barrelSpinDownTime );
			cent->pe.barrelSpinning = qfalse;
		}

		speed = spinSpeed;
		angle = cent->pe.barrelAngle + delta * speed;
		ci->barrelStopAngle = angle;
	} else {
		if ( ci->barrelStopAngle < 90 ) {
			ci->barrelStopAngle += 360;
		}
		if ( ci->barrelStopAngle % 90 > 0 ) {
			spinSpeed = -1;
		} else {
			spinSpeed = 0;
		}
		cent->pe.barrelSpinning = qfalse;
		ci->barrelSpinDown = 0;
		cent->pe.barrelAngle = ci->barrelStopAngle;
		speed = spinSpeed;
		angle = cent->pe.barrelAngle + speed;
		ci->barrelStopAngle = angle;
	}

	return angle;
}

/*
========================
CG_AddWeaponWithPowerups
========================
*/
static void CG_AddWeaponWithPowerups( refEntity_t *gun, int powerups, centity_t *cent, int leftHanded ) {
	clientInfo_t	*ci;
	int				remaining;
	float			frac;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	// add powerup effects
	if ( powerups & ( 1 << PW_INVIS ) ) {
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			remaining = cgs.clientinfo[ cent->currentState.clientNum ].invisFadeTime - cg.time;
			if ( remaining <= 8000 && remaining >= 6001 ) {
				if ( !cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime ) {
					cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime = cg.time + 2000;
				}
				frac = (float)( cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime - cg.time ) /
					(float)( cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime - ( cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime - 2000 ) );
				gun->customShader = cgs.media.invisEarthShader;
				if ( frac < 0.0f ) {
					frac = 0;
				}
				gun->shaderRGBA[0] = 255 * frac;
				gun->shaderRGBA[1] = 255 * frac;
				gun->shaderRGBA[2] = 255 * frac;
				gun->shaderRGBA[3] = 255 * frac * 0.33f;
			}
			if ( remaining <= 6000 && remaining >= 2001 ) {
				cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime = 0;
				gun->customShader = cgs.media.invisSlipgateShader;
			}
			if ( remaining <= 2000 && remaining >= 1 ) {
				gun->customShader = cgs.media.invisEarthShader;
				if ( !cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime ) {
					cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime = cg.time + 2000;
				}
				frac = 1.0f - ( cg.time - ( cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime / 2000 ) );
				if ( frac > 1.0f ) {
					frac = 1.0f;
				}
				gun->shaderRGBA[0] = 255 * frac;
				gun->shaderRGBA[1] = 255 * frac;
				gun->shaderRGBA[2] = 255 * frac;
				gun->shaderRGBA[3] = 255 * frac * 0.33f;
			}
			if ( remaining <= 0 ) {
				cgs.clientinfo[ cent->currentState.clientNum ].invisFadeStepTime = 0;
				cgs.clientinfo[ cent->currentState.clientNum ].invisFadeTime = cg.time + 8000;
			}
			break;
		case CLASS_DOOM:
			gun->customShader = cgs.media.invisDoomShader;
			break;
		case CLASS_SLIPGATE:
			gun->customShader = cgs.media.invisSlipgateShader;
			break;
		case CLASS_STROGG:
			if ( leftHanded ) {
				gun->customShader = cgs.media.invisStroggLeftShader;
			} else {
				gun->customShader = cgs.media.invisStroggShader;
			}
			break;
		case CLASS_ARENA:
		default:
			gun->customShader = cgs.media.invisShader;
			break;
		}
		trap_R_AddRefEntityToScene( gun );
	} else {
		trap_R_AddRefEntityToScene( gun );

		if ( powerups & ( 1 << PW_BATTLESUIT ) ) {
			switch ( ci->playerClass ) {
			case CLASS_EARTH:
				gun->customShader = cgs.media.invulnWeaponEarthShader;
				break;
			case CLASS_DOOM:
				if ( !cg.snap->ps.powerups[PW_BATTLESUIT] || ( cg.snap->ps.pm_flags & 16384 ) ||
					cg.snap->ps.stats[STAT_PLAYERCLASS] != CLASS_DOOM || cg_testblend.integer ) {
					gun->customShader = cgs.media.invulnWeaponDoomShader;
				}
				break;
			case CLASS_SLIPGATE:
				gun->customShader = cgs.media.invulnWeaponSlipgateShader;
				break;
			case CLASS_STROGG:
				if ( leftHanded ) {
					gun->customShader = cgs.media.invulnWeaponStroggLeftShader;
				} else {
					gun->customShader = cgs.media.invulnWeaponStroggShader;
				}
				break;
			case CLASS_ARENA:
			default:
				gun->customShader = cgs.media.battleWeaponShader;
				break;
			}
			trap_R_AddRefEntityToScene( gun );
		}

		if ( powerups & ( 1 << PW_BERSERKER ) ) {
			if ( cent->berserkTime > cg.time ) {
				if ( leftHanded ) {
					gun->customShader = cgs.media.berserkWeaponLeftShader;
				} else {
					gun->customShader = cgs.media.berserkWeaponShader;
				}
				gun->shaderRGBA[0] = ( (float)( cent->berserkTime - cg.time ) / 30000.0f ) * 255;
				gun->shaderRGBA[1] = ( (float)( cent->berserkTime - cg.time ) / 30000.0f ) * 255;
				gun->shaderRGBA[2] = ( (float)( cent->berserkTime - cg.time ) / 30000.0f ) * 255;
				gun->shaderRGBA[3] = 255;
			}
			trap_R_AddRefEntityToScene( gun );
		}

		if ( powerups & ( 1 << PW_QUAD ) ) {
			switch ( ci->playerClass ) {
			case CLASS_EARTH:
				gun->customShader = cgs.media.quadWeaponEarthShader;
				break;
			case CLASS_DOOM:
				gun->customShader = cgs.media.quadWeaponDoomShader;
				break;
			case CLASS_SLIPGATE:
				gun->customShader = cgs.media.quadWeaponSlipgateShader;
				break;
			case CLASS_STROGG:
				if ( leftHanded ) {
					gun->customShader = cgs.media.quadWeaponStroggLeftShader;
				} else {
					gun->customShader = cgs.media.quadWeaponStroggShader;
				}
				break;
			case CLASS_ARENA:
			default:
				gun->customShader = cgs.media.quadWeaponShader;
				break;
			}
			trap_R_AddRefEntityToScene( gun );
		}
	}
}

/*
=============
CG_AddPlayerWeaponEarth
=============
*/
void CG_AddPlayerWeaponEarth( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team ) {
	refEntity_t		gun;
	refEntity_t		flash;
	weaponInfo_t	*weapon;
	int				weaponNum;
	vec3_t			angles;
	burstFire_t		*bf;
	clientInfo_t	*ci;
	refEntity_t		barrel;
	centity_t		*nonPredictedCent;
	refEntity_t		flash2;
	refEntity_t		barrel2;

	bf = &cg_burstFire[ cent->currentState.clientNum ];
	weaponNum = cent->currentState.weapon;

	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	// add the weapon
	memset( &gun, 0, sizeof( gun ) );
	VectorCopy( parent->lightingOrigin, gun.lightingOrigin );
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx = parent->renderfx;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	if ( cent->currentState.weapon == WP_SHOTGUN || cent->currentState.weapon == WP_BFG ) {
		if ( cgs.gametype >= GT_TEAM ) {
			switch ( ci->team ) {
			case TEAM_BLUE:
				gun.shaderRGBA[0] = 0;
				gun.shaderRGBA[1] = 0;
				gun.shaderRGBA[2] = 255;
				break;
			default:
				gun.shaderRGBA[0] = 255;
				gun.shaderRGBA[1] = 0;
				gun.shaderRGBA[2] = 0;
				break;
			}
		} else {
			int c = CG_GetPlasmaColor( cent->currentState.clientNum );
			if ( c == 0 ) {
				gun.shaderRGBA[0] = 0;
				gun.shaderRGBA[1] = 0;
				gun.shaderRGBA[2] = 0;
			} else {
				gun.shaderRGBA[0] = ci->color2[0] * 255;
				gun.shaderRGBA[1] = ci->color2[1] * 255;
				gun.shaderRGBA[2] = ci->color2[2] * 255;
			}
		}
	} else {
		gun.shaderRGBA[0] = 255;
		gun.shaderRGBA[1] = 255;
		gun.shaderRGBA[2] = 255;
		gun.shaderRGBA[3] = 255;
	}

	if ( cg_gun_frame.integer ) {
		gun.frame = gun.oldframe = cg_gun_frame.integer;
		gun.backlerp = 0;
	} else {
		ci = &cgs.clientinfo[ cent->currentState.clientNum ];
		gun.frame = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.frame );
		gun.oldframe = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.oldFrame );
		gun.backlerp = cent->pe.torso.backlerp;
	}

	if ( team ) {
		gun.hModel = weapon->viewModelEarth[0];
	} else {
		gun.hModel = weapon->thirdModelEarth[0];
	}
	if ( !gun.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}

	cent->pe.lightningFiring = qfalse;
	if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->earth.firingSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->earth.firingSound );
		cent->pe.lightningFiring = qtrue;
	} else if ( weapon->earth.readySound && !( cent->currentState.powerups & ( 1 << PW_FLIGHT ) ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->earth.readySound );
	}

	CG_PositionEntityOnTag( &gun, parent, parent->hModel, "tag_weapon" );
	CG_AddWeaponWithPowerups( &gun, cent->currentState.powerups, cent, 0 );

	// add the spinning barrel
	if ( earthHasBarrel[weaponNum] ) {
		memset( &barrel, 0, sizeof( barrel ) );
		VectorCopy( parent->lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = parent->shadowPlane;
		barrel.renderfx = parent->renderfx;

		barrel.hModel = weapon->barrelModelEarth;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		if ( cent->currentState.weapon != WP_ROCKET_LAUNCHER ) {
			angles[ROLL] = CG_MachinegunSpinAngle( cent );
		} else {
			angles[ROLL] = 0;
		}
		AnglesToAxis( angles, barrel.axis );

		if ( barrel.hModel ) {
			if ( team ) {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->viewModelEarth[0], "tag_barrel" );
			} else {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->thirdModelEarth[0], "tag_barrel" );
			}
			CG_AddWeaponWithPowerups( &barrel, cent->currentState.powerups, cent, 0 );
		}
	}

	if ( team ) {
		if ( weaponNum == WP_BFG ) {
			memset( &barrel2, 0, sizeof( barrel2 ) );
			VectorCopy( parent->lightingOrigin, barrel2.lightingOrigin );
			barrel2.shadowPlane = parent->shadowPlane;
			barrel2.renderfx = parent->renderfx;

			barrel2.hModel = weapon->barrelModelEarth;
			angles[YAW] = 0;
			angles[PITCH] = 0;
			angles[ROLL] = CG_MachinegunSpinAngle( cent );
			AnglesToAxis( angles, barrel2.axis );

			if ( barrel2.hModel ) {
				CG_PositionRotatedEntityOnTag( &barrel2, &gun, weapon->viewModelEarth[0], "tag_barrel2" );
				CG_AddWeaponWithPowerups( &barrel2, cent->currentState.powerups, cent, 0 );
			}
		}
	}

	// make sure we aren't looking at cg.predictedPlayerEntity for LG
	nonPredictedCent = &cg_entities[ cent->currentState.clientNum ];
	if ( ( nonPredictedCent - cg_entities ) != cent->currentState.clientNum ) {
		nonPredictedCent = cent;
	}

	if ( bf->muzzleFlash == 1 ) {
		bf->muzzleFlashTime = cg.time;
		bf->muzzleFlash = 0;
	}

	if ( ( weaponNum == WP_PLASMAGUN || weaponNum == WP_GRAPPLING_HOOK ) &&
		( nonPredictedCent->currentState.eFlags & EF_FIRING ) ) {
		// always flash
	} else {
		if ( cg.time - bf->muzzleFlashTime > 20 && !cent->pe.railgunFlash ) {
			return;
		}
	}

	memset( &flash, 0, sizeof( flash ) );
	VectorCopy( parent->lightingOrigin, flash.lightingOrigin );
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx = parent->renderfx;

	flash.hModel = weapon->flashModelEarth;
	if ( !flash.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}
	angles[YAW] = 0;
	angles[PITCH] = 0;
	angles[ROLL] = crandom() * 10;
	AnglesToAxis( angles, flash.axis );

	if ( team ) {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->viewModelEarth[0], "tag_flash" );
	} else {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->thirdModelEarth[0], "tag_flash" );
	}
	if ( !( ci->weaponInWater == 1 && weaponNum == WP_PLASMAGUN ) ) {
		trap_R_AddRefEntityToScene( &flash );
	}

	if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
		VectorCopy( flash.origin, bf->muzzleOrigin );
		CG_EarthFlame( nonPredictedCent, flash.origin );
		if ( ci->weaponInWater == 1 && weaponNum == WP_PLASMAGUN ) {
			vec3_t	fwd;
			AngleVectors( cent->lerpAngles, fwd, NULL, NULL );
			CG_FlameSmoke( nonPredictedCent, flash.origin, fwd );
			return;
		}
		if ( weapon->earth.flashDlightColor[0] || weapon->earth.flashDlightColor[1] || weapon->earth.flashDlightColor[2] ) {
			CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
				weapon->earth.flashDlightColor[0], weapon->earth.flashDlightColor[1], weapon->earth.flashDlightColor[2] );
		}
	}

	if ( team ) {
		if ( weaponNum == WP_BFG ) {
			memset( &flash2, 0, sizeof( flash2 ) );
			VectorCopy( parent->lightingOrigin, flash2.lightingOrigin );
			flash2.shadowPlane = parent->shadowPlane;
			flash2.renderfx = parent->renderfx;

			flash2.hModel = weapon->flashModelEarth;
			if ( !flash2.hModel ) {
				bf->muzzleFlash = 0;
				return;
			}
			angles[YAW] = 0;
			angles[PITCH] = 0;
			angles[ROLL] = crandom() * 10;
			AnglesToAxis( angles, flash2.axis );

			CG_PositionRotatedEntityOnTag( &flash2, &gun, weapon->viewModelEarth[0], "tag_flash2" );
			trap_R_AddRefEntityToScene( &flash2 );

			if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
				if ( weapon->earth.flashDlightColor[0] || weapon->earth.flashDlightColor[1] || weapon->earth.flashDlightColor[2] ) {
					CG_AddDLight( flash2.origin, 200 + ( rand() & 31 ),
						weapon->earth.flashDlightColor[0], weapon->earth.flashDlightColor[1], weapon->earth.flashDlightColor[2] );
				}
			}
		}
	}
}

/*
=============
CG_AddPlayerWeaponDoom
=============
*/
void CG_AddPlayerWeaponDoom( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team ) {
	refEntity_t		gun;
	refEntity_t		flash;
	weaponInfo_t	*weapon;
	vec3_t			angles;
	int				weaponNum;
	burstFire_t		*bf;
	refEntity_t		barrel;
	refEntity_t		barrel2;
	centity_t		*nonPredictedCent;
	clientInfo_t	*ci;

	bf = &cg_burstFire[ cent->currentState.clientNum ];
	weaponNum = cent->currentState.weapon;

	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	memset( &gun, 0, sizeof( gun ) );
	VectorCopy( parent->lightingOrigin, gun.lightingOrigin );
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx = parent->renderfx;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	if ( cent->currentState.weapon == WP_PLASMAGUN ) {
		if ( cgs.gametype >= GT_TEAM ) {
			switch ( ci->team ) {
			default:
				gun.shaderRGBA[0] = 0;
				gun.shaderRGBA[1] = 0;
				gun.shaderRGBA[2] = 255;
				break;
			case TEAM_RED:
				gun.shaderRGBA[0] = 255;
				gun.shaderRGBA[1] = 0;
				gun.shaderRGBA[2] = 0;
				break;
			}
		} else {
			int				plasmaColor;
			clientInfo_t	*colorCi;

			if ( cg_customPlasma.value >= 3 ) {
				colorCi = &cgs.clientinfo[ cg.predictedPlayerState.clientNum ];
				plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
			} else if ( ( cg_customPlasma.value == 2 && cent->currentState.clientNum == cg.predictedPlayerState.clientNum ) || cg_customPlasma.value == 1 ) {
				colorCi = &cgs.clientinfo[ cent->currentState.clientNum ];
				plasmaColor = CG_GetPlasmaColor( cent->currentState.clientNum );
			} else {
				plasmaColor = 0;
			}

			switch ( plasmaColor ) {
			case 0:
			default:
				gun.shaderRGBA[0] = 0;
				gun.shaderRGBA[1] = 255;
				gun.shaderRGBA[2] = 255;
				break;
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
				gun.shaderRGBA[0] = colorCi->color2[0] * 255;
				gun.shaderRGBA[1] = colorCi->color2[1] * 255;
				gun.shaderRGBA[2] = colorCi->color2[2] * 255;
				break;
			}
		}
	} else {
		gun.shaderRGBA[0] = 255;
		gun.shaderRGBA[1] = 255;
		gun.shaderRGBA[2] = 255;
		gun.shaderRGBA[3] = 255;
	}

	if ( cg_gun_frame.integer ) {
		gun.frame = gun.oldframe = cg_gun_frame.integer;
		gun.backlerp = 0;
	} else {
		ci = &cgs.clientinfo[ cent->currentState.clientNum ];
		gun.frame = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.frame );
		gun.oldframe = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.oldFrame );
		gun.backlerp = cent->pe.torso.backlerp;
	}

	if ( team ) {
		gun.hModel = weapon->viewModelDoom[0];
	} else {
		gun.hModel = weapon->thirdModelDoom[0];
	}
	if ( !gun.hModel ) {
		if ( cent->currentState.number == cg.predictedPlayerState.clientNum ) {
			bf->muzzleFlash = 0;
		}
		return;
	}

	cent->pe.lightningFiring = qfalse;
	if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->doom.firingSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->doom.firingSound );
	} else if ( weapon->doom.readySound && !( cent->currentState.powerups & ( 1 << PW_FLIGHT ) ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->doom.readySound );
	}

	CG_PositionEntityOnTag( &gun, parent, parent->hModel, "tag_weapon" );
	CG_AddWeaponWithPowerups( &gun, cent->currentState.powerups, cent, 0 );

	if ( doomHasBarrel[weaponNum] ) {
		memset( &barrel, 0, sizeof( barrel ) );
		VectorCopy( parent->lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = parent->shadowPlane;
		barrel.renderfx = parent->renderfx;

		barrel.hModel = weapon->barrelModelDoom;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = CG_MachinegunSpinAngle( cent );
		AnglesToAxis( angles, barrel.axis );

		if ( barrel.hModel ) {
			if ( team ) {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->viewModelDoom[0], "tag_barrel" );
			} else {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->thirdModelDoom[0], "tag_barrel" );
			}
			CG_AddWeaponWithPowerups( &barrel, cent->currentState.powerups, cent, 0 );
		}

		memset( &barrel2, 0, sizeof( barrel2 ) );
		VectorCopy( parent->lightingOrigin, barrel2.lightingOrigin );
		barrel2.shadowPlane = parent->shadowPlane;
		barrel2.renderfx = parent->renderfx;

		barrel2.hModel = weapon->barrel2ModelDoom;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = CG_MachinegunSpinAngle( cent );
		AnglesToAxis( angles, barrel2.axis );

		if ( barrel2.hModel ) {
			if ( team ) {
				CG_PositionRotatedEntityOnTag( &barrel2, &gun, weapon->viewModelDoom[0], "tag_barrel2" );
			} else {
				CG_PositionRotatedEntityOnTag( &barrel2, &gun, weapon->thirdModelDoom[0], "tag_barrel2" );
			}
			CG_AddWeaponWithPowerups( &barrel2, cent->currentState.powerups, cent, 0 );
		}
	}

	nonPredictedCent = &cg_entities[ cent->currentState.clientNum ];
	if ( ( nonPredictedCent - cg_entities ) != cent->currentState.clientNum ) {
		nonPredictedCent = cent;
	}

	if ( bf->muzzleFlash == 1 ) {
		bf->muzzleFlashTime = cg.time;
		bf->muzzleFlash = 0;
	}

	if ( weaponNum == WP_GRAPPLING_HOOK && ( nonPredictedCent->currentState.eFlags & EF_FIRING ) ) {
		// always flash
	} else {
		if ( cg.time - bf->muzzleFlashTime > 20 && !cent->pe.railgunFlash ) {
			return;
		}
	}

	memset( &flash, 0, sizeof( flash ) );
	VectorCopy( parent->lightingOrigin, flash.lightingOrigin );
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx = parent->renderfx;

	flash.hModel = weapon->flashModelDoom;
	if ( !flash.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}
	angles[YAW] = 0;
	angles[PITCH] = 0;
	angles[ROLL] = crandom() * 10;
	AnglesToAxis( angles, flash.axis );

	if ( weaponNum == WP_PLASMAGUN ) {
		clientInfo_t	*fci = &cgs.clientinfo[ cent->currentState.clientNum ];
		if ( cgs.gametype >= GT_TEAM ) {
			switch ( fci->team ) {
			default:
				flash.shaderRGBA[0] = 0;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 255;
				break;
			case TEAM_RED:
				flash.shaderRGBA[0] = 255;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 0;
				break;
			}
		} else {
			int				plasmaColor;
			clientInfo_t	*colorCi;

			if ( cg_customPlasma.value >= 3 ) {
				colorCi = &cgs.clientinfo[ cg.predictedPlayerState.clientNum ];
				plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
			} else if ( ( cg_customPlasma.value == 2 && cent->currentState.clientNum == cg.predictedPlayerState.clientNum ) || cg_customPlasma.value == 1 ) {
				colorCi = &cgs.clientinfo[ cent->currentState.clientNum ];
				plasmaColor = CG_GetPlasmaColor( cent->currentState.clientNum );
			} else {
				plasmaColor = 0;
			}

			switch ( plasmaColor ) {
			case 0:
			default:
				flash.shaderRGBA[0] = 0;
				flash.shaderRGBA[1] = 255;
				flash.shaderRGBA[2] = 255;
				break;
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
				flash.shaderRGBA[0] = colorCi->color2[0] * 255;
				flash.shaderRGBA[1] = colorCi->color2[1] * 255;
				flash.shaderRGBA[2] = colorCi->color2[2] * 255;
				break;
			}
		}
	}

	if ( team ) {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->viewModelDoom[0], "tag_flash" );
	} else {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->thirdModelDoom[0], "tag_flash" );
	}
	trap_R_AddRefEntityToScene( &flash );

	if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
		VectorCopy( flash.origin, bf->muzzleOrigin );

		if ( weapon->doom.flashDlightColor[0] || weapon->doom.flashDlightColor[1] || weapon->doom.flashDlightColor[2] ) {
			if ( weaponNum == WP_PLASMAGUN ) {
				if ( cgs.gametype >= GT_TEAM ) {
					switch ( ci->team ) {
					default:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0, 0, 1 );
						break;
					case TEAM_RED:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 1, 0, 0 );
						break;
					}
				} else {
					int				plasmaColor;
					clientInfo_t	*colorCi;

					if ( cg_customPlasma.value >= 3 ) {
						colorCi = &cgs.clientinfo[ cg.predictedPlayerState.clientNum ];
						plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
					} else if ( ( cg_customPlasma.value == 2 && cent->currentState.clientNum == cg.predictedPlayerState.clientNum ) || cg_customPlasma.value == 1 ) {
						colorCi = &cgs.clientinfo[ cent->currentState.clientNum ];
						plasmaColor = CG_GetPlasmaColor( cent->currentState.clientNum );
					} else {
						plasmaColor = 0;
					}

					switch ( plasmaColor ) {
					case 0:
					default:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0.1f, 0.7f, 0.7f );
						break;
					case 1:
					case 2:
					case 3:
					case 4:
					case 5:
					case 6:
					case 7:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
							colorCi->color2[0] * 0.6f + 0.1f,
							colorCi->color2[1] * 0.6f + 0.1f,
							colorCi->color2[2] * 0.6f + 0.1f );
						break;
					}
				}
			} else {
				CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
					weapon->doom.flashDlightColor[0], weapon->doom.flashDlightColor[1], weapon->doom.flashDlightColor[2] );
			}
		}
	}
}

/*
=============
CG_AddPlayerWeaponSlipgate
=============
*/
void CG_AddPlayerWeaponSlipgate( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team ) {
	refEntity_t		gun;
	weaponInfo_t	*weapon;
	refEntity_t		flash;
	vec3_t			angles;
	int				weaponNum;
	burstFire_t		*bf;
	refEntity_t		flash2;
	refEntity_t		barrel;
	centity_t		*nonPredictedCent;
	clientInfo_t	*ci;

	bf = &cg_burstFire[ cent->currentState.clientNum ];
	weaponNum = cent->currentState.weapon;

	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	memset( &gun, 0, sizeof( gun ) );
	VectorCopy( parent->lightingOrigin, gun.lightingOrigin );
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx = parent->renderfx;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	gun.shaderRGBA[0] = 255;
	gun.shaderRGBA[1] = 255;
	gun.shaderRGBA[2] = 255;
	gun.shaderRGBA[3] = 255;

	if ( cg_gun_frame.integer ) {
		gun.frame = gun.oldframe = cg_gun_frame.integer;
		gun.backlerp = 0;
	} else {
		ci = &cgs.clientinfo[ cent->currentState.clientNum ];
		gun.frame = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.frame );
		gun.oldframe = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.oldFrame );
		gun.backlerp = cent->pe.torso.backlerp;
	}

	if ( team ) {
		gun.hModel = weapon->viewModelSlip[0];
	} else {
		gun.hModel = weapon->thirdModelSlip[0];
	}
	if ( !gun.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}

	cent->pe.lightningFiring = qfalse;
	if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->slip.firingSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->slip.firingSound );
		cent->pe.lightningFiring = qtrue;
	} else if ( weapon->slip.readySound && !( cent->currentState.powerups & ( 1 << PW_FLIGHT ) ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->slip.readySound );
	}

	CG_PositionEntityOnTag( &gun, parent, parent->hModel, "tag_weapon" );
	CG_AddWeaponWithPowerups( &gun, cent->currentState.powerups, cent, 0 );

	if ( slipHasBarrel[weaponNum] ) {
		memset( &barrel, 0, sizeof( barrel ) );
		VectorCopy( parent->lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = parent->shadowPlane;
		barrel.renderfx = parent->renderfx;

		barrel.hModel = weapon->barrelModelSlip;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = CG_MachinegunSpinAngle( cent );
		AnglesToAxis( angles, barrel.axis );

		if ( barrel.hModel ) {
			if ( team ) {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->viewModelSlip[0], "tag_barrel" );
			} else {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->thirdModelSlip[0], "tag_barrel" );
			}
			CG_AddWeaponWithPowerups( &barrel, cent->currentState.powerups, cent, 0 );
		}
	}

	nonPredictedCent = &cg_entities[ cent->currentState.clientNum ];
	if ( ( nonPredictedCent - cg_entities ) != cent->currentState.clientNum ) {
		nonPredictedCent = cent;
	}

	if ( bf->muzzleFlash == 1 ) {
		bf->muzzleFlashTime = cg.time;
		bf->muzzleFlash = 0;
	}

	if ( ( weaponNum == WP_LIGHTNING || weaponNum == WP_GRAPPLING_HOOK ) &&
		( nonPredictedCent->currentState.eFlags & EF_FIRING ) ) {
		// always flash
	} else {
		if ( cg.time - bf->muzzleFlashTime > 20 && !cent->pe.railgunFlash ) {
			return;
		}
	}

	memset( &flash, 0, sizeof( flash ) );
	VectorCopy( parent->lightingOrigin, flash.lightingOrigin );
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx = parent->renderfx;

	flash.hModel = weapon->flashModelSlip;
	if ( !flash.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}
	angles[YAW] = 0;
	angles[PITCH] = 0;
	angles[ROLL] = crandom() * 10;
	AnglesToAxis( angles, flash.axis );

	if ( team ) {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->viewModelSlip[0], "tag_flash" );
	} else {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->thirdModelSlip[0], "tag_flash" );
	}
	trap_R_AddRefEntityToScene( &flash );

	if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
		VectorCopy( flash.origin, bf->muzzleOrigin );
		if ( nonPredictedCent->currentState.eFlags & EF_FIRING ) {
			CG_SlipgateLightning( nonPredictedCent, flash.origin );
		}
		if ( weapon->slip.flashDlightColor[0] || weapon->slip.flashDlightColor[1] || weapon->slip.flashDlightColor[2] ) {
			CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
				weapon->slip.flashDlightColor[0], weapon->slip.flashDlightColor[1], weapon->slip.flashDlightColor[2] );
		}
	}

	if ( weaponNum == WP_MACHINEGUN ) {
		memset( &flash2, 0, sizeof( flash2 ) );
		VectorCopy( parent->lightingOrigin, flash2.lightingOrigin );
		flash2.shadowPlane = parent->shadowPlane;
		flash2.renderfx = parent->renderfx;

		flash2.hModel = weapon->flashModelSlip;
		if ( !flash2.hModel ) {
			bf->muzzleFlash = 0;
			return;
		}
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = crandom() * 10;
		AnglesToAxis( angles, flash2.axis );

		if ( team ) {
			CG_PositionRotatedEntityOnTag( &flash2, &gun, weapon->viewModelSlip[0], "tag_flash2" );
		} else {
			CG_PositionRotatedEntityOnTag( &flash2, &gun, weapon->thirdModelSlip[0], "tag_flash2" );
		}
		trap_R_AddRefEntityToScene( &flash2 );

		if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
			if ( weapon->slip.flashDlightColor[0] || weapon->slip.flashDlightColor[1] || weapon->slip.flashDlightColor[2] ) {
				CG_AddDLight( flash2.origin, 200 + ( rand() & 31 ),
					weapon->slip.flashDlightColor[0], weapon->slip.flashDlightColor[1], weapon->slip.flashDlightColor[2] );
			}
		}
	}
}

/*
=============
CG_AddPlayerWeaponStrogg
=============
*/
void CG_AddPlayerWeaponStrogg( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team ) {
	refEntity_t		gun;
	refEntity_t		flash;
	weaponInfo_t	*weapon;
	clientInfo_t	*ci;
	int				weaponNum;
	vec3_t			angles;
	refEntity_t		parts;
	burstFire_t		*bf;
	refEntity_t		barrel;
	centity_t		*nonPredictedCent;
	int				leftHanded;

	leftHanded = 0;
	bf = &cg_burstFire[ cent->currentState.clientNum ];
	weaponNum = cent->currentState.weapon;

	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	memset( &gun, 0, sizeof( gun ) );
	VectorCopy( parent->lightingOrigin, gun.lightingOrigin );
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx = parent->renderfx;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cent->currentState.weapon == WP_RAILGUN ) {
		clientInfo_t	*rci = &cgs.clientinfo[ cent->currentState.clientNum ];
		float			frac;

		if ( cgs.gametype >= GT_TEAM ) {
			switch ( rci->team ) {
			case TEAM_BLUE:
				if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
					if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
						frac = (float)cg.predictedPlayerState.weaponTime / 1600.0f;
						gun.shaderRGBA[0] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[1] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[2] = ( 1.0f - frac ) * 190;
					} else {
						gun.shaderRGBA[0] = 0;
						gun.shaderRGBA[1] = 0;
						gun.shaderRGBA[2] = 255;
					}
				} else {
					gun.shaderRGBA[0] = 0;
					gun.shaderRGBA[1] = 0;
					gun.shaderRGBA[2] = 255;
				}
				break;
			default:
				if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
					if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
						frac = (float)cg.predictedPlayerState.weaponTime / 1600.0f;
						gun.shaderRGBA[0] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[1] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[2] = ( 1.0f - frac ) * 190;
					} else {
						gun.shaderRGBA[0] = 255;
						gun.shaderRGBA[1] = 0;
						gun.shaderRGBA[2] = 0;
					}
				} else {
					gun.shaderRGBA[0] = 255;
					gun.shaderRGBA[1] = 0;
					gun.shaderRGBA[2] = 0;
				}
				break;
			}
		} else {
			if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
				if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
					frac = (float)cg.predictedPlayerState.weaponTime / 1600.0f;
					gun.shaderRGBA[0] = rci->color1[0] * 255 * ( 1.0f - frac );
					gun.shaderRGBA[1] = rci->color1[1] * 255 * ( 1.0f - frac );
					gun.shaderRGBA[2] = rci->color1[2] * 255 * ( 1.0f - frac );
				} else {
					gun.shaderRGBA[0] = rci->color2[0] * 255;
					gun.shaderRGBA[1] = rci->color2[1] * 255;
					gun.shaderRGBA[2] = rci->color2[2] * 255;
				}
			} else {
				gun.shaderRGBA[0] = rci->color2[0] * 255;
				gun.shaderRGBA[1] = rci->color2[1] * 255;
				gun.shaderRGBA[2] = rci->color2[2] * 255;
			}
		}
	} else {
		gun.shaderRGBA[0] = 255;
		gun.shaderRGBA[1] = 255;
		gun.shaderRGBA[2] = 255;
		gun.shaderRGBA[3] = 255;
	}

	if ( cg_gun_frame.integer ) {
		gun.frame = gun.oldframe = cg_gun_frame.integer;
		gun.backlerp = 0;
	} else {
		ci = &cgs.clientinfo[ cent->currentState.clientNum ];
		gun.frame = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.frame );
		gun.oldframe = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.oldFrame );
		gun.backlerp = cent->pe.torso.backlerp;
	}

	if ( team ) {
		gun.hModel = weapon->viewModelStrogg[0];
	} else {
		gun.hModel = weapon->thirdModelStrogg[0];
	}
	if ( !gun.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}

	cent->pe.lightningFiring = qfalse;
	if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->strogg.firingSound &&
		ci->weaponState != WEAPON_COOLDOWN && cent->currentState.weapon != WP_LIGHTNING ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->strogg.firingSound );
	} else if ( ( cent->currentState.weapon == WP_LIGHTNING || cent->currentState.weapon == WP_PLASMAGUN ) &&
		cent->pe.barrelSpinning == 1 ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->strogg.firingSound );
	} else if ( weapon->strogg.readySound && !( cent->currentState.powerups & ( 1 << PW_FLIGHT ) ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->strogg.readySound );
	}

	CG_PositionEntityOnTag( &gun, parent, parent->hModel, "tag_weapon" );
	if ( team && ( ci->hand == 1 || ci->hand == 4 ) ) {
		VectorNegate( gun.axis[1], gun.axis[1] );
		leftHanded = 1;
	}
	CG_AddWeaponWithPowerups( &gun, cent->currentState.powerups, cent, leftHanded );

	if ( cent->currentState.weapon == WP_RAILGUN && !team ) {
		memset( &parts, 0, sizeof( parts ) );
		VectorCopy( parent->lightingOrigin, parts.lightingOrigin );
		parts.shadowPlane = parent->shadowPlane;
		parts.renderfx = parent->renderfx;

		if ( cgs.gametype >= GT_TEAM ) {
			switch ( ci->team ) {
			case TEAM_BLUE:
				parts.shaderRGBA[0] = 0;
				parts.shaderRGBA[1] = 0;
				parts.shaderRGBA[2] = 255;
				break;
			default:
				parts.shaderRGBA[0] = 255;
				parts.shaderRGBA[1] = 0;
				parts.shaderRGBA[2] = 0;
				break;
			}
		} else {
			parts.shaderRGBA[0] = ci->color1[0] * 255;
			parts.shaderRGBA[1] = ci->color1[1] * 255;
			parts.shaderRGBA[2] = ci->color1[2] * 255;
		}

		parts.hModel = cgs.media.stroggRailPartsModel;
		if ( parts.hModel ) {
			CG_PositionEntityOnTag( &parts, parent, parent->hModel, "tag_weapon" );
			if ( team && ( ci->hand == 1 || ci->hand == 4 ) ) {
				VectorNegate( parts.axis[1], parts.axis[1] );
			}
			CG_AddWeaponWithPowerups( &parts, cent->currentState.powerups, cent, 0 );
		}
	}

	if ( stroggHasBarrel[weaponNum] ) {
		memset( &barrel, 0, sizeof( barrel ) );
		VectorCopy( parent->lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = parent->shadowPlane;
		barrel.renderfx = parent->renderfx;

		if ( team && weaponNum == WP_LIGHTNING ) {
			barrel.hModel = weapon->viewModelStrogg[1];
		} else {
			barrel.hModel = weapon->barrelModelStrogg;
		}
		angles[YAW] = 0;
		angles[PITCH] = 0;
		if ( cent->currentState.weapon == WP_LIGHTNING ) {
			angles[ROLL] = CG_StroggChaingunSpinAngle( cent );
		} else if ( cent->currentState.weapon == WP_PLASMAGUN ) {
			angles[ROLL] = CG_StroggHyperblasterSpinAngle( cent );
		} else {
			angles[ROLL] = 0;
		}
		AnglesToAxis( angles, barrel.axis );

		if ( barrel.hModel ) {
			if ( team ) {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->viewModelStrogg[0], "tag_barrel" );
			} else {
				CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->thirdModelStrogg[0], "tag_barrel" );
			}
			CG_AddWeaponWithPowerups( &barrel, cent->currentState.powerups, cent, 0 );
		}
	}

	nonPredictedCent = &cg_entities[ cent->currentState.clientNum ];
	if ( ( nonPredictedCent - cg_entities ) != cent->currentState.clientNum ) {
		nonPredictedCent = cent;
	}

	if ( bf->muzzleFlash == 1 ) {
		bf->muzzleFlashTime = cg.time;
		bf->muzzleFlash = 0;
	}

	if ( weaponNum == WP_GRAPPLING_HOOK && ( nonPredictedCent->currentState.eFlags & EF_FIRING ) ) {
		// always flash
	} else {
		if ( cg.time - bf->muzzleFlashTime > 20 && !cent->pe.railgunFlash ) {
			return;
		}
	}

	memset( &flash, 0, sizeof( flash ) );
	VectorCopy( parent->lightingOrigin, flash.lightingOrigin );
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx = parent->renderfx;

	flash.hModel = weapon->flashModelStrogg;
	if ( !flash.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}
	angles[YAW] = 0;
	angles[PITCH] = 0;
	angles[ROLL] = crandom() * 10;
	AnglesToAxis( angles, flash.axis );

	if ( weaponNum == WP_RAILGUN ) {
		clientInfo_t	*fci = &cgs.clientinfo[ cent->currentState.clientNum ];
		if ( cgs.gametype >= GT_TEAM ) {
			switch ( fci->team ) {
			case TEAM_BLUE:
				flash.shaderRGBA[0] = 0;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 255;
				break;
			default:
				flash.shaderRGBA[0] = 255;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 0;
				break;
			}
		} else {
			flash.shaderRGBA[0] = fci->color2[0] * 255;
			flash.shaderRGBA[1] = fci->color2[1] * 255;
			flash.shaderRGBA[2] = fci->color2[2] * 255;
		}
	}

	if ( team ) {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->viewModelStrogg[0], "tag_flash" );
	} else {
		CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->thirdModelStrogg[0], "tag_flash" );
	}
	trap_R_AddRefEntityToScene( &flash );

	if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
		VectorCopy( flash.origin, bf->muzzleOrigin );
		CG_RailBeam( cent, flash.origin );

		if ( weapon->strogg.flashDlightColor[0] || weapon->strogg.flashDlightColor[1] || weapon->strogg.flashDlightColor[2] ) {
			if ( weaponNum == WP_RAILGUN ) {
				if ( cgs.gametype >= GT_TEAM ) {
					switch ( ci->team ) {
					case TEAM_BLUE:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0.1f, 0.1f, 0.7f );
						break;
					default:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0.7f, 0.1f, 0.1f );
						break;
					}
				} else {
					clientInfo_t	*dci = &cgs.clientinfo[ cent->currentState.clientNum ];
					CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
						dci->color2[0] * 0.6f + 0.1f,
						dci->color2[1] * 0.6f + 0.1f,
						dci->color2[2] * 0.6f + 0.1f );
				}
			} else {
				CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
					weapon->strogg.flashDlightColor[0], weapon->strogg.flashDlightColor[1], weapon->strogg.flashDlightColor[2] );
			}
		}
	}
}

/*
=============
CG_AddPlayerWeapon

Used for both the view weapon (ps is valid) and the world modelother character models (ps is NULL)
The main player will have this called for BOTH cases, so effects like light and
sound should only be done on the world model case.
=============
*/
void CG_AddPlayerWeapon( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team ) {
	refEntity_t		gun;
	refEntity_t		flash;
	weaponInfo_t	*weapon;
	int				weaponNum;
	vec3_t			angles;
	burstFire_t		*bf;
	refEntity_t		barrel;
	centity_t		*nonPredictedCent;
	clientInfo_t	*ci;

	bf = &cg_burstFire[ cent->currentState.clientNum ];
	weaponNum = cent->currentState.weapon;

	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	memset( &gun, 0, sizeof( gun ) );
	VectorCopy( parent->lightingOrigin, gun.lightingOrigin );
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx = parent->renderfx;

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cent->currentState.weapon == WP_RAILGUN ) {
		clientInfo_t	*rci = &cgs.clientinfo[ cent->currentState.clientNum ];
		float			frac;

		if ( cgs.gametype >= GT_TEAM ) {
			switch ( rci->team ) {
			case TEAM_BLUE:
				if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
					if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
						frac = (float)cg.predictedPlayerState.weaponTime / 1500.0f;
						gun.shaderRGBA[0] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[1] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[2] = ( 1.0f - frac ) * 190;
					} else {
						gun.shaderRGBA[0] = 0;
						gun.shaderRGBA[1] = 0;
						gun.shaderRGBA[2] = 255;
					}
				} else {
					gun.shaderRGBA[0] = 0;
					gun.shaderRGBA[1] = 0;
					gun.shaderRGBA[2] = 255;
				}
				break;
			default:
				if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
					if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
						frac = (float)cg.predictedPlayerState.weaponTime / 1500.0f;
						gun.shaderRGBA[0] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[1] = ( 1.0f - frac ) * 190;
						gun.shaderRGBA[2] = ( 1.0f - frac ) * 190;
					} else {
						gun.shaderRGBA[0] = 255;
						gun.shaderRGBA[1] = 0;
						gun.shaderRGBA[2] = 0;
					}
				} else {
					gun.shaderRGBA[0] = 255;
					gun.shaderRGBA[1] = 0;
					gun.shaderRGBA[2] = 0;
				}
				break;
			}
		} else {
			if ( cent->currentState.clientNum == cg.predictedPlayerState.clientNum && team ) {
				if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING && cg.predictedPlayerState.weaponTime > 100 ) {
					frac = (float)cg.predictedPlayerState.weaponTime / 1500.0f;
					gun.shaderRGBA[0] = rci->color1[0] * 255 * ( 1.0f - frac );
					gun.shaderRGBA[1] = rci->color1[1] * 255 * ( 1.0f - frac );
					gun.shaderRGBA[2] = rci->color1[2] * 255 * ( 1.0f - frac );
				} else {
					gun.shaderRGBA[0] = rci->color2[0] * 255;
					gun.shaderRGBA[1] = rci->color2[1] * 255;
					gun.shaderRGBA[2] = rci->color2[2] * 255;
				}
			} else {
				gun.shaderRGBA[0] = rci->color2[0] * 255;
				gun.shaderRGBA[1] = rci->color2[1] * 255;
				gun.shaderRGBA[2] = rci->color2[2] * 255;
			}
		}
	} else {
		gun.shaderRGBA[0] = 255;
		gun.shaderRGBA[1] = 255;
		gun.shaderRGBA[2] = 255;
		gun.shaderRGBA[3] = 255;
	}

	gun.hModel = weapon->weaponModel;
	if ( !gun.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}

	cent->pe.lightningFiring = qfalse;
	if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->firingSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound );
		cent->pe.lightningFiring = qtrue;
	} else if ( weapon->readySound && !( cent->currentState.powerups & ( 1 << PW_FLIGHT ) ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->readySound );
	}

	CG_PositionEntityOnTag( &gun, parent, parent->hModel, "tag_weapon" );
	CG_AddWeaponWithPowerups( &gun, cent->currentState.powerups, cent, 0 );

	if ( arenaHasBarrel[weaponNum] ) {
		memset( &barrel, 0, sizeof( barrel ) );
		VectorCopy( parent->lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = parent->shadowPlane;
		barrel.renderfx = parent->renderfx;

		barrel.hModel = weapon->barrelModel;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = CG_MachinegunSpinAngle( cent );
		AnglesToAxis( angles, barrel.axis );

		if ( barrel.hModel ) {
			CG_PositionRotatedEntityOnTag( &barrel, &gun, weapon->weaponModel, "tag_barrel" );
			CG_AddWeaponWithPowerups( &barrel, cent->currentState.powerups, cent, 0 );
		}
	}

	nonPredictedCent = &cg_entities[ cent->currentState.clientNum ];
	if ( ( nonPredictedCent - cg_entities ) != cent->currentState.clientNum ) {
		nonPredictedCent = cent;
	}

	if ( bf->muzzleFlash == 1 ) {
		bf->muzzleFlashTime = cg.time;
		bf->muzzleFlash = 0;
	}

	if ( ( weaponNum == WP_LIGHTNING || weaponNum == WP_GAUNTLET || weaponNum == WP_GRAPPLING_HOOK ) &&
		( nonPredictedCent->currentState.eFlags & EF_FIRING ) ) {
		// always flash
	} else {
		if ( cg.time - bf->muzzleFlashTime > 20 && !cent->pe.railgunFlash ) {
			return;
		}
	}

	memset( &flash, 0, sizeof( flash ) );
	VectorCopy( parent->lightingOrigin, flash.lightingOrigin );
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx = parent->renderfx;

	flash.hModel = weapon->flashModel;
	if ( !flash.hModel ) {
		bf->muzzleFlash = 0;
		return;
	}
	angles[YAW] = 0;
	angles[PITCH] = 0;
	angles[ROLL] = crandom() * 10;
	AnglesToAxis( angles, flash.axis );

	if ( weaponNum == WP_RAILGUN ) {
		clientInfo_t	*fci = &cgs.clientinfo[ cent->currentState.clientNum ];
		if ( cgs.gametype >= GT_TEAM ) {
			switch ( fci->team ) {
			case TEAM_BLUE:
				flash.shaderRGBA[0] = 0;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 255;
				break;
			default:
				flash.shaderRGBA[0] = 255;
				flash.shaderRGBA[1] = 0;
				flash.shaderRGBA[2] = 0;
				break;
			}
		} else {
			flash.shaderRGBA[0] = fci->color2[0] * 255;
			flash.shaderRGBA[1] = fci->color2[1] * 255;
			flash.shaderRGBA[2] = fci->color2[2] * 255;
		}
	}

	CG_PositionRotatedEntityOnTag( &flash, &gun, weapon->weaponModel, "tag_flash" );
	trap_R_AddRefEntityToScene( &flash );

	if ( ps || cg.renderingThirdPerson || cent->currentState.number != cg.predictedPlayerState.clientNum ) {
		VectorCopy( flash.origin, bf->muzzleOrigin );
		CG_LightningBolt( nonPredictedCent, flash.origin );
		CG_RailBeam( cent, flash.origin );

		if ( weapon->flashDlightColor[0] || weapon->flashDlightColor[1] || weapon->flashDlightColor[2] ) {
			if ( weaponNum == WP_RAILGUN ) {
				if ( cgs.gametype >= GT_TEAM ) {
					switch ( ci->team ) {
					case TEAM_BLUE:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0.1f, 0.1f, 0.7f );
						break;
					default:
						CG_AddDLight( flash.origin, 200 + ( rand() & 31 ), 0.7f, 0.1f, 0.1f );
						break;
					}
				} else {
					clientInfo_t	*dci = &cgs.clientinfo[ cent->currentState.clientNum ];
					CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
						dci->color2[0] * 0.6f + 0.1f,
						dci->color2[1] * 0.6f + 0.1f,
						dci->color2[2] * 0.6f + 0.1f );
				}
			} else {
				CG_AddDLight( flash.origin, 200 + ( rand() & 31 ),
					weapon->flashDlightColor[0], weapon->flashDlightColor[1], weapon->flashDlightColor[2] );
			}
		}
	}
}

/*
==============
CG_AddViewWeapon

Add the weapon, and flash for the player's view
==============
*/
void CG_AddViewWeapon( playerState_t *ps ) {
	refEntity_t		hand;
	clientInfo_t	*ci;
	centity_t		*cent;
	vec3_t			angles;
	float			fovOffset;
	weaponInfo_t	*weapon;
	burstFire_t		*bf;

	cent = &cg.predictedPlayerEntity;
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	bf = &cg_burstFire[ cent->currentState.clientNum ];

	if ( ps->persistant[PERS_TEAM] == TEAM_SPECTATOR ) {
		return;
	}

	if ( ps->pm_type == PM_INTERMISSION ) {
		return;
	}

	if ( cg.renderingThirdPerson ) {
		return;
	}

	// allow the gun to be completely removed
	if ( !cg_drawGun.integer || ( ci->hand == 2 && ci->playerClass == CLASS_STROGG && ps->weapon == WP_GRAPPLING_HOOK ) ) {
		vec3_t	origin;

		if ( cg.predictedPlayerState.eFlags & EF_FIRING ) {
			VectorCopy( cg.refdef.vieworg, origin );
			VectorMA( origin, -8, cg.refdef.viewaxis[2], origin );
			VectorCopy( origin, bf->muzzleOrigin );
			if ( ci->playerClass == CLASS_EARTH ) {
				CG_EarthFlame( &cg_entities[ ps->clientNum ], origin );
			}
			if ( ci->playerClass == CLASS_ARENA ) {
				CG_LightningBolt( &cg_entities[ ps->clientNum ], origin );
			}
			if ( ci->playerClass == CLASS_SLIPGATE && ( cg.snap->ps.eFlags & EF_FIRING ) ) {
				CG_SlipgateLightning( &cg_entities[ ps->clientNum ], origin );
			}
		}
		return;
	}

	if ( ci->hand == 2 && ci->playerClass == CLASS_STROGG ) {
		return;
	}

	// don't draw if testing a gun model
	if ( cg.testGun ) {
		return;
	}

	// drop gun lower at higher fov
	if ( cg_fov.integer > 90 ) {
		fovOffset = -0.2 * ( cg_fov.integer - 90 );
	} else {
		fovOffset = 0;
	}

	cent = &cg.predictedPlayerEntity;
	CG_RegisterWeapon( ps->weapon );
	weapon = &cg_weapons[ ps->weapon ];

	memset( &hand, 0, sizeof( hand ) );

	// set up gun position
	CG_CalculateWeaponPosition( hand.origin, angles );

	VectorMA( hand.origin, cg_gun_x.value, cg.refdef.viewaxis[0], hand.origin );
	VectorMA( hand.origin, cg_gun_y.value, cg.refdef.viewaxis[1], hand.origin );
	VectorMA( hand.origin, ( cg_gun_z.value + fovOffset ), cg.refdef.viewaxis[2], hand.origin );

	angles[PITCH] += cg_gun_pitch.value;
	angles[YAW] += cg_gun_yaw.value;
	angles[ROLL] += cg_gun_roll.value;

	AnglesToAxis( angles, hand.axis );

	// map torso animations to weapon animations
	if ( cg_gun_frame.integer ) {
		hand.frame = hand.oldframe = cg_gun_frame.integer;
		hand.backlerp = 0;
	} else {
		ci = &cgs.clientinfo[ cent->currentState.clientNum ];
		hand.frame = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.frame );
		hand.oldframe = CG_MapTorsoToWeaponFrame( ci, cent->pe.torso.oldFrame );
		hand.backlerp = cent->pe.torso.backlerp;
	}

	hand.hModel = weapon->handsModel;
	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		hand.hModel = weapon->handsModelEarth;
		break;
	case CLASS_DOOM:
		hand.hModel = weapon->handsModelDoom;
		break;
	case CLASS_SLIPGATE:
		hand.hModel = weapon->handsModelSlip;
		break;
	case CLASS_STROGG:
		hand.hModel = weapon->handsModelStrogg;
		break;
	case CLASS_ARENA:
	default:
		hand.hModel = weapon->handsModel;
		break;
	}
	if ( !hand.hModel ) {
		hand.hModel = weapon->handsModel;
	}
	hand.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON | RF_MINLIGHT;

	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		CG_AddPlayerWeaponEarth( &hand, ps, &cg.predictedPlayerEntity, 1 );
		break;
	case CLASS_DOOM:
		CG_AddPlayerWeaponDoom( &hand, ps, &cg.predictedPlayerEntity, 1 );
		break;
	case CLASS_SLIPGATE:
		CG_AddPlayerWeaponSlipgate( &hand, ps, &cg.predictedPlayerEntity, 1 );
		break;
	case CLASS_STROGG:
		CG_AddPlayerWeaponStrogg( &hand, ps, &cg.predictedPlayerEntity, 1 );
		break;
	case CLASS_ARENA:
		CG_AddPlayerWeapon( &hand, ps, &cg.predictedPlayerEntity, 1 );
		break;
	}
}

/*
==============================================================================

WEAPON SELECTION

==============================================================================
*/

/*
===============
CG_WeaponSelectable
===============
*/
static qboolean CG_WeaponSelectable( int i ) {
	int				clientNum;
	clientInfo_t	*ci;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	switch ( ci->playerClass ) {
	case CLASS_DOOM:
		switch ( i ) {
		case WP_SHOTGUN:
			if ( cg.snap->ps.ammo[i] < 2 && cg.snap->ps.ammo[i] >= 0 ) {
				return qfalse;
			}
			break;
		case WP_BFG:
			if ( cg.snap->ps.ammo[i] < 40 && cg.snap->ps.ammo[i] >= 0 ) {
				return qfalse;
			}
			break;
		}
		break;
	case CLASS_STROGG:
		switch ( i ) {
		case WP_SHOTGUN:
			if ( cg.snap->ps.ammo[i] < 2 && cg.snap->ps.ammo[i] >= 0 ) {
				return qfalse;
			}
			break;
		case WP_BFG:
			if ( cg.snap->ps.ammo[i] < 50 && cg.snap->ps.ammo[i] >= 0 ) {
				return qfalse;
			}
			break;
		}
		break;
	case CLASS_ARENA:
		switch ( i ) {
		case WP_BFG:
			if ( !( cgs.dmflags & DF_OLD_Q3_BFG ) && cg.snap->ps.ammo[i] < 25 && cg.snap->ps.ammo[i] >= 0 ) {
				return qfalse;
			}
			break;
		}
		break;
	}

	if ( !cg.snap->ps.ammo[i] ) {
		return qfalse;
	}
	if ( !( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) ) {
		return qfalse;
	}

	return qtrue;
}

/*
===================
CG_DrawWeaponSelect
===================
*/
void CG_DrawWeaponSelect( void ) {
	int				i;
	int				x, y;
	int				noAmmo;
	int				bits;
	qhandle_t		icon;
	int				count;
	float			*color;
	int				clientNum;
	clientInfo_t	*ci;
	char			*name;
	int				w;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	// don't display if dead
	if ( cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 ) {
		return;
	}

	color = CG_FadeColor( cg.weaponSelectTime, WEAPON_SELECT_TIME );
	if ( !color ) {
		return;
	}
	trap_R_SetColor( color );

	// showing weapon select clears pickup item display, but not the blend blob
	cg.itemPickupTime = 0;

	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		bits = cg.snap->ps.stats[STAT_WEAPONS];
		count = 0;
		for ( i = 0; i < 10; i++ ) {
			if ( bits & ( 1 << earthWeaponOrder[i] ) ) {
				count++;
			}
		}

		x = 320 - count * 20;
		y = 380;

		for ( i = 0; i < 10; i++ ) {
			if ( !( bits & ( 1 << earthWeaponOrder[i] ) ) ) {
				continue;
			}

			CG_RegisterWeapon( i );
			noAmmo = 0;
			switch ( earthWeaponOrder[i] ) {
			case WP_GAUNTLET:
				icon = cgs.media.earthIconWKnife;
				noAmmo = 0;
				break;
			case WP_MACHINEGUN:
				icon = cgs.media.earthIconWMp40;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_SHOTGUN:
				icon = cgs.media.earthIconWGatling;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.earthIconWMortar;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_RAILGUN:
				icon = cgs.media.earthIconWSniper;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.earthIconWNapalm;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_BFG:
				icon = cgs.media.earthIconWDualGatling;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				noAmmo = 0;
				break;
			case WP_PISTOL:
				icon = cgs.media.earthIconWLuger;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_HANDGRENADES:
				icon = cgs.media.earthIconWHandGrenade;
				if ( !CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			default:
				icon = cgs.media.noammoShader;
				break;
			}

			CG_DrawPic( x, y, 32, 32, icon );
			if ( earthWeaponOrder[i] == cg.weaponSelect ) {
				CG_DrawPic( x - 4, y - 4, 40, 40, cgs.media.selectShader );
			}
			if ( noAmmo ) {
				CG_DrawPic( x, y, 32, 32, cgs.media.noammoShader );
			}
			x += 40;
		}

		if ( cg_weapons[cg.weaponSelect].item ) {
			name = cg_weapons[cg.weaponSelect].item->pickup_name;
			if ( name ) {
				if ( !strcmp( name, "Gauntlet" ) ) {
					name = "Knife";
				} else if ( !strcmp( name, "Shotgun" ) ) {
					name = "Gatling Gun";
				} else if ( !strcmp( name, "Machinegun" ) ) {
					name = "MP-40";
				} else if ( !strcmp( name, "Grenade Launcher" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Rocket Launcher" ) ) {
					name = "Mortar";
				} else if ( !strcmp( name, "Lightning Gun" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Railgun" ) ) {
					name = "Sniper Rifle";
				} else if ( !strcmp( name, "Plasma Gun" ) ) {
					name = "Napalm Launcher";
				} else if ( !strcmp( name, "BFG" ) ) {
					name = "Dual Gatling Guns";
				} else if ( !strcmp( name, "Boomstick" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Pistol" ) ) {
					name = "Luger";
				} else if ( !strcmp( name, "Hand Grenades" ) ) {
					name = "Hand Grenades";
				} else if ( !strcmp( name, "Grappling Hook" ) ) {
					name = "Grappling Hook";
				} else {
					name = "Unknown Weapon";
				}
				w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
				x = ( SCREEN_WIDTH - w ) / 2;
				CG_DrawBigStringColor( x, y - 22, name, color );
			}
		}
		break;

	case CLASS_DOOM:
		bits = cg.snap->ps.stats[STAT_WEAPONS];
		count = 0;
		for ( i = 0; i < 10; i++ ) {
			if ( bits & ( 1 << doomWeaponOrder[i] ) ) {
				count++;
			}
		}

		x = 320 - count * 20;
		y = 380;

		for ( i = 0; i < 10; i++ ) {
			if ( !( bits & ( 1 << doomWeaponOrder[i] ) ) ) {
				continue;
			}

			CG_RegisterWeapon( i );
			noAmmo = 0;
			switch ( doomWeaponOrder[i] ) {
			case WP_GAUNTLET:
				icon = cgs.media.doomIconWFist;
				noAmmo = 0;
				break;
			case WP_MACHINEGUN:
				icon = cgs.media.doomIconWChainsaw;
				noAmmo = 0;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.doomIconWDoubleShotgun;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.doomIconWRocketLauncher;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_LIGHTNING:
				icon = cgs.media.doomIconWHeavyChaingun;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.doomIconWPlasmaRifle;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_BFG:
				icon = cgs.media.doomIconWBfg9k;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				noAmmo = 0;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.doomIconWSingleShotgun;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PISTOL:
				icon = cgs.media.doomIconWPistol;
				if ( !CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			default:
				icon = cgs.media.noammoShader;
				break;
			}

			CG_DrawPic( x, y, 32, 32, icon );
			if ( doomWeaponOrder[i] == cg.weaponSelect ) {
				CG_DrawPic( x - 4, y - 4, 40, 40, cgs.media.selectShader );
			}
			if ( noAmmo ) {
				CG_DrawPic( x, y, 32, 32, cgs.media.noammoShader );
			}
			x += 40;
		}

		if ( cg_weapons[cg.weaponSelect].item ) {
			name = cg_weapons[cg.weaponSelect].item->pickup_name;
			if ( name ) {
				if ( !strcmp( name, "Gauntlet" ) ) {
					name = "Fists";
				} else if ( !strcmp( name, "Shotgun" ) ) {
					name = "Combat Shotgun";
				} else if ( !strcmp( name, "Machinegun" ) ) {
					name = "Chainsaw";
				} else if ( !strcmp( name, "Grenade Launcher" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Rocket Launcher" ) ) {
					name = "Rocket Launcher";
				} else if ( !strcmp( name, "Lightning Gun" ) ) {
					name = "Heavy Chaingun";
				} else if ( !strcmp( name, "Railgun" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Plasma Gun" ) ) {
					name = "Plasma Rifle";
				} else if ( !strcmp( name, "BFG" ) ) {
					name = "BFG9000";
				} else if ( !strcmp( name, "Boomstick" ) ) {
					name = "12 Gauge";
				} else if ( !strcmp( name, "Pistol" ) ) {
					name = "Pistol";
				} else if ( !strcmp( name, "Hand Grenades" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Grappling Hook" ) ) {
					name = "Grappling Hook";
				} else {
					name = "Unknown Weapon";
				}
				w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
				x = ( SCREEN_WIDTH - w ) / 2;
				CG_DrawBigStringColor( x, y - 22, name, color );
			}
		}
		break;

	case CLASS_SLIPGATE:
		bits = cg.snap->ps.stats[STAT_WEAPONS];
		count = 0;
		for ( i = 0; i < 9; i++ ) {
			if ( bits & ( 1 << slipWeaponOrder[i] ) ) {
				count++;
			}
		}

		x = 320 - count * 20;
		y = 380;

		for ( i = 0; i < 9; i++ ) {
			if ( !( bits & ( 1 << slipWeaponOrder[i] ) ) ) {
				continue;
			}

			CG_RegisterWeapon( i );
			noAmmo = 0;
			switch ( slipWeaponOrder[i] ) {
			case WP_GAUNTLET:
				icon = cgs.media.slipIconWAxe;
				noAmmo = 0;
				break;
			case WP_MACHINEGUN:
				icon = cgs.media.slipIconWNailgun;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_SHOTGUN:
				icon = cgs.media.slipIconWDoubleShotgun;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.slipIconWGrenadeLauncher;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.slipIconWRocketLauncher;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_LIGHTNING:
				icon = cgs.media.slipIconWShaft;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.slipIconWSuperNailgun;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				noAmmo = 0;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.slipIconWSingleShotgun;
				if ( !CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			default:
				icon = cgs.media.noammoShader;
				break;
			}

			CG_DrawPic( x, y, 32, 32, icon );
			if ( slipWeaponOrder[i] == cg.weaponSelect ) {
				CG_DrawPic( x - 4, y - 4, 40, 40, cgs.media.selectShader );
			}
			if ( noAmmo ) {
				CG_DrawPic( x, y, 32, 32, cgs.media.noammoShader );
			}
			x += 40;
		}

		if ( cg_weapons[cg.weaponSelect].item ) {
			name = cg_weapons[cg.weaponSelect].item->pickup_name;
			if ( name ) {
				if ( !strcmp( name, "Gauntlet" ) ) {
					name = "Axe";
				} else if ( !strcmp( name, "Shotgun" ) ) {
					name = "Double Shotgun";
				} else if ( !strcmp( name, "Machinegun" ) ) {
					name = "Nailgun";
				} else if ( !strcmp( name, "Grenade Launcher" ) ) {
					name = "Grenade Launcher";
				} else if ( !strcmp( name, "Rocket Launcher" ) ) {
					name = "Rocket Launcher";
				} else if ( !strcmp( name, "Lightning Gun" ) ) {
					name = "Shaft";
				} else if ( !strcmp( name, "Railgun" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Plasma Gun" ) ) {
					name = "Super Nailgun";
				} else if ( !strcmp( name, "BFG" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Boomstick" ) ) {
					name = "Shotgun";
				} else if ( !strcmp( name, "Pistol" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Hand Grenades" ) ) {
					name = "You shouldn't have this";
				} else if ( !strcmp( name, "Grappling Hook" ) ) {
					name = "Grappling Hook";
				} else {
					name = "Unknown Weapon";
				}
				w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
				x = ( SCREEN_WIDTH - w ) / 2;
				CG_DrawBigStringColor( x, y - 22, name, color );
			}
		}
		break;

	case CLASS_STROGG:
		bits = cg.snap->ps.stats[STAT_WEAPONS];
		count = 0;
		for ( i = 0; i < 13; i++ ) {
			if ( bits & ( 1 << stroggWeaponOrder[i] ) ) {
				count++;
			}
		}

		x = 320 - count * 20;
		y = 380;

		for ( i = 0; i < 13; i++ ) {
			if ( !( bits & ( 1 << stroggWeaponOrder[i] ) ) ) {
				continue;
			}

			CG_RegisterWeapon( i );
			noAmmo = 0;
			switch ( stroggWeaponOrder[i] ) {
			case WP_MACHINEGUN:
				icon = cgs.media.stroggIconWMachinegun;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_SHOTGUN:
				icon = cgs.media.stroggIconWSuperShotgun;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.stroggIconWGrenadeLauncher;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.stroggIconWRocketLauncher;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_LIGHTNING:
				icon = cgs.media.stroggIconWChaingun;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_RAILGUN:
				icon = cgs.media.stroggIconWRailgun;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.stroggIconWHyperblaster;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_BFG:
				icon = cgs.media.stroggIconWBfg10k;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_PISTOL:
				icon = cgs.media.stroggIconWBlaster;
				noAmmo = 0;
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				noAmmo = 0;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.stroggIconWSingleShotgun;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			case WP_HANDGRENADES:
				icon = cgs.media.stroggIconWHandGrenade;
				if ( !CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
					noAmmo = 1;
				}
				break;
			default:
				icon = cgs.media.noammoShader;
				break;
			}

			CG_DrawPic( x, y, 32, 32, icon );
			if ( stroggWeaponOrder[i] == cg.weaponSelect ) {
				CG_DrawPic( x - 4, y - 4, 40, 40, cgs.media.selectShader );
			}
			if ( noAmmo ) {
				CG_DrawPic( x, y, 32, 32, cgs.media.noammoShader );
			}
			x += 40;
		}

		if ( cg_weapons[cg.weaponSelect].item ) {
			name = cg_weapons[cg.weaponSelect].item->pickup_name;
			if ( name ) {
				if ( !strcmp( name, "Shotgun" ) ) {
					name = "Super Shotgun";
				} else if ( !strcmp( name, "Machinegun" ) ) {
					name = "Machinegun";
				} else if ( !strcmp( name, "Grenade Launcher" ) ) {
					name = "Grenade Launcher";
				} else if ( !strcmp( name, "Rocket Launcher" ) ) {
					name = "Rocket Launcher";
				} else if ( !strcmp( name, "Lightning Gun" ) ) {
					name = "Chaingun";
				} else if ( !strcmp( name, "Railgun" ) ) {
					name = "Railgun";
				} else if ( !strcmp( name, "Plasma Gun" ) ) {
					name = "Hyperblaster";
				} else if ( !strcmp( name, "BFG" ) ) {
					name = "BFG10K";
				} else if ( !strcmp( name, "Boomstick" ) ) {
					name = "Shotgun";
				} else if ( !strcmp( name, "Pistol" ) ) {
					name = "Blaster";
				} else if ( !strcmp( name, "Hand Grenades" ) ) {
					name = "Hand Grenades";
				} else if ( !strcmp( name, "Grappling Hook" ) ) {
					name = "Grappling Hook";
				} else {
					name = "Unknown Weapon";
				}
				w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
				x = ( SCREEN_WIDTH - w ) / 2;
				CG_DrawBigStringColor( x, y - 22, name, color );
			}
		}
		break;

	case CLASS_ARENA:
	default:
		bits = cg.snap->ps.stats[STAT_WEAPONS];
		count = 0;
		for ( i = 1; i < 16; i++ ) {
			if ( bits & ( 1 << i ) ) {
				count++;
			}
		}

		x = 320 - count * 20;
		y = 380;

		for ( i = 1; i < 16; i++ ) {
			if ( !( bits & ( 1 << i ) ) ) {
				continue;
			}

			CG_RegisterWeapon( i );

			CG_DrawPic( x, y, 32, 32, cg_weapons[i].weaponIcon );
			if ( i == cg.weaponSelect ) {
				CG_DrawPic( x - 4, y - 4, 40, 40, cgs.media.selectShader );
			}
			if ( !CG_WeaponSelectable( i ) ) {
				CG_DrawPic( x, y, 32, 32, cgs.media.noammoShader );
			}
			x += 40;
		}

		if ( cg_weapons[cg.weaponSelect].item ) {
			name = cg_weapons[cg.weaponSelect].item->pickup_name;
			if ( name ) {
				w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
				x = ( SCREEN_WIDTH - w ) / 2;
				CG_DrawBigStringColor( x, y - 22, name, color );
			}
		}
		break;
	}

	trap_R_SetColor( NULL );
}

/*
===============
CG_NextWeapon_f
===============
*/
void CG_NextWeapon_f( void ) {
	int				i;
	int				idx = 0;
	int				original;
	int				clientNum;
	clientInfo_t	*ci;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	if ( !cg.snap ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		return;
	}

	cg.weaponSelectTime = cg.time;
	original = cg.weaponSelect;

	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		for ( i = 0; i < 10; i++ ) {
			if ( earthWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 10; i++ ) {
			idx++;
			if ( idx == 10 ) {
				idx = 1;
			}
			if ( CG_WeaponSelectable( earthWeaponOrder[idx] ) ) {
				cg.weaponSelect = earthWeaponOrder[idx];
				break;
			}
		}
		if ( i == 10 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_DOOM:
		for ( i = 0; i < 10; i++ ) {
			if ( doomWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 10; i++ ) {
			idx++;
			if ( idx == 10 ) {
				idx = 1;
			}
			if ( CG_WeaponSelectable( doomWeaponOrder[idx] ) ) {
				cg.weaponSelect = doomWeaponOrder[idx];
				break;
			}
		}
		if ( i == 10 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_SLIPGATE:
		for ( i = 0; i < 9; i++ ) {
			if ( slipWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 9; i++ ) {
			idx++;
			if ( idx == 9 ) {
				idx = 1;
			}
			if ( CG_WeaponSelectable( slipWeaponOrder[idx] ) ) {
				cg.weaponSelect = slipWeaponOrder[idx];
				break;
			}
		}
		if ( i == 9 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_STROGG:
		for ( i = 0; i < 12; i++ ) {
			if ( stroggWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 12; i++ ) {
			idx++;
			if ( idx == 12 ) {
				idx = 0;
			}
			if ( CG_WeaponSelectable( stroggWeaponOrder[idx] ) ) {
				cg.weaponSelect = stroggWeaponOrder[idx];
				break;
			}
		}
		if ( i == 12 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_ARENA:
	default:
		for ( i = 0; i < 16; i++ ) {
			cg.weaponSelect++;
			if ( cg.weaponSelect == 16 ) {
				cg.weaponSelect = 0;
			}
			if ( cg.weaponSelect == WP_GAUNTLET ) {
				continue;
			}
			if ( CG_WeaponSelectable( cg.weaponSelect ) ) {
				break;
			}
		}
		if ( i == 16 ) {
			cg.weaponSelect = original;
		}
		break;
	}
}

/*
===============
CG_PrevWeapon_f
===============
*/
void CG_PrevWeapon_f( void ) {
	int				i;
	int				idx;
	int				original;
	int				clientNum;
	clientInfo_t	*ci;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	if ( !cg.snap ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		return;
	}

	cg.weaponSelectTime = cg.time;
	original = cg.weaponSelect;
	cg.weaponSelectTime = cg.time;
	original = cg.weaponSelect;

	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		for ( i = 0; i < 10; i++ ) {
			if ( earthWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 10; i++ ) {
			idx--;
			if ( idx <= 0 ) {
				idx = 9;
			}
			if ( CG_WeaponSelectable( earthWeaponOrder[idx] ) ) {
				cg.weaponSelect = earthWeaponOrder[idx];
				break;
			}
		}
		if ( i == 10 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_DOOM:
		for ( i = 0; i < 10; i++ ) {
			if ( doomWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 10; i++ ) {
			idx--;
			if ( idx <= 0 ) {
				idx = 9;
			}
			if ( CG_WeaponSelectable( doomWeaponOrder[idx] ) ) {
				cg.weaponSelect = doomWeaponOrder[idx];
				break;
			}
		}
		if ( i == 10 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_SLIPGATE:
		for ( i = 0; i < 9; i++ ) {
			if ( slipWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 9; i++ ) {
			idx--;
			if ( idx <= 0 ) {
				idx = 9;
			}
			if ( CG_WeaponSelectable( slipWeaponOrder[idx] ) ) {
				cg.weaponSelect = slipWeaponOrder[idx];
				break;
			}
		}
		if ( i == 9 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_STROGG:
		for ( i = 0; i < 12; i++ ) {
			if ( stroggWeaponOrder[i] == original ) {
				idx = i;
				break;
			}
		}
		for ( i = 0; i < 12; i++ ) {
			idx--;
			if ( idx == -1 ) {
				idx = 12;
			}
			if ( CG_WeaponSelectable( stroggWeaponOrder[idx] ) ) {
				cg.weaponSelect = stroggWeaponOrder[idx];
				break;
			}
		}
		if ( i == 12 ) {
			cg.weaponSelect = original;
		}
		break;

	case CLASS_ARENA:
	default:
		for ( i = 0; i < 16; i++ ) {
			cg.weaponSelect--;
			if ( cg.weaponSelect == 0 ) {
				cg.weaponSelect = 15;
			}
			if ( cg.weaponSelect == WP_GAUNTLET ) {
				continue;
			}
			if ( CG_WeaponSelectable( cg.weaponSelect ) ) {
				break;
			}
		}
		if ( i == 16 ) {
			cg.weaponSelect = original;
		}
		break;
	}
}

/*
===============
CG_Weapon_f
===============
*/
void CG_Weapon_f( void ) {
	int				num;
	clientInfo_t	*ci;
	int				clientNum;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	if ( !cg.snap ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		return;
	}

	num = atoi( CG_Argv( 1 ) );

	if ( ( ci->playerClass == CLASS_STROGG || ci->playerClass == CLASS_EARTH ) &&
		num == WP_HANDGRENADES && !cg.snap->ps.ammo[WP_HANDGRENADES] ) {
		if ( cg.weaponSelect != WP_HANDGRENADES ) {
			CG_Printf( "Out of item:  Grenades\n" );
		}
		return;
	}

	if ( num < 1 || num > 15 ) {
		return;
	}

	cg.weaponSelectTime = cg.time;

	if ( !( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << num ) ) ) {
		return;
	}

	cg.weaponSelect = num;
}

/*
===============
CG_FlipWeapon_f
===============
*/
void CG_FlipWeapon_f( void ) {
	int				num;
	int				clientNum;
	clientInfo_t	*ci;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	if ( !cg.snap ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		return;
	}

	if ( ci->playerClass != CLASS_DOOM ) {
		CG_Printf( "You must be the Doom Warriors class to use this command.\n" );
		return;
	}

	num = atoi( CG_Argv( 1 ) );
	if ( num != 3 && num != 1 ) {
		CG_Printf( "Usage: Shotguns = Flipweapon 3  Chainsaw/Fist = Flipweapon 1\n" );
		return;
	}

	cg.weaponSelectTime = cg.time;

	switch ( num ) {
	case 3:
		if ( ( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_BOOMSTICK ) ) &&
			( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_SHOTGUN ) ) ) {
			if ( cg.weaponSelect == WP_SHOTGUN || !CG_WeaponSelectable( WP_SHOTGUN ) ) {
				cg.weaponSelect = WP_BOOMSTICK;
			} else {
				cg.weaponSelect = WP_SHOTGUN;
			}
		} else if ( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_SHOTGUN ) ) {
			cg.weaponSelect = WP_SHOTGUN;
		} else if ( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_BOOMSTICK ) ) {
			cg.weaponSelect = WP_BOOMSTICK;
		}
		break;

	case 1:
		if ( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << WP_MACHINEGUN ) ) {
			if ( cg.weaponSelect == WP_MACHINEGUN ) {
				cg.weaponSelect = WP_GAUNTLET;
			} else {
				cg.weaponSelect = WP_MACHINEGUN;
			}
		} else {
			cg.weaponSelect = WP_GAUNTLET;
		}
		break;
	}
}

/*
===================
CG_OutOfAmmoChange

The current weapon has just run out of ammo
===================
*/
void CG_OutOfAmmoChange( void ) {
	int				i;
	int				clientNum;
	clientInfo_t	*ci;

	clientNum = cg.snap->ps.clientNum;
	ci = &cgs.clientinfo[ clientNum ];

	cg.weaponSelectTime = cg.time;

	switch ( ci->playerClass ) {
	case CLASS_EARTH:
		for ( i = 7; i > -1; i-- ) {
			if ( earthWeaponOrder[i] == cg.snap->ps.weapon ) {
				continue;
			}
			if ( CG_WeaponSelectable( earthWeaponOrder[i] ) ) {
				cg.weaponSelect = earthWeaponOrder[i];
				break;
			}
		}
		break;

	case CLASS_DOOM:
		for ( i = 8; i > -1; i-- ) {
			if ( doomWeaponOrder[i] == cg.snap->ps.weapon ) {
				continue;
			}
			if ( CG_WeaponSelectable( doomWeaponOrder[i] ) ) {
				cg.weaponSelect = doomWeaponOrder[i];
				break;
			}
		}
		break;

	case CLASS_SLIPGATE:
		for ( i = 7; i > -1; i-- ) {
			if ( slipWeaponOrder[i] == cg.snap->ps.weapon ) {
				continue;
			}
			if ( CG_WeaponSelectable( slipWeaponOrder[i] ) ) {
				cg.weaponSelect = slipWeaponOrder[i];
				break;
			}
		}
		break;

	case CLASS_STROGG:
		for ( i = 9; i > -1; i-- ) {
			if ( stroggWeaponOrder[i] == cg.snap->ps.weapon ) {
				continue;
			}
			if ( CG_WeaponSelectable( stroggWeaponOrder[i] ) ) {
				cg.weaponSelect = stroggWeaponOrder[i];
				break;
			}
		}
		break;

	case CLASS_ARENA:
	default:
		for ( i = 15; i > 0; i-- ) {
			if ( i == cg.snap->ps.weapon ) {
				continue;
			}
			if ( CG_WeaponSelectable( i ) ) {
				cg.weaponSelect = i;
				break;
			}
		}
		break;
	}
}

/*
===================================================================================================

WEAPON EVENTS

===================================================================================================
*/

/*
================
CG_Shooter
================
*/
void CG_Shooter( centity_t *cent ) {
	int				weaponNum;
	weaponInfo_t	*weapon;

	weaponNum = cent->currentState.weapon;
	CG_RegisterWeapon( weaponNum );
	weapon = &cg_weapons[ weaponNum ];

	if ( !( cent->currentState.eFlags & EF_FIRING ) ) {
		cent->pe.lightningFiring = qfalse;
	}

	switch ( cent->currentState.eType ) {
	case ET_EARTH_SHOOTER:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->earth.firingSound ) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->earth.firingSound );
		}
		if ( ( cent->currentState.eFlags & EF_FIRING ) && cent->currentState.weapon == WP_PLASMAGUN ) {
			CG_EarthFlame( cent, cent->currentState.pos.trBase );
		}
		break;

	case ET_DOOM_SHOOTER:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->doom.firingSound ) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->doom.firingSound );
		}
		break;

	case ET_SLIPGATE_SHOOTER:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->slip.firingSound ) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->slip.firingSound );
		}
		if ( ( cent->currentState.eFlags & EF_FIRING ) && cent->currentState.weapon == WP_LIGHTNING ) {
			CG_SlipgateLightning( cent, cent->currentState.pos.trBase );
		}
		break;

	case ET_STROGG_SHOOTER:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->strogg.firingSound ) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->strogg.firingSound );
		}
		break;

	case ET_SHOOTER:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && weapon->firingSound ) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound );
		}
		if ( ( cent->currentState.eFlags & EF_FIRING ) && cent->currentState.weapon == WP_LIGHTNING ) {
			CG_LightningBolt( cent, cent->currentState.pos.trBase );
		}
		break;

	case ET_SHOOTER2:
		if ( ( cent->currentState.eFlags & EF_FIRING ) && cent->currentState.weapon == WP_RAILGUN ) {
			CG_LaserBeam( cent, cent->currentState.pos.trBase );
		}
		break;
	}
}

/*
================
CG_FireWeapon

Caused by an EV_FIRE_WEAPON event
================
*/
void CG_FireWeapon( centity_t *cent, int altWeapon ) {
	int				c;
	int				playerClass;
	weaponInfo_t	*weap;
	entityState_t	*ent;
	clientInfo_t	*ci;
	burstFire_t		*bf;

	playerClass = 0;
	bf = &cg_burstFire[ cent->currentState.clientNum ];
	ent = &cent->currentState;
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cent->currentState.eType == ET_EARTH_SHOOTER ||
		cent->currentState.eType == ET_DOOM_SHOOTER ||
		cent->currentState.eType == ET_SLIPGATE_SHOOTER ||
		cent->currentState.eType == ET_STROGG_SHOOTER ||
		cent->currentState.eType == ET_SHOOTER ||
		cent->currentState.eType == ET_SHOOTER2 ) {
		switch ( cent->currentState.eType ) {
		case ET_EARTH_SHOOTER:
			playerClass = CLASS_EARTH;
			break;
		case ET_DOOM_SHOOTER:
			playerClass = CLASS_DOOM;
			break;
		case ET_SLIPGATE_SHOOTER:
			playerClass = CLASS_SLIPGATE;
			break;
		case ET_STROGG_SHOOTER:
			playerClass = CLASS_STROGG;
			break;
		case ET_SHOOTER:
		case ET_SHOOTER2:
			playerClass = CLASS_ARENA;
			break;
		}
	} else {
		playerClass = ci->playerClass;
	}

	if ( ent->weapon == WP_NONE ) {
		return;
	}
	if ( ent->weapon >= WP_NUM_WEAPONS ) {
		CG_Error( "CG_FireWeapon: ent->weapon >= WP_NUM_WEAPONS" );
		return;
	}

	if ( altWeapon ) {
		if ( ent->weapon == WP_SHOTGUN ) {
			weap = &cg_weapons[ WP_BOOMSTICK ];
		} else if ( ent->weapon == WP_PLASMAGUN ) {
			weap = &cg_weapons[ WP_MACHINEGUN ];
		}
	} else {
		weap = &cg_weapons[ ent->weapon ];
	}

	// mark the entity as muzzle flashing, so when it is added it will
	// append the flash to the weapon model
	if ( cent->currentState.eType != ET_EARTH_SHOOTER &&
		cent->currentState.eType != ET_DOOM_SHOOTER &&
		cent->currentState.eType != ET_SLIPGATE_SHOOTER &&
		cent->currentState.eType != ET_STROGG_SHOOTER &&
		cent->currentState.eType != ET_SHOOTER &&
		cent->currentState.eType != ET_SHOOTER2 ) {
		bf->muzzleFlash = 1;
	}

	// lightning gun only does this this on initial press
	if ( ent->weapon == WP_LIGHTNING &&
		( playerClass == CLASS_ARENA || playerClass == CLASS_SLIPGATE ) &&
		cent->pe.lightningFiring ) {
		return;
	}

	// play quad sound if needed
	if ( ( cent->currentState.powerups & ( 1 << PW_QUAD ) ) && cent->currentState.weapon != WP_GRAPPLING_HOOK ) {
		trap_S_StartSound( NULL, cent->currentState.number, CHAN_AUTO, cgs.media.quadSound );
	}
	if ( ( cent->currentState.powerups & ( 1 << PW_TIMEACCEL ) ) && cent->currentState.weapon != WP_GRAPPLING_HOOK ) {
		trap_S_StartSound( NULL, cent->currentState.number, CHAN_AUTO, cgs.media.techTimeAccelSound );
	}
	if ( ( cent->currentState.powerups & ( 1 << PW_AMPLIFIER ) ) && cent->currentState.weapon != WP_GRAPPLING_HOOK ) {
		trap_S_StartSound( NULL, cent->currentState.number, CHAN_AUTO, cgs.media.techPowerAmpSound );
	}

	if ( cent->currentState.eType == ET_EARTH_SHOOTER ||
		cent->currentState.eType == ET_DOOM_SHOOTER ||
		cent->currentState.eType == ET_SLIPGATE_SHOOTER ||
		cent->currentState.eType == ET_STROGG_SHOOTER ||
		cent->currentState.eType == ET_SHOOTER ||
		cent->currentState.eType == ET_SHOOTER2 ) {
		cent->pe.lightningFiring = qtrue;
	}

	switch ( playerClass ) {
	case CLASS_EARTH:
		for ( c = 0; c < 4; c++ ) {
			if ( !weap->earth.flashSound[c] ) {
				break;
			}
		}
		if ( c > 0 ) {
			c = rand() % c;
			if ( weap->earth.flashSound[c] ) {
				trap_S_StartSound( NULL, ent->number, CHAN_WEAPON, weap->earth.flashSound[c] );
			}
		}
		if ( cent->currentState.eType != ET_EARTH_SHOOTER && weap->earth.ejectBrassFunc && cg_brassTime.integer > 0 ) {
			weap->earth.ejectBrassFunc( cent );
		}
		break;

	case CLASS_DOOM:
		for ( c = 0; c < 4; c++ ) {
			if ( !weap->doom.flashSound[c] ) {
				break;
			}
		}
		if ( c > 0 ) {
			c = rand() % c;
			if ( weap->doom.flashSound[c] ) {
				trap_S_StartSound( NULL, ent->number, CHAN_WEAPON, weap->doom.flashSound[c] );
			}
		}
		if ( cent->currentState.eType != ET_DOOM_SHOOTER && weap->doom.ejectBrassFunc && cg_brassTime.integer > 0 ) {
			weap->doom.ejectBrassFunc( cent );
		}
		break;

	case CLASS_SLIPGATE:
		for ( c = 0; c < 4; c++ ) {
			if ( !weap->slip.flashSound[c] ) {
				break;
			}
		}
		if ( c > 0 ) {
			c = rand() % c;
			if ( weap->slip.flashSound[c] ) {
				trap_S_StartSound( NULL, ent->number, CHAN_WEAPON, weap->slip.flashSound[c] );
			}
		}
		if ( cent->currentState.eType != ET_SLIPGATE_SHOOTER && weap->slip.ejectBrassFunc && cg_brassTime.integer > 0 ) {
			weap->slip.ejectBrassFunc( cent );
		}
		break;

	case CLASS_STROGG:
		for ( c = 0; c < 4; c++ ) {
			if ( !weap->strogg.flashSound[c] ) {
				break;
			}
		}
		if ( c > 0 ) {
			c = rand() % c;
			if ( weap->strogg.flashSound[c] ) {
				trap_S_StartSound( NULL, ent->number, CHAN_WEAPON, weap->strogg.flashSound[c] );
			}
		}
		if ( cent->currentState.eType != ET_STROGG_SHOOTER && weap->strogg.ejectBrassFunc && cg_brassTime.integer > 0 ) {
			weap->strogg.ejectBrassFunc( cent );
		}
		break;

	case CLASS_ARENA:
	default:
		for ( c = 0; c < 4; c++ ) {
			if ( !weap->flashSound[c] ) {
				break;
			}
		}
		if ( c > 0 ) {
			c = rand() % c;
			if ( weap->flashSound[c] ) {
				trap_S_StartSound( NULL, ent->number, CHAN_WEAPON, weap->flashSound[c] );
			}
		}
		if ( cent->currentState.eType != ET_SHOOTER && cent->currentState.eType != ET_SHOOTER2 &&
			weap->ejectBrassFunc && cg_brassTime.integer > 0 ) {
			weap->ejectBrassFunc( cent );
		}
		break;
	}

	if ( ( playerClass == CLASS_STROGG || playerClass == CLASS_EARTH ) &&
		cent->currentState.clientNum == cg.predictedPlayerState.clientNum &&
		!cg.renderingThirdPerson && cg_weaponkick.integer ) {
		cent->weaponKick = 1;
	}
}

/*
=================
CG_ArenaMissileHitWall

Caused by an EV_MISSILE_MISS event, or directly by local bullet tracing
=================
*/
void CG_ArenaMissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType, int generic1 ) {
	vec3_t			lightColor;
	qhandle_t		mark;
	sfxHandle_t		sfx;
	qhandle_t		mod;
	float			radius;
	qhandle_t		shader;
	localEntity_t	*le;
	qboolean		alphaFade;
	qboolean		isSprite;
	float			light;
	int				duration;
	int				r;
	vec3_t			sprOrg;
	vec3_t			sprVel;

	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	// set defaults
	isSprite = qfalse;
	duration = 600;

	switch ( weapon ) {
	default:
	case WP_LIGHTNING:
		// no explosion at LG impact, it is added with the beam
		r = rand() & 3;
		if ( r < 2 ) {
			sfx = cgs.media.sfx_lghit2;
		} else if ( r == 2 ) {
			sfx = cgs.media.sfx_lghit1;
		} else {
			sfx = cgs.media.sfx_lghit3;
		}
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;

	case WP_GRENADE_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.grenadeExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		break;

	case WP_ROCKET_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.rocketExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		duration = 1000;
		lightColor[0] = 1;
		lightColor[1] = 0.75;
		lightColor[2] = 0.0;
		if ( cg_oldRocket.integer == 0 ) {
			// explosion sprite animation
			VectorMA( origin, 24, dir, sprOrg );
			VectorScale( dir, 64, sprVel );

			CG_ParticleExplosion( "explode1", sprOrg, sprVel, 1400, 20, 30 );
		}
		break;

	case WP_RAILGUN:
		mod = cgs.media.ringFlashModel;
		shader = cgs.media.railExplosionShader;
		sfx = cgs.media.sfx_plasmaexp;
		mark = cgs.media.energyMarkShader;
		radius = 24;
		break;

	case WP_PLASMAGUN:
		mod = cgs.media.ringFlashModel;
		shader = cgs.media.plasmaExplosionShader;
		sfx = cgs.media.sfx_plasmaexp;
		mark = cgs.media.energyMarkShader;
		radius = 16;
		break;

	case WP_BFG:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.bfgExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 32;
		isSprite = qtrue;
		if ( generic1 ) {
			light = 500;
			lightColor[0] = 0;
			lightColor[1] = 0.75;
			lightColor[2] = 0.1;
		}
		break;

	case WP_SHOTGUN:
		mod = cgs.media.bulletFlashModel;
		shader = cgs.media.bulletExplosionShader;
		mark = cgs.media.bulletMarkShader;
		sfx = 0;
		radius = 4;
		break;

	case WP_GRAPPLING_HOOK:
		sfx = cgs.media.grappleHitSound;
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;

	case WP_MACHINEGUN:
		mod = cgs.media.bulletFlashModel;
		shader = cgs.media.bulletExplosionShader;
		mark = cgs.media.bulletMarkShader;

		r = rand() & 3;
		if ( r == 0 ) {
			sfx = cgs.media.sfx_ric1;
		} else if ( r == 1 ) {
			sfx = cgs.media.sfx_ric2;
		} else {
			sfx = cgs.media.sfx_ric3;
		}

		radius = 8;
		break;
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	//
	// create the explosion
	//
	if ( mod ) {
		le = CG_MakeExplosion( origin, dir,
							   mod, shader,
							   duration, isSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		if ( weapon == WP_RAILGUN ) {
			if ( cgs.gametype >= GT_TEAM ) {
				if ( cgs.clientinfo[clientNum].team == TEAM_BLUE ) {
					le->color[0] = 0;
					le->color[1] = 0;
					le->color[2] = 1;
					le->color[3] = 1;
				} else {
					le->color[0] = 1;
					le->color[1] = 0;
					le->color[2] = 0;
					le->color[3] = 1;
				}
			} else {
				// colorize with client color
				VectorCopy( cgs.clientinfo[clientNum].color2, le->color );
			}
		}
	}

	//
	// impact mark
	//
	alphaFade = ( mark == cgs.media.energyMarkShader );	// plasma fades alpha, all others fade color
	if ( weapon == WP_RAILGUN ) {
		float	*color;
		if ( cgs.gametype >= GT_TEAM ) {
			vec3_t	color;
			if ( cgs.clientinfo[clientNum].team == TEAM_BLUE ) {
				color[0] = 0;
				color[1] = 0;
				color[2] = 1;
			} else {
				color[0] = 1;
				color[1] = 0;
				color[2] = 0;
			}
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		} else {
			float	*color;
			// colorize with client color
			color = cgs.clientinfo[clientNum].color2;
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		}
	} else {
		CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );
	}
}

/*
=================
CG_ArenaMissileHitPlayer
=================
*/
void CG_ArenaMissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum, int generic1 ) {
	CG_Bleed( origin, entityNum );

	// some weapons will make an explosion with the blood, while
	// others will just make the blood
	switch ( weapon ) {
	case WP_GRENADE_LAUNCHER:
	case WP_ROCKET_LAUNCHER:
		CG_ArenaMissileHitWall( weapon, 0, origin, dir, IMPACTSOUND_FLESH, generic1 );
		break;
	default:
		break;
	}

	if ( generic1 && weapon == WP_BFG ) {
		CG_ArenaMissileHitWall( weapon, 0, origin, dir, IMPACTSOUND_FLESH, generic1 );
	}
}

/*
============================================================================

SHOTGUN TRACING

============================================================================
*/

/*
================
CG_ShotgunPellet
================
*/
static void CG_ShotgunPellet( vec3_t start, vec3_t end, int skipNum, int weapon, int playerClass ) {
	trace_t		tr;
	int			sourceContentType, destContentType;

	CG_Trace( &tr, start, NULL, NULL, end, skipNum, MASK_SHOT );

	sourceContentType = trap_CM_PointContents( start, 0 );
	destContentType = trap_CM_PointContents( tr.endpos, 0 );

	if ( cg_tracerChance.value > 0 ) {
		if ( ( playerClass == CLASS_STROGG && weapon == WP_LIGHTNING ) ||
			( playerClass == CLASS_EARTH && ( weapon == WP_SHOTGUN || weapon == WP_BFG ) ) ) {
			if ( random() < cg_tracerChance.value ) {
				CG_Tracer( start, end );
			}
		}
	}

	// FIXME: should probably move this cruft into CG_BubbleTrail
	if ( sourceContentType == destContentType ) {
		if ( sourceContentType & CONTENTS_WATER ) {
			CG_BubbleTrail( start, tr.endpos, 32 );
		}
	} else if ( sourceContentType & CONTENTS_WATER ) {
		trace_t trace;

		trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
		CG_BubbleTrail( start, trace.endpos, 32 );
	} else if ( destContentType & CONTENTS_WATER ) {
		trace_t trace;

		trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
		CG_BubbleTrail( tr.endpos, trace.endpos, 32 );
	}

	if ( tr.surfaceFlags & SURF_NOIMPACT ) {
		return;
	}

	switch ( playerClass ) {
	case CLASS_EARTH:
		if ( cg_entities[tr.entityNum].currentState.eType == ET_PLAYER ) {
			CG_EarthMissileHitPlayer( weapon, tr.endpos, tr.plane.normal, tr.entityNum );
		} else {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				return;
			}
			if ( tr.surfaceFlags & SURF_METALSTEPS ) {
				CG_EarthMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_METAL, tr.surfaceFlags );
			} else {
				CG_EarthMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_DEFAULT, tr.surfaceFlags );
			}
		}
		break;

	case CLASS_DOOM:
		if ( cg_entities[tr.entityNum].currentState.eType == ET_PLAYER ) {
			CG_DoomMissileHitPlayer( weapon, tr.endpos, tr.plane.normal, tr.entityNum, 0 );
		} else {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				return;
			}
			if ( tr.surfaceFlags & SURF_METALSTEPS ) {
				CG_DoomMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_METAL );
			} else {
				CG_DoomMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_DEFAULT );
			}
		}
		break;

	case CLASS_SLIPGATE:
		if ( cg_entities[tr.entityNum].currentState.eType == ET_PLAYER ) {
			CG_SlipgateMissileHitPlayer( weapon, tr.endpos, tr.plane.normal, tr.entityNum );
		} else {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				return;
			}
			if ( tr.surfaceFlags & SURF_METALSTEPS ) {
				CG_SlipgateMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_METAL );
			} else {
				CG_SlipgateMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_DEFAULT );
			}
		}
		break;

	case CLASS_STROGG:
		if ( cg_entities[tr.entityNum].currentState.eType == ET_PLAYER ) {
			CG_MissileHitPlayer( weapon, tr.endpos, tr.plane.normal, tr.entityNum );
		} else {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				return;
			}
			if ( tr.surfaceFlags & SURF_METALSTEPS ) {
				CG_MissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_METAL );
			} else {
				CG_MissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_DEFAULT );
			}
		}
		break;

	case CLASS_ARENA:
	default:
		if ( cg_entities[tr.entityNum].currentState.eType == ET_PLAYER ) {
			CG_ArenaMissileHitPlayer( weapon, tr.endpos, tr.plane.normal, tr.entityNum, 0 );
		} else {
			if ( tr.surfaceFlags & SURF_NOIMPACT ) {
				return;
			}
			if ( tr.surfaceFlags & SURF_METALSTEPS ) {
				CG_ArenaMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_METAL, 0 );
			} else {
				CG_ArenaMissileHitWall( weapon, 0, tr.endpos, tr.plane.normal, IMPACTSOUND_DEFAULT, 0 );
			}
		}
		break;
	}
}

/*
================
CG_ShotgunPattern

Perform the same traces the server did to locate the
hit splashes
================
*/
static void CG_ShotgunPattern( vec3_t origin, vec3_t angles, int seed, int otherEntNum, int weapon, int playerClass, int count, int hspread, int vspread ) {
	vec3_t	end;
	float	r, u;
	int		i;

	AngleVectors( angles, forward, right, up );

	// generate the "random" spread pattern
	for ( i = 0; i < count; i++ ) {
		r = Q_crandom( &seed ) * hspread * 16;
		u = Q_crandom( &seed ) * vspread * 16;
		VectorMA( origin, 8192 * 16, forward, end );
		VectorMA( end, r, right, end );
		VectorMA( end, u, up, end );

		CG_ShotgunPellet( origin, end, otherEntNum, weapon, playerClass );
	}
}

/*
==============
CG_ShotgunFire
==============
*/
void CG_ShotgunFire( entityState_t *es, int playerClass, int count, int hspread, int vspread ) {
	vec3_t	v;
	int		contents;

	AngleVectors( es->origin2, v, NULL, NULL );
	VectorMA( es->pos.trBase, 32, v, v );

	if ( ( es->weapon == WP_SHOTGUN || es->weapon == WP_BOOMSTICK ) &&
		( playerClass == CLASS_ARENA || playerClass == CLASS_DOOM || playerClass == CLASS_SLIPGATE || playerClass == CLASS_STROGG ) ) {
		if ( cgs.glconfig.hardwareType != GLHW_RAGEPRO ) {
			vec3_t	upVec;

			// ragepro can't alpha fade, so don't create the smoke puff
			contents = trap_CM_PointContents( es->pos.trBase, 0 );
			if ( !( contents & CONTENTS_WATER ) ) {
				VectorSet( upVec, 0, 0, 8 );
				CG_SmokePuff( v, upVec, 32, 1, 1, 1, 0.33f, 900, cg.time, 0, LEF_PUFF_DONT_SCALE, cgs.media.shotgunSmokePuffShader );
			}
		}
	}

	CG_ShotgunPattern( es->pos.trBase, es->origin2, es->eventParm, es->otherEntityNum, es->weapon, playerClass, count, hspread, vspread );
}

/*
============================================================================

BULLETS

============================================================================
*/


/*
===============
CG_Tracer
===============
*/
void CG_Tracer( vec3_t source, vec3_t dest ) {
	vec3_t		forward, right;
	polyVert_t	verts[4];
	vec3_t		line;
	float		len, begin, end;
	vec3_t		start, finish;
	vec3_t		midpoint;

	// tracer
	VectorSubtract( dest, source, forward );
	len = VectorNormalize( forward );

	// start at least a little ways from the muzzle
	if ( len < 100 ) {
		return;
	}
	begin = 50 + random() * ( len - 60 );
	end = begin + cg_tracerLength.value;
	if ( end > len ) {
		end = len;
	}
	VectorMA( source, begin, forward, start );
	VectorMA( source, end, forward, finish );

	line[0] = DotProduct( forward, cg.refdef.viewaxis[1] );
	line[1] = DotProduct( forward, cg.refdef.viewaxis[2] );

	VectorScale( cg.refdef.viewaxis[1], line[1], right );
	VectorMA( right, -line[0], cg.refdef.viewaxis[2], right );
	VectorNormalize( right );

	VectorMA( finish, cg_tracerWidth.value, right, verts[0].xyz );
	verts[0].st[0] = 0;
	verts[0].st[1] = 1;
	verts[0].modulate[0] = 255;
	verts[0].modulate[1] = 255;
	verts[0].modulate[2] = 255;
	verts[0].modulate[3] = 255;

	VectorMA( finish, -cg_tracerWidth.value, right, verts[1].xyz );
	verts[1].st[0] = 1;
	verts[1].st[1] = 0;
	verts[1].modulate[0] = 255;
	verts[1].modulate[1] = 255;
	verts[1].modulate[2] = 255;
	verts[1].modulate[3] = 255;

	VectorMA( start, -cg_tracerWidth.value, right, verts[2].xyz );
	verts[2].st[0] = 1;
	verts[2].st[1] = 1;
	verts[2].modulate[0] = 255;
	verts[2].modulate[1] = 255;
	verts[2].modulate[2] = 255;
	verts[2].modulate[3] = 255;

	VectorMA( start, cg_tracerWidth.value, right, verts[3].xyz );
	verts[3].st[0] = 0;
	verts[3].st[1] = 0;
	verts[3].modulate[0] = 255;
	verts[3].modulate[1] = 255;
	verts[3].modulate[2] = 255;
	verts[3].modulate[3] = 255;

	trap_R_AddPolyToScene( cgs.media.tracerShader, 4, verts );

	midpoint[0] = ( start[0] + finish[0] ) * 0.5;
	midpoint[1] = ( start[1] + finish[1] ) * 0.5;
	midpoint[2] = ( start[2] + finish[2] ) * 0.5;

	// add the tracer sound
	trap_S_StartSound( midpoint, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.tracerSound );
}


/*
======================
CG_CalcMuzzlePoint
======================
*/
static qboolean	CG_CalcMuzzlePoint( int entityNum, vec3_t muzzlePoint ) {
	vec3_t			fwd;
	centity_t		*cent;
	int				anim;
	clientInfo_t	*ci;

	if ( entityNum == cg.snap->ps.clientNum ) {
		VectorCopy( cg.snap->ps.origin, muzzlePoint );
		muzzlePoint[2] += cg.snap->ps.viewheight;
		AngleVectors( cg.snap->ps.viewangles, fwd, NULL, NULL );
		VectorMA( muzzlePoint, 14, fwd, muzzlePoint );
		return qtrue;
	}

	cent = &cg_entities[entityNum];
	if ( !cent->currentValid ) {
		return qfalse;
	}

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	VectorCopy( cent->currentState.pos.trBase, muzzlePoint );

	AngleVectors( cent->currentState.apos.trBase, fwd, NULL, NULL );
	anim = cent->currentState.legsAnim & ~ANIM_TOGGLEBIT;
	if ( ci->playerClass == CLASS_STROGG || ci->playerClass == CLASS_SLIPGATE ) {
		if ( anim == LEGS_WALKCR || anim == LEGS_IDLECR ) {
			muzzlePoint[2] += 8;
		} else {
			muzzlePoint[2] += 22;
		}
	} else {
		if ( anim == LEGS_WALKCR || anim == LEGS_IDLECR ) {
			muzzlePoint[2] += 12;
		} else {
			muzzlePoint[2] += 26;
		}
	}

	VectorMA( muzzlePoint, 14, fwd, muzzlePoint );

	return qtrue;
}

/*
======================
CG_ArenaBullet

Renders bullet effects.
======================
*/
void CG_ArenaBullet( vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum ) {
	trace_t trace;
	int sourceContentType, destContentType;
	vec3_t		start;

	// if the shooter is currently valid, calc a source point and possibly
	// do trail effects
	if ( sourceEntityNum >= 0 && cg_tracerChance.value > 0 ) {
		if ( CG_CalcMuzzlePoint( sourceEntityNum, start ) ) {
			sourceContentType = trap_CM_PointContents( start, 0 );
			destContentType = trap_CM_PointContents( end, 0 );

			// do a complete bubble trail if necessary
			if ( ( sourceContentType == destContentType ) && ( sourceContentType & CONTENTS_WATER ) ) {
				CG_BubbleTrail( start, end, 32 );
			}
			// bubble trail from water into air
			else if ( ( sourceContentType & CONTENTS_WATER ) ) {
				trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( start, trace.endpos, 32 );
			}
			// bubble trail from air into water
			else if ( ( destContentType & CONTENTS_WATER ) ) {
				trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( trace.endpos, end, 32 );
			}

			// draw a tracer
			if ( random() < cg_tracerChance.value ) {
				CG_Tracer( start, end );
			}
		}
	}

	// impact splash and mark
	if ( flesh ) {
		CG_Bleed( end, fleshEntityNum );
	} else {
		CG_ArenaMissileHitWall( WP_MACHINEGUN, 0, end, normal, IMPACTSOUND_DEFAULT, 0 );
	}
}

/*
=================
CG_RailHitWall
=================
*/
void CG_RailHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType ) {
	float			*color;
	localEntity_t	*le;
	qhandle_t		mark;
	vec3_t			lightColor;
	sfxHandle_t		sfx;
	qhandle_t		mod;
	qhandle_t		shader;
	float			radius;
	vec3_t			sparkDir;
	float			light;
	qboolean		alphaFade;
	qboolean		isSprite;
	int				duration;
	qboolean		isDoomSprite;

	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	isSprite = qfalse;
	isDoomSprite = qfalse;
	duration = 600;
	VectorSet( sparkDir, 0, 0, 2 );

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( clientNum == 1 ) {
		mod = cgs.media.ringFlashModel;
		shader = cgs.media.railExplosionShader;
		sfx = cgs.media.sfx_plasmaexp;
		mark = cgs.media.energyMarkShader;
		radius = 24;

		le = CG_MakeStroggExplosion( origin, dir, mod, shader, duration, isSprite, isDoomSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		le->color[0] = 0;
		le->color[1] = 0;
		le->color[2] = 1;

		alphaFade = ( mark == cgs.media.energyMarkShader );
		if ( cgs.gametype >= GT_TEAM ) {
			color[0] = 0;
			color[1] = 0.75;
			color[2] = 0;
			color[3] = 1;
		} else {
			color[0] = 0;
			color[1] = 0;
			color[2] = 1;
			color[3] = 1;
		}
		CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
	} else {
		mod = cgs.media.ringFlashModel;
		shader = cgs.media.railExplosionShader;
		sfx = cgs.media.sfx_plasmaexp;
		mark = cgs.media.energyMarkShader;
		radius = 24;

		le = CG_MakeExplosion( origin, dir, mod, shader, duration, isSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		le->color[0] = 1;
		le->color[1] = 0;
		le->color[2] = 0;

		alphaFade = ( mark == cgs.media.energyMarkShader );
		if ( cgs.gametype >= GT_TEAM ) {
			color[0] = 0;
			color[1] = 0.75;
			color[2] = 0;
			color[3] = 1;
		} else {
			color[0] = 0.75;
			color[1] = 0;
			color[2] = 0;
			color[3] = 1;
		}
		CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
	}
}

/*
=================
CG_DoomMissileHitWall
=================
*/
void CG_DoomMissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType ) {
	vec3_t			lightColor;
	qhandle_t		mark;
	sfxHandle_t		sfx;
	vec3_t			upVec;
	qhandle_t		mod;
	float			radius;
	qboolean		alphaFade;
	qhandle_t		shader;
	float			light;
	qboolean		isSprite;
	int				duration;
	localEntity_t	*le;
	qboolean		isDoomSprite;
	vec3_t			smokePos;
	int				plasmaColor;
	clientInfo_t	*colorCi;
	int				r;

	VectorSet( upVec, 0, 0, 1 );
	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	isSprite = qfalse;
	isDoomSprite = qfalse;
	duration = 600;

	if ( clientNum != 255 ) {
		if ( cg_customPlasma.value >= 3 ) {
			colorCi = &cgs.clientinfo[ cg.predictedPlayerState.clientNum ];
			plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
		} else if ( ( cg_customPlasma.value == 2 && clientNum == cg.predictedPlayerState.clientNum ) || cg_customPlasma.value == 1 ) {
			colorCi = &cgs.clientinfo[ clientNum ];
			plasmaColor = CG_GetPlasmaColor( clientNum );
		} else {
			plasmaColor = 1;
		}
	}

	switch ( weapon ) {
	case WP_GAUNTLET:
		r = rand() & 3;
		if ( soundType == IMPACTSOUND_FLESH ) {
			if ( r < 2 ) {
				sfx = cgs.media.doomPunchSound2;
			} else if ( r == 2 ) {
				sfx = cgs.media.doomPunchSound1;
			} else {
				sfx = cgs.media.doomPunchSound3;
			}
		} else {
			sfx = cgs.media.doomHitWallSound;
			VectorMA( origin, 3, dir, smokePos );
			CG_ParticleImpactSmokePuff2( cgs.media.smokePuffShader, smokePos );
		}
		mark = cgs.media.holeMarkShader;
		radius = 2;
		break;

	case WP_ROCKET_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.doomRocketExplosionShader;
		sfx = cgs.media.doomRocketExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qfalse;
		isDoomSprite = qtrue;
		duration = 1000;
		lightColor[0] = 0.7f;
		lightColor[1] = 0;
		lightColor[2] = 0;
		break;

	case WP_PLASMAGUN:
		mod = cgs.media.doomBfgHitModel;
		if ( cgs.gametype >= GT_TEAM ) {
			if ( clientNum == 255 ) {
				shader = cgs.media.doomPlasmaExplosionShader[2];
				lightColor[0] = 0;
				lightColor[1] = 1;
				lightColor[2] = 0;
			} else {
				switch ( cgs.clientinfo[clientNum].team ) {
				default:
					shader = cgs.media.doomPlasmaExplosionShader[0];
					lightColor[0] = 0;
					lightColor[1] = 0;
					lightColor[2] = 1;
					break;
				case TEAM_RED:
					shader = cgs.media.doomPlasmaExplosionShader[1];
					lightColor[0] = 1;
					lightColor[1] = 0;
					lightColor[2] = 0;
					break;
				}
			}
		} else if ( clientNum == 255 ) {
			shader = cgs.media.doomPlasmaExplosionShader[0];
			lightColor[0] = 0;
			lightColor[1] = 0;
			lightColor[2] = 1;
		} else {
			switch ( plasmaColor ) {
			case 1:
			default:
				shader = cgs.media.doomPlasmaExplosionShader[0];
				lightColor[0] = 0;
				lightColor[1] = 0;
				lightColor[2] = 1;
				break;
			case 2:
				shader = cgs.media.doomPlasmaExplosionShader[2];
				VectorCopy( colorCi->color2, lightColor );
				break;
			case 3:
				shader = cgs.media.doomPlasmaExplosionShader[3];
				VectorCopy( colorCi->color2, lightColor );
				break;
			case 4:
				shader = cgs.media.doomPlasmaExplosionShader[1];
				VectorCopy( colorCi->color2, lightColor );
				break;
			case 5:
				shader = cgs.media.doomPlasmaExplosionShader[5];
				VectorCopy( colorCi->color2, lightColor );
				break;
			case 6:
				shader = cgs.media.doomPlasmaExplosionShader[4];
				VectorCopy( colorCi->color2, lightColor );
				break;
			case 7:
				shader = cgs.media.doomPlasmaExplosionShader[6];
				VectorCopy( colorCi->color2, lightColor );
				break;
			}

			if ( ( lightColor[0] != 0 && lightColor[1] != 0 ) ||
				( lightColor[1] != 0 && lightColor[2] != 0 ) ||
				( lightColor[0] != 0 && lightColor[2] != 0 ) ) {
				lightColor[0] *= 0.35f;
				lightColor[1] *= 0.35f;
				lightColor[2] *= 0.35f;
			} else if ( lightColor[0] != 0 && lightColor[1] != 0 && lightColor[2] != 0 ) {
				lightColor[0] *= 0.2f;
				lightColor[1] *= 0.2f;
				lightColor[2] *= 0.2f;
			} else {
				lightColor[0] *= 0.7f;
				lightColor[1] *= 0.7f;
				lightColor[2] *= 0.7f;
			}
		}
		sfx = cgs.media.doomPlasmaExpSound;
		mark = cgs.media.energyMarkShader;
		radius = 16;
		isSprite = qtrue;
		light = 250;
		duration = 450;
		break;

	case WP_BFG:
		mod = cgs.media.doomBfgHitModel;
		shader = cgs.media.doomBfgExplosionShader;
		sfx = cgs.media.doomBfgExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 32;
		isSprite = qfalse;
		isDoomSprite = qtrue;
		light = 800;
		duration = 1000;
		lightColor[0] = 0;
		lightColor[1] = 1;
		lightColor[2] = 0;
		break;

	case WP_MACHINEGUN:
		if ( soundType == IMPACTSOUND_FLESH ) {
			sfx = cgs.media.doomSawFleshSound;
		} else if ( soundType == IMPACTSOUND_METAL ) {
			sfx = cgs.media.doomSawMetalSound;
		} else {
			sfx = cgs.media.doomSawMetalSound;
		}
		VectorMA( origin, 1, dir, smokePos );
		if ( soundType != IMPACTSOUND_FLESH ) {
			CG_ParticleSmokeBurst( smokePos, dir, 10, 150, ( rand() % 20 ) + 3, 1.0f, 0.5f, cgs.media.tracerShader );
			VectorMA( origin, 3, dir, smokePos );
			CG_ParticleImpactSmokePuff2( cgs.media.smokePuffShader, smokePos );
		}
		mark = cgs.media.holeMarkShader;
		radius = 10;
		break;

	default:
	case WP_SHOTGUN:
	case WP_GRENADE_LAUNCHER:
	case WP_LIGHTNING:
	case WP_RAILGUN:
	case WP_BOOMSTICK:
	case WP_PISTOL:
		mod = cgs.media.bulletFlashModel;
		shader = cgs.media.bulletExplosionShader;
		mark = cgs.media.bulletMarkShader;
		radius = 4;
		VectorMA( origin, 3, dir, smokePos );
		CG_ParticleImpactSmokePuff2( cgs.media.smokePuffShader, smokePos );
		break;

	case WP_GRAPPLING_HOOK:
		sfx = cgs.media.grappleHitSound;
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( mod ) {
		le = CG_MakeDoomExplosion( origin, dir, mod, shader, duration, isSprite, isDoomSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		if ( weapon == WP_RAILGUN ) {
			VectorCopy( cgs.clientinfo[clientNum].color3, le->color );
		}
	}

	alphaFade = ( mark == cgs.media.energyMarkShader );
	if ( weapon == WP_PLASMAGUN ) {
		if ( cgs.gametype >= GT_TEAM ) {
			vec3_t	color;
			if ( clientNum == 255 ) {
				color[0] = 0;
				color[1] = 1;
				color[2] = 0;
			} else {
				switch ( cgs.clientinfo[clientNum].team ) {
				default:
					color[0] = 0;
					color[1] = 0;
					color[2] = 1;
					break;
				case TEAM_RED:
					color[0] = 1;
					color[1] = 0;
					color[2] = 0;
					break;
				}
			}
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		} else {
			vec3_t	color;
			if ( clientNum == 255 ) {
				color[0] = 0;
				color[1] = 0;
				color[2] = 1;
			} else {
				switch ( plasmaColor ) {
				case 1:
				default:
					color[0] = 0;
					color[1] = 0;
					color[2] = 1;
					break;
				case 2:
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					VectorCopy( colorCi->color2, color );
					break;
				}
			}
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		}
	} else {
		CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );
	}
}

/*
=================
CG_SlipgateMissileHitPlayer
=================
*/
void CG_SlipgateMissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum ) {
	CG_Bleed( origin, entityNum );

	switch ( weapon ) {
	case WP_GAUNTLET:
	case WP_GRENADE_LAUNCHER:
	case WP_ROCKET_LAUNCHER:
	case WP_HANDGRENADES:
		CG_SlipgateMissileHitWall( weapon, 0, origin, dir, IMPACTSOUND_FLESH );
		break;
	default:
		break;
	}
}

/*
=================
CG_DoomMissileHitPlayer
=================
*/
void CG_DoomMissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum, int generic1 ) {
	CG_Bleed( origin, entityNum );

	switch ( weapon ) {
	case WP_GAUNTLET:
	case WP_MACHINEGUN:
	case WP_ROCKET_LAUNCHER:
	case WP_PLASMAGUN:
	case WP_BFG:
		CG_DoomMissileHitWall( weapon, generic1, origin, dir, IMPACTSOUND_FLESH );
		break;
	default:
		break;
	}
}

/*
======================
CG_DoomBullet
======================
*/
void CG_DoomBullet( vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum ) {
	trace_t		trace;
	int			sourceContentType, destContentType;
	vec3_t		start;

	if ( sourceEntityNum >= 0 && cg_tracerChance.value > 0 ) {
		if ( CG_CalcMuzzlePoint( sourceEntityNum, start ) ) {
			sourceContentType = trap_CM_PointContents( start, 0 );
			destContentType = trap_CM_PointContents( end, 0 );

			if ( ( sourceContentType == destContentType ) && ( sourceContentType & CONTENTS_WATER ) ) {
				CG_BubbleTrail( start, end, 32 );
			} else if ( sourceContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( start, trace.endpos, 32 );
			} else if ( destContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( trace.endpos, end, 32 );
			}

			if ( random() < cg_tracerChance.value ) {
				CG_Tracer( start, end );
			}
		}
	}

	if ( flesh ) {
		CG_Bleed( end, fleshEntityNum );
	} else {
		CG_DoomMissileHitWall( WP_PISTOL, 0, end, normal, IMPACTSOUND_DEFAULT );
	}
}

/*
======================
CG_DoomShotPellet
======================
*/
void CG_DoomShotPellet( vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum ) {
	trace_t		trace;
	int			sourceContentType, destContentType;
	vec3_t		start;

	if ( sourceEntityNum >= 0 && cg_tracerChance.value > 0 ) {
		if ( CG_CalcMuzzlePoint( sourceEntityNum, start ) ) {
			sourceContentType = trap_CM_PointContents( start, 0 );
			destContentType = trap_CM_PointContents( end, 0 );

			if ( ( sourceContentType == destContentType ) && ( sourceContentType & CONTENTS_WATER ) ) {
				CG_BubbleTrail( start, end, 32 );
			} else if ( sourceContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( start, trace.endpos, 32 );
			} else if ( destContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( trace.endpos, end, 32 );
			}
		}
	}

	if ( flesh ) {
		CG_Bleed( end, fleshEntityNum );
	} else {
		CG_DoomMissileHitWall( WP_BOOMSTICK, 0, end, normal, IMPACTSOUND_DEFAULT );
	}
}

/*
======================
CG_Bullet
======================
*/
void CG_Bullet( vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum ) {
	trace_t		trace;
	int			sourceContentType, destContentType;
	vec3_t		start;

	if ( sourceEntityNum >= 0 && cg_tracerChance.value > 0 ) {
		if ( CG_CalcMuzzlePoint( sourceEntityNum, start ) ) {
			sourceContentType = trap_CM_PointContents( start, 0 );
			destContentType = trap_CM_PointContents( end, 0 );

			if ( ( sourceContentType == destContentType ) && ( sourceContentType & CONTENTS_WATER ) ) {
				CG_BubbleTrail( start, end, 32 );
			} else if ( sourceContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( start, trace.endpos, 32 );
			} else if ( destContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( trace.endpos, end, 32 );
			}

			if ( random() < cg_tracerChance.value ) {
				CG_Tracer( start, end );
			}
		}
	}

	if ( flesh ) {
		CG_Bleed( end, fleshEntityNum );
	} else {
		CG_MissileHitWall( WP_MACHINEGUN, 0, end, normal, IMPACTSOUND_DEFAULT );
	}
}

/*
=================
CG_SlipgateMissileHitWall
=================
*/
void CG_SlipgateMissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType ) {
	vec3_t			lightColor;
	vec3_t			sparkDir;
	qhandle_t		mark;
	sfxHandle_t		sfx;
	float			radius;
	qhandle_t		mod;
	qboolean		alphaFade;
	float			light;
	int				duration;
	localEntity_t	*le;
	qhandle_t		shader;
	qboolean		isSprite;
	int				r;

	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	isSprite = qfalse;
	duration = 600;
	VectorSet( sparkDir, 0, 0, 2 );

	switch ( weapon ) {
	default:
	case WP_GAUNTLET:
		r = rand() & 3;
		if ( soundType != IMPACTSOUND_FLESH ) {
			sfx = cgs.media.axeMetalSound;
			VectorMA( dir, 1.5, dir, sparkDir );
			CG_ParticleSmokeBurst( origin, sparkDir, 20, 300, ( rand() % 10 ) + 3, 1.0f, 0.5f, cgs.media.smokePuffShader );
		} else if ( r == 2 ) {
			sfx = cgs.media.axeHitSound2;
		} else if ( r == 1 ) {
			sfx = cgs.media.axeHitSound1;
		} else {
			sfx = cgs.media.axeHitSound3;
		}
		mark = cgs.media.holeMarkShader;
		radius = 5;
		break;

	case WP_LIGHTNING:
		r = rand() & 3;
		if ( r < 2 ) {
			sfx = cgs.media.sfx_lghit2;
		} else if ( r == 2 ) {
			sfx = cgs.media.sfx_lghit1;
		} else {
			sfx = cgs.media.sfx_lghit3;
		}
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;

	case WP_GRENADE_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.grenadeExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		break;

	case WP_ROCKET_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.rocketExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		duration = 1000;
		if ( VectorLength( dir ) != 0 ) {
			vec3_t	smokeDir;
			vec3_t	sparkVec;
			int		d;
			int		idx;
			int		i;
			vec3_t	upVec;

			upVec[0] = 0;
			upVec[1] = 0;
			upVec[2] = 1;
			for ( i = 0; i < 64; i++ ) {
				idx = rand() & 255;
				VectorCopy( bytedirs[idx], sparkVec );
				d = DotProduct( dir, sparkVec );
				if ( d < 0 )
					VectorMA( sparkVec, -2 * d, dir, sparkVec );
				VectorCopy( bytedirs[idx], smokeDir );
				VectorScale( smokeDir, 0.3f, smokeDir );
				d = DotProduct( dir, smokeDir );
				if ( d < 0 )
					VectorMA( smokeDir, -2 * d, dir, smokeDir );
				VectorNormalize( sparkVec );
				CG_SlipRocketSparkTrail( origin, sparkVec, TR_LINEAR );
				CG_SlipRocketSmoke( origin, smokeDir );
			}
		}
		lightColor[0] = 1;
		lightColor[1] = 0.75;
		lightColor[2] = 0.0;
		break;

	case WP_SHOTGUN:
	case WP_BOOMSTICK:
		mark = cgs.media.bulletMarkShader;
		radius = 4;
		VectorMA( dir, 1.5, dir, sparkDir );
		CG_ParticleSmokeBurst( origin, sparkDir, 20, 300, ( rand() % 10 ) + 3, 1.0f, 0.5f, cgs.media.smokePuffShader );
		light = 100;
		duration = 100;
		lightColor[0] = 0.5;
		lightColor[1] = 0.5;
		lightColor[2] = 0.5;
		break;

	case WP_MACHINEGUN:
	case WP_PLASMAGUN:
		mark = cgs.media.bulletMarkShader;
		radius = 4;
		r = rand() & 3;
		if ( r < 2 ) {
			sfx = cgs.media.sfx_ric1;
		} else if ( r == 2 ) {
			sfx = cgs.media.sfx_ric2;
		} else {
			sfx = cgs.media.sfx_ric3;
		}
		VectorMA( dir, 1.5, dir, sparkDir );
		CG_ParticleSmokeBurst( origin, sparkDir, 30, 300, ( rand() % 15 ) + 5, 1.5f, 0.7f, cgs.media.smokePuffShader );
		light = 100;
		duration = 100;
		lightColor[0] = 0.5;
		lightColor[1] = 0.5;
		lightColor[2] = 0.5;
		break;

	case WP_GRAPPLING_HOOK:
		sfx = cgs.media.grappleHitSound;
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( mod ) {
		le = CG_MakeExplosion( origin, dir, mod, shader, duration, isSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		if ( weapon == WP_RAILGUN ) {
			VectorCopy( cgs.clientinfo[clientNum].color3, le->color );
		}
	}

	alphaFade = ( mark == cgs.media.energyMarkShader );
	if ( weapon == WP_RAILGUN ) {
		float	*color;
		color = cgs.clientinfo[clientNum].color3;
		CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
	} else {
		CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );
	}
}

/*
=================
CG_MissileHitWall

Strogg missile / bullet wall impacts
=================
*/
void CG_MissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType ) {
	vec3_t			lightColor;
	qhandle_t		mark;
	vec3_t			sparkDir;
	sfxHandle_t		sfx;
	qhandle_t		mod;
	float			radius;
	qhandle_t		shader;
	localEntity_t	*le;
	float			light;
	int				duration;
	qboolean		alphaFade;
	qboolean		isSprite;
	qboolean		isDoomSprite;
	vec3_t			sprOrg;
	vec3_t			sprVel;
	vec3_t			oldOrg;
	int				r;

	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	isSprite = qfalse;
	isDoomSprite = qfalse;
	duration = 600;
	VectorSet( sparkDir, 0, 0, 2 );

	switch ( weapon ) {
	case WP_PISTOL:
		mod = cgs.media.bulletFlashModel;
		shader = cgs.media.bulletExplosionShader;
		mark = cgs.media.bulletMarkShader;
		sfx = cgs.media.stroggBlasterExpSound;
		radius = 8;
		light = 200;
		duration = 400;
		CG_ParticleSmokeBurst( origin, dir, 50, 1200, ( rand() % 32 ) + 3, 1.0f, 0.5f, cgs.media.tracerShader );
		lightColor[0] = 0.6f;
		lightColor[1] = 0.3f;
		lightColor[2] = 0;
		break;

	case WP_HANDGRENADES:
		sfx = cgs.media.handGrenadeExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		duration = 1000;
		isSprite = qtrue;
		CG_ParticleSmokeBurst( origin, dir, 200, 50, ( rand() % 64 ) + 3, 1.0f, 3.0f, cgs.media.tracerShader );
		VectorCopy( origin, oldOrg );
		VectorMA( origin, 50, dir, sprOrg );
		VectorScale( dir, 0, sprVel );
		if ( oldOrg[2] > sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		} else if ( oldOrg[2] < sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
			CG_ParticleExplosion( "stroggexplode1", sprOrg, sprVel, 1400, 50, 50 );
		} else {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		}
		lightColor[0] = 1;
		lightColor[1] = 0.5f;
		lightColor[2] = 0;
		break;

	case WP_GRENADE_LAUNCHER:
		sfx = cgs.media.handGrenadeExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		duration = 1000;
		CG_ParticleSmokeBurst( origin, dir, 200, 50, ( rand() % 64 ) + 3, 1.0f, 3.0f, cgs.media.tracerShader );
		VectorCopy( origin, oldOrg );
		VectorMA( origin, 50, dir, sprOrg );
		VectorScale( dir, 0, sprVel );
		if ( oldOrg[2] > sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		} else if ( oldOrg[2] < sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
			CG_ParticleExplosion( "stroggexplode1", sprOrg, sprVel, 1400, 50, 50 );
		} else {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		}
		lightColor[0] = 1;
		lightColor[1] = 0.5f;
		lightColor[2] = 0;
		break;

	case WP_ROCKET_LAUNCHER:
		sfx = cgs.media.stroggRocketExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		duration = 1000;
		CG_ParticleSmokeBurst( origin, dir, 200, 50, ( rand() % 64 ) + 3, 1.0f, 3.0f, cgs.media.tracerShader );
		VectorCopy( origin, oldOrg );
		VectorMA( origin, 50, dir, sprOrg );
		VectorScale( dir, 0, sprVel );
		if ( oldOrg[2] > sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		} else if ( oldOrg[2] < sprOrg[2] ) {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
			CG_ParticleExplosion( "stroggexplode1", sprOrg, sprVel, 1400, 50, 50 );
		} else {
			mod = cgs.media.doomBfgHitModel;
			shader = cgs.media.stroggExplosionShader;
		}
		lightColor[0] = 1;
		lightColor[1] = 0.5f;
		lightColor[2] = 0;
		break;

	case WP_RAILGUN:
		mod = cgs.media.ringFlashModel;
		shader = cgs.media.railExplosionShader;
		sfx = cgs.media.sfx_plasmaexp;
		mark = cgs.media.energyMarkShader;
		radius = 24;
		break;

	case WP_PLASMAGUN:
		mod = cgs.media.bulletFlashModel;
		shader = cgs.media.bulletExplosionShader;
		sfx = cgs.media.stroggPlasmaExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 16;
		light = 200;
		duration = 400;
		CG_ParticleSmokeBurst( origin, dir, 75, 1000, ( rand() % 64 ) + 3, 1.0f, 0.5f, cgs.media.tracerShader );
		lightColor[0] = 0.6f;
		lightColor[1] = 0.3f;
		lightColor[2] = 0;
		break;

	case WP_BFG:
		mod = cgs.media.doomBfgHitModel;
		shader = cgs.media.stroggBfgExplosionShader;
		sfx = cgs.media.stroggBfgExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 32;
		isSprite = qfalse;
		isDoomSprite = qtrue;
		light = 800;
		duration = 700;
		lightColor[0] = 0;
		lightColor[1] = 1;
		lightColor[2] = 0;
		break;

	default:
	case WP_SHOTGUN:
	case WP_BOOMSTICK:
		mark = cgs.media.bulletMarkShader;
		radius = 4;
		VectorMA( dir, 1.5, dir, sparkDir );
		CG_ParticleSmokeBurst( origin, sparkDir, 20, 300, ( rand() % 10 ) + 3, 1.0f, 0.5f, cgs.media.smokePuffShader );
		break;

	case WP_MACHINEGUN:
	case WP_LIGHTNING:
		mark = cgs.media.bulletMarkShader;
		radius = 4;
		r = rand() & 3;
		if ( r < 2 ) {
			sfx = cgs.media.sfx_ric1;
		} else if ( r == 2 ) {
			sfx = cgs.media.sfx_ric2;
		} else {
			sfx = cgs.media.sfx_ric3;
		}
		VectorMA( dir, 1.5, dir, sparkDir );
		CG_ParticleSmokeBurst( origin, sparkDir, 20, 300, ( rand() % 10 ) + 3, 1.0f, 0.5f, cgs.media.smokePuffShader );
		break;

	case WP_GRAPPLING_HOOK:
		sfx = cgs.media.grappleHitSound;
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( mod ) {
		le = CG_MakeStroggExplosion( origin, dir, mod, shader, duration, isSprite, isDoomSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		if ( weapon == WP_RAILGUN ) {
			if ( cgs.gametype >= GT_TEAM ) {
				if ( cgs.clientinfo[clientNum].team == TEAM_BLUE ) {
					le->color[0] = 0;
					le->color[1] = 0;
					le->color[2] = 1;
					le->color[3] = 1;
				} else {
					le->color[0] = 1;
					le->color[1] = 0;
					le->color[2] = 0;
					le->color[3] = 1;
				}
			} else {
				VectorCopy( cgs.clientinfo[clientNum].color2, le->color );
			}
		}
	}

	alphaFade = ( mark == cgs.media.energyMarkShader );
	if ( weapon == WP_RAILGUN ) {
		if ( cgs.gametype >= GT_TEAM ) {
			vec3_t	color;
			if ( cgs.clientinfo[clientNum].team == TEAM_BLUE ) {
				color[0] = 0;
				color[1] = 0;
				color[2] = 1;
			} else {
				color[0] = 1;
				color[1] = 0;
				color[2] = 0;
			}
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		} else {
			float	*color;
			color = cgs.clientinfo[clientNum].color2;
			CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
		}
	} else {
		CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );
	}
}

/*
=================
CG_MissileHitPlayer
=================
*/
void CG_MissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum ) {
	CG_Bleed( origin, entityNum );

	switch ( weapon ) {
	case WP_GRENADE_LAUNCHER:
	case WP_ROCKET_LAUNCHER:
	case WP_PLASMAGUN:
	case WP_BFG:
	case WP_PISTOL:
	case WP_HANDGRENADES:
		CG_MissileHitWall( weapon, 0, origin, dir, IMPACTSOUND_FLESH );
		break;
	default:
		break;
	}
}

/*
=================
CG_TracerBeam
=================
*/
void CG_TracerBeam( vec3_t source, vec3_t dest, float width, qhandle_t shader, vec4_t color ) {
	polyVert_t	verts[4];
	vec3_t		rightVec;
	vec3_t		forwardVec;
	vec3_t		start, finish;
	vec3_t		line;
	float		begin, end;
	vec3_t		midpoint;
	float		len;

	VectorSubtract( dest, source, forwardVec );
	len = VectorNormalize( forwardVec );

	begin = -0.5 * width;
	end = len + 0.5 * width;
	VectorMA( source, begin, forwardVec, start );
	VectorMA( source, end, forwardVec, finish );

	line[0] = DotProduct( forwardVec, cg.refdef.viewaxis[1] );
	line[1] = DotProduct( forwardVec, cg.refdef.viewaxis[2] );

	VectorScale( cg.refdef.viewaxis[1], line[1], rightVec );
	VectorMA( rightVec, -line[0], cg.refdef.viewaxis[2], rightVec );
	VectorNormalize( rightVec );

	VectorMA( finish, width, rightVec, verts[0].xyz );
	verts[0].st[0] = 0;
	verts[0].st[1] = 1;
	verts[0].modulate[0] = color[0] * 255;
	verts[0].modulate[1] = color[1] * 255;
	verts[0].modulate[2] = color[2] * 255;
	verts[0].modulate[3] = color[3] * 255;

	VectorMA( finish, -width, rightVec, verts[1].xyz );
	verts[1].st[0] = 1;
	verts[1].st[1] = 1;
	verts[1].modulate[0] = color[0] * 255;
	verts[1].modulate[1] = color[1] * 255;
	verts[1].modulate[2] = color[2] * 255;
	verts[1].modulate[3] = color[3] * 255;

	VectorMA( start, -width, rightVec, verts[2].xyz );
	verts[2].st[0] = 1;
	verts[2].st[1] = 0;
	verts[2].modulate[0] = color[0] * 255;
	verts[2].modulate[1] = color[1] * 255;
	verts[2].modulate[2] = color[2] * 255;
	verts[2].modulate[3] = color[3] * 255;

	VectorMA( start, width, rightVec, verts[3].xyz );
	verts[3].st[0] = 0;
	verts[3].st[1] = 0;
	verts[3].modulate[0] = color[0] * 255;
	verts[3].modulate[1] = color[1] * 255;
	verts[3].modulate[2] = color[2] * 255;
	verts[3].modulate[3] = color[3] * 255;

	trap_R_AddPolyToScene( shader, 4, verts );

	midpoint[0] = ( start[0] + finish[0] ) * 0.5;
	midpoint[1] = ( start[1] + finish[1] ) * 0.5;
	midpoint[2] = ( start[2] + finish[2] ) * 0.5;
}

/*
=================
CG_UnusedExplosion576
=================
*/
static void CG_UnusedExplosion576( vec3_t origin, vec3_t dir ) {
	qhandle_t		mod;
	qhandle_t		shader;
	qboolean		isSprite;
	int				duration;
	localEntity_t	*le;
	qhandle_t		mark;
	sfxHandle_t		sfx;
	float			radius;
	float			light;

	mod = cgs.media.dishFlashModel;
	shader = cgs.media.rocketExplosionShader;
	sfx = cgs.media.sfx_rockexp;
	mark = cgs.media.burnMarkShader;
	radius = 64;
	light = 300;
	isSprite = qfalse;
	duration = 5000;

	le = CG_MakeExplosion( origin, dir, mod, shader, duration, isSprite );
}

/*
=================
CG_EarthMissileHitWall
=================
*/
void CG_EarthMissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType, int generic1 ) {
	vec3_t			lightColor;
	qhandle_t		mark;
	vec3_t			smokeVel;
	sfxHandle_t		sfx;
	qhandle_t		mod;
	float			radius;
	qhandle_t		smokeShader;
	qboolean		alphaFade;
	float			light;
	qboolean		isSprite;
	int				duration;
	qhandle_t		shader;
	localEntity_t	*le;
	int				speed;
	int				r;
	vec3_t			sprVel;
	vec3_t			sprOrg;

	smokeShader = 0;
	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;
	VectorSet( smokeVel, 0, 0, 3 );

	isSprite = qfalse;
	duration = 600;

	switch ( weapon ) {
	case WP_GAUNTLET:
		r = rand() & 3;
		if ( soundType == IMPACTSOUND_FLESH ) {
			if ( r < 2 ) {
				sfx = cgs.media.doomHitSound2;
			} else if ( r == 2 ) {
				sfx = cgs.media.doomHitSound1;
			} else {
				sfx = cgs.media.doomHitSound3;
			}
		} else {
			sfx = cgs.media.sawMetalSound;
			CG_ParticleImpactSmokePuff( cgs.media.smokePuffShader, origin );
			CG_ParticleSmokeBurst( origin, dir, 20, 800, ( rand() % 6 ) + 3, 1.0f, 0.5f, cgs.media.tracerShader );
			if ( sfx && !( rand() % 3 ) ) {
				CG_SparkBurst( origin, dir, 450, ( rand() % 75 ) + 25, ( rand() % 3 ) + 3, 0.5f );
			}
		}
		mark = cgs.media.holeMarkShader;
		radius = 3;
		break;

	default:
	case WP_MACHINEGUN:
	case WP_SHOTGUN:
	case WP_GRENADE_LAUNCHER:
	case WP_LIGHTNING:
	case WP_RAILGUN:
	case WP_BFG:
	case WP_BOOMSTICK:
	case WP_PISTOL:
		VectorMA( origin, 12, dir, sprOrg );
		VectorScale( dir, 7, sprVel );
		sprVel[2] += 16;
		mark = cgs.media.bulletMarkShader;
		smokeShader = 0;
		r = rand() & 3;
		if ( r < 2 ) {
			sfx = cgs.media.sfx_ric1;
		} else if ( r == 2 ) {
			sfx = cgs.media.sfx_ric2;
		} else {
			sfx = cgs.media.sfx_ric3;
		}
		radius = 8;
		CG_ParticleImpactSmokePuff( cgs.media.smokePuffShader, origin );
		CG_ParticleSmokeBurst( origin, dir, 20, 800, ( rand() % 6 ) + 3, 1.0f, 0.5f, cgs.media.tracerShader );
		if ( sfx && !( rand() % 3 ) ) {
			CG_SparkBurst( origin, dir, 450, ( rand() % 75 ) + 25, ( rand() % 3 ) + 3, 0.5f );
		}
		break;

	case WP_HANDGRENADES:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.grenadeExplosionShader;
		sfx = cgs.media.handGrenadeExpSound;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		duration = 600;
		lightColor[0] = 0.7f;
		lightColor[1] = 0.3f;
		lightColor[2] = 0;
		isSprite = qtrue;
		speed = 100 + random() * 200;
		if ( speed < 200 ) {
			speed = 200;
		}
		CG_FireballBurst( origin, dir, speed, ( rand() % 500 ) + 700, ( rand() % 2 ) + 7, cgs.media.smokePuffShader );
		break;

	case WP_ROCKET_LAUNCHER:
		mod = cgs.media.dishFlashModel;
		shader = cgs.media.rocketExplosionShader;
		sfx = cgs.media.sfx_rockexp;
		mark = cgs.media.burnMarkShader;
		radius = 64;
		light = 300;
		isSprite = qtrue;
		duration = 1000;
		lightColor[0] = 0.7f;
		lightColor[1] = 0.3f;
		lightColor[2] = 0;
		speed = 100 + random() * 300;
		if ( speed < 300 ) {
			speed = 300;
		}
		CG_FireballBurst( origin, dir, speed, ( rand() % 500 ) + 1000, ( rand() % 2 ) + 7, cgs.media.smokePuffShader );
		break;

	case WP_PLASMAGUN:
		smokeShader = cgs.media.smokePuffShader;
		mark = cgs.media.burnMarkShader;
		radius = 12;
		light = 75;
		isSprite = qtrue;
		duration = 500;
		lightColor[0] = 1;
		lightColor[1] = 0.75;
		lightColor[2] = 0;
		break;

	case WP_GRAPPLING_HOOK:
		sfx = cgs.media.grappleHitSound;
		mark = cgs.media.holeMarkShader;
		radius = 12;
		break;
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( mod ) {
		le = CG_MakeExplosion( origin, dir, mod, shader, duration, isSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
	}

	alphaFade = ( mark == cgs.media.energyMarkShader );
	if ( weapon == WP_PLASMAGUN ) {
		vec3_t	color;
		color[0] = 1.0f / ( ( rand() % 10 ) + 1 );
		color[1] = 1.0f / ( ( rand() % 10 ) + 1 );
		color[2] = 0;
		CG_ImpactMark( mark, origin, dir, random() * 360, color[0], color[1], color[2], 1, alphaFade, radius, qfalse );
	} else {
		CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );
	}

	if ( smokeShader ) {
		CG_SmokePuff( origin, smokeVel, 20, 1, 1, 1, 1, 300, cg.time, 0, 0, cgs.media.smokePuffShader );
	}
}

/*
=================
CG_EarthMissileHitPlayer
=================
*/
void CG_EarthMissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum ) {
	CG_Bleed( origin, entityNum );

	switch ( weapon ) {
	case WP_GAUNTLET:
	case WP_GRENADE_LAUNCHER:
	case WP_ROCKET_LAUNCHER:
	case WP_HANDGRENADES:
		CG_EarthMissileHitWall( weapon, 0, origin, dir, IMPACTSOUND_FLESH, 0 );
		break;
	default:
		break;
	}
}

/*
======================
CG_EarthBullet
======================
*/
void CG_EarthBullet( vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum ) {
	trace_t		trace;
	int			sourceContentType, destContentType;
	vec3_t		start;

	if ( sourceEntityNum >= 0 && cg_tracerChance.value > 0 ) {
		if ( CG_CalcMuzzlePoint( sourceEntityNum, start ) ) {
			sourceContentType = trap_CM_PointContents( start, 0 );
			destContentType = trap_CM_PointContents( end, 0 );

			if ( ( sourceContentType == destContentType ) && ( sourceContentType & CONTENTS_WATER ) ) {
				CG_BubbleTrail( start, end, 32 );
			} else if ( sourceContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, end, start, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( start, trace.endpos, 32 );
			} else if ( destContentType & CONTENTS_WATER ) {
				trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, CONTENTS_WATER );
				CG_BubbleTrail( trace.endpos, end, 32 );
			}

			if ( random() < cg_tracerChance.value ) {
				CG_Tracer( start, end );
			}
		}
	}

	if ( flesh ) {
		CG_Bleed( end, fleshEntityNum );
	} else {
		CG_EarthMissileHitWall( WP_PISTOL, 0, end, normal, IMPACTSOUND_DEFAULT, trap_CM_PointContents( end, 0 ) );
	}
}

/*
===================
CG_LaunchBarrelGib
===================
*/
static void CG_LaunchBarrelGib( vec3_t origin, vec3_t velocity, qhandle_t hModel ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FRAGMENT;
	le->leFlags = LEF_TUMBLE;
	le->startTime = cg.time;
	le->endTime = le->startTime + 5000 + random() * 3000;

	VectorCopy( origin, re->origin );
	AxisCopy( axisDefault, re->axis );
	re->hModel = hModel;

	le->pos.trType = TR_GRAVITY;
	VectorCopy( origin, le->pos.trBase );
	VectorCopy( velocity, le->pos.trDelta );
	le->pos.trTime = cg.time;

	le->bounceFactor = 0.6f;

	le->leBounceSoundType = 3;
	le->leMarkType = LEMT_BURN;
}

/*
=================
CG_ExplodeBarrel
=================
*/
void CG_ExplodeBarrel( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType ) {
	vec3_t			velocity;
	vec3_t			baseOrigin;
	vec3_t			lightColor;
	qhandle_t		mark;
	qhandle_t		mod;
	sfxHandle_t		sfx;
	float			radius;
	qhandle_t		shader;
	float			light;
	qboolean		isSprite;
	int				duration;
	qboolean		alphaFade;
	vec3_t			sprOrg;
	vec3_t			sprVel;
	localEntity_t	*le;

	mark = 0;
	radius = 32;
	sfx = 0;
	mod = 0;
	shader = 0;
	light = 0;
	lightColor[0] = 1;
	lightColor[1] = 1;
	lightColor[2] = 0;

	isSprite = qfalse;
	duration = 600;

	mod = cgs.media.dishFlashModel;
	shader = cgs.media.rocketExplosionShader;
	sfx = cgs.media.sfx_rockexp;
	mark = cgs.media.burnMarkShader;
	radius = 64;
	light = 300;
	isSprite = qtrue;
	duration = 1000;
	lightColor[0] = 1;
	lightColor[1] = 0.75;
	lightColor[2] = 0.0;
	if ( cg_oldRocket.integer == 0 ) {
		VectorMA( origin, 24, dir, sprOrg );
		VectorScale( dir, 64, sprVel );

		CG_ParticleExplosion( "explode1", sprOrg, sprVel, 1400, 20, 30 );
	}

	if ( sfx ) {
		trap_S_StartSound( origin, ENTITYNUM_WORLD, CHAN_AUTO, sfx );
	}

	if ( mod ) {
		le = CG_MakeExplosion( origin, dir, mod, shader, duration, isSprite );
		le->light = light;
		VectorCopy( lightColor, le->lightColor );
		if ( weapon == WP_RAILGUN ) {
			VectorCopy( cgs.clientinfo[clientNum].color1, le->color );
		}
	}

	alphaFade = ( mark == cgs.media.energyMarkShader );
	CG_ImpactMark( mark, origin, dir, random() * 360, 1, 1, 1, 1, alphaFade, radius, qfalse );

	VectorCopy( origin, baseOrigin );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	if ( rand() & 1 ) {
		CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel1 );
	} else {
		CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel2 );
	}

	if ( !cg_gibs.integer ) {
		return;
	}

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel1 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel2 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel3 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel2 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel1 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel2 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel3 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel2 );

	VectorCopy( baseOrigin, origin );
	velocity[0] = crandom() * 350;
	velocity[1] = crandom() * 350;
	velocity[2] = 250 + crandom() * 350;
	CG_LaunchBarrelGib( origin, velocity, cgs.media.gibBarrel1 );
}
