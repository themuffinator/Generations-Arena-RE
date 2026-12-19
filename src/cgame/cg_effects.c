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
// cg_effects.c -- these functions generate localentities, usually as a result
// of event processing

#include "cg_local.h"

/*
==================
CG_AddDebrisTrail
==================
*/
void CG_AddDebrisTrail( localEntity_t *le ) {
	vec3_t		newOrigin;
	trace_t		trace;
	int			t;
	float		lifeFrac;
	vec4_t		color;
	int			step = 50;

	for ( t = le->lastUpdateTime + step; t < cg.time; t += step ) {
		BG_EvaluateTrajectory( &le->pos, t, newOrigin, cgs.gravity / 3 );

		CG_Trace( &trace, le->refEntity.origin, NULL, NULL, newOrigin, -1, MASK_SHOT );
		if ( trace.startsolid ) {
			VectorCopy( newOrigin, trace.endpos );
			trace.fraction = 1.0f;
		}

		lifeFrac = (float)( t - le->startTime ) / (float)( le->endTime - le->startTime );
		color[0] = 1.0f;
		color[1] = 1.0f;
		color[2] = 1.0f;
		color[3] = ( rand() % 50 ) * ( 0.5f + 0.5f * ( 1.0f - lifeFrac ) );

		VectorCopy( trace.endpos, le->refEntity.origin );
		if ( le->trailFlags & 1 ) {
			CG_TracerBeam( le->refEntity.origin, trace.endpos, 3.0f, cgs.media.tracerShader, color );
			le->smokeTrailJunc = CG_AddSmokeJunc( le->smokeTrailJunc,
				le->leFlags,
				le->refEntity.origin,
				(int)( 2000.0 * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ) ),
				1.0 * ( trace.fraction == 1.0 ) * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ),
				1,
				(int)( 60.0 * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ) ) );
		} else {
			le->smokeTrailJunc = CG_AddSmokeJunc( le->smokeTrailJunc,
				le->leFlags,
				le->refEntity.origin,
				(int)( 2000.0 * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ) ),
				1.0 * ( trace.fraction == 1.0 ) * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ),
				1,
				(int)( 60.0 * ( 0.5 + 0.5 * ( 1.0 - lifeFrac ) ) ) );
		}

		if ( trace.fraction < 1.0f ) {
			CG_ReflectVelocity( le, &trace, cgs.gravity / 3 );
			if ( VectorLength( le->pos.trDelta ) < 1.0f || ( trace.surfaceFlags & SURF_SKY ) ) {
				CG_FreeLocalEntity( le );
				return;
			}
			le->pos.trTime = t;
		}
		le->lastUpdateTime = t;
	}
}

/*
==================
CG_FireballBurst
==================
*/
void CG_FireballBurst( vec3_t origin, vec3_t dir, int speed, int duration, int count, qhandle_t shader ) {
	localEntity_t	*le;
	vec3_t			v, vel;
	refEntity_t		*re;
	int				i;
	float			offset;

	for ( i = 0; i < count; i++ ) {
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		v[0] = dir[0] + crandom() * 0.9f;
		v[1] = dir[1] + crandom() * 0.9f;
		v[2] = 0.2f + random() * 0.8f;

		vel[0] = v[0] * ( speed + speed * 0.5 * crandom() ),
		vel[1] = v[1] * ( speed + speed * 0.5 * crandom() );
		vel[2] = v[2] * ( speed + speed * 0.5 * crandom() );

		le->leType = LE_DEBRIS_TRAIL;
		le->startTime = cg.time;
		le->endTime = le->startTime + duration + (int)( ( (float)duration * 0.8f ) * crandom() );
		le->lastUpdateTime = cg.time;

		VectorCopy( origin, re->origin );
		AxisCopy( axisDefault, re->axis );

		le->pos.trType = TR_GRAVITY;
		VectorCopy( origin, le->pos.trBase );
		VectorCopy( vel, le->pos.trDelta );
		le->pos.trTime = cg.time;

		offset = 10.0f + random() * 40.0f;
		BG_EvaluateTrajectory( &le->pos, cg.time + (int)offset, le->pos.trBase, cgs.gravity / 3 );

		le->bounceFactor = 0.5f;
		le->trailRadius = 5.0f + random() * 5.0f;
		le->trailFlags |= 1;
		le->leFlags = shader;
	}
}

