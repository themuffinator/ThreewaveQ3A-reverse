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

	for ( i = 0; i < 64 && i < MAX_PORTALS; i++ ) {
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

			plural = ( p->votes == 1 ) ? '\0' : 's';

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
		if ( c ) {
			ent.shaderRGBA[0] = (byte)( 255.0f * c[0] );
			ent.shaderRGBA[1] = (byte)( 255.0f * c[1] );
			ent.shaderRGBA[2] = (byte)( 255.0f * c[2] );
			ent.shaderRGBA[3] = (byte)( 255.0f * c[3] );
		}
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
			if ( ps->stats[STAT_ARMOR_TYPE] == ARMOR_GREEN ) {
				icon = cgs.media.greenArmorIcon;
			} else if ( ps->stats[STAT_ARMOR_TYPE] == ARMOR_RED ) {
				icon = cgs.media.redArmorIcon;
			} else {
				icon = cgs.media.armorIcon;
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
				vec4_t bg;
				clientInfo_t *ci = NULL;
				int i, len;
				int bx, by, bw, bh;

				bg[0] = colorLtRed[0];
				bg[1] = colorLtRed[1];
				bg[2] = colorLtRed[2];
				bg[3] = 0.33f;

				if ( cgs.redFlagCarrier >= 0 && cgs.redFlagCarrier < MAX_CLIENTS ) {
					ci = &cgs.clientinfo[cgs.redFlagCarrier];
				}
				if ( !ci || !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid && ( ci->powerups & ( 1 << PW_REDFLAG ) ) ) {
							cgs.redFlagCarrier = i;
							break;
						}
					}
					if ( cgs.redFlagCarrier >= 0 && cgs.redFlagCarrier < MAX_CLIENTS ) {
						ci = &cgs.clientinfo[cgs.redFlagCarrier];
					}
				}
				if ( ci ) {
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
			}
			if ( cgs.redflag == 2 ) {
				const char *loc = CG_ConfigString( CS_LOCATIONS + cgs.redFlagLoc );
				int len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.redFlagLoc != 0 ) {
					vec4_t bg;
					int bx = 560 - 6 * len;
					int by = 418;
					int bw = 6 * len + 10;
					int bh = 8;

					bg[0] = colorLtRed[0];
					bg[1] = colorLtRed[1];
					bg[2] = colorLtRed[2];
					bg[3] = 0.33f;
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
				vec4_t bg;
				clientInfo_t *ci = NULL;
				int i, len;
				int bx, by, bw, bh;

				bg[0] = colorLtBlue[0];
				bg[1] = colorLtBlue[1];
				bg[2] = colorLtBlue[2];
				bg[3] = 0.33f;

				if ( cgs.blueFlagCarrier >= 0 && cgs.blueFlagCarrier < MAX_CLIENTS ) {
					ci = &cgs.clientinfo[cgs.blueFlagCarrier];
				}
				if ( !ci || !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid && ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) ) {
							cgs.blueFlagCarrier = i;
							break;
						}
					}
					if ( cgs.blueFlagCarrier >= 0 && cgs.blueFlagCarrier < MAX_CLIENTS ) {
						ci = &cgs.clientinfo[cgs.blueFlagCarrier];
					}
				}
				if ( ci ) {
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
			}
			if ( cgs.blueflag == 2 ) {
				const char *loc = CG_ConfigString( CS_LOCATIONS + cgs.blueFlagLoc );
				int len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.blueFlagLoc != 0 ) {
					vec4_t bg;
					int bx = 560 - 6 * len;
					int by = 427;
					int bw = 6 * len + 50;
					int bh = 8;

					bg[0] = colorLtBlue[0];
					bg[1] = colorLtBlue[1];
					bg[2] = colorLtBlue[2];
					bg[3] = 0.33f;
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
				vec4_t bg;
				clientInfo_t *ci = NULL;
				int i, len;
				int bx = 0, by = 0, bw = 0, bh = 0;

				bg[0] = 1.0f;
				bg[1] = 1.0f;
				bg[2] = 1.0f;
				bg[3] = 0.33f;

				if ( cgs.neutralFlagCarrier >= 0 && cgs.neutralFlagCarrier < MAX_CLIENTS ) {
					ci = &cgs.clientinfo[cgs.neutralFlagCarrier];
				}
				if ( !ci || !strlen( ci->name ) ) {
					for ( i = 0; i < cgs.maxclients; i++ ) {
						ci = &cgs.clientinfo[i];
						if ( ci->infoValid && ( ci->powerups & ( 1 << PW_NEUTRALFLAG ) ) ) {
							cgs.neutralFlagCarrier = i;
							break;
						}
					}
					if ( cgs.neutralFlagCarrier >= 0 && cgs.neutralFlagCarrier < MAX_CLIENTS ) {
						ci = &cgs.clientinfo[cgs.neutralFlagCarrier];
					}
				}
				if ( ci ) {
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
			}
			if ( cgs.flagStatus == 4 ) {
				const char *loc = CG_ConfigString( CS_LOCATIONS + cgs.redFlagLoc );
				int len = CG_DrawStrlen( loc );
				if ( len > 0 && cgs.redFlagLoc != 0 ) {
					vec4_t bg;
					int bx = 560 - 6 * len;
					int by = 427;
					int bw = 6 * len + 30;
					int bh = 8;

					bg[0] = 1.0f;
					bg[1] = 1.0f;
					bg[2] = 1.0f;
					bg[3] = 0.33f;
					CG_FillRect( bx, by, bw, bh, bg );
					CG_DrawStringExt( bx + 1, by + 1, loc, colorYellow, qfalse, qfalse, 6, 6, 128 );
				}
			}
			if ( cgs.flagStatus != 0 ) {
				int iconIdx = ( cgs.flagStatus == 2 || cgs.flagStatus == 3 ) ? 1 : 2;
				trap_R_SetColor( colorWhite );
				CG_DrawPic( x - 4, y, w - 6, h - 3, cgs.media.flagIconShaders[iconIdx] );
				trap_R_SetColor( NULL );
			}
		}
		return;
	}

	// 3D or 2D classic icon mode when cg_oldFlagStatus == 0
	if ( cg_draw3dIcons.integer ) {
		vec3_t	angles, origin, mins, maxs;
		float	len;
		qhandle_t handle;

		VectorClear( angles );
		trap_R_ModelBounds( cgs.media.redFlagModel, mins, maxs );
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
================
CG_DrawThreewavePowerups

Draws Portal coin count or active powerups in the Threewave HUD bar
================
*/
static float CG_DrawThreewavePowerups( void ) {
	int				sorted[MAX_POWERUPS];
	int				sortedTime[MAX_POWERUPS];
	int				i, j, k;
	int				active;
	playerState_t	*ps;
	int				t;
	gitem_t			*item;
	int				x, y;
	int				color;
	float			size;
	float			scale;
	float			f;
	vec3_t			angles, origin;
	static float	colors[2][4] = {
		{ 0.2f, 1.0f, 0.2f, 1.0f },
		{ 1.0f, 0.2f, 0.2f, 1.0f }
	};

	y = 0;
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
		x = 125;
		y = 450;
		scale = 0.714286f;

		trap_R_SetColor( colorWhite );
		CG_DrawFieldSize( (int)( x + 35.0f * scale ), y + 2, 4, ps->stats[STAT_COINS],
			(int)( 21.3333f * scale ), (int)( 32.0f * scale ) );
		trap_R_SetColor( NULL );

		size = 35.0f * scale;
		if ( !cg_draw3dIcons.integer && cg_drawIcons.integer ) {
			CG_DrawPic( (float)x, (float)y, size, size, cg_items[coinItemNum].icon );
		} else {
			CG_Draw3DModel( (float)( x - 15 ), (float)( y - 25 ), size + 30.0f, size + 30.0f,
				cg_items[coinItemNum].models[0], 0, origin, angles, -1 );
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

	x = 125;
	for ( i = 0; i < active; i++ ) {
		int itemIdx;

		item = BG_FindItemForPowerup( sorted[i] );
		if ( i == 3 ) {
			x += 30;
			y = 478;
		}
		if ( !item ) {
			continue;
		}

		switch ( sorted[i] ) {
		case PW_QUAD:		itemIdx = 31; break;
		case PW_BATTLESUIT:	itemIdx = 32; break;
		case PW_HASTE:		itemIdx = 33; break;
		case PW_INVIS:		itemIdx = 34; break;
		case PW_REGEN:		itemIdx = 35; break;
		case PW_FLIGHT:		itemIdx = 36; break;
		default:			itemIdx = 31; break;
		}

		color = 1;
		if ( active > 1 ) {
			int cap = ( active > 3 ) ? 3 : active;
			y -= 35 / cap;
			scale = 35.0f / (float)( 35 * cap );
		} else {
			y = 450;
			scale = 0.714286f;
		}

		trap_R_SetColor( colors[color] );
		CG_DrawFieldSize( (int)( x + 35.0f * scale ), y, 2, sortedTime[i] / 1000,
			(int)( 21.3333f * scale ), (int)( 32.0f * scale ) );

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
			CG_Draw3DModel( (float)x, (float)y, size, size,
				cg_items[itemIdx].models[0], 0, origin, angles, -1 );
		}
		if ( ( !cg_draw3dIcons.integer || active > 1 ) && cg_drawIcons.integer ) {
			CG_DrawPic( (float)x, (float)y, size, size, cg_items[itemIdx].icon );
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
	playerState_t	*ps;
	int				value;
	vec3_t			angles;
	vec3_t			origin;
	const char		*s;
	int				threeDigits;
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
		vec4_t hintColor = { 1.0f, 1.0f, 1.0f, 0.65f };
		if ( ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) ||
			( cgs.matchMode && cgs.clientinfo[cg.clientNum].coachTeam ) ) &&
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
		int pteam = cgs.clientinfo[ps->clientNum].team;
		if ( ( pteam == TEAM_RED && ( cg.ctfsRound % 2 ) == 0 ) ||
			 ( pteam == TEAM_BLUE && ( cg.ctfsRound % 2 ) == 1 ) ) {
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
				if ( ps->stats[STAT_ARMOR_TYPE] == ARMOR_GREEN ) {
					icon = cgs.media.greenArmorIcon;
				} else if ( ps->stats[STAT_ARMOR_TYPE] == ARMOR_RED ) {
					icon = cgs.media.redArmorIcon;
				} else {
					icon = cgs.media.armorIcon;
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
		if ( cgs.pointlimit > 0 ) {
			int pl = ( cgs.pointlimit > 99 ) ? 99 : cgs.pointlimit;
			CG_DrawSmallString( 545, 462, va( "^3%2i", pl ), 1.0f );
		}

		// Blue score box
		s = va( "%2i", cgs.scores2 );
		if ( cgs.blueflag == 0 || cg_oldFlagStatus.integer ) {
			if ( ( cg.ctfsRound % 2 ) == 0 ) {
				CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_FREE );
			} else {
				CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_BLUE );
			}
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamSelectShader );
		}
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
			if ( ( cg.ctfsRound % 2 ) == 1 ) {
				CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_FREE );
			} else {
				CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_RED );
			}
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		}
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
	}

	// Non-CTFS limit display
	threeDigits = 0;
	if ( cgs.gametype > GT_TEAM && cgs.gametype != GT_PORTAL && cgs.gametype != GT_ARENA ) {
		if ( cgs.capturelimit > 0 ) {
			int cl = ( cgs.capturelimit > 99 ) ? 99 : cgs.capturelimit;
			CG_DrawSmallString( 545, 462, va( "^3%2i", cl ), 1.0f );
		}
	} else if ( cgs.gametype == GT_ARENA ) {
		if ( cgs.roundlimit > 0 ) {
			int rl = ( cgs.roundlimit > 99 ) ? 99 : cgs.roundlimit;
			CG_DrawSmallString( 545, 462, va( "^3%2i", rl ), 1.0f );
		}
	} else if ( cgs.fraglimit > 0 && cgs.gametype != GT_PORTAL ) {
		int fl = ( cgs.fraglimit > 999 ) ? 999 : cgs.fraglimit;
		CG_DrawSmallString( 537, 462, va( "^3%3i", fl ), 1.0f );
	}

	// Second / Blue score box
	if ( cgs.scores2 >= 100 ) {
		threeDigits = 1;
		s = va( "%3i", cgs.scores2 );
	} else {
		s = va( "%2i", cgs.scores2 );
	}

	if ( cgs.gametype == GT_1FCTF && cgs.flagStatus != 0 ) {
		if ( cgs.flagStatus == 2 ) {
			CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_FREE );
		}
		if ( cgs.flagStatus == 3 ) {
			CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_FREE );
		}
		if ( cgs.flagStatus == 4 ) {
			CG_DrawFlagStatus( 592, 417, 30, 25, TEAM_FREE );
		}
	}

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL ) {
		if ( ( cgs.blueflag == 0 || cg_oldFlagStatus.integer ) && cgs.gametype != GT_TEAM ) {
			CG_DrawFlagStatus( 611, 417, 30, 25, TEAM_BLUE );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
			CG_DrawPic( 599, 440, 40, 40, cgs.media.teamSelectShader );
		}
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
			} else {
				s = va( "%2i", cg.snap->ps.persistant[PERS_SCORE] );
			}
		}
		CG_DrawPic( 599, 440, 40, 40, cgs.media.secondPlaceShader );
	}
	if ( cgs.scores2 != SCORE_NOT_PRESENT ) {
		if ( threeDigits ) {
			CG_DrawSmallString( 606, 465, s, 1.0f );
		} else {
			CG_DrawBigString( 603, 462, s, 1.0f );
		}
	}

	// First / Red score box
	threeDigits = 0;
	if ( cgs.scores1 >= 100 ) {
		threeDigits = 1;
		s = va( "%3i", cgs.scores1 );
	} else {
		s = va( "%2i", cgs.scores1 );
	}

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_PORTAL ) {
		if ( ( cgs.redflag == 0 || cg_oldFlagStatus.integer ) && cgs.gametype != GT_TEAM ) {
			CG_DrawFlagStatus( 572, 417, 30, 25, TEAM_RED );
		}
		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_RED ) {
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		}
		trap_R_SetColor( colorLtRed );
		CG_DrawPic( 560, 440, 40, 40, cgs.media.teamRedFlagShader );
		trap_R_SetColor( NULL );
	} else {
		if ( cg.snap->ps.persistant[PERS_SCORE] == cgs.scores1 &&
			cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
			CG_DrawPic( 560, 440, 40, 40, cgs.media.teamSelectShader );
		}
		CG_DrawPic( 560, 440, 40, 40, cgs.media.firstPlaceShader );
	}
	if ( cgs.scores1 != SCORE_NOT_PRESENT ) {
		if ( threeDigits ) {
			CG_DrawSmallString( 567, 465, s, 1.0f );
		} else {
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
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
	}

	return y + BIGCHAR_HEIGHT + 4;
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
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
	}

	return y + BIGCHAR_HEIGHT + 4;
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

	if ( cgs.timelimit != 0 && cg.time > cgs.levelStartTime + cgs.timelimit * 60000 - 60000 ) {
		s = va( "%i:%i%i.%i", mins, tens, seconds, tenths );
	} else {
		s = va( "%i:%i%i", mins, tens, seconds );
	}

	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0F );
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0F );
	}

	return y + BIGCHAR_HEIGHT + 4;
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
	int		hour;

	trap_RealTime( &qt );
	hour = ( qt.tm_hour > 12 ) ? ( qt.tm_hour - 12 ) : qt.tm_hour;
	s = va( "%2d:%s%d%s", hour, ( qt.tm_min < 10 ) ? "0" : "", qt.tm_min,
		( qt.tm_hour >= 12 ) ? "pm" : "am" );

	if ( cg_threewaveStatusBar.integer ) {
		w = CG_DrawStrlen( s ) * SMALLCHAR_WIDTH;
		CG_DrawSmallString( 635 - w, y + 2, s, 1.0f );
	} else {
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		CG_DrawBigString( 635 - w, y + 2, s, 1.0f );
	}

	return y + BIGCHAR_HEIGHT + 4;
}

