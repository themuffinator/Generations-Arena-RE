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
// cg_view.c -- setup all the parameters (position, angle, etc)
// for a 3D rendering
#include "cg_local.h"


/*
=============================================================================

  MODEL TESTING

The viewthing and gun positioning tools from Q2 have been integrated and
enhanced into a single model testing facility.

Model viewing can begin with either "testmodel <modelname>" or "testgun <modelname>".

The names must be the full pathname after the basedir, like 
"models/weapons/v_launch/tris.md3" or "players/male/tris.md3"

Testmodel will create a fake entity 100 units in front of the current view
position, directly facing the viewer.  It will remain immobile, so you can
move around it to view it from different angles.

Testgun will cause the model to follow the player around and supress the real
view weapon model.  The default frame 0 of most guns is completely off screen,
so you will probably have to cycle a couple frames to see it.

"nextframe", "prevframe", "nextskin", and "prevskin" commands will change the
frame or skin of the testmodel.  These are bound to F5, F6, F7, and F8 in
q3default.cfg.

If a gun is being tested, the "gun_x", "gun_y", and "gun_z" variables will let
you adjust the positioning.

Note that none of the model testing features update while the game is paused, so
it may be convenient to test with deathmatch set to 1 so that bringing down the
console doesn't pause the game.

=============================================================================
*/


static void CG_VengeanceCam1( void ) {
	int		i;

	VectorCopy( cg.rocketCamOrigin, cg.refdef.vieworg );
	for ( i = 0 ; i < 3 ; i++ ) {
		cg.refdefViewAngles[i] = LerpAngle( cg.refdefViewAngles[i], cg.rocketCamAngles[i], 0.1f );
	}
}

#define	FOCUS_DISTANCE	512
static void CG_VengeanceCam2( void ) {
	vec3_t		forward, right, up;
	vec3_t		view;
	vec3_t		focusAngles;
	trace_t		trace;
	static vec3_t	mins = { -4, -4, -4 };
	static vec3_t	maxs = { 4, 4, 4 };
	vec3_t		focusPoint;
	float		focusDist;
	float		dist, extra;

	VectorCopy( cg.rocketCamAngles, focusAngles );
	AngleVectors( focusAngles, forward, NULL, NULL );
	VectorMA( cg.rocketCamOrigin, FOCUS_DISTANCE, forward, focusPoint );

	VectorCopy( cg.rocketCamOrigin, view );
	AngleVectors( cg.rocketCamAngles, forward, right, up );

	extra = ( 4000.0f - ( cg.time - cg.rocketCamTime ) ) / 40.0f;
	dist = 400.0f * ( 1.0f - ( ( 4000.0f - ( cg.time - cg.rocketCamTime ) ) / 4000.0f ) );
	dist += extra;
	VectorMA( view, -dist, forward, view );

	CG_Trace( &trace, cg.rocketCamOrigin, mins, maxs, view, cg.snap->ps.clientNum, MASK_SOLID );
	if ( trace.fraction != 1.0 ) {
		VectorCopy( trace.endpos, view );
		view[2] += ( 1.0 - trace.fraction ) * 32;
		CG_Trace( &trace, cg.rocketCamOrigin, mins, maxs, view, cg.snap->ps.clientNum, MASK_SOLID );
		VectorCopy( trace.endpos, view );
	}

	VectorCopy( view, cg.refdef.vieworg );

	VectorSubtract( focusPoint, cg.refdef.vieworg, focusPoint );
	focusDist = sqrt( focusPoint[0] * focusPoint[0] + focusPoint[1] * focusPoint[1] );
	if ( focusDist < 1 ) {
		focusDist = 1;
	}
	cg.refdefViewAngles[PITCH] = -180 / M_PI * atan2( focusPoint[2], focusDist );
}

void CG_AddDLight( const vec3_t org, float intensity, float r, float g, float b ) {
	char	buf[16];
	int		overbright;
	int		fullscreen;
	float	scale;

	trap_Cvar_VariableStringBuffer( "r_overbrightbits", buf, sizeof( buf ) );
	overbright = atof( buf );
	trap_Cvar_VariableStringBuffer( "r_fullscreen", buf, sizeof( buf ) );
	fullscreen = atof( buf );
	if ( fullscreen > 0 && overbright > 0 ) {
		scale = 0.25f;
	} else {
		scale = 0.5f;
	}

	if ( cg_dlighttype.integer >= 2 ) {
		trap_R_AddLightToScene( org, intensity, r, g, b );
		trap_R_AddAdditiveLightToScene( org, intensity, r * scale, g * scale, b * scale );
	}
	if ( cg_dlighttype.integer == 1 ) {
		trap_R_AddAdditiveLightToScene( org, intensity, r * scale, g * scale, b * scale );
	}
	if ( cg_dlighttype.integer == 0 ) {
		trap_R_AddLightToScene( org, intensity, r, g, b );
	}
}

static void CG_ClearTestLight( void ) {
	cg.testLightType = 0;
	VectorClear( cg.testLightOrigin );
	cg.testLightHeight = 0;
	cg.testLightDist = 0;
	cg.testLightSize = 0;
	cg.testLightFlicker = 0;
	cg.testLightColor[0] = 0;
	cg.testLightColor[1] = 0;
	cg.testLightColor[2] = 0;
	cg.testLightSize2 = 0;
	cg.testLightFlicker2 = 0;
	cg.testLightColor2[0] = 0;
	cg.testLightColor2[1] = 0;
	cg.testLightColor2[2] = 0;
	cg.testLightType = 0;
	cg.testLightDual = 0;
	cg.testLightFollow = 0;
}