/*
==================
CG_AddSparkTrail
==================
*/
void CG_AddSparkTrail( localEntity_t *le ) {
	trace_t	trace;
	float	lifeFrac;
	vec3_t	newOrigin;
	float	t;

	t = cg.time - cg.frametime;
	while ( 1 ) {
		BG_EvaluateTrajectory( &le->pos, cg.time, newOrigin, cgs.gravity );

		CG_Trace( &trace, le->refEntity.origin, NULL, NULL, newOrigin, -1, MASK_SHOT );
		if ( trace.startsolid ) {
			VectorCopy( newOrigin, trace.endpos );
			trace.fraction = 1.0f;
		}

		VectorCopy( trace.endpos, le->refEntity.origin );
		t += cg.frametime * trace.fraction;

		lifeFrac = (float)( cg.time - le->startTime ) / (float)( le->endTime - le->startTime );
		le->sparkTrailJunc = CG_AddSparkJunc( le->sparkTrailJunc,
			le->refEntity.customShader,
			le->refEntity.origin,
			200,
			1.0f - lifeFrac,
			0.0f,
			1.5f * ( ( 2.0f * lifeFrac ) * ( 1 + ( ( le->endTime - le->startTime ) > 400 ) ) ),
			1.5f * ( ( 2.0f * lifeFrac ) * ( 1 + ( ( le->endTime - le->startTime ) > 400 ) ) ) );

		if ( trace.fraction < 1.0f ) {
			CG_FreeLocalEntity( le );
			return;
		}
		if ( trace.fraction == 1.0f || t >= cg.time ) {
			break;
		}
	}
}

/*
==================
CG_ParticleSparkBurst
==================
*/
void CG_ParticleSparkBurst( vec3_t origin, vec3_t dir, int speed, int duration, int count, float spread, float width, float height, float alpha, char *shaderName ) {
	vec3_t	vel;
	int		i;
	vec3_t	pos;

	vel[1] = vel[0] = 0;
	vel[2] = speed;
	VectorCopy( origin, pos );
	CG_Particle_Spark2( pos, vel, duration, width, height, alpha, shaderName );

	for ( i = 0; i < count; i++ ) {
		vel[0] = dir[0] * crandom() * speed * spread;
		vel[1] = dir[1] * crandom() * speed * spread;
		vel[2] = dir[2] * random() * speed;
		CG_Particle_Spark2( pos, vel, duration + ( rand() % ( duration >> 1 ) ), width, height, alpha, shaderName );
	}
}

/*
==================
CG_ParticleSmokeBurst
==================
*/
void CG_ParticleSmokeBurst( vec3_t origin, vec3_t dir, int speed, int duration, int count, float spread, float size, qhandle_t shader ) {
	vec3_t	vel;
	vec3_t	pos;
	int		i;

	for ( i = 0; i < count; i++ ) {
		vel[0] = dir[0] + crandom() * spread;
		vel[1] = dir[1] + crandom() * spread;
		vel[2] = dir[2] + crandom() * spread;
		VectorScale( vel, speed, vel );

		VectorCopy( origin, pos );
		pos[0] += dir[0] * ( 2.0f + random() * 4.0f );
		pos[1] += dir[1] * ( 2.0f + random() * 4.0f );
		pos[2] += dir[2] * ( 2.0f + random() * 4.0f );

		CG_Particle_FireSpark( pos, vel, 300 + ( rand() % 300 ), size, shader );
	}
}

