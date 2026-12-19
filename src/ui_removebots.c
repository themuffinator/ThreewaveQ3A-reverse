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
/*
=======================================================================

REMOVE BOTS MENU

=======================================================================
*/


#include "ui_local.h"


#define ART_BACKGROUND		"menu/art/addbotframe"
#define ART_BACK0			"menu/art/back_0"
#define ART_BACK1			"menu/art/back_1"
#define ART_DELETE0			"menu/art/delete_0"
#define ART_DELETE1			"menu/art/delete_1"
#define ART_KICK0			"menu/uie_art/kick_0"
#define ART_KICK1			"menu/uie_art/kick_1"
#define ART_VOTE0			"menu/uie_art/vote_0"
#define ART_VOTE1			"menu/uie_art/vote_1"
#define ART_ARROWS			"menu/art/arrows_vert_0"
#define ART_ARROWUP			"menu/art/arrows_vert_top"
#define ART_ARROWDOWN		"menu/art/arrows_vert_bot"
#define ART_SELECT			"menu/art/opponents_select"

#define ID_UP				10
#define ID_DOWN				11
#define ID_DELETE			12
#define ID_BACK				13
#define ID_BOTNAME0			20
#define ID_BOTNAME1			21
#define ID_BOTNAME2			22
#define ID_BOTNAME3			23
#define ID_BOTNAME4			24
#define ID_BOTNAME5			25
#define ID_BOTNAME6			26


typedef struct {
	menuframework_s	menu;

	menutext_s		banner;
	menubitmap_s	background;

	menubitmap_s	arrows;
	menubitmap_s	up;
	menubitmap_s	down;

	menutext_s		bots[7];

	menubitmap_s	icon;
	menubitmap_s	iconframe;
	menubitmap_s	delete;
	menubitmap_s	back;

	int				numBots;
	int				baseBotNum;
	int				selectedBotNum;
	char			botnames[7][32];
	int				botClientNums[MAX_BOTS];
	char			boticon[MAX_QPATH];
	int				botskill;
	int				gametype;
	int				type;
} removeBotsMenuInfo_t;

static removeBotsMenuInfo_t	removeBotsMenuInfo;


/*
=================
UI_RemoveBotsMenu_SetBotNames
=================
*/
static void UI_RemoveBotsMenu_SetBotNames( void ) {
	int		n;
	char	info[MAX_INFO_STRING];
	char	namebuf[64];

	for ( n = 0; (n < 7) && (removeBotsMenuInfo.baseBotNum + n < removeBotsMenuInfo.numBots); n++ ) {
		trap_GetConfigString( CS_PLAYERS + removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.baseBotNum + n], info, MAX_INFO_STRING );
		Q_strncpyz( namebuf, Info_ValueForKey( info, "n" ), sizeof( namebuf ) );
		Q_CleanStr( namebuf );
		Q_strncpyz( removeBotsMenuInfo.botnames[n], namebuf, sizeof(removeBotsMenuInfo.botnames[n]) );
	}
}


/*
=================
UI_RemoveBotsMenu_SetBotIcon
=================
*/
static void UI_RemoveBotsMenu_SetBotIcon( void ) {
	int		team;
	int		cs;
	char	info[MAX_INFO_STRING];

	cs = CS_PLAYERS + removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.baseBotNum + removeBotsMenuInfo.selectedBotNum];
	trap_GetConfigString( cs, info, MAX_INFO_STRING );
	removeBotsMenuInfo.botskill = atoi( Info_ValueForKey( info, "skill" ) );
	UI_ServerPlayerIcon( Info_ValueForKey( info, "model" ), removeBotsMenuInfo.boticon, MAX_QPATH );
	removeBotsMenuInfo.icon.shader = 0;

	if ( removeBotsMenuInfo.gametype < GT_TEAM ) {
		return;
	}

	team = atoi( Info_ValueForKey( info, "t" ) );
	if ( team == TEAM_RED ) {
		removeBotsMenuInfo.iconframe.focuscolor = color_red;
	} else if ( team == TEAM_BLUE ) {
		removeBotsMenuInfo.iconframe.focuscolor = color_blue;
	} else {
		removeBotsMenuInfo.iconframe.focuscolor = color_white;
	}
}


/*
=================
UI_RemoveBotsMenu_DeleteEvent
=================
*/
static void UI_RemoveBotsMenu_DeleteEvent( void* ptr, int event ) {
	if (event != QM_ACTIVATED) {
		return;
	}

	UI_ForceMenuOff();
	switch ( removeBotsMenuInfo.type ) {
	case RBM_KICKBOT:
		trap_Cmd_ExecuteText( EXEC_APPEND, va("clientkick %i\n", removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.baseBotNum + removeBotsMenuInfo.selectedBotNum]) );
		break;
	case RBM_CALLVOTEKICK:
		trap_Cmd_ExecuteText( EXEC_APPEND, va("callvote clientkick %i\n", removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.baseBotNum + removeBotsMenuInfo.selectedBotNum]) );
		break;
	case RBM_CALLVOTELEADER:
		trap_Cmd_ExecuteText( EXEC_APPEND, va("callteamvote leader %i\n", removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.baseBotNum + removeBotsMenuInfo.selectedBotNum]) );
		break;
	}
}


