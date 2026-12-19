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
#include "ui_local.h"

/*
===============================================================================

CONNECTION SCREEN

===============================================================================
*/

qboolean	passwordNeeded = qtrue;
menufield_s passwordField;

static connstate_t	lastConnState;
static char			lastLoadingText[MAX_INFO_VALUE];
static qboolean		lastServerAdded = qfalse;

static void UI_ReadableSize ( char *buf, int bufsize, int value )
{
	if (value > 1024*1024*1024 ) { // gigs
		Com_sprintf( buf, bufsize, "%d", value / (1024*1024*1024) );
		Com_sprintf( buf+strlen(buf), bufsize-strlen(buf), ".%02d GB", 
			(value % (1024*1024*1024))*100 / (1024*1024*1024) );
	} else if (value > 1024*1024 ) { // megs
		Com_sprintf( buf, bufsize, "%d", value / (1024*1024) );
		Com_sprintf( buf+strlen(buf), bufsize-strlen(buf), ".%02d MB", 
			(value % (1024*1024))*100 / (1024*1024) );
	} else if (value > 1024 ) { // kilos
		Com_sprintf( buf, bufsize, "%d KB", value / 1024 );
	} else { // bytes
		Com_sprintf( buf, bufsize, "%d bytes", value );
	}
}

// Assumes time is in msec
static void UI_PrintTime ( char *buf, int bufsize, int time ) {
	time /= 1000;  // change to seconds

	if (time > 3600) { // in the hours range
		Com_sprintf( buf, bufsize, "%d hr %d min", time / 3600, (time % 3600) / 60 );
	} else if (time > 60) { // mins
		Com_sprintf( buf, bufsize, "%d min %d sec", time / 60, time % 60 );
	} else  { // secs
		Com_sprintf( buf, bufsize, "%d sec", time );
	}
}