/*
==================
CG_SparkBurst
==================
*/
void CG_SparkBurst( vec3_t origin, vec3_t dir, int speed, int duration, int count, float spread ) {
	localEntity_t	*le;
	vec3_t			vel;
	refEntity_t		*re;
	int				i;

	for ( i = 0; i < count; i++ ) {
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		vel[0] = dir[0] + crandom() * spread;
		vel[1] = dir[1] + crandom() * spread;
		vel[2] = dir[2] + crandom() * spread;
		VectorScale( vel, speed, vel );

		le->leType = LE_SPARK_TRAIL;
		le->startTime = cg.time;
		le->endTime = le->startTime + duration - (int)( random() * 0.5f * duration );
		le->lastUpdateTime = cg.time;

		VectorCopy( origin, re->origin );
		AxisCopy( axisDefault, re->axis );

		le->pos.trType = TR_GRAVITY;
		VectorCopy( origin, le->pos.trBase );
		le->pos.trBase[0] += dir[0] * ( 2.0f + random() * 4.0f );
		le->pos.trBase[1] += dir[1] * ( 2.0f + random() * 4.0f );
		le->pos.trBase[2] += dir[2] * ( 2.0f + random() * 4.0f );
		VectorCopy( vel, le->pos.trDelta );
		le->pos.trTime = cg.time;

		le->refEntity.customShader = cgs.media.tracerShader;
		le->bounceFactor = 0.9f;
	}
}


/*
==================
CG_BubbleTrail

Bullets shot underwater
==================
*/
void CG_BubbleTrail( vec3_t start, vec3_t end, float spacing ) {
	vec3_t		move;
	vec3_t		vec;
	float		len;
	int			i;

	if ( cg_noProjectileTrail.integer ) {
		return;
	}

	VectorCopy (start, move);
	VectorSubtract (end, start, vec);
	len = VectorNormalize (vec);

	// advance a random amount first
	i = rand() % (int)spacing;
	VectorMA( move, i, vec, move );

	VectorScale (vec, spacing, vec);

	for ( ; i < len; i += spacing ) {
		localEntity_t	*le;
		refEntity_t		*re;

		le = CG_AllocLocalEntity();
		le->leFlags = LEF_PUFF_DONT_SCALE;
		le->leType = LE_MOVE_SCALE_FADE;
		le->startTime = cg.time;
		le->endTime = cg.time + 1000 + random() * 250;
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );

		re = &le->refEntity;
		re->shaderTime = cg.time / 1000.0f;

		re->reType = RT_SPRITE;
		re->rotation = 0;
		re->radius = 3;
		re->customShader = cgs.media.waterBubbleShader;
		re->shaderRGBA[0] = 0xff;
		re->shaderRGBA[1] = 0xff;
		re->shaderRGBA[2] = 0xff;
		re->shaderRGBA[3] = 0xff;

		le->color[3] = 1.0;

		le->pos.trType = TR_LINEAR;
		le->pos.trTime = cg.time;
		VectorCopy( move, le->pos.trBase );
		le->pos.trDelta[0] = crandom()*5;
		le->pos.trDelta[1] = crandom()*5;
		le->pos.trDelta[2] = crandom()*5 + 6;

		VectorAdd (move, vec, move);
	}
}

/*
=====================
CG_SmokePuff

Adds a smoke puff or blood trail localEntity.
=====================
*/
localEntity_t *CG_SmokePuff( const vec3_t p, const vec3_t vel, 
				   float radius,
				   float r, float g, float b, float a,
				   float duration,
				   int startTime,
				   int fadeInTime,
				   int leFlags,
				   qhandle_t hShader ) {
	static int	seed = 0x92;
	localEntity_t	*le;
	refEntity_t		*re;
//	int fadeInTime = startTime + duration / 2;

	le = CG_AllocLocalEntity();
	le->leFlags = leFlags;
	le->radius = radius;

	re = &le->refEntity;
	re->rotation = Q_random( &seed ) * 360;
	re->radius = radius;
	re->shaderTime = startTime / 1000.0f;

	le->leType = LE_MOVE_SCALE_FADE;
	le->startTime = startTime;
	le->fadeInTime = fadeInTime;
	le->endTime = startTime + duration;
	if ( fadeInTime > startTime ) {
		le->lifeRate = 1.0 / ( le->endTime - le->fadeInTime );
	}
	else {
		le->lifeRate = 1.0 / ( le->endTime - le->startTime );
	}
	le->color[0] = r;
	le->color[1] = g; 
	le->color[2] = b;
	le->color[3] = a;


	le->pos.trType = TR_LINEAR;
	le->pos.trTime = startTime;
	VectorCopy( vel, le->pos.trDelta );
	VectorCopy( p, le->pos.trBase );

	VectorCopy( p, re->origin );
	re->customShader = hShader;

	// rage pro can't alpha fade, so use a different shader
	if ( cgs.glconfig.hardwareType == GLHW_RAGEPRO ) {
		re->customShader = cgs.media.smokePuffRageProShader;
		re->shaderRGBA[0] = 0xff;
		re->shaderRGBA[1] = 0xff;
		re->shaderRGBA[2] = 0xff;
		re->shaderRGBA[3] = 0xff;
	} else {
		re->shaderRGBA[0] = le->color[0] * 0xff;
		re->shaderRGBA[1] = le->color[1] * 0xff;
		re->shaderRGBA[2] = le->color[2] * 0xff;
		re->shaderRGBA[3] = 0xff;
	}

	re->reType = RT_SPRITE;
	re->radius = le->radius;

	return le;
}

