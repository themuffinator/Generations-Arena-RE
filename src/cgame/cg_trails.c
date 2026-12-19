#include "cg_local.h"

#define MAX_TRAILJUNCS	4096
#define MAX_TRAILVERTS	2048

typedef struct trailJunc_s {
	struct trailJunc_s *nextGlobal, *prevGlobal;
	struct trailJunc_s *nextJunc;
	struct trailJunc_s *nextHead, *prevHead;

	qboolean inuse, freed;
	int ownerIndex;
	qhandle_t shader;

	int sType;
	int flags;
	float sTex;
	vec3_t pos;
	int spawnTime, endTime;
	float alphaStart, alphaEnd;
	vec3_t colorStart, colorEnd;
	float widthStart, widthEnd;

	float alpha;
	float width;
	vec3_t color;
} trailJunc_t;

static trailJunc_t trailJuncs[MAX_TRAILJUNCS];
static trailJunc_t *freeTrails, *activeTrails;
static trailJunc_t *headTrails;

static qboolean initTrails = qfalse;
static int numTrailsInuse;

static polyVert_t verts[MAX_TRAILVERTS];
static polyVert_t triVerts[MAX_TRAILVERTS * 3];
static vec3_t vforward, vright, vup;

static void CG_KillTrail( trailJunc_t *t );

/*
===============
CG_InitTrails
===============
*/
void CG_InitTrails( void ) {
	int i;

	memset( trailJuncs, 0, sizeof( trailJuncs ) );
	freeTrails = trailJuncs;
	activeTrails = NULL;
	headTrails = NULL;

	for ( i = 0; i < MAX_TRAILJUNCS; i++ ) {
		trailJuncs[i].nextGlobal = &trailJuncs[i + 1];

		if ( i > 0 ) {
			trailJuncs[i].prevGlobal = &trailJuncs[i - 1];
		} else {
			trailJuncs[i].prevGlobal = NULL;
		}

		trailJuncs[i].inuse = qfalse;
	}
	trailJuncs[MAX_TRAILJUNCS - 1].nextGlobal = NULL;

	initTrails = qtrue;
	numTrailsInuse = 0;
}

/*
===============
CG_SpawnTrailJunc
===============
*/
static trailJunc_t *CG_SpawnTrailJunc( trailJunc_t *headJunc ) {
	trailJunc_t *j;

	if ( !freeTrails ) {
		return NULL;
	}

	if ( cg_paused.integer ) {
		return NULL;
	}

	// select the first free trail, and remove it from the list
	j = freeTrails;
	freeTrails = j->nextGlobal;
	if ( freeTrails )
		freeTrails->prevGlobal = NULL;

	j->nextGlobal = activeTrails;
	if ( activeTrails )
		activeTrails->prevGlobal = j;
	activeTrails = j;
	j->prevGlobal = NULL;
	j->inuse = qtrue;
	j->freed = qfalse;

	// if this owner has a headJunc, add us to the start
	if ( headJunc ) {
		// remove the headJunc from the list of heads
		if ( headJunc == headTrails ) {
			headTrails = headJunc->nextHead;
			if ( headTrails )
				headTrails->prevHead = NULL;
		} else {
			if ( headJunc->nextHead )
				headJunc->nextHead->prevHead = headJunc->prevHead;
			if ( headJunc->prevHead )
				headJunc->prevHead->nextHead = headJunc->nextHead;
		}
		headJunc->prevHead = NULL;
		headJunc->nextHead = NULL;
	}
	// make us the headTrail
	if ( headTrails )
		headTrails->prevHead = j;
	j->nextHead = headTrails;
	j->prevHead = NULL;
	headTrails = j;

	j->nextJunc = headJunc; // if headJunc is NULL, then we'll just be the end of the list

	numTrailsInuse++;

	return j;
}

