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
// ui_players.c

#include "ui_local.h"


#define UI_TIMER_GESTURE		2300
#define UI_TIMER_JUMP			1000
#define UI_TIMER_LAND			130
#define UI_TIMER_WEAPON_SWITCH	300
#define UI_TIMER_ATTACK			500
#define	UI_TIMER_MUZZLE_FLASH	20
#define	UI_TIMER_WEAPON_DELAY	250

#define JUMP_HEIGHT				56

#define SWINGSPEED				0.3f

#define SPIN_SPEED				0.9f
#define COAST_TIME				1000

#define MAX_IDLE_ANIMS			10

#define MODELSPIN_ROTATE_LEFT	"menu/uie_art/rotate_left"
#define MODELSPIN_ROTATE_LEFT1	"menu/uie_art/rotate_left1"
#define MODELSPIN_ROTATE_RIGHT	"menu/uie_art/rotate_right"
#define MODELSPIN_ROTATE_RIGHT1	"menu/uie_art/rotate_right1"
#define MODELSPIN_ROTATE_STOP	"menu/uie_art/rotate_stop"
#define MODELSPIN_ROTATE_STOP1	"menu/uie_art/rotate_stop1"
#define MODELSPIN_ROTATE_PAUSE	"menu/uie_art/rotate_pause"
#define MODELSPIN_ROTATE_PAUSE1	"menu/uie_art/rotate_pause1"

static qboolean		s_sfxCached = qfalse;
static int			s_teammodel = MODELTYPE_DM;
static qboolean		s_crashInit = qtrue;
static int			s_crashFrames = 3;

typedef struct {
	sfxHandle_t	taunt;
	sfxHandle_t	pain;
	sfxHandle_t	jump;
	sfxHandle_t	land;
	sfxHandle_t	death[3];
	sfxHandle_t	weaponChange;
	int			footstepType;
	sfxHandle_t	footsteps[4];
} playerSounds_t;

typedef struct {
	sfxHandle_t	fire[MAX_WEAPONS][4];
	sfxHandle_t	hum[MAX_WEAPONS];
} weaponSounds_t;

static weaponSounds_t	s_weaponSounds;
static playerSounds_t	s_playerSounds;
static int			dp_realtime;
static float		jumpHeight;
static int			s_timedAnim;
static qboolean		s_crashDetected;
static float		s_tubeTime;

static const char *footstep_names[] = {
	"step",
	"boot",
	"flesh",
	"mech",
	"energy",
	"clank",
	"splash"
};

static char s_modelBuf[MAX_QPATH];
static char s_skinBuf[MAX_QPATH];

static void UI_PlayerInfo_SetWeapon( playerInfo_t *pi, weapon_t weaponNum );
static void UIE_PlayerInfo_LoadModel( model_t *m );
static int UIE_PlayerInfo_FireDelay( playerInfo_t *pi );


/*
===============
UIE_PlayerInfo_Cache
===============
*/
void UIE_PlayerInfo_Cache( void ) {
	memset( &s_weaponSounds, 0, sizeof( s_weaponSounds ) );

	s_weaponSounds.fire[WP_GAUNTLET][0] = trap_S_RegisterSound( "sound/weapons/melee/fstatck.wav", qfalse );

	s_weaponSounds.fire[WP_MACHINEGUN][0] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf1b.wav", qfalse );
	s_weaponSounds.fire[WP_MACHINEGUN][1] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf2b.wav", qfalse );
	s_weaponSounds.fire[WP_MACHINEGUN][2] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf3b.wav", qfalse );
	s_weaponSounds.fire[WP_MACHINEGUN][3] = trap_S_RegisterSound( "sound/weapons/machinegun/machgf4b.wav", qfalse );

	s_weaponSounds.fire[WP_SHOTGUN][0] = trap_S_RegisterSound( "sound/weapons/shotgun/sshotf1b.wav", qfalse );
	s_weaponSounds.fire[WP_GRENADE_LAUNCHER][0] = trap_S_RegisterSound( "sound/weapons/grenade/grenlf1a.wav", qfalse );
	s_weaponSounds.fire[WP_ROCKET_LAUNCHER][0] = trap_S_RegisterSound( "sound/weapons/rocket/rocklf1a.wav", qfalse );
	s_weaponSounds.fire[WP_LIGHTNING][0] = trap_S_RegisterSound( "sound/weapons/lightning/lg_fire.wav", qfalse );
	s_weaponSounds.fire[WP_RAILGUN][0] = trap_S_RegisterSound( "sound/weapons/railgun/railgf1a.wav", qfalse );
	s_weaponSounds.fire[WP_PLASMAGUN][0] = trap_S_RegisterSound( "sound/weapons/plasma/hyprbf1a.wav", qfalse );
	s_weaponSounds.fire[WP_BFG][0] = trap_S_RegisterSound( "sound/weapons/bfg/bfg_fire.wav", qfalse );
	s_weaponSounds.fire[WP_GRAPPLING_HOOK][0] = trap_S_RegisterSound( "sound/cctf/grapple/grapple_fire.wav", qfalse );

	s_weaponSounds.fire[WP_NAILGUN][0] = trap_S_RegisterSound( "sound/cctf/nailgun/nailgun_fire1.wav", qfalse );
	s_weaponSounds.fire[WP_NAILGUN][1] = trap_S_RegisterSound( "sound/cctf/nailgun/nailgun_fire2.wav", qfalse );
	s_weaponSounds.fire[WP_NAILGUN][2] = trap_S_RegisterSound( "sound/cctf/nailgun/nailgun_fire3.wav", qfalse );
	s_weaponSounds.fire[WP_NAILGUN][3] = trap_S_RegisterSound( "sound/cctf/nailgun/nailgun_fire4.wav", qfalse );

	s_weaponSounds.hum[WP_LIGHTNING] = trap_S_RegisterSound( "sound/weapons/lightning/lg_hum.wav", qfalse );
	s_weaponSounds.hum[WP_GAUNTLET] = trap_S_RegisterSound( "sound/weapons/melee/fstrun.wav", qfalse );
	s_weaponSounds.hum[WP_GRAPPLING_HOOK] = trap_S_RegisterSound( "sound/cctf/grapple/grapple_hum.wav", qfalse );

	s_sfxCached = qtrue;
}


/*
===============
UIE_PlayerInfo_PlayWeaponFireSound
===============
*/
static void UIE_PlayerInfo_PlayWeaponFireSound( playerInfo_t *pi ) {
	int weapon;
	int idx;

	weapon = pi->weapon;
	pi->muzzleFlashTime = dp_realtime + UI_TIMER_MUZZLE_FLASH;
	if ( weapon == WP_GAUNTLET )
		pi->muzzleFlashTime += 40;

	if ( !uie_s_animsfx.integer ) {
		return;
	}

	if ( weapon == WP_LIGHTNING ) {
		if ( pi->humTimer > 0 ) {
			return;
		}
		pi->humTimer = 1;
	}

	idx = 0;
	if ( weapon == WP_MACHINEGUN ) {
		idx = rand() & 3;
	}

	trap_S_StartLocalSound( s_weaponSounds.fire[weapon][idx], CHAN_WEAPON );
}


/*
===============
UIE_PlayerInfo_PlayAnimSound
===============
*/
static void UIE_PlayerInfo_PlayAnimSound( int torsoAnim, int legsAnim ) {
	sfxHandle_t sfx;
	int channel;

	if ( !uie_s_animsfx.integer ) {
		return;
	}

	sfx = 0;
	channel = CHAN_VOICE;
	switch ( torsoAnim ) {
	case TORSO_GESTURE:
		sfx = s_playerSounds.taunt;
		break;
	case BOTH_DEATH1:
		sfx = s_playerSounds.death[0];
		break;
	case BOTH_DEATH2:
		sfx = s_playerSounds.death[1];
		break;
	case BOTH_DEATH3:
		sfx = s_playerSounds.death[2];
		break;
	case TORSO_DROP:
		sfx = s_playerSounds.weaponChange;
		channel = CHAN_BODY;
		break;
	}
	if ( sfx ) {
		trap_S_StartLocalSound( sfx, channel );
	}

	sfx = 0;
	switch ( legsAnim ) {
	case LEGS_JUMP:
		sfx = s_playerSounds.jump;
		break;
	case LEGS_LAND:
		sfx = s_playerSounds.land;
		break;
	}
	if ( sfx ) {
		trap_S_StartLocalSound( sfx, CHAN_BODY );
	}
}


/*
===============
UIE_PlayerInfo_CheckFootsteps
===============
*/
static void UIE_PlayerInfo_CheckFootsteps( playerInfo_t *pi ) {
	int oldFrame;
	int frame;
	int half;
	int anim;
	lerpFrame_t *lf;
	animation_t *a;

	if ( !uie_s_animsfx.integer ) {
		return;
	}

	oldFrame = pi->lastFootstepFrame;
	lf = &pi->legs;
	a = lf->animation;

	frame = ( lf->frameTime - lf->animationTime ) / a->frameLerp;
	if ( frame >= a->numFrames ) {
		frame -= a->numFrames;
		if ( a->loopFrames ) {
			frame %= a->loopFrames;
			frame += a->numFrames - a->loopFrames;
		}
	}

	pi->lastFootstepFrame = frame;

	anim = lf->animationNumber & ~ANIM_TOGGLEBIT;
	if ( anim != LEGS_RUN && anim != LEGS_BACK ) {
		return;
	}

	half = a->numFrames / 2;
	if ( ( oldFrame <= half && frame > half ) || ( oldFrame > frame && frame >= 0 ) ) {
		trap_S_StartLocalSound( s_playerSounds.footsteps[ rand() & 3 ], CHAN_BODY );
	}
}


/*
===============
UI_PlayerInfo_SetWeapon
===============
*/
static void UI_PlayerInfo_SetWeapon( playerInfo_t *pi, weapon_t weaponNum ) {
	gitem_t *	item;
	char		path[MAX_QPATH];

	pi->currentWeapon = weaponNum;
tryagain:
	pi->realWeapon = weaponNum;
	pi->weaponModel = 0;
	pi->barrelModel = 0;
	pi->flashModel = 0;

	if ( weaponNum == WP_NONE ) {
		return;
	}

	for ( item = bg_itemlist + 1; item->classname ; item++ ) {
		if ( item->giType != IT_WEAPON ) {
			continue;
		}
		if ( item->giTag == weaponNum ) {
			break;
		}
	}

	if ( item->classname ) {
		pi->weaponModel = trap_R_RegisterModel( item->world_model[0] );
	}

	if( pi->weaponModel == 0 ) {
		if( weaponNum == WP_MACHINEGUN ) {
			weaponNum = WP_NONE;
			goto tryagain;
		}
		weaponNum = WP_MACHINEGUN;
		goto tryagain;
	}

	if ( weaponNum == WP_MACHINEGUN || weaponNum == WP_GAUNTLET || weaponNum == WP_BFG || weaponNum == WP_NAILGUN ) {
		strcpy( path, item->world_model[0] );
		COM_StripExtension( path, path );
		strcat( path, "_barrel.md3" );
		pi->barrelModel = trap_R_RegisterModel( path );
	}

	if ( weaponNum == WP_GRAPPLING_HOOK ) {
		pi->barrelModel = trap_R_RegisterModel( "models/weapons2/grapple/grapple_hand.md3" );
	}

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path );
	strcat( path, "_flash.md3" );
	pi->flashModel = trap_R_RegisterModel( path );

	switch( weaponNum ) {
	case WP_GAUNTLET:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_MACHINEGUN:
		MAKERGB( pi->flashDlightColor, 1, 1, 0 );
		break;

	case WP_SHOTGUN:
		MAKERGB( pi->flashDlightColor, 1, 1, 0 );
		break;

	case WP_GRENADE_LAUNCHER:
		MAKERGB( pi->flashDlightColor, 1, 0.7f, 0.5f );
		break;

	case WP_ROCKET_LAUNCHER:
		MAKERGB( pi->flashDlightColor, 1, 0.75f, 0 );
		break;

	case WP_LIGHTNING:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_RAILGUN:
		MAKERGB( pi->flashDlightColor, 1, 0.5f, 0 );
		break;

	case WP_PLASMAGUN:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_BFG:
		MAKERGB( pi->flashDlightColor, 1, 0.7f, 1 );
		break;

	case WP_GRAPPLING_HOOK:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_NAILGUN:
		MAKERGB( pi->flashDlightColor, 0.8f, 0.2f, 0 );
		break;

	default:
		MAKERGB( pi->flashDlightColor, 1, 1, 1 );
		break;
	}
}


