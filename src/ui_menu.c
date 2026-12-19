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

MAIN MENU

=======================================================================
*/


#include "ui_local.h"


#define ID_RECENTSERVERS		10
#define ID_MULTIPLAYER			11
#define ID_SETUP				12
#define ID_DEMOS				13
#define ID_CINEMATICS			14
#define ID_TEAMARENA			15
#define ID_MODS					16
#define ID_EXIT					17
#define ID_SKIRMISH				18
#define ID_PLAYER				19
#define ID_MODELTYPE			20

#define MAIN_BANNER_MODEL				"models/menu/3w_logo_highpoly.md3"
#define MAIN_UIE_NAME					"menu/uie_art/uie_name"
#define MAIN_MENU_VERTICAL_SPACING		34

vec4_t uie_name_color = { 1.0f, 1.0f, 1.0f, 0.2f };

typedef struct {
	menuframework_s	menu;

	menutext_s		recent;
	menutext_s		skirmish;
	menutext_s		multiplayer;
	menutext_s		setup;
	menutext_s		demos;
	menutext_s		cinematics;
	menutext_s		teamArena;
	menutext_s		mods;
	menutext_s		exit;
	menutext_s		player;
	menutext_s		modeltype;
	menubitmap_s	uie_name;

	model_t			model;
	int				unused[8];
	qhandle_t		bannerModel;
} mainmenu_t;


static mainmenu_t s_main;


/*
=================
MainMenu_ExitAction
=================
*/
static void MainMenu_ExitAction( qboolean result ) {
	if( !result ) {
		return;
	}
	UI_PopMenu();
	UI_CreditMenu();
}


/*
=================
Main_SetModelTypeString
=================
*/
static void Main_SetModelTypeString( void ) {
	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		s_main.modeltype.string = "DM Model";
		break;
	case MODELTYPE_TEAM:
		s_main.modeltype.string = "Team Model";
		break;
	case MODELTYPE_ENEMY:
		s_main.modeltype.string = "Enemy Model";
		break;
	}
	PText_Init( &s_main.modeltype );
}


/*
=================
Main_ToggleModelType
=================
*/
static void Main_ToggleModelType( void ) {
	int team;

	team = UIE_PlayerInfo_GetTeamModel();
	UIE_PlayerInfo_DrawTeamModel( &s_main.model, team );
	Main_SetModelTypeString();
}


/*
=================
Main_MenuEvent
=================
*/
void Main_MenuEvent( void *ptr, int event ) {
	if( event != QM_ACTIVATED ) {
		return;
	}

	switch( ((menucommon_s*)ptr)->id ) {
	case ID_RECENTSERVERS:
		UI_RecentServersMenu();
		break;

	case ID_SKIRMISH:
		UI_StartServerMenu( qfalse );
		break;

	case ID_MULTIPLAYER:
		UI_ArenaServersMenu();
		break;

	case ID_SETUP:
		UI_SetupMenu();
		break;

	case ID_DEMOS:
		UI_DemosMenu();
		break;

	case ID_CINEMATICS:
		UI_CinematicsMenu();
		break;

	case ID_MODS:
		UI_ModsMenu();
		break;

	case ID_TEAMARENA:
		trap_Cvar_Set( "fs_game", "missionpack" );
		trap_Cmd_ExecuteText( EXEC_APPEND, "vid_restart;" );
		break;

	case ID_PLAYER:
		UI_PlayerSettingsMenu();
		break;

	case ID_MODELTYPE:
		Main_ToggleModelType();
		break;

	case ID_EXIT:
		UI_ConfirmMenu( "EXIT GAME?", 0, MainMenu_ExitAction );
		break;
	}
}


/*
===============
MainMenu_Cache
===============
*/
void MainMenu_Cache( void ) {
	s_main.bannerModel = trap_R_RegisterModel( MAIN_BANNER_MODEL );
}