/*
=================
CG_DrawCTFSPrepBanner
=================
*/
static void CG_DrawCTFSPrepBanner( void ) {
	const char	*prefix;
	const char	*msg;
	const char	*half;
	int			secsLeft;
	int			team;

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

	secsLeft = ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1;

	if ( cgs.gametype == GT_CTFS ) {
		half = ( cg.ctfsRound % 2 ) ? "bottom" : "top";
		team = cgs.clientinfo[cg.snap->ps.clientNum].team;
		if ( ( cg.ctfsRound % 2 ) == 0 ) {
			if ( team == TEAM_RED ) {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3defense,\ndefend your flag",
					prefix, half, ( cg.ctfsRound / 2 ) + 1, secsLeft );
			} else {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3offense,\ncapture the enemy flag",
					prefix, half, ( cg.ctfsRound / 2 ) + 1, secsLeft );
			}
		} else {
			if ( team == TEAM_RED ) {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3offense,\ncapture the enemy flag",
					prefix, half, ( cg.ctfsRound / 2 ) + 1, secsLeft );
			} else {
				msg = va( "%sPrepare to fight ^3%s ^7of round ^1%i\n^7Starts in ^3%i\n\nYour team is ^3defense,\ndefend your flag",
					prefix, half, ( cg.ctfsRound / 2 ) + 1, secsLeft );
			}
		}
	} else {
		msg = va( "%sPrepare to fight round ^3%d ^7of ^3%d\n^7Starts in ^3%d",
			prefix, cg.ctfsRound + 1, ( cgs.roundlimit << 1 ) - 1, secsLeft );
	}

	CG_CenterPrint( msg, 144, 12 );
}