/*
===============
UI_ForceLegsAnim
===============
*/
static void UI_ForceLegsAnim( playerInfo_t *pi, int anim ) {
	pi->legsAnim = ( ( pi->legsAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;

	if ( anim == LEGS_JUMP ) {
		pi->legsAnimationTimer = UI_TIMER_JUMP;
	}
}


/*
===============
UI_SetLegsAnim
===============
*/
static void UI_SetLegsAnim( playerInfo_t *pi, int anim ) {
	if ( pi->pendingLegsAnim ) {
		anim = pi->pendingLegsAnim;
		pi->pendingLegsAnim = 0;
	}
	UI_ForceLegsAnim( pi, anim );
}


/*
===============
UI_ForceTorsoAnim
===============
*/
static void UI_ForceTorsoAnim( playerInfo_t *pi, int anim ) {
	pi->torsoAnim = ( ( pi->torsoAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;

	if ( anim == TORSO_GESTURE ) {
		pi->torsoAnimationTimer = UI_TIMER_GESTURE;
	}

	if ( anim == TORSO_ATTACK || anim == TORSO_ATTACK2 ) {
		pi->torsoAnimationTimer = UI_TIMER_ATTACK;
	}
}


/*
===============
UI_SetTorsoAnim
===============
*/
static void UI_SetTorsoAnim( playerInfo_t *pi, int anim ) {
	if ( pi->pendingTorsoAnim ) {
		anim = pi->pendingTorsoAnim;
		pi->pendingTorsoAnim = 0;
	}

	UI_ForceTorsoAnim( pi, anim );
}


/*
===============
UI_TorsoSequencing
===============
*/
static void UI_TorsoSequencing( playerInfo_t *pi ) {
	int		currentAnim;

	currentAnim = pi->torsoAnim & ~ANIM_TOGGLEBIT;

	if ( pi->weapon != pi->currentWeapon ) {
		if ( currentAnim != TORSO_DROP ) {
			pi->torsoAnimationTimer = UI_TIMER_WEAPON_SWITCH;
			UI_ForceTorsoAnim( pi, TORSO_DROP );
		}
	}

	if ( pi->torsoAnimationTimer > 0 ) {
		return;
	}

	if( currentAnim == TORSO_GESTURE ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}

	if( currentAnim == TORSO_ATTACK || currentAnim == TORSO_ATTACK2 ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}

	if ( currentAnim == TORSO_DROP ) {
		UI_PlayerInfo_SetWeapon( pi, pi->weapon );
		pi->torsoAnimationTimer = UI_TIMER_WEAPON_SWITCH;
		UI_ForceTorsoAnim( pi, TORSO_RAISE );
		return;
	}

	if ( currentAnim == TORSO_RAISE ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}
}


/*
===============
UI_LegsSequencing
===============
*/
static void UI_LegsSequencing( playerInfo_t *pi ) {
	int		currentAnim;

	currentAnim = pi->legsAnim & ~ANIM_TOGGLEBIT;

	if ( pi->legsAnimationTimer > 0 ) {
		if ( currentAnim == LEGS_JUMP ) {
			jumpHeight = JUMP_HEIGHT * sin( M_PI * ( UI_TIMER_JUMP - pi->legsAnimationTimer ) / UI_TIMER_JUMP );
		}
		return;
	}

	if ( currentAnim == LEGS_JUMP ) {
		UI_ForceLegsAnim( pi, LEGS_LAND );
		pi->legsAnimationTimer = UI_TIMER_LAND;
		jumpHeight = 0;
		return;
	}

	if ( currentAnim == LEGS_LAND ) {
		UIE_PlayerInfo_PlayAnimSound( -1, LEGS_LAND );
		UI_SetLegsAnim( pi, LEGS_IDLE );
		return;
	}
}


/*
======================
UI_PositionEntityOnTag
======================
*/
static void UI_PositionEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							clipHandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	
	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// cast away const because of compiler problems
	MatrixMultiply( lerped.axis, ((refEntity_t*)parent)->axis, entity->axis );
	entity->backlerp = parent->backlerp;
}


/*
======================
UI_PositionRotatedEntityOnTag
======================
*/
static void UI_PositionRotatedEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							clipHandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	vec3_t			tempAxis[3];

	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// cast away const because of compiler problems
	MatrixMultiply( entity->axis, ((refEntity_t *)parent)->axis, tempAxis );
	MatrixMultiply( lerped.axis, tempAxis, entity->axis );
}


/*
======================
UI_PositionOffsetEntityOnTag
======================
*/
static void UI_PositionOffsetEntityOnTag( refEntity_t *entity, const refEntity_t *parent,
							clipHandle_t parentModel, char *tagName, vec3_t offset ) {
	int				i;
	orientation_t	lerped;

	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	VectorCopy( parent->origin, entity->origin );
	for ( i = 0; i < 3; i++ ) {
		VectorMA( entity->origin, lerped.origin[i] + offset[i], parent->axis[i], entity->origin );
	}

	MatrixMultiply( lerped.axis, ((refEntity_t *)parent)->axis, entity->axis );
	entity->backlerp = parent->backlerp;
}


/*
======================
UI_PositionRotatedOffsetEntityOnTag
======================
*/
static void UI_PositionRotatedOffsetEntityOnTag( refEntity_t *entity, const refEntity_t *parent,
							clipHandle_t parentModel, char *tagName, vec3_t offset ) {
	int				i;
	orientation_t	lerped;
	vec3_t			tempAxis[3];

	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	VectorCopy( parent->origin, entity->origin );
	for ( i = 0; i < 3; i++ ) {
		VectorMA( entity->origin, lerped.origin[i] + offset[i], parent->axis[i], entity->origin );
	}

	MatrixMultiply( entity->axis, lerped.axis, tempAxis );
	MatrixMultiply( tempAxis, ((refEntity_t *)parent)->axis, entity->axis );
}


/*
===============
UI_SetLerpFrameAnimation
===============
*/
static void UI_SetLerpFrameAnimation( playerInfo_t *ci, lerpFrame_t *lf, int newAnimation ) {
	animation_t	*anim;

	lf->animationNumber = newAnimation;
	newAnimation &= ~ANIM_TOGGLEBIT;

	if ( newAnimation < 0 || newAnimation >= MAX_ANIMATIONS ) {
		trap_Error( va("Bad animation number: %i", newAnimation) );
	}

	anim = &ci->animations[ newAnimation ];

	lf->animation = anim;
	lf->animationTime = lf->frameTime + anim->initialLerp;
}


/*
===============
UI_RunLerpFrame
===============
*/
static void UI_RunLerpFrame( playerInfo_t *ci, lerpFrame_t *lf, int newAnimation ) {
	int			f;
	animation_t	*anim;

	// see if the animation sequence is switching
	if ( newAnimation != lf->animationNumber || !lf->animation ) {
		UI_SetLerpFrameAnimation( ci, lf, newAnimation );
	}

	// if we have passed the current frame, move it to
	// oldFrame and calculate a new frame
	if ( dp_realtime >= lf->frameTime ) {
		lf->oldFrame = lf->frame;
		lf->oldFrameTime = lf->frameTime;

		// get the next frame based on the animation
		anim = lf->animation;
		if ( dp_realtime < lf->animationTime ) {
			lf->frameTime = lf->animationTime;		// initial lerp
		} else {
			lf->frameTime = lf->oldFrameTime + anim->frameLerp;
		}
		f = ( lf->frameTime - lf->animationTime ) / anim->frameLerp;
		if ( f >= anim->numFrames ) {
			f -= anim->numFrames;
			if ( anim->loopFrames ) {
				f %= anim->loopFrames;
				f += anim->numFrames - anim->loopFrames;
			} else {
				f = anim->numFrames - 1;
				// the animation is stuck at the end, so it
				// can immediately transition to another sequence
				lf->frameTime = dp_realtime;
			}
		}
		lf->frame = anim->firstFrame + f;
		if ( dp_realtime > lf->frameTime ) {
			lf->frameTime = dp_realtime;
		}
	}

	if ( lf->frameTime > dp_realtime + 200 ) {
		lf->frameTime = dp_realtime;
	}

	if ( lf->oldFrameTime > dp_realtime ) {
		lf->oldFrameTime = dp_realtime;
	}
	// calculate current lerp value
	if ( lf->frameTime == lf->oldFrameTime ) {
		lf->backlerp = 0;
	} else {
		lf->backlerp = 1.0 - (float)( dp_realtime - lf->oldFrameTime ) / ( lf->frameTime - lf->oldFrameTime );
	}
}


/*
===============
UI_PlayerAnimation
===============
*/
static void UI_PlayerAnimation( playerInfo_t *pi, int *legsOld, int *legs, float *legsBackLerp,
						int *torsoOld, int *torso, float *torsoBackLerp ) {

	// legs animation
	pi->legsAnimationTimer -= uis.frametime;
	if ( pi->legsAnimationTimer < 0 ) {
		pi->legsAnimationTimer = 0;
	}

	UI_LegsSequencing( pi );

	if ( pi->legs.yawing && ( pi->legsAnim & ~ANIM_TOGGLEBIT ) == LEGS_IDLE ) {
		UI_RunLerpFrame( pi, &pi->legs, LEGS_TURN );
	} else {
		UI_RunLerpFrame( pi, &pi->legs, pi->legsAnim );
	}
	*legsOld = pi->legs.oldFrame;
	*legs = pi->legs.frame;
	*legsBackLerp = pi->legs.backlerp;

	// torso animation
	pi->torsoAnimationTimer -= uis.frametime;
	if ( pi->torsoAnimationTimer < 0 ) {
		pi->torsoAnimationTimer = 0;
	}

	UI_TorsoSequencing( pi );

	UI_RunLerpFrame( pi, &pi->torso, pi->torsoAnim );
	*torsoOld = pi->torso.oldFrame;
	*torso = pi->torso.frame;
	*torsoBackLerp = pi->torso.backlerp;
}


/*
==================
UI_SwingAngles
==================
*/
static void UI_SwingAngles( float destination, float swingTolerance, float clampTolerance,
					float speed, float *angle, qboolean *swinging ) {
	float	swing;
	float	move;
	float	scale;

	if ( !*swinging ) {
		// see if a swing should be started
		swing = AngleSubtract( *angle, destination );
		if ( swing > swingTolerance || swing < -swingTolerance ) {
			*swinging = qtrue;
		}
	}

	if ( !*swinging ) {
		return;
	}
	
	// modify the speed depending on the delta
	// so it doesn't seem so linear
	swing = AngleSubtract( destination, *angle );
	scale = fabs( swing );
	if ( scale < swingTolerance * 0.5 ) {
		scale = 0.5;
	} else if ( scale < swingTolerance ) {
		scale = 1.0;
	} else {
		scale = 2.0;
	}

	// swing towards the destination angle
	if ( swing >= 0 ) {
		move = uis.frametime * scale * speed;
		if ( move >= swing ) {
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod( *angle + move );
	} else if ( swing < 0 ) {
		move = uis.frametime * scale * -speed;
		if ( move <= swing ) {
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod( *angle + move );
	}

	// clamp to no more than tolerance
	swing = AngleSubtract( destination, *angle );
	if ( swing > clampTolerance ) {
		*angle = AngleMod( destination - (clampTolerance - 1) );
	} else if ( swing < -clampTolerance ) {
		*angle = AngleMod( destination + (clampTolerance - 1) );
	}
}


/*
======================
UI_MovedirAdjustment
======================
*/
static float UI_MovedirAdjustment( playerInfo_t *pi ) {
	vec3_t		relativeAngles;
	vec3_t		moveVector;

	VectorSubtract( pi->viewAngles, pi->moveAngles, relativeAngles );
	AngleVectors( relativeAngles, moveVector, NULL, NULL );
	if ( Q_fabs( moveVector[0] ) < 0.01 ) {
		moveVector[0] = 0.0;
	}
	if ( Q_fabs( moveVector[1] ) < 0.01 ) {
		moveVector[1] = 0.0;
	}

	if ( moveVector[1] == 0 && moveVector[0] > 0 ) {
		return 0;
	}
	if ( moveVector[1] < 0 && moveVector[0] > 0 ) {
		return 22;
	}
	if ( moveVector[1] < 0 && moveVector[0] == 0 ) {
		return 45;
	}
	if ( moveVector[1] < 0 && moveVector[0] < 0 ) {
		return -22;
	}
	if ( moveVector[1] == 0 && moveVector[0] < 0 ) {
		return 0;
	}
	if ( moveVector[1] > 0 && moveVector[0] < 0 ) {
		return 22;
	}
	if ( moveVector[1] > 0 && moveVector[0] == 0 ) {
		return  -45;
	}

	return -22;
}


/*
===============
UI_PlayerAngles
===============
*/
static void UI_PlayerAngles( model_t *m, vec3_t legs[3], vec3_t torso[3], vec3_t head[3] ) {
	playerInfo_t	*pi;
	vec3_t			legsAngles, torsoAngles, headAngles;
	float			dest;
	float			adjust;
	modelRotate_t	*spin;
	float			delta;

	pi = &m->playerinfo;
	VectorCopy( pi->viewAngles, headAngles );
	headAngles[YAW] = AngleMod( headAngles[YAW] );
	VectorClear( legsAngles );
	VectorClear( torsoAngles );

	// --------- yaw -------------

	// allow yaw to drift a bit
	if ( ( pi->legsAnim & ~ANIM_TOGGLEBIT ) != LEGS_IDLE 
		|| ( pi->torsoAnim & ~ANIM_TOGGLEBIT ) != TORSO_STAND  ) {
		// if not standing still, always point all in the same direction
		pi->torso.yawing = qtrue;	// always center
		pi->torso.pitching = qtrue;	// always center
		pi->legs.yawing = qtrue;	// always center
	}

	// adjust legs for movement dir
	adjust = UI_MovedirAdjustment( pi );
	legsAngles[YAW] = headAngles[YAW] + adjust;
	torsoAngles[YAW] = headAngles[YAW] + 0.25 * adjust;


	// torso
	UI_SwingAngles( torsoAngles[YAW], 25, 90, SWINGSPEED, &pi->torso.yawAngle, &pi->torso.yawing );
	UI_SwingAngles( legsAngles[YAW], 40, 90, SWINGSPEED, &pi->legs.yawAngle, &pi->legs.yawing );

	torsoAngles[YAW] = pi->torso.yawAngle;
	legsAngles[YAW] = pi->legs.yawAngle;

	// --------- pitch -------------

	// only show a fraction of the pitch angle in the torso
	if ( headAngles[PITCH] > 180 ) {
		dest = (-360 + headAngles[PITCH]) * 0.75;
	} else {
		dest = headAngles[PITCH] * 0.75;
	}
	UI_SwingAngles( dest, 15, 30, 0.1f, &pi->torso.pitchAngle, &pi->torso.pitching );
	torsoAngles[PITCH] = pi->torso.pitchAngle;

	// pull the angles back out of the hierarchial chain
	AnglesSubtract( headAngles, torsoAngles, headAngles );
	AnglesSubtract( torsoAngles, legsAngles, torsoAngles );

	spin = &m->spin;
	if ( spin->active ) {
		delta = 0;
		if ( !spin->paused ) {
			delta = 0.0225f * (float)( spin->speed * uis.frametime );
			spin->angle += delta;
			if ( spin->angle > 360.0f )
				spin->angle -= 360.0f;
			if ( spin->angle < -360.0f )
				spin->angle += 360.0f;
		}
		legsAngles[YAW] += spin->angle;
	}

	AnglesToAxis( legsAngles, legs );
	AnglesToAxis( torsoAngles, torso );
	AnglesToAxis( headAngles, head );
}


/*
===============
UI_PlayerFloatSprite
===============
*/
static void UI_PlayerFloatSprite( playerInfo_t *pi, vec3_t origin, qhandle_t shader ) {
	refEntity_t		ent;

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( origin, ent.origin );
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.customShader = shader;
	ent.radius = 10;
	ent.renderfx = 0;
	trap_R_AddRefEntityToScene( &ent );
}


/*
======================
UI_MachinegunSpinAngle
======================
*/
static float UI_MachinegunSpinAngle( playerInfo_t *pi ) {
	int		delta;
	float	angle;
	float	speed;
	int		torsoAnim;

	delta = dp_realtime - pi->barrelTime;
	if ( pi->barrelSpinning ) {
		angle = pi->barrelAngle + delta * SPIN_SPEED;
	} else {
		if ( delta > COAST_TIME ) {
			delta = COAST_TIME;
		}

		speed = 0.5 * ( SPIN_SPEED + (float)( COAST_TIME - delta ) / COAST_TIME );
		angle = pi->barrelAngle + delta * speed;
	}

	torsoAnim = pi->torsoAnim  & ~ANIM_TOGGLEBIT;
	if( torsoAnim == TORSO_ATTACK2 ) {
		torsoAnim = TORSO_ATTACK;
	}
	if ( pi->barrelSpinning == !(torsoAnim == TORSO_ATTACK) ) {
		pi->barrelTime = dp_realtime;
		pi->barrelAngle = AngleMod( angle );
		pi->barrelSpinning = !!(torsoAnim == TORSO_ATTACK);
	}

	return angle;
}


/*
======================
UI_NailgunTubeOffset
======================
*/
static float UI_NailgunTubeOffset( playerInfo_t *pi, int tube ) {
	int delta;

	if ( ( pi->torsoAnim & ~ANIM_TOGGLEBIT ) != TORSO_ATTACK &&
		 ( pi->torsoAnim & ~ANIM_TOGGLEBIT ) != TORSO_ATTACK2 ) {
		pi->nailgunTime = dp_realtime;
		s_tubeTime = 1e8f;
		return -3.0f;
	}

	delta = dp_realtime - pi->nailgunTime;
	s_tubeTime = (float)( delta % 440 );

	switch ( tube ) {
	case 0:
		break;
	case 1:
		s_tubeTime -= 110.0f;
		break;
	case 2:
		if ( s_tubeTime >= 220.0f )
			s_tubeTime -= 220.0f;
		else if ( s_tubeTime < 220.0f )
			s_tubeTime += 220.0f;
		if ( delta < 220 )
			s_tubeTime = 550.0f;
		break;
	case 3:
		if ( s_tubeTime >= 330.0f )
			s_tubeTime -= 330.0f;
		else if ( s_tubeTime < 330.0f )
			s_tubeTime += 110.0f;
		if ( delta < 330 )
			s_tubeTime = 550.0f;
		break;
	}

	if ( s_tubeTime >= 0.0f && s_tubeTime < 330.0f ) {
		return -7.0f + 4.0f * ( s_tubeTime / 330.0f );
	}
	return -3.0f;
}


/*
======================
UI_InRange
======================
*/
static qboolean UI_InRange( int val, int target, int width ) {
	if ( val <= target + width / 2 && val >= target - width / 2 ) {
		return qtrue;
	}
	return qfalse;
}


/*
======================
UI_ColorCharIndex
======================
*/
static int UI_ColorCharIndex( char c ) {
	c = (char)tolower( c );
	switch ( c ) {
	case '0': return 0;
	case '1': return 1;
	case '2': return 2;
	case '3': return 3;
	case '4': return 4;
	case '5': return 5;
	case '6': return 6;
	case '7': return 7;
	case '8': return 8;
	case '9': return 9;
	case 'a': return 10;
	case 'b': return 11;
	case 'c': return 12;
	case 'd': return 13;
	case 'e': return 14;
	case 'f': return 15;
	default: return 7;
	}
}


/*
======================
UI_DefaultPartColor
======================
*/
static float *UI_DefaultPartColor( int part, int modelType ) {
	if ( modelType == 1 ) {
		if ( part == 4 ) {
			return colorOrange;
		}
		if ( part >= 0 ) {
			return colorTeamRed;
		}
		return colorLtRed;
	}
	if ( modelType == 2 ) {
		if ( part == 4 ) {
			return colorCyan;
		}
		if ( part >= 0 ) {
			return colorTeamBlue;
		}
		return colorLtBlue;
	}
	return colorWhite;
}


/*
======================
UI_CustomPartColor
======================
*/
static float *UI_CustomPartColor( int part, const char *str ) {
	char c;

	if ( part + 1 > (int)strlen( str ) ) {
		return g_color_table[7];
	}
	c = str[part];
	if ( ( part == 0 || part == 4 ) && c == '0' ) {
		return g_color_table[8];
	}
	return g_color_table[ UI_ColorCharIndex( c ) ];
}


/*
======================
UI_GetPartColor
======================
*/
static float *UI_GetPartColor( int part ) {
	char colorStr[8];
	char enemyColors[8];

	trap_Cvar_VariableStringBuffer( "color", colorStr, sizeof( colorStr ) );
	trap_Cvar_VariableStringBuffer( "cg_enemyColors", enemyColors, sizeof( enemyColors ) );

	if ( s_teammodel == MODELTYPE_DM || s_teammodel == MODELTYPE_TEAM ) {
		if ( strlen( colorStr ) > 1 )
			return UI_CustomPartColor( part, colorStr );
		return UI_DefaultPartColor( part, 1 );
	}
	if ( s_teammodel == MODELTYPE_ENEMY ) {
		if ( strlen( enemyColors ) > 1 )
			return UI_CustomPartColor( part, enemyColors );
		return UI_DefaultPartColor( part, 2 );
	}
	return colorWhite;
}


/*
======================
UI_SetEntityColor
======================
*/
static void UI_SetEntityColor( int part, refEntity_t *ent ) {
	float *color;

	if ( !ent ) {
		return;
	}
	color = UI_GetPartColor( part );
	ent->shaderRGBA[0] = (byte)( 255.0f * color[0] );
	ent->shaderRGBA[1] = (byte)( 255.0f * color[1] );
	ent->shaderRGBA[2] = (byte)( 255.0f * color[2] );
	ent->shaderRGBA[3] = (byte)( 255.0f * color[3] );
}


/*
===============
UI_DrawPlayerModel
===============
*/
static void UI_DrawPlayerModel( float x, float y, float w, float h, model_t *m, int time ) {
	playerInfo_t	*pi;
	refdef_t		refdef;
	refEntity_t		legs;
	refEntity_t		torso;
	refEntity_t		head;
	refEntity_t		gun;
	refEntity_t		barrel;
	refEntity_t		flash;
	vec3_t			origin;
	int				renderfx;
	vec3_t			mins = {-16, -16, -24};
	vec3_t			maxs = {16, 16, 32};
	float			len;
	float			xx;

	pi = &m->playerinfo;

	if ( !pi->legsModel || !pi->torsoModel || !pi->headModel || !pi->animations[0].numFrames ) {
		return;
	}

	dp_realtime = time;

	if ( pi->pendingWeapon != -1 && dp_realtime > pi->weaponTimer ) {
		pi->weapon = pi->pendingWeapon;
		pi->lastWeapon = pi->pendingWeapon;
		pi->pendingWeapon = -1;
		pi->weaponTimer = 0;
		if( pi->currentWeapon != pi->weapon ) {
			if ( uie_s_animsfx.integer ) {
				trap_S_StartLocalSound( trap_S_RegisterSound( "sound/weapons/change.wav", qfalse ), CHAN_WEAPON );
			}
		}
	}

	UI_AdjustFrom640( &x, &y, &w, &h );

	y -= jumpHeight;

	memset( &refdef, 0, sizeof( refdef ) );
	memset( &legs, 0, sizeof(legs) );
	memset( &torso, 0, sizeof(torso) );
	memset( &head, 0, sizeof(head) );

	refdef.rdflags = RDF_NOWORLDMODEL;

	AxisClear( refdef.viewaxis );

	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;

	refdef.fov_x = (int)((float)refdef.width / 640.0f * 90.0f);
	xx = refdef.width / tan( refdef.fov_x / 360 * M_PI );
	refdef.fov_y = atan2( refdef.height, xx );
	refdef.fov_y *= ( 360 / M_PI );

	// calculate distance so the player nearly fills the box
	len = 0.7 * ( maxs[2] - mins[2] );		
	origin[0] = len / tan( DEG2RAD(refdef.fov_x) * 0.5 );
	origin[1] = 0.5 * ( mins[1] + maxs[1] );
	origin[2] = -0.5 * ( mins[2] + maxs[2] );

	refdef.time = dp_realtime;

	trap_R_ClearScene();

	// get the rotation information
	UI_PlayerAngles( m, legs.axis, torso.axis, head.axis );
	
	// get the animation state (after rotation, to allow feet shuffle)
	UI_PlayerAnimation( pi, &legs.oldframe, &legs.frame, &legs.backlerp,
		 &torso.oldframe, &torso.frame, &torso.backlerp );

	renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;

	//
	// add the legs
	//
	legs.hModel = pi->legsModel;
	legs.customSkin = pi->legsSkin;

	VectorCopy( origin, legs.origin );

	VectorCopy( origin, legs.lightingOrigin );
	legs.renderfx = renderfx;
	VectorCopy (legs.origin, legs.oldorigin);

	UI_SetEntityColor( 3, &legs );
	trap_R_AddRefEntityToScene( &legs );

	if (!legs.hModel) {
		return;
	}

	//
	// add the torso
	//
	torso.hModel = pi->torsoModel;
	if (!torso.hModel) {
		return;
	}

	torso.customSkin = pi->torsoSkin;

	VectorCopy( origin, torso.lightingOrigin );

	UI_PositionRotatedEntityOnTag( &torso, &legs, pi->legsModel, "tag_torso");

	torso.renderfx = renderfx;

	UI_SetEntityColor( 2, &torso );
	trap_R_AddRefEntityToScene( &torso );

	//
	// add the head
	//
	head.hModel = pi->headModel;
	if (!head.hModel) {
		return;
	}
	head.customSkin = pi->headSkin;

	VectorCopy( origin, head.lightingOrigin );

	UI_PositionRotatedEntityOnTag( &head, &torso, pi->torsoModel, "tag_head");

	head.renderfx = renderfx;

	UI_SetEntityColor( 1, &head );
	trap_R_AddRefEntityToScene( &head );

	//
	// add the gun
	//
	if ( pi->currentWeapon != WP_NONE ) {
		memset( &gun, 0, sizeof(gun) );
		gun.hModel = pi->weaponModel;
		VectorCopy( origin, gun.lightingOrigin );
		UI_PositionEntityOnTag( &gun, &torso, pi->torsoModel, "tag_weapon");
		gun.renderfx = renderfx;
		if ( pi->currentWeapon == WP_RAILGUN || pi->currentWeapon == WP_PLASMAGUN ) {
			UI_SetEntityColor( 0, &gun );
		}
		trap_R_AddRefEntityToScene( &gun );
	}

	//
	// add the spinning barrel
	//
	if ( pi->realWeapon == WP_MACHINEGUN || pi->realWeapon == WP_GAUNTLET || pi->realWeapon == WP_BFG ) {
		vec3_t	angles;

		memset( &barrel, 0, sizeof(barrel) );
		VectorCopy( origin, barrel.lightingOrigin );
		barrel.renderfx = renderfx;

		barrel.hModel = pi->barrelModel;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = UI_MachinegunSpinAngle( pi );
		if( pi->realWeapon == WP_GAUNTLET || pi->realWeapon == WP_BFG ) {
			angles[PITCH] = angles[ROLL];
			angles[ROLL] = 0;
		}
		AnglesToAxis( angles, barrel.axis );

		UI_PositionRotatedEntityOnTag( &barrel, &gun, pi->weaponModel, "tag_barrel");

		trap_R_AddRefEntityToScene( &barrel );
	}

	//
	// add nailgun 4 reciprocating tubes
	//
	if ( pi->realWeapon == WP_NAILGUN ) {
		refEntity_t	tube;
		int		i;
		vec3_t	tubeOffset;
		vec3_t	angles;
		vec3_t	flashOffset;

		flashOffset[0] = 6.0f;
		flashOffset[1] = 0.0f;
		flashOffset[2] = -0.2f;

		for ( i = 0; i < 4; i++ ) {
			memset( &tube, 0, sizeof( tube ) );
			memset( tubeOffset, 0, sizeof( vec3_t ) );
			VectorCopy( origin, tube.lightingOrigin );
			tube.renderfx = renderfx;
			tube.hModel = pi->barrelModel;

			tubeOffset[0] = UI_NailgunTubeOffset( pi, i );
			tubeOffset[2] = -0.2f;

			UI_PositionOffsetEntityOnTag( &tube, &gun, pi->weaponModel, va( "tag_tube%i", i + 1 ), tubeOffset );
			trap_R_AddRefEntityToScene( &tube );

			if ( UI_InRange( (int)s_tubeTime, 10, 20 ) ) {
				memset( &flash, 0, sizeof( flash ) );
				VectorCopy( origin, flash.lightingOrigin );
				flash.renderfx = renderfx;
				flash.hModel = pi->flashModel;
				angles[YAW] = 0;
				angles[PITCH] = 0;
				angles[ROLL] = crandom() * 10.0f;
				AnglesToAxis( angles, flash.axis );
				UI_PositionRotatedOffsetEntityOnTag( &flash, &gun, pi->weaponModel, va( "tag_tube%i", i + 1 ), flashOffset );
				trap_R_AddRefEntityToScene( &flash );
				VectorClear( angles );
			}
		}
	}

	//
	// add grapple hook
	//
	if ( pi->realWeapon == WP_GRAPPLING_HOOK ) {
		refEntity_t	hook;
		vec3_t	angles;

		memset( &hook, 0, sizeof( hook ) );
		VectorCopy( origin, hook.lightingOrigin );
		hook.renderfx = renderfx;
		hook.hModel = pi->barrelModel;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = 0;
		AnglesToAxis( angles, hook.axis );
		UI_PositionRotatedEntityOnTag( &hook, &gun, pi->weaponModel, "tag_hook" );
		trap_R_AddRefEntityToScene( &hook );
	}

	//
	// add muzzle flash
	//
	if ( dp_realtime <= pi->muzzleFlashTime && pi->realWeapon != WP_NAILGUN ) {
		if ( pi->flashModel ) {
			memset( &flash, 0, sizeof(flash) );
			flash.hModel = pi->flashModel;
			VectorCopy( origin, flash.lightingOrigin );
			UI_PositionEntityOnTag( &flash, &gun, pi->weaponModel, "tag_flash");
			flash.renderfx = renderfx;
			UI_SetEntityColor( 0, &flash );
			trap_R_AddRefEntityToScene( &flash );
		}

		// make a dlight for the flash
		if ( pi->flashDlightColor[0] || pi->flashDlightColor[1] || pi->flashDlightColor[2] ) {
			float *color = UI_GetPartColor( 0 );
			trap_R_AddLightToScene( flash.origin, 200 + (rand()&31), color[0],
				color[1], color[2] );
		}
	}

	//
	// add the chat icon
	//
	if ( pi->chat ) {
		UI_PlayerFloatSprite( pi, origin, trap_R_RegisterShaderNoMip( "sprites/balloon3" ) );
	}

	//
	// add an accent light
	//
	origin[0] -= 100;	// + = behind, - = in front
	origin[1] += 100;	// + = left, - = right
	origin[2] += 100;	// + = above, - = below
	trap_R_AddLightToScene( origin, 500, 1.0, 1.0, 1.0 );

	origin[0] -= 100;
	origin[1] -= 100;
	origin[2] -= 100;
	trap_R_AddLightToScene( origin, 500, 1.0, 0.0, 0.0 );

	trap_R_RenderScene( &refdef );
}


/*
==========================
UI_RegisterClientSkin
==========================
*/
static qboolean	UI_RegisterClientSkin( playerInfo_t *pi, const char *modelName, const char *skinName, qboolean head ) {
	char		filename[MAX_QPATH];

	if ( head ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/head_%s.skin", modelName, skinName );
		pi->headSkin = trap_R_RegisterSkin( filename );
		if ( !pi->headSkin ) {
			return qfalse;
		}
	} else {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower_%s.skin", modelName, skinName );
		pi->legsSkin = trap_R_RegisterSkin( filename );

		Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper_%s.skin", modelName, skinName );
		pi->torsoSkin = trap_R_RegisterSkin( filename );

		if ( !pi->legsSkin || !pi->torsoSkin ) {
			return qfalse;
		}
	}

	return qtrue;
}


/*
======================
UI_ParseAnimationFile
======================
*/
static qboolean UI_ParseAnimationFile( const char *filename, animation_t *animations ) {
	char		*text_p, *prev;
	int			len;
	int			i;
	char		*token;
	float		fps;
	int			skip;
	char		text[20000];
	fileHandle_t	f;

	memset( animations, 0, sizeof( animation_t ) * MAX_ANIMATIONS );

	// load the file
	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		return qfalse;
	}
	if ( len >= ( sizeof( text ) - 1 ) ) {
		Com_Printf( "File %s too long\n", filename );
		return qfalse;
	}
	trap_FS_Read( text, len, f );
	text[len] = 0;
	trap_FS_FCloseFile( f );

	// parse the text
	text_p = text;
	skip = 0;	// quite the compiler warning
	s_playerSounds.footstepType = 0;

	// read optional parameters
	while ( 1 ) {
		prev = text_p;	// so we can unget
		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}
		if ( !Q_stricmp( token, "footsteps" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				break;
			}
			if ( !Q_stricmp( token, "default" ) || !Q_stricmp( token, "normal" ) ) {
				s_playerSounds.footstepType = 0;
			} else if ( !Q_stricmp( token, "boot" ) ) {
				s_playerSounds.footstepType = 1;
			} else if ( !Q_stricmp( token, "flesh" ) ) {
				s_playerSounds.footstepType = 2;
			} else if ( !Q_stricmp( token, "mech" ) ) {
				s_playerSounds.footstepType = 3;
			} else if ( !Q_stricmp( token, "energy" ) ) {
				s_playerSounds.footstepType = 4;
			} else {
				Com_Printf( "Bad footsteps parm in %s: %s\n", filename, token );
			}
			continue;
		} else if ( !Q_stricmp( token, "headoffset" ) ) {
			for ( i = 0 ; i < 3 ; i++ ) {
				token = COM_Parse( &text_p );
				if ( !token ) {
					break;
				}
			}
			continue;
		} else if ( !Q_stricmp( token, "sex" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				break;
			}
			continue;
		}

		// if it is a number, start parsing animations
		if ( token[0] >= '0' && token[0] <= '9' ) {
			text_p = prev;	// unget the token
			break;
		}

		Com_Printf( "unknown token '%s' is %s\n", token, filename );
	}

	// read information for each frame
	for ( i = 0 ; i < MAX_ANIMATIONS ; i++ ) {

		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}
		animations[i].firstFrame = atoi( token );
		// leg only frames are adjusted to not count the upper body only frames
		if ( i == LEGS_WALKCR ) {
			skip = animations[LEGS_WALKCR].firstFrame - animations[TORSO_GESTURE].firstFrame;
		}
		if ( i >= LEGS_WALKCR ) {
			animations[i].firstFrame -= skip;
		}

		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}
		animations[i].numFrames = atoi( token );

		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}
		animations[i].loopFrames = atoi( token );

		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}
		fps = atof( token );
		if ( fps == 0 ) {
			fps = 1;
		}
		animations[i].frameLerp = 1000 / fps;
		animations[i].initialLerp = 1000 / fps;
	}

	if ( i != MAX_ANIMATIONS ) {
		Com_Printf( "Error parsing animation file: %s", filename );
		return qfalse;
	}

	return qtrue;
}


