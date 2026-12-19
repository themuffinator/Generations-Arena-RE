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
// cg_ents.c -- present snapshot entities, happens every single frame

#include "cg_local.h"


/*
======================
CG_PositionEntityOnTag

Modifies the entities position and axis by the given
tag location
======================
*/
void CG_PositionEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							qhandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	
	// lerp the tag
	trap_R_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// had to cast away the const to avoid compiler problems...
	MatrixMultiply( lerped.axis, ((refEntity_t *)parent)->axis, entity->axis );
	entity->backlerp = parent->backlerp;
}


/*
======================
CG_PositionRotatedEntityOnTag

Modifies the entities position and axis by the given
tag location
======================
*/
void CG_PositionRotatedEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							qhandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	vec3_t			tempAxis[3];

//AxisClear( entity->axis );
	// lerp the tag
	trap_R_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// had to cast away the const to avoid compiler problems...
	MatrixMultiply( entity->axis, lerped.axis, tempAxis );
	MatrixMultiply( tempAxis, ((refEntity_t *)parent)->axis, entity->axis );
}


/*
======================
CG_Invisible
======================
*/
void CG_Invisible( centity_t *cent ) {
	burstFire_t		*bf = &cg_burstFire[cent->currentState.clientNum];
	clientInfo_t	*ci = &cgs.clientinfo[cent->currentState.clientNum];

	if ( !( cent->currentState.eFlags & EF_DEAD ) || cent->currentState.number != cent->currentState.clientNum ) {
		return;
	}

	cent->genField732 = 0;
	cent->genField756 = 0;
	bf->muzzleFlash = 0;
	bf->fireCount = 0;
	bf->nextFireTime = 0;
	bf->fireDelay = 0;

	if ( cent->currentState.eType == ET_INVISIBLE ) {
		if ( ( cg.predictedPlayerState.pm_type == PM_DEAD || cg.snap->ps.pm_type == PM_DEAD ) && !cg_draw2D.integer ) {
			if ( ( !( cg.snap->ps.eFlags & EF_KAMIKAZE ) || cg.snap->ps.stats[STAT_HEALTH] > 0 ) && cg.deferredPlayerLoadingTime < cg.time ) {
				CG_LoadDeferredPlayers();
			}
		}
	}
}


/*
======================
CG_LerpOrigin
======================
*/
void CG_LerpOrigin( vec3_t current, vec3_t next, vec3_t out ) {
	float	f;
	vec3_t	unused1, unused2;

	f = cg.frameInterpolation;
	out[0] = current[0] + f * ( next[0] - current[0] );
	out[1] = current[1] + f * ( next[1] - current[1] );
	out[2] = current[2] + f * ( next[2] - current[2] );
}


/*
======================
CG_AnimateDoomItem
======================
*/
static void CG_AnimateDoomItem( centity_t *cent, refEntity_t *ent, gitem_t *item ) {
	if ( !cent->itemFrameLerp ) {
		cent->itemFrameLerp = 100;
	}

	if ( cg.time >= cent->itemFrameTime ) {
		cent->itemOldFrame = cent->itemFrame;
		cent->itemFrame++;
		if ( item->giType == IT_POWERUP && ( item->giTag == PW_INVIS || item->giTag == PW_REGEN ) ) {
			if ( cent->itemFrame > 9 ) {
				cent->itemFrame = 0;
			}
		} else if ( item->giType == IT_POWERUP && ( item->giTag == PW_BATTLESUIT || item->giTag == PW_FLIGHT ) ) {
			if ( cent->itemFrame > 12 ) {
				cent->itemFrame = 0;
			}
		} else if ( item->giType == IT_POWERUP && item->giTag == PW_HASTE ) {
			if ( cent->itemFrame > 13 ) {
				cent->itemFrame = 0;
			}
		} else {
			if ( cent->itemFrame > 14 ) {
				cent->itemFrame = 0;
			}
		}
		cent->itemOldFrameTime = cent->itemFrameTime;
		cent->itemFrameTime = cg.time + cent->itemFrameLerp;
	}

	if ( cent->itemOldFrameTime > cg.time ) {
		cent->itemOldFrameTime = cg.time;
	}

	ent->backlerp = 1.0f - (float)( cg.time - cent->itemOldFrameTime ) / (float)( cent->itemFrameTime - cent->itemOldFrameTime );
	ent->frame = cent->itemFrame;
	ent->oldframe = cent->itemOldFrame;
}


/*
======================
CG_GetPlasmaColor
======================
*/
int CG_GetPlasmaColor( int clientNum ) {
	const char		*configstring;
	const char		*v;
	clientInfo_t	*ci;

	ci = &cgs.clientinfo[clientNum];
	configstring = CG_ConfigString( clientNum + CS_PLAYERS );
	v = Info_ValueForKey( configstring, "c2" );
	return atoi( v );
}


/*
==========================================================================

FUNCTIONS CALLED EACH FRAME

==========================================================================
*/

/*
======================
CG_SetEntitySoundPosition

Also called by event processing code
======================
*/
void CG_SetEntitySoundPosition( centity_t *cent ) {
	if ( cent->currentState.solid == SOLID_BMODEL ) {
		vec3_t	origin;
		float	*v;

		v = cgs.inlineModelMidpoints[ cent->currentState.modelindex ];
		VectorAdd( cent->lerpOrigin, v, origin );
		trap_S_UpdateEntityPosition( cent->currentState.number, origin );
	} else {
		trap_S_UpdateEntityPosition( cent->currentState.number, cent->lerpOrigin );
	}
}

/*
==================
CG_EntityEffects

Add continuous entity effects, like local entity emission and lighting
==================
*/
static void CG_EntityEffects( centity_t *cent ) {

	// update sound origins
	CG_SetEntitySoundPosition( cent );

	// add loop sound
	if ( cent->currentState.loopSound ) {
		if (cent->currentState.eType != ET_SPEAKER) {
			trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, 
				cgs.gameSounds[ cent->currentState.loopSound ] );
		} else {
			trap_S_AddRealLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, 
				cgs.gameSounds[ cent->currentState.loopSound ] );
		}
	}


	// constant light glow
	if ( cent->currentState.constantLight ) {
		int		cl;
		int		i, r, g, b;

		cl = cent->currentState.constantLight;
		r = cl & 255;
		g = ( cl >> 8 ) & 255;
		b = ( cl >> 16 ) & 255;
		i = ( ( cl >> 24 ) & 255 ) * 4;
		CG_AddDLight( cent->lerpOrigin, i, r, g, b );
	}

}


/*
==================
CG_General
==================
*/
static void CG_General( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;

	s1 = &cent->currentState;

	// if set to invisible, skip
	if (!s1->modelindex) {
		return;
	}

	memset (&ent, 0, sizeof(ent));

	// set frame

	ent.frame = s1->frame;
	ent.oldframe = ent.frame;
	ent.backlerp = 0;

	VectorCopy( cent->lerpOrigin, ent.origin);
	VectorCopy( cent->lerpOrigin, ent.oldorigin);

	ent.hModel = cgs.gameModels[s1->modelindex];

	// player model
	if (s1->number == cg.snap->ps.clientNum) {
		ent.renderfx |= RF_THIRD_PERSON;	// only draw from mirrors
	}

	// convert angles to axis
	AnglesToAxis( cent->lerpAngles, ent.axis );

	// add to refresh list
	trap_R_AddRefEntityToScene (&ent);
}

/*
==================
CG_Speaker

Speaker entities can automatically play sounds
==================
*/
static void CG_Speaker( centity_t *cent ) {
	if ( ! cent->currentState.clientNum ) {	// FIXME: use something other than clientNum...
		return;		// not auto triggering
	}

	if ( cg.time < cent->miscTime ) {
		return;
	}

	trap_S_StartSound (NULL, cent->currentState.number, CHAN_ITEM, cgs.gameSounds[cent->currentState.eventParm] );

	//	ent->s.frame = ent->wait * 10;
	//	ent->s.clientNum = ent->random * 10;
	cent->miscTime = cg.time + cent->currentState.frame * 100 + cent->currentState.clientNum * 100 * crandom();
}

