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

INGAME MENU (CLASSIC + UIE DYNAMIC IN-GAME & BOT COMMAND MENUS)

=======================================================================
*/

#include "ui_local.h"

#define INGAME_FRAME			"menu/art/addbotframe"
#define INGAME_SEPARATOR		"menu/uie_art/separator"
#define INGAME_MENU_VERTICAL_SPACING	26

#define ID_TEAM					10
#define ID_ADDBOTS				11
#define ID_REMOVEBOTS			12
#define ID_SETUP				13
#define ID_SERVERINFO			14
#define ID_LEAVEARENA			15
#define ID_RESTART				16
#define ID_QUIT					17
#define ID_RESUME				18
#define ID_TEAMORDERS			19
#define ID_NEXTMAP				20
#define ID_DISABLEITEMS			21
#define ID_CONFIG				22

#define IG_CLOSE				0
#define IG_START				1
#define IG_BOTS					2
#define IG_TEAMORDERS			3
#define IG_SETUP				4
#define IG_MAP					5
#define IG_VOTE					6
#define IG_CALLVOTE				7
#define IG_EXIT					8

#define IG_START_SPECTATE		0
#define IG_START_JOIN			1
#define IG_START_RED			2
#define IG_START_BLUE			3
#define IG_START_AUTO			4
#define IG_START_MOTD			5

#define IG_SETUP_PLAYER			0
#define IG_SETUP_MODEL			1
#define IG_SETUP_CONTROLS		2
#define IG_SETUP_PREFERENCES	3
#define IG_SETUP_GRAPHICS		4
#define IG_SETUP_DISPLAY		5
#define IG_SETUP_SOUND			6
#define IG_SETUP_NETWORK		7

#define IG_VOTE_YES				0
#define IG_VOTE_NO				1
#define IG_VOTE_TEAMYES			2
#define IG_VOTE_TEAMNO			3

#define IG_CV_KICK				0
#define IG_CV_PORTAL			1
#define IG_CV_MAP				2
#define IG_CV_LEADER			3
#define IG_CV_GAMETYPE			4

#define IG_CVM_NEXTMAP			0
#define IG_CVM_RESTART			1

#define PORTAL_EXIT				0
#define PORTAL_TOGGLE			1

#define CMD_LEADER				0
#define CMD_LEAD				1
#define CMD_RESIGN				2
#define CMD_MYTASK				3

#define BCMD_FOLLOW				1
#define BCMD_HELP				2
#define BCMD_GET				3
#define BCMD_PATROL				4
#define BCMD_CAMP				5
#define BCMD_HUNT				6
#define BCMD_DISMISS			7
#define BCMD_REPORT				8
#define BCMD_LEAD				9
#define BCMD_CAPTURE			10
#define BCMD_DEFEND				11

typedef struct {
	menuframework_s	menu;

	menubitmap_s	frame;
	menutext_s		team;
	menutext_s		config;
	menutext_s		setup;
	menutext_s		server;
	menutext_s		leave;
	menutext_s		restart;
	menutext_s		addbots;
	menutext_s		removebots;
	menutext_s		teamorders;
	menutext_s		quit;
	menutext_s		resume;
	menutext_s		nextmap;
	menutext_s		disableitems;

	int				numSeparators;
	int				separatorY[6];
} ingamemenu_t;

typedef struct {
	int			gametype;
	const char	*name;
} callvoteGametype_t;

static ingamemenu_t		s_ingame;
static int				s_ingame_unused[2];
static char				s_teamInfo[MAX_INFO_STRING];
static uiClientState_t	s_teamClientState;

static void UI_PortalSubMenu( void );
static void IG_Start_SubMenu( void );
static void IG_Bots_SubMenu( void );
static void IG_Setup_SubMenu( void );
static void IG_Map_SubMenu( void );
static void IG_Vote_SubMenu( void );
static void IG_CallVote_SubMenu( void );
static void IG_Exit_SubMenu( void );

/*
=================
UI_CurrentPlayerTeam
=================
*/
int UI_CurrentPlayerTeam( void ) {
	trap_GetClientState( &s_teamClientState );
	trap_GetConfigString( CS_PLAYERS + s_teamClientState.clientNum, s_teamInfo, sizeof( s_teamInfo ) );
	return atoi( Info_ValueForKey( s_teamInfo, "t" ) );
}

/*
=================
InGame_RestartAction
=================
*/
static void InGame_RestartAction( qboolean result ) {
	if ( !result ) {
		return;
	}

	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, "map_restart 0\n" );
}

/*
=================
InGame_QuitAction
=================
*/
static void InGame_QuitAction( qboolean result ) {
	if ( !result ) {
		return;
	}

	UI_ForceMenuOff();
	UI_CreditMenu();
}

/*
=================
InGame_NextMapAction
=================
*/
static void InGame_NextMapAction( qboolean result ) {
	int		gametype;
	int		maxclients;
	int		i;
	char	info[MAX_INFO_STRING];

	if ( !result ) {
		return;
	}

	UI_ForceMenuOff();

	gametype = (int)trap_Cvar_VariableValue( "g_gametype" );
	if ( gametype == GT_TOURNAMENT ) {
		trap_Cmd_ExecuteText( EXEC_INSERT, "set activeAction \"" );

		trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
		maxclients = atoi( Info_ValueForKey( info, "sv_maxclients" ) );

		for ( i = 0; i < maxclients; i++ ) {
			trap_GetConfigString( CS_PLAYERS + i, info, sizeof( info ) );
			if ( !atoi( Info_ValueForKey( info, "skill" ) ) ) {
				continue;
			}
			trap_Cmd_ExecuteText( EXEC_INSERT, va( "forceteam %i spectator;", i ) );
		}

		trap_Cmd_ExecuteText( EXEC_INSERT, "\"\n" );
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, "vstr nextmap\n" );
}