/*
==========================
UI_RegisterClientModelname
==========================
*/
static qboolean UI_RegisterClientModelname( model_t *m ) {
	playerInfo_t	*pi;
	char			modelName[MAX_QPATH];
	char			skinName[MAX_QPATH];
	char			headModelName[MAX_QPATH];
	char			headSkinName[MAX_QPATH];
	char			filename[MAX_QPATH];
	char			*slash;
	const char		*modelSkinName;
	const char		*headModelSkinName;

	pi = &m->playerinfo;
	pi->torsoModel = 0;
	pi->headModel = 0;

	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		modelSkinName = m->modelskin;
		headModelSkinName = m->headskin;
		break;
	case MODELTYPE_TEAM:
		modelSkinName = m->team_modelskin;
		headModelSkinName = m->team_headskin;
		break;
	case MODELTYPE_ENEMY:
		modelSkinName = m->enemy_modelskin;
		headModelSkinName = m->enemy_headskin;
		break;
	}

	m->bUnknownModel = qfalse;
	m->bUnknownHead = qfalse;
	if ( !modelSkinName[0] ) {
		m->bUnknownModel = qtrue;
	}
	if ( !headModelSkinName[0] ) {
		m->bUnknownHead = qtrue;
	}

	if ( m->bUnknownModel ) {
		Q_strncpyz( modelName, "sarge", sizeof( modelName ) );
		m->bUnknownModel = qfalse;
	} else {
		Q_strncpyz( modelName, modelSkinName, sizeof( modelName ) );
	}
	slash = strchr( modelName, '/' );
	if ( !slash ) {
		Q_strncpyz( skinName, "default", sizeof( skinName ) );
	} else {
		Q_strncpyz( skinName, slash + 1, sizeof( skinName ) );
		*slash = 0;
	}

	if ( m->bUnknownHead ) {
		Q_strncpyz( headModelName, "sarge", sizeof( headModelName ) );
		m->bUnknownHead = qfalse;
	} else {
		Q_strncpyz( headModelName, headModelSkinName, sizeof( headModelName ) );
	}
	slash = strchr( headModelName, '/' );
	if ( !slash ) {
		Q_strncpyz( headSkinName, "default", sizeof( headSkinName ) );
	} else {
		Q_strncpyz( headSkinName, slash + 1, sizeof( headSkinName ) );
		*slash = 0;
	}

	// load cmodels before models so filecache works
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower.md3", modelName );
	pi->legsModel = trap_R_RegisterModel( filename );
	if ( !pi->legsModel ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower.md3", "sarge" );
		pi->legsModel = trap_R_RegisterModel( filename );
		if ( !pi->legsModel ) {
			Com_Printf( "Failed to load model file %s\n", filename );
			m->bUnknownModel = qtrue;
			return qfalse;
		}
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper.md3", modelName );
	pi->torsoModel = trap_R_RegisterModel( filename );
	if ( !pi->torsoModel ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper.md3", "sarge" );
		pi->torsoModel = trap_R_RegisterModel( filename );
		if ( !pi->torsoModel ) {
			Com_Printf( "Failed to load model file %s\n", filename );
			m->bUnknownModel = qtrue;
			return qfalse;
		}
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/head.md3", headModelName );
	pi->headModel = trap_R_RegisterModel( filename );
	if ( !pi->headModel ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/head.md3", "sarge" );
		pi->headModel = trap_R_RegisterModel( filename );
		if ( !pi->headModel ) {
			Com_Printf( "Failed to load model file %s\n", filename );
			m->bUnknownHead = qtrue;
			return qfalse;
		}
	}

	// if any skins failed to load, fall back to default
	if ( !UI_RegisterClientSkin( pi, modelName, skinName, qfalse ) ) {
		if ( !UI_RegisterClientSkin( pi, modelName, "default", qfalse ) ) {
			Com_Printf( "Failed to load skin file: %s : %s\n", modelName, skinName );
			m->bUnknownModel = qtrue;
			return qfalse;
		}
	}

	if ( !UI_RegisterClientSkin( pi, headModelName, headSkinName, qtrue ) ) {
		if ( !UI_RegisterClientSkin( pi, headModelName, "default", qtrue ) ) {
			Com_Printf( "Failed to load skin file: %s : %s\n", headModelName, headSkinName );
			m->bUnknownHead = qtrue;
			return qfalse;
		}
	}

	// load the animations
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/animation.cfg", modelName );
	if ( !UI_ParseAnimationFile( filename, pi->animations ) ) {
		Com_Printf( "Failed to load animation file %s\n", filename );
		return qfalse;
	}

	return qtrue;
}


/*
===============
UI_PlayerInfo_SetModel
===============
*/
static qboolean UI_PlayerInfo_SetModel( model_t *m, weapon_t weapon ) {
	playerInfo_t *pi;

	pi = &m->playerinfo;
	if ( !UI_RegisterClientModelname( m ) ) {
		return qfalse;
	}
	pi->weapon = weapon;
	pi->currentWeapon = weapon;
	pi->lastWeapon = weapon;
	pi->pendingWeapon = -1;
	pi->weaponTimer = 0;
	pi->chat = qfalse;
	pi->newModel = qtrue;
	UI_PlayerInfo_SetWeapon( pi, pi->weapon );
	return qtrue;
}


/*
===============
UI_PlayerInfo_SetInfo
===============
*/
void UI_PlayerInfo_SetInfo( playerInfo_t *pi, int legsAnim, int torsoAnim, vec3_t viewAngles, vec3_t moveAngles, weapon_t weaponNumber, qboolean chat ) {
	int			currentAnim;
	weapon_t	weaponNum;
	int			deathAnim;
	qboolean	isDeath;

	pi->chat = chat;

	// view angles
	VectorCopy( viewAngles, pi->viewAngles );

	// move angles
	VectorCopy( moveAngles, pi->moveAngles );

	if ( pi->newModel ) {
		pi->newModel = qfalse;

		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );
		pi->legs.yawAngle = viewAngles[YAW];
		pi->legs.yawing = qfalse;

		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );
		pi->torso.yawAngle = viewAngles[YAW];
		pi->torso.yawing = qfalse;
		pi->torso.pitchAngle = viewAngles[PITCH];
		pi->torso.pitching = qfalse;

		if ( weaponNumber != -1 ) {
			pi->weapon = weaponNumber;
			pi->currentWeapon = weaponNumber;
			pi->lastWeapon = weaponNumber;
			pi->pendingWeapon = -1;
			pi->weaponTimer = 0;
			UI_PlayerInfo_SetWeapon( pi, pi->weapon );
		}

		return;
	}

	// weapon
	weaponNum = pi->lastWeapon;
	pi->weapon = weaponNum;

	if ( weaponNumber == -1 ) {
		pi->pendingWeapon = -1;
		pi->weaponTimer = 0;
	}
	else if ( weaponNumber != WP_NONE ) {
		pi->pendingWeapon = weaponNumber;
		pi->weaponTimer = dp_realtime + UI_TIMER_WEAPON_DELAY;
		if ( weaponNumber != weaponNum ) {
			weaponNum = weaponNumber;
		}
	}

	deathAnim = 0;
	isDeath = qfalse;
	if ( torsoAnim == BOTH_DEATH1 || torsoAnim == BOTH_DEATH2 || torsoAnim == BOTH_DEATH3 ) {
		deathAnim = torsoAnim;
		isDeath = qtrue;
	}
	if ( legsAnim == BOTH_DEATH1 || legsAnim == BOTH_DEATH2 || legsAnim == BOTH_DEATH3 ) {
		deathAnim = legsAnim;
		isDeath = qtrue;
	}

	UIE_PlayerInfo_PlayAnimSound( torsoAnim, legsAnim );

	if ( isDeath ) {
		torsoAnim = legsAnim = deathAnim;
		pi->weapon = pi->currentWeapon = WP_NONE;
		UI_PlayerInfo_SetWeapon( pi, pi->weapon );

		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );

		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );
		return;
	}

	// leg animation
	currentAnim = pi->legsAnim & ~ANIM_TOGGLEBIT;
	if ( legsAnim != LEGS_JUMP && ( currentAnim == LEGS_JUMP || currentAnim == LEGS_LAND ) ) {
		pi->pendingLegsAnim = legsAnim;
	}
	else if ( legsAnim != currentAnim ) {
		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );
	}

	// torso animation
	if ( torsoAnim == TORSO_STAND || torsoAnim == TORSO_STAND2 ) {
		if ( weaponNum == WP_NONE || weaponNum == WP_GAUNTLET ) {
			torsoAnim = TORSO_STAND2;
		}
		else {
			torsoAnim = TORSO_STAND;
		}
	}

	if ( torsoAnim == TORSO_ATTACK || torsoAnim == TORSO_ATTACK2 ) {
		if ( weaponNum == WP_NONE || weaponNum == WP_GAUNTLET ) {
			torsoAnim = TORSO_ATTACK2;
		}
		else {
			torsoAnim = TORSO_ATTACK;
		}
		if ( weaponNum == WP_GAUNTLET ) {
			pi->attackSoundTimer = UIE_PlayerInfo_FireDelay( pi ) / 2;
		}
		else {
			UIE_PlayerInfo_PlayWeaponFireSound( pi );
		}
	}

	currentAnim = pi->torsoAnim & ~ANIM_TOGGLEBIT;

	if ( weaponNum != pi->currentWeapon || currentAnim == TORSO_RAISE || currentAnim == TORSO_DROP ) {
		pi->pendingTorsoAnim = torsoAnim;
	}
	else if ( ( currentAnim == TORSO_GESTURE || currentAnim == TORSO_ATTACK ) && ( torsoAnim != currentAnim ) ) {
		pi->pendingTorsoAnim = torsoAnim;
	}
	else if ( torsoAnim != currentAnim ) {
		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );
	}
}