static void UI_DisplayDownloadInfo( const char *downloadName ) {
	static char dlText[]	= "Downloading:";
	static char etaText[]	= "Estimated time left:";
	static char xferText[]	= "Transfer rate:";

	int downloadSize, downloadCount, downloadTime;
	char dlSizeBuf[64], totalSizeBuf[64], xferRateBuf[64], dlTimeBuf[64];
	int xferRate;
	int width, leftWidth;
	int style = UI_LEFT|UI_SMALLFONT|UI_DROPSHADOW;
	const char *s;

	downloadSize = trap_Cvar_VariableValue( "cl_downloadSize" );
	downloadCount = trap_Cvar_VariableValue( "cl_downloadCount" );
	downloadTime = trap_Cvar_VariableValue( "cl_downloadTime" );

#if 0 // bk010104
	fprintf( stderr, "\n\n-----------------------------------------------\n");
	fprintf( stderr, "DB: downloadSize:  %16d\n", downloadSize );
	fprintf( stderr, "DB: downloadCount: %16d\n", downloadCount );
	fprintf( stderr, "DB: downloadTime:  %16d\n", downloadTime );  
  	fprintf( stderr, "DB: UI realtime:   %16d\n", uis.realtime );	// bk
	fprintf( stderr, "DB: UI frametime:  %16d\n", uis.frametime );	// bk
#endif

	leftWidth = width = UI_ProportionalStringWidth( dlText ) * UI_ProportionalSizeScale( style );
	width = UI_ProportionalStringWidth( etaText ) * UI_ProportionalSizeScale( style );
	if (width > leftWidth) leftWidth = width;
	width = UI_ProportionalStringWidth( xferText ) * UI_ProportionalSizeScale( style );
	if (width > leftWidth) leftWidth = width;
	leftWidth += 16;

	UI_DrawProportionalString( 8, 128, dlText, style, color_white );
	UI_DrawProportionalString( 8, 160, etaText, style, color_white );
	UI_DrawProportionalString( 8, 224, xferText, style, color_white );

	if (downloadSize > 0) {
		s = va( "%s (%d%%)", downloadName, downloadCount * 100 / downloadSize );
	} else {
		s = downloadName;
	}

	UI_DrawProportionalString( leftWidth, 128, s, style, color_white );

	UI_ReadableSize( dlSizeBuf,		sizeof dlSizeBuf,		downloadCount );
	UI_ReadableSize( totalSizeBuf,	sizeof totalSizeBuf,	downloadSize );

	if (downloadCount < 4096 || !downloadTime) {
		UI_DrawProportionalString( leftWidth, 160, "estimating", style, color_white );
		UI_DrawProportionalString( leftWidth, 192, 
			va("(%s of %s copied)", dlSizeBuf, totalSizeBuf), style, color_white );
	} else {
	  // bk010108
	  //float elapsedTime = (float)(uis.realtime - downloadTime); // current - start (msecs)
	  //elapsedTime = elapsedTime * 0.001f; // in seconds
	  //if ( elapsedTime <= 0.0f ) elapsedTime == 0.0f;
	  if ( (uis.realtime - downloadTime) / 1000) {
			xferRate = downloadCount / ((uis.realtime - downloadTime) / 1000);
		  //xferRate = (int)( ((float)downloadCount) / elapsedTime);
		} else {
			xferRate = 0;
		}

	  //fprintf( stderr, "DB: elapsedTime:  %16.8f\n", elapsedTime );	// bk
	  //fprintf( stderr, "DB: xferRate:   %16d\n", xferRate );	// bk

		UI_ReadableSize( xferRateBuf, sizeof xferRateBuf, xferRate );

		// Extrapolate estimated completion time
		if (downloadSize && xferRate) {
			int n = downloadSize / xferRate; // estimated time for entire d/l in secs

			// We do it in K (/1024) because we'd overflow around 4MB
			UI_PrintTime ( dlTimeBuf, sizeof dlTimeBuf, 
				(n - (((downloadCount/1024) * n) / (downloadSize/1024))) * 1000);

			UI_DrawProportionalString( leftWidth, 160, 
				dlTimeBuf, style, color_white );
			UI_DrawProportionalString( leftWidth, 192, 
				va("(%s of %s copied)", dlSizeBuf, totalSizeBuf), style, color_white );
		} else {
			UI_DrawProportionalString( leftWidth, 160, 
				"estimating", style, color_white );
			if (downloadSize) {
				UI_DrawProportionalString( leftWidth, 192, 
					va("(%s of %s copied)", dlSizeBuf, totalSizeBuf), style, color_white );
			} else {
				UI_DrawProportionalString( leftWidth, 192, 
					va("(%s copied)", dlSizeBuf), style, color_white );
			}
		}

		if (xferRate) {
			UI_DrawProportionalString( leftWidth, 224, 
				va("%s/Sec", xferRateBuf), style, color_white );
		}
	}
}