/*
===============
CG_AddTrailJunc
===============
*/
int CG_AddTrailJunc( int headJuncIndex, qhandle_t shader, int spawnTime, int sType, vec3_t pos, int trailLife, float alphaStart, float alphaEnd, float startWidth, float endWidth, int flags, vec3_t colorStart, vec3_t colorEnd, float sRatio, float animSpeed ) {
	trailJunc_t *j, *headJunc;

	if ( headJuncIndex > 0 ) {
		headJunc = &trailJuncs[headJuncIndex - 1];

		if ( !headJunc->inuse ) {
			headJunc = NULL;
		}
	} else {
		headJunc = NULL;
	}

	j = CG_SpawnTrailJunc( headJunc );
	if ( !j ) {
		return 0;
	}

	if ( alphaStart > 1.0 ) {
		alphaStart = 1.0;
	}
	if ( alphaStart < 0.0 ) {
		alphaStart = 0.0;
	}
	if ( alphaEnd > 1.0 ) {
		alphaEnd = 1.0;
	}
	if ( alphaEnd < 0.0 ) {
		alphaEnd = 0.0;
	}

	// setup the trail junction
	j->shader = shader;
	j->sType = sType;
	VectorCopy( pos, j->pos );
	j->flags = flags;

	j->spawnTime = spawnTime;
	j->endTime = spawnTime + trailLife;

	VectorCopy( colorStart, j->colorStart );
	VectorCopy( colorEnd, j->colorEnd );

	j->alphaStart = alphaStart;
	j->alphaEnd = alphaEnd;

	j->widthStart = startWidth;
	j->widthEnd = endWidth;

	if ( sType == STYPE_REPEAT ) {
		if ( headJunc ) {
			j->sTex = headJunc->sTex + ( ( Distance( headJunc->pos, pos ) / sRatio ) / j->widthEnd );
		} else {
			j->sTex = ( animSpeed * ( 1.0 - ( (float)( cg.time % 1000 ) / 1000.0 ) ) ) / ( sRatio );
		}
	}

	return ( (int)( j - trailJuncs ) + 1 );
}

/*
===============
CG_AddSparkJunc
===============
*/
int CG_AddSparkJunc( int headJuncIndex, qhandle_t shader, vec3_t pos, int trailLife, float alphaStart, float alphaEnd, float startWidth, float endWidth ) {
	trailJunc_t *j, *headJunc;

	if ( headJuncIndex > 0 ) {
		headJunc = &trailJuncs[headJuncIndex - 1];

		if ( !headJunc->inuse ) {
			headJunc = NULL;
		}
	} else {
		headJunc = NULL;
	}

	j = CG_SpawnTrailJunc( headJunc );
	if ( !j ) {
		return 0;
	}

	// setup the trail junction
	j->shader = shader;
	j->sType = STYPE_STRETCH;
	VectorCopy( pos, j->pos );
	j->flags = TJFL_NOCULL;

	j->spawnTime = cg.time;
	j->endTime = cg.time + trailLife;

	j->colorStart[0] = 1.0;
	j->colorStart[1] = 0.8 + 0.2 * alphaStart;
	j->colorStart[2] = 0.4 + 0.4 * alphaStart;

	j->colorEnd[0] = 1.0;
	j->colorEnd[1] = 0.8 + 0.2 * alphaEnd;
	j->colorEnd[2] = 0.4 + 0.4 * alphaEnd;

	j->alphaStart = alphaStart * 2;
	j->alphaEnd = alphaEnd * 2;

	j->widthStart = startWidth;
	j->widthEnd = endWidth;

	return ( (int)( j - trailJuncs ) + 1 );
}

/*
===============
CG_AddSmokeJunc
===============
*/
int CG_AddSmokeJunc( int headJuncIndex, qhandle_t shader, vec3_t pos, int trailLife, float alpha, float startWidth, float endWidth ) {
	trailJunc_t *j, *headJunc;

	if ( headJuncIndex > 0 ) {
		headJunc = &trailJuncs[headJuncIndex - 1];

		if ( !headJunc->inuse ) {
			headJunc = NULL;
		}
	} else {
		headJunc = NULL;
	}

	j = CG_SpawnTrailJunc( headJunc );
	if ( !j ) {
		return 0;
	}

	// setup the trail junction
	j->shader = shader;
	j->sType = STYPE_REPEAT;
	VectorCopy( pos, j->pos );
	j->flags = TJFL_FADEIN;

	j->spawnTime = cg.time;
	j->endTime = cg.time + trailLife;

	j->colorStart[0] = 0.0;
	j->colorStart[1] = 0.0;
	j->colorStart[2] = 0.0;

	j->colorEnd[0] = 0.0;
	j->colorEnd[1] = 0.0;
	j->colorEnd[2] = 0.0;

	j->alphaStart = alpha;
	j->alphaEnd = 0.0;

	j->widthStart = startWidth;
	j->widthEnd = endWidth;

	if ( headJunc ) {
		j->sTex = headJunc->sTex + ( ( Distance( headJunc->pos, pos ) / 4.0 ) / j->widthEnd );
	} else {
		j->sTex = 0;
		j->alphaStart = 0;
		j->alphaEnd = 0;
	}

	return ( (int)( j - trailJuncs ) + 1 );
}

