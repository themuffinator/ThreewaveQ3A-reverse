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
// cg_draw.c -- draw all of the graphical elements during
// active (after loading) gameplay

#include "cg_local.h"
#include "keycodes.h"

int drawTeamOverlayModificationCount = -1;

int sortedTeamPlayers[TEAM_MAXOVERLAY];
int	numSortedTeamPlayers;

char systemChat[256];
char teamChat1[256];
char teamChat2[256];

/*
================
CG_DrawPortalChampion
================
*/
static void CG_DrawPortalChampion( void ) {
	int				i;
	portalInfo_t	*p;
	char			title[64];
	char			plural;
	vec4_t			gold;

	gold[0] = 1.0f;
	gold[1] = 0.7f;
	gold[2] = 0.0f;
	gold[3] = 1.0f;

	for ( i = 0; i < 64; i++ ) {
		if ( !strcmp( Q_strupr( portals[i].mapName ), Q_strupr( cg.portalChampion ) ) ) {
			p = &portals[i];
			if ( !strcmp( p->longName, "none" ) ) {
				Q_strncpyz( title, p->mapName, 20 );
			} else {
				strcpy( title, p->longName );
				if ( (int)strlen( title ) >= 20 ) {
					title[17] = ' ';
					title[18] = '.';
					title[19] = '.';
					title[20] = '.';
					title[21] = '\0';
				}
			}

			if ( p->votes == 1 ) {
				plural = '\0';
			} else {
				plural = 's';
			}

			CG_DrawStringExt( 512, 310, title, gold, qfalse, qfalse, 6, 6, 0 );
			CG_DrawStringExt( 512, 317, va( "Winner with %i vote%c", p->votes, plural ),
				gold, qfalse, qfalse, 6, 6, 0 );
			CG_DrawPic( 512, 176, 128, 128, p->levelshot );
			return;
		}
	}
}

/*
==============
CG_DrawField

Draws large numbers for status bar and powerups
==============
*/
static void CG_DrawField( int x, int y, int width, int value ) {
	char	num[16], *ptr;
	int		l;
	int		frame;

	if ( width < 1 ) {
		return;
	}

	// draw number string
	if ( width > 5 ) {
		width = 5;
	}

	switch ( width ) {
	case 1:
		value = value > 9 ? 9 : value;
		value = value < 0 ? 0 : value;
		break;
	case 2:
		value = value > 99 ? 99 : value;
		value = value < -9 ? -9 : value;
		break;
	case 3:
		value = value > 999 ? 999 : value;
		value = value < -99 ? -99 : value;
		break;
	case 4:
		value = value > 9999 ? 9999 : value;
		value = value < -999 ? -999 : value;
		break;
	}

	Com_sprintf( num, sizeof( num ), "%i", value );
	l = strlen( num );
	if ( l > width ) {
		l = width;
	}
	x += 2 + CHAR_WIDTH * ( width - l );

	ptr = num;
	while ( *ptr && l ) {
		if ( *ptr == '-' ) {
			frame = STAT_MINUS;
		} else {
			frame = *ptr - '0';
		}

		CG_DrawPic( x, y, CHAR_WIDTH, CHAR_HEIGHT, cgs.media.numberShaders[frame] );
		x += CHAR_WIDTH;
		ptr++;
		l--;
	}
}

/*
================
CG_Draw3DModel
================
*/
void CG_Draw3DModel( float x, float y, float w, float h, qhandle_t model, qhandle_t skin, vec3_t origin, vec3_t angles, int clientNum ) {
	refdef_t		refdef;
	refEntity_t		ent;

	if ( !cg_draw3dIcons.integer || !cg_drawIcons.integer ) {
		return;
	}

	CG_AdjustFrom640( &x, &y, &w, &h );

	memset( &refdef, 0, sizeof( refdef ) );

	memset( &ent, 0, sizeof( ent ) );
	AnglesToAxis( angles, ent.axis );
	VectorCopy( origin, ent.origin );
	ent.hModel = model;
	ent.customSkin = skin;
	ent.renderfx = RF_NOSHADOW;		// no stencil shadows

	refdef.rdflags = RDF_NOWORLDMODEL;

	AxisClear( refdef.viewaxis );

	refdef.fov_x = 30;
	refdef.fov_y = 30;

	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;

	refdef.time = cg.time;

	if ( clientNum != -1 ) {
		float *c = CG_GetClientColor( clientNum, 1 );
		ent.shaderRGBA[0] = (byte)( 255.0f * c[0] );
		ent.shaderRGBA[1] = (byte)( 255.0f * c[1] );
		ent.shaderRGBA[2] = (byte)( 255.0f * c[2] );
		ent.shaderRGBA[3] = (byte)( 255.0f * c[3] );
	}

	trap_R_ClearScene();
	trap_R_AddRefEntityToScene( &ent );
	trap_R_RenderScene( &refdef );
}

/*
================
CG_DrawHead

Used for both the status bar and the scoreboard
================
*/
void CG_DrawHead( float x, float y, float w, float h, int clientNum, vec3_t headAngles ) {
	clipHandle_t	cm;
	clientInfo_t	*ci;
	float			len;
	vec3_t			origin;
	vec3_t			mins, maxs;

	ci = &cgs.clientinfo[ clientNum ];

	if ( cg_draw3dIcons.integer ) {
		cm = ci->headModel;
		if ( !cm ) {
			return;
		}

		// offset the origin y and z to center the head
		trap_R_ModelBounds( cm, mins, maxs );

		origin[2] = -0.5 * ( mins[2] + maxs[2] );
		origin[1] = 0.5 * ( mins[1] + maxs[1] );

		// calculate distance so the head nearly fills the box
		// assume heads are taller than wide
		len = 0.7 * ( maxs[2] - mins[2] );
		origin[0] = len / 0.268;	// len / tan( fov/2 )

		// allow per-model tweaking
		VectorAdd( origin, ci->headOffset, origin );

		CG_Draw3DModel( x, y, w, h, ci->headModel, ci->headSkin, origin, headAngles, clientNum );
	} else if ( cg_drawIcons.integer ) {
		CG_DrawPic( x, y, w, h, ci->modelIcon );
	}

	// if they are deferred, draw a cross out
	if ( ci->deferred ) {
		CG_DrawPic( x, y, w, h, cgs.media.deferShader );
	}
}

/*
================
CG_DrawCoachHead
================
*/
void CG_DrawCoachHead( float x, float y, float w, float h, int scoreIndex, vec3_t headAngles ) {
	clipHandle_t	cm;
	clientInfo_t	*ci;
	float			len;
	vec3_t			origin;
	vec3_t			mins, maxs;

	if ( cg.scores[scoreIndex].coachTeam == TEAM_RED ) {
		ci = &cgs.media.orbbRedClient;
	} else if ( cg.scores[scoreIndex].coachTeam == TEAM_BLUE ) {
		ci = &cgs.media.orbbBlueClient;
	} else {
		ci = NULL;
		return;
	}

	if ( cg_draw3dIcons.integer ) {
		cm = ci->headModel;
		if ( !cm ) {
			return;
		}

		trap_R_ModelBounds( cm, mins, maxs );

		origin[2] = -0.5f * ( mins[2] + maxs[2] );
		origin[1] = 0.5f * ( mins[1] + maxs[1] );
		len = 0.7f * ( maxs[2] - mins[2] );
		origin[0] = len / 0.268f;

		VectorAdd( origin, ci->headOffset, origin );

		CG_Draw3DModel( x, y, w, h, ci->headModel, ci->headSkin, origin, headAngles, scoreIndex );
	} else if ( cg_drawIcons.integer ) {
		CG_DrawPic( x, y, w, h, ci->modelIcon );
	}

	if ( ci->deferred ) {
		CG_DrawPic( x, y, w, h, cgs.media.deferShader );
	}
}

/*
================
CG_DrawFlagModel

Used for both the status bar and the scoreboard
================
*/
void CG_DrawFlagModel( float x, float y, float w, float h, int team, qboolean force2D ) {
	qhandle_t		cm;
	float			len;
	vec3_t			origin, angles;
	vec3_t			mins, maxs;
	qhandle_t		handle;

	if ( !force2D && cg_draw3dIcons.integer ) {

		VectorClear( angles );

		cm = cgs.media.redFlagModel;

		// offset the origin y and z to center the flag
		trap_R_ModelBounds( cm, mins, maxs );

		origin[2] = -0.5 * ( mins[2] + maxs[2] );
		origin[1] = 0.5 * ( mins[1] + maxs[1] );

		// calculate distance so the flag nearly fills the box
		// assume heads are taller than wide
		len = 0.5 * ( maxs[2] - mins[2] );
		origin[0] = len / 0.268;	// len / tan( fov/2 )

		angles[YAW] = 60 * sin( cg.time / 2000.0 );

		if ( team == TEAM_RED ) {
			handle = cgs.media.redFlagModel;
		} else if ( team == TEAM_BLUE ) {
			handle = cgs.media.blueFlagModel;
		} else if ( team == TEAM_FREE ) {
			handle = cgs.media.whiteFlagModel;
		} else {
			return;
		}
		CG_Draw3DModel( x, y, w, h, handle, 0, origin, angles, -1 );
	} else if ( cg_drawIcons.integer ) {
		gitem_t *item;

		if ( team == TEAM_RED ) {
			item = BG_FindItemForPowerup( PW_REDFLAG );
		} else if ( team == TEAM_BLUE ) {
			item = BG_FindItemForPowerup( PW_BLUEFLAG );
		} else if ( team == TEAM_FREE ) {
			item = BG_FindItemForPowerup( PW_NEUTRALFLAG );
		} else {
			return;
		}
		if ( item ) {
			CG_DrawPic( x, y, w, h, cg_items[ ITEM_INDEX( item ) ].icon );
		}
	}
}

/*
================
CG_DrawStatusBarHead
================
*/
static void CG_DrawStatusBarHead( float x ) {
	vec3_t		angles;
	float		size, stretch;
	float		frac;

	VectorClear( angles );

	if ( cg.damageTime && cg.time - cg.damageTime < DAMAGE_TIME ) {
		frac = (float)( cg.time - cg.damageTime ) / DAMAGE_TIME;
		size = ICON_SIZE * 1.25 * ( 1.5 - frac * 0.5 );

		stretch = size - ICON_SIZE * 1.25;
		// kick in the direction of damage
		x -= stretch * 0.5 + cg.damageX * stretch * 0.5;

		cg.headStartYaw = 180 + cg.damageX * 45;

		cg.headEndYaw = 180 + 20 * cos( crandom() * M_PI );
		cg.headEndPitch = 5 * cos( crandom() * M_PI );

		cg.headStartTime = cg.time;
		cg.headEndTime = cg.time + 100 + random() * 2000;
	} else {
		if ( cg.time >= cg.headEndTime ) {
			// select a new head angle
			cg.headStartYaw = cg.headEndYaw;
			cg.headStartPitch = cg.headEndPitch;
			cg.headStartTime = cg.headEndTime;
			cg.headEndTime = cg.time + 100 + random() * 2000;

			cg.headEndYaw = 180 + 20 * cos( crandom() * M_PI );
			cg.headEndPitch = 5 * cos( crandom() * M_PI );
		}

		size = ICON_SIZE * 1.25;
	}

	// if the server was frozen for a while we may have a bad head start time
	if ( cg.headStartTime > cg.time ) {
		cg.headStartTime = cg.time;
	}

	frac = ( cg.time - cg.headStartTime ) / (float)( cg.headEndTime - cg.headStartTime );
	frac = frac * frac * ( 3 - 2 * frac );
	angles[YAW] = cg.headStartYaw + ( cg.headEndYaw - cg.headStartYaw ) * frac;
	angles[PITCH] = cg.headStartPitch + ( cg.headEndPitch - cg.headStartPitch ) * frac;

	CG_DrawHead( x, 480 - size, size, size,
				cg.snap->ps.clientNum, angles );
}

/*
================
CG_DrawStatusBarFlag
================
*/
static void CG_DrawStatusBarFlag( float x, int team ) {
	CG_DrawFlagModel( x, 480 - ICON_SIZE, ICON_SIZE, ICON_SIZE, team, qfalse );
}

/*
================
CG_DrawTeamBackground
================
*/
void CG_DrawTeamBackground( int x, int y, int w, int h, float alpha, int team ) {
	vec4_t		hcolor;

	hcolor[3] = alpha;
	if ( team == TEAM_RED ) {
		hcolor[0] = colorLtRed[0];
		hcolor[1] = colorLtRed[1];
		hcolor[2] = colorLtRed[2];
	} else if ( team == TEAM_BLUE ) {
		hcolor[0] = colorLtBlue[0];
		hcolor[1] = colorLtBlue[1];
		hcolor[2] = colorLtBlue[2];
	} else {
		return;
	}
	trap_R_SetColor( hcolor );
	CG_DrawPic( x, y, w, h, cgs.media.teamStatusBar );
	trap_R_SetColor( NULL );
}

/*
================
CG_DrawStatusBar
================
*/
static void CG_DrawStatusBar( void ) {
	int			color;
	centity_t	*cent;
	playerState_t	*ps;
	int			value;
	vec4_t		hcolor;
	vec3_t		angles;
	vec3_t		origin;
	static float colors[4][4] = {
		{ 1.0f, 0.69f, 0.0f, 1.0f },    // normal
		{ 1.0f, 0.2f, 0.2f, 1.0f },     // low health
		{ 0.5f, 0.5f, 0.5f, 1.0f },     // weapon firing
		{ 1.0f, 1.0f, 1.0f, 1.0f } };   // health > 100

	if ( cg_drawStatus.integer == 0 ) {
		return;
	}

	// draw the team background
	CG_DrawTeamBackground( 0, 420, 640, 60, 0.33f, cg.snap->ps.persistant[PERS_TEAM] );

	cent = &cg_entities[cg.snap->ps.clientNum];
	ps = &cg.snap->ps;

	VectorClear( angles );

	// draw any 3D icons first, so the changes back to 2D are minimized
	if ( cent->currentState.weapon && cg_weapons[ cent->currentState.weapon ].ammoModel ) {
		origin[0] = 70;
		origin[1] = 0;
		origin[2] = 0;
		angles[YAW] = 90 + 20 * sin( cg.time / 1000.0 );
		CG_Draw3DModel( CHAR_WIDTH * 3 + TEXT_ICON_SPACE, 432, ICON_SIZE, ICON_SIZE,
					   cg_weapons[ cent->currentState.weapon ].ammoModel, 0, origin, angles, -1 );
	}

	CG_DrawStatusBarHead( 185 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE );

	if ( cg.predictedPlayerState.powerups[PW_REDFLAG] ) {
		CG_DrawStatusBarFlag( 185 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE + ICON_SIZE, TEAM_RED );
	} else if ( cg.predictedPlayerState.powerups[PW_BLUEFLAG] ) {
		CG_DrawStatusBarFlag( 185 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE + ICON_SIZE, TEAM_BLUE );
	} else if ( cg.predictedPlayerState.powerups[PW_NEUTRALFLAG] ) {
		CG_DrawStatusBarFlag( 185 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE + ICON_SIZE, TEAM_FREE );
	}

	if ( ps->stats[ STAT_ARMOR ] ) {
		origin[0] = 90;
		origin[1] = 0;
		origin[2] = -10;
		angles[YAW] = ( cg.time & 2047 ) * 360 / 2048.0;
		if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
			qhandle_t model = cgs.media.armorModel;
			switch ( ps->stats[STAT_ARMOR_TYPE] ) {
			case ARMOR_GREEN:
				model = cgs.media.greenArmorModel;
				break;
			case ARMOR_YELLOW:
				model = cgs.media.armorModel;
				break;
			case ARMOR_RED:
				model = cgs.media.redArmorModel;
				break;
			}
			CG_Draw3DModel( 370 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE, 432, ICON_SIZE, ICON_SIZE,
						   model, 0, origin, angles, -1 );
		} else {
			CG_Draw3DModel( 370 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE, 432, ICON_SIZE, ICON_SIZE,
						   cgs.media.armorModel, 0, origin, angles, -1 );
		}
	}

	//
	// ammo
	//
	if ( cent->currentState.weapon ) {
		value = ps->ammo[cent->currentState.weapon];
		if ( value > -1 ) {
			if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING
				&& cg.predictedPlayerState.weaponTime > 100 ) {
				color = 2;	// dark grey
			} else {
				if ( value >= 0 ) {
					color = 0;
				} else {
					color = 1;
				}
			}
			trap_R_SetColor( colors[color] );
			CG_DrawField( 0, 432, 3, value );
			trap_R_SetColor( NULL );

			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				qhandle_t	icon;

				icon = cg_weapons[ cg.predictedPlayerState.weapon ].ammoIcon;
				if ( icon ) {
					CG_DrawPic( CHAR_WIDTH * 3 + TEXT_ICON_SPACE, 432, ICON_SIZE, ICON_SIZE, icon );
				}
			}
		}
	}

	//
	// health
	//
	value = ps->stats[STAT_HEALTH];
	if ( value > 100 ) {
		trap_R_SetColor( colors[3] );		// white
	} else if ( value > 25 ) {
		trap_R_SetColor( colors[0] );
	} else if ( value > 0 ) {
		color = ( cg.time >> 8 ) & 1;	// flash
		trap_R_SetColor( colors[color] );
	} else {
		trap_R_SetColor( colors[1] );	// red
	}

	CG_DrawField( 185, 432, 3, value );
	CG_ColorForHealth( hcolor );
	trap_R_SetColor( hcolor );

	//
	// armor
	//
	value = ps->stats[STAT_ARMOR];
	if ( value > 0 ) {
		qhandle_t icon = cgs.media.armorIcon;
		if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
			switch ( ps->stats[STAT_ARMOR_TYPE] ) {
			case ARMOR_GREEN:
				icon = cgs.media.greenArmorIcon;
				break;
			case ARMOR_RED:
				icon = cgs.media.redArmorIcon;
				break;
			default:
				icon = cgs.media.armorIcon;
				break;
			}
		}
		trap_R_SetColor( colors[0] );
		CG_DrawField( 370, 432, 3, value );
		trap_R_SetColor( NULL );
		if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
			CG_DrawPic( 370 + CHAR_WIDTH * 3 + TEXT_ICON_SPACE, 432, ICON_SIZE, ICON_SIZE, icon );
		}
	}
}