/*
===============
UIE_PlayerInfo_AdjustAnimAngles
===============
*/
static int			s_lastWeapon = WP_MACHINEGUN;

static void UIE_PlayerInfo_AdjustAnimAngles( model_t *m ) {
	switch ( m->anim ) {
	case ANIM_TURNLEFT:
		m->viewangles[YAW] += 90.0f;
		break;
	case ANIM_TURNRIGHT:
		m->viewangles[YAW] -= 90.0f;
		break;
	case ANIM_STEPLEFT:
		m->moveangles[YAW] = m->viewangles[YAW] + 90.0f;
		break;
	case ANIM_STEPRIGHT:
		m->moveangles[YAW] = m->viewangles[YAW] - 90.0f;
		break;
	case ANIM_LOOKUP:
		m->viewangles[PITCH] += -45.0f;
		break;
	case ANIM_LOOKDOWN:
		m->viewangles[PITCH] += 45.0f;
		break;
	}
}


/*
===============
UIE_PlayerInfo_ApplyAnim
===============
*/
static void UIE_PlayerInfo_ApplyAnim( model_t *m ) {
	m->playerChat = qfalse;

	switch ( m->anim ) {
	case ANIM_CHAT:
		m->playerChat = qtrue;
		m->playerLegs = LEGS_IDLE;
		m->playerTorso = TORSO_STAND;
		m->playerWeapon = -1;
		break;
	case ANIM_IDLE:
		m->playerLegs = LEGS_IDLE;
		m->playerTorso = TORSO_STAND;
		m->playerWeapon = -1;
		break;
	case ANIM_SWIM:
		m->playerLegs = LEGS_SWIM;
		break;
	case ANIM_RUN:
		m->playerLegs = LEGS_RUN;
		break;
	case ANIM_WALK:
		m->playerLegs = LEGS_WALK;
		break;
	case ANIM_BACK:
		m->playerLegs = LEGS_BACK;
		break;
	case ANIM_JUMP:
		m->playerLegs = LEGS_JUMP;
		break;
	case ANIM_CROUCH:
		m->playerLegs = LEGS_IDLECR;
		break;
	case ANIM_STEPLEFT:
		m->playerLegs = LEGS_WALK;
		break;
	case ANIM_STEPRIGHT:
		m->playerLegs = LEGS_WALK;
		break;
	case ANIM_TURNLEFT:
	case ANIM_TURNRIGHT:
	case ANIM_LOOKUP:
	case ANIM_LOOKDOWN:
		break;
	case ANIM_WEAPON1:
		s_lastWeapon = m->playerWeapon = WP_GAUNTLET;
		break;
	case ANIM_WEAPON2:
		s_lastWeapon = m->playerWeapon = WP_MACHINEGUN;
		break;
	case ANIM_WEAPON3:
		s_lastWeapon = m->playerWeapon = WP_SHOTGUN;
		break;
	case ANIM_WEAPON4:
		s_lastWeapon = m->playerWeapon = WP_GRENADE_LAUNCHER;
		break;
	case ANIM_WEAPON5:
		s_lastWeapon = m->playerWeapon = WP_ROCKET_LAUNCHER;
		break;
	case ANIM_WEAPON6:
		s_lastWeapon = m->playerWeapon = WP_LIGHTNING;
		break;
	case ANIM_WEAPON7:
		s_lastWeapon = m->playerWeapon = WP_RAILGUN;
		break;
	case ANIM_WEAPON8:
		s_lastWeapon = m->playerWeapon = WP_PLASMAGUN;
		break;
	case ANIM_WEAPON9:
		s_lastWeapon = m->playerWeapon = WP_BFG;
		break;
	case ANIM_WEAPON10:
		s_lastWeapon = m->playerWeapon = WP_GRAPPLING_HOOK;
		break;
	case ANIM_WEAPON11:
		s_lastWeapon = m->playerWeapon = WP_NAILGUN;
		break;
	case ANIM_ATTACK:
		m->playerTorso = TORSO_ATTACK;
		break;
	case ANIM_GESTURE:
		m->playerTorso = TORSO_GESTURE;
		break;
	case ANIM_DIE:
		m->playerLegs = BOTH_DEATH1;
		m->playerTorso = BOTH_DEATH1;
		m->playerWeapon = WP_NONE;
		break;
	case ANIM_DIE2:
		m->playerLegs = BOTH_DEATH2;
		m->playerTorso = BOTH_DEATH2;
		m->playerWeapon = WP_NONE;
		break;
	case ANIM_DIE3:
		m->playerLegs = BOTH_DEATH3;
		m->playerTorso = BOTH_DEATH3;
		m->playerWeapon = WP_NONE;
		break;
	default:
		Com_Printf( "Unknown anim: %i\n", m->anim );
		break;
	}
}