/*
=================
UI_RemoveBotsMenu_BotEvent
=================
*/
static void UI_RemoveBotsMenu_BotEvent( void* ptr, int event ) {
	if (event != QM_ACTIVATED) {
		return;
	}

	removeBotsMenuInfo.bots[removeBotsMenuInfo.selectedBotNum].color = color_orange;
	removeBotsMenuInfo.selectedBotNum = ((menucommon_s*)ptr)->id - ID_BOTNAME0;
	removeBotsMenuInfo.bots[removeBotsMenuInfo.selectedBotNum].color = color_white;
	UI_RemoveBotsMenu_SetBotIcon();
}


/*
=================
UI_RemoveBotsMenu_BackEvent
=================
*/
static void UI_RemoveBotsMenu_BackEvent( void* ptr, int event ) {
	if (event != QM_ACTIVATED) {
		return;
	}
	UI_PopMenu();
}


/*
=================
UI_RemoveBotsMenu_UpEvent
=================
*/
static void UI_RemoveBotsMenu_UpEvent( void* ptr, int event ) {
	if (event != QM_ACTIVATED) {
		return;
	}

	if( removeBotsMenuInfo.baseBotNum > 0 ) {
		removeBotsMenuInfo.baseBotNum--;
		UI_RemoveBotsMenu_SetBotNames();
		UI_RemoveBotsMenu_SetBotIcon();
	}
}


/*
=================
UI_RemoveBotsMenu_DownEvent
=================
*/
static void UI_RemoveBotsMenu_DownEvent( void* ptr, int event ) {
	if (event != QM_ACTIVATED) {
		return;
	}

	if( removeBotsMenuInfo.baseBotNum + 7 < removeBotsMenuInfo.numBots ) {
		removeBotsMenuInfo.baseBotNum++;
		UI_RemoveBotsMenu_SetBotNames();
		UI_RemoveBotsMenu_SetBotIcon();
	}
}


/*
=================
UI_RemoveBotsMenu_GetBots
=================
*/
static void UI_RemoveBotsMenu_GetBots( void ) {
	int		numPlayers;
	int		isBot;
	int		team;
	int		myTeam;
	int		n;
	char	info[MAX_INFO_STRING];

	trap_GetConfigString( CS_SERVERINFO, info, sizeof(info) );
	numPlayers = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
	removeBotsMenuInfo.numBots = 0;

	myTeam = UI_CurrentPlayerTeam();

	for( n = 0; n < numPlayers; n++ ) {
		trap_GetConfigString( CS_PLAYERS + n, info, MAX_INFO_STRING );
		if ( !info[0] ) {
			continue;
		}

		isBot = atoi( Info_ValueForKey( info, "skill" ) );
		team = atoi( Info_ValueForKey( info, "t" ) );

		if ( removeBotsMenuInfo.type == RBM_KICKBOT ) {
			if ( !isBot ) {
				continue;
			}
		} else if ( removeBotsMenuInfo.type == RBM_CALLVOTEKICK ) {
			if ( isBot ) {
				continue;
			}
		} else if ( removeBotsMenuInfo.type == RBM_CALLVOTELEADER ) {
			if ( team != myTeam ) {
				continue;
			}
		}

		removeBotsMenuInfo.botClientNums[removeBotsMenuInfo.numBots] = n;
		removeBotsMenuInfo.numBots++;
	}
}


/*
=================
UI_RemoveBots_Cache
=================
*/
void UI_RemoveBots_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_BACKGROUND );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
	trap_R_RegisterShaderNoMip( ART_DELETE0 );
	trap_R_RegisterShaderNoMip( ART_DELETE1 );
}


/*
=================
UI_RemoveBotsMenu_Draw
=================
*/
static void UI_RemoveBotsMenu_Draw( void ) {
	qhandle_t		shader;
	menubitmap_s	*b;
	int				x, y, w, h;

	Menu_Draw( &removeBotsMenuInfo.menu );

	if ( removeBotsMenuInfo.boticon[0] && removeBotsMenuInfo.numBots > 0 ) {
		shader = trap_R_RegisterShaderNoMip( va( "menu/art/skill%i", removeBotsMenuInfo.botskill ) );
		if ( !shader ) {
			return;
		}
		b = &removeBotsMenuInfo.icon;
		w = b->width;
		h = b->height;
		x = b->generic.x + w;
		y = b->generic.y + h;
		w /= 3;
		h /= 3;
		x -= w;
		y -= h;
		trap_R_SetColor( color_black );
		UI_DrawHandlePic( x, y, w, h, shader );
		trap_R_SetColor( NULL );
		UI_DrawHandlePic( x - 2, y - 2, w, h, shader );
	}
}


