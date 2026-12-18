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
// cg_info.c -- display information while data is being loading

#include "cg_local.h"

#define MAX_LOADING_PLAYER_ICONS	16
#define MAX_LOADING_ITEM_ICONS		26

static int			loadingPlayerIconCount;
static int			loadingItemIconCount;
static qhandle_t	loadingPlayerIcons[MAX_LOADING_PLAYER_ICONS];
static qhandle_t	loadingItemIcons[MAX_LOADING_ITEM_ICONS];


/*
===================
CG_DrawLoadingIcons
===================
*/
static void CG_DrawLoadingIcons( void ) {
	int		n;
	int		x, y;

	for( n = 0; n < loadingPlayerIconCount; n++ ) {
		x = 16 + n * 78;
		y = 324-40;
		CG_DrawPic( x, y, 64, 64, loadingPlayerIcons[n] );
	}

	for( n = 0; n < loadingItemIconCount; n++ ) {
		y = 400-40;
		if( n >= 13 ) {
			y += 40;
		}
		x = 16 + n % 13 * 48;
		CG_DrawPic( x, y, 32, 32, loadingItemIcons[n] );
	}
}


/*
======================
CG_LoadingString

======================
*/
void CG_LoadingString( const char *s ) {
	Q_strncpyz( cg.infoScreenText, s, sizeof( cg.infoScreenText ) );

	trap_UpdateScreen();
}

/*
===================
CG_LoadingItem
===================
*/
void CG_LoadingItem( int itemNum ) {
	gitem_t		*item;

	item = &bg_itemlist[itemNum];
	
	if ( item->icon && loadingItemIconCount < MAX_LOADING_ITEM_ICONS ) {
		loadingItemIcons[loadingItemIconCount++] = trap_R_RegisterShaderNoMip( item->icon );
	}

	CG_LoadingString( item->pickup_name );
}

/*
===================
CG_LoadingClient
===================
*/
void CG_LoadingClient( int clientNum ) {
	const char		*info;
	char			*skin;
	char			personality[MAX_QPATH];
	char			model[MAX_QPATH];
	char			iconName[MAX_QPATH];

	info = CG_ConfigString( CS_PLAYERS + clientNum );

	if ( loadingPlayerIconCount < MAX_LOADING_PLAYER_ICONS ) {
		Q_strncpyz( model, Info_ValueForKey( info, "model" ), sizeof( model ) );
		skin = Q_strrchr( model, '/' );
		if ( skin ) {
			*skin++ = '\0';
		} else {
			skin = "default";
		}

		Com_sprintf( iconName, MAX_QPATH, "models/players/%s/icon_%s.tga", model, skin );
		
		loadingPlayerIcons[loadingPlayerIconCount] = trap_R_RegisterShaderNoMip( iconName );
		if ( !loadingPlayerIcons[loadingPlayerIconCount] ) {
			Com_sprintf( iconName, MAX_QPATH, "models/players/characters/%s/icon_%s.tga", model, skin );
			loadingPlayerIcons[loadingPlayerIconCount] = trap_R_RegisterShaderNoMip( iconName );
		}
		if ( !loadingPlayerIcons[loadingPlayerIconCount] ) {
			Com_sprintf( iconName, MAX_QPATH, "models/players/%s/icon_%s.tga", DEFAULT_MODEL, "default" );
			loadingPlayerIcons[loadingPlayerIconCount] = trap_R_RegisterShaderNoMip( iconName );
		}
		if ( loadingPlayerIcons[loadingPlayerIconCount] ) {
			loadingPlayerIconCount++;
		}
	}

	Q_strncpyz( personality, Info_ValueForKey( info, "n" ), sizeof(personality) );
	Q_CleanStr( personality );

	if( cgs.gametype == GT_SINGLE_PLAYER ) {
		trap_S_RegisterSound( va( "sound/player/announce/%s.wav", personality ), qtrue );
	}

	CG_LoadingString( personality );
}