/*
==================
CG_Item
==================
*/
static void CG_Item( centity_t *cent ) {
	refEntity_t		ent;
	gitem_t			*item;
	weaponInfo_t	*wi;
	entityState_t	*es;
	float			frac;
	int				msec;
	float			scale;
	centity_t		*pcent = &cg.predictedPlayerEntity;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];

	es = &cent->currentState;
	if ( es->modelindex >= bg_numItems ) {
		CG_Error( "Bad item index %i on entity", es->modelindex );
	}

	// if set to invisible, skip
	if ( !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
		return;
	}

	if ( cent->currentState.groundEntityNum > 0 && cg_entities[cent->currentState.groundEntityNum].currentState.eType != ET_MOVER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		CG_LerpOrigin( cent->lerpOrigin, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	item = &bg_itemlist[ es->modelindex ];
	if ( cg_simpleItems.integer && item->giType != IT_TEAM ) {
		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		VectorCopy( cent->lerpOrigin, ent.origin );
		ent.radius = 14;
		if ( item->giTag == WP_BOOMSTICK ) {
			ent.customShader = cg_items[10].icon;
		} else {
			ent.customShader = cg_items[es->modelindex].icon;
		}
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene(&ent);
		return;
	}

	// items bob up and down continuously
	scale = 0.005 + cent->currentState.number * 0.00001;
	cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;

	memset (&ent, 0, sizeof(ent));

	// autorotate at one of two speeds
	if ( item->giType == IT_HEALTH ) {
		VectorCopy( cg.autoAnglesFast, cent->lerpAngles );
		AxisCopy( cg.autoAxisFast, ent.axis );
	} else {
		VectorCopy( cg.autoAngles, cent->lerpAngles );
		AxisCopy( cg.autoAxis, ent.axis );
	}

	wi = NULL;
	// the weapons have their origin where they attatch to player
	// models, so we need to offset them or they will rotate
	// eccentricly
	if ( item->giType == IT_WEAPON ) {
		wi = &cg_weapons[item->giTag];
		if ( item->giTag == WP_BOOMSTICK ) {
			wi = &cg_weapons[WP_MACHINEGUN];
		}
		if ( item->giTag == WP_RAILGUN ) {
			if ( cgs.gametype >= GT_TEAM ) {
				switch ( ci->team ) {
				case TEAM_BLUE:
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 255;
					break;
				default:
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 0;
					break;
				}
			} else {
				ent.shaderRGBA[0] = ci->color2[0] * 255;
				ent.shaderRGBA[1] = ci->color2[1] * 255;
				ent.shaderRGBA[2] = ci->color2[2] * 255;
			}
		}
		cent->lerpOrigin[0] -= 
			wi->weaponMidpoint[0] * ent.axis[0][0] +
			wi->weaponMidpoint[1] * ent.axis[1][0] +
			wi->weaponMidpoint[2] * ent.axis[2][0];
		cent->lerpOrigin[1] -= 
			wi->weaponMidpoint[0] * ent.axis[0][1] +
			wi->weaponMidpoint[1] * ent.axis[1][1] +
			wi->weaponMidpoint[2] * ent.axis[2][1];
		cent->lerpOrigin[2] -= 
			wi->weaponMidpoint[0] * ent.axis[0][2] +
			wi->weaponMidpoint[1] * ent.axis[1][2] +
			wi->weaponMidpoint[2] * ent.axis[2][2];

		cent->lerpOrigin[2] += 8;	// an extra height boost
	}

	if ( item->giType == IT_WEAPON && item->giTag == WP_BOOMSTICK ) {
		ent.hModel = cg_items[10].models[0];
	} else {
		ent.hModel = cg_items[es->modelindex].models[0];
	}

	VectorCopy( cent->lerpOrigin, ent.origin);
	VectorCopy( cent->lerpOrigin, ent.oldorigin);

	ent.nonNormalizedAxes = qfalse;

	// if just respawned, slowly scale up
	msec = cg.time - cent->miscTime;
	if ( msec >= 0 && msec < ITEM_SCALEUP_TIME ) {
		frac = (float)msec / ITEM_SCALEUP_TIME;
		VectorScale( ent.axis[0], frac, ent.axis[0] );
		VectorScale( ent.axis[1], frac, ent.axis[1] );
		VectorScale( ent.axis[2], frac, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	} else {
		frac = 1.0;
	}

	// items without glow textures need to keep a minimum light value
	// so they are always visible
	if ( ( item->giType == IT_WEAPON ) ||
		 ( item->giType == IT_ARMOR ) ) {
		ent.renderfx |= RF_MINLIGHT;
	}

	// increase the size of the weapons when they are presented as items
	if ( item->giType == IT_WEAPON ) {
		VectorScale( ent.axis[0], 1.5, ent.axis[0] );
		VectorScale( ent.axis[1], 1.5, ent.axis[1] );
		VectorScale( ent.axis[2], 1.5, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	}

	// add to refresh list
	trap_R_AddRefEntityToScene(&ent);

	if ( item->giType == IT_WEAPON && wi->barrelModel ) {
		refEntity_t	barrel;
		vec3_t		barrelAngles;

		memset( &barrel, 0, sizeof( barrel ) );

		barrel.hModel = wi->barrelModel;

		VectorCopy( ent.lightingOrigin, barrel.lightingOrigin );
		barrel.shadowPlane = ent.shadowPlane;
		barrel.renderfx = ent.renderfx;

		barrelAngles[YAW] = 0;
		barrelAngles[PITCH] = 0;
		barrelAngles[ROLL] = 0;
		AnglesToAxis( barrelAngles, barrel.axis );

		CG_PositionRotatedEntityOnTag( &barrel, &ent, wi->weaponModel, "tag_barrel" );

		trap_R_AddRefEntityToScene( &barrel );
	}

	// accompanying rings / spheres for powerups
	if ( !cg_simpleItems.integer ) 
	{
		vec3_t spinAngles;

		VectorClear( spinAngles );

		if ( item->giType == IT_HEALTH || item->giType == IT_POWERUP )
		{
			if ( ( ent.hModel = cg_items[es->modelindex].models[1] ) != 0 )
			{
				if ( item->giType == IT_POWERUP )
				{
					ent.origin[2] += 12;
					spinAngles[1] = ( cg.time & 1023 ) * 360 / -1024.0f;
				}
				AnglesToAxis( spinAngles, ent.axis );
				
				// scale up if respawning
				if ( frac != 1.0 ) {
					VectorScale( ent.axis[0], frac, ent.axis[0] );
					VectorScale( ent.axis[1], frac, ent.axis[1] );
					VectorScale( ent.axis[2], frac, ent.axis[2] );
					ent.nonNormalizedAxes = qtrue;
				}
				trap_R_AddRefEntityToScene( &ent );
			}
		}
	}
}

/*
==================
CG_ItemEarth
==================
*/
static void CG_ItemEarth( centity_t *cent ) {
	refEntity_t		ent;
	gitem_t			*item;
	entityState_t	*es;
	float			frac;
	weaponInfo_t	*wi;
	int				msec;
	weaponInfo_t	*wi2;
	qboolean		customModel;
	centity_t		*pcent = &cg.predictedPlayerEntity;
	itemInfo_t		*itemInfo;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];
	float			scale;
	qhandle_t		icon;

	customModel = qfalse;
	es = &cent->currentState;
	if ( es->modelindex >= bg_numItems ) {
		CG_Error( "Bad item index %i on entity", es->modelindex );
	}

	if ( !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
		return;
	}

	if ( cent->currentState.groundEntityNum > 0 && cg_entities[cent->currentState.groundEntityNum].currentState.eType != ET_MOVER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		CG_LerpOrigin( cent->lerpOrigin, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	item = &bg_itemlist[ es->modelindex ];
	itemInfo = NULL;
	itemInfo = &cg_items[ es->modelindex ];

	if ( cg_simpleItems.integer && item->giType != IT_TEAM ) {
		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		VectorCopy( cent->lerpOrigin, ent.origin );
		ent.radius = 14;

		if ( item->giType == IT_WEAPON ) {
			switch ( item->giTag ) {
			case WP_GAUNTLET:
				icon = cgs.media.earthIconWKnife;
				break;
			case WP_MACHINEGUN:
			case WP_BOOMSTICK:
				icon = cgs.media.earthIconWMp40;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.earthIconWGatling;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.earthIconWMortar;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.earthIconWMortar;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.earthIconWGatling;
				break;
			case WP_RAILGUN:
				icon = cgs.media.earthIconWSniper;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.earthIconWNapalm;
				break;
			case WP_BFG:
				icon = cgs.media.earthIconWDualGatling;
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				break;
			case WP_PISTOL:
				icon = cgs.media.earthIconWLuger;
				break;
			case WP_HANDGRENADES:
				icon = cgs.media.earthIconWHandGrenade;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else if ( item->giType == IT_AMMO ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				icon = cgs.media.earthIconAMp40;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.earthIconAGatling;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.earthIconAHandGrenade;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.earthIconAMortar;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.earthIconAGatling;
				break;
			case WP_RAILGUN:
				icon = cgs.media.earthIconASniper;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.earthIconANapalm;
				break;
			case WP_BFG:
				icon = cgs.media.earthIconADualGatling;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else {
			ent.customShader = cg_items[es->modelindex].icon;
		}
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	memset( &ent, 0, sizeof( ent ) );

	wi2 = NULL;
	wi = NULL;
	if ( item->giType == IT_WEAPON ) {
		wi = &cg_weapons[item->giTag];
		if ( item->giTag == WP_BOOMSTICK ) {
			wi = &cg_weapons[WP_MACHINEGUN];
		}
		ent.hModel = wi->weaponModelEarth;
		if ( item->giTag == WP_SHOTGUN || item->giTag == WP_BFG || item->giTag == WP_LIGHTNING ) {
			if ( cgs.gametype >= GT_TEAM ) {
				switch ( ci->team ) {
				case TEAM_BLUE:
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 255;
					break;
				default:
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 0;
					break;
				}
			} else {
				int c = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
				if ( !c ) {
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 0;
				} else {
					ent.shaderRGBA[0] = ci->color2[0] * 255;
					ent.shaderRGBA[1] = ci->color2[1] * 255;
					ent.shaderRGBA[2] = ci->color2[2] * 255;
				}
			}
		}

		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[0] -=
				wi->weaponMidpointEarth[0] * ent.axis[0][0] +
				wi->weaponMidpointEarth[1] * ent.axis[1][0] +
				wi->weaponMidpointEarth[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi->weaponMidpointEarth[0] * ent.axis[0][1] +
				wi->weaponMidpointEarth[1] * ent.axis[1][1] +
				wi->weaponMidpointEarth[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi->weaponMidpointEarth[0] * ent.axis[0][2] +
				wi->weaponMidpointEarth[1] * ent.axis[1][2] +
				wi->weaponMidpointEarth[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
		}
		if ( !ent.hModel ) {
			wi2 = &cg_weapons[item->giTag];
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			cent->lerpOrigin[0] -=
				wi2->weaponMidpoint[0] * ent.axis[0][0] +
				wi2->weaponMidpoint[1] * ent.axis[1][0] +
				wi2->weaponMidpoint[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi2->weaponMidpoint[0] * ent.axis[0][1] +
				wi2->weaponMidpoint[1] * ent.axis[1][1] +
				wi2->weaponMidpoint[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi2->weaponMidpoint[0] * ent.axis[0][2] +
				wi2->weaponMidpoint[1] * ent.axis[1][2] +
				wi2->weaponMidpoint[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_AMMO ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->ammoModelClass[0];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorClear( cent->lerpAngles );
			AnglesToAxis( cent->lerpAngles, ent.axis );
			cent->lerpOrigin[2] -= 15;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_ARMOR && Q_stricmp( item->classname, "item_armor_shard" ) ) {
		ent.hModel = cg_items[es->modelindex].models[2];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[2] += 6;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else {
		ent.hModel = cg_items[es->modelindex].models[2];
		if ( ent.hModel ) {
			customModel = qtrue;
			if ( item->giType == IT_POWERUP || !Q_stricmp( item->classname, "item_health_mega" ) ) {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
			} else {
				VectorClear( cent->lerpAngles );
				AnglesToAxis( cent->lerpAngles, ent.axis );
			}
			if ( item->giType == IT_POWERUP ) {
				cent->lerpOrigin[2] += 12;
			} else {
				cent->lerpOrigin[2] -= 15;
			}
		}
		if ( !ent.hModel ) {
			if ( !Q_stricmp( item->classname, "item_quad" ) ) {
				VectorCopy( cg.autoAngles, cent->lerpAngles );
				AxisCopy( cg.autoAxis, ent.axis );
			} else {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
			}
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	}

	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.nonNormalizedAxes = qfalse;

	msec = cg.time - cent->miscTime;
	if ( msec >= 0 && msec < ITEM_SCALEUP_TIME ) {
		frac = (float)msec / ITEM_SCALEUP_TIME;
		VectorScale( ent.axis[0], frac, ent.axis[0] );
		VectorScale( ent.axis[1], frac, ent.axis[1] );
		VectorScale( ent.axis[2], frac, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	} else {
		frac = 1.0;
	}

	ent.renderfx |= RF_MINLIGHT;

	if ( item->giType == IT_WEAPON ) {
		VectorScale( ent.axis[0], 1.5, ent.axis[0] );
		VectorScale( ent.axis[1], 1.5, ent.axis[1] );
		VectorScale( ent.axis[2], 1.5, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	}

	trap_R_AddRefEntityToScene( &ent );

	if ( customModel && item->giType == IT_POWERUP ) {
		switch ( item->giTag ) {
		case PW_BATTLESUIT:
			ent.customShader = cgs.media.earthInvulnShellShader;
			break;
		case PW_HASTE:
			ent.customShader = cgs.media.earthHasteShellShader;
			break;
		case PW_INVIS:
			ent.customShader = cgs.media.earthInvisShellShader;
			break;
		case PW_REGEN:
			ent.customShader = cgs.media.earthRegenShellShader;
			break;
		case PW_FLIGHT:
			ent.customShader = cgs.media.earthFlightShellShader;
			break;
		}
		trap_R_AddRefEntityToScene( &ent );
	}

	if ( !cg_simpleItems.integer ) {
		vec3_t spinAngles;

		VectorClear( spinAngles );

		if ( item->giType == IT_HEALTH || item->giType == IT_POWERUP ) {
			if ( customModel == qtrue ) {
				return;
			}
			if ( ( ent.hModel = cg_items[es->modelindex].models[1] ) != 0 ) {
				if ( item->giType == IT_POWERUP ) {
					ent.origin[2] += 12;
					spinAngles[1] = ( cg.time & 1023 ) * 360 / -1024.0f;
				}
				AnglesToAxis( spinAngles, ent.axis );
				if ( frac != 1.0 ) {
					VectorScale( ent.axis[0], frac, ent.axis[0] );
					VectorScale( ent.axis[1], frac, ent.axis[1] );
					VectorScale( ent.axis[2], frac, ent.axis[2] );
					ent.nonNormalizedAxes = qtrue;
				}
				trap_R_AddRefEntityToScene( &ent );
			}
		}
	}
}

/*
==================
CG_ItemDoom
==================
*/
static void CG_ItemDoom( centity_t *cent ) {
	refEntity_t		ent;
	gitem_t			*item;
	entityState_t	*es;
	float			frac;
	weaponInfo_t	*wi;
	int				msec;
	weaponInfo_t	*wi2;
	qboolean		isAnimated;
	centity_t		*pcent = &cg.predictedPlayerEntity;
	itemInfo_t		*itemInfo;
	qboolean		customModel;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];
	float			scale;
	qhandle_t		icon;
	int				plasmaColor;

	customModel = qfalse;
	isAnimated = qfalse;
	es = &cent->currentState;
	if ( es->modelindex >= bg_numItems ) {
		CG_Error( "Bad item index %i on entity", es->modelindex );
	}

	if ( !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
		return;
	}

	if ( cent->currentState.groundEntityNum > 0 && cg_entities[cent->currentState.groundEntityNum].currentState.eType != ET_MOVER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		CG_LerpOrigin( cent->lerpOrigin, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	item = &bg_itemlist[ es->modelindex ];
	itemInfo = NULL;
	itemInfo = &cg_items[ es->modelindex ];

	if ( cg_simpleItems.integer && item->giType != IT_TEAM ) {
		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		VectorCopy( cent->lerpOrigin, ent.origin );
		ent.radius = 14;

		if ( item->giType == IT_WEAPON ) {
			switch ( item->giTag ) {
			case WP_GAUNTLET:
				icon = cgs.media.doomIconWFist;
				break;
			case WP_MACHINEGUN:
				icon = cgs.media.doomIconWChainsaw;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.doomIconWDoubleShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.doomIconWRocketLauncher;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.doomIconWRocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.doomIconWHeavyChaingun;
				break;
			case WP_RAILGUN:
				icon = cgs.media.doomIconWHeavyChaingun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.doomIconWPlasmaRifle;
				break;
			case WP_BFG:
				icon = cgs.media.doomIconWBfg9k;
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.doomIconWSingleShotgun;
				break;
			case WP_PISTOL:
				icon = cgs.media.doomIconWPistol;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else if ( item->giType == IT_AMMO ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				icon = cgs.media.doomIconAPistol;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.doomIconADoubleShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.doomIconARocketLauncher;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.doomIconARocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.doomIconAHeavyChaingun;
				break;
			case WP_RAILGUN:
				icon = cgs.media.doomIconAHeavyChaingun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.doomIconAPlasmaRifle;
				break;
			case WP_BFG:
				icon = cgs.media.doomIconABfg9k;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else {
			ent.customShader = cg_items[es->modelindex].icon;
		}
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	memset( &ent, 0, sizeof( ent ) );

	wi2 = NULL;
	wi = NULL;
	if ( item->giType == IT_WEAPON ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->weaponModelDoom;
		if ( item->giTag == WP_PLASMAGUN ) {
			if ( cgs.gametype >= GT_TEAM ) {
				switch ( ci->team ) {
				default:
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 255;
					break;
				case TEAM_RED:
					ent.shaderRGBA[0] = 255;
					ent.shaderRGBA[1] = 0;
					ent.shaderRGBA[2] = 0;
					break;
				}
			} else {
				clientInfo_t *pci;
				if ( cg_customPlasma.value >= 1 ) {
					pci = &cgs.clientinfo[cg.predictedPlayerState.clientNum];
					plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
				} else {
					plasmaColor = 0;
				}
				switch ( plasmaColor ) {
				case 0:
				default:
					ent.shaderRGBA[0] = 0;
					ent.shaderRGBA[1] = 255;
					ent.shaderRGBA[2] = 255;
					break;
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					ent.shaderRGBA[0] = pci->color2[0] * 255;
					ent.shaderRGBA[1] = pci->color2[1] * 255;
					ent.shaderRGBA[2] = pci->color2[2] * 255;
					break;
				}
			}
		}

		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[0] -=
				wi->weaponMidpointDoom[0] * ent.axis[0][0] +
				wi->weaponMidpointDoom[1] * ent.axis[1][0] +
				wi->weaponMidpointDoom[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi->weaponMidpointDoom[0] * ent.axis[0][1] +
				wi->weaponMidpointDoom[1] * ent.axis[1][1] +
				wi->weaponMidpointDoom[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi->weaponMidpointDoom[0] * ent.axis[0][2] +
				wi->weaponMidpointDoom[1] * ent.axis[1][2] +
				wi->weaponMidpointDoom[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
		}
		if ( !ent.hModel ) {
			wi2 = &cg_weapons[item->giTag];
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			cent->lerpOrigin[0] -=
				wi2->weaponMidpoint[0] * ent.axis[0][0] +
				wi2->weaponMidpoint[1] * ent.axis[1][0] +
				wi2->weaponMidpoint[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi2->weaponMidpoint[0] * ent.axis[0][1] +
				wi2->weaponMidpoint[1] * ent.axis[1][1] +
				wi2->weaponMidpoint[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi2->weaponMidpoint[0] * ent.axis[0][2] +
				wi2->weaponMidpoint[1] * ent.axis[1][2] +
				wi2->weaponMidpoint[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_AMMO ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->ammoModelClass[1];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorClear( cent->lerpAngles );
			AnglesToAxis( cent->lerpAngles, ent.axis );
			cent->lerpOrigin[2] -= 15;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_ARMOR && Q_stricmp( item->classname, "item_armor_shard" ) ) {
		ent.hModel = cg_items[es->modelindex].models[4];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[2] += 6;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else {
		ent.hModel = cg_items[es->modelindex].models[4];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorClear( cent->lerpAngles );
			AnglesToAxis( cent->lerpAngles, ent.axis );
			if ( !Q_stricmp( item->classname, "item_health_mega" ) ) {
				isAnimated = qtrue;
			} else if ( item->giType == IT_POWERUP ) {
				isAnimated = qtrue;
			} else {
				cent->lerpOrigin[2] -= 15;
			}
		}
		if ( !ent.hModel ) {
			if ( !Q_stricmp( item->classname, "item_quad" ) ) {
				VectorCopy( cg.autoAngles, cent->lerpAngles );
				AxisCopy( cg.autoAxis, ent.axis );
			} else {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
			}
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	}

	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.nonNormalizedAxes = qfalse;

	if ( isAnimated ) {
		vec3_t dir;

		CG_AnimateDoomItem( cent, &ent, item );
		ent.origin[2] += 16;
		VectorSubtract( cg.refdef.vieworg, ent.origin, dir );
		vectoangles( dir, dir );
		AnglesToAxis( dir, ent.axis );

		if ( item->giType == IT_POWERUP && item->giTag == PW_INVIS ) {
			if ( cgs.glconfig.hardwareType != GLHW_RAGEPRO ) {
				int f;
				float a;

				f = ent.frame + 2.0f;
				if ( f >= 10 ) {
					f -= 10;
				}
				a = 0.7f + 0.3f * sin( ( ( (float)f + 1.0f - ent.backlerp ) * 0.2f ) * M_PI );
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 255;
				ent.shaderRGBA[3] = 255 * a;
			} else {
				ent.shaderRGBA[0] = 255;
				ent.shaderRGBA[1] = 255;
				ent.shaderRGBA[2] = 255;
				ent.shaderRGBA[3] = 255;
			}
		} else if ( item->giType == IT_POWERUP && ( item->giTag == PW_BATTLESUIT || item->giTag == PW_FLIGHT ) ) {
			float a;
			int f;

			f = ent.frame - 2;
			if ( f < 0 ) {
				f += 13;
			}
			a = 0.6f + 0.5f * sin( ( ( (float)f + 1.0f - ent.backlerp ) / 13.0f ) * 2.0f * M_PI );
			if ( a > 1.0f ) {
				a = 1.0f;
			}
			ent.shaderRGBA[0] = 255 * a;
			ent.shaderRGBA[1] = 255 * a;
			ent.shaderRGBA[2] = 255 * a;
			ent.shaderRGBA[3] = 255;
		} else if ( item->giType == IT_HEALTH ) {
			float a;
			int f;

			f = ent.frame + 5.0f;
			if ( f >= 15 ) {
				f -= 15;
			}
			a = 0.4f + 0.6f * sin( ( ( (float)f + 1.0f - ent.backlerp ) / 15.0f ) * 2.0f * M_PI );
			if ( a < 0.0f ) {
				a = 0.0f;
			}
			ent.shaderRGBA[0] = 255 * a;
			ent.shaderRGBA[1] = 255 * a;
			ent.shaderRGBA[2] = 255 * a;
			ent.shaderRGBA[3] = 255;
		}
	}

	msec = cg.time - cent->miscTime;
	if ( msec >= 0 && msec < ITEM_SCALEUP_TIME ) {
		frac = (float)msec / ITEM_SCALEUP_TIME;
		VectorScale( ent.axis[0], frac, ent.axis[0] );
		VectorScale( ent.axis[1], frac, ent.axis[1] );
		VectorScale( ent.axis[2], frac, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	} else {
		frac = 1.0;
	}

	ent.renderfx |= RF_MINLIGHT;

	if ( item->giType == IT_WEAPON ) {
		VectorScale( ent.axis[0], 1.5, ent.axis[0] );
		VectorScale( ent.axis[1], 1.5, ent.axis[1] );
		VectorScale( ent.axis[2], 1.5, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	}

	trap_R_AddRefEntityToScene( &ent );

	if ( !cg_simpleItems.integer ) {
		vec3_t spinAngles;

		VectorClear( spinAngles );

		if ( item->giType == IT_HEALTH || item->giType == IT_POWERUP ) {
			if ( customModel == qtrue ) {
				return;
			}
			if ( ( ent.hModel = cg_items[es->modelindex].models[1] ) != 0 ) {
				if ( item->giType == IT_POWERUP ) {
					ent.origin[2] += 12;
					spinAngles[1] = ( cg.time & 1023 ) * 360 / -1024.0f;
				}
				AnglesToAxis( spinAngles, ent.axis );
				if ( frac != 1.0 ) {
					VectorScale( ent.axis[0], frac, ent.axis[0] );
					VectorScale( ent.axis[1], frac, ent.axis[1] );
					VectorScale( ent.axis[2], frac, ent.axis[2] );
					ent.nonNormalizedAxes = qtrue;
				}
				trap_R_AddRefEntityToScene( &ent );
			}
		}
	}
}

/*
==================
CG_ItemSlipgate
==================
*/
static void CG_ItemSlipgate( centity_t *cent ) {
	refEntity_t		ent;
	gitem_t			*item;
	entityState_t	*es;
	float			frac;
	weaponInfo_t	*wi;
	int				msec;
	weaponInfo_t	*wi2;
	centity_t		*pcent = &cg.predictedPlayerEntity;
	itemInfo_t		*itemInfo;
	qboolean		customModel;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];
	float			scale;
	qhandle_t		icon;

	customModel = qfalse;
	es = &cent->currentState;
	if ( es->modelindex >= bg_numItems ) {
		CG_Error( "Bad item index %i on entity", es->modelindex );
	}

	if ( !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
		return;
	}

	if ( cent->currentState.groundEntityNum > 0 && cg_entities[cent->currentState.groundEntityNum].currentState.eType != ET_MOVER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		CG_LerpOrigin( cent->lerpOrigin, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	item = &bg_itemlist[ es->modelindex ];
	itemInfo = NULL;
	itemInfo = &cg_items[ es->modelindex ];

	if ( cg_simpleItems.integer && item->giType != IT_TEAM ) {
		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		VectorCopy( cent->lerpOrigin, ent.origin );
		ent.radius = 14;

		if ( item->giType == IT_WEAPON ) {
			switch ( item->giTag ) {
			case WP_GAUNTLET:
				icon = cgs.media.slipIconWAxe;
				break;
			case WP_MACHINEGUN:
				icon = cgs.media.slipIconWNailgun;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.slipIconWDoubleShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.slipIconWGrenadeLauncher;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.slipIconWRocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.slipIconWShaft;
				break;
			case WP_RAILGUN:
				icon = cgs.media.slipIconWSuperNailgun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.slipIconWSuperNailgun;
				break;
			case WP_BFG:
				icon = cgs.media.slipIconWShaft;
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.slipIconWSingleShotgun;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else if ( item->giType == IT_AMMO ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				icon = cgs.media.slipIconANailgun;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.slipIconADoubleShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.slipIconARocketLauncher;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.slipIconARocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.slipIconAShaft;
				break;
			case WP_RAILGUN:
				icon = cgs.media.slipIconASuperNailgun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.slipIconASuperNailgun;
				break;
			case WP_BFG:
				icon = cgs.media.slipIconAShaft;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else {
			ent.customShader = cg_items[es->modelindex].icon;
		}
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	memset( &ent, 0, sizeof( ent ) );

	wi2 = NULL;
	wi = NULL;
	if ( item->giType == IT_WEAPON ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->weaponModelSlip;
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[0] -=
				wi->weaponMidpointSlip[0] * ent.axis[0][0] +
				wi->weaponMidpointSlip[1] * ent.axis[1][0] +
				wi->weaponMidpointSlip[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi->weaponMidpointSlip[0] * ent.axis[0][1] +
				wi->weaponMidpointSlip[1] * ent.axis[1][1] +
				wi->weaponMidpointSlip[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi->weaponMidpointSlip[0] * ent.axis[0][2] +
				wi->weaponMidpointSlip[1] * ent.axis[1][2] +
				wi->weaponMidpointSlip[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
		}
		if ( !ent.hModel ) {
			wi2 = &cg_weapons[item->giTag];
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			cent->lerpOrigin[0] -=
				wi2->weaponMidpoint[0] * ent.axis[0][0] +
				wi2->weaponMidpoint[1] * ent.axis[1][0] +
				wi2->weaponMidpoint[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi2->weaponMidpoint[0] * ent.axis[0][1] +
				wi2->weaponMidpoint[1] * ent.axis[1][1] +
				wi2->weaponMidpoint[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi2->weaponMidpoint[0] * ent.axis[0][2] +
				wi2->weaponMidpoint[1] * ent.axis[1][2] +
				wi2->weaponMidpoint[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_AMMO ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->ammoModelClass[2];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorClear( cent->lerpAngles );
			AnglesToAxis( cent->lerpAngles, ent.axis );
			cent->lerpOrigin[2] -= 15;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_ARMOR ) {
		ent.hModel = cg_items[es->modelindex].models[6];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[2] += 6;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else {
		ent.hModel = cg_items[es->modelindex].models[6];
		if ( ent.hModel ) {
			customModel = qtrue;
			if ( item->giType == IT_POWERUP ) {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
				cent->lerpOrigin[2] += 12;
			} else {
				VectorClear( cent->lerpAngles );
				AnglesToAxis( cent->lerpAngles, ent.axis );
				cent->lerpOrigin[2] -= 15;
			}
		}
		if ( !ent.hModel ) {
			if ( !Q_stricmp( item->classname, "item_quad" ) ) {
				VectorCopy( cg.autoAngles, cent->lerpAngles );
				AxisCopy( cg.autoAxis, ent.axis );
			} else {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
			}
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	}

	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.nonNormalizedAxes = qfalse;

	msec = cg.time - cent->miscTime;
	if ( msec >= 0 && msec < ITEM_SCALEUP_TIME ) {
		frac = (float)msec / ITEM_SCALEUP_TIME;
		VectorScale( ent.axis[0], frac, ent.axis[0] );
		VectorScale( ent.axis[1], frac, ent.axis[1] );
		VectorScale( ent.axis[2], frac, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	} else {
		frac = 1.0;
	}

	ent.renderfx |= RF_MINLIGHT;

	if ( item->giType == IT_WEAPON ) {
		VectorScale( ent.axis[0], 1.5, ent.axis[0] );
		VectorScale( ent.axis[1], 1.5, ent.axis[1] );
		VectorScale( ent.axis[2], 1.5, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	}

	trap_R_AddRefEntityToScene( &ent );

	if ( !cg_simpleItems.integer ) {
		vec3_t spinAngles;

		VectorClear( spinAngles );

		if ( item->giType == IT_HEALTH || item->giType == IT_POWERUP ) {
			if ( customModel == qtrue ) {
				return;
			}
			if ( ( ent.hModel = cg_items[es->modelindex].models[1] ) != 0 ) {
				if ( item->giType == IT_POWERUP ) {
					ent.origin[2] += 12;
					spinAngles[1] = ( cg.time & 1023 ) * 360 / -1024.0f;
				}
				AnglesToAxis( spinAngles, ent.axis );
				if ( frac != 1.0 ) {
					VectorScale( ent.axis[0], frac, ent.axis[0] );
					VectorScale( ent.axis[1], frac, ent.axis[1] );
					VectorScale( ent.axis[2], frac, ent.axis[2] );
					ent.nonNormalizedAxes = qtrue;
				}
				trap_R_AddRefEntityToScene( &ent );
			}
		}
	}
}

/*
==================
CG_ItemStrogg
==================
*/
static void CG_ItemStrogg( centity_t *cent ) {
	refEntity_t		ent;
	gitem_t			*item;
	entityState_t	*es;
	float			frac;
	weaponInfo_t	*wi;
	int				msec;
	weaponInfo_t	*wi2;
	centity_t		*pcent = &cg.predictedPlayerEntity;
	itemInfo_t		*itemInfo;
	qboolean		customModel;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];
	float			scale;
	qhandle_t		icon;

	customModel = qfalse;
	es = &cent->currentState;
	if ( es->modelindex >= bg_numItems ) {
		CG_Error( "Bad item index %i on entity", es->modelindex );
	}

	if ( !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
		return;
	}

	if ( cent->currentState.groundEntityNum > 0 && cg_entities[cent->currentState.groundEntityNum].currentState.eType != ET_MOVER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		CG_LerpOrigin( cent->lerpOrigin, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	item = &bg_itemlist[ es->modelindex ];
	itemInfo = NULL;
	itemInfo = &cg_items[ es->modelindex ];

	if ( cg_simpleItems.integer && item->giType != IT_TEAM ) {
		memset( &ent, 0, sizeof( ent ) );
		ent.reType = RT_SPRITE;
		VectorCopy( cent->lerpOrigin, ent.origin );
		ent.radius = 14;

		if ( item->giType == IT_WEAPON ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				icon = cgs.media.stroggIconWMachinegun;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.stroggIconWSuperShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.stroggIconWGrenadeLauncher;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.stroggIconWRocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.stroggIconWChaingun;
				break;
			case WP_RAILGUN:
				icon = cgs.media.stroggIconWRailgun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.stroggIconWHyperblaster;
				break;
			case WP_BFG:
				icon = cgs.media.stroggIconWBfg10k;
				break;
			case WP_PISTOL:
				icon = cgs.media.stroggIconWBlaster;
				break;
			case WP_GRAPPLING_HOOK:
				icon = cg_weapons[WP_GRAPPLING_HOOK].weaponIcon;
				break;
			case WP_BOOMSTICK:
				icon = cgs.media.stroggIconWSingleShotgun;
				break;
			case WP_HANDGRENADES:
				icon = cgs.media.stroggIconWHandGrenade;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else if ( item->giType == IT_AMMO ) {
			switch ( item->giTag ) {
			case WP_MACHINEGUN:
				icon = cgs.media.stroggIconAChaingun;
				break;
			case WP_SHOTGUN:
				icon = cgs.media.stroggIconASuperShotgun;
				break;
			case WP_GRENADE_LAUNCHER:
				icon = cgs.media.stroggIconAHandGrenade;
				break;
			case WP_ROCKET_LAUNCHER:
				icon = cgs.media.stroggIconARocketLauncher;
				break;
			case WP_LIGHTNING:
				icon = cgs.media.stroggIconAChaingun;
				break;
			case WP_RAILGUN:
				icon = cgs.media.stroggIconARailgun;
				break;
			case WP_PLASMAGUN:
				icon = cgs.media.stroggIconABfg10k;
				break;
			case WP_BFG:
				icon = cgs.media.stroggIconABfg10k;
				break;
			default:
				icon = cg_items[es->modelindex].icon;
				break;
			}
			ent.customShader = icon;
		} else {
			ent.customShader = cg_items[es->modelindex].icon;
		}
		ent.shaderRGBA[0] = 255;
		ent.shaderRGBA[1] = 255;
		ent.shaderRGBA[2] = 255;
		ent.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	memset( &ent, 0, sizeof( ent ) );

	wi2 = NULL;
	wi = NULL;
	if ( item->giType == IT_WEAPON ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->weaponModelStrogg;
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[0] -=
				wi->weaponMidpointStrogg[0] * ent.axis[0][0] +
				wi->weaponMidpointStrogg[1] * ent.axis[1][0] +
				wi->weaponMidpointStrogg[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi->weaponMidpointStrogg[0] * ent.axis[0][1] +
				wi->weaponMidpointStrogg[1] * ent.axis[1][1] +
				wi->weaponMidpointStrogg[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi->weaponMidpointStrogg[0] * ent.axis[0][2] +
				wi->weaponMidpointStrogg[1] * ent.axis[1][2] +
				wi->weaponMidpointStrogg[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;

			if ( item->giTag == WP_RAILGUN ) {
				if ( cgs.gametype >= GT_TEAM ) {
					switch ( ci->team ) {
					default:
						ent.shaderRGBA[0] = 0;
						ent.shaderRGBA[1] = 0;
						ent.shaderRGBA[2] = 255;
						break;
					case TEAM_RED:
						ent.shaderRGBA[0] = 255;
						ent.shaderRGBA[1] = 0;
						ent.shaderRGBA[2] = 0;
						break;
					}
				} else {
					ent.shaderRGBA[0] = ci->color2[0] * 255;
					ent.shaderRGBA[1] = ci->color2[1] * 255;
					ent.shaderRGBA[2] = ci->color2[2] * 255;
				}
			}
		}
		if ( !ent.hModel ) {
			wi2 = &cg_weapons[item->giTag];
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			cent->lerpOrigin[0] -=
				wi2->weaponMidpoint[0] * ent.axis[0][0] +
				wi2->weaponMidpoint[1] * ent.axis[1][0] +
				wi2->weaponMidpoint[2] * ent.axis[2][0];
			cent->lerpOrigin[1] -=
				wi2->weaponMidpoint[0] * ent.axis[0][1] +
				wi2->weaponMidpoint[1] * ent.axis[1][1] +
				wi2->weaponMidpoint[2] * ent.axis[2][1];
			cent->lerpOrigin[2] -=
				wi2->weaponMidpoint[0] * ent.axis[0][2] +
				wi2->weaponMidpoint[1] * ent.axis[1][2] +
				wi2->weaponMidpoint[2] * ent.axis[2][2];
			cent->lerpOrigin[2] += 12;
			ent.hModel = cg_items[es->modelindex].models[0];
			if ( item->giTag == WP_RAILGUN ) {
				ent.shaderRGBA[0] = ci->color2[0] * 255;
				ent.shaderRGBA[1] = ci->color2[1] * 255;
				ent.shaderRGBA[2] = ci->color2[2] * 255;
			}
		}
	} else if ( item->giType == IT_AMMO ) {
		wi = &cg_weapons[item->giTag];
		ent.hModel = wi->ammoModelClass[3];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorClear( cent->lerpAngles );
			AnglesToAxis( cent->lerpAngles, ent.axis );
			cent->lerpOrigin[2] -= 15;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else if ( item->giType == IT_ARMOR ) {
		ent.hModel = cg_items[es->modelindex].models[8];
		if ( ent.hModel ) {
			customModel = qtrue;
			VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
			AxisCopy( cg.autoAxisSlow, ent.axis );
			cent->lerpOrigin[2] += 6;
		}
		if ( !ent.hModel ) {
			scale = 0.005 + cent->currentState.number * 0.00001;
			cent->lerpOrigin[2] += 4 + cos( ( cg.time + 1000 ) * scale ) * 4;
			VectorCopy( cg.autoAngles, cent->lerpAngles );
			AxisCopy( cg.autoAxis, ent.axis );
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	} else {
		ent.hModel = cg_items[es->modelindex].models[8];
		if ( ent.hModel ) {
			customModel = qtrue;
			if ( item->giType == IT_POWERUP || !Q_stricmp( item->classname, "holdable_medkit" ) ) {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
				cent->lerpOrigin[2] += 12;
			} else {
				VectorClear( cent->lerpAngles );
				AnglesToAxis( cent->lerpAngles, ent.axis );
				cent->lerpOrigin[2] -= 15;
			}
		}
		if ( !ent.hModel ) {
			if ( !Q_stricmp( item->classname, "item_quad" ) ) {
				VectorCopy( cg.autoAngles, cent->lerpAngles );
				AxisCopy( cg.autoAxis, ent.axis );
			} else {
				VectorCopy( cg.autoAnglesSlow, cent->lerpAngles );
				AxisCopy( cg.autoAxisSlow, ent.axis );
			}
			ent.hModel = cg_items[es->modelindex].models[0];
		}
	}

	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.nonNormalizedAxes = qfalse;

	msec = cg.time - cent->miscTime;
	if ( msec >= 0 && msec < ITEM_SCALEUP_TIME ) {
		frac = (float)msec / ITEM_SCALEUP_TIME;
		VectorScale( ent.axis[0], frac, ent.axis[0] );
		VectorScale( ent.axis[1], frac, ent.axis[1] );
		VectorScale( ent.axis[2], frac, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	} else {
		frac = 1.0;
	}

	ent.renderfx |= RF_MINLIGHT;

	if ( item->giType == IT_WEAPON ) {
		VectorScale( ent.axis[0], 1.5, ent.axis[0] );
		VectorScale( ent.axis[1], 1.5, ent.axis[1] );
		VectorScale( ent.axis[2], 1.5, ent.axis[2] );
		ent.nonNormalizedAxes = qtrue;
	}

	trap_R_AddRefEntityToScene( &ent );

	if ( !cg_simpleItems.integer ) {
		vec3_t spinAngles;

		VectorClear( spinAngles );

		if ( item->giType == IT_HEALTH || item->giType == IT_POWERUP ) {
			if ( customModel == qtrue ) {
				return;
			}
			if ( ( ent.hModel = cg_items[es->modelindex].models[1] ) != 0 ) {
				if ( item->giType == IT_POWERUP ) {
					ent.origin[2] += 12;
					spinAngles[1] = ( cg.time & 1023 ) * 360 / -1024.0f;
				}
				AnglesToAxis( spinAngles, ent.axis );
				if ( frac != 1.0 ) {
					VectorScale( ent.axis[0], frac, ent.axis[0] );
					VectorScale( ent.axis[1], frac, ent.axis[1] );
					VectorScale( ent.axis[2], frac, ent.axis[2] );
					ent.nonNormalizedAxes = qtrue;
				}
				trap_R_AddRefEntityToScene( &ent );
			}
		}
	}
}

//============================================================================

/*
===============
CG_Missile
===============
*/
static void CG_Missile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	// calculate the axis
	VectorCopy( s1->angles, cent->lerpAngles );

	if ( cent->currentState.groundEntityNum > 0 ) {
		VectorCopy( s1->pos.trBase, cent->lerpOrigin );
		CG_LerpOrigin( cent->currentState.pos.trBase, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	// add trails
	if ( !cent->currentState.groundEntityNum && weapon->missileTrailFunc ) {
		weapon->missileTrailFunc( cent, weapon );
	}

	// add dynamic light
	if ( cg_dlightLevel.integer >= 2 && weapon->missileDlight ) {
		if ( cent->currentState.weapon != WP_BFG || cent->currentState.generic1 ) {
			CG_AddDLight( cent->lerpOrigin, weapon->missileDlight,
				weapon->missileDlightColor[0], weapon->missileDlightColor[1], weapon->missileDlightColor[2] );
		}
	}

	// add missile sound
	if ( weapon->missileSound ) {
		vec3_t	velocity;

		BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity );

		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, velocity, weapon->missileSound );
	}

	// create the render entity
	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	if ( cent->currentState.weapon == WP_PLASMAGUN ) {
		ent.reType = RT_SPRITE;
		ent.radius = 16;
		ent.rotation = 0;
		ent.customShader = cgs.media.plasmaBallShader;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	if ( cent->currentState.weapon == WP_BFG && cent->currentState.generic1 == 1 ) {
		ent.reType = RT_SPRITE;
		ent.radius = 32;
		ent.rotation = 0;
		ent.customShader = cgs.media.q3BfgBallShader;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	// flicker between two skins
	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->missileModel;
	ent.renderfx = weapon->missileRenderfx | RF_NOSHADOW;

	// convert direction of travel into axis
	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	// spin as it moves
	if ( s1->pos.trType != TR_STATIONARY && cent->currentState.weapon != WP_GAUNTLET && !cent->currentState.groundEntityNum ) {
		RotateAroundDirection( ent.axis, cg.time / 4 );
	} else {
		RotateAroundDirection( ent.axis, s1->time );
	}

	// add to refresh list, possibly with quad glow
	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
}

/*
===============
CG_GenericMissile1
===============
*/
static void CG_GenericMissile1( centity_t *cent ) {
	refEntity_t			ent;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	entityState_t		*s1;
	vec3_t				nextOrigin;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	VectorCopy( s1->angles, cent->lerpAngles );

	if ( weapon->generic1.missileTrailFunc ) {
		weapon->generic1.missileTrailFunc( cent, weapon );
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		CG_AddDLight( cent->lerpOrigin, weapon->generic1.missileDlight,
			weapon->generic1.missileDlightColor[0], weapon->generic1.missileDlightColor[1], weapon->generic1.missileDlightColor[2] );
	}

	if ( weapon->generic1.missileSound ) {
		vec3_t	velocity;

		BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity );
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, velocity, weapon->generic1.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->generic1.missileModel;
	ent.renderfx = weapon->generic1.missileRenderfx | RF_NOSHADOW;

	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + 100, nextOrigin, cgs.gravity );
	VectorSubtract( nextOrigin, cent->lerpOrigin, dir );
	vectoangles( dir, dir );
	dir[ROLL] = 0;
	AnglesToAxis( dir, ent.axis );

	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
}

/*
===============
CG_VengeanceMissile
===============
*/
static void CG_VengeanceMissile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	vec3_t				nextOrigin;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	VectorCopy( s1->angles, cent->lerpAngles );

	if ( weapon->vengeance.missileTrailFunc ) {
		weapon->vengeance.missileTrailFunc( cent, weapon );
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		if ( weapon->vengeance.missileDlight ) {
			CG_AddDLight( cent->lerpOrigin, weapon->vengeance.missileDlight,
				weapon->vengeance.missileDlightColor[0], weapon->vengeance.missileDlightColor[1], weapon->vengeance.missileDlightColor[2] );
		}
	}

	if ( weapon->vengeance.missileSound ) {
		vec3_t	velocity;

		BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity );
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, velocity, weapon->vengeance.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->vengeance.missileModel;
	ent.renderfx = weapon->vengeance.missileRenderfx | RF_NOSHADOW;

	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + 100, nextOrigin, cgs.gravity );
	VectorSubtract( nextOrigin, cent->lerpOrigin, dir );
	vectoangles( dir, dir );
	dir[ROLL] = 0;
	AnglesToAxis( dir, ent.axis );

	if ( s1->generic1 == cg.snap->ps.clientNum ) {
		VectorCopy( cent->lerpOrigin, cg.rocketCamOrigin );
		VectorCopy( dir, cg.rocketCamAngles );
	}

	if ( s1->generic1 != cg.snap->ps.clientNum ) {
		CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
	}
}

/*
===============
CG_EarthMissile
===============
*/
static void CG_EarthMissile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	vec3_t				nextOrigin;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	VectorCopy( s1->angles, cent->lerpAngles );

	if ( cent->currentState.groundEntityNum > 0 ) {
		VectorCopy( s1->pos.trBase, cent->lerpOrigin );
		CG_LerpOrigin( cent->currentState.pos.trBase, cent->nextState.pos.trBase, cent->lerpOrigin );
	}

	if ( !cent->currentState.groundEntityNum ) {
		if ( weapon->earth.missileTrailFunc ) {
			weapon->earth.missileTrailFunc( cent, weapon );
		}
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		if ( weapon->earth.missileDlight ) {
			CG_AddDLight( cent->lerpOrigin, weapon->earth.missileDlight,
				weapon->earth.missileDlightColor[0], weapon->earth.missileDlightColor[1], weapon->earth.missileDlightColor[2] );
		}
	}

	if ( cg_dlightLevel.integer >= 3 ) {
		if ( weapon->earth.missileDlight2 ) {
			CG_AddDLight( cent->lerpOrigin, weapon->earth.missileDlight2,
				weapon->earth.missileDlightColor2[0], weapon->earth.missileDlightColor2[1], weapon->earth.missileDlightColor2[2] );
		}
	}

	if ( weapon->earth.missileSound && cent->currentState.weapon != WP_RAILGUN ) {
		vec3_t	velocity;

		if ( cent->currentState.weapon == WP_ROCKET_LAUNCHER ) {
			BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity * 0.8f );
		} else {
			BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity );
		}
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, velocity, weapon->earth.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	if ( cent->currentState.weapon == WP_PLASMAGUN ) {
		vec3_t	sparkDir;
		int		d;
		int		r;
		int		i;

		if ( cent->miscTime < cg.time ) {
			cent->miscTime = cg.time + 1650;
			ent.shaderTime = 0;
		}
		cent->trailTime = 30 - ( ( cent->miscTime - cg.time ) / 55 );

		if ( cg_dlightFlame.integer == 1 ) {
			if ( s1->generic1 == 1 ) {
				CG_AddDLight( cent->lerpOrigin, cent->trailTime + 100, 0.4f, 0.2f, 0 );
			}
		}
		if ( cg_dlightFlame.integer >= 2 ) {
			if ( s1->generic1 == 1 ) {
				CG_AddDLight( cent->lerpOrigin, cent->trailTime + 120, 0.6f, 0.4f, 0 );
			}
		}

		switch ( cent->trailTime ) {
		case 0:
			ent.customShader = cgs.media.flameShader[0];
			break;
		case 1:
			ent.customShader = cgs.media.flameShader[0];
			break;
		case 2:
			ent.customShader = cgs.media.flameShader[1];
			break;
		case 3:
			ent.customShader = cgs.media.flameShader[2];
			break;
		case 4:
			ent.customShader = cgs.media.flameShader[3];
			break;
		case 5:
			ent.customShader = cgs.media.flameShader[4];
			break;
		case 6:
			ent.customShader = cgs.media.flameShader[5];
			break;
		case 7:
			ent.customShader = cgs.media.flameShader[6];
			break;
		case 8:
			ent.customShader = cgs.media.flameShader[7];
			break;
		case 9:
			ent.customShader = cgs.media.flameShader[8];
			break;
		case 10:
			ent.customShader = cgs.media.flameShader[9];
			break;
		case 11:
			ent.customShader = cgs.media.flameShader[10];
			break;
		case 12:
			ent.customShader = cgs.media.flameShader[11];
			break;
		case 13:
			ent.customShader = cgs.media.flameShader[12];
			break;
		case 14:
			ent.customShader = cgs.media.flameShader[13];
			break;
		case 15:
			ent.customShader = cgs.media.flameShader[14];
			break;
		case 16:
			ent.customShader = cgs.media.flameShader[15];
			break;
		case 17:
			ent.customShader = cgs.media.flameShader[16];
			break;
		case 18:
			ent.customShader = cgs.media.flameShader[17];
			break;
		case 19:
			ent.customShader = cgs.media.flameShader[18];
			break;
		case 20:
			ent.customShader = cgs.media.flameShader[19];
			break;
		case 21:
			ent.customShader = cgs.media.flameShader[20];
			break;
		case 22:
			ent.customShader = cgs.media.flameShader[21];
			break;
		case 23:
			ent.customShader = cgs.media.flameShader[22];
			break;
		case 24:
			ent.customShader = cgs.media.flameShader[23];
			break;
		case 25:
			ent.customShader = cgs.media.flameShader[24];
			break;
		case 26:
			ent.customShader = cgs.media.flameShader[25];
			break;
		case 27:
			ent.customShader = cgs.media.flameShader[26];
			break;
		case 28:
			ent.customShader = cgs.media.flameShader[27];
			break;
		case 29:
			ent.customShader = cgs.media.flameShader[28];
			break;
		case 30:
			ent.customShader = cgs.media.flameShader[29];
			break;
		default:
			ent.customShader = cgs.media.flameShader[29];
			break;
		}

		ent.reType = RT_SPRITE;
		ent.radius = ( 64 - ( ( cent->miscTime - cg.time ) / 30 ) ) + 4;
		ent.rotation += ( rand() % 10 ) + 5;
		trap_R_AddRefEntityToScene( &ent );

		if ( cent->currentState.pos.trType != TR_STATIONARY ) {
			for ( i = 0; i < 1; i++ ) {
				r = rand() & 255;
				VectorCopy( bytedirs[r], sparkDir );
				d = DotProduct( cent->lerpOrigin, sparkDir );
				if ( d < 0 )
					VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
				VectorNormalize( sparkDir );
				CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );

				r = rand() & 255;
				VectorCopy( bytedirs[r], sparkDir );
				d = DotProduct( cent->lerpOrigin, sparkDir );
				if ( d < 0 )
					VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
				VectorNormalize( sparkDir );
				CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );
			}
		}
		return;
	}

	if ( s1->weapon == WP_ROCKET_LAUNCHER ) {
		vec3_t	sparkDir;
		int		d;
		int		r;
		int		i;

		for ( i = 0; i < 1; i++ ) {
			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_MortarSpark( cent->lerpOrigin, sparkDir );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_MortarSpark( cent->lerpOrigin, sparkDir );
		}
	}

	if ( cent->currentState.weapon == WP_RAILGUN ) {
		ent.reType = RT_SPRITE;
		ent.radius = 5;
		ent.rotation = 0;
		ent.customShader = cgs.media.tracerShader;
		trap_R_AddRefEntityToScene( &ent );
		return;
	}

	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->earth.missileModel;
	ent.renderfx = weapon->earth.missileRenderfx | RF_NOSHADOW;

	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	if ( s1->weapon == WP_ROCKET_LAUNCHER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + 100, nextOrigin, cgs.gravity * 0.8f );
	} else {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + 100, nextOrigin, cgs.gravity );
	}
	VectorSubtract( nextOrigin, cent->lerpOrigin, dir );
	vectoangles( dir, dir );

	if ( cent->currentState.weapon == WP_HANDGRENADES ) {
		if ( s1->pos.trType != TR_STATIONARY && !cent->currentState.groundEntityNum ) {
			RotateAroundDirection( ent.axis, cg.time / 4 );
		} else {
			RotateAroundDirection( ent.axis, s1->time );
		}
	} else {
		dir[ROLL] = 0;
		AnglesToAxis( dir, ent.axis );
	}

	if ( cg_debugEvents.integer == 2 ) {
		CG_Printf( "trtype is [%i], gravity is [%i]\n", s1->pos.trType, cgs.gravity );
	}

	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
}

/*
===============
CG_DoomMissile
===============
*/
static void CG_DoomMissile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	vec3_t				nextOrigin;
	int					plasmaColor;
	clientInfo_t		*ci;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	if ( s1->weapon == WP_PLASMAGUN && s1->generic1 != 255 ) {
		ci = &cgs.clientinfo[s1->generic1];
		plasmaColor = CG_GetPlasmaColor( s1->generic1 );
		if ( cg_customPlasma.value >= 3 ) {
			ci = &cgs.clientinfo[cg.predictedPlayerState.clientNum];
			plasmaColor = CG_GetPlasmaColor( cg.predictedPlayerState.clientNum );
		} else if ( ( cg_customPlasma.value == 2 && s1->generic1 == cg.predictedPlayerState.clientNum ) || cg_customPlasma.value == 1 ) {
			ci = &cgs.clientinfo[s1->generic1];
			plasmaColor = CG_GetPlasmaColor( s1->generic1 );
		} else {
			plasmaColor = 1;
		}
	}

	VectorCopy( s1->angles, cent->lerpAngles );

	if ( weapon->doom.missileTrailFunc ) {
		weapon->doom.missileTrailFunc( cent, weapon );
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		if ( s1->weapon == WP_PLASMAGUN ) {
			if ( cg_dlightPlasma.integer >= 1 ) {
				vec3_t dlightColor;

				if ( cgs.gametype >= GT_TEAM ) {
					if ( s1->generic1 == 255 ) {
						dlightColor[0] = 0;
						dlightColor[1] = 0.7f;
						dlightColor[2] = 0;
					} else {
						switch ( ci->team ) {
						default:
							dlightColor[0] = 0;
							dlightColor[1] = 0;
							dlightColor[2] = 0.7f;
							break;
						case TEAM_RED:
							dlightColor[0] = 0.7f;
							dlightColor[1] = 0;
							dlightColor[2] = 0;
							break;
						}
					}
				} else if ( s1->generic1 == 255 ) {
					dlightColor[0] = 0;
					dlightColor[1] = 0;
					dlightColor[2] = 0.7f;
				} else {
					switch ( plasmaColor ) {
					case 1:
					default:
						dlightColor[0] = 0;
						dlightColor[1] = 0;
						dlightColor[2] = 1;
						break;
					case 2:
					case 3:
					case 4:
					case 5:
					case 6:
					case 7:
						dlightColor[0] = ci->color2[0];
						dlightColor[1] = ci->color2[1];
						dlightColor[2] = ci->color2[2];
						break;
					}
					if ( ( dlightColor[0] && dlightColor[1] ) || ( dlightColor[1] && dlightColor[2] ) || ( dlightColor[0] && dlightColor[2] ) ) {
						dlightColor[0] *= 0.35f;
						dlightColor[1] *= 0.35f;
						dlightColor[2] *= 0.35f;
					} else if ( dlightColor[0] && dlightColor[1] && dlightColor[2] ) {
						dlightColor[0] *= 0.2f;
						dlightColor[1] *= 0.2f;
						dlightColor[2] *= 0.2f;
					} else {
						dlightColor[0] *= 0.7f;
						dlightColor[1] *= 0.7f;
						dlightColor[2] *= 0.7f;
					}
				}
				if ( weapon->doom.missileDlight ) {
					CG_AddDLight( cent->lerpOrigin, weapon->doom.missileDlight, dlightColor[0], dlightColor[1], dlightColor[2] );
				}
			}
		} else {
			if ( weapon->doom.missileDlight ) {
				CG_AddDLight( cent->lerpOrigin, weapon->doom.missileDlight,
					weapon->doom.missileDlightColor[0], weapon->doom.missileDlightColor[1], weapon->doom.missileDlightColor[2] );
			}
		}
	}

	if ( cg_dlightLevel.integer >= 3 ) {
		if ( s1->weapon != WP_PLASMAGUN ) {
			if ( weapon->doom.missileDlight2 ) {
				CG_AddDLight( cent->lerpOrigin, weapon->doom.missileDlight2,
					weapon->doom.missileDlightColor2[0], weapon->doom.missileDlightColor2[1], weapon->doom.missileDlightColor2[2] );
			}
		}
	}

	if ( cg_dlightLevel.integer >= 4 && s1->weapon == WP_PLASMAGUN && cg_dlightPlasma.integer >= 1 ) {
		vec3_t dlightColor;

		if ( cgs.gametype >= GT_TEAM ) {
			if ( s1->generic1 == 255 ) {
				dlightColor[0] = 0;
				dlightColor[1] = 0.7f;
				dlightColor[2] = 0;
			} else {
				switch ( ci->team ) {
				default:
					dlightColor[0] = 0;
					dlightColor[1] = 0;
					dlightColor[2] = 0.7f;
					break;
				case TEAM_RED:
					dlightColor[0] = 0.7f;
					dlightColor[1] = 0;
					dlightColor[2] = 0;
					break;
				}
			}
		} else if ( s1->generic1 == 255 ) {
			dlightColor[0] = 0;
			dlightColor[1] = 0;
			dlightColor[2] = 0.7f;
		} else {
			switch ( plasmaColor ) {
			case 1:
			default:
				dlightColor[0] = 0;
				dlightColor[1] = 0;
				dlightColor[2] = 1;
				break;
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
				dlightColor[0] = ci->color2[0];
				dlightColor[1] = ci->color2[1];
				dlightColor[2] = ci->color2[2];
				break;
			}
			if ( ( dlightColor[0] && dlightColor[1] ) || ( dlightColor[1] && dlightColor[2] ) || ( dlightColor[0] && dlightColor[2] ) ) {
				dlightColor[0] *= 0.35f;
				dlightColor[1] *= 0.35f;
				dlightColor[2] *= 0.35f;
			} else if ( dlightColor[0] && dlightColor[1] && dlightColor[2] ) {
				dlightColor[0] *= 0.2f;
				dlightColor[1] *= 0.2f;
				dlightColor[2] *= 0.2f;
			} else {
				dlightColor[0] *= 0.7f;
				dlightColor[1] *= 0.7f;
				dlightColor[2] *= 0.7f;
			}
		}
		if ( weapon->doom.missileDlight2 ) {
			CG_AddDLight( cent->lerpOrigin, weapon->doom.missileDlight2, dlightColor[0], dlightColor[1], dlightColor[2] );
		}
	}

	if ( weapon->doom.missileSound ) {
		vec3_t	velocity;

		BG_EvaluateTrajectoryDelta( &cent->currentState.pos, cg.time, velocity, cgs.gravity );
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, velocity, weapon->doom.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.skinNum = cg.clientFrame & 1;

	if ( s1->weapon == WP_PLASMAGUN ) {
		if ( cgs.gametype >= GT_TEAM ) {
			if ( s1->generic1 == 255 ) {
				ent.hModel = cgs.media.doomPlasmaModel[2];
			} else {
				switch ( ci->team ) {
				default:
					ent.hModel = cgs.media.doomPlasmaModel[0];
					break;
				case TEAM_RED:
					ent.hModel = cgs.media.doomPlasmaModel[1];
					break;
				}
			}
		} else if ( s1->generic1 == 255 ) {
			ent.hModel = cgs.media.doomPlasmaModel[0];
		} else {
			switch ( plasmaColor ) {
			case 1:
			default:
				ent.hModel = cgs.media.doomPlasmaModel[0];
				break;
			case 2:
				ent.hModel = cgs.media.doomPlasmaModel[2];
				break;
			case 3:
				ent.hModel = cgs.media.doomPlasmaModel[3];
				break;
			case 4:
				ent.hModel = cgs.media.doomPlasmaModel[1];
				break;
			case 5:
				ent.hModel = cgs.media.doomPlasmaModel[5];
				break;
			case 6:
				ent.hModel = cgs.media.doomPlasmaModel[4];
				break;
			case 7:
				ent.hModel = cgs.media.doomPlasmaModel[6];
				break;
			}
		}
	} else {
		ent.hModel = weapon->doom.missileModel;
	}

	ent.renderfx = weapon->doom.missileRenderfx | RF_NOSHADOW;

	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + 100, nextOrigin, cgs.gravity );
	VectorSubtract( nextOrigin, cent->lerpOrigin, dir );
	vectoangles( dir, dir );
	dir[ROLL] = 0;
	AnglesToAxis( dir, ent.axis );

	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
}

/*
===============
CG_MissileTrace
===============
*/
static trace_t CG_MissileTrace( centity_t *cent, vec3_t delta ) {
	vec3_t	start, end;
	trace_t	tr;
	int		skip;

	VectorCopy( cent->currentState.pos.trBase, start );
	VectorAdd( start, delta, end );
	skip = cent->currentState.number;
	if ( cent->currentState.groundEntityNum <= 0 ) {
		CG_Trace( &tr, start, vec3_origin, vec3_origin, end, skip, CONTENTS_SOLID );
	}
	return tr;
}

/*
===============
CG_StroggMissile
===============
*/
static void CG_StroggMissile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	trace_t				tr;
	vec3_t				vel;
	float				dist;
	vec3_t				step;
	vec3_t				nextOrigin;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	if ( s1->weapon == WP_GRENADE_LAUNCHER || s1->weapon == WP_HANDGRENADES ) {
		vec3_t	spinRate;
		float	deltaTime;

		spinRate[1] = spinRate[0] = 300;
		spinRate[2] = 300;
		if ( s1->groundEntityNum > 0 ) {
			deltaTime = (float)( s1->pos.trTime - s1->time ) / 1000.0f;
		} else {
			deltaTime = (float)( cg.time - s1->time ) / 1000.0f;
		}
		cent->lerpAngles[0] += spinRate[0] * deltaTime;
		cent->lerpAngles[1] += spinRate[1] * deltaTime;
		cent->lerpAngles[2] += spinRate[2] * deltaTime;
	} else {
		VectorCopy( s1->angles, cent->lerpAngles );
	}

	if ( cent->currentState.groundEntityNum > 0 ) {
		VectorCopy( s1->pos.trBase, cent->lerpOrigin );
		CG_LerpOrigin( cent->currentState.pos.trBase, cent->nextState.pos.trBase, cent->lerpOrigin );
	} else {
		VectorCopy( s1->pos.trDelta, vel );
		if ( s1->pos.trType == TR_GRAVITY ) {
			vel[2] -= cgs.gravity * 0.1f;
		}
		VectorScale( vel, 0.1f, step );
		tr = CG_MissileTrace( cent, step );
		VectorSubtract( tr.endpos, cent->currentState.pos.trBase, dir );
		dist = VectorLength( dir ) * ( cg.time - s1->time2 ) / 100.0f;
		VectorNormalize( dir );
		cent->lerpOrigin[0] = s1->pos.trBase[0] + dir[0] * dist;
		cent->lerpOrigin[1] = s1->pos.trBase[1] + dir[1] * dist;
		cent->lerpOrigin[2] = s1->pos.trBase[2] + dir[2] * dist;
	}

	if ( cent->currentState.groundEntityNum <= 0 ) {
		if ( weapon->strogg.missileTrailFunc ) {
			weapon->strogg.missileTrailFunc( cent, weapon );
		}
	}

	if ( s1->weapon == WP_ROCKET_LAUNCHER ) {
		vec3_t	sparkDir;
		int		d;
		int		r;
		int		i;

		for ( i = 0; i < 1; i++ ) {
			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 1 );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 1 );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 1 );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );
		}
	}

	if ( s1->weapon == WP_PISTOL ) {
		vec3_t	sparkDir;
		vec3_t	sparkDir2;
		int		d;
		int		i;
		int		r;

		VectorClear( sparkDir2 );
		for ( i = 0; i < 1; i++ ) {
			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_BlasterSpark( cent->lerpOrigin, sparkDir );
			sparkDir2[2] = sparkDir[2] - 1;
			CG_BlasterSpark( cent->lerpOrigin, sparkDir2 );
			sparkDir2[2] = sparkDir[2] + 1;
			CG_BlasterSpark( cent->lerpOrigin, sparkDir2 );
		}
	}

	if ( s1->weapon == WP_BFG ) {
		CG_ParticleBFGOrb( cent->lerpOrigin );
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		if ( weapon->strogg.missileDlight ) {
			CG_AddDLight( cent->lerpOrigin, weapon->strogg.missileDlight,
				weapon->strogg.missileDlightColor[0], weapon->strogg.missileDlightColor[1], weapon->strogg.missileDlightColor[2] );
		}
	}

	if ( cg_dlightLevel.integer >= 3 ) {
		if ( weapon->strogg.missileDlight2 ) {
			CG_AddDLight( cent->lerpOrigin, weapon->doom.missileDlight2,
				weapon->strogg.missileDlightColor2[0], weapon->strogg.missileDlightColor2[1], weapon->strogg.missileDlightColor2[2] );
		}
	}

	if ( weapon->strogg.missileSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, cent->currentState.pos.trDelta, weapon->strogg.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->strogg.missileModel;
	ent.renderfx = weapon->strogg.missileRenderfx | RF_NOSHADOW;

	if ( s1->weapon == WP_GRENADE_LAUNCHER || s1->weapon == WP_HANDGRENADES ) {
		AnglesToAxis( cent->lerpAngles, ent.axis );
	} else {
		if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
			ent.axis[0][2] = 1;
		}
		AnglesToAxis( cent->lerpAngles, ent.axis );
	}

	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );

	if ( cent->currentState.weapon == WP_BFG ) {
		centity_t	*target;
		vec3_t		delta;
		int			i;
		vec3_t		targetOrg;

		for ( i = 0; i < cg.snap->numEntities; i++ ) {
			target = &cg_entities[ cg.snap->entities[i].number ];
			if ( target == cent ) {
				continue;
			}
			if ( target->currentState.eType != ET_PLAYER && target->currentState.eType != ET_VENGEANCEMISSILE ) {
				continue;
			}
			if ( target->currentState.eType == ET_PLAYER && target->currentState.clientNum == s1->generic1 ) {
				continue;
			}
			if ( cgs.gametype >= GT_TEAM && !cgs.friendlyFire && cgs.clientinfo[s1->generic1].team == cgs.clientinfo[target->currentState.clientNum].team ) {
				continue;
			}
			VectorSubtract( target->lerpOrigin, cent->lerpOrigin, delta );
			if ( VectorLength( delta ) > 256 ) {
				continue;
			}
			VectorCopy( target->lerpOrigin, targetOrg );
			if ( target->currentState.eFlags & EF_DEAD ) {
				targetOrg[2] -= 16;
			}
			CG_BFGLaser( cent->lerpOrigin, targetOrg );
		}

		if ( cg.predictedPlayerState.clientNum != s1->generic1 ) {
			target = &cg_entities[ cg.predictedPlayerState.clientNum ];
			VectorSubtract( target->lerpOrigin, cent->lerpOrigin, delta );
			if ( VectorLength( delta ) > 256 ) {
				return;
			}
			if ( target->currentState.eType != ET_PLAYER ) {
				return;
			}
			if ( cgs.gametype >= GT_TEAM && !cgs.friendlyFire && cgs.clientinfo[s1->generic1].team == cgs.clientinfo[target->currentState.clientNum].team ) {
				return;
			}
			CG_BFGLaser( cent->lerpOrigin, target->lerpOrigin );
		}
	}
}

/*
===============
CG_SlipgateMissile
===============
*/
static void CG_SlipgateMissile( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t	*weapon;
	vec3_t				dir;
	trace_t				tr;
	vec3_t				vel;
	float				dist;
	vec3_t				step;
	vec3_t				nextOrigin;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	if ( s1->weapon == WP_GRENADE_LAUNCHER ) {
		vec3_t	spinRate;
		float	deltaTime;

		spinRate[1] = spinRate[0] = 300;
		spinRate[2] = 300;
		if ( s1->groundEntityNum > 0 ) {
			deltaTime = (float)( s1->pos.trTime - s1->time ) / 1000.0f;
		} else {
			deltaTime = (float)( cg.time - s1->time ) / 1000.0f;
		}
		cent->lerpAngles[0] = s1->angles[0] + spinRate[0] * deltaTime;
		cent->lerpAngles[1] = s1->angles[1] + spinRate[1] * deltaTime;
		cent->lerpAngles[2] = s1->angles[2] + spinRate[2] * deltaTime;
	} else {
		VectorCopy( s1->angles, cent->lerpAngles );
	}

	if ( cent->currentState.groundEntityNum > 0 ) {
		VectorCopy( s1->pos.trBase, cent->lerpOrigin );
		CG_LerpOrigin( cent->currentState.pos.trBase, cent->nextState.pos.trBase, cent->lerpOrigin );
	} else {
		VectorCopy( s1->pos.trDelta, vel );
		if ( s1->pos.trType == TR_GRAVITY ) {
			vel[2] -= cgs.gravity * 0.05f;
		}
		VectorScale( vel, 0.05f, step );
		tr = CG_MissileTrace( cent, step );
		VectorSubtract( tr.endpos, cent->currentState.pos.trBase, dir );
		dist = VectorLength( dir ) * ( cg.time - s1->time2 ) / 50.0f;
		VectorNormalize( dir );
		cent->lerpOrigin[0] = s1->pos.trBase[0] + dir[0] * dist;
		cent->lerpOrigin[1] = s1->pos.trBase[1] + dir[1] * dist;
		cent->lerpOrigin[2] = s1->pos.trBase[2] + dir[2] * dist;
	}

	if ( cent->currentState.groundEntityNum <= 0 ) {
		if ( weapon->slip.missileTrailFunc ) {
			weapon->slip.missileTrailFunc( cent, weapon );
		}
	}

	if ( s1->weapon == WP_ROCKET_LAUNCHER ) {
		vec3_t	sparkDir;
		int		d;
		int		r;
		int		i;

		for ( i = 0; i < 1; i++ ) {
			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );
			CG_SlipRocketSpark( cent->lerpOrigin, sparkDir );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );
			CG_SlipRocketSpark( cent->lerpOrigin, sparkDir );

			r = rand() & 255;
			VectorCopy( bytedirs[r], sparkDir );
			d = DotProduct( cent->lerpOrigin, sparkDir );
			if ( d < 0 )
				VectorMA( sparkDir, -2 * d, cent->lerpOrigin, sparkDir );
			VectorNormalize( sparkDir );
			CG_RocketSpark( cent->lerpOrigin, sparkDir, 0 );
			CG_SlipRocketSpark( cent->lerpOrigin, sparkDir );
		}
	}

	if ( cg_dlightLevel.integer >= 2 ) {
		if ( weapon->slip.missileDlight ) {
			CG_AddDLight( cent->lerpOrigin, weapon->slip.missileDlight,
				weapon->slip.missileDlightColor[0], weapon->slip.missileDlightColor[1], weapon->slip.missileDlightColor[2] );
		}
	}

	if ( cg_dlightLevel.integer >= 3 ) {
		if ( weapon->slip.missileDlight2 ) {
			CG_AddDLight( cent->lerpOrigin, weapon->slip.missileDlight2,
				weapon->slip.missileDlightColor2[0], weapon->slip.missileDlightColor2[1], weapon->slip.missileDlightColor2[2] );
		}
	}

	if ( weapon->slip.missileSound ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, cent->currentState.pos.trDelta, weapon->slip.missileSound );
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( cent->lerpOrigin, ent.oldorigin );

	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->slip.missileModel;
	ent.renderfx = weapon->slip.missileRenderfx | RF_NOSHADOW;

	if ( s1->weapon == WP_GRENADE_LAUNCHER ) {
		AnglesToAxis( cent->lerpAngles, ent.axis );
	} else {
		if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
			ent.axis[0][2] = 1;
		}
		AnglesToAxis( cent->lerpAngles, ent.axis );
	}

	CG_AddRefEntityWithPowerups( &ent, s1, TEAM_FREE );
}

/*
===============
CG_Grapple

This is called when the grapple is sitting up against the wall
===============
*/
static void CG_Grapple( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	const weaponInfo_t		*weapon;

	s1 = &cent->currentState;
	if ( s1->weapon > WP_NUM_WEAPONS ) {
		s1->weapon = 0;
	}
	weapon = &cg_weapons[s1->weapon];

	// calculate the axis
	VectorCopy( s1->angles, cent->lerpAngles);

	// Will draw cable if needed
	CG_GrappleTrail ( cent, weapon );

	// create the render entity
	memset (&ent, 0, sizeof(ent));
	VectorCopy( cent->lerpOrigin, ent.origin);
	VectorCopy( cent->lerpOrigin, ent.oldorigin);

	// flicker between two skins
	ent.skinNum = cg.clientFrame & 1;
	ent.hModel = weapon->missileModel;
	ent.renderfx = weapon->missileRenderfx | RF_NOSHADOW;

	// convert direction of travel into axis
	if ( VectorNormalize2( s1->pos.trDelta, ent.axis[0] ) == 0 ) {
		ent.axis[0][2] = 1;
	}

	trap_R_AddRefEntityToScene( &ent );
}

/*
===============
CG_Mover
===============
*/
static void CG_Mover( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;
	entityState_t		*s2;

	s1 = &cent->currentState;
	s2 = &cent->nextState;

	if ( s1->generic1 || s2->generic1 ) {
		VectorCopy( s1->origin, cent->lerpOrigin );
		VectorCopy( s1->angles, cent->lerpAngles );
	}

	// create the render entity
	memset (&ent, 0, sizeof(ent));
	VectorCopy( cent->lerpOrigin, ent.origin);
	VectorCopy( cent->lerpOrigin, ent.oldorigin);
	AnglesToAxis( cent->lerpAngles, ent.axis );

	ent.renderfx = RF_NOSHADOW;

	// flicker between two skins (FIXME?)
	ent.skinNum = ( cg.time >> 6 ) & 1;

	// get the model, either as a bmodel or a modelindex
	if ( s1->solid == SOLID_BMODEL ) {
		ent.hModel = cgs.inlineDrawModel[s1->modelindex];
	} else {
		ent.hModel = cgs.gameModels[s1->modelindex];
	}

	// add to refresh list
	trap_R_AddRefEntityToScene(&ent);

	// add the secondary model
	if ( s1->modelindex2 ) {
		ent.skinNum = 0;
		ent.hModel = cgs.gameModels[s1->modelindex2];
		trap_R_AddRefEntityToScene(&ent);
	}

}

/*
===============
CG_Beam

Also called as an event
===============
*/
void CG_Beam( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;

	s1 = &cent->currentState;

	// create the render entity
	memset (&ent, 0, sizeof(ent));
	VectorCopy( s1->pos.trBase, ent.origin );
	VectorCopy( s1->origin2, ent.oldorigin );
	AxisClear( ent.axis );
	ent.reType = RT_BEAM;

	ent.renderfx = RF_NOSHADOW;

	// add to refresh list
	trap_R_AddRefEntityToScene(&ent);
}


/*
===============
CG_Portal
===============
*/
static void CG_Portal( centity_t *cent ) {
	refEntity_t			ent;
	entityState_t		*s1;

	s1 = &cent->currentState;

	// create the render entity
	memset (&ent, 0, sizeof(ent));
	VectorCopy( cent->lerpOrigin, ent.origin );
	VectorCopy( s1->origin2, ent.oldorigin );
	ByteToDir( s1->eventParm, ent.axis[0] );
	PerpendicularVector( ent.axis[1], ent.axis[0] );

	// negating this tends to get the directions like they want
	// we really should have a camera roll value
	VectorSubtract( vec3_origin, ent.axis[1], ent.axis[1] );

	CrossProduct( ent.axis[0], ent.axis[1], ent.axis[2] );
	ent.reType = RT_PORTALSURFACE;
	ent.oldframe = s1->powerups;
	ent.frame = s1->frame;		// rotation speed
	ent.skinNum = s1->clientNum/256.0 * 360;	// roll offset

	// add to refresh list
	trap_R_AddRefEntityToScene(&ent);
}


/*
=========================
CreateRotationMatrix
=========================
*/
static void CreateRotationMatrix( vec3_t angles, vec3_t matrix[3] ) {
	AngleVectors( angles, matrix[0], matrix[1], matrix[2] );
	VectorInverse( matrix[1] );
}

/*
=========================
TransposeMatrix
=========================
*/
static void TransposeMatrix( vec3_t matrix[3], vec3_t transpose[3] ) {
	int i, j;

	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 3; j++ ) {
			transpose[i][j] = matrix[j][i];
		}
	}
}

/*
=========================
RotatePoint
=========================
*/
static void RotatePoint( vec3_t point, vec3_t matrix[3] ) {
	vec3_t tvec;

	VectorCopy( point, tvec );
	point[0] = DotProduct( matrix[0], tvec );
	point[1] = DotProduct( matrix[1], tvec );
	point[2] = DotProduct( matrix[2], tvec );
}

/*
=========================
CG_AdjustPositionForMover

Also called by client movement prediction code
=========================
*/
void CG_AdjustPositionForMover( const vec3_t in, int moverNum, int fromTime, int toTime, vec3_t out ) {
	centity_t	*cent;
	vec3_t		origin, org, deltaOrigin;
	vec3_t		oldOrigin, oldAngles, angles, deltaAngles;
	vec3_t		org2, move2;
	vec3_t		transpose[3], matrix[3];

	if ( moverNum <= 0 || moverNum >= ENTITYNUM_MAX_NORMAL ) {
		VectorCopy( in, out );
		return;
	}

	cent = &cg_entities[ moverNum ];
	if ( cent->currentState.eType != ET_MOVER ) {
		VectorCopy( in, out );
		return;
	}

	BG_EvaluateTrajectory( &cent->currentState.pos, fromTime, oldOrigin, cgs.gravity );
	BG_EvaluateTrajectory( &cent->currentState.apos, fromTime, oldAngles, cgs.gravity );

	BG_EvaluateTrajectory( &cent->currentState.pos, toTime, origin, cgs.gravity );
	BG_EvaluateTrajectory( &cent->currentState.apos, toTime, angles, cgs.gravity );

	VectorSubtract( origin, oldOrigin, deltaOrigin );
	VectorSubtract( angles, oldAngles, deltaAngles );

	CreateRotationMatrix( deltaAngles, matrix );
	TransposeMatrix( matrix, transpose );

	VectorSubtract( in, origin, org );
	VectorCopy( org, org2 );
	RotatePoint( org2, transpose );
	VectorSubtract( org2, org, move2 );

	VectorAdd( in, deltaOrigin, out );
	VectorAdd( out, move2, out );
}


/*
=============================
CG_InterpolateEntityPosition
=============================
*/
static void CG_InterpolateEntityPosition( centity_t *cent ) {
	vec3_t		current, next;
	float		f;

	// it would be an internal error to find an entity that interpolates without
	// a snapshot ahead of the current one
	if ( cg.nextSnap == NULL ) {
		CG_Error( "CG_InterpolateEntityPosition: cg.nextSnap == NULL" );
	}

	f = cg.frameInterpolation;

	// this will linearize a sine or parabolic curve, but it is important
	// to not extrapolate player positions if more recent data is available
	BG_EvaluateTrajectory( &cent->currentState.pos, cg.snap->serverTime, current, cgs.gravity );
	BG_EvaluateTrajectory( &cent->nextState.pos, cg.nextSnap->serverTime, next, cgs.gravity );

	cent->lerpOrigin[0] = current[0] + f * ( next[0] - current[0] );
	cent->lerpOrigin[1] = current[1] + f * ( next[1] - current[1] );
	cent->lerpOrigin[2] = current[2] + f * ( next[2] - current[2] );

	BG_EvaluateTrajectory( &cent->currentState.apos, cg.snap->serverTime, current, cgs.gravity );
	BG_EvaluateTrajectory( &cent->nextState.apos, cg.nextSnap->serverTime, next, cgs.gravity );

	cent->lerpAngles[0] = LerpAngle( current[0], next[0], f );
	cent->lerpAngles[1] = LerpAngle( current[1], next[1], f );
	cent->lerpAngles[2] = LerpAngle( current[2], next[2], f );

}

/*
===============
CG_CalcEntityLerpPositions

===============
*/
static void CG_CalcEntityLerpPositions( centity_t *cent ) {

	// if this player does not want to see extrapolated players
	if ( !cg_smoothClients.integer ) {
		// make sure the clients use TR_INTERPOLATE
		if ( cent->currentState.number < MAX_CLIENTS ) {
			cent->currentState.pos.trType = TR_INTERPOLATE;
			cent->nextState.pos.trType = TR_INTERPOLATE;
		}
	}

	if ( cent->interpolate && cent->currentState.pos.trType == TR_INTERPOLATE ) {
		CG_InterpolateEntityPosition( cent );
		return;
	}

	// first see if we can interpolate between two snaps for
	// linear extrapolated clients
	if ( cent->interpolate && cent->currentState.pos.trType == TR_LINEAR_STOP &&
											cent->currentState.number < MAX_CLIENTS) {
		CG_InterpolateEntityPosition( cent );
		return;
	}

	// just use the current frame and evaluate as best we can
	if ( cent->currentState.eType == ET_EARTHMISSILE && cent->currentState.weapon == WP_ROCKET_LAUNCHER ) {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity * 0.8f );
		BG_EvaluateTrajectory( &cent->currentState.apos, cg.time, cent->lerpAngles, cgs.gravity * 0.8f );
	} else {
		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin, cgs.gravity );
		BG_EvaluateTrajectory( &cent->currentState.apos, cg.time, cent->lerpAngles, cgs.gravity );
	}

	// adjust for riding a mover if it wasn't rolled into the predicted
	// player state
	if ( cent != &cg.predictedPlayerEntity ) {
		CG_AdjustPositionForMover( cent->lerpOrigin, cent->currentState.groundEntityNum, 
		cg.snap->serverTime, cg.time, cent->lerpOrigin );
	}
}

/*
===============
CG_TeamBase
===============
*/
static void CG_TeamBase( centity_t *cent ) {
	refEntity_t model;

	if ( cgs.gametype == GT_CTF ) {
		// show the flag base
		memset(&model, 0, sizeof(model));
		model.reType = RT_MODEL;
		VectorCopy( cent->lerpOrigin, model.lightingOrigin );
		VectorCopy( cent->lerpOrigin, model.origin );
		AnglesToAxis( cent->currentState.angles, model.axis );
		if ( cent->currentState.modelindex == TEAM_RED ) {
			model.hModel = cgs.media.redFlagBaseModel;
		}
		else if ( cent->currentState.modelindex == TEAM_BLUE ) {
			model.hModel = cgs.media.blueFlagBaseModel;
		}
		else {
			model.hModel = cgs.media.neutralFlagBaseModel;
		}
		trap_R_AddRefEntityToScene( &model );
	}
}

/*
===============
CG_AddCEntity

===============
*/
static void CG_AddCEntity( centity_t *cent ) {
	centity_t		*pcent = &cg.predictedPlayerEntity;
	clientInfo_t	*ci = &cgs.clientinfo[pcent->currentState.clientNum];

	// event-only entities will have been dealt with already
	if ( cent->currentState.eType >= ET_EVENTS ) {
		return;
	}

	// calculate the current origin
	CG_CalcEntityLerpPositions( cent );

	// add automatic effects
	CG_EntityEffects( cent );

	switch ( cent->currentState.eType ) {
	default:
		CG_Error( "Bad entity type: %i\n", cent->currentState.eType );
		break;
	case ET_EARTH_SHOOTER:
	case ET_DOOM_SHOOTER:
	case ET_SLIPGATE_SHOOTER:
	case ET_STROGG_SHOOTER:
	case ET_SHOOTER:
	case ET_SHOOTER2:
		CG_Shooter( cent );
		CG_CheckBurstFire( cent, -1 );
		break;
	case ET_INVISIBLE:
		if ( ( cent->currentState.eFlags & EF_DEAD ) && cent->currentState.number == cent->currentState.clientNum ) {
			CG_Invisible( cent );
		}
		break;
	case ET_PUSH_TRIGGER:
	case ET_TELEPORT_TRIGGER:
		break;
	case ET_GENERAL:
		CG_General( cent );
		break;
	case ET_PLAYER:
		CG_Player( cent );
		CG_CheckBurstFire( cent, cent->currentState.clientNum );
		break;
	case ET_ITEM:
		if ( cgs.dmflags & DF_INFINITE_AMMO ) {
			gitem_t *item = &bg_itemlist[ cent->currentState.modelindex ];
			if ( item->giType == IT_AMMO ) {
				break;
			}
		}
		if ( cgs.dmflags & DF_FULLY_LOADED ) {
			gitem_t *item = &bg_itemlist[ cent->currentState.modelindex ];
			if ( item->giType != IT_TEAM && item->giType != 10 && item->giType != IT_PERSISTANT_POWERUP ) {
				break;
			}
		}
		switch ( ci->playerClass ) {
		case CLASS_EARTH:
			CG_ItemEarth( cent );
			break;
		case CLASS_DOOM:
			CG_ItemDoom( cent );
			break;
		case CLASS_SLIPGATE:
			CG_ItemSlipgate( cent );
			break;
		case CLASS_STROGG:
			CG_ItemStrogg( cent );
			break;
		default:
			CG_Item( cent );
			break;
		}
		break;
	case ET_DOOMMISSILE:
		if ( cent->currentState.pos.trType == TR_INTERPOLATE ) {
			break;
		}
		CG_DoomMissile( cent );
		break;
	case ET_STROGGMISSILE:
		if ( cent->currentState.pos.trType == TR_INTERPOLATE ) {
			break;
		}
		CG_StroggMissile( cent );
		break;
	case ET_SLIPGATEMISSILE:
		if ( cent->currentState.pos.trType == TR_INTERPOLATE ) {
			break;
		}
		CG_SlipgateMissile( cent );
		break;
	case ET_EARTHMISSILE:
		if ( cent->currentState.pos.trType == TR_INTERPOLATE ) {
			break;
		}
		CG_EarthMissile( cent );
		break;
	case ET_VENGEANCEMISSILE:
		CG_VengeanceMissile( cent );
		break;
	case ET_MISSILE:
		if ( cent->currentState.pos.trType == TR_INTERPOLATE ) {
			break;
		}
		CG_Missile( cent );
		break;
	case ET_MOVER:
		CG_Mover( cent );
		break;
	case ET_BREAKABLE:
		CG_Mover( cent );
		break;
	case ET_EXPLODEBARREL:
		CG_Mover( cent );
		break;
	case ET_GENERICMISSILE1:
		CG_GenericMissile1( cent );
		break;
	case ET_BEAM:
		CG_Beam( cent );
		break;
	case ET_PORTAL:
		CG_Portal( cent );
		break;
	case ET_SPEAKER:
		CG_Speaker( cent );
		break;
	case ET_GRAPPLE:
		CG_Grapple( cent );
		break;
	case ET_TEAM:
		CG_TeamBase( cent );
		break;
	}
}

/*
===============
CG_AddPacketEntities

===============
*/
void CG_AddPacketEntities( void ) {
	int					num;
	centity_t			*cent;
	playerState_t		*ps;

	// set cg.frameInterpolation
	if ( cg.nextSnap ) {
		int		delta;

		delta = (cg.nextSnap->serverTime - cg.snap->serverTime);
		if ( delta == 0 ) {
			cg.frameInterpolation = 0;
		} else {
			cg.frameInterpolation = (float)( cg.time - cg.snap->serverTime ) / delta;
		}
	} else {
		cg.frameInterpolation = 0;	// actually, it should never be used, because 
									// no entities should be marked as interpolating
	}

	// the auto-rotating items will all have the same axis
	cg.autoAngles[0] = 0;
	cg.autoAngles[1] = ( cg.time & 2047 ) * 360 / 2048.0;
	cg.autoAngles[2] = 0;

	cg.autoAnglesFast[0] = 0;
	cg.autoAnglesFast[1] = ( cg.time & 1023 ) * 360 / 1024.0f;
	cg.autoAnglesFast[2] = 0;

	cg.autoAnglesSlow[0] = 0;
	cg.autoAnglesSlow[1] = ( cg.time & 4095 ) * 360 / 4096.0f;
	cg.autoAnglesSlow[2] = 0;

	AnglesToAxis( cg.autoAngles, cg.autoAxis );
	AnglesToAxis( cg.autoAnglesFast, cg.autoAxisFast );
	AnglesToAxis( cg.autoAnglesSlow, cg.autoAxisSlow );

	// generate and add the entity from the playerstate
	ps = &cg.predictedPlayerState;
	BG_PlayerStateToEntityState( ps, &cg.predictedPlayerEntity.currentState, qfalse );
	CG_AddCEntity( &cg.predictedPlayerEntity );

	// lerp the non-predicted value for lightning gun origins
	CG_CalcEntityLerpPositions( &cg_entities[ cg.snap->ps.clientNum ] );

	// add each entity sent over by the server
	for ( num = 0 ; num < cg.snap->numEntities ; num++ ) {
		cent = &cg_entities[ cg.snap->entities[ num ].number ];
		CG_AddCEntity( cent );
	}
}