/*
=================
InGame_HandleId
=================
*/
static void InGame_HandleId( int id ) {
	switch ( id ) {
	case ID_TEAM:
		UI_TeamMainMenu();
		break;

	case ID_SETUP:
		UI_SetupMenu();
		break;

	case ID_LEAVEARENA:
		trap_Cmd_ExecuteText( EXEC_APPEND, "disconnect\n" );
		break;

	case ID_RESTART:
		UI_ConfirmMenu( "RESTART ARENA?", (voidfunc_f)0, InGame_RestartAction );
		break;

	case ID_QUIT:
		UI_ConfirmMenu( "EXIT GAME?", (voidfunc_f)0, InGame_QuitAction );
		break;

	case ID_SERVERINFO:
		UI_ServerInfoMenu();
		break;

	case ID_ADDBOTS:
		UI_AddBotsMenu();
		break;

	case ID_REMOVEBOTS:
		UI_RemoveBotsMenu( RBM_KICKBOT );
		break;

	case ID_TEAMORDERS:
		UI_BotCommandMenu_f();
		break;

	case ID_RESUME:
		UI_ForceMenuOff();
		break;

	case ID_NEXTMAP:
		UI_ConfirmMenu( "NEXT MAP?", (voidfunc_f)0, InGame_NextMapAction );
		break;

	case ID_DISABLEITEMS:
		UI_DisableItemsMenu();
		break;
	}
}

/*
=================
UI_PortalEvent
=================
*/
static void UI_PortalEvent( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	switch ( id ) {
	case PORTAL_EXIT:
		trap_Cmd_ExecuteText( EXEC_APPEND, "CallVote gotoportal\n" );
		UI_PopMenu();
		break;

	case PORTAL_TOGGLE:
		trap_Cmd_ExecuteText( EXEC_APPEND, "CallVote enableportal\n" );
		UI_PopMenu();
		break;

	default:
		Com_Printf( "Error: invalid menu choice %i in UI_PortalEvent().\n", id );
		break;
	}
}

/*
=================
InGame_Event
=================
*/
static void InGame_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	InGame_HandleId( ( (menucommon_s *)ptr )->id );
}

/*
=================
InGame_MenuDraw
=================
*/
static void InGame_MenuDraw( void ) {
	int i;

	for ( i = 0; i < s_ingame.numSeparators; i++ ) {
		UI_DrawNamedPic( 256, (float)s_ingame.separatorY[i], 128, 16, INGAME_SEPARATOR );
	}

	Menu_Draw( &s_ingame.menu );
}