/*
===============
UIE_IsWeaponAnim / UIE_IsDeathAnim
===============
*/
static qboolean UIE_IsWeaponAnim( int anim ) {
	switch ( anim ) {
	case ANIM_WEAPON1:
	case ANIM_WEAPON2:
	case ANIM_WEAPON3:
	case ANIM_WEAPON4:
	case ANIM_WEAPON5:
	case ANIM_WEAPON6:
	case ANIM_WEAPON7:
	case ANIM_WEAPON8:
	case ANIM_WEAPON9:
	case ANIM_WEAPON10:
		return qtrue;
	}
	return qfalse;
}

static qboolean UIE_IsDeathAnim( int anim ) {
	if ( anim == ANIM_DIE || anim == ANIM_DIE2 || anim == ANIM_DIE3 ) {
		return qtrue;
	}
	return qfalse;
}


/*
===============
UIE_PlayerInfo_AllowIdleAnim
===============
*/
static qboolean UIE_PlayerInfo_AllowIdleAnim( model_t *m, int anim ) {
	int i;
	int prev;
	qboolean hasWeapon;
	qboolean isDeath;

	if ( anim == 0 || anim == ANIM_IDLE || anim == ANIM_WEAPON10 || anim == ANIM_CHAT ) {
		return qfalse;
	}

	if ( anim == ANIM_SWIM && random() > 0.3f ) {
		return qfalse;
	}

	hasWeapon = qfalse;
	isDeath = UIE_IsDeathAnim( anim );
	for ( i = 0; i < MAX_IDLE_ANIMS; i++ ) {
		prev = m->idleAnimCount[i];
		if ( prev == anim ) {
			return qfalse;
		}
		if ( UIE_IsWeaponAnim( prev ) ) {
			hasWeapon = qtrue;
		}
		if ( isDeath && UIE_IsDeathAnim( prev ) ) {
			return qfalse;
		}
	}

	if ( anim == ANIM_ATTACK && UIE_IsDeathAnim( m->anim ) ) {
		return qfalse;
	}

	if ( UIE_IsWeaponAnim( anim ) ) {
		if ( hasWeapon ) {
			return qfalse;
		}
		if ( anim == m->lastWeaponAnim ) {
			return qfalse;
		}
		m->lastWeaponAnim = anim;
	}

	if ( isDeath && random() < 0.25f ) {
		return qfalse;
	}

	return qtrue;
}