/*
========================
UI_DrawConnectScreen

This will also be overlaid on the cgame info screen during loading
to prevent it from blinking away too rapidly on local or lan games.
========================
*/
void UI_DrawConnectScreen( qboolean overlay ) {
	char			*s;
	uiClientState_t	cstate;
	char			info[MAX_INFO_VALUE];
	int				y;
	int				barX;
	int				barW;
	int				labelX;
	int				barH;
	vec4_t			barColor;

	barColor[0] = 0.5f;
	barColor[1] = 0.0f;
	barColor[2] = 0.0f;
	barColor[3] = 1.0f;

	Menu_Cache();

	if ( !overlay ) {
		// draw the dialog background
		UI_SetColor( color_white );
		trap_R_SetColor( NULL );
		UI_DrawHandlePic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, uis.loadingBg );
		UI_DrawHandlePic( 40, 100, 300, 300, uis.loadingSpin );
	}

	// see what information we should display
	trap_GetClientState( &cstate );

	info[0] = '\0';
	UI_DrawProportionalString( 120, 10, va( "%s", cstate.servername ), UI_LEFT|UI_BIGFONT|UI_DROPSHADOW, menu_text_color );

	if ( trap_GetConfigString( CS_SERVERINFO, info, sizeof(info) ) ) {
		char		buf[MAX_INFO_VALUE];
		char		mapname[64];
		char		hostname[64];
		const char	*arenaInfo;
		int			my;

		my = 355;

		Q_strncpyz( hostname, Info_ValueForKey( info, "sv_hostname" ), 64 );
		Q_CleanStr( hostname );
		UI_DrawProportionalString( 120, 45, hostname, UI_TINYFONT|UI_DROPSHADOW, colorYellow );

		trap_GetConfigString( CS_MOTD, buf, MAX_INFO_VALUE );
		if ( buf[0] ) {
			UI_DrawProportionalString( 120, 60, va( "%s", buf ), UI_TINYFONT|UI_DROPSHADOW, colorYellow );
		}

		Q_strncpyz( mapname, Info_ValueForKey( info, "mapname" ), sizeof(mapname) );
		arenaInfo = UI_GetArenaInfoByMap( mapname );
		if ( strcmp( Info_ValueForKey( arenaInfo, "longname" ), "" ) != 0 && strcmp( Info_ValueForKey( arenaInfo, "longname" ), "<NULL>" ) != 0 ) {
			UI_DrawProportionalString( 5, my, va( "%s", Info_ValueForKey( arenaInfo, "longname" ) ), UI_TINYFONT|UI_DROPSHADOW, color_white );
			my += 15;
		}
		else {
			trap_GetConfigString( CS_MESSAGE, buf, MAX_INFO_VALUE );
			if ( buf[0] ) {
				UI_DrawProportionalString( 5, my, va( "%s", Info_ValueForKey( arenaInfo, "longname" ) ), UI_TINYFONT|UI_DROPSHADOW, color_white );
				my += 15;
			}
		}

		if ( strcmp( Info_ValueForKey( arenaInfo, "map" ), "" ) != 0 && strcmp( Info_ValueForKey( arenaInfo, "map" ), "<NULL>" ) != 0 ) {
			UI_DrawProportionalString( 15, my, va( "[%s]", Info_ValueForKey( arenaInfo, "map" ) ), UI_MICROFONT|UI_DROPSHADOW, colorYellow );
			my += 10;
		}

		if ( strcmp( Info_ValueForKey( arenaInfo, "author" ), "" ) != 0 && strcmp( Info_ValueForKey( arenaInfo, "author" ), "<NULL>" ) != 0 ) {
			UI_DrawProportionalString( 5, my, va( "%s", Info_ValueForKey( arenaInfo, "author" ) ), UI_TINYFONT|UI_DROPSHADOW, color_white );
			my += 15;
		}

		if ( strcmp( Info_ValueForKey( arenaInfo, "quote" ), "" ) != 0 && strcmp( Info_ValueForKey( arenaInfo, "quote" ), "<NULL>" ) != 0 ) {
			UI_DrawProportionalString( 15, my, va( "\"%s\"", Info_ValueForKey( arenaInfo, "quote" ) ), UI_MICROFONT|UI_DROPSHADOW, colorYellow );
		}

		if ( strcmp( Info_ValueForKey( arenaInfo, "mod" ), "" ) != 0 && strcmp( Info_ValueForKey( arenaInfo, "mod" ), "<NULL>" ) != 0 ) {
			if ( !strcmp( Info_ValueForKey( arenaInfo, "mod" ), "threewave" ) || !strcmp( Info_ValueForKey( arenaInfo, "mod" ), "cctf" ) ) {
				UI_DrawHandlePic( 5, 95, 48, 48, uis.loadingLogo );
			}
		}
	}

	if ( lastConnState > cstate.connState ) {
		lastLoadingText[0] = '\0';
	}
	lastConnState = cstate.connState;

	y = 160;
	labelX = 402;
	barX = 500;
	barW = 120;
	barH = 16;

	if ( cstate.connState <= CA_CHALLENGING ) {
		UI_DrawProportionalString( labelX, y, "SERVER", UI_TINYFONT, colorYellow );

		if ( !cstate.messageString[0] ) {
			UI_FillRect( barX, y, barW, barH, colorDkGrey );
			UI_FillRect( barX + 2, y + 2, barW - 4, barH - 4, barColor );
			UI_DrawProportionalString( barX + barW / 2, y + 2,
				va( "CONNECTING...%i", cstate.connectPacketCount ),
				UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
		}
		else {
			UI_FillRect( barX, y, barW, barH, colorDkGrey );
			UI_FillRect( barX + 2, y + 2, barW - 4, barH - 4, barColor );
			if ( strstr( cstate.messageString, "protocol" ) ) {
				UI_DrawProportionalString( barX + barW / 2, y + 2, "BAD PROTOCOL",
					UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
			}
			if ( strstr( cstate.messageString, "ull" ) ) {
				UI_DrawProportionalString( barX + barW / 2, y + 2, "SERVER FULL",
					UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
			}
			if ( strstr( cstate.messageString, "assword" ) ) {
				UI_DrawProportionalString( barX + barW / 2, y + 2, "BAD PASSWORD",
					UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
			}
			if ( strstr( cstate.messageString, "anned" ) ) {
				UI_DrawProportionalString( barX + barW / 2, y + 2, "BANNED",
					UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
			}
		}
	}
	else {
		UI_DrawProportionalString( labelX, y, "SERVER", UI_TINYFONT, colorLtGrey );
		UI_FillRect( barX, y, barW, barH, colorDkGrey );
		UI_FillRect( barX + 2, y + 2, barW - 4, barH - 4, barColor );
		UI_DrawProportionalString( barX + barW / 2, y + 2, "CONNECTED",
			UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
	}

	y += 20;
	if ( cstate.connState > CA_CONNECTED ) {
		UI_DrawProportionalString( labelX, y, "GAMESTATE", UI_TINYFONT, colorLtGrey );
		UI_FillRect( barX, y, barW, barH, colorDkGrey );
		UI_FillRect( barX + 2, y + 2, barW - 4, barH - 4, barColor );
		UI_DrawProportionalString( barX + barW / 2, y + 2, "ACQUIRED",
			UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
	}
	else if ( cstate.connState == CA_CONNECTED ) {
		UI_DrawProportionalString( labelX, y, "GAMESTATE", UI_TINYFONT, colorYellow );
		UI_FillRect( barX, y, barW, barH, colorDkGrey );
		UI_FillRect( barX + 2, y + 2, barW - 4, barH - 4, barColor );
		UI_DrawProportionalString( barX + barW / 2, y + 2, "AWAITING",
			UI_EXSMALLFONT|UI_DROPSHADOW|UI_CENTER, colorWhite );
	}
	else {
		UI_DrawProportionalString( labelX, y, "GAMESTATE", UI_TINYFONT, colorLtGrey );
	}

	if ( !overlay ) {
		y += 20;
		UI_DrawProportionalString( labelX, y, "COLLISION", UI_TINYFONT, colorLtGrey );
		y += 20;
		UI_DrawProportionalString( labelX, y, "SOUNDS", UI_TINYFONT, colorLtGrey );
		y += 20;
		UI_DrawProportionalString( labelX, y, "LEVEL", UI_TINYFONT, colorLtGrey );
		y += 20;
		UI_DrawProportionalString( labelX, y, "GRAPHICS", UI_TINYFONT, colorLtGrey );
		y += 20;
		UI_DrawProportionalString( labelX, y, "CLIENTS", UI_TINYFONT, colorLtGrey );
		y += 20;
		UI_DrawProportionalString( labelX, y, "SNAPSHOT", UI_TINYFONT, colorLtGrey );
	}

	switch ( cstate.connState ) {
	case CA_CONNECTING:
		s = va("Awaiting challenge...%i", cstate.connectPacketCount);
		lastServerAdded = qfalse;
		break;
	case CA_CHALLENGING:
		s = va("Awaiting connection...%i", cstate.connectPacketCount);
		break;
	case CA_CONNECTED: {
		char downloadName[MAX_INFO_VALUE];

			trap_Cvar_VariableStringBuffer( "cl_downloadName", downloadName, sizeof(downloadName) );
			if (*downloadName) {
				UI_DisplayDownloadInfo( downloadName );
				return;
			}
		}
		s = "Awaiting gamestate...";
		if ( !lastServerAdded ) {
			lastServerAdded = qtrue;
			UI_AddToRecentServers( cstate.servername );
		}
		break;
	case CA_LOADING:
		return;
	case CA_PRIMED:
		return;
	default:
		return;
	}
}


/*
===================
UI_KeyConnect
===================
*/
void UI_KeyConnect( int key ) {
	if ( key == K_ESCAPE ) {
		trap_Cmd_ExecuteText( EXEC_APPEND, "disconnect\n" );
		return;
	}
}