void CG_TestLight_f( void ) {
	char		buf[1024];
	const char	*usage;
	const char	*s;
	const char	*sysInfo;

	sysInfo = CG_ConfigString( CS_SYSTEMINFO );
	s = Info_ValueForKey( sysInfo, "sv_cheats" );
	if ( s[0] != '1' ) {
		CG_Printf( "Cheats must be enabled to use this command.\n" );
		return;
	}

	usage = "Usage: Testlight [dist] [height] [size] [red 0 - 1] [green 0 - 1] [blue 0 - 1] [random] [gunlight]\n";

	trap_Argv( 1, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightDist = atof( buf );
	}

	trap_Argv( 2, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightHeight = atof( buf );
	}

	trap_Argv( 3, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightSize = atof( buf );
	}

	trap_Argv( 4, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[0] = atof( buf );
	}

	trap_Argv( 5, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[1] = atof( buf );
	}

	trap_Argv( 6, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[2] = atof( buf );
	}

	trap_Argv( 7, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFlicker = atof( buf );
	}

	trap_Argv( 8, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFollow = atof( buf );
	}

	VectorMA( cg.refdef.vieworg, cg.testLightDist, cg.refdef.viewaxis[0], cg.testLightOrigin );
	cg.testLightOrigin[2] = cg.refdef.vieworg[2] + cg.testLightHeight;
	cg.testLightType = 0;
	cg.testLightDual = 0;
}

void CG_TestLight2_f( void ) {
	char		buf[1024];
	const char	*usage;
	const char	*s;
	const char	*sysInfo;

	sysInfo = CG_ConfigString( CS_SYSTEMINFO );
	s = Info_ValueForKey( sysInfo, "sv_cheats" );
	if ( s[0] != '1' ) {
		CG_Printf( "Cheats must be enabled to use this command.\n" );
		return;
	}

	usage = "Usage: Testlight2 [dist] [height] [size] [red 0 - 1] [green 0 - 1] [blue 0 - 1] [random] [gunlight]\n";

	trap_Argv( 1, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightDist = atof( buf );
	}

	trap_Argv( 2, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightHeight = atof( buf );
	}

	trap_Argv( 3, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightSize = atof( buf );
	}

	trap_Argv( 4, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[0] = atof( buf );
	}

	trap_Argv( 5, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[1] = atof( buf );
	}

	trap_Argv( 6, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[2] = atof( buf );
	}

	trap_Argv( 7, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFlicker = atof( buf );
	}

	trap_Argv( 8, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFollow = atof( buf );
	}

	VectorMA( cg.refdef.vieworg, cg.testLightDist, cg.refdef.viewaxis[0], cg.testLightOrigin );
	cg.testLightOrigin[2] = cg.refdef.vieworg[2] + cg.testLightHeight;
	cg.testLightType = 1;
	cg.testLightDual = 0;
}

void CG_TestLightDual_f( void ) {
	char		buf[1024];
	const char	*usage;
	const char	*s;
	const char	*sysInfo;

	sysInfo = CG_ConfigString( CS_SYSTEMINFO );
	s = Info_ValueForKey( sysInfo, "sv_cheats" );
	if ( s[0] != '1' ) {
		CG_Printf( "Cheats must be enabled to use this command.\n" );
		return;
	}

	usage = "Usage: TestlightDual [dist] [height] [size1] [red1 0 - 1] [green1 0 - 1] [blue1 0 - 1] [random1] [size2] [red2 0 - 1] [green 0 - 1] [blue 0 - 1] [random2] [gunlight]\n";

	trap_Argv( 1, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightDist = atof( buf );
	}

	trap_Argv( 2, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightHeight = atof( buf );
	}

	trap_Argv( 3, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		CG_ClearTestLight();
		return;
	} else {
		cg.testLightSize = atof( buf );
	}

	trap_Argv( 4, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[0] = atof( buf );
	}

	trap_Argv( 5, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[1] = atof( buf );
	}

	trap_Argv( 6, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor[2] = atof( buf );
	}

	trap_Argv( 7, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFlicker = atof( buf );
	}

	trap_Argv( 8, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightSize2 = atof( buf );
	}

	trap_Argv( 9, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor2[0] = atof( buf );
	}

	trap_Argv( 10, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor2[1] = atof( buf );
	}

	trap_Argv( 11, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightColor2[2] = atof( buf );
	}

	trap_Argv( 12, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFlicker2 = atof( buf );
	}

	trap_Argv( 13, buf, sizeof( buf ) );
	if ( !buf[0] ) {
		CG_Printf( "%s\n", usage );
		return;
	} else {
		cg.testLightFollow = atof( buf );
	}

	VectorMA( cg.refdef.vieworg, cg.testLightDist, cg.refdef.viewaxis[0], cg.testLightOrigin );
	cg.testLightOrigin[2] = cg.refdef.vieworg[2] + cg.testLightHeight;
	cg.testLightDual = 1;
	cg.testLightType = 0;
}