/*
===============
CG_FreeTrailJunc
===============
*/
static void CG_FreeTrailJunc( trailJunc_t *junc ) {
	// kill any juncs after us, so they aren't left hanging
	if ( junc->nextJunc )
		CG_KillTrail( junc );

	// make it non-active
	junc->inuse = qfalse;
	junc->freed = qtrue;
	if ( junc->nextGlobal )
		junc->nextGlobal->prevGlobal = junc->prevGlobal;
	if ( junc->prevGlobal )
		junc->prevGlobal->nextGlobal = junc->nextGlobal;
	if ( junc == activeTrails )
		activeTrails = junc->nextGlobal;

	// if it's a head, remove it
	if ( junc == headTrails )
		headTrails = junc->nextHead;
	if ( junc->nextHead )
		junc->nextHead->prevHead = junc->prevHead;
	if ( junc->prevHead )
		junc->prevHead->nextHead = junc->nextHead;
	junc->nextHead = NULL;
	junc->prevHead = NULL;

	// stick it in the free list
	junc->prevGlobal = NULL;
	junc->nextGlobal = freeTrails;
	if ( freeTrails )
		freeTrails->prevGlobal = junc;
	freeTrails = junc;

	numTrailsInuse--;
}

/*
===============
CG_KillTrail
===============
*/
static void CG_KillTrail( trailJunc_t *t ) {
	trailJunc_t *next;

	next = t->nextJunc;
	t->nextJunc = NULL;
	if ( next ) {
		CG_FreeTrailJunc( next );
	}
}