/*
===============
Main_MenuDraw
===============
*/
static void Main_MenuDraw( void ) {
	refdef_t		refdef;
	refEntity_t		ent;
	vec3_t			origin;
	vec3_t			angles;
	float			x, y, w, h;
	qhandle_t		top, mid, bot;
	qhandle_t		ring1, ring2, ring3;

	top = trap_R_RegisterShaderNoMip( "gfx/mainmenu/mainmenu_top.tga" );
	mid = trap_R_RegisterShaderNoMip( "gfx/mainmenu/mainmenu_mid.tga" );
	bot = trap_R_RegisterShaderNoMip( "gfx/mainmenu/mainmenu_bot.tga" );
	ring1 = trap_R_RegisterShaderNoMip( "mainmenu/ring1" );
	ring2 = trap_R_RegisterShaderNoMip( "mainmenu/ring2" );
	ring3 = trap_R_RegisterShaderNoMip( "mainmenu/ring3" );

	// setup the refdef
	memset( &refdef, 0, sizeof( refdef ) );
	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear( refdef.viewaxis );

	x = -35;
	y = 50;
	w = 400;
	h = 400;
	UI_AdjustFrom640( &x, &y, &w, &h );
	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;

	refdef.fov_x = 90;
	refdef.fov_y = 90;
	refdef.time = uis.realtime;

	trap_R_ClearScene();

	origin[0] = 75;
	origin[1] = 0;
	origin[2] = 0;

	VectorClear( angles );
	angles[YAW] = (float)( 360 * ( uis.realtime & 2047 ) ) / 2048.0f;

	memset( &ent, 0, sizeof( ent ) );
	AnglesToAxis( angles, ent.axis );
	ent.hModel = s_main.bannerModel;
	VectorCopy( origin, ent.origin );
	VectorCopy( origin, ent.lightingOrigin );
	ent.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;
	VectorCopy( ent.origin, ent.oldorigin );

	UI_DrawHandlePic( 0, 90, 400, 324, mid );

	trap_R_AddRefEntityToScene( &ent );
	trap_R_RenderScene( &refdef );

	UI_DrawHandlePic( -35, 50, 400, 400, ring1 );
	UI_DrawHandlePic( -35, 50, 400, 400, ring2 );
	UI_DrawHandlePic( -35, 50, 400, 400, ring3 );
	UI_DrawHandlePic( 0, 0, 640, 90, top );
	UI_DrawHandlePic( 0, 415, 640, 65, bot );

	uis.inMainMenu = qtrue;

	// standard menu drawing
	Menu_Draw( &s_main.menu );
}


/*
===============
Main_DrawPlayer
===============
*/
static void Main_DrawPlayer( void *self ) {
	UIE_PlayerInfo_DrawModel( &s_main.model );
}


/*
===============
UI_MainMenu_HasMissionPack
===============
*/
qboolean UI_MainMenu_HasMissionPack( void ) {
	int		numdirs;
	char	dirlist[2048];
	char	*dirptr;
	char	*descptr;
	int		i;
	int		dirlen;

	numdirs = trap_FS_GetFileList( "$modlist", "", dirlist, sizeof( dirlist ) );
	dirptr = dirlist;
	for ( i = 0; i < numdirs; i++ ) {
		dirlen = strlen( dirptr ) + 1;
		descptr = dirptr + dirlen;
		if ( !Q_stricmp( dirptr, "missionpack" ) ) {
			return qtrue;
		}
		dirptr += dirlen + strlen( descptr ) + 1;
	}
	return qfalse;
}