static void CG_AddTestLight( void ) {
	int		timeDelta;

	if ( !cg.testLightSize ) {
		return;
	}
	if ( cg.testLightFollow == 1 ) {
		VectorCopy( cg.snap->ps.origin, cg.testLightOrigin );
		cg.testLightOrigin[2] += DEFAULT_VIEWHEIGHT;
		timeDelta = cg.time - cg.duckTime;
		if ( timeDelta < DUCK_TIME ) {
			cg.testLightOrigin[2] -= cg.duckChange * ( DUCK_TIME - timeDelta ) / DUCK_TIME;
		}
	}
	if ( cg.testLightDual == 1 ) {
		CG_AddDLight( cg.testLightOrigin, cg.testLightSize + ( rand() & cg.testLightFlicker ),
			cg.testLightColor[0], cg.testLightColor[1], cg.testLightColor[2] );
		CG_AddDLight( cg.testLightOrigin, cg.testLightSize2 + ( rand() & cg.testLightFlicker2 ),
			cg.testLightColor2[0], cg.testLightColor2[1], cg.testLightColor2[2] );
	} else if ( cg.testLightType == 1 ) {
		trap_R_AddAdditiveLightToScene( cg.testLightOrigin, cg.testLightSize + ( rand() & cg.testLightFlicker ),
			cg.testLightColor[0], cg.testLightColor[1], cg.testLightColor[2] );
	} else {
		CG_AddDLight( cg.testLightOrigin, cg.testLightSize,
			cg.testLightColor[0], cg.testLightColor[1], cg.testLightColor[2] );
	}
}

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestModel_f (void) {
	vec3_t		angles;

	memset( &cg.testModelEntity, 0, sizeof(cg.testModelEntity) );
	if ( trap_Argc() < 2 ) {
		return;
	}

	Q_strncpyz (cg.testModelName, CG_Argv( 1 ), MAX_QPATH );
	cg.testModelEntity.hModel = trap_R_RegisterModel( cg.testModelName );

	if ( trap_Argc() == 3 ) {
		cg.testModelEntity.backlerp = atof( CG_Argv( 2 ) );
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (! cg.testModelEntity.hModel ) {
		CG_Printf( "Can't register model\n" );
		return;
	}

	VectorMA( cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin );

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis( angles, cg.testModelEntity.axis );
	cg.testGun = qfalse;
}

/*
=================
CG_TestGun_f

Replaces the current view weapon with the given model
=================
*/
void CG_TestGun_f (void) {
	CG_TestModel_f();
	cg.testGun = qtrue;
	cg.testModelEntity.renderfx = RF_MINLIGHT | RF_DEPTHHACK | RF_FIRST_PERSON;
}


void CG_TestModelNextFrame_f (void) {
	cg.testModelEntity.frame++;
	CG_Printf( "frame %i\n", cg.testModelEntity.frame );
}

void CG_TestModelPrevFrame_f (void) {
	cg.testModelEntity.frame--;
	if ( cg.testModelEntity.frame < 0 ) {
		cg.testModelEntity.frame = 0;
	}
	CG_Printf( "frame %i\n", cg.testModelEntity.frame );
}

void CG_TestModelNextSkin_f (void) {
	cg.testModelEntity.skinNum++;
	CG_Printf( "skin %i\n", cg.testModelEntity.skinNum );
}

void CG_TestModelPrevSkin_f (void) {
	cg.testModelEntity.skinNum--;
	if ( cg.testModelEntity.skinNum < 0 ) {
		cg.testModelEntity.skinNum = 0;
	}
	CG_Printf( "skin %i\n", cg.testModelEntity.skinNum );
}

static void CG_AddTestModel (void) {
	int		i;
	vec3_t	angles;

	// re-register the model, because the level may have changed
	cg.testModelEntity.hModel = trap_R_RegisterModel( cg.testModelName );
	if (! cg.testModelEntity.hModel ) {
		CG_Printf ("Can't register model\n");
		return;
	}

	// if testing a gun, set the origin reletive to the view origin
	if ( cg.testGun ) {
		VectorCopy( cg.refdef.vieworg, cg.testModelEntity.origin );

		// allow the position to be adjusted
		for (i=0 ; i<3 ; i++) {
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[0][i] * cg_gun_x.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[1][i] * cg_gun_y.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[2][i] * cg_gun_z.value;
		}
		VectorCopy( cg.refdefViewAngles, angles );
		angles[0] += cg_gun_pitch.value;
		angles[1] += cg_gun_yaw.value;
		angles[2] += cg_gun_roll.value;
		AnglesToAxis( angles, cg.testModelEntity.axis );
	}

	trap_R_AddRefEntityToScene( &cg.testModelEntity );
}



//============================================================================


/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
static void CG_CalcVrect (void) {
	int		size;

	// the intermission should allways be full screen
	if ( cg.snap->ps.pm_type == PM_INTERMISSION ) {
		size = 100;
	} else {
		// bound normal viewsize
		if (cg_viewsize.integer < 30) {
			trap_Cvar_Set ("cg_viewsize","30");
			size = 30;
		} else if (cg_viewsize.integer > 100) {
			trap_Cvar_Set ("cg_viewsize","100");
			size = 100;
		} else {
			size = cg_viewsize.integer;
		}

	}
	cg.refdef.width = cgs.glconfig.vidWidth*size/100;
	cg.refdef.width &= ~1;

	cg.refdef.height = cgs.glconfig.vidHeight*size/100;
	cg.refdef.height &= ~1;

	cg.refdef.x = (cgs.glconfig.vidWidth - cg.refdef.width)/2;
	cg.refdef.y = (cgs.glconfig.vidHeight - cg.refdef.height)/2;
}

//==============================================================================


/*
===============
CG_OffsetThirdPersonView

===============
*/
#define	FOCUS_DISTANCE	512
static void CG_OffsetThirdPersonView( void ) {
	vec3_t		forward, right, up;
	vec3_t		view;
	vec3_t		focusAngles;
	trace_t		trace;
	static vec3_t	mins = { -4, -4, -4 };
	static vec3_t	maxs = { 4, 4, 4 };
	vec3_t		focusPoint;
	float		focusDist;
	float		forwardScale, sideScale;

	cg.refdef.vieworg[2] += cg.predictedPlayerState.viewheight;

	VectorCopy( cg.refdefViewAngles, focusAngles );

	// if dead, look at killer
	if ( cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 ) {
		focusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
		cg.refdefViewAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
	}

	if ( focusAngles[PITCH] > 45 ) {
		focusAngles[PITCH] = 45;		// don't go too far overhead
	}
	AngleVectors( focusAngles, forward, NULL, NULL );

	VectorMA( cg.refdef.vieworg, FOCUS_DISTANCE, forward, focusPoint );

	VectorCopy( cg.refdef.vieworg, view );

	view[2] += 8;

	cg.refdefViewAngles[PITCH] *= 0.5;

	AngleVectors( cg.refdefViewAngles, forward, right, up );

	forwardScale = cos( cg_thirdPersonAngle.value / 180 * M_PI );
	sideScale = sin( cg_thirdPersonAngle.value / 180 * M_PI );
	VectorMA( view, -cg_thirdPersonRange.value * forwardScale, forward, view );
	VectorMA( view, -cg_thirdPersonRange.value * sideScale, right, view );

	// trace a ray from the origin to the viewpoint to make sure the view isn't
	// in a solid block.  Use an 8 by 8 block to prevent the view from near clipping anything

	if (!cg_cameraMode.integer) {
		CG_Trace( &trace, cg.refdef.vieworg, mins, maxs, view, cg.predictedPlayerState.clientNum, MASK_SOLID );

		if ( trace.fraction != 1.0 ) {
			VectorCopy( trace.endpos, view );
			view[2] += (1.0 - trace.fraction) * 32;
			// try another trace to this position, because a tunnel may have the ceiling
			// close enogh that this is poking out

			CG_Trace( &trace, cg.refdef.vieworg, mins, maxs, view, cg.predictedPlayerState.clientNum, MASK_SOLID );
			VectorCopy( trace.endpos, view );
		}
	}


	VectorCopy( view, cg.refdef.vieworg );

	// select pitch to look at focus point from vieword
	VectorSubtract( focusPoint, cg.refdef.vieworg, focusPoint );
	focusDist = sqrt( focusPoint[0] * focusPoint[0] + focusPoint[1] * focusPoint[1] );
	if ( focusDist < 1 ) {
		focusDist = 1;	// should never happen
	}
	cg.refdefViewAngles[PITCH] = -180 / M_PI * atan2( focusPoint[2], focusDist );
	cg.refdefViewAngles[YAW] -= cg_thirdPersonAngle.value;
}


// this causes a compiler bug on mac MrC compiler
static void CG_StepOffset( void ) {
	int		timeDelta;
	
	// smooth out stair climbing
	timeDelta = cg.time - cg.stepTime;
	if ( timeDelta < STEP_TIME ) {
		cg.refdef.vieworg[2] -= cg.stepChange 
			* (STEP_TIME - timeDelta) / STEP_TIME;
	}
}

/*
===============
CG_OffsetFirstPersonView

===============
*/
static void CG_OffsetFirstPersonView( void ) {
	float			*origin;
	float			*angles;
	float			bob;
	float			ratio;
	float			delta;
	float			speed;
	float			f;
	vec3_t			predictedVelocity;
	int				timeDelta;
	clientInfo_t	*ci;
	centity_t		*cent;

	if ( cg.snap->ps.pm_type == PM_INTERMISSION ) {
		return;
	}

	origin = cg.refdef.vieworg;
	angles = cg.refdefViewAngles;

	if ( cg.rocketCamActive ) {
		return;
	}

	// if dead, fix the angle and don't add any kick
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		angles[ROLL] = 40;
		angles[PITCH] = -15;
		angles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		origin[2] += cg.predictedPlayerState.viewheight;
		return;
	}

	ci = &cgs.clientinfo[ cg.predictedPlayerEntity.currentState.clientNum ];
	cent = &cg.predictedPlayerEntity;

	if ( cent->genField732 == 1 ) {
		cent->genField732 = 0;
		if ( ci->playerClass == CLASS_STROGG ) {
			switch ( cent->currentState.weapon ) {
			case WP_BFG:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -50;
				cg.weaponKick[2] = ( rand() & 12 ) - 6.0f;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_RAILGUN:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -5;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_GRENADE_LAUNCHER:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -5;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_SHOTGUN:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -5;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_BOOMSTICK:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -3;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_ROCKET_LAUNCHER:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -5;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			case WP_MACHINEGUN:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -0.5f;
				cg.weaponKick[2] = ( ( rand() & 6 ) - 3.0f ) / 5.0f;
				cg.weaponKick[3] = ( ( rand() & 6 ) - 3.0f ) / 5.0f;
				break;
			case WP_LIGHTNING:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = ( -2.0f - ( rand() & 4 ) ) / 4.0f;
				cg.weaponKick[2] = ( ( rand() & 6 ) - 3.0f ) / 5.0f;
				cg.weaponKick[3] = ( ( rand() & 4 ) - 2.0f ) / 2.0f;
				break;
			default:
				cg.weaponKick[1] = 0;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			}
		} else if ( ci->playerClass == CLASS_EARTH ) {
			switch ( cent->currentState.weapon ) {
			case WP_RAILGUN:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -20;
				cg.weaponKick[2] = ( rand() & 2 ) - 1.0f;
				cg.weaponKick[3] = ( rand() & 4 ) - 2.0f;
				break;
			case WP_ROCKET_LAUNCHER:
				cg.weaponKick[4] = cg.time;
				cg.weaponKick[0] = cg.time + 500;
				cg.weaponKick[1] = -15;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			default:
				cg.weaponKick[1] = 0;
				cg.weaponKick[2] = 0;
				cg.weaponKick[3] = 0;
				break;
			}
		}
	}

	if ( cg.weaponKick[4] ) {
		ratio = cg.time - cg.weaponKick[4];
		if ( ratio < DAMAGE_DEFLECT_TIME ) {
			ratio /= DAMAGE_DEFLECT_TIME;
			angles[PITCH] += ratio * cg.weaponKick[1];
			angles[ROLL] += ratio * cg.weaponKick[2];
			angles[YAW] += ratio * cg.weaponKick[3];
		} else {
			ratio = 1.0 - ( ratio - DAMAGE_DEFLECT_TIME ) / DAMAGE_RETURN_TIME;
			if ( ratio > 0 ) {
				angles[PITCH] += ratio * cg.weaponKick[1];
				angles[ROLL] += ratio * cg.weaponKick[2];
				angles[YAW] += ratio * cg.weaponKick[3];
			}
		}
	}

	// add angles based on weapon kick
	VectorAdd (angles, cg.kick_angles, angles);

	// add angles based on damage kick
	if ( cg.damageTime ) {
		ratio = cg.time - cg.damageTime;
		if ( ratio < DAMAGE_DEFLECT_TIME ) {
			ratio /= DAMAGE_DEFLECT_TIME;
			angles[PITCH] += ratio * cg.v_dmg_pitch;
			angles[ROLL] += ratio * cg.v_dmg_roll;
		} else {
			ratio = 1.0 - ( ratio - DAMAGE_DEFLECT_TIME ) / DAMAGE_RETURN_TIME;
			if ( ratio > 0 ) {
				angles[PITCH] += ratio * cg.v_dmg_pitch;
				angles[ROLL] += ratio * cg.v_dmg_roll;
			}
		}
	}

	// add pitch based on fall kick
#if 0
	ratio = ( cg.time - cg.landTime) / FALL_TIME;
	if (ratio < 0)
		ratio = 0;
	angles[PITCH] += ratio * cg.fall_value;
#endif

	// add angles based on velocity
	VectorCopy( cg.predictedPlayerState.velocity, predictedVelocity );

	delta = DotProduct ( predictedVelocity, cg.refdef.viewaxis[0]);
	angles[PITCH] += delta * cg_runpitch.value;
	
	delta = DotProduct ( predictedVelocity, cg.refdef.viewaxis[1]);
	angles[ROLL] -= delta * cg_runroll.value;

	// add angles based on bob

	// make sure the bob is visible even at low speeds
	speed = cg.xyspeed > 200 ? cg.xyspeed : 200;

	if ( ci->playerClass != CLASS_STROGG ) {
		delta = cg.bobfracsin * cg_bobpitch.value * speed;
		if (cg.predictedPlayerState.pm_flags & PMF_DUCKED)
			delta *= 3;		// crouching
		angles[PITCH] += delta;
		delta = cg.bobfracsin * cg_bobroll.value * speed;
		if (cg.predictedPlayerState.pm_flags & PMF_DUCKED)
			delta *= 3;		// crouching accentuates roll
		if (cg.bobcycle & 1)
			delta = -delta;
		angles[ROLL] += delta;
	}

//===================================

	// add view height
	origin[2] += cg.predictedPlayerState.viewheight;

	// smooth out duck height changes
	timeDelta = cg.time - cg.duckTime;
	if ( timeDelta < DUCK_TIME) {
		cg.refdef.vieworg[2] -= cg.duckChange 
			* (DUCK_TIME - timeDelta) / DUCK_TIME;
	}

	// add bob height
	if ( ci->playerClass != CLASS_STROGG ) {
		bob = cg.bobfracsin * cg.xyspeed * cg_bobup.value;
		if (bob > 6) {
			bob = 6;
		}

		origin[2] += bob;
	}


	// add fall height
	delta = cg.time - cg.landTime;
	if ( delta < LAND_DEFLECT_TIME ) {
		f = delta / LAND_DEFLECT_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	} else if ( delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME ) {
		delta -= LAND_DEFLECT_TIME;
		f = 1.0 - ( delta / LAND_RETURN_TIME );
		cg.refdef.vieworg[2] += cg.landChange * f;
	}

	// add step offset
	CG_StepOffset();

	// add kick offset

	VectorAdd (origin, cg.kick_origin, origin);

	// pivot the eye based on a neck length
#if 0
	{
#define	NECK_LENGTH		8
	vec3_t			forward, up;
 
	cg.refdef.vieworg[2] -= NECK_LENGTH;
	AngleVectors( cg.refdefViewAngles, forward, NULL, up );
	VectorMA( cg.refdef.vieworg, 3, forward, cg.refdef.vieworg );
	VectorMA( cg.refdef.vieworg, NECK_LENGTH, up, cg.refdef.vieworg );
	}
#endif
}