/*
====================
CG_DrawInformation

Draw all the status / pacifier stuff during level loading
====================
*/
void CG_DrawInformation( void ) {
	const char	*s;
	const char	*info;
	const char	*sysInfo;
	int			y, xLabel, xBar, barW, barH;
	int			cur, max;
	qhandle_t	levelshot;
	qhandle_t	overlay;
	qhandle_t	gtIcon;
	vec4_t		barColor;

	barColor[0] = 0.5f;
	barColor[1] = 0.0f;
	barColor[2] = 0.0f;
	barColor[3] = 1.0f;

	info = CG_ConfigString( CS_SERVERINFO );
	sysInfo = CG_ConfigString( CS_SYSTEMINFO );

	s = Info_ValueForKey( info, "mapname" );
	levelshot = trap_R_RegisterShaderNoMip( va( "levelshots/%s.tga", s ) );
	if ( !levelshot ) {
		levelshot = trap_R_RegisterShaderNoMip( "menu/art/unknownmap" );
	}

	trap_R_SetColor( NULL );
	CG_DrawPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, cgs.media.loadingBgShader );

	trap_R_SetColor( colorWhite );
	CG_DrawPic( 0, 91, 381, 321, levelshot );

	trap_R_SetColor( NULL );
	overlay = trap_R_RegisterShaderNoMip( "loadingmenu/levelshotoverlay" );
	CG_DrawPic( 0, 91, 381, 321, overlay );

	CG_DrawPic( 40, 100, 300, 300, cgs.media.loadingSpinShader );

	xLabel = 402;
	xBar = 500;
	y = 200;
	barW = 120;
	barH = 16;

	// Stage 2: COLLISION
	if ( cgs.loadingStage > 2 ) {
		UI_DrawProportionalString( xLabel, y, "COLLISION", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "LOADED", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 2 ) {
		UI_DrawProportionalString( xLabel, y, "COLLISION", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "LOADING", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "COLLISION", UI_TINYFONT, colorLtGrey );
	}
	y += 20;

	// Stage 3: SOUNDS
	if ( cgs.loadingStage > 3 ) {
		UI_DrawProportionalString( xLabel, y, "SOUNDS", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "DONE", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 3 ) {
		cur = cgs.loadingSoundCount;
		max = cgs.loadingSoundTotal;
		if ( max < 1 ) {
			max = 1;
		}
		if ( cur > max ) {
			cur = max;
		}
		UI_DrawProportionalString( xLabel, y, "SOUNDS", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)(int)( ( (float)cur / (float)max ) * (float)( barW - 4 ) ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, va( "%i%%", (int)( 100.0f * ( (float)cur / (float)max ) ) ), UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "SOUNDS", UI_TINYFONT, colorLtGrey );
	}
	y += 20;

	// Stage 4: LEVEL
	if ( cgs.loadingStage > 4 ) {
		UI_DrawProportionalString( xLabel, y, "LEVEL", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "LOADED", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 4 ) {
		UI_DrawProportionalString( xLabel, y, "LEVEL", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "LOADING", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "LEVEL", UI_TINYFONT, colorLtGrey );
	}
	y += 20;

	// Stage 5: GRAPHICS
	if ( cgs.loadingStage > 5 ) {
		UI_DrawProportionalString( xLabel, y, "GRAPHICS", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "DONE", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 5 ) {
		cur = cgs.loadingGraphicsCount;
		max = cgs.loadingGraphicsTotal;
		if ( max < 1 ) {
			max = 1;
		}
		if ( cur > max ) {
			cur = max;
		}
		UI_DrawProportionalString( xLabel, y, "GRAPHICS", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)(int)( ( (float)cur / (float)max ) * (float)( barW - 4 ) ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, va( "%i%%", (int)( 100.0f * ( (float)cur / (float)max ) ) ), UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "GRAPHICS", UI_TINYFONT, colorLtGrey );
	}
	y += 20;

	// Stage 6: CLIENTS
	if ( cgs.loadingStage > 6 ) {
		UI_DrawProportionalString( xLabel, y, "CLIENTS", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "DONE", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 6 ) {
		cur = cgs.loadingClientCount;
		max = cgs.loadingClientTotal;
		if ( max < 1 ) {
			max = 1;
		}
		if ( cur > max ) {
			cur = max;
		}
		UI_DrawProportionalString( xLabel, y, "CLIENTS", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)(int)( ( (float)cur / (float)max ) * (float)( barW - 4 ) ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, va( "%i%%", (int)( 100.0f * ( (float)cur / (float)max ) ) ), UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "CLIENTS", UI_TINYFONT, colorLtGrey );
	}
	y += 20;

	// Stage 7: SNAPSHOT
	if ( cgs.loadingStage > 7 || cg.snap ) {
		UI_DrawProportionalString( xLabel, y, "SNAPSHOT", UI_TINYFONT, colorLtGrey );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "AQUIRED", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else if ( cgs.loadingStage == 7 ) {
		UI_DrawProportionalString( xLabel, y, "SNAPSHOT", UI_TINYFONT, colorYellow );
		CG_FillRect( (float)xBar, (float)y, (float)barW, (float)barH, colorDkGrey );
		CG_FillRect( (float)( xBar + 2 ), (float)( y + 2 ), (float)( barW - 4 ), (float)( barH - 4 ), barColor );
		UI_DrawProportionalString( xBar + barW / 2, y + 1, "AWAITING", UI_EXSMALLFONT | UI_DROPSHADOW | UI_CENTER, colorWhite );
	} else {
		UI_DrawProportionalString( xLabel, y, "SNAPSHOT", UI_TINYFONT, colorLtGrey );
	}

	// Gametype icon (add 20 for Lithium variants)
	gtIcon = trap_R_RegisterShaderNoMip( va( "gfx/loadingmenu/gametype%i", cgs.gametype + 20 * cgs.lithium ) );
	CG_DrawPic( (float)xLabel, 331.0f, 80.0f, 80.0f, gtIcon );

	// Server properties
	s = Info_ValueForKey( sysInfo, "sv_cheats" );
	if ( s[0] == '1' ) {
		UI_DrawProportionalString( xLabel + 100, 350, "CHEATS ENABLED", UI_EXSMALLFONT, colorWhite );
	} else {
		s = Info_ValueForKey( sysInfo, "sv_pure" );
		if ( s[0] == '1' ) {
			UI_DrawProportionalString( xLabel + 100, 350, "PURE SERVER", UI_EXSMALLFONT, colorWhite );
		} else {
			UI_DrawProportionalString( xLabel + 100, 350, "UNPURE SERVER", UI_EXSMALLFONT, colorWhite );
		}
	}

	if ( cgs.timelimit && cgs.gametype != GT_PORTAL ) {
		UI_DrawProportionalString( xLabel + 100, 365, "TIMELIMIT", UI_EXSMALLFONT, colorWhite );
		UI_DrawProportionalString( xLabel + 200, 365, va( "%i", cgs.timelimit ), UI_EXSMALLFONT | UI_CENTER, colorYellow );
	}

	switch ( cgs.gametype ) {
	case GT_FFA:
	case GT_TOURNAMENT:
	case GT_TEAM:
		if ( cgs.fraglimit ) {
			UI_DrawProportionalString( xLabel + 100, 380, "FRAGLIMIT", UI_EXSMALLFONT, colorWhite );
			UI_DrawProportionalString( xLabel + 200, 380, va( "%i", cgs.fraglimit ), UI_EXSMALLFONT | UI_CENTER, colorYellow );
		}
		break;
	case GT_CTF:
	case GT_CCTF:
		if ( cgs.capturelimit ) {
			UI_DrawProportionalString( xLabel + 100, 380, "CAPTURELIMIT", UI_EXSMALLFONT, colorWhite );
			UI_DrawProportionalString( xLabel + 200, 380, va( "%i", cgs.capturelimit ), UI_EXSMALLFONT | UI_CENTER, colorYellow );
		}
		break;
	case GT_CTFS:
		if ( cgs.pointlimit ) {
			UI_DrawProportionalString( xLabel + 100, 380, "POINTLIMIT", UI_EXSMALLFONT, colorWhite );
			UI_DrawProportionalString( xLabel + 200, 380, va( "%i", cgs.pointlimit ), UI_EXSMALLFONT | UI_CENTER, colorYellow );
		}
		break;
	case GT_ARENA:
		if ( cgs.roundlimit ) {
			UI_DrawProportionalString( xLabel + 100, 380, "ROUNDLIMIT", UI_EXSMALLFONT, colorWhite );
			UI_DrawProportionalString( xLabel + 200, 380, va( "%i", cgs.roundlimit ), UI_EXSMALLFONT | UI_CENTER, colorYellow );
		}
		break;
	default:
		break;
	}

	UI_DrawProportionalString( xLabel + 100, 395, "SV_FPS", UI_EXSMALLFONT, colorWhite );
	s = Info_ValueForKey( info, "echo_svfps" );
	UI_DrawProportionalString( xLabel + 200, 395, s, UI_EXSMALLFONT | UI_CENTER, colorYellow );

	UI_DrawProportionalString( 320, 435, GAME_VERSION, UI_CENTER | UI_BIGFONT, colorWhite );
}