/*
==================
CG_SpawnEffect

Player teleporting in or out
==================
*/
void CG_SpawnEffect( vec3_t org ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	le->leFlags = 0;
	le->leType = LE_FADE_RGB;
	le->startTime = cg.time;
	le->endTime = cg.time + 500;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );

	le->color[0] = le->color[1] = le->color[2] = le->color[3] = 1.0;

	re = &le->refEntity;

	re->reType = RT_MODEL;
	re->shaderTime = cg.time / 1000.0f;

	re->customShader = cgs.media.teleportEffectShader;
	re->hModel = cgs.media.teleportEffectModel;
	AxisClear( re->axis );

	VectorCopy( org, re->origin );
	re->origin[2] -= 24;
}


/*
==================
CG_KamikazeEffect
==================
*/
void CG_KamikazeEffect( vec3_t org, int clientNum ) {
	localEntity_t	*le;
	refEntity_t		*re;

	if ( clientNum == cg.snap->ps.clientNum ) {
		cg.rocketCamTime = cg.time;
	}

	le = CG_AllocLocalEntity();
	le->leFlags = 0;
	le->leType = LE_KAMIKAZE;
	le->startTime = cg.time;
	le->endTime = cg.time + 3000;//2250;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );

	le->color[0] = le->color[1] = le->color[2] = le->color[3] = 1.0;

	VectorClear(le->angles.trBase);

	re = &le->refEntity;

	re->reType = RT_MODEL;
	re->shaderTime = cg.time / 1000.0f;

	re->hModel = cgs.media.kamikazeEffectModel;

	VectorCopy( org, re->origin );

}

/*
==================
CG_ScorePlum
==================
*/
void CG_ScorePlum( int client, vec3_t org, int score ) {
	localEntity_t	*le;
	refEntity_t		*re;
	vec3_t			angles;
	static vec3_t lastPos;

	// only visualize for the client that scored
	if (client != cg.predictedPlayerState.clientNum || cg_scorePlum.integer == 0) {
		return;
	}

	le = CG_AllocLocalEntity();
	le->leFlags = 0;
	le->leType = LE_SCOREPLUM;
	le->startTime = cg.time;
	le->endTime = cg.time + 4000;
	le->lifeRate = 1.0 / ( le->endTime - le->startTime );

	
	le->color[0] = le->color[1] = le->color[2] = le->color[3] = 1.0;
	le->radius = score;
	
	VectorCopy( org, le->pos.trBase );
	if (org[2] >= lastPos[2] - 20 && org[2] <= lastPos[2] + 20) {
		le->pos.trBase[2] -= 20;
	}

	//CG_Printf( "Plum origin %i %i %i -- %i\n", (int)org[0], (int)org[1], (int)org[2], (int)Distance(org, lastPos));
	VectorCopy(org, lastPos);


	re = &le->refEntity;

	re->reType = RT_SPRITE;
	re->radius = 16;

	VectorClear(angles);
	AnglesToAxis( angles, re->axis );
}