/*
=================
InGame_MenuInit
=================
*/
static void InGame_MenuInit( void ) {
	int y;

	memset( &s_ingame, 0, sizeof( s_ingame ) );

	InGame_Cache();

	s_ingame.menu.wrapAround = qtrue;
	s_ingame.menu.fullscreen = qfalse;
	s_ingame.menu.draw = InGame_MenuDraw;

	s_ingame.frame.generic.type		= MTYPE_BITMAP;
	s_ingame.frame.generic.flags	= QMF_INACTIVE;
	s_ingame.frame.generic.name		= INGAME_FRAME;
	s_ingame.frame.generic.x		= 87;
	s_ingame.frame.generic.y		= 36;
	s_ingame.frame.width			= 466;
	s_ingame.frame.height			= 396;

	y = 50;
	s_ingame.team.generic.type		= MTYPE_PTEXT;
	s_ingame.team.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.team.generic.x			= 320;
	s_ingame.team.generic.y			= y;
	s_ingame.team.generic.id		= ID_TEAM;
	s_ingame.team.generic.callback	= InGame_Event;
	s_ingame.team.string			= "START";
	s_ingame.team.color				= color_yellow;
	s_ingame.team.style				= UI_CENTER | UI_SMALLFONT;

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.addbots.generic.type		= MTYPE_PTEXT;
	s_ingame.addbots.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.addbots.generic.x			= 320;
	s_ingame.addbots.generic.y			= y;
	s_ingame.addbots.generic.id			= ID_ADDBOTS;
	s_ingame.addbots.generic.callback	= InGame_Event;
	s_ingame.addbots.string				= "ADD BOTS";
	s_ingame.addbots.color				= color_yellow;
	s_ingame.addbots.style				= UI_CENTER | UI_SMALLFONT;
	if ( !trap_Cvar_VariableValue( "sv_running" ) || !trap_Cvar_VariableValue( "bot_enable" ) || ( trap_Cvar_VariableValue( "g_gametype" ) == GT_SINGLE_PLAYER ) ) {
		s_ingame.addbots.generic.flags |= QMF_GRAYED;
	}

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.removebots.generic.type		= MTYPE_PTEXT;
	s_ingame.removebots.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.removebots.generic.x			= 320;
	s_ingame.removebots.generic.y			= y;
	s_ingame.removebots.generic.id			= ID_REMOVEBOTS;
	s_ingame.removebots.generic.callback	= InGame_Event;
	s_ingame.removebots.string				= "REMOVE BOTS";
	s_ingame.removebots.color				= color_yellow;
	s_ingame.removebots.style				= UI_CENTER | UI_SMALLFONT;
	if ( !trap_Cvar_VariableValue( "sv_running" ) || !trap_Cvar_VariableValue( "bot_enable" ) || ( trap_Cvar_VariableValue( "g_gametype" ) == GT_SINGLE_PLAYER ) ) {
		s_ingame.removebots.generic.flags |= QMF_GRAYED;
	}

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.teamorders.generic.type		= MTYPE_PTEXT;
	s_ingame.teamorders.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.teamorders.generic.x			= 320;
	s_ingame.teamorders.generic.y			= y;
	s_ingame.teamorders.generic.id			= ID_TEAMORDERS;
	s_ingame.teamorders.generic.callback	= InGame_Event;
	s_ingame.teamorders.string				= "TEAM ORDERS";
	s_ingame.teamorders.color				= color_yellow;
	s_ingame.teamorders.style				= UI_CENTER | UI_SMALLFONT;
	if ( trap_Cvar_VariableValue( "g_gametype" ) < GT_TEAM ) {
		s_ingame.teamorders.generic.flags |= QMF_GRAYED;
	} else if ( UI_CurrentPlayerTeam() == TEAM_SPECTATOR ) {
		s_ingame.teamorders.generic.flags |= QMF_GRAYED;
	}

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.separatorY[s_ingame.numSeparators++] = y;
	y += 18;

	s_ingame.config.generic.type		= MTYPE_PTEXT;
	s_ingame.config.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.config.generic.x			= 320;
	s_ingame.config.generic.y			= y;
	s_ingame.config.generic.id			= ID_CONFIG;
	s_ingame.config.generic.callback	= InGame_Event;
	s_ingame.config.string				= "CONFIG";
	s_ingame.config.color				= color_yellow;
	s_ingame.config.style				= UI_CENTER | UI_SMALLFONT;

	y += 18;
	s_ingame.setup.generic.type		= MTYPE_PTEXT;
	s_ingame.setup.generic.flags	= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.setup.generic.x		= 320;
	s_ingame.setup.generic.y		= y;
	s_ingame.setup.generic.id		= ID_SETUP;
	s_ingame.setup.generic.callback	= InGame_Event;
	s_ingame.setup.string			= "SETUP";
	s_ingame.setup.color			= color_yellow;
	s_ingame.setup.style			= UI_CENTER | UI_SMALLFONT;

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.server.generic.type		= MTYPE_PTEXT;
	s_ingame.server.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.server.generic.x			= 320;
	s_ingame.server.generic.y			= y;
	s_ingame.server.generic.id			= ID_SERVERINFO;
	s_ingame.server.generic.callback	= InGame_Event;
	s_ingame.server.string				= "SERVER INFO";
	s_ingame.server.color				= color_yellow;
	s_ingame.server.style				= UI_CENTER | UI_SMALLFONT;

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.separatorY[s_ingame.numSeparators++] = y;
	y += INGAME_MENU_VERTICAL_SPACING;

	s_ingame.restart.generic.type		= MTYPE_PTEXT;
	s_ingame.restart.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.restart.generic.x			= 320;
	s_ingame.restart.generic.y			= y;
	s_ingame.restart.generic.id			= ID_RESTART;
	s_ingame.restart.generic.callback	= InGame_Event;
	s_ingame.restart.string				= "RESTART ARENA";
	s_ingame.restart.color				= color_yellow;
	s_ingame.restart.style				= UI_CENTER | UI_SMALLFONT;
	if ( !trap_Cvar_VariableValue( "sv_running" ) ) {
		s_ingame.restart.generic.flags |= QMF_GRAYED;
	}

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.nextmap.generic.type		= MTYPE_PTEXT;
	s_ingame.nextmap.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.nextmap.generic.x			= 320;
	s_ingame.nextmap.generic.y			= y;
	s_ingame.nextmap.generic.id			= ID_NEXTMAP;
	s_ingame.nextmap.generic.callback	= InGame_Event;
	s_ingame.nextmap.string				= "NEXT MAP";
	s_ingame.nextmap.color				= color_yellow;
	s_ingame.nextmap.style				= UI_CENTER | UI_SMALLFONT;
	if ( !trap_Cvar_VariableValue( "sv_running" ) ) {
		s_ingame.nextmap.generic.flags |= QMF_GRAYED;
	}

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.resume.generic.type		= MTYPE_PTEXT;
	s_ingame.resume.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.resume.generic.x			= 320;
	s_ingame.resume.generic.y			= y;
	s_ingame.resume.generic.id			= ID_RESUME;
	s_ingame.resume.generic.callback	= InGame_Event;
	s_ingame.resume.string				= "RESUME GAME";
	s_ingame.resume.color				= color_yellow;
	s_ingame.resume.style				= UI_CENTER | UI_SMALLFONT;

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.separatorY[s_ingame.numSeparators++] = y;
	y += 18;

	s_ingame.leave.generic.type		= MTYPE_PTEXT;
	s_ingame.leave.generic.flags	= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.leave.generic.x		= 320;
	s_ingame.leave.generic.y		= y;
	s_ingame.leave.generic.id		= ID_LEAVEARENA;
	s_ingame.leave.generic.callback	= InGame_Event;
	s_ingame.leave.string			= "LEAVE ARENA";
	s_ingame.leave.color			= color_yellow;
	s_ingame.leave.style			= UI_CENTER | UI_SMALLFONT;

	y += INGAME_MENU_VERTICAL_SPACING;
	s_ingame.quit.generic.type		= MTYPE_PTEXT;
	s_ingame.quit.generic.flags		= QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	s_ingame.quit.generic.x			= 320;
	s_ingame.quit.generic.y			= y;
	s_ingame.quit.generic.id		= ID_QUIT;
	s_ingame.quit.generic.callback	= InGame_Event;
	s_ingame.quit.string			= "EXIT GAME";
	s_ingame.quit.color				= color_yellow;
	s_ingame.quit.style				= UI_CENTER | UI_SMALLFONT;

	Menu_AddItem( &s_ingame.menu, &s_ingame.frame );
	Menu_AddItem( &s_ingame.menu, &s_ingame.team );
	Menu_AddItem( &s_ingame.menu, &s_ingame.addbots );
	Menu_AddItem( &s_ingame.menu, &s_ingame.removebots );
	Menu_AddItem( &s_ingame.menu, &s_ingame.teamorders );
	Menu_AddItem( &s_ingame.menu, &s_ingame.setup );
	Menu_AddItem( &s_ingame.menu, &s_ingame.server );
	Menu_AddItem( &s_ingame.menu, &s_ingame.config );
	Menu_AddItem( &s_ingame.menu, &s_ingame.restart );
	Menu_AddItem( &s_ingame.menu, &s_ingame.nextmap );
	Menu_AddItem( &s_ingame.menu, &s_ingame.resume );
	Menu_AddItem( &s_ingame.menu, &s_ingame.leave );
	Menu_AddItem( &s_ingame.menu, &s_ingame.quit );
}

/*
=================
InGame_Cache
=================
*/
void InGame_Cache( void ) {
	trap_R_RegisterShaderNoMip( INGAME_FRAME );
}

/*
=======================================================================

UIE DYNAMIC IN-GAME MENU

=======================================================================
*/