/*
================
CG_DrawFlagStatus

Retail Threewave flag status widget (carrier name / dropped location + icon)
================
*/
static void CG_DrawFlagStatus( float x, float y, float w, float h, int team ) {
	qhandle_t	cm;
	float		len;
	vec3_t		origin, angles;
	vec3_t		mins, maxs;
	qhandle_t	handle;

	if ( cgs.gametype <= GT_TEAM || cgs.gametype == GT_PORTAL || cgs.gametype == GT_ARENA ) {
		return;
	}
	if ( cgs.gametype == GT_1FCTF && team != TEAM_FREE ) {
		return;
	}
	if ( cgs.gametype == GT_CTFS && team == TEAM_FREE ) {
		return;
	}

	if ( cg_oldFlagStatus.integer ) {
		if ( team == TEAM_RED ) {
			if ( cgs.redflag == 1 ) {
				int				i;
				clientInfo_t	*ci;
				int				bx = 0;
				int				by = 0;
				int				bw = 0;
				int				bh = 0;
				vec4_t			bg;
				int				len;

				bg[0] = colorLtRed[0];
				bg[1] = colorLtRed[1];
				bg[2] = colorLtRed[2];
				bg[3] = 0.33f;

				ci = &cgs.clientinfo[cgs.redFlagCarrier];
				if ( !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid ) {
							if ( ci->powerups & ( 1 << PW_REDFLAG ) ) {
								cgs.redFlagCarrier = i;
								break;
							}
						}
					}
				}
				len = CG_DrawStrlen( ci->name );
				if ( len > 0 ) {
					if ( len > 12 ) {
						len = 12;
					}
					bx = 560 - 6 * len;
					by = 418;
					bw = 6 * len + 10;
					bh = 8;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, ci->name, colorWhite, qfalse, qfalse, 6, 6, 12 );
				}
			}
			if ( cgs.redflag == 2 ) {
				int			bx = 0;
				int			by = 0;
				int			bw = 0;
				int			bh = 0;
				const char	*loc = CG_ConfigString( CS_LOCATIONS + cgs.redFlagLoc );
				vec4_t		bg;
				int			len;

				bg[0] = colorLtRed[0];
				bg[1] = colorLtRed[1];
				bg[2] = colorLtRed[2];
				bg[3] = 0.33f;
				len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.redFlagLoc != 0 ) {
					bx = 560 - 6 * len;
					by = 418;
					bw = 6 * len + 10;
					bh = 8;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, loc, colorWhite, qfalse, qfalse, 6, 6, 128 );
				}
			}
			if ( cgs.redflag != 0 ) {
				trap_R_SetColor( colorLtRed );
				CG_DrawPic( x - 4, y, w - 6, h - 3, cgs.media.flagIconShaders[cgs.redflag] );
				trap_R_SetColor( NULL );
			}
		} else if ( team == TEAM_BLUE ) {
			if ( cgs.blueflag == 1 ) {
				int				i;
				clientInfo_t	*ci;
				int				len;
				vec4_t			bg;
				int				bx, by, bw, bh;

				bg[0] = colorLtBlue[0];
				bg[1] = colorLtBlue[1];
				bg[2] = colorLtBlue[2];
				bg[3] = 0.33f;

				ci = &cgs.clientinfo[cgs.blueFlagCarrier];
				if ( !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid ) {
							if ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) {
								cgs.blueFlagCarrier = i;
								break;
							}
						}
					}
				}
				len = CG_DrawStrlen( ci->name );
				if ( len > 12 ) {
					len = 12;
				}
				if ( len > 0 ) {
					bx = 560 - 6 * len;
					by = 427;
					bw = 6 * len + 50;
					bh = 8;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, ci->name, colorWhite, qfalse, qfalse, 6, 6, 12 );
				}
			}
			if ( cgs.blueflag == 2 ) {
				int			bx = 0;
				int			by = 0;
				int			bw = 0;
				int			bh = 0;
				const char	*loc = CG_ConfigString( CS_LOCATIONS + cgs.blueFlagLoc );
				vec4_t		bg;
				int			len;

				bg[0] = colorLtBlue[0];
				bg[1] = colorLtBlue[1];
				bg[2] = colorLtBlue[2];
				bg[3] = 0.33f;
				len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.blueFlagLoc != 0 ) {
					bx = 560 - 6 * len;
					by = 427;
					bw = 6 * len + 50;
					bh = 8;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, loc, colorWhite, qfalse, qfalse, 6, 6, 128 );
				}
			}
			if ( cgs.blueflag != 0 ) {
				trap_R_SetColor( colorLtBlue );
				CG_DrawPic( x - 4, y, w - 6, h - 3, cgs.media.flagIconShaders[cgs.blueflag] );
				trap_R_SetColor( NULL );
			}
		} else if ( team == TEAM_FREE ) {
			if ( cgs.flagStatus == 2 || cgs.flagStatus == 3 ) {
				int				bx = 0;
				int				by = 0;
				int				bw = 0;
				int				bh = 0;
				clientInfo_t	*ci;
				int				i;
				int				len;
				vec4_t			bg;

				bg[0] = colorWhite[0];
				bg[1] = colorWhite[1];
				bg[2] = colorWhite[2];
				bg[3] = 0.33f;

				ci = &cgs.clientinfo[cgs.neutralFlagCarrier];
				if ( !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid ) {
							if ( ci->powerups & ( 1 << PW_NEUTRALFLAG ) ) {
								cgs.neutralFlagCarrier = i;
								break;
							}
						}
					}
				}
				len = CG_DrawStrlen( ci->name );
				if ( len > 12 ) {
					len = 12;
				}
				if ( len > 0 ) {
					if ( ci->team == TEAM_RED ) {
						bx = 560 - 6 * len;
						by = 418;
						bw = 6 * len + 10;
						bh = 8;
					}
					if ( ci->team == TEAM_BLUE ) {
						bx = 560 - 6 * len;
						by = 427;
						bw = 6 * len + 50;
						bh = 8;
					}
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, ci->name, colorYellow, qfalse, qfalse, 6, 6, 12 );
				}
			}
			if ( cgs.flagStatus == 4 ) {
				int			bx = 0;
				int			by = 0;
				int			bw = 0;
				int			bh = 0;
				const char	*loc = CG_ConfigString( CS_LOCATIONS + cgs.redFlagLoc );
				vec4_t		bg;
				int			len;

				bg[0] = colorWhite[0];
				bg[1] = colorWhite[1];
				bg[2] = colorWhite[2];
				bg[3] = 0.33f;
				len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.redFlagLoc != 0 ) {
					bx = 560 - 6 * len;
					by = 427;
					bw = 6 * len + 30;
					bh = 8;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, loc, colorYellow, qfalse, qfalse, 6, 6, 128 );
				}
			}
			if ( cgs.flagStatus != 0 ) {
				int iconIdx;
				switch ( cgs.flagStatus ) {
				case 2:
					iconIdx = 1;
					break;
				case 3:
					iconIdx = 1;
					break;
				case 4:
					iconIdx = 2;
					break;
				default:
					iconIdx = 2;
					break;
				}
				trap_R_SetColor( colorWhite );
				CG_DrawPic( x - 4, y, w - 6, h - 3, cgs.media.flagIconShaders[iconIdx] );
				trap_R_SetColor( NULL );
			}
		}
		return;
	}

	// 3D or 2D classic icon mode when cg_oldFlagStatus == 0
	if ( cg_draw3dIcons.integer ) {
		VectorClear( angles );
		cm = cgs.media.redFlagModel;
		trap_R_ModelBounds( cm, mins, maxs );
		origin[2] = -0.5f * ( mins[2] + maxs[2] );
		origin[1] = 0.5f * ( mins[1] + maxs[1] );
		len = 0.5f * ( maxs[2] - mins[2] );
		origin[0] = len / 0.268f;
		angles[YAW] = 90.0f;

		if ( team == TEAM_RED ) {
			handle = cgs.media.redFlagModel;
		} else if ( team == TEAM_BLUE ) {
			handle = cgs.media.blueFlagModel;
		} else if ( team == TEAM_FREE ) {
			handle = cgs.media.whiteFlagModel;
		} else {
			return;
		}
		CG_Draw3DModel( x, y, w, h, handle, 0, origin, angles, -1 );
	} else if ( cg_drawIcons.integer ) {
		if ( team == TEAM_RED ) {
			trap_R_SetColor( colorLtRed );
			CG_DrawPic( x + 5, y + 3, w - 6, h - 3, cgs.media.flagIconShaders[0] );
			trap_R_SetColor( NULL );
		} else if ( team == TEAM_BLUE ) {
			trap_R_SetColor( colorLtBlue );
			CG_DrawPic( x + 5, y + 3, w - 6, h - 3, cgs.media.flagIconShaders[0] );
			trap_R_SetColor( NULL );
		} else if ( team == TEAM_FREE ) {
			trap_R_SetColor( colorWhite );
			CG_DrawPic( x + 5, y + 3, w - 6, h - 3, cgs.media.flagIconShaders[0] );
			trap_R_SetColor( NULL );
		}
	}
}

/*
================
CG_DrawThreewaveStatusBarHead
================
*/
static void CG_DrawThreewaveStatusBarHead( float x ) {
	vec3_t	angles;
	float	size;
	float	frac;

	VectorClear( angles );

	if ( cg.predictedPlayerState.powerups[PW_REDFLAG] ) {
		CG_DrawFlagModel( x, 440, 35, 35, TEAM_RED, qfalse );
		return;
	}
	if ( cg.predictedPlayerState.powerups[PW_BLUEFLAG] ) {
		CG_DrawFlagModel( x, 440, 35, 35, TEAM_BLUE, qfalse );
		return;
	}
	if ( cg.predictedPlayerState.powerups[PW_NEUTRALFLAG] ) {
		CG_DrawFlagModel( x, 440, 35, 35, TEAM_FREE, qfalse );
		return;
	}

	if ( cg.time >= cg.headEndTime ) {
		cg.headStartYaw = cg.headEndYaw;
		cg.headStartPitch = cg.headEndPitch;
		cg.headStartTime = cg.headEndTime;
		cg.headEndTime = cg.time + 100 + random() * 2000;

		cg.headEndYaw = 180 + 20 * cos( crandom() * M_PI );
		cg.headEndPitch = 5 * cos( crandom() * M_PI );
	}

	size = 35;

	if ( cg.headStartTime > cg.time ) {
		cg.headStartTime = cg.time;
	}

	frac = ( cg.time - cg.headStartTime ) / (float)( cg.headEndTime - cg.headStartTime );
	frac = frac * frac * ( 3 - 2 * frac );
	angles[YAW] = cg.headStartYaw + ( cg.headEndYaw - cg.headStartYaw ) * frac;
	angles[PITCH] = cg.headStartPitch + ( cg.headEndPitch - cg.headStartPitch ) * frac;

	CG_DrawHead( x, 445, size, size, cg.snap->ps.clientNum, angles );
}

/*
==============
CG_DrawFieldSize
==============
*/
void CG_DrawFieldSize( int x, int y, int width, int value, int charWidth, int charHeight ) {
	char	num[16], *ptr;
	int		l;
	int		frame;

	if ( width < 1 ) {
		return;
	}

	if ( width > 5 ) {
		width = 5;
	}

	switch ( width ) {
	case 1:
		value = value > 9 ? 9 : value;
		value = value < 0 ? 0 : value;
		break;
	case 2:
		value = value > 99 ? 99 : value;
		value = value < -9 ? -9 : value;
		break;
	case 3:
		value = value > 999 ? 999 : value;
		value = value < -99 ? -99 : value;
		break;
	case 4:
		value = value > 9999 ? 9999 : value;
		value = value < -999 ? -999 : value;
		break;
	}

	Com_sprintf( num, sizeof( num ), "%i", value );
	l = strlen( num );
	if ( l > width ) {
		l = width;
	}
	x += 2 + charWidth * ( width - l );

	ptr = num;
	while ( *ptr && l ) {
		if ( *ptr == '-' ) {
			frame = STAT_MINUS;
		} else {
			frame = *ptr - '0';
		}

		CG_DrawPic( x, y, charWidth, charHeight, cgs.media.numberShaders[frame] );
		x += charWidth;
		ptr++;
		l--;
	}
}

/*
================
CG_DrawThreewavePowerups

Draws Portal coin count or active powerups in the Threewave HUD bar
================
*/
static float CG_DrawThreewavePowerups( void ) {
	int				hasCoins;
	int				twoCols;
	vec3_t			origin;
	vec3_t			angles;
	int				color;
	qhandle_t		h;
	float			f;
	float			size;
	int				x;
	gitem_t			*item;
	int				y;
	float			scale;
	playerState_t	*ps;
	int				i;
	int				t;
	int				active;
	int				j;
	int				sorted[MAX_POWERUPS];
	int				sortedTime[MAX_POWERUPS];
	int				k;
	static float	colors[2][4] = {
		{ 0.2f, 1.0f, 0.2f, 1.0f },
		{ 1.0f, 0.2f, 0.2f, 1.0f }
	};

	y = 0;
	hasCoins = 0;
	VectorClear( angles );
	origin[0] = 90;
	origin[1] = 0;
	origin[2] = -10;
	angles[YAW] = ( cg.time & 2047 ) * 360 / 2048.0f;

	ps = &cg.snap->ps;
	if ( ps->stats[STAT_HEALTH] <= 0 ) {
		return (float)y;
	}

	// Portal coin counter
	if ( ps->stats[STAT_COINS] >= 0 ) {
		int coinItemNum = 48;	// item_coin_medium
		hasCoins = 1;
		item = &bg_itemlist[coinItemNum];
		x = 125;
		y = 450;
		scale = 25.0f / 35.0f;

		trap_R_SetColor( colorWhite );
		CG_DrawFieldSize( (int)( x + 35.0f * scale ), y + 2, 4, ps->stats[STAT_COINS],
			(int)( ( 32.0f / 1.5f ) * scale ), (int)( 32.0f * scale ) );
		trap_R_SetColor( NULL );

		size = 35.0f * scale;
		if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
			h = cg_items[coinItemNum].icon;
			CG_DrawPic( (float)x, (float)y, size, size, h );
		} else {
			h = cg_items[coinItemNum].models[0];
			CG_Draw3DModel( (float)( x - 15 ), (float)( y - 25 ), size + 30.0f, size + 30.0f,
				h, 0, origin, angles, -1 );
		}
		return (float)y;
	}

	y = 478;
	active = 0;
	for ( i = 0; i < MAX_POWERUPS; i++ ) {
		if ( !ps->powerups[i] ) {
			continue;
		}
		t = ps->powerups[i] - cg.time;
		if ( t < 0 || t > 999000 ) {
			continue;
		}

		for ( j = 0; j < active; j++ ) {
			if ( sortedTime[j] >= t ) {
				for ( k = active - 1; k >= j; k-- ) {
					sorted[k + 1] = sorted[k];
					sortedTime[k + 1] = sortedTime[k];
				}
				break;
			}
		}
		sorted[j] = i;
		sortedTime[j] = t;
		active++;
	}

	twoCols = 0;
	if ( active > 2 ) {
		twoCols = 1;
	}
	if ( !twoCols ) {
		x = 125;
	} else {
		x = 125;
	}

	for ( i = 0; i < active; i++ ) {
		item = BG_FindItemForPowerup( sorted[i] );
		if ( i == 3 ) {
			x += 30;
			y = 478;
		}
		if ( item ) {
			int itemIdx;

			switch ( sorted[i] ) {
			case PW_QUAD:		itemIdx = 31; break;
			case PW_BATTLESUIT:	itemIdx = 32; break;
			case PW_HASTE:		itemIdx = 33; break;
			case PW_INVIS:		itemIdx = 34; break;
			case PW_REGEN:		itemIdx = 35; break;
			case PW_FLIGHT:		itemIdx = 36; break;
			case PW_SILLYQUAD:	itemIdx = 31; break;
			default:			itemIdx = 31; break;
			}

			color = 1;
			if ( active > 1 ) {
				y -= 35 / ( ( active > 3 ) ? 3 : active );
				scale = 35.0f / (float)( 35 * ( ( active > 3 ) ? 3 : active ) );
			} else {
				y = 450;
				scale = 25.0f / 35.0f;
			}

			trap_R_SetColor( colors[color] );
			CG_DrawFieldSize( (int)( x + 35.0f * scale ), y, 2, sortedTime[i] / 1000,
				(int)( ( 32.0f / 1.5f ) * scale ), (int)( 32.0f * scale ) );

			t = ps->powerups[ sorted[i] ];
			if ( t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME ) {
				trap_R_SetColor( NULL );
			} else {
				vec4_t modulate;
				f = (float)( t - cg.time ) / POWERUP_BLINK_TIME;
				f -= (int)f;
				modulate[0] = modulate[1] = modulate[2] = modulate[3] = f;
				trap_R_SetColor( modulate );
			}

			if ( cg.powerupActive == sorted[i] && cg.time - cg.powerupTime < PULSE_TIME ) {
				f = 1.0f - ( ( (float)cg.time - cg.powerupTime ) / PULSE_TIME );
				size = ( 35.0f * scale ) * ( 1.0f + ( PULSE_SCALE - 1.0f ) * f );
			} else {
				size = 35.0f * scale;
			}

			if ( active == 1 ) {
				h = cg_items[itemIdx].models[0];
				CG_Draw3DModel( (float)x, (float)y, size, size,
					h, 0, origin, angles, -1 );
			}
			if ( ( !cg_draw3dIcons.integer || active > 1 ) && cg_drawIcons.integer ) {
				h = cg_items[itemIdx].icon;
				CG_DrawPic( (float)x, (float)y, size, size, h );
			}
		}
	}

	trap_R_SetColor( NULL );
	return (float)y;
}