/*
===============
UIE_PlayerInfo_FireDelay
===============
*/
static int UIE_PlayerInfo_FireDelay( playerInfo_t *pi ) {
	int delay;

	delay = 0;
	switch ( pi->currentWeapon ) {
	case WP_GAUNTLET:
	default:
		delay = 800;
		break;
	case WP_LIGHTNING:
		delay = 50;
		break;
	case WP_SHOTGUN:
		delay = 1000;
		break;
	case WP_MACHINEGUN:
		delay = 100;
		break;
	case WP_GRENADE_LAUNCHER:
		delay = 800;
		break;
	case WP_ROCKET_LAUNCHER:
		delay = 800;
		break;
	case WP_PLASMAGUN:
		delay = 100;
		break;
	case WP_RAILGUN:
		delay = 1500;
		break;
	case WP_BFG:
		delay = 200;
		break;
	case WP_GRAPPLING_HOOK:
		delay = 400;
		break;
	}

	return delay;
}


/*
===============
UIE_PlayerInfo_UpdateIdleAnim
===============
*/
static void UIE_PlayerInfo_UpdateIdleAnim( model_t *m ) {
	int anim;
	int duration;
	int fireDelay;

	if ( s_timedAnim ) {
		anim = s_timedAnim;
		s_timedAnim = 0;
	} else do {
		do {
			anim = UIE_Random( 33 );
		} while ( anim == 23 || anim == 24 || anim == 25 );
	} while ( !UIE_PlayerInfo_AllowIdleAnim( m, anim ) );

	duration = 5000;
	switch ( anim ) {
	case ANIM_RUN:
		break;
	case ANIM_JUMP:
		duration = 3000;
		break;
	case ANIM_LOOKUP:
	case ANIM_LOOKDOWN:
		duration = 2500;
		break;
	case ANIM_WEAPON1:
	case ANIM_WEAPON2:
	case ANIM_WEAPON3:
	case ANIM_WEAPON4:
	case ANIM_WEAPON5:
	case ANIM_WEAPON6:
	case ANIM_WEAPON7:
	case ANIM_WEAPON8:
	case ANIM_WEAPON9:
	case ANIM_WEAPON10:
		if ( m->bIdleAnim && random() < 0.3f )
			s_timedAnim = ANIM_ATTACK;
		duration = 3000;
		break;
	case ANIM_ATTACK:
		fireDelay = UIE_PlayerInfo_FireDelay( &m->playerinfo );
		duration = 4000;
		m->shotsRemaining = 0;
		if ( fireDelay ) {
			m->nextShotTime = uis.realtime + fireDelay;
			m->shotsRemaining = 2892 / fireDelay + 1;
		}
		break;
	case ANIM_GESTURE:
		duration = 5000;
		break;
	case ANIM_DIE:
	case ANIM_DIE2:
	case ANIM_DIE3:
		duration = 5000;
		break;
	case ANIM_CHAT:
		duration = 2000;
		break;
	}

	if ( anim != ANIM_ATTACK ) {
		m->shotsRemaining = 0;
		m->playerinfo.humTimer = 0;
		m->playerinfo.attackSoundTimer = 0;
	}

	if ( m->bIdleAnim ) {
		m->idleAnimCount[ m->idleIndex++ ] = anim;
		if ( m->idleIndex == MAX_IDLE_ANIMS ) {
			m->idleIndex = 0;
		}
	}

	if ( UIE_IsDeathAnim( m->anim ) || m->anim == ANIM_GESTURE || m->anim == ANIM_JUMP || m->anim == ANIM_ATTACK ) {
		m->playerTorso = TORSO_STAND;
		m->playerLegs = LEGS_IDLE;
		m->playerWeapon = -1;
		if ( m->bIdleAnim ) {
			switch ( UIE_Random( 5 ) ) {
			default:
			case 0:
				m->playerLegs = LEGS_IDLE;
				break;
			case 1:
				m->playerLegs = LEGS_RUN;
				break;
			case 2:
				m->playerLegs = LEGS_WALK;
				break;
			case 3:
				m->playerLegs = LEGS_IDLECR;
				break;
			case 4:
				m->playerLegs = LEGS_BACK;
				break;
			case 5:
				m->playerLegs = LEGS_SWIM;
				break;
			}
		}
	}

	UIE_PlayerInfo_ChangeAnimation( m, anim );
	m->nextIdleTime = uis.realtime + duration;
}