static callvoteGametype_t cvGametypeList[] = {
	{ GT_FFA,			"DeathMatch" },
	{ GT_TOURNAMENT,	"Tournament" },
	{ GT_TEAM,			"Team DM" },
	{ GT_CTF,			"Capture The Flag" },
	{ GT_CTFS,			"CaptureStrike" },
	{ GT_CCTF,			"Classic CTF" }
};

static int numCvGametypes = sizeof( cvGametypeList ) / sizeof( cvGametypeList[0] );

static const char *startTeamCmds[] = {
	"spectator",
	"free",
	"red",
	"blue",
	"auto",
	0
};

/*
=================
IG_Close
=================
*/
static void IG_Close( void ) {
}

/*
=================
IG_CallVoteFraglimit_Event
=================
*/
static void IG_CallVoteFraglimit_Event( int index ) {
	int value;

	value = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote fraglimit %i\n", value ) );
}

/*
=================
IG_CallVoteTimelimit_Event
=================
*/
static void IG_CallVoteTimelimit_Event( int index ) {
	int value;

	value = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote timelimit %i\n", value ) );
}

/*
=================
IG_CallVotePointlimit_Event
=================
*/
static void IG_CallVotePointlimit_Event( int index ) {
	int value;

	value = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote g_pointlimit %i\n", value ) );
}

/*
=================
IG_CallVoteWarmup_Event
=================
*/
static void IG_CallVoteWarmup_Event( int index ) {
	int value;

	value = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote g_doWarmup %i\n", value ) );
}

/*
=================
IG_UseOldInGame_Event
=================
*/
static void IG_UseOldInGame_Event( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	IG_Close();

	switch ( id ) {
	default:
		Com_Printf( "IG_UseOldInGame_Event: unknown id (%i)", id );
		return;

	case ID_ADDBOTS:
	case ID_REMOVEBOTS:
	case ID_LEAVEARENA:
	case ID_RESTART:
	case ID_QUIT:
	case ID_NEXTMAP:
	case ID_DISABLEITEMS:
		break;
	}

	InGame_HandleId( id );
}

/*
=================
IG_Setup_Event
=================
*/
static void IG_Setup_Event( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	IG_Close();

	switch ( id ) {
	case IG_SETUP_PLAYER:
		UI_PlayerSettingsMenu();
		break;
	case IG_SETUP_MODEL:
		UI_PlayerModelMenu();
		break;
	case IG_SETUP_CONTROLS:
		UI_ControlsMenu();
		break;
	case IG_SETUP_PREFERENCES:
		UI_PreferencesMenu();
		break;
	case IG_SETUP_GRAPHICS:
		UI_GraphicsOptionsMenu();
		break;
	case IG_SETUP_DISPLAY:
		UI_DisplayOptionsMenu();
		break;
	case IG_SETUP_SOUND:
		UI_SoundOptionsMenu();
		break;
	case IG_SETUP_NETWORK:
		UI_NetworkOptionsMenu();
		break;
	default:
		Com_Printf( "IG_Setup_Event: unknown id (%i)", id );
		break;
	}
}