/*
================
CG_DrawThreewaveStatusBar
================
*/
static void CG_DrawThreewaveStatusBar( void ) {
	int				color;
	centity_t		*cent;
	const char		*s;
	vec3_t			angles;
	vec3_t			origin;
	int				value;
	playerState_t	*ps;
	static float	colors[4][4] = {
		{ 1.0f, 0.69f, 0.0f, 1.0f },	// normal
		{ 1.0f, 0.2f, 0.2f, 1.0f },		// low health
		{ 0.5f, 0.5f, 0.5f, 1.0f },		// weapon firing
		{ 1.0f, 1.0f, 1.0f, 1.0f }		// health > 100
	};

	if ( cg_drawStatus.integer == 0 ) {
		return;
	}

	// Team status bar background
	if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) &&
		cgs.clientinfo[cg.snap->ps.clientNum].team != TEAM_SPECTATOR &&
		cgs.clientinfo[cg.snap->ps.clientNum].team != cg.snap->ps.persistant[PERS_TEAM] ) {
		CG_DrawTeamBackground( 0, 440, 640, 40, 0.33f, cgs.clientinfo[cg.snap->ps.clientNum].team );
	} else {
		CG_DrawTeamBackground( 0, 440, 640, 40, 0.33f, cg.snap->ps.persistant[PERS_TEAM] );
	}

	// Follow hint bar
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		vec4_t hintColor;
		hintColor[0] = 1.0f;
		hintColor[1] = 1.0f;
		hintColor[2] = 1.0f;
		hintColor[3] = 0.65f;
		if ( ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) ||
			( cg.matchMode && cgs.clientinfo[cg.clientNum].coachTeam ) ) &&
			cgs.clientinfo[cg.clientNum].team != TEAM_SPECTATOR ) {
			CG_DrawString( 200, 432, "Press ^3LEFT ^7and ^3RIGHT^7 to switch players.", 6, 7, hintColor );
		} else {
			CG_DrawString( 125, 432, "Press ^3FIRE ^7to stop following. ^3LEFT ^7and ^3RIGHT^7 to switch players.", 6, 7, hintColor );
		}
	}

	cent = &cg_entities[cg.snap->ps.clientNum];
	ps = &cg.snap->ps;

	VectorClear( angles );

	// 3D ammo icon
	if ( cent->currentState.weapon && cg_weapons[cent->currentState.weapon].ammoModel ) {
		origin[0] = 70;
		origin[1] = 0;
		origin[2] = 0;
		angles[YAW] = 90 + 20 * sin( cg.time / 1000.0 );
		CG_Draw3DModel( 5, 445, 35, 35,
			cg_weapons[cent->currentState.weapon].ammoModel, 0, origin, angles, -1 );
	}

	// Status bar head or carried flag
	CG_DrawThreewaveStatusBarHead( 230 );

	// 3D armor icon
	if ( ps->stats[STAT_ARMOR] ) {
		origin[0] = 90;
		origin[1] = 0;
		origin[2] = -10;
		angles[YAW] = ( cg.time & 2047 ) * 360 / 2048.0f;
		if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
			switch ( ps->stats[STAT_ARMOR_TYPE] ) {
			case ARMOR_GREEN:
				CG_Draw3DModel( 335, 445, 35, 35, cgs.media.greenArmorModel, 0, origin, angles, -1 );
				break;
			case ARMOR_YELLOW:
				CG_Draw3DModel( 335, 445, 35, 35, cgs.media.armorModel, 0, origin, angles, -1 );
				break;
			case ARMOR_RED:
				CG_Draw3DModel( 335, 445, 35, 35, cgs.media.redArmorModel, 0, origin, angles, -1 );
				break;
			default:
				break;
			}
		} else {
			CG_Draw3DModel( 335, 445, 35, 35, cgs.media.armorModel, 0, origin, angles, -1 );
		}
	}

	// Powerups / Portal coins
	CG_DrawThreewavePowerups();

	// CCTF / Lithium active rune icon at (195, 445)
	if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
		origin[0] = 90;
		origin[1] = 0;
		origin[2] = -10;
		angles[YAW] = ( cg.time & 2047 ) * 360 / 2048.0f;

		if ( ps->powerups[PW_STRENGTH] > 0 ) {
			qhandle_t h = cg_items[37].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[37].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
		if ( ps->powerups[PW_HASTE_RUNE] > 0 ) {
			qhandle_t h = cg_items[39].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[39].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
		if ( ps->powerups[PW_RESISTANCE] > 0 ) {
			qhandle_t h = cg_items[38].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[38].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
		if ( ps->powerups[PW_REGEN_RUNE] > 0 ) {
			qhandle_t h = cg_items[40].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[40].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
		if ( ps->powerups[PW_VAMPIRE] > 0 ) {
			qhandle_t h = cg_items[41].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[41].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
		if ( ps->powerups[PW_GRAPPLE_RUNE] > 0 ) {
			qhandle_t h = cg_items[42].models[0];
			CG_Draw3DModel( 195, 445, 43, 43, h, 0, origin, angles, -1 );
			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				h = cg_items[42].icon;
				CG_DrawPic( 195, 445, 35, 35, h );
			}
		}
	}

	// CTFS offense/defense medal icon at (160, 444)
	if ( cgs.gametype == GT_CTFS ) {
		if ( ( cgs.clientinfo[ps->clientNum].team == TEAM_RED && ( cg.ctfsRound % 2 ) == 0 ) ||
			 ( cgs.clientinfo[ps->clientNum].team == TEAM_BLUE && ( cg.ctfsRound % 2 ) == 1 ) ) {
			CG_DrawPic( 160, 444, 32, 32, cgs.media.medalDefend );
		} else {
			CG_DrawPic( 160, 444, 32, 32, cgs.media.medalCapture );
		}
	}

	// Ammo value
	if ( cent->currentState.weapon ) {
		value = ps->ammo[cent->currentState.weapon];
		if ( value > -1 ) {
			if ( cg.predictedPlayerState.weaponstate == WEAPON_FIRING &&
				cg.predictedPlayerState.weaponTime > 100 ) {
				color = 2;
			} else if ( value >= 0 ) {
				color = 0;
			} else {
				color = 1;
			}
			trap_R_SetColor( colors[color] );
			CG_DrawFieldSize( 40, 445, 3, value, 21, 32 );
			trap_R_SetColor( NULL );

			if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
				qhandle_t icon = cg_weapons[cg.predictedPlayerState.weapon].ammoIcon;
				if ( icon ) {
					CG_DrawPic( 5, 445, 35, 35, icon );
				}
			}
		}
	}

	// Health value
	value = ps->stats[STAT_HEALTH];
	if ( value > 100 ) {
		trap_R_SetColor( colors[3] );
	} else if ( value > 25 ) {
		trap_R_SetColor( colors[0] );
	} else if ( value > 0 ) {
		color = ( cg.time >> 8 ) & 1;
		trap_R_SetColor( colors[color] );
	} else {
		trap_R_SetColor( colors[1] );
	}
	CG_DrawFieldSize( 260, 445, 3, value, 21, 32 );
	trap_R_SetColor( NULL );

	// Armor value
	value = ps->stats[STAT_ARMOR];
	if ( value > 0 ) {
		if ( value > 100 ) {
			trap_R_SetColor( colors[3] );
		} else {
			trap_R_SetColor( colors[0] );
		}
		CG_DrawFieldSize( 370, 445, 3, value, 21, 32 );
		trap_R_SetColor( NULL );

		if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
			qhandle_t icon = cgs.media.armorIcon;
			if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
				switch ( ps->stats[STAT_ARMOR_TYPE] ) {
				case ARMOR_GREEN:
					icon = cgs.media.greenArmorIcon;
					break;
				case ARMOR_RED:
					icon = cgs.media.redArmorIcon;
					break;
				default:
					icon = cgs.media.armorIcon;
					break;
				}
			}
			CG_DrawPic( 335, 445, 35, 35, icon );
		}
	}

	// Team player counts (CTFS / Arena alive count or cg_teamNumbers)
	if ( ( cg_teamNumbers.integer && cgs.gametype >= GT_TEAM ) ||
		cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
		s = va( "^3%2i", cg.redTeamCount );
		if ( cgs.blueflag == 1 && !cg_oldFlagStatus.integer ) {
			CG_DrawFlagStatus( 472, 422, 24, 20, TEAM_BLUE );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
			CG_DrawPic( 460, 440, 40, 40, cgs.media.teamSelectShader );
		}
		trap_R_SetColor( colorLtRed );
		CG_DrawPic( 460, 440, 40, 40, cgs.media.teamRedShader );
		trap_R_SetColor( NULL );
		CG_DrawBigString( 461, 462, s, 1.0f );

		s = va( "^3%2i", cg.blueTeamCount );
		if ( cgs.redflag == 1 && !cg_oldFlagStatus.integer ) {
			CG_DrawFlagStatus( 512, 422, 24, 20, TEAM_RED );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
			CG_DrawPic( 499, 440, 40, 40, cgs.media.teamSelectShader );
		}
		trap_R_SetColor( colorLtBlue );
		CG_DrawPic( 499, 440, 40, 40, cgs.media.teamBlueShader );
		trap_R_SetColor( NULL );
		CG_DrawBigString( 500, 462, s, 1.0f );
	}

	// Right-side score boxes
	if ( cgs.gametype == GT_CTFS ) {
		if ( cgs.pointlimit > 0 )
			CG_DrawSmallString( 545, 462, va( "^3%2i", ( cgs.pointlimit > 99 ) ? 99 : cgs.pointlimit ), 1.0f );

		// Blue score box
		s = va( "%2i", cgs.scores2 );
		if ( cgs.blueflag == 0 || cg_oldFlagStatus.integer ) {
			if ( ( cg.ctfsRound % 2 ) == 0 )
				CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_FREE );
			else
				CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_BLUE );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE )
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamSelectShader );
		if ( ( cg.ctfsRound % 2 ) == 0 ) {
			trap_R_SetColor( colorLtBlue );
			CG_DrawPic( 599, 440, 40, 40, cgs.media.fistBlueShader );
			trap_R_SetColor( NULL );
			CG_DrawBigString( 603, 462, s, 1.0f );
		} else {
			trap_R_SetColor( colorLtBlue );
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamBlueFlagShader );
			trap_R_SetColor( NULL );
			CG_DrawBigString( 603, 462, s, 1.0f );
		}

		// Red score box
		s = va( "%2i", cgs.scores1 );
		if ( cgs.redflag == 0 || cg_oldFlagStatus.integer ) {
			if ( ( cg.ctfsRound % 2 ) == 1 )
				CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_FREE );
			else
				CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_RED );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED )
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		if ( ( cg.ctfsRound % 2 ) == 1 ) {
			trap_R_SetColor( colorLtRed );
			CG_DrawPic( 560, 440, 40, 40, cgs.media.fistRedShader );
			trap_R_SetColor( NULL );
			CG_DrawBigString( 564, 462, s, 1.0f );
			return;
		} else {
			trap_R_SetColor( colorLtRed );
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamRedFlagShader );
			trap_R_SetColor( NULL );
			CG_DrawBigString( 564, 462, s, 1.0f );
			return;
		}
	} else {
	// Non-CTFS limit display
	int threeDigits = 0;
	if ( cgs.gametype > GT_TEAM && cgs.gametype != GT_PORTAL && cgs.gametype != GT_ARENA ) {
		if ( cgs.capturelimit > 0 ) {
			CG_DrawSmallString( 545, 462, va( "^3%2i", ( cgs.capturelimit > 99 ) ? 99 : cgs.capturelimit ), 1.0f );
		}
	} else if ( cgs.gametype == GT_ARENA ) {
		if ( cgs.roundlimit > 0 ) {
			CG_DrawSmallString( 545, 462, va( "^3%2i", ( cgs.roundlimit > 99 ) ? 99 : cgs.roundlimit ), 1.0f );
		}
	} else if ( cgs.fraglimit > 0 && cgs.gametype != GT_PORTAL ) {
		CG_DrawSmallString( 537, 462, va( "^3%3i", ( cgs.fraglimit > 999 ) ? 999 : cgs.fraglimit ), 1.0f );
	}

	// Second / Blue score box
	if ( cgs.scores2 >= 100 ) {
		threeDigits = 1;
		s = va( "%3i", cgs.scores2 );
	} else
		s = va( "%2i", cgs.scores2 );

	if ( cgs.gametype == GT_1FCTF && cgs.flagStatus != 0 ) {
		if ( cgs.flagStatus == 2 )
			CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_FREE );
		if ( cgs.flagStatus == 3 )
			CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_FREE );
		if ( cgs.flagStatus == 4 )
			CG_DrawFlagStatus( 592, 417, 30, 25, TEAM_FREE );
	}

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL ) {
		if ( ( cgs.blueflag == 0 || cg_oldFlagStatus.integer ) && cgs.gametype != GT_TEAM )
			CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_BLUE );
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE )
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamSelectShader );
		trap_R_SetColor( colorLtBlue );
		CG_DrawPic( 599, 440, 40, 40, cgs.media.teamBlueFlagShader );
		trap_R_SetColor( NULL );
	} else {
		if ( cg.snap->ps.persistant[PERS_SCORE] < cgs.scores1 &&
			cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamSelectShader );
			if ( cg.snap->ps.persistant[PERS_SCORE] >= 100 ) {
				threeDigits = 1;
				s = va( "%3i", cg.snap->ps.persistant[PERS_SCORE] );
			} else
				s = va( "%2i", cg.snap->ps.persistant[PERS_SCORE] );
		}
		CG_DrawPic( 599, 440, 40, 40, cgs.media.secondPlaceShader );
	}
	if ( cgs.scores2 != SCORE_NOT_PRESENT ) {
		if ( threeDigits )
			CG_DrawSmallString( 606, 465, s, 1.0f );
		else
			CG_DrawBigString( 603, 462, s, 1.0f );
	}

	// First / Red score box
	threeDigits = 0;
	if ( cgs.scores1 >= 100 ) {
		threeDigits = 1;
		s = va( "%3i", cgs.scores1 );
	} else
		s = va( "%2i", cgs.scores1 );

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL ) {
		if ( ( cgs.redflag == 0 || cg_oldFlagStatus.integer ) && cgs.gametype != GT_TEAM )
			CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_RED );
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED )
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		trap_R_SetColor( colorLtRed );
		CG_DrawPic( 560, 440, 40, 40, cgs.media.teamRedFlagShader );
		trap_R_SetColor( NULL );
	} else {
		if ( cg.snap->ps.persistant[PERS_SCORE] == cgs.scores1 &&
			cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR )
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		CG_DrawPic( 560, 440, 40, 40, cgs.media.firstPlaceShader );
	}
	if ( cgs.scores1 != SCORE_NOT_PRESENT ) {
		if ( threeDigits )
			CG_DrawSmallString( 567, 465, s, 1.0f );
		else
			CG_DrawBigString( 564, 462, s, 1.0f );
	}
	}
}

/*
===========================================================================================

  UPPER RIGHT CORNER

===========================================================================================
*/

/*
================
CG_DrawAttacker
================
*/
static float CG_DrawAttacker( float y ) {
	int			t;
	float		size;
	vec3_t		angles;
	const char	*info;
	const char	*name;
	int			clientNum;

	if ( cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 ) {
		return y;
	}

	if ( !cg.attackerTime ) {
		return y;
	}

	if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) && cg.ctfsCountdownEnd > cg.time ) {
		return y;
	}

	clientNum = cg.predictedPlayerState.persistant[PERS_ATTACKER];
	if ( clientNum < 0 || clientNum >= MAX_CLIENTS || clientNum == cg.snap->ps.clientNum ) {
		return y;
	}

	t = cg.time - cg.attackerTime;
	if ( t > ATTACKER_HEAD_TIME ) {
		cg.attackerTime = 0;
		return y;
	}

	size = ICON_SIZE * 1.25;

	angles[PITCH] = 0;
	angles[YAW] = 180;
	angles[ROLL] = 0;
	CG_DrawHead( 640 - size, y, size, size, clientNum, angles );

	info = CG_ConfigString( CS_PLAYERS + clientNum );
	name = Info_ValueForKey( info, "n" );
	y += size;
	CG_DrawBigString( 640 - ( Q_PrintStrlen( name ) * BIGCHAR_WIDTH ), y, name, 0.5 );

	return y + BIGCHAR_HEIGHT + 2;
}

/*
==================
CG_DrawSnapshot
==================
*/
static float CG_DrawSnapshot( float y ) {
	char		*s;
	int			w;

	s = va( "time:%i snap:%i cmd:%i", cg.snap->serverTime,
		cg.latestSnapshotNum, cgs.serverCommandSequence );
	w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;

	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0F );
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0F );
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
==================
CG_DrawFPS
==================
*/
#define	FPS_FRAMES	4
static float CG_DrawFPS( float y ) {
	char		*s;
	int			w;
	static int	previousTimes[FPS_FRAMES];
	static int	index;
	int			i, total;
	int			fps;
	static int	previous;
	int			t, frameTime;

	// don't use serverTime, because that will be drifting to
	// correct for internet lag changes, timescales, timedemos, etc
	t = trap_Milliseconds();
	frameTime = t - previous;
	previous = t;

	previousTimes[index % FPS_FRAMES] = frameTime;
	index++;
	if ( index > FPS_FRAMES ) {
		// average multiple frames together to smooth changes out a bit
		total = 0;
		for ( i = 0; i < FPS_FRAMES; i++ ) {
			total += previousTimes[i];
		}
		if ( !total ) {
			total = 1;
		}
		fps = 1000 * FPS_FRAMES / total;

		s = va( "%ifps", fps );
		if ( cg_threewaveStatusBar.integer ) {
			w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
			CG_DrawSmallString( 635 - w, y + 2, s, 1.0F );
		} else {
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
			CG_DrawBigString( 635 - w, y + 2, s, 1.0F );
		}
	}

	if ( cg_threewaveStatusBar.integer ) {
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
==================
CG_ColorForPingHUD
==================
*/
static char *CG_ColorForPingHUD( int ping ) {
	if ( ping < 75 && ping >= 0 ) {
		return "^2";
	}
	if ( ping < 150 ) {
		return "^3";
	}
	if ( ping < 250 ) {
		return "^d";
	}
	if ( ping <= 999 ) {
		return "^1";
	}
	return "";
}

/*
==================
CG_DrawPing
==================
*/
static float CG_DrawPing( float y ) {
	char	*s;
	int		w;

	if ( cg.pingSampleTime < cg.time ) {
		cg.pingSampleTime = cg.time + 1000;
		if ( cg.pingSampleCount != 0 ) {
			cg.pingAverage = cg.pingSampleTotal / cg.pingSampleCount;
		} else {
			cg.pingAverage = cg.snap->ping;
		}
		cg.pingSampleTotal = 0;
		cg.pingSampleCount = 0;
	}

	cg.pingSampleTotal += cg.snap->ping;
	cg.pingSampleCount++;

	s = va( "%s%i ^7ms", CG_ColorForPingHUD( cg.pingAverage ), cg.pingAverage );
	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
==================
CG_DrawSpeed
==================
*/
static float CG_DrawSpeed( float y ) {
	char	*s;
	int		w;

	s = va( "^3%i ^7ups", (int)cg.xyspeed );
	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
=================
CG_DrawTimer
=================
*/
static float CG_DrawTimer( float y ) {
	char		*s;
	int			w;
	int			mins, seconds, tens, tenths;
	int			msec;

	msec = cg.time - cgs.levelStartTime;

	seconds = msec / 1000;
	mins = seconds / 60;
	seconds -= mins * 60;
	tens = seconds / 10;
	seconds -= tens * 10;
	tenths = ( msec / 100 ) % 10;

	if ( cg.time > ( cgs.timelimit * 60000 ) - 60000 + cgs.levelStartTime && cgs.timelimit != 0 )
		s = va( "%i:%i%i.%i", mins, tens, seconds, tenths );
	else
		s = va( "%i:%i%i", mins, tens, seconds );

	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0F );
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0F );
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
=================
CG_DrawRealTime
=================
*/
static float CG_DrawRealTime( float y ) {
	qtime_t	qt;
	char	*s;
	int		w;

	trap_RealTime( &qt );
	s = va( "%2d:%s%d%s", ( qt.tm_hour > 12 ) ? ( qt.tm_hour - 12 ) : qt.tm_hour,
		( qt.tm_min < 10 ) ? "0" : "", qt.tm_min,
		( qt.tm_hour >= 12 ) ? "pm" : "am" );

	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
		return y + BIGCHAR_HEIGHT + 4;
	}
}

/*
=================
CG_DrawCTFSPrepBanner
=================
*/
static void CG_DrawCTFSPrepBanner( void ) {
	const char	*prefix;
	const char	*msg;

	switch ( cg.ctfsLastRoundInfo ) {
	case 0:
		prefix = "";
		break;
	case 1:
		if ( cgs.gametype == GT_CTFS ) {
			prefix = "^1RED ^7team has won the last turn\n";
		} else {
			prefix = "^1RED ^7team has won the last round\n";
		}
		break;
	case 2:
		if ( cgs.gametype == GT_CTFS ) {
			prefix = "^4BLUE ^7team has won the last turn\n";
		} else {
			prefix = "^4BLUE ^7team has won the last round\n";
		}
		break;
	case 3:
		prefix = "Last round was tied!\n";
		break;
	case 4:
		prefix = "^1RED ^7team wins with ^3Safe Carrier bonus^7!\n";
		break;
	case 5:
		prefix = "^4BLUE ^7team wins with ^3Safe Carrier bonus^7!\n";
		break;
	default:
		prefix = "Missing last round info\n";
		break;
	}

	if ( cgs.gametype == GT_CTFS ) {
		if ( ( cg.ctfsRound % 2 ) == 0 ) {
			if ( cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_RED ) {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3defense,\ndefend your flag",
					prefix, ( cg.ctfsRound % 2 ) ? "bottom" : "top", ( cg.ctfsRound / 2 ) + 1, ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 );
			} else {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3offense,\ncapture the enemy flag",
					prefix, ( cg.ctfsRound % 2 ) ? "bottom" : "top", ( cg.ctfsRound / 2 ) + 1, ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 );
			}
		} else {
			if ( cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_RED ) {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3offense,\ncapture the enemy flag",
					prefix, ( cg.ctfsRound % 2 ) ? "bottom" : "top", ( cg.ctfsRound / 2 ) + 1, ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 );
			} else {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3defense,\ndefend your flag",
					prefix, ( cg.ctfsRound % 2 ) ? "bottom" : "top", ( cg.ctfsRound / 2 ) + 1, ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 );
			}
		}
	} else {
		msg = va( "%sPrepare to fight round ^3%d ^7of ^3%d\n^7Starts in ^3%d",
			prefix, cg.ctfsRound + 1, ( cgs.roundlimit << 1 ) - 1, ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 );
	}

	CG_CenterPrint( msg, 144, 12 );
}