//======================================================================

void CG_ZoomDown_f( void ) { 
	if ( cg.zoomed ) {
		return;
	}
	cg.zoomed = qtrue;
	cg.zoomTime = cg.time;
}

void CG_ZoomUp_f( void ) { 
	if ( !cg.zoomed ) {
		return;
	}
	cg.zoomed = qfalse;
	cg.zoomTime = cg.time;
}


/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
#define	WAVE_AMPLITUDE	1
#define	WAVE_FREQUENCY	0.4

static int CG_CalcFov( void ) {
	float	x;
	float	phase;
	float	v;
	int		contents;
	float	fov_x, fov_y;
	float	zoomFov;
	float	f;
	int		inwater;
	centity_t *cent = &cg.predictedPlayerEntity;
	clientInfo_t *ci = &cgs.clientinfo[ cent->currentState.clientNum ];

	if ( cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		// if in intermission, use a fixed value
		fov_x = 90;
	} else {
		// user selectable
		if ( cgs.dmflags & DF_FIXED_FOV ) {
			// dmflag to prevent wide fov for all clients
			fov_x = 90;
		} else {
			fov_x = cg_fov.value;
			if ( fov_x < 1 ) {
				fov_x = 1;
			} else if ( fov_x > 160 ) {
				fov_x = 160;
			}
		}

		// account for zooms
		zoomFov = cg_zoomFov.value;
		if ( zoomFov < 1 ) {
			zoomFov = 1;
		} else if ( zoomFov > 160 ) {
			zoomFov = 160;
		}

		if ( cg.zoomed ) {
			f = ( cg.time - cg.zoomTime ) / (float)ZOOM_TIME;
			if ( f > 1.0 ) {
				fov_x = zoomFov;
			} else {
				fov_x = fov_x + f * ( zoomFov - fov_x );
			}
		} else {
			f = ( cg.time - cg.zoomTime ) / (float)ZOOM_TIME;
			if ( f > 1.0 ) {
				fov_x = fov_x;
			} else {
				fov_x = zoomFov + f * ( fov_x - zoomFov );
			}
		}
	}

	x = cg.refdef.width / tan( fov_x / 360 * M_PI );
	fov_y = atan2( cg.refdef.height, x );
	fov_y = fov_y * 360 / M_PI;

	// warp if underwater
	contents = CG_PointContents( cg.refdef.vieworg, -1 );
	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ){
		phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		v = WAVE_AMPLITUDE * sin( phase );
		fov_x += v;
		fov_y -= v;
		inwater = qtrue;
	}
	else {
		inwater = qfalse;
	}


	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	if ( !cg.zoomed ) {
		cg.zoomSensitivity = 1;
	} else {
		cg.zoomSensitivity = cg.refdef.fov_y / 75.0;
	}

	return inwater;
}