/*
===============
CG_AddTrailToScene
===============
*/
static void CG_AddTrailToScene( trailJunc_t *trail, int iteration, int numJuncs ) {
	int k, i, l, numOutSP;
	float s, total;
	trailJunc_t *j, *jNext;
	vec3_t p, vProj, vDir;
	int numVerts;
	vec3_t vView, vClose;
	float dist, alpha;
	polyVert_t mid;
	vec4_t midColor;

	total = 0;
	s = 0;

	// add spark shader at head position
	if ( trail->flags & TJFL_SPARKHEADFLARE ) {
		j = trail;
		VectorCopy( j->pos, p );
		VectorMA( p, -j->width * 2, vup, p );
		VectorMA( p, -j->width * 2, vright, p );
		VectorCopy( p, verts[0].xyz );
		verts[0].st[0] = 0;
		verts[0].st[1] = 0;
		verts[0].modulate[0] = 255;
		verts[0].modulate[1] = 255;
		verts[0].modulate[2] = 255;
		verts[0].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		VectorCopy( j->pos, p );
		VectorMA( p, -j->width * 2, vup, p );
		VectorMA( p, j->width * 2, vright, p );
		VectorCopy( p, verts[1].xyz );
		verts[1].st[0] = 0;
		verts[1].st[1] = 1;
		verts[1].modulate[0] = 255;
		verts[1].modulate[1] = 255;
		verts[1].modulate[2] = 255;
		verts[1].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		VectorCopy( j->pos, p );
		VectorMA( p, j->width * 2, vup, p );
		VectorMA( p, j->width * 2, vright, p );
		VectorCopy( p, verts[2].xyz );
		verts[2].st[0] = 1;
		verts[2].st[1] = 1;
		verts[2].modulate[0] = 255;
		verts[2].modulate[1] = 255;
		verts[2].modulate[2] = 255;
		verts[2].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		VectorCopy( j->pos, p );
		VectorMA( p, j->width * 2, vup, p );
		VectorMA( p, -j->width * 2, vright, p );
		VectorCopy( p, verts[3].xyz );
		verts[3].st[0] = 1;
		verts[3].st[1] = 0;
		verts[3].modulate[0] = 255;
		verts[3].modulate[1] = 255;
		verts[3].modulate[2] = 255;
		verts[3].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		trap_R_AddPolyToScene( cgs.media.tracerShader, 4, verts );
	}

	if ( !numJuncs ) {
		// first count the number of juncs in the trail
		j = trail;
		numJuncs = 0;
		total = 0;
		while ( j ) {
			numJuncs++;

			// kill this junc if out of date
			if ( !j->inuse && j->nextJunc && !j->nextJunc->inuse ) {
				CG_KillTrail( j );
			} else if ( j->nextJunc && j->nextJunc->freed ) {
				j->nextJunc = NULL;
			}

			if ( j->nextJunc ) {
				total += BG_Distance( j->nextJunc->pos, j->pos );
			}

			j = j->nextJunc;
		}
	}

	if ( numJuncs < 2 ) {
		return;
	}

	if ( trail->sType == STYPE_STRETCH ) {
		s = 0.05;
	} else if ( trail->sType == STYPE_REPEAT ) {
		s = trail->sTex;
	}

	// now build the list of verts
	j = trail;
	jNext = j->nextJunc;
	numVerts = 0;
	while ( jNext ) {
		VectorSubtract( jNext->pos, j->pos, vDir );
		BG_CalcNormal( cg.refdef.vieworg, j->pos, jNext->pos, vProj );

		if ( j->flags & TJFL_CROSSOVER ) {
			if ( iteration > 0 ) {
				BG_ProjectPointOnLine( cg.refdef.vieworg, j->pos, jNext->pos, vClose );
				VectorSubtract( cg.refdef.vieworg, vClose, vView );
				VectorNormalize( vView );
				if ( iteration == 1 ) {
					VectorMA( vProj, 0.3, vView, vProj );
				} else {
					VectorMA( vProj, -0.3, vView, vProj );
				}
				VectorNormalize( vProj );
			}
		} else if ( !( j->flags & TJFL_NOCULL ) && ( j->widthEnd > 4 || jNext->widthEnd > 4 ) ) {
				BG_ProjectPointOnLine( cg.refdef.vieworg, j->pos, jNext->pos, vClose );
				dist = Distance( vClose, cg.refdef.vieworg );
				if ( dist < 256 ) {
					if ( dist < 64 ) {
						alpha = 0;
					} else {
						alpha = ( dist - 64 ) / 256;
					}
					if ( alpha < j->alpha ) {
						j->alpha = alpha;
					}
					if ( alpha < jNext->alpha ) {
						jNext->alpha = alpha;
					}
				}
			}

		VectorMA( j->pos, 0.5 * j->width, vProj, p );
		VectorCopy( p, verts[numVerts].xyz );
		verts[numVerts].st[0] = s;
		verts[numVerts].st[1] = 1.0;
		for ( i = 0; i < 3; i++ )
			verts[numVerts].modulate[i] = (unsigned char)( j->color[i] * 255.0 );
		verts[numVerts].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		if ( j != trail ) {
			VectorAdd( verts[numVerts].xyz, verts[numVerts - 1].xyz, verts[numVerts].xyz );
			VectorScale( verts[numVerts].xyz, 0.5, verts[numVerts].xyz );
			VectorCopy( verts[numVerts].xyz, verts[numVerts - 1].xyz );
		} else if ( j->flags & TJFL_FADEIN ) {
			verts[numVerts].modulate[3] = 0;
		}
		numVerts++;

		VectorMA( p, -1.0 * j->width, vProj, p );
		VectorCopy( p, verts[numVerts].xyz );
		verts[numVerts].st[0] = s;
		verts[numVerts].st[1] = 0.0;
		for ( i = 0; i < 3; i++ )
			verts[numVerts].modulate[i] = (unsigned char)( j->color[i] * 255.0 );
		verts[numVerts].modulate[3] = (unsigned char)( j->alpha * 255.0 );

		if ( j != trail ) {
			VectorAdd( verts[numVerts].xyz, verts[numVerts - 3].xyz, verts[numVerts].xyz );
			VectorScale( verts[numVerts].xyz, 0.5, verts[numVerts].xyz );
			VectorCopy( verts[numVerts].xyz, verts[numVerts - 3].xyz );
		} else if ( j->flags & TJFL_FADEIN ) {
			verts[numVerts].modulate[3] = 0;
		}
		numVerts++;

		if ( trail->sType == STYPE_REPEAT ) {
			s = jNext->sTex;
		} else {
			s += BG_Distance( j->pos, jNext->pos ) / total;
			if ( s > 1.0 ) {
				s = 1.0;
			}
		}

		VectorMA( jNext->pos, -0.5 * jNext->width, vProj, p );
		VectorCopy( p, verts[numVerts].xyz );
		verts[numVerts].st[0] = s;
		verts[numVerts].st[1] = 0.0;
		for ( i = 0; i < 3; i++ )
			verts[numVerts].modulate[i] = (unsigned char)( jNext->color[i] * 255.0 );
		verts[numVerts].modulate[3] = (unsigned char)( jNext->alpha * 255.0 );
		numVerts++;

		VectorMA( p, jNext->width, vProj, p );
		VectorCopy( p, verts[numVerts].xyz );
		verts[numVerts].st[0] = s;
		verts[numVerts].st[1] = 1.0;
		for ( i = 0; i < 3; i++ )
			verts[numVerts].modulate[i] = (unsigned char)( jNext->color[i] * 255.0 );
		verts[numVerts].modulate[3] = (unsigned char)( jNext->alpha * 255.0 );
		numVerts++;

		if ( numVerts + 4 > MAX_TRAILVERTS ) {
			break;
		}

		j = jNext;
		jNext = j->nextJunc;
	}

	if ( trail->flags & TJFL_FIXDISTORT ) {
		for ( numOutSP = i = 0; i < numVerts; i += 4 ) {
			VectorCopy( verts[i].xyz, mid.xyz );
			mid.st[0] = verts[i].st[0];
			mid.st[1] = verts[i].st[1];
			for ( l = 0; l < 4; l++ ) {
				midColor[l] = (float)verts[i].modulate[l];
			}
			for ( k = 1; k < 4; k++ ) {
				VectorAdd( verts[i + k].xyz, mid.xyz, mid.xyz );
				mid.st[0] += verts[i + k].st[0];
				mid.st[1] += verts[i + k].st[1];
				for ( l = 0; l < 4; l++ ) {
					midColor[l] += (float)verts[i + k].modulate[l];
				}
			}
			VectorScale( mid.xyz, 0.25, mid.xyz );
			mid.st[0] *= 0.25;
			mid.st[1] *= 0.25;
			for ( l = 0; l < 4; l++ ) {
				mid.modulate[l] = (unsigned char)( midColor[l] / 4.0 );
			}

			for ( k = 0; k < 4; k++ ) {
				triVerts[numOutSP++] = verts[i + k];
				triVerts[numOutSP++] = mid;
				if ( k < 3 ) {
					triVerts[numOutSP++] = verts[i + k + 1];
				} else {
					triVerts[numOutSP++] = verts[i];
				}
			}
		}

		if ( !( trail->flags & TJFL_NOPOLYMERGE ) ) {
			trap_R_AddPolysToScene( trail->shader, 3, &triVerts[0], numOutSP / 3 );
		} else {
			int k;
			for ( k = 0; k < numOutSP / 3; k++ ) {
				trap_R_AddPolyToScene( trail->shader, 3, &triVerts[k * 3] );
			}
		}
	} else {
		if ( !( trail->flags & TJFL_NOPOLYMERGE ) ) {
			trap_R_AddPolysToScene( trail->shader, 4, &verts[0], numVerts / 4 );
		} else {
			int k;
			for ( k = 0; k < numVerts / 4; k++ ) {
				trap_R_AddPolyToScene( trail->shader, 4, &verts[k * 4] );
			}
		}
	}

	if ( trail->flags & TJFL_CROSSOVER ) {
		if ( iteration < 2 ) {
			CG_AddTrailToScene( trail, iteration + 1, numJuncs );
		}
	}
}