/*
=================
CG_UpdateCTFSCountdown
=================
*/
static void CG_UpdateCTFSCountdown( void ) {
	if ( cg.ctfsCountdownEnd > cg.time ) {
		if ( !cg.ctfsCountedPrep ) {
			cg.ctfsCountedPrep = 1;
			trap_S_StartLocalSound( cgs.media.countPrepareSound, CHAN_ANNOUNCER );
		}
		switch ( ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1 ) {
		case 1:
			if ( cg.ctfsCounted1 ) {
				break;
			}
			cg.ctfsCounted1 = 1;
			trap_S_StartLocalSound( cgs.media.count1Sound, CHAN_ANNOUNCER );
			break;
		case 2:
			if ( cg.ctfsCounted2 ) {
				break;
			}
			cg.ctfsCounted2 = 1;
			trap_S_StartLocalSound( cgs.media.count2Sound, CHAN_ANNOUNCER );
			break;
		case 3:
			if ( cg.ctfsCounted3 ) {
				break;
			}
			cg.ctfsCounted3 = 1;
			trap_S_StartLocalSound( cgs.media.count3Sound, CHAN_ANNOUNCER );
			break;
		}
		CG_DrawCTFSPrepBanner();
		return;
	}

	if ( !cg.ctfsCountedFight && !cg.warmup ) {
		cg.ctfsCountedFight = 1;
		if ( cgs.clientinfo[cg.clientNum].team != TEAM_SPECTATOR && cgs.gametype == GT_CTFS ) {
			if ( ( cg.ctfsRound % 2 ) == 0 ) {
				if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
					CG_CenterPrint( "^3DEFEND!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsDefendSound, CHAN_ANNOUNCER );
				} else {
					CG_CenterPrint( "^3CAPTURE!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsCaptureSound, CHAN_ANNOUNCER );
				}
			} else {
				if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
					CG_CenterPrint( "^3CAPTURE!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsCaptureSound, CHAN_ANNOUNCER );
				} else {
					CG_CenterPrint( "^3DEFEND!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsDefendSound, CHAN_ANNOUNCER );
				}
			}
		} else {
			trap_S_StartLocalSound( cgs.media.countFightSound, CHAN_ANNOUNCER );
			CG_CenterPrint( "^1FIGHT!", 144, 16 );
		}
	}
}

/*
=================
CG_CheckTeammateDeaths
=================
*/
static void CG_CheckTeammateDeaths( void ) {
	int redAlive = 0;
	int blueAlive = 0;

	redAlive = cg.snap->ps.stats[STAT_RED_ALIVE];
	blueAlive = cg.snap->ps.stats[STAT_BLUE_ALIVE];

	if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED && cg.redTeamCount > redAlive ) {
		if ( redAlive != 1 ) {
			trap_S_StartLocalSound( cgs.media.teammateDiedSound, CHAN_AUTO );
		} else {
			trap_S_StartLocalSound( cgs.media.lastManAlertSound, CHAN_AUTO );
		}
	}
	if ( cgs.clientinfo[cg.clientNum].team == TEAM_BLUE && cg.blueTeamCount > blueAlive ) {
		if ( blueAlive != 1 ) {
			trap_S_StartLocalSound( cgs.media.teammateDiedSound, CHAN_AUTO );
		} else {
			trap_S_StartLocalSound( cgs.media.lastManAlertSound, CHAN_AUTO );
		}
	}

	cg.redTeamCount = redAlive;
	cg.blueTeamCount = blueAlive;
}

/*
=================
CG_DrawCTFSOffenseDefenseIcons
=================
*/
static void CG_DrawCTFSOffenseDefenseIcons( float y ) {
	vec4_t	red;
	vec4_t	blue;

	red[0] = 1.0f;
	red[1] = 0.0f;
	red[2] = 0.0f;
	red[3] = 1.0f;
	blue[0] = 0.0f;
	blue[1] = 0.0f;
	blue[2] = 1.0f;
	blue[3] = 1.0f;

	if ( ( cg.ctfsRound % 2 ) == 0 ) {
		CG_DrawPic( 561, y - 105, 39, 30, cgs.media.defenseRedShader );
		CG_DrawPic( 600, y - 105, 39, 30, cgs.media.fistBlueShader );
	} else {
		CG_DrawPic( 561, y - 105, 39, 30, cgs.media.fistRedShader );
		CG_DrawPic( 600, y - 105, 39, 30, cgs.media.defenseBlueShader );
	}
}

/*
=================
CG_CountTeamPlayers
=================
*/
static void CG_CountTeamPlayers( void ) {
	int				i;
	int				red = 0;
	int				blue = 0;
	clientInfo_t	*ci;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		ci = &cgs.clientinfo[i];
		if ( ci->infoValid && ci->team == TEAM_RED ) {
			red++;
		}
		if ( ci->infoValid && ci->team == TEAM_BLUE ) {
			blue++;
		}
	}
	cg.redTeamCount = red;
	cg.blueTeamCount = blue;
}

/*
=================
CG_DrawMatchCountdown
=================
*/
static void CG_DrawMatchCountdown( float y ) {
	int		w, x;
	char	*s;
	int		overtime = 0;
	int		lastMinute = 0;
	int		seconds, mins, msec, tens, tenths;

	if ( cg.showScores || cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		return;
	}
	if ( cgs.gametype == GT_PORTAL ) {
		return;
	}

	if ( cgs.gametype == GT_CTFS ) {
		if ( cg.ctfsRoundEndTime > cg.time ) {
			msec = cg.ctfsRoundEndTime - cg.time;
		} else {
			msec = 0;
		}
	} else {
		if ( !cgs.timelimit ) {
			return;
		} else {
			msec = cgs.timelimit * 60 * 1000 + cgs.levelStartTime - cg.time;
		}
	}

	if ( msec < 0 ) {
		msec = -1 * msec;
		if ( msec < 2500 ) {
			msec = 0;
		} else {
			overtime = 1;
		}
	}

	if ( cgs.gametype != GT_CTFS ) {
		if ( cg.time > ( cgs.timelimit * 60000 ) - 60000 + cgs.levelStartTime && cgs.timelimit != 0 ) {
			lastMinute = 1;
		}
	} else {
		if ( cg.time > cg.ctfsRoundEndTime - 60000 && cgs.timelimit != 0 ) {
			lastMinute = 1;
		}
	}

	seconds = msec / 1000;
	mins = seconds / 60;
	seconds -= mins * 60;
	tens = seconds / 10;
	seconds -= tens * 10;
	tenths = ( msec / 100 ) % 10;

	if ( mins == 0 && tens == 0 && seconds < 6 ) {
		if ( !overtime ) {
			if ( lastMinute )
				s = va( "^1%3i:%i%i.%i^7", mins, tens, seconds, tenths );
			else
				s = va( "^1%3i:%i%i^7", mins, tens, seconds );
		} else {
			s = va( "^5%3i:%i%i.%i^7", mins, tens, seconds, tenths );
		}
	} else {
		if ( !overtime ) {
			if ( lastMinute )
				s = va( "^3%3i:%i%i.%i^7", mins, tens, seconds, tenths );
			else
				s = va( "^3%3i:%i%i^7", mins, tens, seconds );
		} else {
			s = va( "^5%3i:%i%i.%i^7", mins, tens, seconds, tenths );
		}
	}

	w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;

	if ( !cg_threewaveStatusBar.integer ) {
		CG_DrawPic( 540, y - 142, 24, 24, cgs.media.clockShader );
		CG_DrawBigString( 630 - w, (int)( y - 135 ), s, 1.0f );
		return;
	} else {
		w = ( mins > 999 ) ? 4 : ( mins > 99 ) ? 3 : ( mins > 9 ) ? 2 : 1;
		if ( lastMinute ) {
			w += 2;
		}

		x = 580 - ( w << 4 );
		CG_DrawPic( (float)x, 305, (float)( ( w << 1 ) + 105 ), 45, cgs.media.clockGearShader );
		if ( lastMinute ) {
			CG_DrawBigString( 511, 320, s, 1.0f );
		} else {
			CG_DrawBigString( 543, 320, s, 1.0f );
		}
	}
}

/*
=================
CG_DrawTeamOverlay
=================
*/
static float CG_DrawTeamOverlay( float y, qboolean right, qboolean upper ) {
	gitem_t			*item;
	int				x, w, h, xx;
	int				i, j, len;
	const char		*p;
	vec4_t			hcolor;
	int				pwidth, lwidth;
	int				plyrs;
	qboolean		drewPowerup;
	char			st[16];
	clientInfo_t	*ci;
	int				ret_y, count;

	if ( cgs.gametype == GT_PORTAL ) {
		return y;
	}

	if ( !cg_drawTeamOverlay.integer ) {
		return y;
	}

	if ( cg.showScores || cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		return y;
	}

	if ( cg.snap->ps.persistant[PERS_TEAM] != TEAM_RED && cg.snap->ps.persistant[PERS_TEAM] != TEAM_BLUE ) {
		return y; // Not on any team
	}

	plyrs = 0;

	// max player name width
	pwidth = 0;
	count = ( numSortedTeamPlayers > 8 ) ? 8 : numSortedTeamPlayers;
	for ( i = 0; i < count; i++ ) {
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if ( ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM] ) {
			plyrs++;
			len = CG_DrawStrlen( ci->name );
			if ( len > pwidth ) {
				pwidth = len;
			}
		}
	}

	if ( !plyrs ) {
		return y;
	}

	if ( pwidth > TEAM_OVERLAY_MAXNAME_WIDTH ) {
		pwidth = TEAM_OVERLAY_MAXNAME_WIDTH;
	}

	// max location name width
	lwidth = 0;
	for ( i = 1; i < MAX_LOCATIONS; i++ ) {
		p = CG_ConfigString( CS_LOCATIONS + i );
		if ( p && *p ) {
			len = CG_DrawStrlen( p );
			if ( len > lwidth ) {
				lwidth = len;
			}
		}
	}

	if ( lwidth > TEAM_OVERLAY_MAXLOCATION_WIDTH ) {
		lwidth = TEAM_OVERLAY_MAXLOCATION_WIDTH;
	}

	w = ( pwidth + lwidth + 4 + 7 ) * TINYCHAR_WIDTH;

	if ( right ) {
		x = 640 - w;
	} else {
		x = 0;
	}

	h = plyrs * TINYCHAR_HEIGHT;

	if ( upper ) {
		ret_y = y + h;
	} else {
		y -= h;
		ret_y = y;
	}

	if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
		hcolor[0] = colorLtRed[0];
		hcolor[1] = colorLtRed[1];
		hcolor[2] = colorLtRed[2];
		hcolor[3] = 0.33f;
	} else {
		hcolor[0] = colorLtBlue[0];
		hcolor[1] = colorLtBlue[1];
		hcolor[2] = colorLtBlue[2];
		hcolor[3] = 0.33f;
	}

	if ( right ) {
		trap_R_SetColor( hcolor );
		CG_DrawPic( x - 16, y, w + 16, h, cgs.media.teamStatusBar );
		trap_R_SetColor( NULL );
	} else {
		trap_R_SetColor( hcolor );
		CG_DrawPic( x, y, w + 24, h, cgs.media.teamStatusBar );
		trap_R_SetColor( NULL );
	}

	for ( i = 0; i < count; i++ ) {
		ci = cgs.clientinfo + sortedTeamPlayers[i];
		if ( ci->infoValid && ci->team == cg.snap->ps.persistant[PERS_TEAM] ) {
			hcolor[0] = hcolor[1] = hcolor[2] = hcolor[3] = 1.0f;

			xx = x + TINYCHAR_WIDTH;

			if ( ci->powerups & ( 1 << PW_REDFLAG ) ) {
				hcolor[0] = colorOrange[0];
				hcolor[1] = colorOrange[1];
				hcolor[2] = colorOrange[2];
				hcolor[3] = 1.0f;
			}
			if ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) {
				hcolor[0] = colorCyan[0];
				hcolor[1] = colorCyan[1];
				hcolor[2] = colorCyan[2];
				hcolor[3] = 1.0f;
			}
			if ( cg.snap->ps.clientNum == sortedTeamPlayers[i] ) {
				hcolor[0] = hcolor[1] = hcolor[3] = 1.0f;
				hcolor[2] = 0.0f;
			}

			CG_DrawStringExt( xx, y,
				ci->cleanName, hcolor, qfalse, qfalse,
				TINYCHAR_WIDTH, TINYCHAR_HEIGHT, TEAM_OVERLAY_MAXNAME_WIDTH );

			if ( lwidth ) {
				p = CG_ConfigString( CS_LOCATIONS + ci->location );
				if ( !p || !*p ) {
					p = "unknown";
				}
				len = CG_DrawStrlen( p );
				if ( len > lwidth ) {
					len = lwidth;
				}

				xx = x + TINYCHAR_WIDTH * 2 + TINYCHAR_WIDTH * pwidth;
				hcolor[0] = 1.0f;
				hcolor[1] = 1.0f;
				hcolor[2] = 1.0f;
				CG_DrawStringExt( xx, y,
					p, hcolor, qfalse, qfalse, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					TEAM_OVERLAY_MAXLOCATION_WIDTH );
			}

			CG_GetColorForHealth( ci->health, ci->armor, hcolor );

			{
				const char *armorColor;

				if ( ci->armor == 0 )
					armorColor = va( "^7" );
				else if ( ci->armorType == ARMOR_GREEN )
					armorColor = va( "^2" );
				else if ( ci->armorType == ARMOR_YELLOW )
					armorColor = va( "^3" );
				else if ( ci->armorType == ARMOR_RED )
					armorColor = va( "^1" );
				else
					armorColor = va( "^7" );

				Com_sprintf( st, sizeof( st ), "%3i %s%3i^7", ci->health, armorColor, ci->armor );
			}

			xx = x + TINYCHAR_WIDTH * 3 +
				TINYCHAR_WIDTH * pwidth + TINYCHAR_WIDTH * lwidth;

			CG_DrawStringExt( xx, y,
				st, hcolor, qfalse, qfalse,
				TINYCHAR_WIDTH, TINYCHAR_HEIGHT, 0 );

			// draw weapon icon
			xx += TINYCHAR_WIDTH * 3;

			if ( cg_weapons[ci->curWeapon].weaponIcon ) {
				CG_DrawPic( xx, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					cg_weapons[ci->curWeapon].weaponIcon );
			} else {
				CG_DrawPic( xx, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					cgs.media.deferShader );
			}

			// Draw powerup icons
			if ( right ) {
				xx = x - 16;
			} else {
				xx = x + w;
			}
			drewPowerup = qfalse;
			for ( j = 0; j <= PW_NUM_POWERUPS; j++ ) {
				if ( ci->powerups & ( 1 << j ) ) {
					int px;
					if ( j == PW_REDFLAG || j == PW_BLUEFLAG ) {
						px = xx;
					} else if ( j == PW_STRENGTH || j == PW_HASTE_RUNE || j == PW_REGEN_RUNE ||
						j == PW_RESISTANCE || j == PW_VAMPIRE || j == PW_GRAPPLE_RUNE ) {
						px = xx + 16;
					} else {
						if ( drewPowerup ) {
							continue;
						} else {
							drewPowerup = qtrue;
							px = xx + 8;
						}
					}

					item = BG_FindItemForPowerup( j );
					if ( item ) {
						CG_DrawPic( px, y, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
							trap_R_RegisterShader( item->icon ) );
					}
				}
			}

			y += TINYCHAR_HEIGHT;
		}
	}

	return ret_y;
}