/*
=================
IG_CallVoteGameType_Event
=================
*/
static void IG_CallVoteGameType_Event( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();

	switch ( id ) {
	default:
		Com_Printf( "IG_CallVoteGameType_Event: unknown game-id (%i)", id );
		return;

	case GT_FFA:
	case GT_TOURNAMENT:
	case GT_TEAM:
	case GT_CTF:
	case GT_CTFS:
	case GT_CCTF:
		break;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote g_gametype %i\n", id ) );
}

/*
=================
IG_CallVoteMisc_Event
=================
*/
static void IG_CallVoteMisc_Event( int index ) {
	int			id;
	const char	*cmd;

	id = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();

	switch ( id ) {
	case IG_CVM_NEXTMAP:
		cmd = "nextmap";
		break;

	case IG_CVM_RESTART:
		cmd = "map_restart";
		break;

	default:
		Com_Printf( "IG_CallVote_Event: unknown id (%i)", id );
		return;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote %s\n", cmd ) );
}

/*
=================
IG_CallVote_Event
=================
*/
static void IG_CallVote_Event( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	IG_Close();

	switch ( id ) {
	case IG_CV_KICK:
		UI_RemoveBotsMenu( RBM_CALLVOTEKICK );
		break;

	case IG_CV_PORTAL:
		UI_PortalSubMenu();
		/* fall through */

	case IG_CV_MAP:
		UI_MapCallVote();
		break;

	case IG_CV_LEADER:
		UI_RemoveBotsMenu( RBM_CALLVOTELEADER );
		break;

	default:
		Com_Printf( "IG_CallVote_Event: unknown id (%i)", id );
		break;
	}
}

/*
=================
IG_Vote_Event
=================
*/
static void IG_Vote_Event( int index ) {
	int			id;
	const char	*cmd;

	id = DynamicMenu_IdAtIndex( index );
	IG_Close();

	switch ( id ) {
	case IG_VOTE_YES:
		cmd = "vote yes\n";
		break;

	case IG_VOTE_NO:
		cmd = "vote no\n";
		break;

	case IG_VOTE_TEAMYES:
		cmd = "teamvote yes\n";
		break;

	case IG_VOTE_TEAMNO:
		cmd = "teamvote yes\n";
		break;

	default:
		Com_Printf( "IG_Vote_Event: unknown id (%i)", id );
		return;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, cmd );
}

/*
=================
IG_TeamOrders_Event
=================
*/
static void IG_TeamOrders_Event( int index ) {
	UI_PopMenu();
	UI_BotCommandMenu_f();
}

/*
=================
IG_Start_Event
=================
*/
static void IG_Start_Event( int index ) {
	int id;

	id = DynamicMenu_IdAtIndex( index );
	UI_ForceMenuOff();

	if ( id < 0 || id >= 6 ) {
		Com_Printf( "IG_Start_Event: unknown id (%i)", id );
		return;
	}

	if ( id == IG_START_MOTD ) {
		trap_Cmd_ExecuteText( EXEC_APPEND, "motd\n" );
		return;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, va( "team %s\n", startTeamCmds[id] ) );
}

/*
=================
IG_CallVoteTimelimit_SubMenu
=================
*/
static void IG_CallVoteTimelimit_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Unlimited", 0, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "5", 5, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "10", 10, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "15", 15, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "20", 20, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "25", 25, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "30", 30, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "45", 45, 0, IG_CallVoteTimelimit_Event );
	DynamicMenu_AddItem( "60", 60, 0, IG_CallVoteTimelimit_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVotePointlimit_SubMenu
=================
*/
static void IG_CallVotePointlimit_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "6", 6, 0, IG_CallVotePointlimit_Event );
	DynamicMenu_AddItem( "9", 9, 0, IG_CallVotePointlimit_Event );
	DynamicMenu_AddItem( "12", 12, 0, IG_CallVotePointlimit_Event );
	DynamicMenu_AddItem( "15", 15, 0, IG_CallVotePointlimit_Event );
	DynamicMenu_AddItem( "18", 18, 0, IG_CallVotePointlimit_Event );
	DynamicMenu_AddItem( "24", 24, 0, IG_CallVotePointlimit_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVoteFraglimit_SubMenu
=================
*/
static void IG_CallVoteFraglimit_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Unlimited", 0, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "10", 10, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "15", 15, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "20", 20, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "30", 30, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "40", 40, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "50", 50, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "75", 75, 0, IG_CallVoteFraglimit_Event );
	DynamicMenu_AddItem( "100", 100, 0, IG_CallVoteFraglimit_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVoteWarmup_SubMenu
=================
*/
static void IG_CallVoteWarmup_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Enable", 1, 0, IG_CallVoteWarmup_Event );
	DynamicMenu_AddItem( "Disable", 0, 0, IG_CallVoteWarmup_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Map_SubMenu
=================
*/
static void IG_Map_SubMenu( void ) {
	int depth = 0;

	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Restart map", ID_RESTART, 0, IG_UseOldInGame_Event );
	DynamicMenu_AddItem( "Disable Items", ID_DISABLEITEMS, 0, IG_UseOldInGame_Event );
	DynamicMenu_AddItem( "Next map", ID_NEXTMAP, 0, IG_UseOldInGame_Event );

	if ( trap_Cvar_VariableValue( "g_gametype" ) == GT_SINGLE_PLAYER ) {
		DynamicMenu_SetFlags( depth, ID_NEXTMAP, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, ID_DISABLEITEMS, QMF_GRAYED );
	}

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVoteMisc_SubMenu
=================
*/
static void IG_CallVoteMisc_SubMenu( void ) {
	char	info[MAX_INFO_STRING];
	int		gametype;
	int		depth;

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	depth = DynamicMenu_Depth();

	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Next map", IG_CVM_NEXTMAP, 0, IG_CallVoteMisc_Event );
	DynamicMenu_AddItem( "Map restart", IG_CVM_RESTART, 0, IG_CallVoteMisc_Event );
	DynamicMenu_AddItem( "Warmup", 0, IG_CallVoteWarmup_SubMenu, 0 );
	DynamicMenu_AddItem( "Timelimit", 0, IG_CallVoteTimelimit_SubMenu, 0 );
	DynamicMenu_AddItem( "PointLimit", 2, IG_CallVotePointlimit_SubMenu, 0 );

	if ( trap_Cvar_VariableValue( "g_gametype" ) == GT_CTF ) {
	} else if ( trap_Cvar_VariableValue( "g_gametype" ) == GT_CTFS ||
		 trap_Cvar_VariableValue( "g_gametype" ) == GT_CCTF ) {
	} else {
		DynamicMenu_AddItem( "FragLimit", 0, IG_CallVoteFraglimit_SubMenu, 0 );
	}

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVoteGameType_SubMenu
=================
*/
static void IG_CallVoteGameType_SubMenu( void ) {
	int			i;
	int			gametype;
	int			depth;
	const char	*icon;

	gametype = (int)trap_Cvar_VariableValue( "g_gametype" );

	DynamicMenu_SubMenuInit();
	depth = DynamicMenu_Depth();

	for ( i = 0; i < numCvGametypes; i++ ) {
		icon = StartServer_GetGameTypeIcon( cvGametypeList[i].gametype );
		DynamicMenu_AddIconItem( cvGametypeList[i].name, cvGametypeList[i].gametype, icon, 0, IG_CallVoteGameType_Event );
		if ( cvGametypeList[i].gametype == gametype ) {
			DynamicMenu_SetFlags( depth, gametype, QMF_GRAYED );
		}
	}

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_CallVote_SubMenu
=================
*/
static void IG_CallVote_SubMenu( void ) {
	char	info[MAX_INFO_STRING];
	int		gametype;
	int		enablePortal;
	int		team;
	int		depth;

	trap_GetConfigString( CS_SERVERINFO, info, MAX_INFO_STRING );
	enablePortal = atoi( Info_ValueForKey( info, "p_enablePortal" ) );
	gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	team = UI_CurrentPlayerTeam();

	DynamicMenu_SubMenuInit();
	depth = DynamicMenu_Depth();

	DynamicMenu_AddItem( "Kick", IG_CV_KICK, 0, IG_CallVote_Event );
	DynamicMenu_AddItem( "Portal", 0, UI_PortalSubMenu, 0 );
	DynamicMenu_AddItem( "Map", IG_CV_MAP, 0, IG_CallVote_Event );
	DynamicMenu_AddItem( "Leader", IG_CV_LEADER, 0, IG_CallVote_Event );
	DynamicMenu_AddItem( "Gametype", IG_CV_GAMETYPE, IG_CallVoteGameType_SubMenu, 0 );
	DynamicMenu_AddItem( "Misc", 0, IG_CallVoteMisc_SubMenu, 0 );

	if ( team == TEAM_SPECTATOR || team == TEAM_FREE ) {
		DynamicMenu_SetFlags( depth, IG_CV_LEADER, QMF_GRAYED );
	}

	if ( enablePortal ) {
		DynamicMenu_SetFlags( depth, IG_CV_MAP, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_CV_GAMETYPE, QMF_GRAYED );
	}

	if ( gametype == GT_PORTAL ) {
		DynamicMenu_SetFlags( depth, IG_CV_MAP, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_CV_LEADER, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_CV_GAMETYPE, QMF_GRAYED );
	}

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Vote_SubMenu
=================
*/
static void IG_Vote_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Yes", IG_VOTE_YES, 0, IG_Vote_Event );
	DynamicMenu_AddItem( "No", IG_VOTE_NO, 0, IG_Vote_Event );
	DynamicMenu_AddItem( "Team Yes", IG_VOTE_TEAMYES, 0, IG_Vote_Event );
	DynamicMenu_AddItem( "Team No", IG_VOTE_TEAMNO, 0, IG_Vote_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Setup_SubMenu
=================
*/
static void IG_Setup_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Player", IG_SETUP_PLAYER, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Model", IG_SETUP_MODEL, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Controls", IG_SETUP_CONTROLS, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Preferences", IG_SETUP_PREFERENCES, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Graphics", IG_SETUP_GRAPHICS, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Display", IG_SETUP_DISPLAY, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Sound", IG_SETUP_SOUND, 0, IG_Setup_Event );
	DynamicMenu_AddItem( "Network", IG_SETUP_NETWORK, 0, IG_Setup_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Bots_SubMenu
=================
*/
static void IG_Bots_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Add bot", ID_ADDBOTS, 0, IG_UseOldInGame_Event );
	DynamicMenu_AddItem( "Remove bot", ID_REMOVEBOTS, 0, IG_UseOldInGame_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Exit_SubMenu
=================
*/
static void IG_Exit_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Quit", ID_QUIT, 0, IG_UseOldInGame_Event );
	DynamicMenu_AddItem( "Main Menu", ID_LEAVEARENA, 0, IG_UseOldInGame_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Start_SubMenu
=================
*/
static void IG_Start_SubMenu( void ) {
	int gametype;
	int depth;

	gametype = (int)trap_Cvar_VariableValue( "g_gametype" );

	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Spectate", IG_START_SPECTATE, 0, IG_Start_Event );
	DynamicMenu_AddIconItem( "Join Game", IG_START_JOIN, "menu/medals/medal_gauntlet", 0, IG_Start_Event );
	DynamicMenu_AddIconItem( "Join Red", IG_START_RED, "uie_icons/iconf_red", 0, IG_Start_Event );
	DynamicMenu_AddIconItem( "Join Blue", IG_START_BLUE, "uie_icons/iconf_blu", 0, IG_Start_Event );
	DynamicMenu_AddIconItem( "Auto Join", IG_START_AUTO, "menu/medals/medal_capture", 0, IG_Start_Event );
	DynamicMenu_AddItem( "MOTD", IG_START_MOTD, 0, IG_Start_Event );

	depth = DynamicMenu_Depth();
	if ( gametype < GT_TEAM ) {
		DynamicMenu_SetFlags( depth, IG_START_RED, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_START_BLUE, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_START_AUTO, QMF_GRAYED );
	} else {
		DynamicMenu_SetFlags( depth, IG_START_JOIN, QMF_GRAYED );
	}

	if ( UI_CurrentPlayerTeam() == TEAM_SPECTATOR ) {
		DynamicMenu_SetFlags( depth, IG_START_SPECTATE, QMF_GRAYED );
	}

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
IG_Close_Event
=================
*/
static void IG_Close_Event( int index ) {
	UI_ForceMenuOff();
}

/*
=================
IG_Main_SubMenu
=================
*/
static void IG_Main_SubMenu( void ) {
	int team;
	int gametype;
	int depth;
	int svRunning;

	team = UI_CurrentPlayerTeam();
	gametype = (int)trap_Cvar_VariableValue( "g_gametype" );

	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Close!", IG_CLOSE, 0, IG_Close_Event );
	DynamicMenu_AddItem( "Start", IG_START, IG_Start_SubMenu, 0 );
	DynamicMenu_AddItem( "Bots", IG_BOTS, IG_Bots_SubMenu, 0 );
	DynamicMenu_AddItem( "Team Orders", IG_TEAMORDERS, 0, IG_TeamOrders_Event );
	DynamicMenu_AddItem( "Setup", IG_SETUP, IG_Setup_SubMenu, 0 );
	DynamicMenu_AddItem( "Map", IG_MAP, IG_Map_SubMenu, 0 );
	DynamicMenu_AddItem( "Vote", IG_VOTE, IG_Vote_SubMenu, 0 );
	DynamicMenu_AddItem( "Call Vote", IG_CALLVOTE, IG_CallVote_SubMenu, 0 );
	DynamicMenu_AddItem( "Exit!", IG_EXIT, IG_Exit_SubMenu, 0 );

	depth = DynamicMenu_Depth();
	gametype = (int)trap_Cvar_VariableValue( "g_gametype" );

	if ( gametype < GT_TEAM || team == TEAM_SPECTATOR ) {
		DynamicMenu_SetFlags( depth, IG_TEAMORDERS, QMF_GRAYED );
	}

	svRunning = (int)trap_Cvar_VariableValue( "sv_running" );
	if ( !svRunning ) {
		DynamicMenu_SetFlags( depth, IG_MAP, QMF_GRAYED );
	}

	if ( gametype == GT_SINGLE_PLAYER ) {
		DynamicMenu_SetFlags( depth, IG_CALLVOTE, QMF_GRAYED );
		DynamicMenu_SetFlags( depth, IG_VOTE, QMF_GRAYED );
	}

	if ( !svRunning || !trap_Cvar_VariableValue( "bot_enable" ) || gametype == GT_SINGLE_PLAYER ) {
		DynamicMenu_SetFlags( depth, IG_BOTS, QMF_GRAYED );
	}

	DynamicMenu_AddBackground( INGAME_FRAME );
	DynamicMenu_FinishSubMenuInit();
}

/*
=================
UI_DynamicInGameMenu
=================
*/
static void UI_DynamicInGameMenu( void ) {
	DynamicMenu_MenuInit( qfalse, qtrue );
	IG_Main_SubMenu();
}

/*
=================
UI_InGameMenu
=================
*/
void UI_InGameMenu( void ) {
	if ( uie_ingame_dynamicmenu.integer ) {
		uis.savedTeamOverlay = trap_Cvar_VariableValue( "teamOverlay" );
		trap_Cvar_SetValue( "teamOverlay", 0 );
		UI_DynamicInGameMenu();
	} else {
		uis.menusp = 0;
		uis.cursorx = 319;
		uis.cursory = 80;

		InGame_MenuInit();
		UI_PushMenu( &s_ingame.menu );
	}
}

/*
=======================================================================

UIE DYNAMIC BOT COMMAND MENU

=======================================================================
*/

static int s_botmenu_gametype = 0;

static const char *commandText[] = {
	"Who is the leader",
	"I am the leader",
	"I quit being the leader",
	"What is my job",
	0
};

static char *botCommandText[] = {
	"",
	"%s follow %s",
	"%s help %s",
	"%s get %s",
	"%s patrol from %s to %s",
	"%s camp %s",
	"%s kill %s",
	"%s dismissed",
	"%s report",
	"%s lead the way",
	"%s get the flag",
	"%s defend the base",
	0
};

/*
=================
BotCommand_Close
=================
*/
static void BotCommand_Close( void ) {
	if ( uie_autoclosebotmenu.integer ) {
		UI_PopMenu();
	}
}

/*
=================
BotPlayerTarget_Event
=================
*/
static void BotPlayerTarget_Event( int index ) {
	int			depth;
	int			cmd;
	int			botIndex;
	const char	*s;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth != DynamicMenu_Depth() || depth < 3 ) {
		Com_Printf( "BotPlayerTarget_Event: index %i at wrong depth (%i)\n", index, depth );
		BotCommand_Close();
		return;
	}

	cmd = DynamicMenu_IdAtDepth( depth - 1 );
	switch ( cmd ) {
	case BCMD_FOLLOW:
	case BCMD_HELP:
	case BCMD_HUNT:
		break;

	default:
		Com_Printf( "BotPlayerTarget_Event: unknown command id %i\n", cmd );
		BotCommand_Close();
		return;
	}

	botIndex = DynamicMenu_ActiveIndexAtDepth( depth - 2 );
	s = va( botCommandText[cmd], DynamicMenu_StringAtIndex( botIndex ), DynamicMenu_StringAtIndex( index ) );

	BotCommand_Close();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "say_team \"%s\"\n", s ) );
}

/*
=================
BotItemItemTarget_Event
=================
*/
static void BotItemItemTarget_Event( int index ) {
	int			depth;
	int			cmd;
	int			botIndex;
	int			item1;
	int			item2;
	const char	*s;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth != DynamicMenu_Depth() || depth < 4 ) {
		Com_Printf( "BotItemItemTarget_Event: index %i at wrong depth (%i)\n", index, depth );
		BotCommand_Close();
		return;
	}

	cmd = DynamicMenu_IdAtDepth( depth - 2 );
	switch ( cmd ) {
	case BCMD_PATROL:
		break;

	default:
		Com_Printf( "BotItemItemTarget_Event: unknown command id %i\n", cmd );
		BotCommand_Close();
		return;
	}

	botIndex = DynamicMenu_ActiveIndexAtDepth( depth - 3 );
	item1 = DynamicMenu_IdAtDepth( depth - 1 );
	item2 = DynamicMenu_IdAtIndex( index );
	s = va( botCommandText[cmd], DynamicMenu_StringAtIndex( botIndex ), DynamicMenu_ItemShortname( item1 ), DynamicMenu_ItemShortname( item2 ) );

	BotCommand_Close();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "say_team \"%s\"\n", s ) );
}

/*
=================
BotItemTarget_Event
=================
*/
static void BotItemTarget_Event( int index ) {
	int			depth;
	int			cmd;
	int			botIndex;
	int			itemId;
	const char	*s;
	const char	*item;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth != DynamicMenu_Depth() || depth < 3 ) {
		Com_Printf( "BotItemTarget_Event: index %i at wrong depth (%i)\n", index, depth );
		BotCommand_Close();
		return;
	}

	cmd = DynamicMenu_IdAtDepth( depth - 1 );
	switch ( cmd ) {
	case BCMD_GET:
	case BCMD_CAMP:
		break;

	default:
		Com_Printf( "BotItemTarget_Event: unknown command id %i\n", cmd );
		BotCommand_Close();
		return;
	}

	botIndex = DynamicMenu_ActiveIndexAtDepth( depth - 2 );
	itemId = DynamicMenu_IdAtIndex( index );
	if ( itemId < 0 )
		item = DynamicMenu_StringAtIndex( index );
	else
		item = DynamicMenu_ItemShortname( itemId );

	s = va( botCommandText[cmd], DynamicMenu_StringAtIndex( botIndex ), item );

	BotCommand_Close();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "say_team \"%s\"\n", s ) );
}

/*
=================
BotCommand_Event
=================
*/
static void BotCommand_Event( int index ) {
	int			depth;
	int			cmd;
	int			botIndex;
	const char	*s;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth != DynamicMenu_Depth() || depth < 2 ) {
		Com_Printf( "BotCommand_Event: index %i at wrong depth (%i)\n", index, depth );
		BotCommand_Close();
		return;
	}

	cmd = DynamicMenu_IdAtIndex( index );
	switch ( cmd ) {
	case BCMD_DISMISS:
	case BCMD_REPORT:
	case BCMD_LEAD:
	case BCMD_CAPTURE:
	case BCMD_DEFEND:
		break;

	default:
		Com_Printf( "BotCommand_Event: unknown command (%i)\n", cmd );
		BotCommand_Close();
		return;
	}

	botIndex = DynamicMenu_ActiveIndexAtDepth( depth - 1 );
	s = va( botCommandText[cmd], DynamicMenu_StringAtIndex( botIndex ) );

	BotCommand_Close();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "say_team \"%s\"\n", s ) );
}

/*
=================
Command_Event
=================
*/
static void Command_Event( int index ) {
	int depth;
	int cmd;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth != DynamicMenu_Depth() ) {
		Com_Printf( "Command_Event: index %i at wrong depth (%i)\n", index, depth );
		BotCommand_Close();
		return;
	}

	cmd = DynamicMenu_IdAtIndex( index );
	switch ( cmd ) {
	case CMD_LEADER:
	case CMD_LEAD:
	case CMD_RESIGN:
	case CMD_MYTASK:
		break;

	default:
		Com_Printf( "Command_Event: unknown command (%i)\n", cmd );
		BotCommand_Close();
		return;
	}

	BotCommand_Close();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "say_team \"%s\"\n", commandText[cmd] ) );
}