/*
===============
CG_AddTrails
===============
*/
void CG_AddTrails( void ) {
	float lifeFrac;
	trailJunc_t *j, *jNext;

	if ( !initTrails ) {
		CG_InitTrails();
	}

	VectorCopy( cg.refdef.viewaxis[0], vforward );
	VectorCopy( cg.refdef.viewaxis[1], vright );
	VectorCopy( cg.refdef.viewaxis[2], vup );

	// update the settings for each junc
	j = activeTrails;
	while ( j ) {
		lifeFrac = (float)( cg.time - j->spawnTime ) / (float)( j->endTime - j->spawnTime );
		if ( lifeFrac >= 1.0 ) {
			j->inuse = qfalse;
			j->width = j->widthEnd;
			j->alpha = j->alphaEnd;
			if ( j->alpha > 1.0 ) {
				j->alpha = 1.0;
			} else if ( j->alpha < 0.0 ) {
				j->alpha = 0.0;
			}
			VectorCopy( j->colorEnd, j->color );
		} else {
			j->width = j->widthStart + ( j->widthEnd - j->widthStart ) * lifeFrac;
			j->alpha = j->alphaStart + ( j->alphaEnd - j->alphaStart ) * lifeFrac;
			if ( j->alpha > 1.0 ) {
				j->alpha = 1.0;
			} else if ( j->alpha < 0.0 ) {
				j->alpha = 0.0;
			}
			VectorSubtract( j->colorEnd, j->colorStart, j->color );
			VectorMA( j->colorStart, lifeFrac, j->color, j->color );
		}

		j = j->nextGlobal;
	}

	// draw the trailHeads
	j = headTrails;
	while ( j ) {
		jNext = j->nextHead;
		if ( !j->inuse ) {
			CG_FreeTrailJunc( j );
		} else {
			CG_AddTrailToScene( j, 0, 0 );
		}
		j = jNext;
	}
}