/*
===============
UI_MainMenu

The main menu only comes up when not in a game,
so make sure that the attract loop server is down
and that local cinematics are killed
===============
*/
void UI_MainMenu( void ) {
	int			y;
	int			style;
	float		smallScale;
	qboolean	teamArena = qfalse;

	trap_Cvar_Set( "sv_killserver", "1" );

	if( !uis.demoversion && !ui_cdkeychecked.integer ) {
		char	key[17];

		trap_GetCDKey( key, sizeof(key) );
		if( trap_VerifyCDKey( key, NULL ) == qfalse ) {
			UI_CDKeyMenu();
			return;
		}
	}

	trap_S_StartBackgroundTrack( "music/win.wav", "music/win.wav" );
	trap_Cvar_SetValue( "cl_maxPing", 500 );

	memset( &s_main, 0, sizeof( mainmenu_t ) );

	smallScale = UI_ProportionalSizeScale( UI_SMALLFONT );
	style = UI_CENTER | UI_DROPSHADOW;

	MainMenu_Cache();

	s_main.menu.draw = Main_MenuDraw;
	s_main.menu.fullscreen = qtrue;
	s_main.menu.wrapAround = qtrue;
	s_main.menu.showlogo = qfalse;

	y = 165;
	s_main.recent.generic.type			= MTYPE_PTEXT;
	s_main.recent.generic.flags			= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.recent.generic.x				= 500;
	s_main.recent.generic.y				= y;
	s_main.recent.generic.id			= ID_RECENTSERVERS;
	s_main.recent.generic.callback		= Main_MenuEvent;
	s_main.recent.string				= "RECENT SERVERS";
	s_main.recent.color					= color_white;
	s_main.recent.style					= style;

	s_main.skirmish.generic.type		= MTYPE_PTEXT;
	s_main.skirmish.generic.flags		= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.skirmish.generic.x			= 500;
	s_main.skirmish.generic.y			= y;
	s_main.skirmish.generic.id			= ID_SKIRMISH;
	s_main.skirmish.generic.callback	= Main_MenuEvent;
	s_main.skirmish.string				= "SKIRMISH";
	s_main.skirmish.color				= color_white;
	s_main.skirmish.style				= style;

	y += MAIN_MENU_VERTICAL_SPACING;
	s_main.multiplayer.generic.type		= MTYPE_PTEXT;
	s_main.multiplayer.generic.flags	= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.multiplayer.generic.x		= 500;
	s_main.multiplayer.generic.y		= y;
	s_main.multiplayer.generic.id		= ID_MULTIPLAYER;
	s_main.multiplayer.generic.callback	= Main_MenuEvent;
	s_main.multiplayer.string			= "MULTIPLAYER";
	s_main.multiplayer.color			= color_white;
	s_main.multiplayer.style			= style;

	y += MAIN_MENU_VERTICAL_SPACING;
	s_main.setup.generic.type			= MTYPE_PTEXT;
	s_main.setup.generic.flags			= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.setup.generic.x				= 500;
	s_main.setup.generic.y				= y;
	s_main.setup.generic.id				= ID_SETUP;
	s_main.setup.generic.callback		= Main_MenuEvent;
	s_main.setup.string					= "SETUP";
	s_main.setup.color					= color_white;
	s_main.setup.style					= style | UI_SMALLFONT;

	y += MAIN_MENU_VERTICAL_SPACING * smallScale;
	s_main.demos.generic.type			= MTYPE_PTEXT;
	s_main.demos.generic.flags			= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.demos.generic.x				= 500;
	s_main.demos.generic.y				= y;
	s_main.demos.generic.id				= ID_DEMOS;
	s_main.demos.generic.callback		= Main_MenuEvent;
	s_main.demos.string					= "DEMOS";
	s_main.demos.color					= color_white;
	s_main.demos.style					= style | UI_SMALLFONT;

	y += MAIN_MENU_VERTICAL_SPACING;
	s_main.exit.generic.type			= MTYPE_PTEXT;
	s_main.exit.generic.flags			= QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	s_main.exit.generic.x				= 500;
	s_main.exit.generic.y				= y;
	s_main.exit.generic.id				= ID_EXIT;
	s_main.exit.generic.callback		= Main_MenuEvent;
	s_main.exit.string					= "EXIT";
	s_main.exit.color					= color_white;
	s_main.exit.style					= style;

	s_main.model.bitmap.generic.type		= MTYPE_BITMAP;
	s_main.model.bitmap.generic.flags		= QMF_INACTIVE;
	s_main.model.bitmap.generic.ownerdraw	= Main_DrawPlayer;
	s_main.model.bitmap.generic.x			= 240;
	s_main.model.bitmap.generic.y			= 200;
	s_main.model.bitmap.width				= 160;
	s_main.model.bitmap.height				= 280;

	s_main.uie_name.generic.type			= MTYPE_BITMAP;
	s_main.uie_name.generic.flags			= QMF_INACTIVE | QMF_HIGHLIGHT;
	s_main.uie_name.generic.x				= 570;
	s_main.uie_name.generic.y				= 400;
	s_main.uie_name.width					= 64;
	s_main.uie_name.height					= 16;
	s_main.uie_name.focuspic				= MAIN_UIE_NAME;
	s_main.uie_name.focuscolor				= uie_name_color;

	Menu_AddItem( &s_main.menu, &s_main.uie_name );
	Menu_AddItem( &s_main.menu, &s_main.recent );
	Menu_AddItem( &s_main.menu, &s_main.multiplayer );
	Menu_AddItem( &s_main.menu, &s_main.setup );
	Menu_AddItem( &s_main.menu, &s_main.demos );
	Menu_AddItem( &s_main.menu, &s_main.exit );
	Menu_AddItem( &s_main.menu, &s_main.model.bitmap );

	UIE_PlayerInfo_InitModel( &s_main.model );

	trap_Key_SetCatcher( KEYCATCH_UI );
	uis.menusp = 0;
	UI_PushMenu( &s_main.menu );
	uis.inMainMenu = qtrue;
}