/*
=====================
CG_DrawLagometer (forward declaration for CG_DrawUpperRight)
=====================
*/
static void CG_DrawLagometer( void );

/*
=====================
CG_DrawUpperRight
=====================
*/
static void CG_DrawUpperRight( void ) {
	float	y;

	y = 0;

	if ( cg_threewaveStatusBar.integer ) {
		if ( cg_lagometer.integer ) {
			CG_DrawLagometer();
			if ( cg_drawTeamOverlay.integer != 1 ) {
				y += 50;
			}
		}
	}

	if ( cgs.gametype >= GT_TEAM && cg_drawTeamOverlay.integer == 1 ) {
		y = CG_DrawTeamOverlay( y, qtrue, qtrue );
	}

	if ( cg_threewaveStatusBar.integer ) {
		if ( cg.showScores || cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
			return;
		}
	}

	if ( cg_drawSnapshot.integer ) {
		y = CG_DrawSnapshot( y );
	}
	if ( cg_drawFPS.integer ) {
		y = CG_DrawFPS( y );
	}
	if ( cg_drawPing.integer ) {
		y = CG_DrawPing( y );
	}
	if ( cg_drawSpeed.integer ) {
		y = CG_DrawSpeed( y );
	}
	if ( cg_drawRealTime.integer ) {
		y = CG_DrawRealTime( y );
	}
	if ( cg_drawTimer.integer ) {
		y = CG_DrawTimer( y );
	}
	if ( cg_drawAttacker.integer ) {
		y = CG_DrawAttacker( y );
	}
}

/*
===========================================================================================

  LOWER RIGHT CORNER

===========================================================================================
*/

/*
=================
CG_DrawScores

Draw the small two score display (classic HUD mode)
=================
*/
static float CG_DrawScores( float y ) {
	const char	*s;
	int			s1, s2, score;
	int			x, w;
	int			v;
	vec4_t		color;
	float		y1, y2;
	gitem_t		*item;

	s1 = cgs.scores1;
	s2 = cgs.scores2;

	y -= BIGCHAR_HEIGHT + 8;

	y1 = y;

	// draw from the right side to left
	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL ) {
		x = 640;
		color[0] = 0.0f;
		color[1] = 0.0f;
		color[2] = 1.0f;
		color[3] = 0.33f;
		s = va( "%2i", s2 );
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
		x -= w;
		CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
			CG_DrawPic( x, y - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
		}
		CG_DrawBigString( x + 4, y, s, 1.0F );

		if ( cgs.gametype == GT_CTF || cgs.gametype == GT_CTFS || cgs.gametype == GT_CCTF ) {
			item = BG_FindItemForPowerup( PW_BLUEFLAG );
			if ( item ) {
				y1 = y - BIGCHAR_HEIGHT - 8;
				if ( cgs.blueflag >= 0 && cgs.blueflag <= 2 ) {
					if ( cgs.gametype == GT_CTFS ) {
						CG_DrawPic( x, y1 - 10, w, w - 10, cgs.media.blueFlagShader[cgs.blueflag] );
					} else {
						CG_DrawPic( x, y1 - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.blueFlagShader[cgs.blueflag] );
					}
				}
			}
		}

		if ( cgs.gametype == GT_CTFS ) {
			y2 = y - 60;
			CG_FillRect( x, y2 - 4, w, BIGCHAR_HEIGHT + 8, color );
			if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
				CG_DrawPic( x, y2 - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
			}
			CG_DrawPic( x, y2 - 33, w, w - 10, cgs.media.teamBlueShader );
			s = va( "%2i", cg.blueTeamCount );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			CG_DrawBigString( x + 4, y2, s, 1.0F );
		}

		color[0] = 1.0f;
		color[1] = 0.0f;
		color[2] = 0.0f;
		color[3] = 0.33f;
		s = va( "%2i", s1 );
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
		x -= w;
		CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
			CG_DrawPic( x, y - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
		}
		CG_DrawBigString( x + 4, y, s, 1.0F );

		if ( cgs.gametype == GT_CTF || cgs.gametype == GT_CTFS || cgs.gametype == GT_CCTF ) {
			item = BG_FindItemForPowerup( PW_REDFLAG );
			if ( item ) {
				y1 = y - BIGCHAR_HEIGHT - 8;
				if ( cgs.redflag >= 0 && cgs.redflag <= 2 ) {
					if ( cgs.gametype == GT_CTFS ) {
						CG_DrawPic( x, y1 - 10, w, w - 10, cgs.media.redFlagShader[cgs.redflag] );
					} else {
						CG_DrawPic( x, y1 - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.redFlagShader[cgs.redflag] );
					}
				}
			}
		}

		if ( cgs.gametype == GT_CTFS ) {
			y2 = y - 60;
			CG_FillRect( x, y2 - 4, w, BIGCHAR_HEIGHT + 8, color );
			if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
				CG_DrawPic( x, y2 - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
			}
			CG_DrawPic( x, y2 - 33, w, w - 10, cgs.media.teamRedShader );
			s = va( "%2i", cg.redTeamCount );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			CG_DrawBigString( x + 4, y2, s, 1.0F );
		}

		if ( cgs.gametype == GT_1FCTF ) {
			item = BG_FindItemForPowerup( PW_NEUTRALFLAG );
			if ( item ) {
				y1 = y - BIGCHAR_HEIGHT - 8;
				if ( cgs.flagStatus >= 0 && cgs.flagStatus <= 3 ) {
					CG_DrawPic( x, y1 - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.flagShader[cgs.flagStatus] );
				}
			}
		}

		if ( cgs.gametype >= GT_CTF ) {
			v = cgs.capturelimit;
		} else {
			v = cgs.fraglimit;
		}
		if ( v ) {
			s = va( "%2i", v );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			x -= w;
			CG_DrawBigString( x + 4, y, s, 1.0F );
		}
	} else {
		qboolean	spectator;

		x = 640;
		score = cg.snap->ps.persistant[PERS_SCORE];
		spectator = ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR );

		// always show your score in the second box if not in first place
		if ( s1 != score ) {
			s2 = score;
		}
		if ( s2 != SCORE_NOT_PRESENT ) {
			s = va( "%2i", s2 );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			x -= w;
			if ( !spectator && score == s2 && score != s1 ) {
				color[0] = 1.0f;
				color[1] = 0.0f;
				color[2] = 0.0f;
				color[3] = 0.33f;
				CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
				CG_DrawPic( x, y - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
			} else {
				color[0] = 0.5f;
				color[1] = 0.5f;
				color[2] = 0.5f;
				color[3] = 0.33f;
				CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
			}
			CG_DrawBigString( x + 4, y, s, 1.0F );
		}

		// first place
		if ( s1 != SCORE_NOT_PRESENT ) {
			s = va( "%2i", s1 );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			x -= w;
			if ( !spectator && score == s1 ) {
				color[0] = 0.0f;
				color[1] = 0.0f;
				color[2] = 1.0f;
				color[3] = 0.33f;
				CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
				CG_DrawPic( x, y - 4, w, BIGCHAR_HEIGHT + 8, cgs.media.selectShader );
			} else {
				color[0] = 0.5f;
				color[1] = 0.5f;
				color[2] = 0.5f;
				color[3] = 0.33f;
				CG_FillRect( x, y - 4, w, BIGCHAR_HEIGHT + 8, color );
			}
			CG_DrawBigString( x + 4, y, s, 1.0F );
		}

		if ( cgs.fraglimit && cgs.gametype != GT_PORTAL ) {
			s = va( "%2i", cgs.fraglimit );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH + 8;
			x -= w;
			CG_DrawBigString( x + 4, y, s, 1.0F );
		}
	}

	return y1 - 8;
}

/*
================
CG_DrawPowerups
================
*/
static float CG_DrawPowerups( float y ) {
	int				sorted[MAX_POWERUPS];
	int				sortedTime[MAX_POWERUPS];
	int				i, j, k;
	int				active;
	playerState_t	*ps;
	int				t;
	gitem_t			*item;
	int				x;
	int				color;
	float			size;
	float			f;
	static float	colors[2][4] = {
		{ 0.2f, 1.0f, 0.2f, 1.0f },
		{ 1.0f, 0.2f, 0.2f, 1.0f }
	};

	ps = &cg.snap->ps;

	if ( ps->stats[STAT_HEALTH] <= 0 ) {
		return y;
	}

	// sort the list by time remaining
	active = 0;
	for ( i = 0; i < MAX_POWERUPS; i++ ) {
		if ( !ps->powerups[i] ) {
			continue;
		}
		t = ps->powerups[i] - cg.time;
		// skip flags and expired powerups
		if ( i == PW_REDFLAG || i == PW_BLUEFLAG || t < 0 ) {
			continue;
		}

		// insert into the list
		for ( j = 0; j < active; j++ ) {
			if ( sortedTime[j] >= t ) {
				for ( k = active - 1; k >= j; k-- ) {
					sorted[k + 1] = sorted[k];
					sortedTime[k + 1] = sortedTime[k];
				}
				break;
			}
		}
		sorted[j] = i;
		sortedTime[j] = t;
		active++;
	}

	// draw the icons and timers
	x = 640 - ICON_SIZE - CHAR_WIDTH * 2;
	for ( i = 0; i < active; i++ ) {
		item = BG_FindItemForPowerup( sorted[i] );

		if ( item ) {
			color = 1;

			y -= ICON_SIZE;

			trap_R_SetColor( colors[color] );
			if ( sortedTime[i] / 1000 < 999 )
				CG_DrawField( x, y, 2, sortedTime[i] / 1000 );

			t = ps->powerups[ sorted[i] ];
			if ( t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME ) {
				trap_R_SetColor( NULL );
			} else {
				vec4_t modulate;

				f = (float)( t - cg.time ) / POWERUP_BLINK_TIME;
				f -= (int)f;
				modulate[0] = modulate[1] = modulate[2] = modulate[3] = f;
				trap_R_SetColor( modulate );
			}

			if ( cg.powerupActive == sorted[i] &&
				cg.time - cg.powerupTime < PULSE_TIME ) {
				f = 1.0 - ( ( (float)cg.time - cg.powerupTime ) / PULSE_TIME );
				size = ICON_SIZE * ( 1.0 + ( PULSE_SCALE - 1.0 ) * f );
			} else {
				size = ICON_SIZE;
			}

			CG_DrawPic( 640 - size, y + ICON_SIZE / 2 - size / 2,
				size, size, trap_R_RegisterShader( item->icon ) );
		}
	}
	trap_R_SetColor( NULL );

	return y;
}

/*
=====================
CG_DrawLowerRight
=====================
*/
static void CG_DrawLowerRight( void ) {
	float	y;

	y = 480 - ICON_SIZE;

	if ( cgs.gametype >= GT_TEAM && cg_drawTeamOverlay.integer == 2 ) {
		if ( cg_threewaveStatusBar.integer ) {
			y -= 16;
		}
		y = CG_DrawTeamOverlay( y, qtrue, qfalse );
	}

	if ( cg_threewaveStatusBar.integer ) {
	} else {
		y = CG_DrawScores( y );
	}

	CG_DrawMatchCountdown( y );

	if ( !cg_threewaveStatusBar.integer && cgs.gametype == GT_CTFS ) {
		CG_DrawCTFSOffenseDefenseIcons( y );
	}

	if ( cg_threewaveStatusBar.integer ) {
	} else {
		y = CG_DrawPowerups( y );
	}
}

/*
===================
CG_DrawPickupItem
===================
*/
static int CG_DrawPickupItem( int y ) {
	int		value;
	float	*fadeColor;

	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		return y;
	}

	y -= ICON_SIZE;

	value = cg.itemPickup;
	if ( value ) {
		fadeColor = CG_FadeColor( cg.itemPickupTime, 3000 );
		if ( fadeColor ) {
			CG_RegisterItemVisuals( value );
			trap_R_SetColor( fadeColor );
			CG_DrawPic( 8, y, ICON_SIZE, ICON_SIZE, cg_items[ value ].icon );
			CG_DrawBigString( ICON_SIZE + 16, y + ( ICON_SIZE / 2 - BIGCHAR_HEIGHT / 2 ), bg_itemlist[ value ].pickup_name, fadeColor[0] );
			trap_R_SetColor( NULL );
		}
	}

	return y;
}

/*
=====================
CG_DrawLowerLeft
=====================
*/
static void CG_DrawLowerLeft( void ) {
	float	y;

	y = 480 - ICON_SIZE;

	if ( cgs.gametype >= GT_TEAM && cg_drawTeamOverlay.integer == 3 ) {
		y = CG_DrawTeamOverlay( y, qfalse, qfalse );
	}

	y = CG_DrawPickupItem( y );
}


//===========================================================================================

/*
=================
CG_DrawTeamInfo
=================
*/
static void CG_DrawTeamInfo( void ) {
	int		w, h;
	int		i, len;
	vec4_t	hcolor;
	int		chatHeight;

#define CHATLOC_Y 420 // bottom end
#define CHATLOC_X 0

	if ( cg_teamChatHeight.integer < TEAMCHAT_HEIGHT ) {
		chatHeight = cg_teamChatHeight.integer;
	} else {
		chatHeight = TEAMCHAT_HEIGHT;
	}
	if ( chatHeight <= 0 ) {
		return; // disabled
	}

	if ( cgs.teamLastChatPos != cgs.teamChatPos ) {
		if ( cg.time - cgs.teamChatMsgTimes[cgs.teamLastChatPos % chatHeight] > cg_teamChatTime.integer ) {
			cgs.teamLastChatPos++;
		}

		h = ( cgs.teamChatPos - cgs.teamLastChatPos ) * TINYCHAR_HEIGHT;

		w = 0;

		for ( i = cgs.teamLastChatPos; i < cgs.teamChatPos; i++ ) {
			len = CG_DrawStrlen( cgs.teamChatMsgs[i % chatHeight] );
			if ( len > w ) {
				w = len;
			}
		}
		w *= TINYCHAR_WIDTH;
		w += TINYCHAR_WIDTH * 2;

		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
			hcolor[0] = 1.0f;
			hcolor[1] = 0.0f;
			hcolor[2] = 0.0f;
			hcolor[3] = 0.33f;
		} else if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
			hcolor[0] = 0.0f;
			hcolor[1] = 0.0f;
			hcolor[2] = 1.0f;
			hcolor[3] = 0.33f;
		} else {
			hcolor[0] = 0.0f;
			hcolor[1] = 1.0f;
			hcolor[2] = 0.0f;
			hcolor[3] = 0.33f;
		}

		trap_R_SetColor( hcolor );
		CG_DrawPic( CHATLOC_X, CHATLOC_Y - h, 640, h, cgs.media.teamStatusBar );
		trap_R_SetColor( NULL );

		hcolor[0] = hcolor[1] = hcolor[2] = 1.0f;
		hcolor[3] = 1.0f;

		for ( i = cgs.teamChatPos - 1; i >= cgs.teamLastChatPos; i-- ) {
			CG_DrawStringExt( CHATLOC_X + TINYCHAR_WIDTH,
				CHATLOC_Y - ( cgs.teamChatPos - i ) * TINYCHAR_HEIGHT,
				cgs.teamChatMsgs[i % chatHeight], hcolor, qfalse, qfalse,
				TINYCHAR_WIDTH, TINYCHAR_HEIGHT, 0 );
		}
	}
}

/*
===================
CG_DrawHoldableItem
===================
*/
static void CG_DrawHoldableItem( void ) {
	int		value;

	value = cg.snap->ps.stats[STAT_HOLDABLE_ITEM];
	if ( value ) {
		CG_RegisterItemVisuals( value );
		CG_DrawPic( 640 - ICON_SIZE, ( SCREEN_HEIGHT - ICON_SIZE ) / 2, ICON_SIZE, ICON_SIZE, cg_items[ value ].icon );
	}
}

/*
===================
CG_DrawReward
===================
*/
static void CG_DrawReward( void ) {
	float	*color;
	int		i, count;
	float	x, y;
	char	buf[32];

	if ( !cg_drawRewards.integer ) {
		return;
	}

	color = CG_FadeColor( cg.rewardTime, REWARD_TIME );
	if ( !color ) {
		if ( cg.rewardStack > 0 ) {
			for ( i = 0; i < cg.rewardStack; i++ ) {
				cg.rewardSound[i] = cg.rewardSound[i + 1];
				cg.rewardShader[i] = cg.rewardShader[i + 1];
				cg.rewardCount[i] = cg.rewardCount[i + 1];
			}
			cg.rewardTime = cg.time;
			cg.rewardStack--;
			color = CG_FadeColor( cg.rewardTime, REWARD_TIME );
			trap_S_StartLocalSound( cg.rewardSound[0], CHAN_ANNOUNCER );
		} else {
			return;
		}
	}

	trap_R_SetColor( color );

	if ( cg.rewardCount[0] >= 10 ) {
		y = 56;
		x = 320 - ICON_SIZE / 2;
		CG_DrawPic( x, y, ICON_SIZE - 4, ICON_SIZE - 4, cg.rewardShader[0] );
		Com_sprintf( buf, sizeof( buf ), "%d", cg.rewardCount[0] );
		x = ( SCREEN_WIDTH - SMALLCHAR_WIDTH * CG_DrawStrlen( buf ) ) / 2;
		CG_DrawStringExt( x, y + ICON_SIZE, buf, color, qfalse, qtrue,
								SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT, 0 );
	} else {
		count = cg.rewardCount[0];

		y = 56;
		x = 320 - count * ICON_SIZE / 2;
		for ( i = 0; i < count; i++ ) {
			CG_DrawPic( x, y, ICON_SIZE - 4, ICON_SIZE - 4, cg.rewardShader[0] );
			x += ICON_SIZE;
		}
	}
	trap_R_SetColor( NULL );
}


/*
===============================================================================

LAGOMETER

===============================================================================
*/

#define	LAG_SAMPLES		128

typedef struct {
	int		frameSamples[LAG_SAMPLES];
	int		frameCount;
	int		snapshotFlags[LAG_SAMPLES];
	int		snapshotSamples[LAG_SAMPLES];
	int		snapshotCount;
} lagometer_t;

lagometer_t		lagometer;

/*
==============
CG_AddLagometerFrameInfo

Adds the current interpolate / extrapolate bar for this frame
==============
*/
void CG_AddLagometerFrameInfo( void ) {
	int			offset;

	offset = cg.time - cg.latestSnapshotTime;
	lagometer.frameSamples[ lagometer.frameCount & ( LAG_SAMPLES - 1 ) ] = offset;
	lagometer.frameCount++;
}