/*
====================
CG_MakeExplosion
====================
*/
localEntity_t *CG_MakeExplosion( vec3_t origin, vec3_t dir, 
								qhandle_t hModel, qhandle_t shader,
								int msec, qboolean isSprite ) {
	float			ang;
	localEntity_t	*ex;
	int				offset;
	vec3_t			tmpVec, newOrigin;

	if ( msec <= 0 ) {
		CG_Error( "CG_MakeExplosion: msec = %i", msec );
	}

	// skew the time a bit so they aren't all in sync
	offset = rand() & 63;

	ex = CG_AllocLocalEntity();
	if ( isSprite ) {
		ex->leType = LE_SPRITE_EXPLOSION;

		// randomly rotate sprite orientation
		ex->refEntity.rotation = rand() % 360;
		VectorScale( dir, 16, tmpVec );
		VectorAdd( tmpVec, origin, newOrigin );
	} else {
		ex->leType = LE_EXPLOSION;
		VectorCopy( origin, newOrigin );

		// set axis with random rotate
		if ( !dir ) {
			AxisClear( ex->refEntity.axis );
		} else {
			ang = rand() % 360;
			VectorCopy( dir, ex->refEntity.axis[0] );
			RotateAroundDirection( ex->refEntity.axis, ang );
		}
	}

	ex->startTime = cg.time - offset;
	ex->endTime = ex->startTime + msec;

	// bias the time so all shader effects start correctly
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;

	ex->refEntity.hModel = hModel;
	ex->refEntity.customShader = shader;

	// set origin
	VectorCopy( newOrigin, ex->refEntity.origin );
	VectorCopy( newOrigin, ex->refEntity.oldorigin );

	ex->color[0] = ex->color[1] = ex->color[2] = 1.0;

	return ex;
}


/*
=================
CG_Bleed

This is the spurt of blood when a character gets hit
=================
*/
void CG_Bleed( vec3_t origin, int entityNum ) {
	localEntity_t	*ex;

	if ( !cg_blood.integer ) {
		return;
	}

	ex = CG_AllocLocalEntity();
	ex->leType = LE_EXPLOSION;

	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 500;
	
	VectorCopy ( origin, ex->refEntity.origin);
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = rand() % 360;
	ex->refEntity.radius = 24;

	ex->refEntity.customShader = cgs.media.bloodExplosionShader;

	// don't show player's own blood in view
	if ( entityNum == cg.snap->ps.clientNum ) {
		ex->refEntity.renderfx |= RF_THIRD_PERSON;
	}
}


/*
=================
CG_Lightning_Discharge
=================
*/
void CG_Lightning_Discharge( vec3_t origin, int msec ) {
	localEntity_t	*le;

	if ( msec <= 0 ) {
		CG_Error( "CG_Lightning_Discharge: msec = %i", msec );
	}

	le = CG_SmokePuff( origin, vec3_origin, ( msec * 10 + 48 ) / 16, 1, 1, 1, 1, msec + 300, cg.time, 0, 0, trap_R_RegisterShader( "models/weaphits/electric.tga" ) );
	le->leType = LE_SCALE_FADE;
}

/*
=================
CG_BFG9000Flash
=================
*/
void CG_BFG9000Flash( vec3_t origin ) {
	localEntity_t	*ex;

	ex = CG_AllocLocalEntity();
	ex->leType = LE_EXPLOSION;
	VectorCopy( origin, ex->refEntity.origin );
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 700;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 0;
	ex->refEntity.customShader = cgs.media.bfg9000FlashShader;
	ex->refEntity.radius = 100;
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;
	ex->light = 250;
	ex->lightColor[0] = 0;
	ex->lightColor[1] = 1;
	ex->lightColor[2] = 0;
}

/*
=================
CG_BFG10kFlash
=================
*/
void CG_BFG10kFlash( vec3_t origin ) {
	localEntity_t	*ex;

	ex = CG_AllocLocalEntity();
	ex->leType = LE_EXPLOSION;
	VectorCopy( origin, ex->refEntity.origin );
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 700;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 0;
	ex->refEntity.customShader = cgs.media.bfg10kFlashShader;
	ex->refEntity.radius = 100;
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;
	ex->light = 250;
	ex->lightColor[0] = 0;
	ex->lightColor[1] = 1;
	ex->lightColor[2] = 0;
}