/*
===============
CG_DamageBlendBlob

===============
*/
static void CG_DamageBlendBlob( void ) {
	int			t;
	int			maxTime;
	refEntity_t		ent;

	if ( !cg.damageValue ) {
		return;
	}

	//if (cg.cameraMode) {
	//	return;
	//}

	// ragePro systems can't fade blends, so don't obscure the screen
	if ( cgs.glconfig.hardwareType == GLHW_RAGEPRO ) {
		return;
	}

	maxTime = DAMAGE_TIME;
	t = cg.time - cg.damageTime;
	if ( t <= 0 || t >= maxTime ) {
		return;
	}


	memset( &ent, 0, sizeof( ent ) );
	ent.reType = RT_SPRITE;
	ent.renderfx = RF_FIRST_PERSON;

	VectorMA( cg.refdef.vieworg, 8, cg.refdef.viewaxis[0], ent.origin );
	VectorMA( ent.origin, cg.damageX * -8, cg.refdef.viewaxis[1], ent.origin );
	VectorMA( ent.origin, cg.damageY * 8, cg.refdef.viewaxis[2], ent.origin );

	ent.radius = cg.damageValue * 3;
	ent.customShader = cgs.media.viewBloodShader;
	ent.shaderRGBA[0] = 255;
	ent.shaderRGBA[1] = 255;
	ent.shaderRGBA[2] = 255;
	ent.shaderRGBA[3] = 200 * ( 1.0 - ((float)t / maxTime) );
	trap_R_AddRefEntityToScene( &ent );
}