/*
==============
CG_AddLagometerSnapshotInfo

Each time a snapshot is received, log its ping time and
the number of snapshots that were dropped before it.

Pass NULL for a dropped packet.
==============
*/
void CG_AddLagometerSnapshotInfo( snapshot_t *snap ) {
	// dropped packet
	if ( !snap ) {
		lagometer.snapshotSamples[ lagometer.snapshotCount & ( LAG_SAMPLES - 1 ) ] = -1;
		lagometer.snapshotCount++;
		return;
	}

	// add this snapshot's info
	lagometer.snapshotSamples[ lagometer.snapshotCount & ( LAG_SAMPLES - 1 ) ] = snap->ping;
	lagometer.snapshotFlags[ lagometer.snapshotCount & ( LAG_SAMPLES - 1 ) ] = snap->snapFlags;
	lagometer.snapshotCount++;
}

/*
==============
CG_DrawDisconnect

Should we draw something differnet for long lag vs no packets?
==============
*/
static void CG_DrawDisconnect( void ) {
	float		x, y;
	int			cmdNum;
	usercmd_t	cmd;
	const char	*s;
	int			w;

	if ( cg.paused ) {
		return;
	}

	// draw the phone jack if we are completely past our buffers
	cmdNum = trap_GetCurrentCmdNumber() - CMD_BACKUP + 1;
	trap_GetUserCmd( cmdNum, &cmd );
	if ( cmd.serverTime <= cg.snap->ps.commandTime
		|| cmd.serverTime > cg.time ) {
		return;
	}

	// also add text in center of screen
	s = "Connection Interrupted";
	w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
	CG_DrawBigString( 320 - w / 2, 100, s, 1.0F );

	// blink the icon
	if ( ( cg.time >> 9 ) & 1 ) {
		return;
	}

	x = 640 - 48;
	y = 480 - 48;

	if ( cg_threewaveStatusBar.integer ) {
		if ( cg_drawTeamOverlay.integer != 1 ) {
			x = 640 - 48;
			y = 0;
		} else {
			y = 480 - 120;
		}
	}

	CG_DrawPic( x, y, 48, 48, trap_R_RegisterShader( "gfx/2d/net.tga" ) );
}


#define	MAX_LAGOMETER_PING	900
#define	MAX_LAGOMETER_RANGE	300

/*
==============
CG_DrawLagometer
==============
*/
static void CG_DrawLagometer( void ) {
	int		a, x, y, i;
	float	v;
	float	ax, ay, aw, ah, mid, range;
	int		color;
	float	vscale;

	if ( !cg_lagometer.integer ) {
		CG_DrawDisconnect();
		return;
	}

	//
	// draw the graph
	//
	x = 640 - 48;
	y = 480 - 48;

	if ( cg_threewaveStatusBar.integer ) {
		if ( cg_drawTeamOverlay.integer != 1 ) {
			x = 592;
			y = 0;
		} else {
			y = 360;
		}
	}

	trap_R_SetColor( NULL );
	CG_DrawPic( x, y, 48, 48, cgs.media.lagometerShader );

	ax = x;
	ay = y;
	aw = 48;
	ah = 48;
	CG_AdjustFrom640( &ax, &ay, &aw, &ah );

	color = -1;
	range = ah / 3;
	mid = ay + range;

	vscale = range / MAX_LAGOMETER_RANGE;

	// draw the frame interpolate / extrapolate graph
	for ( a = 0; a < aw; a++ ) {
		i = ( lagometer.frameCount - 1 - a ) & ( LAG_SAMPLES - 1 );
		v = lagometer.frameSamples[i];
		v *= vscale;
		if ( v > 0 ) {
			if ( color != 1 ) {
				color = 1;
				trap_R_SetColor( g_color_table[ColorIndex( COLOR_YELLOW )] );
			}
			if ( v > range ) {
				v = range;
			}
			trap_R_DrawStretchPic( ax + aw - a, mid - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader );
		} else if ( v < 0 ) {
			if ( color != 2 ) {
				color = 2;
				trap_R_SetColor( g_color_table[ColorIndex( COLOR_BLUE )] );
			}
			v = -v;
			if ( v > range ) {
				v = range;
			}
			trap_R_DrawStretchPic( ax + aw - a, mid, 1, v, 0, 0, 0, 0, cgs.media.whiteShader );
		}
	}

	// draw the snapshot latency / drop graph
	range = ah / 2;
	vscale = range / MAX_LAGOMETER_PING;

	for ( a = 0; a < aw; a++ ) {
		i = ( lagometer.snapshotCount - 1 - a ) & ( LAG_SAMPLES - 1 );
		v = lagometer.snapshotSamples[i];
		if ( v > 0 ) {
			if ( lagometer.snapshotFlags[i] & SNAPFLAG_RATE_DELAYED ) {
				if ( color != 5 ) {
					color = 5;	// YELLOW for rate delay
					trap_R_SetColor( g_color_table[ColorIndex( COLOR_YELLOW )] );
				}
			} else {
				if ( color != 3 ) {
					color = 3;
					trap_R_SetColor( g_color_table[ColorIndex( COLOR_GREEN )] );
				}
			}
			v = v * vscale;
			if ( v > range ) {
				v = range;
			}
			trap_R_DrawStretchPic( ax + aw - a, ay + ah - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader );
		} else if ( v < 0 ) {
			if ( color != 4 ) {
				color = 4;		// RED for dropped snapshots
				trap_R_SetColor( g_color_table[ColorIndex( COLOR_RED )] );
			}
			trap_R_DrawStretchPic( ax + aw - a, ay + ah - range, 1, range, 0, 0, 0, 0, cgs.media.whiteShader );
		}
	}

	trap_R_SetColor( NULL );

	if ( cg_nopredict.integer || cg_synchronousClients.integer ) {
		CG_DrawBigString( ax, ay, "snc", 1.0 );
	}

	CG_DrawDisconnect();
}



/*
===============================================================================

CENTER PRINTING

===============================================================================
*/


/*
==============
CG_CenterPrint

Called for important messages that should stay in the center of the screen
for a few moments
==============
*/
void CG_CenterPrint( const char *str, int y, int charWidth ) {
	char	*s;

	Q_strncpyz( cg.centerPrint, str, sizeof( cg.centerPrint ) );

	cg.centerPrintTime = cg.time;
	cg.centerPrintY = y;
	cg.centerPrintCharWidth = charWidth;

	// count the number of lines for centering
	cg.centerPrintLines = 1;
	s = cg.centerPrint;
	while ( *s ) {
		if ( *s == '\n' ) {
			cg.centerPrintLines++;
		}
		s++;
	}
}


/*
===================
CG_DrawCenterString
===================
*/
static void CG_DrawCenterString( void ) {
	char	*start;
	int		l;
	int		x, y, w;
	float	*color;

	if ( !cg.centerPrintTime ) {
		return;
	}

	color = CG_FadeColor( cg.centerPrintTime, 1000 * cg_centertime.value );
	if ( !color ) {
		return;
	}

	trap_R_SetColor( color );

	start = cg.centerPrint;

	y = cg.centerPrintY - cg.centerPrintLines * BIGCHAR_HEIGHT / 2;

	while ( 1 ) {
		char linebuffer[1024];

		for ( l = 0; l < 50; l++ ) {
			if ( !start[l] || start[l] == '\n' ) {
				break;
			}
			linebuffer[l] = start[l];
		}
		linebuffer[l] = 0;

		w = cg.centerPrintCharWidth * CG_DrawStrlen( linebuffer );

		x = ( SCREEN_WIDTH - w ) / 2;

		CG_DrawStringExt( x, y, linebuffer, color, qfalse, qtrue,
			cg.centerPrintCharWidth, (int)( cg.centerPrintCharWidth * 1.5 ), 0 );

		y += cg.centerPrintCharWidth * 1.5;

		while ( *start && ( *start != '\n' ) ) {
			start++;
		}
		if ( !*start ) {
			break;
		}
		start++;
	}

	trap_R_SetColor( NULL );
}



/*
================================================================================

CROSSHAIR

================================================================================
*/


/*
=================
CG_DrawCrosshair
=================
*/
static void CG_DrawCrosshair( void ) {
	float		w, h;
	qhandle_t	hShader;
	float		f;
	float		x, y;
	int			ca;

	if ( !cg_drawCrosshair.integer ) {
		return;
	}

	if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR ) {
		return;
	}

	if ( cg.renderingThirdPerson ) {
		return;
	}

	if ( cg.paused ) {
		return;
	}

	// set color based on health
	if ( cg_crosshairHealth.integer ) {
		vec4_t		hcolor;

		CG_ColorForHealth( hcolor );
		trap_R_SetColor( hcolor );
	} else {
		trap_R_SetColor( NULL );
	}

	w = h = cg_crosshairSize.value;

	// pulse the size of the crosshair when picking up items
	f = cg.time - cg.itemPickupBlendTime;
	if ( f > 0 && f < ITEM_BLOB_TIME ) {
		f /= ITEM_BLOB_TIME;
		w *= ( 1 + f );
		h *= ( 1 + f );
	}

	x = cg_crosshairX.integer;
	y = cg_crosshairY.integer;
	CG_AdjustFrom640( &x, &y, &w, &h );

	ca = cg_drawCrosshair.integer;
	if ( ca < 0 ) {
		ca = 0;
	}
	hShader = cgs.media.crosshairShader[ ca % NUM_CROSSHAIRS ];

	if ( cg_crosshaircolor.integer || cg_crosshairHealth.integer ) {
		hShader = cgs.media.crosshairColorShader[ ca % NUM_CROSSHAIRS ];
	}

	if ( cg_crosshaircolor.integer ) {
		if ( cg_crosshaircolor.integer >= 0 && cg_crosshaircolor.integer <= 7 ) {
			vec4_t chColor;
			memcpy( chColor, g_color_table[cg_crosshaircolor.integer], sizeof( chColor ) );
			trap_R_SetColor( chColor );
		}
	}

	trap_R_DrawStretchPic( x + cg.refdef.x + 0.5 * ( cg.refdef.width - w ),
		y + cg.refdef.y + 0.5 * ( cg.refdef.height - h ),
		w, h, 0, 0, 1, 1, hShader );
	trap_R_SetColor( NULL );
}

/*
=================
CG_FindPortalByIndex
=================
*/
static portalInfo_t *CG_FindPortalByIndex( int portalNum ) {
	int i;

	for ( i = 0; i < 64; i++ ) {
		if ( portals[i].portalNum == portalNum ) {
			return &portals[i];
		}
	}
	return &portals[0];
}

/*
=================
CG_DrawPortalInfo
=================
*/
static void CG_DrawPortalInfo( portalInfo_t *portal ) {
	static portalInfo_t	*lastPortal = NULL;
	static int			slideW = 0;
	static int			slideH = 0;
	static int			lastTime = -1;
	int					episode = 0;
	char				voteStr[64];
	vec4_t				bg;
	char				authorStr[1024];

	if ( cgs.enablePortal == 2 ) {
		if ( portal->portalNum >= 1 && portal->portalNum <= 8 ) {
			episode = 1;
			if ( !portal->votes ) {
				portal->votes = CG_FindPortalByIndex( 1 )->votes;
			}
		} else if ( portal->portalNum >= 9 && portal->portalNum <= 16 ) {
			episode = 2;
			if ( !portal->votes ) {
				portal->votes = CG_FindPortalByIndex( 9 )->votes;
			}
		} else if ( portal->portalNum >= 17 && portal->portalNum <= 24 ) {
			episode = 3;
			if ( !portal->votes ) {
				portal->votes = CG_FindPortalByIndex( 17 )->votes;
			}
		} else if ( portal->portalNum >= 25 && portal->portalNum <= 32 ) {
			episode = 4;
			if ( !portal->votes ) {
				portal->votes = CG_FindPortalByIndex( 25 )->votes;
			}
		} else {
			episode = -1;
		}
	}

	// Gametype portal
	if ( portal->gametype != -1 ) {
		if ( portal->votes == 0 ) {
			strcpy( voteStr, "No votes" );
		} else if ( portal->votes == 1 ) {
			strcpy( voteStr, "1 vote" );
		} else {
			Com_sprintf( voteStr, sizeof( voteStr ), "%i votes", portal->votes );
		}

		CG_CenterPrint( va( "%s\n%s\n%s%s%s so far\n",
			portal->longName, portal->author, "^3", voteStr, "^7" ), 38, 11 );
	} else {
		// Unused map portal
		if ( !strlen( portal->mapName ) ) {
			CG_CenterPrint( "This portal is not in use", 24, 8 );
			return;
		}

		if ( lastTime == -1 ) {
			lastTime = cg.time;
		}
		if ( lastPortal != portal ) {
			slideW = 128;
			slideH = 128;
		} else {
			slideW = (int)( slideW - (float)( cg.time - lastTime ) / 1.2f );
			slideH = (int)( slideH - (float)( cg.time - lastTime ) / 1.5f );
			if ( slideW < 0 ) {
				slideW = 0;
			}
			if ( slideH < 0 ) {
				slideH = 0;
			}
		}

		CG_DrawPic( (float)( 320 - ( slideW - 128 ) ), 0, (float)( 128 - slideW ), (float)( 128 - slideH ), portal->levelshot );

		if ( portal->votes == 0 ) {
			strcpy( voteStr, "No votes" );
		} else if ( portal->votes == 1 ) {
			strcpy( voteStr, "1 vote" );
		} else {
			Com_sprintf( voteStr, sizeof( voteStr ), "%i votes", portal->votes );
		}

		if ( (int)strlen( portal->author ) > 1 && strcmp( portal->author, "none" ) != 0 && (int)strlen( portal->author ) < 32 ) {
			Com_sprintf( authorStr, sizeof( authorStr ), "By %s", portal->author );
		} else {
			authorStr[0] = '\0';
		}

		bg[0] = colorDkGrey[0] * 0.75f;
		bg[1] = colorDkGrey[1] * 0.75f;
		bg[2] = colorDkGrey[2] * 0.75f;
		bg[3] = 0.35f;

		if ( episode <= 0 ) {
			CG_CenterPrint( va( "%s [%s]\n%s\n\n%s%s%s so far\n",
				( !strcmp( portal->longName, "none" ) ) ? "" : portal->longName,
				portal->mapName, authorStr, "^3", voteStr, "^7" ), 38, 11 );
		} else {
			CG_CenterPrint( va( "%s [%s]\n%s\n\n%s%s\nfor Episode %d%s so far\n",
				portal->longName, portal->mapName, authorStr, "^3", voteStr, episode, "^7" ), 48, 11 );
		}
	}

	lastPortal = portal;
	lastTime = cg.time;
}

/*
=================
CG_ScanForCrosshairEntity
=================
*/
static void CG_ScanForCrosshairEntity( void ) {
	trace_t				trace;
	vec3_t				start, end;
	int					content;
	portalInfo_t		*portal = NULL;
	static portalInfo_t	*cachedPortal = NULL;
	static int			cachedPortalTime;

	VectorCopy( cg.refdef.vieworg, start );
	VectorMA( start, 131072, cg.refdef.viewaxis[0], end );

	CG_Trace( &trace, start, vec3_origin, vec3_origin, end,
		cg.snap->ps.clientNum, CONTENTS_SOLID | CONTENTS_BODY );

	if ( cgs.gametype == GT_PORTAL ) {
		int entNum;
		VectorMA( start, 500, cg.refdef.viewaxis[0], end );
		entNum = CG_TracePortalTrigger( start, end );
		if ( entNum > 0 )
			portal = CG_FindPortal( entNum );
		if ( !portal && cachedPortal ) {
			if ( cg.time - cachedPortalTime < 1000 ) {
				CG_DrawPortalInfo( cachedPortal );
			}
		} else {
			if ( portal ) {
				CG_DrawPortalInfo( portal );
			}
			cachedPortalTime = cg.time;
			cachedPortal = portal;
		}
	}

	if ( trace.entityNum >= MAX_CLIENTS ) {
		return;
	}

	// if the player is in fog, don't show it
	content = trap_CM_PointContents( trace.endpos, 0 );
	if ( content & CONTENTS_FOG ) {
		return;
	}

	// if the player is invisible, don't show it
	if ( cg_entities[ trace.entityNum ].currentState.powerups & ( 1 << PW_INVIS ) ) {
		return;
	}

	// update the fade timer
	cg.crosshairClientNum = trace.entityNum;
	cg.crosshairClientTime = cg.time;
}


/*
=====================
CG_DrawCrosshairNames
=====================
*/
static void CG_DrawCrosshairNames( void ) {
	float		*color;
	char		*name;
	float		w;

	if ( !cg_drawCrosshair.integer ) {
		return;
	}
	if ( !cg_drawCrosshairNames.integer && cgs.gametype != GT_PORTAL ) {
		return;
	}
	if ( cg.renderingThirdPerson ) {
		return;
	}
	if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) && cg.ctfsCountdownEnd > cg.time ) {
		return;
	}

	// scan the known entities to see if the crosshair is sighted on one
	CG_ScanForCrosshairEntity();

	// draw the name of the player being looked at
	color = CG_FadeColor( cg.crosshairClientTime, 1000 );
	if ( !color ) {
		trap_R_SetColor( NULL );
		return;
	}

	name = cgs.clientinfo[ cg.crosshairClientNum ].name;
	w = CG_DrawStrlen( name ) * BIGCHAR_WIDTH;
	CG_DrawBigString( 320 - w / 2, 170, name, color[3] * 0.5f );

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL &&
		cgs.clientinfo[cg.snap->ps.clientNum].team == cgs.clientinfo[cg.crosshairClientNum].team &&
		cg_drawTeamHealth.integer ) {
		int health = cgs.clientinfo[cg.crosshairClientNum].health;

		if ( health > 0 ) {
			int colOffset = ( health < 10 ) ? 5 : ( ( health < 100 ) ? 6 : 7 );

			name = va( "  %d    %d", health, cgs.clientinfo[cg.crosshairClientNum].armor );
			w = CG_DrawStrlen( name ) * SMALLCHAR_WIDTH;
			CG_DrawSmallString( 320 - w / 2, 190, name, color[3] * 0.5f );
			CG_DrawPic( 320 - w / 2, 190, 16, 16, cgs.clientinfo[cg.crosshairClientNum].modelIcon );

			if ( cgs.clientinfo[cg.crosshairClientNum].armor > 0 ) {
				if ( cgs.clientinfo[cg.crosshairClientNum].armorType == ARMOR_YELLOW )
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.armorIcon );
				else if ( cgs.clientinfo[cg.crosshairClientNum].armorType == ARMOR_RED )
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.redArmorIcon );
				else
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.greenArmorIcon );
			}
		}
	}

	trap_R_SetColor( NULL );
}