/*
===============
UIE_PlayerInfo_ChangeTimedAnimation
===============
*/
void UIE_PlayerInfo_ChangeTimedAnimation( model_t *m, int anim ) {
	if ( s_crashDetected ) {
		return;
	}
	s_timedAnim = anim;
	UIE_PlayerInfo_UpdateIdleAnim( m );
}


/*
===============
UIE_PlayerInfo_CursorMoved
===============
*/
static qboolean UIE_PlayerInfo_CursorMoved( model_t *m ) {
	if ( uis.cursorx != m->cursorx || uis.cursory != m->cursory ) {
		if ( m->bIdleAnim ) {
			UIE_PlayerInfo_ChangeAnimation( m, ANIM_IDLE );
			m->bIdleAnim = qfalse;
		}
		m->cursorx = uis.cursorx;
		m->cursory = uis.cursory;
		return qtrue;
	}
	return qfalse;
}


/*
===============
UIE_PlayerInfo_ModelAngles
===============
*/
static void UIE_PlayerInfo_ModelAngles( model_t *m ) {
	menubitmap_s *b;
	vec3_t cursorDir;

	b = &m->bitmap;
	cursorDir[0] = 175.0f;
	cursorDir[1] = (float)( m->cursorx - ( b->generic.x + b->width / 4 ) );
	cursorDir[2] = (float)( m->cursory - ( b->generic.y + b->height / 4 ) );

	VectorClear( m->viewangles );
	VectorClear( m->moveangles );
	vectoangles( cursorDir, m->viewangles );

	if ( m->spin.active && m->spin.speed != 0 ) {
		m->viewangles[YAW] = 0;
	}

	VectorCopy( m->viewangles, m->moveangles );

	if ( m->bIdleAnim ) {
		if ( m->viewangles[PITCH] > 20.0f ) {
			m->viewangles[PITCH] = 20.0f;
		} else if ( m->viewangles[PITCH] < -20.0f ) {
			m->viewangles[PITCH] = -20.0f;
		}
	}

	if ( UIE_IsDeathAnim( m->anim ) ) {
		m->viewangles[PITCH] = 0;
	}

	m->viewangles[PITCH] = -m->viewangles[PITCH];
	m->viewangles[YAW] += 180.0f;

	UIE_PlayerInfo_AdjustAnimAngles( m );

	VectorCopy( m->viewangles, m->playerinfo.viewAngles );
	VectorCopy( m->moveangles, m->playerinfo.moveAngles );
}


/*
===============
UIE_PlayerInfo_LoadModel
===============
*/
static void UIE_PlayerInfo_LoadModel( model_t *m ) {
	char modelName[MAX_QPATH];
	const char *bodyStr;
	const char *fallback;
	const char *slash;
	vec3_t viewAngles;
	vec3_t moveAngles;
	int i;

	if ( m->bForceUpdate ) {
		VectorCopy( m->playerinfo.viewAngles, viewAngles );
		VectorCopy( m->playerinfo.moveAngles, moveAngles );
	} else {
		VectorClear( viewAngles );
		VectorClear( moveAngles );
		viewAngles[YAW] = 150.0f;
	}

	s_timedAnim = ANIM_IDLE;

	memset( &m->playerinfo, 0, sizeof( playerInfo_t ) );
	memset( &s_playerSounds, 0, sizeof( s_playerSounds ) );

	VectorCopy( viewAngles, m->viewangles );
	VectorCopy( moveAngles, m->moveangles );
	VectorCopy( viewAngles, m->playerinfo.viewAngles );
	VectorCopy( moveAngles, m->playerinfo.moveAngles );
	m->bUnknownModel = qfalse;

	if ( !UI_PlayerInfo_SetModel( m, s_lastWeapon ) ) {
		m->bForceUpdate = qfalse;
		return;
	}

	if ( !s_sfxCached ) {
		UIE_PlayerInfo_Cache();
	}

	slash = NULL;
	fallback = "sarge";
	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		bodyStr = m->modelskin;
		break;
	case MODELTYPE_TEAM:
		bodyStr = m->team_modelskin;
		break;
	case MODELTYPE_ENEMY:
		bodyStr = m->enemy_modelskin;
		break;
	}

	slash = strchr( bodyStr, '/' );
	if ( slash ) {
		Q_strncpyz( modelName, bodyStr, slash - bodyStr + 1 );
	} else {
		strcpy( modelName, bodyStr );
	}

	s_playerSounds.taunt = trap_S_RegisterSound( va( "sound/player/%s/taunt.wav", modelName ), qfalse );
	if ( !s_playerSounds.taunt )
		s_playerSounds.taunt = trap_S_RegisterSound( va( "sound/player/%s/taunt.wav", fallback ), qfalse );

	s_playerSounds.death[0] = trap_S_RegisterSound( va( "sound/player/%s/death1.wav", modelName ), qfalse );
	if ( !s_playerSounds.death[0] )
		s_playerSounds.death[0] = trap_S_RegisterSound( va( "sound/player/%s/death1.wav", fallback ), qfalse );
	s_playerSounds.death[1] = trap_S_RegisterSound( va( "sound/player/%s/death2.wav", modelName ), qfalse );
	if ( !s_playerSounds.death[1] )
		s_playerSounds.death[1] = trap_S_RegisterSound( va( "sound/player/%s/death2.wav", fallback ), qfalse );
	s_playerSounds.death[2] = trap_S_RegisterSound( va( "sound/player/%s/death3.wav", modelName ), qfalse );
	if ( !s_playerSounds.death[2] )
		s_playerSounds.death[2] = trap_S_RegisterSound( va( "sound/player/%s/death3.wav", fallback ), qfalse );

	s_playerSounds.jump = trap_S_RegisterSound( va( "sound/player/%s/jump1.wav", modelName ), qfalse );
	if ( !s_playerSounds.jump )
		s_playerSounds.jump = trap_S_RegisterSound( va( "sound/player/%s/jump1.wav", fallback ), qfalse );

	s_playerSounds.land = trap_S_RegisterSound( "sound/player/land1.wav", qfalse );
	s_playerSounds.weaponChange = trap_S_RegisterSound( "sound/weapons/change.wav", qfalse );

	for ( i = 0; i < 4; i++ ) {
		s_playerSounds.footsteps[i] = trap_S_RegisterSound( va( "sound/player/footsteps/%s%i.wav", footstep_names[s_playerSounds.footstepType], i + 1 ), qfalse );
	}

	UIE_PlayerInfo_ChangeAnimation( m, ANIM_IDLE );
	m->cursorx = m->cursory = -1;
	m->nextIdleTime = 0;
}


/*
===============
UIE_PlayerInfo_ChangeAnimation
===============
*/
void UIE_PlayerInfo_ChangeAnimation( model_t *m, int anim ) {
	if ( s_crashDetected ) {
		return;
	}
	m->anim = anim;
	UIE_PlayerInfo_ApplyAnim( m );
	UIE_PlayerInfo_ModelAngles( m );
	UI_PlayerInfo_SetInfo( &m->playerinfo, m->playerLegs, m->playerTorso, m->viewangles, m->moveangles, m->playerWeapon, m->playerChat );
}


/*
===============
UIE_CrashProtection_Begin / Clear
===============
*/
static void UIE_CrashProtection_Begin( void ) {
	int val;

	if ( !s_crashInit ) {
		return;
	}
	s_crashInit = qfalse;
	val = (int)trap_Cvar_VariableValue( "uie_crashprotection" );
	if ( val ) {
		s_crashDetected = qtrue;
		return;
	}
	trap_Cvar_Create( "uie_crashprotection", "0", CVAR_ROM );
	trap_Cvar_Set( "uie_crashprotection", "1" );
}

static void UIE_CrashProtection_Clear( void ) {
	trap_Cvar_Set( "uie_crashprotection", "0" );
}


/*
===============
UIE_PlayerInfo_InitModel
===============
*/
void UIE_PlayerInfo_InitModel( model_t *m ) {
	char buf[MAX_QPATH];
	int i;

	UIE_CrashProtection_Begin();
	if ( s_crashDetected ) {
		return;
	}

	trap_Cvar_VariableStringBuffer( "model", buf, sizeof( buf ) );
	strcpy( m->modelskin, buf );

	trap_Cvar_VariableStringBuffer( "headmodel", buf, sizeof( buf ) );
	strcpy( m->headskin, buf );

	trap_Cvar_VariableStringBuffer( "team_model", buf, sizeof( buf ) );
	strcpy( m->team_modelskin, buf );

	trap_Cvar_VariableStringBuffer( "team_headmodel", buf, sizeof( buf ) );
	strcpy( m->team_headskin, buf );

	trap_Cvar_VariableStringBuffer( "cg_enemymodel", buf, sizeof( buf ) );
	strcpy( m->enemy_modelskin, buf );

	trap_Cvar_VariableStringBuffer( "cg_enemyheadmodel", buf, sizeof( buf ) );
	strcpy( m->enemy_headskin, buf );

	for ( i = 0; i < MAX_IDLE_ANIMS; i++ ) {
		m->idleAnimCount[i] = ANIM_IDLE;
	}

	UIE_PlayerInfo_LoadModel( m );
}


/*
===============
UIE_PlayerInfo_UpdateTimers
===============
*/
static void UIE_PlayerInfo_UpdateTimers( model_t *m ) {
	playerInfo_t *pi;
	int weapon;

	pi = &m->playerinfo;
	weapon = pi->weapon;

	if ( m->shotsRemaining && uis.realtime > m->nextShotTime ) {
		m->shotsRemaining--;
		UIE_PlayerInfo_ChangeAnimation( m, ANIM_ATTACK );
		if ( m->shotsRemaining ) {
			m->nextShotTime = uis.realtime + UIE_PlayerInfo_FireDelay( &m->playerinfo );
		}
	}

	if ( ( weapon == WP_LIGHTNING || weapon == WP_GAUNTLET ) && pi->humTimer > 0 ) {
		pi->humTimer -= uis.frametime;
		if ( pi->humTimer <= 0 && m->shotsRemaining ) {
			trap_S_StartLocalSound( s_weaponSounds.hum[weapon], CHAN_ITEM );
			pi->humTimer = 965;
		}
	}

	if ( pi->attackSoundTimer > 0 ) {
		pi->attackSoundTimer -= uis.frametime;
		if ( pi->attackSoundTimer <= 0 ) {
			pi->attackSoundTimer = 0;
			UIE_PlayerInfo_PlayWeaponFireSound( pi );
		}
	}

	if ( uis.realtime >= m->nextIdleTime && !m->bNoIdleAnim ) {
		m->bIdleAnim = qtrue;
		UIE_PlayerInfo_UpdateIdleAnim( m );
	}
}