/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
static int CG_CalcViewValues( void ) {
	playerState_t	*ps;

	memset( &cg.refdef, 0, sizeof( cg.refdef ) );

	// strings for in game rendering
	// Q_strncpyz( cg.refdef.text[0], "Park Ranger", sizeof(cg.refdef.text[0]) );
	// Q_strncpyz( cg.refdef.text[1], "19", sizeof(cg.refdef.text[1]) );

	// calculate size of 3D view
	CG_CalcVrect();

	ps = &cg.predictedPlayerState;
/*
	if (cg.cameraMode) {
		vec3_t origin, angles;
		if (trap_getCameraInfo(cg.time, &origin, &angles)) {
			VectorCopy(origin, cg.refdef.vieworg);
			angles[ROLL] = 0;
			VectorCopy(angles, cg.refdefViewAngles);
			AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
			return CG_CalcFov();
		} else {
			cg.cameraMode = qfalse;
		}
	}
*/
	// intermission view
	if ( ps->pm_type == PM_INTERMISSION ) {
		VectorCopy( ps->origin, cg.refdef.vieworg );
		VectorCopy( ps->viewangles, cg.refdefViewAngles );
		AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
		return CG_CalcFov();
	}

	cg.bobcycle = ( ps->bobCycle & 128 ) >> 7;
	cg.bobfracsin = fabs( sin( ( ps->bobCycle & 127 ) / 127.0 * M_PI ) );
	cg.xyspeed = sqrt( ps->velocity[0] * ps->velocity[0] +
		ps->velocity[1] * ps->velocity[1] );


	if ( ( cg.snap->ps.eFlags & EF_KAMIKAZE ) && cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		if ( !cg.rocketCamActive ) {
			cg.rocketCamActive = qtrue;
		}
	}
	if ( cg.snap->ps.stats[STAT_HEALTH] > 0 ) {
		cg.rocketCamActive = qfalse;
	}

	if ( cg.rocketCamActive ) {
		if ( !cg.rocketCamTime ) {
			CG_VengeanceCam1();
		} else {
			CG_VengeanceCam2();
		}
	} else {
		VectorCopy( ps->origin, cg.refdef.vieworg );
		VectorCopy( ps->viewangles, cg.refdefViewAngles );
		VectorCopy( ps->origin, cg.rocketCamOrigin );
		VectorCopy( ps->viewangles, cg.rocketCamAngles );
		cg.rocketCamTime = 0;
	}

	if (cg_cameraOrbit.integer) {
		if (cg.time > cg.nextOrbitTime) {
			cg.nextOrbitTime = cg.time + cg_cameraOrbitDelay.integer;
			cg_thirdPersonAngle.value += cg_cameraOrbit.value;
		}
	}
	// add error decay
	if ( cg_errorDecay.value > 0 ) {
		int		t;
		float	f;

		t = cg.time - cg.predictedErrorTime;
		f = ( cg_errorDecay.value - t ) / cg_errorDecay.value;
		if ( f > 0 && f < 1 ) {
			VectorMA( cg.refdef.vieworg, f, cg.predictedError, cg.refdef.vieworg );
		} else {
			cg.predictedErrorTime = 0;
		}
	}

	if ( cg.renderingThirdPerson && !cg.rocketCamActive ) {
		// back away from character
		CG_OffsetThirdPersonView();
	} else {
		// offset for local bobbing and kicks
		CG_OffsetFirstPersonView();
	}

	// position eye reletive to origin
	AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );

	if ( cg.hyperspace ) {
		cg.refdef.rdflags |= RDF_NOWORLDMODEL | RDF_HYPERSPACE;
	}

	// field of view
	return CG_CalcFov();
}


/*
=====================
CG_PowerupTimerSounds
=====================
*/
static void CG_PowerupTimerSounds( void ) {
	int		i;
	int		t;

	// powerup timers going away
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
		t = cg.snap->ps.powerups[i];
		if ( i == PW_DISRUPTOR || i == PW_AMPLIFIER || i == PW_TIMEACCEL || i == PW_AUTODOC || i == PW_BERSERKER ) {
			continue;
		}
		if ( t <= cg.time ) {
			continue;
		}
		if ( t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME ) {
			continue;
		}
		if ( ( t - cg.time ) / POWERUP_BLINK_TIME != ( t - cg.oldTime ) / POWERUP_BLINK_TIME ) {
			if ( i == PW_VENGEANCE ) {
				trap_S_StartSound( NULL, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.wearOffSound );
			} else {
				trap_S_StartSound( NULL, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.wearOffSound );
			}
		}
	}
}

/*
=====================
CG_AddBufferedSound
=====================
*/
void CG_AddBufferedSound( sfxHandle_t sfx ) {
	if ( !sfx )
		return;
	cg.soundBuffer[cg.soundBufferIn] = sfx;
	cg.soundBufferIn = (cg.soundBufferIn + 1) % MAX_SOUNDBUFFER;
	if (cg.soundBufferIn == cg.soundBufferOut) {
		cg.soundBufferOut++;
	}
}

/*
=====================
CG_PlayBufferedSounds
=====================
*/
static void CG_PlayBufferedSounds( void ) {
	if ( cg.soundTime < cg.time ) {
		if (cg.soundBufferOut != cg.soundBufferIn && cg.soundBuffer[cg.soundBufferOut]) {
			trap_S_StartLocalSound(cg.soundBuffer[cg.soundBufferOut], CHAN_ANNOUNCER);
			cg.soundBuffer[cg.soundBufferOut] = 0;
			cg.soundBufferOut = (cg.soundBufferOut + 1) % MAX_SOUNDBUFFER;
			cg.soundTime = cg.time + 750;
		}
	}
}

//=========================================================================