//==============================================================================

/*
=================
CG_DrawSpectator
=================
*/
static void CG_DrawSpectator( void ) {
	CG_DrawBigString( 320 - 9 * 8, 420, "SPECTATOR", 1.0F );
	if ( cgs.gametype == GT_TOURNAMENT ) {
		CG_DrawBigString( 320 - 15 * 8, 460, "waiting to play", 1.0F );
	} else if ( cgs.gametype >= GT_TEAM ) {
		vec4_t white;

		white[0] = 1.0f;
		white[1] = 1.0f;
		white[2] = 1.0f;
		white[3] = 1.0f;
		CG_DrawString( 100, 446, "Press ^3ESC^7 and use the ^3START^7 menu to choose a team", 10, 15, white );
		CG_DrawString( 0, 460, "Press ^3FIRE ^7to start following, ^3LEFT ^7and ^3RIGHT^7 to switch players", 10, 15, white );
	}
}

/*
=================
CG_DrawVote
=================
*/
static void CG_DrawVote( void ) {
	char	*s;
	char	*s2;
	int		sec;

	if ( !cgs.voteTime ) {
		return;
	}

	// play a talk beep whenever it is modified
	if ( cgs.voteModified ) {
		cgs.voteModified = qfalse;
		trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
	}

	sec = ( VOTE_TIME - ( cg.time - cgs.voteTime ) ) / 1000;
	if ( sec < 0 ) {
		sec = 0;
	}
	s = va( "VOTE(%2i):%s", sec, cgs.voteString );
	CG_DrawSmallString( 0, 58, s, 1.0F );
	s2 = va( "^7[^2YES:%2i ^7][ ^1NO:%2i ^7]", cgs.voteYes, cgs.voteNo );
	CG_DrawSmallString( 0, 76, s2, 1.0F );
}

/*
=================
CG_DrawTeamVote
=================
*/
static void CG_DrawTeamVote( void ) {
	char	*s;
	int		sec, cs_offset;

	if ( cgs.clientinfo->team == TEAM_RED ) {
		cs_offset = 0;
	} else if ( cgs.clientinfo->team == TEAM_BLUE ) {
		cs_offset = 1;
	} else {
		return;
	}

	if ( !cgs.teamVoteTime[cs_offset] ) {
		return;
	}

	// play a talk beep whenever it is modified
	if ( cgs.teamVoteModified[cs_offset] ) {
		cgs.teamVoteModified[cs_offset] = qfalse;
		trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
	}

	sec = ( VOTE_TIME - ( cg.time - cgs.teamVoteTime[cs_offset] ) ) / 1000;
	if ( sec < 0 ) {
		sec = 0;
	}
	s = va( "TEAMVOTE(%i):%s yes:%i no:%i", sec, cgs.teamVoteString[cs_offset],
							cgs.teamVoteYes[cs_offset], cgs.teamVoteNo[cs_offset] );
	CG_DrawSmallString( 0, 90, s, 1.0F );
}

/*
=================
CG_DrawScoreboard
=================
*/
static qboolean CG_DrawScoreboard( void ) {
	return CG_DrawNewScoreboard();
}

/*
=================
CG_DrawIntermission
=================
*/
static void CG_DrawIntermission( void ) {
	if ( cgs.gametype == GT_SINGLE_PLAYER ) {
		CG_DrawCenterString();
		return;
	}
	cg.scoreFadeTime = cg.time;
	if ( cg.intermissionStarted == 1 )
		cg.scoreBoardShowing = CG_DrawScoreboard();
	if ( cg.intermissionStarted == 2 )
		cg.scoreBoardShowing = CG_DrawHighscores();
	if ( cg.intermissionStarted == 3 )
		cg.scoreBoardShowing = CG_DrawScoreboard();
}

/*
=================
CG_DrawFollow
=================
*/
static qboolean CG_DrawFollow( void ) {
	float		x;
	vec4_t		color;
	const char	*name;

	if ( !( cg.snap->ps.pm_flags & PMF_FOLLOW ) ) {
		return qfalse;
	}

	color[0] = 1;
	color[1] = 1;
	color[2] = 1;
	color[3] = 1;

	name = cgs.clientinfo[ cg.snap->ps.clientNum ].name;
	x = (float)( 320 - ( CG_DrawStrlen( va( "following %s", name ) ) * BIGCHAR_WIDTH ) / 2 );
	CG_DrawBigString( (int)x, 20, va( "following %s", name ), 1.0F );

	return qtrue;
}

/*
=================
CG_DrawAmmoWarning
=================
*/
static void CG_DrawAmmoWarning( void ) {
	const char	*s;
	int			w;

	if ( cg_drawAmmoWarning.integer == 0 ) {
		return;
	}

	if ( !cg.lowAmmoWarning ) {
		return;
	}

	if ( cgs.gametype == GT_PORTAL ) {
		return;
	}

	if ( cg.lowAmmoWarning == 2 ) {
		s = "OUT OF AMMO";
	} else {
		s = "LOW AMMO WARNING";
	}
	w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
	CG_DrawBigString( 320 - w / 2, 64, s, 1.0F );
}

/*
=================
CG_DrawWarmup
=================
*/
static void CG_DrawWarmup( void ) {
	int				w;
	int				sec;
	int				i;
	float			scale;
	clientInfo_t	*ci1, *ci2;
	int				cw;
	const char		*s;
	const char		*sub;

	sec = cg.warmup;
	if ( !sec ) {
		return;
	}

	if ( sec < 0 ) {
		if ( sec == -1 ) {
			s = "Waiting for players";
		} else if ( sec == -2 ) {
			s = "Waiting for everyone ready";
			sub = "^2Click fire to ready up";
		} else {
			s = "No warmup info";
			sub = "error";
		}
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 320 - w / 2, 24, s, 1.0F );
		if ( sec == -2 ) {
			w = CG_DrawStrlen( sub ) * SMALLCHAR_WIDTH;
			CG_DrawSmallString( 320 - w / 2, 40, sub, 1.0F );
		}
		cg.warmupCount = 0;
		return;
	}

	if ( cgs.gametype == GT_TOURNAMENT ) {
		// find the two active players
		ci1 = NULL;
		ci2 = NULL;
		for ( i = 0; i < cgs.maxclients; i++ ) {
			if ( cgs.clientinfo[i].infoValid && cgs.clientinfo[i].team == TEAM_FREE ) {
				if ( !ci1 ) {
					ci1 = &cgs.clientinfo[i];
				} else {
					ci2 = &cgs.clientinfo[i];
				}
			}
		}

		if ( ci1 && ci2 ) {
			if ( cgs.lithium )
				s = va( "%s^7 vs %s^7 (Lit.)", ci1->name, ci2->name );
			else
				s = va( "%s vs %s", ci1->name, ci2->name );
			w = CG_DrawStrlen( s );
			if ( w > 640 / GIANT_WIDTH ) {
				cw = 640 / w;
			} else {
				cw = GIANT_WIDTH;
			}
			CG_DrawStringExt( 320 - w * cw / 2, 20, s, colorWhite,
					qfalse, qtrue, cw, (int)( cw * 1.5f ), 0 );
		}
	} else {
		if ( cgs.gametype == GT_FFA ) {
			if ( cgs.lithium ) {
				s = "Lithium FFA";
			} else {
				s = "Free For All";
			}
		} else if ( cgs.gametype == GT_TEAM ) {
			if ( cgs.lithium ) {
				s = "Lithium TDM";
			} else {
				s = "Team Deathmatch";
			}
		} else if ( cgs.gametype == GT_CTF ) {
			s = "Capture the Flag";
		} else if ( cgs.gametype == GT_1FCTF ) {
			if ( cgs.lithium ) {
				s = "Lithium One Flag CTF";
			} else {
				s = "One Flag CTF";
			}
		} else if ( cgs.gametype == GT_CCTF ) {
			s = "Classic CTF";
		} else if ( cgs.gametype == GT_CTFS ) {
			s = "Capturestrike";
		} else if ( cgs.gametype == GT_ARENA ) {
			s = "Arena";
		} else if ( cgs.gametype == GT_PORTAL ) {
			s = "Portal Voting";
		} else {
			s = "";
		}
		w = CG_DrawStrlen( s );
		if ( w > 640 / GIANT_WIDTH ) {
			cw = 640 / w;
		} else {
			cw = GIANT_WIDTH;
		}
		CG_DrawStringExt( 320 - w * cw / 2, 25, s, colorWhite,
				qfalse, qtrue, cw, (int)( cw * 1.1f ), 0 );
	}

	sec = ( sec - cg.time ) / 1000;
	if ( sec < 0 ) {
		cg.warmup = 0;
		sec = 0;
	}
	s = va( "Starts in: ^2%i", sec + 1 );
	if ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
	} else {
		if ( sec != cg.warmupCount ) {
			cg.warmupCount = sec;
			switch ( sec ) {
			case 0:
				trap_S_StartLocalSound( cgs.media.count1Sound, CHAN_ANNOUNCER );
				break;
			case 1:
				trap_S_StartLocalSound( cgs.media.count2Sound, CHAN_ANNOUNCER );
				break;
			case 2:
				trap_S_StartLocalSound( cgs.media.count3Sound, CHAN_ANNOUNCER );
				break;
			default:
				break;
			}
		}
	}
	scale = 0.45f;
	switch ( cg.warmupCount ) {
	case 0:
		cw = 28;
		scale = 0.54f;
		break;
	case 1:
		cw = 24;
		scale = 0.51f;
		break;
	case 2:
		cw = 20;
		scale = 0.48f;
		break;
	default:
		cw = 16;
		scale = 0.45f;
		break;
	}

	w = CG_DrawStrlen( s );
	CG_DrawStringExt( 320 - w * cw / 2, 70, s, colorWhite,
			qfalse, qtrue, cw, (int)( cw * 1.5 ), 0 );
}

/*
===============================================================================

THREEWAVE RADIO MENU

===============================================================================
*/

typedef struct {
	int			num;
	const char	*label;
	const char	*cmd;
	qboolean	isSubmenu;
	int			nextPage;
} radioMenuItem_t;

typedef struct {
	int				count;
	radioMenuItem_t	*items;
} radioMenuPage_t;

static radioMenuItem_t s_radioMenu1[] = {
	{ 1, "State...",       NULL, qtrue,  2 },
	{ 2, "Command...",     NULL, qtrue,  8 },
	{ 3, "Acknowledge...", NULL, qtrue,  12 },
	{ 4, "Request...",     NULL, qtrue,  17 },
	{ 5, "General...",     NULL, qtrue,  20 },
	{ 6, "Taunts...",      NULL, qtrue,  25 },
	{ 0, "Radio",          NULL, qtrue,  2 }
};

static radioMenuItem_t s_radioMenu2[] = {
	{ 1, "Incoming...",       NULL, qtrue,  3 },
	{ 2, "Base/Area...",      NULL, qtrue,  4 },
	{ 3, "Flag carrier...",   NULL, qtrue,  5 },
	{ 4, "Item available...", NULL, qtrue,  6 },
	{ 5, "Drop...",           NULL, qtrue,  7 },
	{ 0, "State",             NULL, qfalse, 0 }
};

static radioMenuItem_t s_radioMenu3[] = {
	{ 1, "Incoming", "vsay_team incoming;\n",     qfalse, 0 },
	{ 2, "...high",  "vsay_team incominghigh;\n", qfalse, 0 },
	{ 3, "...low",   "vsay_team incominglow;\n",  qfalse, 0 },
	{ 4, "...quad",  "vsay_team incomingquad;\n", qfalse, 0 },
	{ 0, "Incoming", NULL,                        qfalse, 0 }
};

static radioMenuItem_t s_radioMenu4[] = {
	{ 1, "Base secure",       "vsay_team basesecure;\n",     qfalse, 0 },
	{ 2, "Base overrun",      "vsay_team baseoverrun;\n",    qfalse, 0 },
	{ 3, "Area secure",       "vsay_team areasecure;\n",     qfalse, 0 },
	{ 4, "Area overrun",      "vsay_team areaoverrun;\n",    qfalse, 0 },
	{ 5, "Enemy base secure", "vsay_team enemybaseclear;\n", qfalse, 0 },
	{ 0, "Base/Area",         NULL,                          qfalse, 0 }
};

static radioMenuItem_t s_radioMenu5[] = {
	{ 1, "...is here",      "vsay_team flagcarrierhere;\n", qfalse, 0 },
	{ 2, "...leaving high", "vsay_team flagcarrierhigh;\n", qfalse, 0 },
	{ 3, "...leaving low",  "vsay_team flagcarrierlow;\n",  qfalse, 0 },
	{ 4, "I have the flag", "vsay_team ihaveflag;\n",       qfalse, 0 },
	{ 0, "Flag carrier",    NULL,                           qfalse, 0 }
};

static radioMenuItem_t s_radioMenu6[] = {
	{ 1, "...tech",         "vsay_team techavailable;\n",  qfalse, 0 },
	{ 2, "...armor",        "vsay_team armoravailable;\n", qfalse, 0 },
	{ 3, "...mega",         "vsay_team megaavailable;\n",  qfalse, 0 },
	{ 4, "...item",         "vsay_team itemavailable;\n",  qfalse, 0 },
	{ 5, "I have the quad", "vsay_team gotquad;\n",        qfalse, 0 },
	{ 0, "Item available",  NULL,                          qfalse, 0 }
};

static radioMenuItem_t s_radioMenu7[] = {
	{ 1, "...rune",   "vsay_team droprune;\n",   qfalse, 0 },
	{ 2, "...armor",  "vsay_team droparmor;\n",  qfalse, 0 },
	{ 3, "...ammo",   "vsay_team dropammo;\n",   qfalse, 0 },
	{ 4, "...weapon", "vsay_team dropweapon;\n", qfalse, 0 },
	{ 5, "...flag",   "vsay_team dropflag;\n",   qfalse, 0 },
	{ 0, "Drop",      NULL,                      qfalse, 0 }
};

static radioMenuItem_t s_radioMenu8[] = {
	{ 1, "Attack",      "vsay_team attacknow;\n", qfalse, 0 },
	{ 2, "Defend...",   NULL,                     qtrue,  9 },
	{ 3, "Position...", NULL,                     qtrue,  10 },
	{ 4, "Misc...",     NULL,                     qtrue,  11 },
	{ 0, "Command",     NULL,                     qfalse, 0 }
};

static radioMenuItem_t s_radioMenu9[] = {
	{ 1, "...base",         "vsay_team defendbase;\n",    qfalse, 0 },
	{ 2, "...flag",         "vsay_team defendflag;\n",    qfalse, 0 },
	{ 3, "...flag carrier", "vsay_team defendcarrier;\n", qfalse, 0 },
	{ 4, "Cover me",        "vsay_team coverme;\n",       qfalse, 0 },
	{ 0, "Defend",          NULL,                         qfalse, 0 }
};

static radioMenuItem_t s_radioMenu10[] = {
	{ 1, "Follow me", "vsay_team followme;\n",     qfalse, 0 },
	{ 2, "Stay here", "vsay_team camp;\n",         qfalse, 0 },
	{ 3, "Take over", "vsay_team takeoverhere;\n", qfalse, 0 },
	{ 4, "Fallback",  "vsay_team fallback;\n",     qfalse, 0 },
	{ 5, "Stand by",  "vsay_team standby;\n",      qfalse, 0 },
	{ 0, "Position",  NULL,                        qfalse, 0 }
};

static radioMenuItem_t s_radioMenu11[] = {
	{ 1, "Get the flag",    "vsay_team getflag;\n",     qfalse, 0 },
	{ 2, "Return our flag", "vsay_team returnflag;\n",  qfalse, 0 },
	{ 3, "Cancel",          "vsay_team cancelorder;\n", qfalse, 0 },
	{ 0, "Misc",            NULL,                       qfalse, 0 }
};

static radioMenuItem_t s_radioMenu12[] = {
	{ 1, "Quick...",   NULL, qtrue,  13 },
	{ 2, "Offense...", NULL, qtrue,  14 },
	{ 3, "Defense...", NULL, qtrue,  15 },
	{ 4, "Misc...",    NULL, qtrue,  16 },
	{ 0, "Acknowledge", NULL, qfalse, 0 }
};

static radioMenuItem_t s_radioMenu13[] = {
	{ 1, "Affirmative", "vsay_team affirmative;\n", qfalse, 0 },
	{ 2, "Negative",    "vsay_team negative;\n",    qfalse, 0 },
	{ 3, "Ready",       "vsay_team ready;\n",       qfalse, 0 },
	{ 0, "Quick",       NULL,                       qfalse, 0 }
};

static radioMenuItem_t s_radioMenu14[] = {
	{ 1, "On offense",       "vsay_team onoffense;\n",    qfalse, 0 },
	{ 2, "Attacking now",    "vsay_team attackingnow;\n", qfalse, 0 },
	{ 3, "Going after flag", "vsay_team gettingflag;\n",  qfalse, 0 },
	{ 4, "Awaiting quad",    "vsay_team awaitingquad;\n", qfalse, 0 },
	{ 0, "Offense",          NULL,                        qfalse, 0 }
};

static radioMenuItem_t s_radioMenu15[] = {
	{ 1, "On defense",         "vsay_team ondefense;\n",       qfalse, 0 },
	{ 2, "Guarding flag",      "vsay_team guardingflag;\n",    qfalse, 0 },
	{ 3, "Guarding perimeter", "vsay_team guardingperimeter;\n", qfalse, 0 },
	{ 4, "Guarding middle",    "vsay_team guardingmiddle;\n",  qfalse, 0 },
	{ 0, "Defense",            NULL,                           qfalse, 0 }
};

static radioMenuItem_t s_radioMenu16[] = {
	{ 1, "Rearming",         "vsay_team rearming;\n",        qfalse, 0 },
	{ 2, "Out of position",  "vsay_team outofposition;\n",   qfalse, 0 },
	{ 3, "Holding position", "vsay_team holdingposition;\n", qfalse, 0 },
	{ 4, "Awaiting orders",  "vsay_team awaitingorders;\n",  qfalse, 0 },
	{ 0, "Misc",             NULL,                           qfalse, 0 }
};

static radioMenuItem_t s_radioMenu17[] = {
	{ 1, "Help...",        NULL,                        qtrue,  18 },
	{ 2, "Item...",        NULL,                        qtrue,  19 },
	{ 3, "...base status", "vsay_team needbasestatus;\n", qfalse, 0 },
	{ 0, "Request",        NULL,                        qfalse, 0 }
};