/*
=================
CG_PlasmaFlashSmall
=================
*/
void CG_PlasmaFlashSmall( vec3_t origin ) {
	localEntity_t	*ex;

	ex = CG_AllocLocalEntity();
	ex->leType = LE_EXPLOSION;
	VectorCopy( origin, ex->refEntity.origin );
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 600;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 0;
	ex->refEntity.customShader = cgs.media.bfgExplosionShader;
	ex->refEntity.radius = 20;
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;
	ex->light = 150;
	ex->lightColor[0] = 0;
	ex->lightColor[1] = 0.75f;
	ex->lightColor[2] = 0.1f;
}

/*
=================
CG_PlasmaFlashBig
=================
*/
void CG_PlasmaFlashBig( vec3_t origin ) {
	localEntity_t	*ex;

	ex = CG_AllocLocalEntity();
	ex->leType = LE_EXPLOSION;
	VectorCopy( origin, ex->refEntity.origin );
	ex->startTime = cg.time;
	ex->endTime = ex->startTime + 600;
	ex->refEntity.reType = RT_SPRITE;
	ex->refEntity.rotation = 0;
	ex->refEntity.customShader = cgs.media.bfgExplosionShader;
	ex->refEntity.radius = 32;
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;
	ex->light = 200;
	ex->lightColor[0] = 0;
	ex->lightColor[1] = 0.75f;
	ex->lightColor[2] = 0.1f;
}

/*
==================
CG_LaunchGib
==================
*/
void CG_LaunchGib( vec3_t origin, vec3_t velocity, qhandle_t hModel ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FRAGMENT;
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

	le->leBounceSoundType = LEBS_BLOOD;
	le->leMarkType = LEMT_BLOOD;
}

/*
===================
CG_GibPlayerVelocity
===================
*/
#define	GIB_VELOCITY	250
#define	GIB_JUMP		250
void CG_GibPlayerVelocity( centity_t *cent, vec3_t dir ) {
	vec3_t	velocity, origin, playerOrigin;

	if ( !cg_blood.integer ) {
		return;
	}

	CG_Printf( "Launching Gib [%f][%f][%f]\n", dir[0], dir[1], dir[2] );
	VectorCopy( cent->lerpOrigin, playerOrigin );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	if ( rand() & 1 ) {
		CG_LaunchGib( origin, velocity, cgs.media.gibSkull );
	} else {
		CG_LaunchGib( origin, velocity, cgs.media.gibBrain );
	}

	// allow gibs to be turned off for speed
	if ( !cg_gibs.integer ) {
		return;
	}

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibAbdomen );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibArm );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibChest );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibFist );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibFoot );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibForearm );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibIntestine );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibLeg );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom() * dir[0];
	velocity[1] = crandom() * dir[1];
	velocity[2] = GIB_JUMP + crandom() * dir[2];
	CG_LaunchGib( origin, velocity, cgs.media.gibLeg );
}

/*
===================
CG_GibPlayer

Generated a bunch of gibs launching out from the bodies location
===================
*/
void CG_GibPlayer( vec3_t playerOrigin ) {
	vec3_t	origin, velocity;

	if ( !cg_blood.integer ) {
		return;
	}

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	if ( rand() & 1 ) {
		CG_LaunchGib( origin, velocity, cgs.media.gibSkull );
	} else {
		CG_LaunchGib( origin, velocity, cgs.media.gibBrain );
	}

	// allow gibs to be turned off for speed
	if ( !cg_gibs.integer ) {
		return;
	}

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibAbdomen );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibArm );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibChest );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibFist );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibFoot );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibForearm );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibIntestine );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibLeg );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*GIB_VELOCITY;
	velocity[1] = crandom()*GIB_VELOCITY;
	velocity[2] = GIB_JUMP + crandom()*GIB_VELOCITY;
	CG_LaunchGib( origin, velocity, cgs.media.gibLeg );
}