/*
===============
UIE_PlayerInfo_DrawTeamModel / GetTeamModel
===============
*/
void UIE_PlayerInfo_DrawTeamModel( model_t *m, int team ) {
	if ( team != s_teammodel ) {
		s_teammodel = team;
		m->bForceUpdate = qtrue;
	}
}

int UIE_PlayerInfo_GetTeamModel( void ) {
	return s_teammodel;
}


/*
===============
UIE_ModelSkin / UIE_ModelName
===============
*/
const char *UIE_ModelSkin( const char *modelname ) {
	const char *slash;

	s_skinBuf[0] = '\0';
	if ( !modelname || !modelname[0] ) {
		slash = "default";
	} else {
		slash = strchr( modelname, '/' );
		if ( !slash ) {
			slash = "default";
		} else {
			slash++;
		}
	}
	strcpy( s_skinBuf, slash );
	return s_skinBuf;
}

const char *UIE_ModelName( const char *modelname ) {
	const char *slash;

	s_modelBuf[0] = '\0';
	if ( !modelname || !modelname[0] ) {
		strcpy( s_modelBuf, "sarge" );
		return s_modelBuf;
	}
	slash = strchr( modelname, '/' );
	if ( slash ) {
		Q_strncpyz( s_modelBuf, modelname, (int)( slash - modelname ) + 1 );
	} else {
		strcpy( s_modelBuf, modelname );
	}
	return s_modelBuf;
}


static int			s_usePromodeSkins = 0;

/*
===============
UIE_PlayerInfo_DrawModel
===============
*/
void UIE_PlayerInfo_DrawModel( model_t *m ) {
	menubitmap_s *b;
	char buf[MAX_QPATH];
	qboolean dmChanged;
	qboolean teamChanged;
	qboolean enemyChanged = qfalse;
	int teamModel;
	float unused;

	b = &m->bitmap;

	if ( s_crashDetected ) {
		UI_DrawProportionalString( b->generic.x, b->generic.y + b->height / 2, "CRASH DETECTED", UI_LEFT, color_white );
		return;
	}

	if ( s_crashFrames > 0 ) {
		s_crashFrames--;
		if ( s_crashFrames == 0 ) {
			UIE_CrashProtection_Clear();
		}
	}

	if ( trap_MemoryRemaining() <= 5 * 1024 * 1024 ) {
		UI_DrawProportionalString( b->generic.x, b->generic.y + b->height / 2, "LOW MEMORY", UI_LEFT, color_white );
		return;
	}

	dmChanged = qfalse;
	teamChanged = qfalse;
	teamModel = UIE_PlayerInfo_GetTeamModel();

	if ( !m->bNoAutoUpdate ) {
		qboolean promodeChanged = qfalse;
		char pmBuf[5];

		trap_Cvar_VariableStringBuffer( "cg_usepromodeskins", pmBuf, sizeof( pmBuf ) );
		if ( s_usePromodeSkins != atoi( pmBuf ) ) {
			s_usePromodeSkins = atoi( pmBuf );
			promodeChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "model", buf, MAX_QPATH );
		if ( ( Q_stricmp( buf, m->modelskin ) != 0 && s_usePromodeSkins != m->bPromode ) || promodeChanged ) {
			if ( s_usePromodeSkins ) {
				char *p = strstr( buf, "/" );
				if ( !p ) {
					p = buf + strlen( buf );
				}
				*p = '/'; p++;
				*p = 'p'; p++;
				*p = 'm'; p++;
				*p = '\0';
				m->bPromode = qtrue;
			} else {
				m->bPromode = qfalse;
			}
			strcpy( m->modelskin, buf );
			dmChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "headmodel", buf, MAX_QPATH );
		if ( ( Q_stricmp( buf, m->headskin ) != 0 && s_usePromodeSkins != m->bPromode ) || promodeChanged ) {
			if ( s_usePromodeSkins ) {
				char *p = strstr( buf, "/" );
				if ( !p ) {
					p = buf + strlen( buf );
				}
				*p = '/'; p++;
				*p = 'p'; p++;
				*p = 'm'; p++;
				*p = '\0';
				m->bPromode = qtrue;
			} else {
				m->bPromode = qfalse;
			}
			strcpy( m->headskin, buf );
			dmChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "team_model", buf, MAX_QPATH );
		if ( Q_stricmp( buf, m->team_modelskin ) != 0 ) {
			strcpy( m->team_modelskin, buf );
			teamChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "team_headmodel", buf, MAX_QPATH );
		if ( Q_stricmp( buf, m->team_headskin ) != 0 ) {
			strcpy( m->team_headskin, buf );
			teamChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "cg_enemymodel", buf, MAX_QPATH );
		if ( ( Q_stricmp( buf, m->enemy_modelskin ) != 0 && s_usePromodeSkins != m->bPromode ) || promodeChanged ) {
			if ( s_usePromodeSkins ) {
				char *p = strstr( buf, "/" );
				if ( !p ) {
					p = buf + strlen( buf );
				}
				*p = '/'; p++;
				*p = 'p'; p++;
				*p = 'm'; p++;
				*p = '\0';
				m->bPromode = qtrue;
			} else {
				m->bPromode = qfalse;
			}
			strcpy( m->enemy_modelskin, buf );
			enemyChanged = qtrue;
		}

		trap_Cvar_VariableStringBuffer( "cg_enemyheadmodel", buf, MAX_QPATH );
		if ( ( Q_stricmp( buf, m->enemy_headskin ) != 0 && s_usePromodeSkins != m->bPromode ) || promodeChanged ) {
			if ( s_usePromodeSkins ) {
				char *p = strstr( buf, "/" );
				if ( !p ) {
					p = buf + strlen( buf );
				}
				*p = '/'; p++;
				*p = 'p'; p++;
				*p = 'm'; p++;
				*p = '\0';
				m->bPromode = qtrue;
			} else {
				m->bPromode = qfalse;
			}
			strcpy( m->enemy_headskin, buf );
			enemyChanged = qtrue;
		}

		if ( ( dmChanged && teamModel == MODELTYPE_DM ) ||
			 ( teamChanged && teamModel == MODELTYPE_TEAM ) ||
			 ( enemyChanged && teamModel == MODELTYPE_ENEMY ) ) {
			m->bForceUpdate = qtrue;
		}
	}

	if ( m->bForceUpdate || uis.firstdraw ) {
		UIE_PlayerInfo_LoadModel( m );
	}

	if ( m->bUnknownModel ) {
		UI_DrawProportionalString( b->generic.x, b->generic.y + b->height / 2, "UNKNOWN MODEL", UI_LEFT, color_white );
		return;
	}

	if ( m->bUnknownHead ) {
		UI_DrawProportionalString( b->generic.x, b->generic.y + b->height / 2, "UNKNOWN HEAD", UI_LEFT, color_white );
		return;
	}

	if ( UIE_PlayerInfo_CursorMoved( m ) || m->bForceUpdate ) {
		UIE_PlayerInfo_ModelAngles( m );
		if ( !m->bAllowShot ) {
			m->shotsRemaining = 0;
			m->playerinfo.attackSoundTimer = 0;
		}
		m->nextIdleTime = uis.realtime + 8000;
	}
	m->bForceUpdate = qfalse;
	unused = random();

	UIE_PlayerInfo_UpdateTimers( m );
	UI_DrawPlayerModel( b->generic.x, b->generic.y, b->width, b->height, m, (int)( (float)uis.realtime / 1.7f ) );
	UIE_PlayerInfo_CheckFootsteps( &m->playerinfo );
}


/*
===============
UIE_ModelRotate_Event
===============
*/
void UIE_ModelRotate_Event( modelRotate_t *spin, int id ) {
	spin->pause.generic.flags &= ~QMF_HIGHLIGHT;
	spin->pause.generic.flags |= QMF_PULSEIFFOCUS;

	switch ( id ) {
	case MODELSPIN_LEFT:
		spin->paused = qfalse;
		if ( spin->speed > -6 )
			spin->speed--;
		break;
	case MODELSPIN_RIGHT:
		spin->paused = qfalse;
		if ( spin->speed < 6 )
			spin->speed++;
		break;
	case MODELSPIN_STOP:
		spin->paused = qfalse;
		spin->speed = 0;
		spin->angle = 0;
		break;
	case MODELSPIN_PAUSE:
		if ( spin->paused ) {
			spin->paused = qfalse;
		} else {
			spin->pause.generic.flags |= QMF_HIGHLIGHT;
			spin->pause.generic.flags &= ~QMF_PULSEIFFOCUS;
			spin->paused = qtrue;
		}
		break;
	}
}


/*
===============
UIE_ModelRotate_Init
===============
*/
void UIE_ModelRotate_Init( menuframework_s *menu, modelRotate_t *spin, void (*callback)(void *ptr, int event), int x, int y ) {
	spin->angle = 0;
	spin->speed = 0;
	spin->paused = qtrue;

	spin->left.generic.type     = MTYPE_BITMAP;
	spin->left.generic.name     = MODELSPIN_ROTATE_LEFT;
	spin->left.generic.flags    = QMF_PULSEIFFOCUS;
	spin->left.generic.callback = callback;
	spin->left.generic.id       = MODELSPIN_LEFT;
	spin->left.generic.x        = x;
	spin->left.generic.y        = y;
	spin->left.width            = 32;
	spin->left.height           = 32;
	spin->left.focuspic         = MODELSPIN_ROTATE_LEFT1;

	spin->right.generic.type     = MTYPE_BITMAP;
	spin->right.generic.name     = MODELSPIN_ROTATE_RIGHT;
	spin->right.generic.flags    = QMF_PULSEIFFOCUS;
	spin->right.generic.callback = callback;
	spin->right.generic.id       = MODELSPIN_RIGHT;
	spin->right.generic.x        = x + 32;
	spin->right.generic.y        = y;
	spin->right.width            = 32;
	spin->right.height           = 32;
	spin->right.focuspic         = MODELSPIN_ROTATE_RIGHT1;

	spin->stop.generic.type     = MTYPE_BITMAP;
	spin->stop.generic.name     = MODELSPIN_ROTATE_STOP;
	spin->stop.generic.flags    = QMF_PULSEIFFOCUS;
	spin->stop.generic.callback = callback;
	spin->stop.generic.id       = MODELSPIN_STOP;
	spin->stop.generic.x        = x;
	spin->stop.generic.y        = y + 32;
	spin->stop.width            = 32;
	spin->stop.height           = 32;
	spin->stop.focuspic         = MODELSPIN_ROTATE_STOP1;

	spin->pause.generic.type     = MTYPE_BITMAP;
	spin->pause.generic.name     = MODELSPIN_ROTATE_PAUSE;
	spin->pause.generic.flags    = QMF_PULSEIFFOCUS;
	spin->pause.generic.callback = callback;
	spin->pause.generic.id       = MODELSPIN_PAUSE;
	spin->pause.generic.x        = x + 32;
	spin->pause.generic.y        = y + 32;
	spin->pause.width            = 32;
	spin->pause.height           = 32;
	spin->pause.focuspic         = MODELSPIN_ROTATE_PAUSE1;

	Menu_AddItem( menu, &spin->left );
	Menu_AddItem( menu, &spin->right );
	Menu_AddItem( menu, &spin->stop );
	Menu_AddItem( menu, &spin->pause );

	spin->active = qtrue;
}