/*
=================
UI_RemoveBotsMenu_Init
=================
*/
static void UI_RemoveBotsMenu_Init( int type ) {
	int		n;
	int		count;
	int		y;
	char	info[MAX_INFO_STRING];

	trap_GetConfigString( CS_SERVERINFO, info, MAX_INFO_STRING );

	memset( &removeBotsMenuInfo, 0 ,sizeof(removeBotsMenuInfo) );
	removeBotsMenuInfo.menu.fullscreen = qfalse;
	removeBotsMenuInfo.menu.wrapAround = qtrue;
	removeBotsMenuInfo.menu.draw = UI_RemoveBotsMenu_Draw;
	removeBotsMenuInfo.gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	removeBotsMenuInfo.type = type;

	UI_RemoveBots_Cache();

	UI_RemoveBotsMenu_GetBots();
	UI_RemoveBotsMenu_SetBotNames();
	count = removeBotsMenuInfo.numBots < 7 ? removeBotsMenuInfo.numBots : 7;

	removeBotsMenuInfo.banner.generic.type		= MTYPE_BTEXT;
	removeBotsMenuInfo.banner.generic.x			= 320;
	removeBotsMenuInfo.banner.generic.y			= 16;
	removeBotsMenuInfo.banner.color				= color_white;
	removeBotsMenuInfo.banner.style				= UI_CENTER;
	if ( type == RBM_CALLVOTEKICK ) {
		removeBotsMenuInfo.banner.string = "CALLVOTE KICK";
	} else if ( type == RBM_CALLVOTELEADER ) {
		removeBotsMenuInfo.banner.string = "CALLVOTE TEAM LEADER";
	} else {
		removeBotsMenuInfo.banner.string = "REMOVE BOTS";
	}

	removeBotsMenuInfo.background.generic.type	= MTYPE_BITMAP;
	removeBotsMenuInfo.background.generic.name	= ART_BACKGROUND;
	removeBotsMenuInfo.background.generic.flags	= QMF_INACTIVE;
	removeBotsMenuInfo.background.generic.x		= 320-233;
	removeBotsMenuInfo.background.generic.y		= 240-166;
	removeBotsMenuInfo.background.width			= 466;
	removeBotsMenuInfo.background.height		= 332;

	removeBotsMenuInfo.arrows.generic.type		= MTYPE_BITMAP;
	removeBotsMenuInfo.arrows.generic.name		= ART_ARROWS;
	removeBotsMenuInfo.arrows.generic.flags		= QMF_INACTIVE;
	removeBotsMenuInfo.arrows.generic.x			= 200;
	removeBotsMenuInfo.arrows.generic.y			= 128;
	removeBotsMenuInfo.arrows.width				= 64;
	removeBotsMenuInfo.arrows.height			= 128;

	removeBotsMenuInfo.up.generic.type			= MTYPE_BITMAP;
	removeBotsMenuInfo.up.generic.flags			= QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	removeBotsMenuInfo.up.generic.x				= 200;
	removeBotsMenuInfo.up.generic.y				= 128;
	removeBotsMenuInfo.up.generic.id			= ID_UP;
	removeBotsMenuInfo.up.generic.callback		= UI_RemoveBotsMenu_UpEvent;
	removeBotsMenuInfo.up.width					= 64;
	removeBotsMenuInfo.up.height				= 64;
	removeBotsMenuInfo.up.focuspic				= ART_ARROWUP;

	removeBotsMenuInfo.down.generic.type		= MTYPE_BITMAP;
	removeBotsMenuInfo.down.generic.flags		= QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	removeBotsMenuInfo.down.generic.x			= 200;
	removeBotsMenuInfo.down.generic.y			= 128+64;
	removeBotsMenuInfo.down.generic.id			= ID_DOWN;
	removeBotsMenuInfo.down.generic.callback	= UI_RemoveBotsMenu_DownEvent;
	removeBotsMenuInfo.down.width				= 64;
	removeBotsMenuInfo.down.height				= 64;
	removeBotsMenuInfo.down.focuspic			= ART_ARROWDOWN;

	for( n = 0, y = 120; n < count; n++, y += 20 ) {
		removeBotsMenuInfo.bots[n].generic.type		= MTYPE_PTEXT;
		removeBotsMenuInfo.bots[n].generic.flags	= QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
		removeBotsMenuInfo.bots[n].generic.id		= ID_BOTNAME0 + n;
		removeBotsMenuInfo.bots[n].generic.x		= 320 - 56;
		removeBotsMenuInfo.bots[n].generic.y		= y;
		removeBotsMenuInfo.bots[n].generic.callback	= UI_RemoveBotsMenu_BotEvent;
		removeBotsMenuInfo.bots[n].string			= removeBotsMenuInfo.botnames[n];
		removeBotsMenuInfo.bots[n].color			= color_orange;
		removeBotsMenuInfo.bots[n].style			= UI_LEFT|UI_SMALLFONT;
	}

	removeBotsMenuInfo.delete.generic.type		= MTYPE_BITMAP;
	removeBotsMenuInfo.delete.generic.id		= ID_DELETE;
	removeBotsMenuInfo.delete.generic.flags		= QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	removeBotsMenuInfo.delete.generic.callback	= UI_RemoveBotsMenu_DeleteEvent;
	removeBotsMenuInfo.delete.generic.x			= 320+128-128;
	removeBotsMenuInfo.delete.generic.y			= 256+128-64;
	removeBotsMenuInfo.delete.width  			= 128;
	removeBotsMenuInfo.delete.height  			= 64;
	if ( type == RBM_CALLVOTEKICK ) {
		removeBotsMenuInfo.delete.generic.name	= ART_KICK0;
		removeBotsMenuInfo.delete.focuspic		= ART_KICK1;
	} else if ( type == RBM_CALLVOTELEADER ) {
		removeBotsMenuInfo.delete.generic.name	= ART_VOTE0;
		removeBotsMenuInfo.delete.focuspic		= ART_VOTE1;
	} else {
		removeBotsMenuInfo.delete.generic.name	= ART_DELETE0;
		removeBotsMenuInfo.delete.focuspic		= ART_DELETE1;
	}

	removeBotsMenuInfo.back.generic.type		= MTYPE_BITMAP;
	removeBotsMenuInfo.back.generic.name		= ART_BACK0;
	removeBotsMenuInfo.back.generic.flags		= QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	removeBotsMenuInfo.back.generic.id			= ID_BACK;
	removeBotsMenuInfo.back.generic.callback	= UI_RemoveBotsMenu_BackEvent;
	removeBotsMenuInfo.back.generic.x			= 320-128;
	removeBotsMenuInfo.back.generic.y			= 256+128-64;
	removeBotsMenuInfo.back.width				= 128;
	removeBotsMenuInfo.back.height				= 64;
	removeBotsMenuInfo.back.focuspic			= ART_BACK1;

	removeBotsMenuInfo.iconframe.generic.type	= MTYPE_BITMAP;
	removeBotsMenuInfo.iconframe.generic.flags	= QMF_INACTIVE|QMF_HIGHLIGHT|QMF_LEFT_JUSTIFY;
	removeBotsMenuInfo.iconframe.generic.x		= 111;
	removeBotsMenuInfo.iconframe.generic.y		= 192;
	removeBotsMenuInfo.iconframe.width			= 128;
	removeBotsMenuInfo.iconframe.height			= 128;
	removeBotsMenuInfo.iconframe.focuspic		= ART_SELECT;
	removeBotsMenuInfo.iconframe.focuscolor		= color_red;

	removeBotsMenuInfo.icon.generic.type		= MTYPE_BITMAP;
	removeBotsMenuInfo.icon.generic.flags		= QMF_INACTIVE|QMF_LEFT_JUSTIFY;
	removeBotsMenuInfo.icon.generic.name		= removeBotsMenuInfo.boticon;
	removeBotsMenuInfo.icon.generic.x			= 126;
	removeBotsMenuInfo.icon.generic.y			= 208;
	removeBotsMenuInfo.icon.width				= 64;
	removeBotsMenuInfo.icon.height				= 64;

	if ( !removeBotsMenuInfo.numBots ) {
		removeBotsMenuInfo.iconframe.generic.flags |= QMF_HIDDEN;
		removeBotsMenuInfo.icon.generic.flags |= QMF_HIDDEN;
	}

	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.background );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.banner );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.arrows );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.up );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.down );
	for( n = 0; n < count; n++ ) {
		Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.bots[n] );
	}
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.delete );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.back );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.iconframe );
	Menu_AddItem( &removeBotsMenuInfo.menu, &removeBotsMenuInfo.icon );

	removeBotsMenuInfo.baseBotNum = 0;
	removeBotsMenuInfo.selectedBotNum = 0;
	removeBotsMenuInfo.bots[0].color = color_white;
	UI_RemoveBotsMenu_SetBotIcon();
}


/*
=================
UI_RemoveBotsMenu
=================
*/
void UI_RemoveBotsMenu( int type ) {
	UI_RemoveBotsMenu_Init( type );
	UI_PushMenu( &removeBotsMenuInfo.menu );
}