/*
==================
CG_LaunchExplode
==================
*/
void CG_LaunchExplode( vec3_t origin, vec3_t velocity, qhandle_t hModel ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FRAGMENT;
	le->startTime = cg.time;
	le->endTime = le->startTime + 10000 + random() * 6000;

	VectorCopy( origin, re->origin );
	AxisCopy( axisDefault, re->axis );
	re->hModel = hModel;

	le->pos.trType = TR_GRAVITY;
	VectorCopy( origin, le->pos.trBase );
	VectorCopy( velocity, le->pos.trDelta );
	le->pos.trTime = cg.time;

	le->bounceFactor = 0.1f;

	le->leBounceSoundType = LEBS_BRASS;
	le->leMarkType = LEMT_NONE;
}

#define	EXP_VELOCITY	100
#define	EXP_JUMP		150
/*
===================
CG_BigExplode
===================
*/
void CG_BigExplode( vec3_t playerOrigin ) {
	vec3_t	origin, velocity;

	if ( !cg_blood.integer ) {
		return;
	}

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*EXP_VELOCITY;
	velocity[1] = crandom()*EXP_VELOCITY;
	velocity[2] = EXP_JUMP + crandom()*EXP_VELOCITY;
	CG_LaunchExplode( origin, velocity, cgs.media.smoke2 );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*EXP_VELOCITY;
	velocity[1] = crandom()*EXP_VELOCITY;
	velocity[2] = EXP_JUMP + crandom()*EXP_VELOCITY;
	CG_LaunchExplode( origin, velocity, cgs.media.smoke2 );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*EXP_VELOCITY*1.5;
	velocity[1] = crandom()*EXP_VELOCITY*1.5;
	velocity[2] = EXP_JUMP + crandom()*EXP_VELOCITY;
	CG_LaunchExplode( origin, velocity, cgs.media.smoke2 );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*EXP_VELOCITY*2.0;
	velocity[1] = crandom()*EXP_VELOCITY*2.0;
	velocity[2] = EXP_JUMP + crandom()*EXP_VELOCITY;
	CG_LaunchExplode( origin, velocity, cgs.media.smoke2 );

	VectorCopy( playerOrigin, origin );
	velocity[0] = crandom()*EXP_VELOCITY*2.5;
	velocity[1] = crandom()*EXP_VELOCITY*2.5;
	velocity[2] = EXP_JUMP + crandom()*EXP_VELOCITY;
	CG_LaunchExplode( origin, velocity, cgs.media.smoke2 );
}

/*
====================
CG_MakeDoomExplosion
====================
*/
localEntity_t *CG_MakeDoomExplosion( vec3_t origin, vec3_t dir, 
								qhandle_t hModel, qhandle_t shader,
								int msec, qboolean isSprite, qboolean isDoomSprite ) {
	float			ang;
	localEntity_t	*ex;
	int				offset;
	vec3_t			tmpVec, newOrigin;

	if ( msec <= 0 ) {
		CG_Error( "CG_MakeDoomExplosion: msec = %i", msec );
	}

	// skew the time a bit so they aren't all in sync
	offset = rand() & 63;

	ex = CG_AllocLocalEntity();
	if ( isSprite ) {
		ex->leType = LE_SPRITE_EXPLOSION;

		ex->refEntity.rotation = 0;
		VectorScale( dir, 16, tmpVec );
		VectorAdd( tmpVec, origin, newOrigin );
	} else if ( isDoomSprite ) {
		ex->leType = LE_DOOM_SPRITE_EXPLOSION;

		ex->refEntity.rotation = 0;
		VectorScale( dir, 16, tmpVec );
		VectorAdd( tmpVec, origin, newOrigin );
	} else {
		ex->leType = LE_EXPLOSION;
		VectorCopy( origin, newOrigin );

		// set axis with random rotate
		if ( !dir ) {
			AxisClear( ex->refEntity.axis );
		} else {
			ang = 0;
			VectorCopy( dir, ex->refEntity.axis[0] );
			RotateAroundDirection( ex->refEntity.axis, ang );
		}
	}

	ex->startTime = cg.time - offset;
	ex->endTime = ex->startTime + msec;

	// bias the time so all shader effects start correctly
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;

	ex->refEntity.hModel = hModel;
	ex->refEntity.customShader = shader;

	// set origin
	VectorCopy( newOrigin, ex->refEntity.origin );
	VectorCopy( newOrigin, ex->refEntity.oldorigin );

	ex->color[0] = ex->color[1] = ex->color[2] = 1.0;

	return ex;
}