/*
=================
CG_UpdateCTFSCountdown
=================
*/
static void CG_UpdateCTFSCountdown( void ) {
	int sec;

	if ( cg.ctfsCountdownEnd > cg.time ) {
		if ( !cg.ctfsCountedPrep ) {
			cg.ctfsCountedPrep = 1;
			trap_S_StartLocalSound( cgs.media.countPrepareSound, CHAN_ANNOUNCER );
		}
		sec = ( cg.ctfsCountdownEnd - cg.time ) / 1000 + 1;
		if ( sec == 1 ) {
			if ( !cg.ctfsCounted1 ) {
				cg.ctfsCounted1 = 1;
				trap_S_StartLocalSound( cgs.media.count1Sound, CHAN_ANNOUNCER );
			}
		} else if ( sec == 2 ) {
			if ( !cg.ctfsCounted2 ) {
				cg.ctfsCounted2 = 1;
				trap_S_StartLocalSound( cgs.media.count2Sound, CHAN_ANNOUNCER );
			}
		} else if ( sec == 3 ) {
			if ( !cg.ctfsCounted3 ) {
				cg.ctfsCounted3 = 1;
				trap_S_StartLocalSound( cgs.media.count3Sound, CHAN_ANNOUNCER );
			}
		}
		CG_DrawCTFSPrepBanner();
		return;
	}

	if ( !cg.ctfsCountedFight && !cg.warmup ) {
		int team = cgs.clientinfo[cg.clientNum].team;

		cg.ctfsCountedFight = 1;
		if ( team != TEAM_SPECTATOR && cgs.gametype == GT_CTFS ) {
			if ( ( cg.ctfsRound % 2 ) == 0 ) {
				if ( team == TEAM_RED ) {
					CG_CenterPrint( "^3DEFEND!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsDefendSound, CHAN_ANNOUNCER );
				} else {
					CG_CenterPrint( "^3CAPTURE!", 144, 16 );
					trap_S_StartLocalSound( cgs.media.ctfsCaptureSound, CHAN_ANNOUNCER );
				}
			} else {
				if ( team == TEAM_RED ) {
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
	int redAlive;
	int blueAlive;
	int team;

	redAlive = cg.snap->ps.stats[STAT_RED_ALIVE];
	blueAlive = cg.snap->ps.stats[STAT_BLUE_ALIVE];
	team = cgs.clientinfo[cg.clientNum].team;

	if ( team == TEAM_RED && cg.redTeamCount > redAlive ) {
		if ( redAlive == 1 ) {
			trap_S_StartLocalSound( cgs.media.lastManAlertSound, CHAN_AUTO );
		} else {
			trap_S_StartLocalSound( cgs.media.teammateDiedSound, CHAN_AUTO );
		}
	}
	if ( team == TEAM_BLUE && cg.blueTeamCount > blueAlive ) {
		if ( blueAlive == 1 ) {
			trap_S_StartLocalSound( cgs.media.lastManAlertSound, CHAN_AUTO );
		} else {
			trap_S_StartLocalSound( cgs.media.teammateDiedSound, CHAN_AUTO );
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
	int		msec;
	int		mins, seconds, tens, tenths;
	int		overtime = 0;
	int		lastMinute = 0;
	int		w;
	char	*s;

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
		}
		msec = cgs.levelStartTime + cgs.timelimit * 60 * 1000 - cg.time;
	}

	if ( msec < 0 ) {
		msec = -msec;
		if ( msec < 2500 ) {
			msec = 0;
		} else {
			overtime = 1;
		}
	}

	if ( cgs.gametype != GT_CTFS ) {
		if ( cg.time > cgs.levelStartTime + cgs.timelimit * 60000 - 60000 && cgs.timelimit != 0 ) {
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
			if ( lastMinute ) {
				s = va( "^1%3i:%i%i.%i^7", mins, tens, seconds, tenths );
			} else {
				s = va( "^1%3i:%i%i^7", mins, tens, seconds );
			}
		} else {
			s = va( "^5%3i:%i%i.%i^7", mins, tens, seconds, tenths );
		}
	} else {
		if ( !overtime ) {
			if ( lastMinute ) {
				s = va( "^3%3i:%i%i.%i^7", mins, tens, seconds, tenths );
			} else {
				s = va( "^3%3i:%i%i^7", mins, tens, seconds );
			}
		} else {
			s = va( "^5%3i:%i%i.%i^7", mins, tens, seconds, tenths );
		}
	}

	w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;

	if ( !cg_threewaveStatusBar.integer ) {
		CG_DrawPic( 540, y - 142, 24, 24, cgs.media.clockShader );
		CG_DrawBigString( 630 - w, (int)( y - 135 ), s, 1.0f );
		return;
	}

	if ( mins > 999 ) {
		w = 4;
	} else if ( mins > 99 ) {
		w = 3;
	} else if ( mins > 9 ) {
		w = 2;
	} else {
		w = 1;
	}
	if ( lastMinute ) {
		w += 2;
	}

	CG_DrawPic( (float)( 580 - ( w << 4 ) ), 305, (float)( ( w << 1 ) + 105 ), 45, cgs.media.clockGearShader );
	if ( lastMinute ) {
		CG_DrawBigString( 511, 320, s, 1.0f );
	} else {
		CG_DrawBigString( 543, 320, s, 1.0f );
	}
}

/*
=================
CG_DrawTeamOverlay
=================
*/
static float CG_DrawTeamOverlay( float y, qboolean right, qboolean upper ) {
	int				x, w, h, xx;
	int				i, j, len;
	const char		*p;
	vec4_t			hcolor;
	int				pwidth, lwidth;
	int				plyrs;
	char			st[16];
	clientInfo_t	*ci;
	gitem_t			*item;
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
			const char	*armorColor;
			qboolean	drewPowerup;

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
				hcolor[0] = 1.0f;
				hcolor[1] = 1.0f;
				hcolor[2] = 0.0f;
				hcolor[3] = 1.0f;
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
				hcolor[0] = hcolor[1] = hcolor[2] = 1.0f;
				CG_DrawStringExt( xx, y,
					p, hcolor, qfalse, qfalse, TINYCHAR_WIDTH, TINYCHAR_HEIGHT,
					TEAM_OVERLAY_MAXLOCATION_WIDTH );
			}

			CG_GetColorForHealth( ci->health, ci->armor, hcolor );

			if ( ci->armor == 0 ) {
				armorColor = "^7";
			} else if ( ci->armorType == ARMOR_GREEN ) {
				armorColor = "^2";
			} else if ( ci->armorType == ARMOR_YELLOW ) {
				armorColor = "^3";
			} else if ( ci->armorType == ARMOR_RED ) {
				armorColor = "^1";
			} else {
				armorColor = "^7";
			}

			Com_sprintf( st, sizeof( st ), "%3i %s%3i^7", ci->health, armorColor, ci->armor );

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
					} else if ( j >= PW_STRENGTH && j <= PW_GRAPPLE_RUNE ) {
						px = xx + 16;
					} else {
						if ( drewPowerup ) {
							continue;
						}
						drewPowerup = qtrue;
						px = xx + 8;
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

	if ( cg_threewaveStatusBar.integer && cg_lagometer.integer ) {
		CG_DrawLagometer();
		if ( cg_drawTeamOverlay.integer != 1 ) {
			y += 50;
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
			if ( sortedTime[i] / 1000 < 999 ) {
				CG_DrawField( x, y, 2, sortedTime[i] / 1000 );
			}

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

	if ( !cg_threewaveStatusBar.integer ) {
		y = CG_DrawScores( y );
	}

	CG_DrawMatchCountdown( y );

	if ( !cg_threewaveStatusBar.integer && cgs.gametype == GT_CTFS ) {
		CG_DrawCTFSOffenseDefenseIcons( y );
	}

	if ( !cg_threewaveStatusBar.integer ) {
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

	if ( cg_crosshaircolor.integer && cg_crosshaircolor.integer >= 0 && cg_crosshaircolor.integer <= 7 ) {
		vec4_t chColor;
		memcpy( chColor, g_color_table[cg_crosshaircolor.integer], sizeof( chColor ) );
		trap_R_SetColor( chColor );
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

	for ( i = 0; i < 64 && i < MAX_PORTALS; i++ ) {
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
		lastPortal = portal;
		lastTime = cg.time;
		return;
	}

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

	if ( episode <= 0 ) {
		const char *title = ( !strcmp( portal->longName, "none" ) ) ? "" : portal->longName;
		CG_CenterPrint( va( "%s [%s]\n%s\n\n%s%s%s so far\n",
			title, portal->mapName, authorStr, "^3", voteStr, "^7" ), 38, 11 );
	} else {
		CG_CenterPrint( va( "%s [%s]\n%s\n\n%s%s\nfor Episode %d%s so far\n",
			portal->longName, portal->mapName, authorStr, "^3", voteStr, episode, "^7" ), 48, 11 );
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
	static int			cachedPortalTime = 0;

	VectorCopy( cg.refdef.vieworg, start );
	VectorMA( start, 131072, cg.refdef.viewaxis[0], end );

	CG_Trace( &trace, start, vec3_origin, vec3_origin, end,
		cg.snap->ps.clientNum, CONTENTS_SOLID | CONTENTS_BODY );

	if ( cgs.gametype == GT_PORTAL ) {
		int entNum;
		VectorMA( start, 500, cg.refdef.viewaxis[0], end );
		entNum = CG_TracePortalTrigger( start, end );
		if ( entNum > 0 ) {
			portal = CG_FindPortal( entNum );
		}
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
				if ( cgs.clientinfo[cg.crosshairClientNum].armorType == ARMOR_YELLOW ) {
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.armorIcon );
				} else if ( cgs.clientinfo[cg.crosshairClientNum].armorType == ARMOR_RED ) {
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.redArmorIcon );
				} else {
					CG_DrawPic( 320 - w / 2 + ( colOffset << 3 ), 190, 16, 16, cgs.media.greenArmorIcon );
				}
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
		vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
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
	s = va( "^7[^2YES:%2i ^7][ ^1NO:%2i ^7]", cgs.voteYes, cgs.voteNo );
	CG_DrawSmallString( 0, 76, s, 1.0F );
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
CG_DrawIntermission
=================
*/
static void CG_DrawIntermission( void ) {
	if ( cgs.gametype == GT_SINGLE_PLAYER ) {
		CG_DrawCenterString();
		return;
	}
	cg.scoreFadeTime = cg.time;
	if ( cg.intermissionStarted == 1 ) {
		cg.scoreBoardShowing = CG_DrawScoreboard();
	}
	if ( cg.intermissionStarted == 2 ) {
		cg.scoreBoardShowing = CG_DrawHighscores();
	}
	if ( cg.intermissionStarted == 3 ) {
		cg.scoreBoardShowing = CG_DrawScoreboard();
	}
}

/*
=================
CG_DrawFollow
=================
*/
static qboolean CG_DrawFollow( void ) {
	float		x;
	const char	*name;
	char		*s;

	if ( !( cg.snap->ps.pm_flags & PMF_FOLLOW ) ) {
		return qfalse;
	}

	name = cgs.clientinfo[ cg.snap->ps.clientNum ].name;
	s = va( "following %s", name );
	x = (float)( 320 - ( CG_DrawStrlen( s ) * BIGCHAR_WIDTH ) / 2 );
	CG_DrawBigString( (int)x, 20, s, 1.0F );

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
	clientInfo_t	*ci1, *ci2;
	int				cw;
	const char		*s;
	const char		*sub = NULL;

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
		if ( sec == -2 && sub ) {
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
			if ( cgs.lithium ) {
				s = va( "%s^7 vs %s^7 (Lit.)", ci1->name, ci2->name );
			} else {
				s = va( "%s vs %s", ci1->name, ci2->name );
			}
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
			s = cgs.lithium ? "Lithium FFA" : "Free For All";
		} else if ( cgs.gametype == GT_TEAM ) {
			s = cgs.lithium ? "Lithium TDM" : "Team Deathmatch";
		} else if ( cgs.gametype == GT_CTF ) {
			s = "Capture the Flag";
		} else if ( cgs.gametype == GT_1FCTF ) {
			s = cgs.lithium ? "Lithium One Flag CTF" : "One Flag CTF";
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
	if ( cgs.gametype != GT_CTFS && cgs.gametype != GT_ARENA ) {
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
	switch ( cg.warmupCount ) {
	case 0:
		cw = 28;
		break;
	case 1:
		cw = 24;
		break;
	case 2:
		cw = 20;
		break;
	default:
		cw = 16;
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
	qboolean	isSubmenu;
	int			nextPage;
	const char	*cmd;
} radioMenuItem_t;

typedef struct {
	int				count;
	const char		*title;
	radioMenuItem_t	items[6];
} radioMenuPage_t;

static radioMenuPage_t s_radioMenus[28] = {
	/* 1: Radio */
	{ 6, "Radio", {
		{ 1, "State...",       qtrue,  2,  "" },
		{ 2, "Command...",     qtrue,  8,  "" },
		{ 3, "Acknowledge...", qtrue,  12, "" },
		{ 4, "Request...",     qtrue,  17, "" },
		{ 5, "General...",     qtrue,  20, "" },
		{ 6, "Taunts...",      qtrue,  25, "" }
	} },
	/* 2: State */
	{ 5, "State", {
		{ 1, "Incoming...",       qtrue,  3, "" },
		{ 2, "Base/Area...",      qtrue,  4, "" },
		{ 3, "Flag carrier...",   qtrue,  5, "" },
		{ 4, "Item available...", qtrue,  6, "" },
		{ 5, "Drop...",           qtrue,  7, "" },
		{ 0, "",                  qfalse, 0, "" }
	} },
	/* 3: Incoming */
	{ 4, "Incoming", {
		{ 1, "Incoming", qfalse, 0, "vsay_team incoming;\n" },
		{ 2, "...high",  qfalse, 0, "vsay_team incominghigh;\n" },
		{ 3, "...low",   qfalse, 0, "vsay_team incominglow;\n" },
		{ 4, "...quad",  qfalse, 0, "vsay_team incomingquad;\n" },
		{ 0, "",         qfalse, 0, "" },
		{ 0, "",         qfalse, 0, "" }
	} },
	/* 4: Base/Area */
	{ 5, "Base/Area", {
		{ 1, "Base secure",       qfalse, 0, "vsay_team basesecure;\n" },
		{ 2, "Base overrun",      qfalse, 0, "vsay_team baseoverrun;\n" },
		{ 3, "Area secure",       qfalse, 0, "vsay_team areasecure;\n" },
		{ 4, "Area overrun",      qfalse, 0, "vsay_team areaoverrun;\n" },
		{ 5, "Enemy base secure", qfalse, 0, "vsay_team enemybaseclear;\n" },
		{ 0, "",                  qfalse, 0, "" }
	} },
	/* 5: Flag carrier */
	{ 4, "Flag carrier", {
		{ 1, "...is here",      qfalse, 0, "vsay_team flagcarrierhere;\n" },
		{ 2, "...leaving high", qfalse, 0, "vsay_team flagcarrierhigh;\n" },
		{ 3, "...leaving low",  qfalse, 0, "vsay_team flagcarrierlow;\n" },
		{ 4, "I have the flag", qfalse, 0, "vsay_team ihaveflag;\n" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" }
	} },
	/* 6: Item available */
	{ 5, "Item available", {
		{ 1, "...tech",         qfalse, 0, "vsay_team techavailable;\n" },
		{ 2, "...armor",        qfalse, 0, "vsay_team armoravailable;\n" },
		{ 3, "...mega",         qfalse, 0, "vsay_team megaavailable;\n" },
		{ 4, "...item",         qfalse, 0, "vsay_team itemavailable;\n" },
		{ 5, "I have the quad", qfalse, 0, "vsay_team gotquad;\n" },
		{ 0, "",                qfalse, 0, "" }
	} },
	/* 7: Drop (retail sets count=4, using item[4].label "...flag" as title) */
	{ 4, "...flag", {
		{ 1, "...rune",   qfalse, 0, "vsay_team droprune;\n" },
		{ 2, "...armor",  qfalse, 0, "vsay_team droparmor;\n" },
		{ 3, "...ammo",   qfalse, 0, "vsay_team dropammo;\n" },
		{ 4, "...weapon", qfalse, 0, "vsay_team dropweapon;\n" },
		{ 5, "...flag",   qfalse, 0, "vsay_team dropflag;\n" },
		{ 0, "",          qfalse, 0, "" }
	} },
	/* 8: Command */
	{ 4, "Command", {
		{ 1, "Attack",      qfalse, 0,  "vsay_team attacknow;\n" },
		{ 2, "Defend...",   qtrue,  9,  "" },
		{ 3, "Position...", qtrue,  10, "" },
		{ 4, "Misc...",     qtrue,  11, "" },
		{ 0, "",            qfalse, 0,  "" },
		{ 0, "",            qfalse, 0,  "" }
	} },
	/* 9: Defend */
	{ 4, "Defend", {
		{ 1, "...base",         qfalse, 0, "vsay_team defendbase;\n" },
		{ 2, "...flag",         qfalse, 0, "vsay_team defendflag;\n" },
		{ 3, "...flag carrier", qfalse, 0, "vsay_team defendcarrier;\n" },
		{ 4, "Cover me",        qfalse, 0, "vsay_team coverme;\n" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" }
	} },
	/* 10: Position */
	{ 5, "Position", {
		{ 1, "Follow me", qfalse, 0, "vsay_team followme;\n" },
		{ 2, "Stay here", qfalse, 0, "vsay_team camp;\n" },
		{ 3, "Take over", qfalse, 0, "vsay_team takeoverhere;\n" },
		{ 4, "Fallback",  qfalse, 0, "vsay_team fallback;\n" },
		{ 5, "Stand by",  qfalse, 0, "vsay_team standby;\n" },
		{ 0, "",          qfalse, 0, "" }
	} },
	/* 11: Misc */
	{ 3, "Misc", {
		{ 1, "Get the flag",    qfalse, 0, "vsay_team getflag;\n" },
		{ 2, "Return our flag", qfalse, 0, "vsay_team returnflag;\n" },
		{ 3, "Cancel",          qfalse, 0, "vsay_team cancelorder;\n" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" }
	} },
	/* 12: Acknowledge */
	{ 4, "Acknowledge", {
		{ 1, "Quick...",   qtrue,  13, "" },
		{ 2, "Offense...", qtrue,  14, "" },
		{ 3, "Defense...", qtrue,  15, "" },
		{ 4, "Misc...",    qtrue,  16, "" },
		{ 0, "",           qfalse, 0,  "" },
		{ 0, "",           qfalse, 0,  "" }
	} },
	/* 13: Quick */
	{ 3, "Quick", {
		{ 1, "Affirmative", qfalse, 0, "vsay_team affirmative;\n" },
		{ 2, "Negative",    qfalse, 0, "vsay_team negative;\n" },
		{ 3, "Ready",       qfalse, 0, "vsay_team ready;\n" },
		{ 0, "",            qfalse, 0, "" },
		{ 0, "",            qfalse, 0, "" },
		{ 0, "",            qfalse, 0, "" }
	} },
	/* 14: Offense */
	{ 4, "Offense", {
		{ 1, "On offense",       qfalse, 0, "vsay_team onoffense;\n" },
		{ 2, "Attacking now",    qfalse, 0, "vsay_team attackingnow;\n" },
		{ 3, "Going after flag", qfalse, 0, "vsay_team gettingflag;\n" },
		{ 4, "Awaiting quad",    qfalse, 0, "vsay_team awaitingquad;\n" },
		{ 0, "",                 qfalse, 0, "" },
		{ 0, "",                 qfalse, 0, "" }
	} },
	/* 15: Defense */
	{ 4, "Defense", {
		{ 1, "On defense",         qfalse, 0, "vsay_team ondefense;\n" },
		{ 2, "Guarding flag",      qfalse, 0, "vsay_team guardingflag;\n" },
		{ 3, "Guarding perimeter", qfalse, 0, "vsay_team guardingperimeter;\n" },
		{ 4, "Guarding middle",    qfalse, 0, "vsay_team guardingmiddle;\n" },
		{ 0, "",                   qfalse, 0, "" },
		{ 0, "",                   qfalse, 0, "" }
	} },
	/* 16: Misc */
	{ 4, "Misc", {
		{ 1, "Rearming",         qfalse, 0, "vsay_team rearming;\n" },
		{ 2, "Out of position",  qfalse, 0, "vsay_team outofposition;\n" },
		{ 3, "Holding position", qfalse, 0, "vsay_team holdingposition;\n" },
		{ 4, "Awaiting orders",  qfalse, 0, "vsay_team awaitingorders;\n" },
		{ 0, "",                 qfalse, 0, "" },
		{ 0, "",                 qfalse, 0, "" }
	} },
	/* 17: Request */
	{ 3, "Request", {
		{ 1, "Help...",        qtrue,  18, "" },
		{ 2, "Item...",        qtrue,  19, "" },
		{ 3, "...base status", qfalse, 0,  "vsay_team needbasestatus;\n" },
		{ 0, "",               qfalse, 0,  "" },
		{ 0, "",               qfalse, 0,  "" },
		{ 0, "",               qfalse, 0,  "" }
	} },
	/* 18: Help */
	{ 3, "Help", {
		{ 1, "...on offense", qfalse, 0, "vsay_team needoffensehelp;\n" },
		{ 2, "...on defense", qfalse, 0, "vsay_team needdefhelp;\n" },
		{ 3, "Need backup",   qfalse, 0, "vsay_team needbackup;\n" },
		{ 0, "",              qfalse, 0, "" },
		{ 0, "",              qfalse, 0, "" },
		{ 0, "",              qfalse, 0, "" }
	} },
	/* 19: Item */
	{ 3, "Item", {
		{ 1, "...ammo",    qfalse, 0, "vsay_team needammo;\n" },
		{ 2, "...armor",   qfalse, 0, "vsay_team needarmor;\n" },
		{ 3, "...weapons", qfalse, 0, "vsay_team needweapons;\n" },
		{ 0, "",           qfalse, 0, "" },
		{ 0, "",           qfalse, 0, "" },
		{ 0, "",           qfalse, 0, "" }
	} },
	/* 20: General */
	{ 4, "General", {
		{ 1, "Quick...",    qtrue,  21, "" },
		{ 2, "Team...",     qtrue,  22, "" },
		{ 3, "Friendly...", qtrue,  23, "" },
		{ 4, "Angry...",    qtrue,  24, "" },
		{ 0, "",            qfalse, 0,  "" },
		{ 0, "",            qfalse, 0,  "" }
	} },
	/* 21: Quick */
	{ 5, "Quick", {
		{ 1, "Yes",      qfalse, 0, "vsay yes;\n" },
		{ 2, "No",       qfalse, 0, "vsay no;\n" },
		{ 3, "Ouch",     qfalse, 0, "vsay ouch;\n" },
		{ 4, "Oops",     qfalse, 0, "vsay oops;\n" },
		{ 5, "Kickass!", qfalse, 0, "vsay kickass;\n" },
		{ 0, "",         qfalse, 0, "" }
	} },
	/* 22: Team */
	{ 2, "Team", {
		{ 1, "Let's kick ass", qfalse, 0, "vsay_team letskickass;\n" },
		{ 2, "Good job",       qfalse, 0, "vsay_team goodjob;\n" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" }
	} },
	/* 23: Friendly */
	{ 5, "Friendly", {
		{ 1, "Nice shot", qfalse, 0, "vsay niceshot;\n" },
		{ 2, "Good game", qfalse, 0, "vsay goodgame;\n" },
		{ 3, "Thanks",    qfalse, 0, "vsay thankyou;\n" },
		{ 4, "Sorry",     qfalse, 0, "vsay sorry;\n" },
		{ 5, "Bye",       qfalse, 0, "vsay bye;\n" },
		{ 0, "",          qfalse, 0, "" }
	} },
	/* 24: Angry */
	{ 3, "Quick", {
		{ 1, "Nooo!",        qfalse, 0, "vsay noooo;\n" },
		{ 2, "Damn!",        qfalse, 0, "vsay damn;\n" },
		{ 3, "Teams uneven!", qfalse, 0, "vsay teamsuneven;\n" },
		{ 0, "",             qfalse, 0, "" },
		{ 0, "",             qfalse, 0, "" },
		{ 0, "",             qfalse, 0, "" }
	} },
	/* 25: Taunts */
	{ 5, "Taunts", {
		{ 1, "YEAH!",      qfalse, 0,  "vsay yeah" },
		{ 2, "Hahaha!",    qfalse, 0,  "vsay haha" },
		{ 3, "Insult...",  qtrue,  26, "" },
		{ 4, "Fragged...", qtrue,  27, "" },
		{ 5, "Owned...",   qtrue,  28, "" },
		{ 0, "",           qfalse, 0,  "" }
	} },
	/* 26: Insult */
	{ 2, "Taunts", {
		{ 1, "You suck!",      qfalse, 0, "vsay yousuck;\n" },
		{ 2, "Rocket magnet!", qfalse, 0, "vsay rocketmagnet;\n" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" },
		{ 0, "",               qfalse, 0, "" }
	} },
	/* 27: Fragged */
	{ 3, "Fragged", {
		{ 1, "Nice try",        qfalse, 0, "vsay nicetry;\n" },
		{ 2, "Try that again!", qfalse, 0, "vsay trythatagain;\n" },
		{ 3, "And stay out!",   qfalse, 0, "vsay andstayout;\n" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" },
		{ 0, "",                qfalse, 0, "" }
	} },
	/* 28: Owned */
	{ 3, "Owned", {
		{ 1, "I KICK your ass!", qfalse, 0, "vsay ikickyourass;\n" },
		{ 2, "All your base...", qfalse, 0, "vsay allyourbase;\n" },
		{ 3, "Thats our flag",   qfalse, 0, "vsay thatsourflag;\n" },
		{ 0, "",                 qfalse, 0, "" },
		{ 0, "",                 qfalse, 0, "" },
		{ 0, "",                 qfalse, 0, "" }
	} }
};

/*
=================
CG_RadioMenuToggle
=================
*/
void CG_RadioMenuToggle( void ) {
	if ( cg.radioMenuPage > 0 ) {
		cg.radioMenuPage = 0;
		cg.radioMenuKey = 0;
	} else {
		cg.radioMenuPage = 1;
		cg.radioMenuTime = cg.time;
		cg.radioMenuKey = 0;
	}
}

/*
=================
CG_DrawRadioMenu
=================
*/
void CG_DrawRadioMenu( int page ) {
	radioMenuPage_t	*menu;
	vec4_t			bgColor;
	int				x, y, w, h;
	int				i;
	int				elapsed;

	if ( page < 1 || page > 28 ) {
		return;
	}

	menu = &s_radioMenus[page - 1];
	elapsed = cg.time - cg.radioMenuTime;
	if ( elapsed < 0 ) {
		elapsed = 0;
	}

	x = (int)( -320.0f / ( 1.0f + (float)( ( elapsed * 100 ) / 200 ) ) );
	y = 200;
	w = 160;
	h = 120;

	bgColor[0] = 0.0f;
	bgColor[1] = 1.0f;
	bgColor[2] = 1.0f;
	bgColor[3] = 0.25f;

	CG_FillRect( (float)x, (float)y, (float)w, (float)h, bgColor );
	CG_DrawString( x + 3, y + 2, menu->title, 10, 14, colorWhite );

	for ( i = 0; i < menu->count; i++ ) {
		CG_DrawString( x + 3, y + 22 + i * 12,
			va( "%d. %s%s", menu->items[i].num, menu->items[i].isSubmenu ? "^3" : "^2", menu->items[i].label ),
			6, 10, colorWhite );
	}

	CG_DrawString( x + 3, 306, "^3SPACE BAR ^7to close", 6, 10, colorWhite );
	CG_DrawPic( (float)( x + 3 + w - 29 ), 197, 32, 32, cgs.media.motdShaders[1] );
	CG_DrawPic( (float)( x + 3 + w - 29 ), 291, 32, 32, cgs.media.motdShaders[3] );
}

/*
=================
CG_RadioMenuPoll
=================
*/
static void CG_RadioMenuPoll( void ) {
	static const int kpKeys[6] = {
		K_KP_END, K_KP_DOWNARROW, K_KP_PGDN,
		K_KP_LEFTARROW, K_KP_5, K_KP_RIGHTARROW
	};
	radioMenuPage_t	*menu;
	int				i;
	int				pressed = 0;

	if ( cg.radioMenuPage < 1 || cg.radioMenuPage > 28 ) {
		return;
	}

	if ( trap_Key_IsDown( K_ESCAPE ) || trap_Key_IsDown( K_SPACE ) || trap_Key_IsDown( K_KP_INS ) ) {
		cg.radioMenuKey = 0;
		cg.radioMenuPage = 0;
		return;
	}

	for ( i = 0; i < 6; i++ ) {
		if ( trap_Key_IsDown( '1' + i ) || trap_Key_IsDown( kpKeys[i] ) ) {
			pressed = i + 1;
			break;
		}
	}

	if ( !pressed ) {
		cg.radioMenuKey = 0;
		return;
	}

	if ( pressed == cg.radioMenuKey ) {
		return;
	}
	cg.radioMenuKey = pressed;

	menu = &s_radioMenus[cg.radioMenuPage - 1];
	if ( pressed <= menu->count ) {
		radioMenuItem_t *item = &menu->items[pressed - 1];
		if ( item->isSubmenu ) {
			cg.radioMenuPage = item->nextPage;
			cg.radioMenuTime = cg.time;
		} else {
			trap_SendConsoleCommand( item->cmd );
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
			tint[0] = 0.0f;
			tint[1] = 0.75f;
			tint[2] = 0.75f;
			tint[3] = 0.15f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
		if ( contents & CONTENTS_SLIME ) {
			tint[0] = 0.0f;
			tint[1] = 0.75f;
			tint[2] = 0.0f;
			tint[3] = 0.35f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
		if ( contents & CONTENTS_LAVA ) {
			tint[0] = 0.75f;
			tint[1] = 0.30f;
			tint[2] = 0.0f;
			tint[3] = 0.35f;
			CG_FillRect( 0, 0, 640, 480, tint );
		}
	}

	// Match paused overlay
	if ( cg.paused ) {
		vec4_t overlay = { 0.1875f, 0.1875f, 0.1875f, 0.35f };
		vec4_t grey = { 0.25f, 0.25f, 0.25f, 1.0f };
		qhandle_t ovShader = trap_R_RegisterShaderNoMip( "loadingmenu/levelshotoverlay" );

		CG_DrawPic( 0, 0, 640, 480, ovShader );
		trap_R_SetColor( grey );
		CG_FillRect( 0, 0, 640, 480, overlay );
		trap_R_SetColor( NULL );

		if ( cg.pauseResumeTime > cg.time ) {
			UI_DrawProportionalString( 320, 219, "MATCH RESUMING", UI_CENTER | UI_BIGFONT, colorWhite );
			UI_DrawProportionalString( 320, 245, va( "in %i", ( cg.pauseResumeTime - cg.time ) / 1000 + 1 ),
				UI_CENTER | UI_BIGFONT, colorWhite );
		} else if ( cg.paused == 1 ) {
			int msec, seconds, mins, tens;
			UI_DrawProportionalString( 320, 219, "MATCH PAUSED", UI_CENTER | UI_BIGFONT, colorWhite );
			msec = cg.time - cg.pauseResumeTime;
			if ( msec < 0 ) {
				msec = 0;
			}
			seconds = msec / 1000;
			mins = seconds / 60;
			seconds -= mins * 60;
			tens = seconds / 10;
			seconds -= tens * 10;
			UI_DrawProportionalString( 320, 245, va( "[%i:%i%i]", mins, tens, seconds ),
				UI_CENTER | UI_BIGFONT, colorWhite );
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

	if ( cgs.matchMode == 1 || cgs.matchMode == 2 ) {
		cg.scoreFadeTime = cg.time;
		if ( cg.scoresRequestTime + 1000 < cg.time ) {
			cg.scoresRequestTime = cg.time;
			trap_SendClientCommand( "score" );
		}
		cg.showScores = qtrue;
		cg.scoreBoardShowing = CG_DrawScoreboard();
		CG_DrawVote();
	}

	if ( !cg.scoreBoardShowing && cg.radioMenuPage > 0 ) {
		CG_RadioMenuPoll();
		CG_DrawRadioMenu( cg.radioMenuPage );
	} else if ( cg.radioMenuPage != 0 ) {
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