static radioMenuItem_t s_radioMenu18[] = {
	{ 1, "...on offense", "vsay_team needoffensehelp;\n", qfalse, 0 },
	{ 2, "...on defense", "vsay_team needdefhelp;\n",     qfalse, 0 },
	{ 3, "Need backup",   "vsay_team needbackup;\n",      qfalse, 0 },
	{ 0, "Help",          NULL,                           qfalse, 0 }
};

static radioMenuItem_t s_radioMenu19[] = {
	{ 1, "...ammo",    "vsay_team needammo;\n",    qfalse, 0 },
	{ 2, "...armor",   "vsay_team needarmor;\n",   qfalse, 0 },
	{ 3, "...weapons", "vsay_team needweapons;\n", qfalse, 0 },
	{ 0, "Item",       NULL,                       qfalse, 0 }
};

static radioMenuItem_t s_radioMenu20[] = {
	{ 1, "Quick...",    NULL, qtrue,  21 },
	{ 2, "Team...",     NULL, qtrue,  22 },
	{ 3, "Friendly...", NULL, qtrue,  23 },
	{ 4, "Angry...",    NULL, qtrue,  24 },
	{ 0, "General",     NULL, qfalse, 0 }
};

static radioMenuItem_t s_radioMenu21[] = {
	{ 1, "Yes",      "vsay yes;\n",     qfalse, 0 },
	{ 2, "No",       "vsay no;\n",      qfalse, 0 },
	{ 3, "Ouch",     "vsay ouch;\n",    qfalse, 0 },
	{ 4, "Oops",     "vsay oops;\n",    qfalse, 0 },
	{ 5, "Kickass!", "vsay kickass;\n", qfalse, 0 },
	{ 0, "Quick",    NULL,              qfalse, 0 }
};

static radioMenuItem_t s_radioMenu22[] = {
	{ 1, "Let's kick ass", "vsay_team letskickass;\n", qfalse, 0 },
	{ 2, "Good job",       "vsay_team goodjob;\n",     qfalse, 0 },
	{ 0, "Team",           NULL,                       qfalse, 0 }
};

static radioMenuItem_t s_radioMenu23[] = {
	{ 1, "Nice shot", "vsay niceshot;\n", qfalse, 0 },
	{ 2, "Good game", "vsay goodgame;\n", qfalse, 0 },
	{ 3, "Thanks",    "vsay thankyou;\n", qfalse, 0 },
	{ 4, "Sorry",     "vsay sorry;\n",    qfalse, 0 },
	{ 5, "Bye",       "vsay bye;\n",      qfalse, 0 },
	{ 0, "Friendly",  NULL,               qfalse, 0 }
};

static radioMenuItem_t s_radioMenu24[] = {
	{ 1, "Nooo!",         "vsay noooo;\n",       qfalse, 0 },
	{ 2, "Damn!",         "vsay damn;\n",        qfalse, 0 },
	{ 3, "Teams uneven!", "vsay teamsuneven;\n", qfalse, 0 },
	{ 0, "Quick",         NULL,                  qfalse, 0 }
};

static radioMenuItem_t s_radioMenu25[] = {
	{ 1, "YEAH!",      "vsay yeah", qfalse, 0 },
	{ 2, "Hahaha!",    "vsay haha", qfalse, 0 },
	{ 3, "Insult...",  NULL,        qtrue,  26 },
	{ 4, "Fragged...", NULL,        qtrue,  27 },
	{ 5, "Owned...",   NULL,        qtrue,  28 },
	{ 0, "Taunts",     NULL,        qfalse, 0 }
};

static radioMenuItem_t s_radioMenu26[] = {
	{ 1, "You suck!",      "vsay yousuck;\n",      qfalse, 0 },
	{ 2, "Rocket magnet!", "vsay rocketmagnet;\n", qfalse, 0 },
	{ 0, "Taunts",         NULL,                   qfalse, 0 }
};

static radioMenuItem_t s_radioMenu27[] = {
	{ 1, "Nice try",        "vsay nicetry;\n",      qfalse, 0 },
	{ 2, "Try that again!", "vsay trythatagain;\n", qfalse, 0 },
	{ 3, "And stay out!",   "vsay andstayout;\n",   qfalse, 0 },
	{ 0, "Fragged",         NULL,                   qfalse, 0 }
};

static radioMenuItem_t s_radioMenu28[] = {
	{ 1, "I KICK your ass!", "vsay ikickyourass;\n", qfalse, 0 },
	{ 2, "All your base...", "vsay allyourbase;\n",  qfalse, 0 },
	{ 3, "Thats our flag",   "vsay thatsourflag;\n", qfalse, 0 },
	{ 0, "Owned",            NULL,                   qfalse, 0 }
};

static radioMenuPage_t s_radioMenus[28] = {
	{ 6, s_radioMenu1 },
	{ 5, s_radioMenu2 },
	{ 4, s_radioMenu3 },
	{ 5, s_radioMenu4 },
	{ 4, s_radioMenu5 },
	{ 5, s_radioMenu6 },
	{ 4, s_radioMenu7 },	/* retail sets count=4 (uses item[4].label "...flag" as title) */
	{ 4, s_radioMenu8 },
	{ 4, s_radioMenu9 },
	{ 5, s_radioMenu10 },
	{ 3, s_radioMenu11 },
	{ 4, s_radioMenu12 },
	{ 3, s_radioMenu13 },
	{ 4, s_radioMenu14 },
	{ 4, s_radioMenu15 },
	{ 4, s_radioMenu16 },
	{ 3, s_radioMenu17 },
	{ 3, s_radioMenu18 },
	{ 3, s_radioMenu19 },
	{ 4, s_radioMenu20 },
	{ 5, s_radioMenu21 },
	{ 2, s_radioMenu22 },
	{ 5, s_radioMenu23 },
	{ 3, s_radioMenu24 },
	{ 5, s_radioMenu25 },
	{ 2, s_radioMenu26 },
	{ 3, s_radioMenu27 },
	{ 3, s_radioMenu28 }
};

/*
=================
CG_DrawRadioMenu
=================
*/
void CG_DrawRadioMenu( int page ) {
	int				i;
	radioMenuItem_t	*items;
	int				y;
	int				x;
	int				count;
	int				lineHeight;
	vec4_t			bgColor;
	int				w;
	int				h;

	if ( !page ) {
		return;
	}

	x = (int)( -320.0f * ( 1.0f / ( ( ( cg.time - cg.radioMenuTime ) * 100 ) / 200 ) ) );
	y = 200;
	w = 160;
	h = 120;

	items = s_radioMenus[page - 1].items;
	count = s_radioMenus[page - 1].count;

	bgColor[0] = colorCyan[0];
	bgColor[1] = colorCyan[1];
	bgColor[2] = colorCyan[2];
	bgColor[3] = 0.25f;

	CG_FillRect( (float)x, 200, 160, 120, bgColor );
	x += 3;
	y += 2;
	lineHeight = 12;

	CG_DrawString( x, y, items[count].label, 10, 14, colorWhite );
	y += 20;

	for ( i = 0; i < count; i++ ) {
		CG_DrawString( x, y,
			va( "%d. %s%s", items[i].num, items[i].isSubmenu ? "^3" : "^2", items[i].label ),
			6, 10, colorWhite );
		y += lineHeight;
	}

	CG_DrawString( x, 306, va( "^3SPACE BAR ^7to close" ), 6, 10, colorWhite );
	CG_DrawPic( (float)( x + 160 - 29 ), 197, 32, 32, cgs.media.motdShaders[1] );
	CG_DrawPic( (float)( x + 160 - 29 ), 291, 32, 32, cgs.media.motdShaders[3] );
}

/*
=================
CG_RadioMenuPoll
=================
*/
static void CG_RadioMenuPoll( void ) {
	static int		lastKey;
	int				menuIndex;
	radioMenuItem_t	*items;

	menuIndex = cg.radioMenuPage - 1;

	if ( trap_Key_IsDown( K_ESCAPE ) || trap_Key_IsDown( K_SPACE ) || trap_Key_IsDown( K_KP_INS ) ) {
		lastKey = 0;
		cg.radioMenuPage = 0;
		return;
	}

	if ( trap_Key_IsDown( '1' ) || trap_Key_IsDown( K_KP_END ) ) {
		if ( lastKey == 1 ) {
			return;
		}
		lastKey = 1;
	} else if ( trap_Key_IsDown( '2' ) || trap_Key_IsDown( K_KP_DOWNARROW ) ) {
		if ( lastKey == 2 ) {
			return;
		}
		lastKey = 2;
	} else if ( trap_Key_IsDown( '3' ) || trap_Key_IsDown( K_KP_PGDN ) ) {
		if ( lastKey == 3 ) {
			return;
		}
		lastKey = 3;
	} else if ( trap_Key_IsDown( '4' ) || trap_Key_IsDown( K_KP_LEFTARROW ) ) {
		if ( lastKey == 4 ) {
			return;
		}
		lastKey = 4;
	} else if ( trap_Key_IsDown( '5' ) || trap_Key_IsDown( K_KP_5 ) ) {
		if ( lastKey == 5 ) {
			return;
		}
		lastKey = 5;
	} else if ( trap_Key_IsDown( '6' ) || trap_Key_IsDown( K_KP_RIGHTARROW ) ) {
		if ( lastKey == 6 ) {
			return;
		}
		lastKey = 6;
	} else {
		lastKey = 0;
		return;
	}

	if ( lastKey && lastKey <= s_radioMenus[menuIndex].count ) {
		items = s_radioMenus[menuIndex].items;
		if ( items[lastKey - 1].isSubmenu ) {
			cg.radioMenuPage = items[lastKey - 1].nextPage;
			cg.radioMenuTime = cg.time;
		} else {
			trap_SendConsoleCommand( items[lastKey - 1].cmd );
			cg.radioMenuPage = 0;
		}
	}
}

/*
=================
CG_Draw2D
=================
*/
static void CG_Draw2D( void ) {
	static int teamCountTick = 0;

	if ( cg.showScores ) {
		cg.motdStartTime = 0;
	}

	// Colored underwater / slime / lava screen tint
	if ( cg_coloredliquids.integer ) {
		int contents = CG_PointContents( cg.refdef.vieworg, -1 );
		vec4_t tint;

		if ( contents & CONTENTS_WATER ) {
			tint[0] = colorCyan[0] * 0.75f;
			tint[1] = colorCyan[1] * 0.75f;
			tint[2] = colorCyan[2] * 0.75f;
			tint[3] = 0.15f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
		if ( contents & CONTENTS_SLIME ) {
			tint[0] = colorGreen[0] * 0.75f;
			tint[1] = colorGreen[1] * 0.75f;
			tint[2] = colorGreen[2] * 0.75f;
			tint[3] = 0.35f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
		if ( contents & CONTENTS_LAVA ) {
			tint[0] = colorOrange[0] * 0.75f;
			tint[1] = colorOrange[1] * 0.75f;
			tint[2] = colorOrange[2] * 0.75f;
			tint[3] = 0.35f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
	}

	// Match paused overlay
	if ( cg.paused ) {
		vec4_t		overlay;
		qhandle_t	ovShader;
		const char	*s;
		int			seconds, mins, tens, msec;

		overlay[0] = colorDkGrey[0] * 0.75f;
		overlay[1] = colorDkGrey[1] * 0.75f;
		overlay[2] = colorDkGrey[2] * 0.75f;
		overlay[3] = 0.35f;
		ovShader = trap_R_RegisterShaderNoMip( "loadingmenu/levelshotoverlay" );

		CG_DrawPic( 0, 0, 640, 480, ovShader );
		trap_R_SetColor( colorDkGrey );
		CG_FillRect( 0, 0, 640, 480, overlay );
		trap_R_SetColor( NULL );

		if ( cg.pauseResumeTime > cg.time ) {
			UI_DrawProportionalString( 320, 219, "MATCH RESUMING", UI_CENTER | UI_BIGFONT, colorWhite );
			s = va( "in %i", ( cg.pauseResumeTime - cg.time ) / 1000 + 1 );
			UI_DrawProportionalString( 320, 245, s, UI_CENTER | UI_BIGFONT, colorWhite );
		} else if ( cg.paused == 1 ) {
			UI_DrawProportionalString( 320, 219, "MATCH PAUSED", UI_CENTER | UI_BIGFONT, colorWhite );
			msec = cg.time - cg.pauseResumeTime;
			seconds = msec / 1000;
			mins = seconds / 60;
			seconds -= mins * 60;
			tens = seconds / 10;
			seconds -= tens * 10;
			s = va( "[%i:%i%i]", mins, tens, seconds );
			UI_DrawProportionalString( 320, 245, s, UI_CENTER | UI_BIGFONT, colorWhite );
		}
	}

	// if we are taking a levelshot for the menu, don't draw anything
	if ( cg.levelShot ) {
		return;
	}

	if ( cg_draw2D.integer == 0 ) {
		return;
	}

	if ( cg.snap->ps.pm_type == PM_INTERMISSION || cg.intermissionStarted == 3 ) {
		CG_DrawIntermission();
		return;
	}

	if ( cg.matchMode == 1 || cg.matchMode == 2 ) {
		cg.scoreFadeTime = cg.time;
		if ( cg.scoresRequestTime + 1000 < cg.time ) {
			cg.scoresRequestTime = cg.time;
			trap_SendClientCommand( "score" );
		}
		cg.showScores = qtrue;
		cg.scoreBoardShowing = CG_DrawScoreboard();
		CG_DrawVote();
	}

	if ( !cg.scoreBoardShowing ) {
		if ( cg.radioMenuPage > 0 ) {
			CG_RadioMenuPoll();
			CG_DrawRadioMenu( cg.radioMenuPage );
		}
	} else if ( cg.radioMenuPage ) {
		cg.radioMenuPage = 0;
	}

	if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR ) {
		if ( !cg.scoreBoardShowing ) {
			CG_DrawSpectator();
		}
		CG_DrawCrosshair();
		CG_DrawCrosshairNames();
	} else {
		// don't draw any status if dead or the scoreboard is being explicitly shown
		if ( !cg.showScores && cg.snap->ps.stats[STAT_HEALTH] > 0 ) {
			if ( cg_threewaveStatusBar.integer ) {
				CG_DrawThreewaveStatusBar();
			} else {
				CG_DrawStatusBar();
			}

			CG_DrawAmmoWarning();

			if ( !cg.motdStartTime ) {
				CG_DrawCrosshair();
			}
			CG_DrawCrosshairNames();
			CG_DrawWeaponSelect();
			CG_DrawHoldableItem();
			CG_DrawReward();
		}

		if ( cgs.gametype >= GT_TEAM ) {
			CG_DrawTeamInfo();
		}
	}

	if ( cg.portalChampionTime > cg.time ) {
		CG_DrawPortalChampion();
	}

	CG_DrawVote();
	CG_DrawTeamVote();

	if ( !cg_threewaveStatusBar.integer ) {
		CG_DrawLagometer();
	}

	CG_DrawUpperRight();

	if ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
		if ( teamCountTick == 20 ) {
			CG_CheckTeammateDeaths();
			teamCountTick = 0;
		} else {
			teamCountTick++;
		}
		CG_UpdateCTFSCountdown();
	} else {
		if ( teamCountTick == 20 ) {
			CG_CountTeamPlayers();
			teamCountTick = 0;
		} else {
			teamCountTick++;
		}
	}

	CG_DrawLowerRight();

	if ( !cg.showScores && cg.snap->ps.stats[STAT_HEALTH] > 0 ) {
		CG_DrawLowerLeft();
	}

	CG_DrawWarmup();
	if ( !cg.warmup ) {
		CG_DrawFollow();
	}

	// don't draw center string if scoreboard is up
	cg.scoreBoardShowing = CG_DrawScoreboard();
	if ( !cg.scoreBoardShowing ) {
		CG_DrawCenterString();
		if ( cg.motdStartTime ) {
			if ( cg.renderingThirdPerson ) {
				cg.motdStartTime = 0;
			}
			CG_DrawMotd();
		}
	}
}


static void CG_DrawTourneyScoreboard( void ) {
	CG_DrawOldTourneyScoreboard();
}

/*
=====================
CG_DrawActive

Perform all drawing needed to completely fill the screen
=====================
*/
void CG_DrawActive( stereoFrame_t stereoView ) {
	float		separation;
	vec3_t		baseOrg;
	centity_t	*cent;
	static int	sillyQuadStart = 0;
	static float sillyQuadAngle = 0;

	// optionally draw the info screen instead
	if ( !cg.snap ) {
		CG_DrawInformation();
		return;
	}

	// optionally draw the tournement scoreboard instead
	if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR &&
		( cg.snap->ps.pm_flags & PMF_SCOREBOARD ) ) {
		CG_DrawTourneyScoreboard();
		return;
	}

	switch ( stereoView ) {
	case STEREO_CENTER:
		separation = 0;
		break;
	case STEREO_LEFT:
		separation = -cg_stereoSeparation.value / 2;
		break;
	case STEREO_RIGHT:
		separation = cg_stereoSeparation.value / 2;
		break;
	default:
		separation = 0;
		CG_Error( "CG_DrawActive: Undefined stereoView" );
	}

	// clear around the rendered view if sized down
	CG_TileClear();

	// offset vieworg appropriately if we're doing stereo separation
	VectorCopy( cg.refdef.vieworg, baseOrg );
	if ( separation != 0 ) {
		VectorMA( cg.refdef.vieworg, -separation, cg.refdef.viewaxis[1], cg.refdef.vieworg );
	}

	cent = &cg_entities[cg.snap->ps.clientNum];
	if ( cent->currentState.powerups & ( 1 << PW_SILLYQUAD ) ) {
		int elapsed;

		if ( !sillyQuadStart ) {
			sillyQuadStart = cg.time / 1000;
		}
		elapsed = cg.time / 1000 - sillyQuadStart;
		sillyQuadAngle += 0.005f * ( (float)( 20 - elapsed ) / 10.0f );
		cg.refdef.viewaxis[1][2] += sin( sillyQuadAngle );
		cg.refdef.viewaxis[1][1] += cos( sillyQuadAngle );
	} else {
		sillyQuadStart = 0;
	}

	// draw 3D view
	trap_R_RenderScene( &cg.refdef );

	// restore original viewpoint if running stereo
	if ( separation != 0 ) {
		VectorCopy( baseOrg, cg.refdef.vieworg );
	}

	// draw status bar and other floating elements
	CG_Draw2D();
}