/*
====================
CG_MakeStroggExplosion
====================
*/
localEntity_t *CG_MakeStroggExplosion( vec3_t origin, vec3_t dir, 
								qhandle_t hModel, qhandle_t shader,
								int msec, qboolean isSprite, qboolean isDoomSprite ) {
	float			ang;
	localEntity_t	*ex;
	int				offset;
	vec3_t			tmpVec, newOrigin;

	if ( msec <= 0 ) {
		CG_Error( "CG_MakeStroggExplosion: msec = %i", msec );
	}

	// skew the time a bit so they aren't all in sync
	offset = rand() & 63;

	ex = CG_AllocLocalEntity();
	if ( isSprite ) {
		ex->leType = LE_SPRITE_EXPLOSION;

		ex->refEntity.rotation = 0;
		VectorScale( dir, 16, tmpVec );
		VectorAdd( tmpVec, origin, newOrigin );
	} else if ( isDoomSprite ) {
		ex->leType = LE_DOOM_SPRITE_EXPLOSION;

		ex->refEntity.rotation = 0;
		VectorScale( dir, 16, tmpVec );
		VectorAdd( tmpVec, origin, newOrigin );
	} else {
		ex->leType = LE_EXPLOSION;
		VectorCopy( origin, newOrigin );

		// set axis with random rotate
		if ( !dir ) {
			AxisClear( ex->refEntity.axis );
		} else {
			ang = 0;
			VectorCopy( dir, ex->refEntity.axis[0] );
			RotateAroundDirection( ex->refEntity.axis, ang );
		}
	}

	ex->startTime = cg.time - offset;
	ex->endTime = ex->startTime + msec;

	// bias the time so all shader effects start correctly
	ex->refEntity.shaderTime = ex->startTime / 1000.0f;

	ex->refEntity.hModel = hModel;
	ex->refEntity.customShader = shader;

	// set origin
	VectorCopy( newOrigin, ex->refEntity.origin );
	VectorCopy( newOrigin, ex->refEntity.oldorigin );

	ex->color[0] = ex->color[1] = ex->color[2] = 1.0;

	return ex;
}

/*
==================
CG_LaunchGlass
==================
*/
static void CG_LaunchGlass( vec3_t origin, vec3_t velocity, qhandle_t hModel ) {
	localEntity_t	*le;
	refEntity_t		*re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType = LE_FRAGMENT;
	le->startTime = cg.time;
	le->endTime = le->startTime + 30000 + random() * 3000;

	VectorCopy( origin, re->origin );
	AxisCopy( axisDefault, re->axis );
	re->hModel = hModel;

	le->pos.trType = TR_GRAVITY;
	VectorCopy( origin, le->pos.trBase );
	VectorCopy( velocity, le->pos.trDelta );
	le->pos.trTime = cg.time;

	le->bounceFactor = 0.3f;
	le->leFlags = LEF_TUMBLE;

	le->leBounceSoundType = LEBS_BRASS;
	le->leMarkType = LEMT_NONE;
}

/*
==================
CG_BreakGlass
==================
*/
void CG_BreakGlass( vec3_t playerOrigin ) {
	vec3_t	velocity, origin;
	int		shards = 50;
	int		types[3] = { 1, 2, 3 };
	int		numTypes = sizeof( types ) / sizeof( types[0] );
	int		type;

	while ( shards-- ) {
		type = types[rand() % numTypes];
		VectorCopy( playerOrigin, origin );
		velocity[0] = crandom() * 175;
		velocity[1] = crandom() * 175;
		velocity[2] = 125 + crandom() * 175;

		switch ( type ) {
		case 1:
			CG_LaunchGlass( origin, velocity, cgs.media.gibGlass1 );
			break;
		case 2:
			CG_LaunchGlass( origin, velocity, cgs.media.gibGlass2 );
			break;
		case 3:
			CG_LaunchGlass( origin, velocity, cgs.media.gibGlass3 );
			break;
		}
	}
}