static void CG_DrawPowerupViewBlends( void ) {
	refEntity_t	ent;
	int			i;

	if ( cgs.glconfig.hardwareType == GLHW_RAGEPRO ) {
		return;
	}
	if ( cg_testblend.integer ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_SPAWNPROTECT ) {
		return;
	}

	if ( cg.snap->ps.stats[STAT_PLAYERCLASS] == CLASS_DOOM ) {
		if ( cg.snap->ps.powerups[PW_BATTLESUIT] ) {
			int		overbright;
			char	buf[16];
			int		fullscreen;

			memset( &ent, 0, sizeof( ent ) );
			ent.hModel = cgs.media.planeModel;
			ent.customShader = cgs.media.invulnDoomViewShader;
			ent.renderfx = RF_MINLIGHT | RF_FIRST_PERSON | RF_DEPTHHACK;
			ent.renderfx &= ~RF_THIRD_PERSON;
			VectorCopy( cg.refdef.vieworg, ent.origin );
			VectorCopy( cg.refdef.viewaxis[0], ent.axis[0] );
			VectorCopy( cg.refdef.viewaxis[1], ent.axis[1] );
			VectorCopy( cg.refdef.viewaxis[2], ent.axis[2] );
			for ( i = 0 ; i < 3 ; i++ ) {
				ent.origin[i] += cg.refdef.viewaxis[0][i] * 2;
			}
			trap_R_AddRefEntityToScene( &ent );

			trap_Cvar_VariableStringBuffer( "r_overbrightbits", buf, sizeof( buf ) );
			overbright = atof( buf );
			trap_Cvar_VariableStringBuffer( "r_fullscreen", buf, sizeof( buf ) );
			fullscreen = atof( buf );
			if ( overbright > 0 && fullscreen > 0 ) {
				int			j;
				refEntity_t	ent2;

				if ( overbright > 5 ) {
					overbright = 5;
				}
				switch ( overbright ) {
				case 1:
					overbright = 2;
					break;
				case 2:
				default:
					overbright = 5;
					break;
				}
				for ( j = 0 ; j < overbright ; j++ ) {
					memset( &ent2, 0, sizeof( ent2 ) );
					ent2.hModel = cgs.media.planeModel;
					ent2.customShader = cgs.media.invulnDoomOverbrightShader;
					ent2.renderfx = RF_MINLIGHT | RF_FIRST_PERSON | RF_DEPTHHACK;
					ent2.renderfx &= ~RF_THIRD_PERSON;
					VectorCopy( cg.refdef.vieworg, ent2.origin );
					VectorCopy( cg.refdef.viewaxis[0], ent2.axis[0] );
					VectorCopy( cg.refdef.viewaxis[1], ent2.axis[1] );
					VectorCopy( cg.refdef.viewaxis[2], ent2.axis[2] );
					for ( i = 0 ; i < 3 ; i++ ) {
						ent2.origin[i] += cg.refdef.viewaxis[0][i] * ( 2.1f + j * 0.2f );
					}
					trap_R_AddRefEntityToScene( &ent2 );
				}
			}
		}
	}

	if ( cg.snap->ps.powerups[PW_BERSERKER] ) {
		centity_t	*cent = &cg_entities[ cg.snap->ps.clientNum ];

		memset( &ent, 0, sizeof( ent ) );
		ent.hModel = cgs.media.planeModel;
		ent.customShader = cgs.media.berserkViewShader;
		ent.renderfx = RF_MINLIGHT | RF_FIRST_PERSON | RF_DEPTHHACK;
		ent.renderfx &= ~RF_THIRD_PERSON;
		VectorCopy( cg.refdef.vieworg, ent.origin );
		VectorCopy( cg.refdef.viewaxis[0], ent.axis[0] );
		VectorCopy( cg.refdef.viewaxis[1], ent.axis[1] );
		VectorCopy( cg.refdef.viewaxis[2], ent.axis[2] );
		for ( i = 0 ; i < 3 ; i++ ) {
			ent.origin[i] += cg.refdef.viewaxis[0][i] * 2;
		}
		if ( cg.snap->ps.powerups[PW_BERSERKER] > cg.time ) {
			ent.shaderRGBA[0] = 255;
			ent.shaderRGBA[1] = 255;
			ent.shaderRGBA[2] = 255;
			ent.shaderRGBA[3] = (byte)( 128.0f * ( (float)( cg.snap->ps.powerups[PW_BERSERKER] - cg.time ) / 30000.0f ) );
		}
		trap_R_AddRefEntityToScene( &ent );
	}

	if ( cg.snap->ps.powerups[PW_BURNING] ) {
		centity_t	*cent = &cg_entities[ cg.snap->ps.clientNum ];

		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		ent.radius = 5;
		ent.customShader = cgs.media.genMedia556[2];
		ent.renderfx = RF_MINLIGHT | RF_FIRST_PERSON | RF_DEPTHHACK;
		ent.renderfx &= ~RF_THIRD_PERSON;
		VectorCopy( cg.refdef.vieworg, ent.origin );
		VectorCopy( cg.refdef.viewaxis[0], ent.axis[0] );
		VectorCopy( cg.refdef.viewaxis[1], ent.axis[1] );
		VectorCopy( cg.refdef.viewaxis[2], ent.axis[2] );
		for ( i = 0 ; i < 3 ; i++ ) {
			ent.origin[i] += cg.refdef.viewaxis[0][i] * 2;
		}
		trap_R_AddRefEntityToScene( &ent );
	}
}