/*
=================
BotClose_Event
=================
*/
static void BotClose_Event( int index ) {
	UI_PopMenu();
}

/*
=================
BotTargetPlayer_SubMenu
=================
*/
static void BotTargetPlayer_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "me", 0, 0, BotPlayerTarget_Event );
	DynamicMenu_AddListOfPlayers( PT_FRIENDLY | PT_EXCLUDEGRANDPARENT, 0, BotPlayerTarget_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotPatrolTo_SubMenu
=================
*/
static void BotPatrolTo_SubMenu( void ) {
	int exclude;
	int depth;

	DynamicMenu_SubMenuInit();

	depth = DynamicMenu_Depth() - 1;
	exclude = DynamicMenu_IdAtDepth( depth );

	DynamicMenu_AddListOfItems( exclude, 0, BotItemItemTarget_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotPatrolFrom_SubMenu
=================
*/
static void BotPatrolFrom_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddListOfItems( -1, BotPatrolTo_SubMenu, 0 );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotCamp_SubMenu
=================
*/
static void BotCamp_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "here", -1, 0, BotItemTarget_Event );
	DynamicMenu_AddItem( "there", -1, 0, BotItemTarget_Event );
	DynamicMenu_AddListOfItems( -1, 0, BotItemTarget_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotGetItem_SubMenu
=================
*/
static void BotGetItem_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddListOfItems( -1, 0, BotItemTarget_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotHunt_SubMenu
=================
*/
static void BotHunt_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddListOfPlayers( PT_ENEMY, 0, BotPlayerTarget_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotOrders_SubMenu
=================
*/
static void BotOrders_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Report", BCMD_REPORT, 0, BotCommand_Event );
	DynamicMenu_AddItem( "Help", BCMD_HELP, BotTargetPlayer_SubMenu, 0 );

	if ( s_botmenu_gametype == GT_CTF || s_botmenu_gametype == GT_CCTF || s_botmenu_gametype == GT_CTFS ) {
		DynamicMenu_AddItem( "Capture Flag", BCMD_CAPTURE, 0, BotCommand_Event );
		DynamicMenu_AddItem( "Defend Base", BCMD_DEFEND, 0, BotCommand_Event );
	}

	DynamicMenu_AddItem( "Follow", BCMD_FOLLOW, BotTargetPlayer_SubMenu, 0 );
	DynamicMenu_AddItem( "Get", BCMD_GET, BotGetItem_SubMenu, 0 );
	DynamicMenu_AddItem( "Patrol", BCMD_PATROL, BotPatrolFrom_SubMenu, 0 );
	DynamicMenu_AddItem( "Camp", BCMD_CAMP, BotCamp_SubMenu, 0 );
	DynamicMenu_AddItem( "Hunt", BCMD_HUNT, BotHunt_SubMenu, 0 );
	DynamicMenu_AddItem( "Point+", BCMD_LEAD, 0, BotCommand_Event );
	DynamicMenu_AddItem( "Dismiss", BCMD_DISMISS, 0, BotCommand_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
BotMain_SubMenu
=================
*/
static void BotMain_SubMenu( void ) {
	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Close!", 0, 0, BotClose_Event );
	DynamicMenu_AddItem( "Everyone", 0, BotOrders_SubMenu, 0 );
	DynamicMenu_AddListOfPlayers( PT_FRIENDLY | PT_BOTONLY, BotOrders_SubMenu, 0 );
	DynamicMenu_AddItem( "Leader?", CMD_LEADER, 0, Command_Event );

	if ( s_botmenu_gametype == GT_CTF || s_botmenu_gametype == GT_CCTF || s_botmenu_gametype == GT_CTFS ) {
		DynamicMenu_AddItem( "My task?", CMD_MYTASK, 0, Command_Event );
	}

	DynamicMenu_AddItem( "Lead", CMD_LEAD, 0, Command_Event );
	DynamicMenu_AddItem( "Resign", CMD_RESIGN, 0, Command_Event );

	DynamicMenu_FinishSubMenuInit();
}

/*
=================
UI_BotCommandMenu_Cache
=================
*/
static void UI_BotCommandMenu_Cache( void ) {
}

/*
=================
UI_BotCommandMenu
=================
*/
static void UI_BotCommandMenu( void ) {
	if ( UI_CurrentPlayerTeam() == TEAM_SPECTATOR ) {
		return;
	}

	s_botmenu_gametype = (int)trap_Cvar_VariableValue( "g_gametype" );
	if ( s_botmenu_gametype < GT_TEAM ) {
		return;
	}

	DynamicMenu_MenuInit( qfalse, qtrue );
	BotMain_SubMenu();
}

/*
=================
UI_BotCommandMenu_f
=================
*/
void UI_BotCommandMenu_f( void ) {
	UI_BotCommandMenu();
}

/*
=================
UI_PortalSubMenu
=================
*/
static void UI_PortalSubMenu( void ) {
	char	info[MAX_INFO_STRING];
	int		gametype;

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );

	DynamicMenu_SubMenuInit();

	DynamicMenu_AddItem( "Exit to Portal", PORTAL_EXIT, 0, UI_PortalEvent );
	DynamicMenu_AddItem( "Toggle Portal", PORTAL_TOGGLE, 0, UI_PortalEvent );

	DynamicMenu_FinishSubMenuInit();
}