static void CG_PrintPermittedClasses( void ) {
	const char	*s1 = "";
	const char	*s2 = "";
	const char	*s3 = "";
	const char	*s4 = "";
	const char	*s5 = "";

	cgs.oldGenflags = cgs.genflags;
	if ( ( cgs.genflags & GF_CLASS_TEAMS ) && cgs.gametype >= GT_TEAM ) {
		if ( !Q_stricmp( cgs.redTeam, "earth" ) ) {
			s1 = "Earth Soldiers  ";
		} else if ( !Q_stricmp( cgs.redTeam, "doom" ) ) {
			s1 = "Doom Warriors  ";
		} else if ( !Q_stricmp( cgs.redTeam, "slipgate" ) ) {
			s1 = "Slipgaters  ";
		} else if ( !Q_stricmp( cgs.redTeam, "strogg" ) ) {
			s1 = "Strogg Troopers  ";
		} else if ( !Q_stricmp( cgs.redTeam, "arena" ) ) {
			s1 = "Arena Gladiators  ";
		}
		if ( !Q_stricmp( cgs.blueTeam, "earth" ) ) {
			s2 = "Earth Soldiers  ";
		} else if ( !Q_stricmp( cgs.blueTeam, "doom" ) ) {
			s2 = "Doom Warriors  ";
		} else if ( !Q_stricmp( cgs.blueTeam, "slipgate" ) ) {
			s2 = "Slipgaters  ";
		} else if ( !Q_stricmp( cgs.blueTeam, "strogg" ) ) {
			s2 = "Strogg Troopers  ";
		} else if ( !Q_stricmp( cgs.blueTeam, "arena" ) ) {
			s2 = "Arena Gladiators  ";
		}
	} else {
		if ( !( cgs.genflags & 1 ) ) {
			s1 = "Earth Soldiers  ";
		}
		if ( !( cgs.genflags & 2 ) ) {
			s2 = "Doom Warriors  ";
		}
		if ( !( cgs.genflags & 4 ) ) {
			s3 = "Slipgaters  ";
		}
		if ( !( cgs.genflags & 8 ) ) {
			s4 = "Strogg Troopers  ";
		}
		if ( !( cgs.genflags & 16 ) ) {
			s5 = "Arena Gladiators  ";
		}
	}
	if ( cgs.genflags == 31 && ( !( cgs.genflags & GF_CLASS_TEAMS ) || cgs.gametype < GT_TEAM ) ) {
		CG_Printf( "Classes permitted on this server: Random Class\n" );
	} else {
		CG_Printf( "Classes permitted on this server:\n%s%s%s%s%s\n", s1, s2, s3, s4, s5 );
	}
}

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/
void CG_DrawActiveFrame( int serverTime, stereoFrame_t stereoView, qboolean demoPlayback ) {
	int		inwater;

	cg.time = serverTime;
	cg.demoPlayback = demoPlayback;

	// update cvars
	CG_UpdateCvars();

	// if we are only updating the screen as a loading
	// pacifier, don't even try to read snapshots
	if ( cg.infoScreenText[0] != 0 ) {
		CG_DrawInformation();
		return;
	}

	// any looped sounds will be respecified as entities
	// are added to the render list
	trap_S_ClearLoopingSounds(qfalse);

	// clear all the render lists
	trap_R_ClearScene();

	// set up cg.snap and possibly cg.nextSnap
	CG_ProcessSnapshots();

	// if we haven't received any snapshots yet, all
	// we can draw is the information screen
	if ( !cg.snap || ( cg.snap->snapFlags & SNAPFLAG_NOT_ACTIVE ) ) {
		CG_DrawInformation();
		return;
	}

	// let the client system know what our weapon and zoom settings are
	trap_SetUserCmdValue( cg.weaponSelect, cg.zoomSensitivity );

	// this counter will be bumped for every valid scene we generate
	cg.clientFrame++;

	// update cg.predictedPlayerState
	CG_PredictPlayerState();

	// decide on third person view
	cg.renderingThirdPerson = cg_thirdPerson.integer || (cg.snap->ps.stats[STAT_HEALTH] <= 0);

	// build cg.refdef
	inwater = CG_CalcViewValues();

	// first person blend blobs, done after AnglesToAxis
	if ( !cg.renderingThirdPerson ) {
		CG_DamageBlendBlob();
	}

	if ( cgs.oldGenflags != cgs.genflags ) {
		CG_PrintPermittedClasses();
	}
	CG_CheckClassBinds();

	// build the render lists
	if ( !cg.hyperspace ) {
		CG_AddPacketEntities();			// adter calcViewValues, so predicted player state is correct
		CG_AddMarks();
		CG_AddParticles ();
		CG_AddLocalEntities();
		CG_AddAtmosphericEffects();
		if ( cg_itemRainActive && cg_itemRainEndTime > cg.time ) {
			cg_itemRainDrawing = qtrue;
			CG_EffectParse( "T=ITEMRAIN" );
			CG_AddAtmosphericEffects();
		} else {
			cg_itemRainActive = qfalse;
			cg_itemRainDrawing = qfalse;
			cg_itemRainEndTime = 0;
		}
		CG_AddTestLight();
	}
	CG_AddViewWeapon( &cg.predictedPlayerState );
	if ( !cg.hyperspace ) {
		CG_AddTrails();
	}

	// add buffered sounds
	CG_PlayBufferedSounds();

	// play buffered voice chats
	CG_PlayBufferedVoiceChats();

	// finish up the rest of the refdef
	if ( cg.testModelEntity.hModel ) {
		CG_AddTestModel();
	}
	CG_DrawPowerupViewBlends();
	cg.refdef.time = cg.time;
	memcpy( cg.refdef.areamask, cg.snap->areamask, sizeof( cg.refdef.areamask ) );

	// warning sounds when powerup is wearing off
	CG_PowerupTimerSounds();

	// update audio positions
	trap_S_Respatialize( cg.snap->ps.clientNum, cg.refdef.vieworg, cg.refdef.viewaxis, inwater );

	// make sure the lagometerSample and frame timing isn't done twice when in stereo
	if ( stereoView != STEREO_RIGHT ) {
		cg.frametime = cg.time - cg.oldTime;
		if ( cg.frametime < 0 ) {
			cg.frametime = 0;
		}
		cg.oldTime = cg.time;
		CG_AddLagometerFrameInfo();
	}
	if (cg_timescale.value != cg_timescaleFadeEnd.value) {
		if (cg_timescale.value < cg_timescaleFadeEnd.value) {
			cg_timescale.value += cg_timescaleFadeSpeed.value * ((float)cg.frametime) / 1000;
			if (cg_timescale.value > cg_timescaleFadeEnd.value)
				cg_timescale.value = cg_timescaleFadeEnd.value;
		}
		else {
			cg_timescale.value -= cg_timescaleFadeSpeed.value * ((float)cg.frametime) / 1000;
			if (cg_timescale.value < cg_timescaleFadeEnd.value)
				cg_timescale.value = cg_timescaleFadeEnd.value;
		}
		if (cg_timescaleFadeSpeed.value) {
			trap_Cvar_Set("timescale", va("%f", cg_timescale.value));
		}
	}

	// actually issue the rendering calls
	CG_DrawActive( stereoView );

	if ( cg_stats.integer ) {
		CG_Printf( "cg.clientFrame:%i\n", cg.clientFrame );
	}


}

