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

GAME OPTIONS MENU

=======================================================================
*/


#include "ui_local.h"


#define ART_FRAMEL				"menu/art/frame2_l"
#define ART_FRAMER				"menu/art/frame1_r"
#define ART_BACK0				"menu/art/back_0"
#define ART_BACK1				"menu/art/back_1"

#define PREFERENCES_X_POS		400

#define ID_LOADCONFIG			125
#define ID_SAVECONFIG			126

#define ID_CROSSHAIR			127
#define ID_SIMPLEITEMS			128
#define ID_HIGHQUALITYSKY		129
#define ID_EJECTINGBRASS		130
#define ID_WALLMARKS			131
#define ID_DYNAMICLIGHTS		132
#define ID_IDENTIFYTARGET		133
#define ID_SYNCEVERYFRAME		134
#define ID_FORCEMODEL			135
#define ID_DRAWTEAMOVERLAY		136
#define ID_ALLOWDOWNLOAD		137
#define ID_BACK					138
#define ID_AUTOCLOSEBOTMENU		139
#define ID_GIBS					140
#define ID_BLOOD				141
#define ID_DEFERPLAYERS			142
#define ID_DRAWFPS				143
#define ID_DRAWTIMER			144
#define ID_LAGOMETER			145
#define ID_PREDICTITEMS			146
#define ID_SMOOTHCLIENTS		147
#define ID_SHADOWS				148
#define ID_TEAMCHATHEIGHT		149
#define ID_TEAMCHATTIME			150
#define ID_DYNAMICMENU			151
#define ID_FOV					152
#define ID_ZOOMFOV				153
#define ID_AMMOWARNING			154
#define ID_OVERBRIGHT			155
#define ID_DRAWGUN				156

#define ID_TAB_HUD				158
#define ID_TAB_OBJECTS			160
#define ID_TAB_MISC				161
#define ID_TAB_RENDER			162
#define ID_TAB_CONFIG			163

#define ID_STATUSBAR			165
#define ID_OLDFLAGSTATUS		166
#define ID_ENEMYMODEL			167
#define ID_ENEMYHEADMODEL		168
#define ID_TEAMRAILS			169
#define ID_FLAGTRAILS			170
#define ID_TEAMNUMBERS			171
#define ID_COLOREDLIQUIDS		172
#define ID_DRAWTEAMHEALTH		173
#define ID_TRUELIGHTNING		174
#define ID_PREDICTGRAPPLE		175
#define ID_SELECTEMPTY			176
#define ID_PROMODESKINS			177
#define ID_RAILTRAILTYPE		178
#define ID_NOPROJECTILETRAIL	179
#define ID_GRAPPLEMODEL			180
#define ID_ITEMLIGHTS			181
#define ID_TEAMGRAPPLES			182
#define ID_TEAMGRENADES			190
#define ID_TEAMROCKETS			191
#define ID_TEAMLIGHTNING		192
#define ID_TEAMPLASMA			193

#define ID_AUTOSCREENSHOT		195
#define ID_AUTORECORD			196
#define ID_DAMAGEFEEDBACK		199

#define	NUM_CROSSHAIRS			10

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menulist_s			crosshair;
	menuradiobutton_s	identifytarget;
	menulist_s			drawteamoverlay;
	menuradiobutton_s	drawfps;
	menuradiobutton_s	drawtimer;
	menuradiobutton_s	lagometer;
	menuradiobutton_s	drawgun;
	menuradiobutton_s	ammowarning;
	menuradiobutton_s	statusbar;
	menuradiobutton_s	oldflagstatus;
	menuradiobutton_s	teamnumbers;
	menuradiobutton_s	damagefeedback;

	menutext_s			tab_hud;
	menutext_s			tab_render;
	menutext_s			tab_objects;
	menutext_s			tab_misc;
	menutext_s			tab_config;

	menubitmap_s		back;
	qhandle_t			crosshairShader[NUM_CROSSHAIRS];
} prefs_hud_t;

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menuradiobutton_s	highqualitysky;
	menuradiobutton_s	synceveryframe;
	menuradiobutton_s	blood;
	menulist_s			shadows;
	menulist_s			overbright;
	menufield_s			fov;
	menufield_s			zoomfov;
	menuradiobutton_s	coloredliquids;

	menutext_s			tab_hud;
	menutext_s			tab_render;
	menutext_s			tab_objects;
	menutext_s			tab_misc;
	menutext_s			tab_config;

	menubitmap_s		back;
} prefs_render_t;

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menuradiobutton_s	simpleitems;
	menuradiobutton_s	brass;
	menuradiobutton_s	wallmarks;
	menuradiobutton_s	dynamiclights;
	menuradiobutton_s	forcemodel;
	menuradiobutton_s	gibs;
	menuradiobutton_s	deferplayers;
	menutext_s			enemymodel;
	menutext_s			enemyheadmodel;
	menuradiobutton_s	teamrails;
	menuradiobutton_s	teamgrapples;
	menuradiobutton_s	teamrockets;
	menuradiobutton_s	teamgrenades;
	menuradiobutton_s	teamlightning;
	menuradiobutton_s	teamplasma;
	menulist_s			flagtrails;
	menulist_s			grapplemodel;
	menuradiobutton_s	noprojectiletrail;
	menulist_s			railtrail;
	menuradiobutton_s	promodeskins;
	menuradiobutton_s	itemlights;

	menutext_s			tab_hud;
	menutext_s			tab_render;
	menutext_s			tab_objects;
	menutext_s			tab_misc;
	menutext_s			tab_config;

	menubitmap_s		back;
} prefs_objects_t;

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menuradiobutton_s	allowdownload;
	menuradiobutton_s	autoclosebotmenu;
	menuradiobutton_s	predictitems;
	menuradiobutton_s	predictgrapple;
	menuradiobutton_s	smoothclients;
	menuradiobutton_s	dynamicmenu;
	menufield_s			teamChatHeight;
	menufield_s			teamChatTime;
	menuradiobutton_s	drawteamhealth;
	menuradiobutton_s	truelightning;
	menuradiobutton_s	selectempty;
	menuradiobutton_s	autoscreenshot;
	menuradiobutton_s	autorecord;

	menutext_s			tab_hud;
	menutext_s			tab_render;
	menutext_s			tab_objects;
	menutext_s			tab_misc;
	menutext_s			tab_config;

	menubitmap_s		back;
} prefs_misc_t;

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menutext_s			tab_hud;
	menutext_s			tab_render;
	menutext_s			tab_objects;
	menutext_s			tab_misc;
	menutext_s			tab_config;

	menutext_s			loadconfig;
	menutext_s			saveconfig;

	menubitmap_s		back;
} prefs_config_t;

static prefs_hud_t		s_hud;
static prefs_render_t	s_render;
static prefs_objects_t	s_objects;
static prefs_misc_t		s_misc;
static prefs_config_t	s_config;

static const char *overbright_names[] = {
	"0",
	"1",
	"2",
	"3",
	"4",
	"5",
	"6",
	"7",
	0
};

static const char *teamoverlay_names[] = {
	"off",
	"upper right",
	"lower right",
	"lower left",
	0
};

static const char *shadow_names[] = {
	"off",
	"disc",
	"stencil",
	"simple stencil",
	0
};

static const char *flagtrails_names[] = {
	"off",
	"on",
	"except self",
	0
};

static const char *railtrail_names[] = {
	"id Software",
	"Alliance CTF",
	"Threewave",
	0
};

static const char *grapplemodel_names[] = {
	"Classic CTF",
	"Pure CTF",
	"Threewave Q1",
	0
};

static void UI_Preferences_RenderMenu( void );
static void UI_Preferences_ObjectsMenu( void );
static void UI_Preferences_MiscMenu( void );
static void UI_Preferences_ConfigMenu( void );


/*
=================
SetMenuItems
=================
*/
static void Hud_SetMenuItems( void ) {
	s_hud.crosshair.curvalue       = (int)trap_Cvar_VariableValue( "cg_drawCrosshair" ) % NUM_CROSSHAIRS;
	s_hud.identifytarget.curvalue  = trap_Cvar_VariableValue( "cg_drawCrosshairNames" ) != 0;
	s_hud.drawteamoverlay.curvalue = Com_Clamp( 0, 3, trap_Cvar_VariableValue( "cg_drawTeamOverlay" ) );
	s_hud.drawfps.curvalue         = trap_Cvar_VariableValue( "cg_drawFPS" ) != 0;
	s_hud.drawtimer.curvalue       = trap_Cvar_VariableValue( "cg_drawTimer" ) != 0;
	s_hud.lagometer.curvalue       = trap_Cvar_VariableValue( "cg_lagometer" ) != 0;
	s_hud.drawgun.curvalue         = trap_Cvar_VariableValue( "cg_drawgun" ) != 0;
	s_hud.ammowarning.curvalue     = trap_Cvar_VariableValue( "cg_drawAmmoWarning" ) != 0;
	s_hud.statusbar.curvalue       = trap_Cvar_VariableValue( "cg_threewaveStatusBar" ) != 0;
	s_hud.oldflagstatus.curvalue   = trap_Cvar_VariableValue( "cg_oldFlagStatus" ) != 0;
	s_hud.teamnumbers.curvalue     = trap_Cvar_VariableValue( "cg_teamNumbers" ) != 0;
	s_hud.damagefeedback.curvalue  = trap_Cvar_VariableValue( "cg_damageFeedback" ) != 0;
}

static void Render_SetMenuItems( void ) {
	s_render.highqualitysky.curvalue = trap_Cvar_VariableValue( "r_fastsky" ) == 0;
	s_render.synceveryframe.curvalue = trap_Cvar_VariableValue( "r_finish" ) != 0;
	s_render.blood.curvalue          = trap_Cvar_VariableValue( "com_blood" ) != 0;
	s_render.shadows.curvalue        = Com_Clamp( 0, 3, trap_Cvar_VariableValue( "cg_shadows" ) );
	s_render.overbright.curvalue     = Com_Clamp( 0, 7, trap_Cvar_VariableValue( "r_mapOverBrightBits" ) );
	trap_Cvar_VariableStringBuffer( "cg_fov", s_render.fov.field.buffer, 4 );
	trap_Cvar_VariableStringBuffer( "cg_zoomfov", s_render.zoomfov.field.buffer, 4 );
	s_render.coloredliquids.curvalue = trap_Cvar_VariableValue( "cg_coloredliquids" ) != 0;
}

static void Objects_SetMenuItems( void ) {
	s_objects.simpleitems.curvalue       = trap_Cvar_VariableValue( "cg_simpleItems" ) != 0;
	s_objects.brass.curvalue             = trap_Cvar_VariableValue( "cg_brassTime" ) != 0;
	s_objects.wallmarks.curvalue         = trap_Cvar_VariableValue( "cg_marks" ) != 0;
	s_objects.dynamiclights.curvalue     = trap_Cvar_VariableValue( "r_dynamiclight" ) != 0;
	s_objects.forcemodel.curvalue        = trap_Cvar_VariableValue( "cg_forcemodel" ) != 0;
	s_objects.gibs.curvalue              = trap_Cvar_VariableValue( "cg_gibs" ) != 0;
	s_objects.deferplayers.curvalue      = trap_Cvar_VariableValue( "cg_deferPlayers" ) != 0;
	s_objects.teamrails.curvalue         = trap_Cvar_VariableValue( "cg_teamrails" ) != 0;
	s_objects.teamgrapples.curvalue      = trap_Cvar_VariableValue( "cg_teamgrapples" ) != 0;
	s_objects.flagtrails.curvalue        = Com_Clamp( 0, 2, trap_Cvar_VariableValue( "cg_flagtrails" ) );
	s_objects.grapplemodel.curvalue      = Com_Clamp( 0, 2, trap_Cvar_VariableValue( "cg_grapplemodel" ) );
	s_objects.noprojectiletrail.curvalue = trap_Cvar_VariableValue( "cg_noProjectileTrail" ) != 0;
	s_objects.railtrail.curvalue         = Com_Clamp( 0, 2, trap_Cvar_VariableValue( "cg_railTrailType" ) );
	s_objects.promodeskins.curvalue      = trap_Cvar_VariableValue( "cg_usepromodeskins" ) != 0;
	s_objects.itemlights.curvalue        = trap_Cvar_VariableValue( "cg_itemlights" ) != 0;
	s_objects.teamrockets.curvalue       = trap_Cvar_VariableValue( "cg_teamrockets" ) != 0;
	s_objects.teamgrenades.curvalue      = trap_Cvar_VariableValue( "cg_teamgrenades" ) != 0;
	s_objects.teamlightning.curvalue     = trap_Cvar_VariableValue( "cg_teamlightning" ) != 0;
	s_objects.teamplasma.curvalue        = trap_Cvar_VariableValue( "cg_teamplasma" ) != 0;
}

static void Misc_SetMenuItems( void ) {
	s_misc.allowdownload.curvalue    = trap_Cvar_VariableValue( "cl_allowDownload" ) != 0;
	s_misc.autoclosebotmenu.curvalue = trap_Cvar_VariableValue( "uie_autoclosebotmenu" ) != 0;
	s_misc.predictitems.curvalue     = trap_Cvar_VariableValue( "cg_predictItems" ) != 0;
	s_misc.predictgrapple.curvalue   = trap_Cvar_VariableValue( "cg_predictGrapple" ) != 0;
	s_misc.smoothclients.curvalue    = trap_Cvar_VariableValue( "cg_smoothClients" ) != 0;
	s_misc.dynamicmenu.curvalue      = trap_Cvar_VariableValue( "uie_ingame_dynamicmenu" ) != 0;
	trap_Cvar_VariableStringBuffer( "cg_teamChatTime", s_misc.teamChatTime.field.buffer, 6 );
	trap_Cvar_VariableStringBuffer( "cg_teamChatHeight", s_misc.teamChatHeight.field.buffer, 3 );
	s_misc.drawteamhealth.curvalue   = trap_Cvar_VariableValue( "cg_drawTeamHealth" ) != 0;
	s_misc.truelightning.curvalue    = trap_Cvar_VariableValue( "cg_truelightning" ) != 0;
	s_misc.selectempty.curvalue      = trap_Cvar_VariableValue( "cg_selectempty" ) != 0;
	s_misc.autoscreenshot.curvalue   = trap_Cvar_VariableValue( "cg_autoScreenshot" ) != 0;
	s_misc.autorecord.curvalue       = trap_Cvar_VariableValue( "cg_autoRecord" ) != 0;
}


/*
=================
Preferences_TextFieldEvent
=================
*/
static void Preferences_TextFieldEvent( void *ptr, int notification ) {
	if ( notification != QM_LOSTFOCUS ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TEAMCHATTIME:
		if ( atoi( s_misc.teamChatTime.field.buffer ) <= 0 ) {
			Q_strncpyz( s_misc.teamChatTime.field.buffer, "5000", 5 );
		}
		trap_Cvar_Set( "cg_teamChatTime", s_misc.teamChatTime.field.buffer );
		break;

	case ID_TEAMCHATHEIGHT:
		if ( atoi( s_misc.teamChatTime.field.buffer ) <= 2 ) {
			Q_strncpyz( s_misc.teamChatTime.field.buffer, "2", 2 );
		}
		trap_Cvar_Set( "cg_teamChatHeight", s_misc.teamChatHeight.field.buffer );
		break;

	case ID_FOV:
		if ( atoi( s_render.fov.field.buffer ) <= 0 ) {
			Q_strncpyz( s_render.fov.field.buffer, "90", 3 );
		}
		trap_Cvar_Set( "cg_fov", s_render.fov.field.buffer );
		break;

	case ID_ZOOMFOV:
		if ( atoi( s_render.zoomfov.field.buffer ) <= 0 ) {
			Q_strncpyz( s_render.zoomfov.field.buffer, "22", 3 );
		}
		trap_Cvar_Set( "cg_zoomfov", s_render.zoomfov.field.buffer );
		break;

	case ID_ENEMYMODEL:
	case ID_ENEMYHEADMODEL:
		break;
	}
}


/*
=================
Hud_Event
=================
*/
static void Hud_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TAB_HUD:
		break;
	case ID_TAB_RENDER:
		UI_PopMenu();
		UI_Preferences_RenderMenu();
		break;
	case ID_TAB_OBJECTS:
		UI_PopMenu();
		UI_Preferences_ObjectsMenu();
		break;
	case ID_TAB_MISC:
		UI_PopMenu();
		UI_Preferences_MiscMenu();
		break;
	case ID_TAB_CONFIG:
		UI_PopMenu();
		UI_Preferences_ConfigMenu();
		break;

	case ID_CROSSHAIR:
		s_hud.crosshair.curvalue++;
		if ( s_hud.crosshair.curvalue == NUM_CROSSHAIRS ) {
			s_hud.crosshair.curvalue = 0;
		}
		trap_Cvar_SetValue( "cg_drawCrosshair", s_hud.crosshair.curvalue );
		break;
	case ID_IDENTIFYTARGET:
		trap_Cvar_SetValue( "cg_drawCrosshairNames", s_hud.identifytarget.curvalue );
		break;
	case ID_DRAWTEAMOVERLAY:
		trap_Cvar_SetValue( "cg_drawTeamOverlay", s_hud.drawteamoverlay.curvalue );
		break;
	case ID_DRAWFPS:
		trap_Cvar_SetValue( "cg_drawFPS", s_hud.drawfps.curvalue );
		break;
	case ID_DRAWTIMER:
		trap_Cvar_SetValue( "cg_drawTimer", s_hud.drawtimer.curvalue );
		break;
	case ID_AMMOWARNING:
		trap_Cvar_SetValue( "cg_drawAmmoWarning", s_hud.ammowarning.curvalue );
		break;
	case ID_LAGOMETER:
		trap_Cvar_SetValue( "cg_lagometer", s_hud.lagometer.curvalue );
		break;
	case ID_DRAWGUN:
		trap_Cvar_SetValue( "cg_drawgun", s_hud.drawgun.curvalue );
		break;
	case ID_BACK:
		UI_PopMenu();
		break;
	case ID_STATUSBAR:
		trap_Cvar_SetValue( "cg_threewaveStatusBar", s_hud.statusbar.curvalue );
		break;
	case ID_OLDFLAGSTATUS:
		trap_Cvar_SetValue( "cg_oldFlagStatus", s_hud.oldflagstatus.curvalue );
		break;
	case ID_TEAMNUMBERS:
		trap_Cvar_SetValue( "cg_teamNumbers", s_hud.teamnumbers.curvalue );
		break;
	case ID_DAMAGEFEEDBACK:
		trap_Cvar_SetValue( "cg_damageFeedback", s_hud.damagefeedback.curvalue );
		break;
	}
}


/*
=================
Render_Event
=================
*/
static void Render_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TAB_HUD:
		UI_PopMenu();
		UI_PreferencesMenu();
		break;
	case ID_TAB_RENDER:
		break;
	case ID_TAB_OBJECTS:
		UI_PopMenu();
		UI_Preferences_ObjectsMenu();
		break;
	case ID_TAB_CONFIG:
		UI_PopMenu();
		UI_Preferences_ConfigMenu();
		break;
	case ID_TAB_MISC:
		UI_PopMenu();
		UI_Preferences_MiscMenu();
		break;

	case ID_HIGHQUALITYSKY:
		trap_Cvar_SetValue( "r_fastsky", !s_render.highqualitysky.curvalue );
		break;
	case ID_SYNCEVERYFRAME:
		trap_Cvar_SetValue( "r_finish", s_render.synceveryframe.curvalue );
		break;
	case ID_BLOOD:
		trap_Cvar_SetValue( "com_blood", s_render.blood.curvalue );
		break;
	case ID_SHADOWS:
		trap_Cvar_SetValue( "cg_shadows", s_render.shadows.curvalue );
		break;
	case ID_OVERBRIGHT:
		trap_Cvar_SetValue( "r_mapOverBrightBits", s_render.overbright.curvalue );
		break;
	case ID_BACK:
		UI_PopMenu();
		break;
	case ID_COLOREDLIQUIDS:
		trap_Cvar_SetValue( "cg_coloredliquids", s_render.coloredliquids.curvalue );
		break;
	}
}


/*
=================
Objects_Event
=================
*/
static void Objects_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TAB_HUD:
		UI_PopMenu();
		UI_PreferencesMenu();
		break;
	case ID_TAB_RENDER:
		UI_PopMenu();
		UI_Preferences_RenderMenu();
		break;
	case ID_TAB_OBJECTS:
		break;
	case ID_TAB_CONFIG:
		UI_PopMenu();
		UI_Preferences_ConfigMenu();
		break;
	case ID_TAB_MISC:
		UI_PopMenu();
		UI_Preferences_MiscMenu();
		break;

	case ID_SIMPLEITEMS:
		trap_Cvar_SetValue( "cg_simpleItems", s_objects.simpleitems.curvalue );
		break;
	case ID_EJECTINGBRASS:
		if ( s_objects.brass.curvalue )
			trap_Cvar_Reset( "cg_brassTime" );
		else
			trap_Cvar_SetValue( "cg_brassTime", 0 );
		break;
	case ID_WALLMARKS:
		trap_Cvar_SetValue( "cg_marks", s_objects.wallmarks.curvalue );
		break;
	case ID_DYNAMICLIGHTS:
		trap_Cvar_SetValue( "r_dynamiclight", s_objects.dynamiclights.curvalue );
		break;
	case ID_FORCEMODEL:
		trap_Cvar_SetValue( "cg_forcemodel", s_objects.forcemodel.curvalue );
		break;
	case ID_GIBS:
		trap_Cvar_SetValue( "cg_gibs", s_objects.gibs.curvalue );
		break;
	case ID_DEFERPLAYERS:
		trap_Cvar_SetValue( "cg_deferPlayers", s_objects.deferplayers.curvalue );
		break;
	case ID_BACK:
		UI_PopMenu();
		break;
	case ID_TEAMRAILS:
		trap_Cvar_SetValue( "cg_teamrails", s_objects.teamrails.curvalue );
		break;
	case ID_FLAGTRAILS:
		trap_Cvar_SetValue( "cg_flagtrails", s_objects.flagtrails.curvalue );
		break;
	case ID_TEAMGRAPPLES:
		trap_Cvar_SetValue( "cg_teamgrapples", s_objects.teamgrapples.curvalue );
		break;
	case ID_PROMODESKINS:
		trap_Cvar_SetValue( "cg_usepromodeskins", s_objects.promodeskins.curvalue );
		break;
	case ID_RAILTRAILTYPE:
		trap_Cvar_SetValue( "cg_railTrailType", s_objects.railtrail.curvalue );
		break;
	case ID_NOPROJECTILETRAIL:
		trap_Cvar_SetValue( "cg_noProjectileTrail", s_objects.noprojectiletrail.curvalue );
		break;
	case ID_GRAPPLEMODEL:
		trap_Cvar_SetValue( "cg_grapplemodel", s_objects.grapplemodel.curvalue );
		break;
	case ID_ITEMLIGHTS:
		trap_Cvar_SetValue( "cg_itemlights", s_objects.itemlights.curvalue );
		break;
	case ID_TEAMROCKETS:
		trap_Cvar_SetValue( "cg_teamrockets", s_objects.teamrockets.curvalue );
		break;
	case ID_TEAMGRENADES:
		trap_Cvar_SetValue( "cg_teamgrenades", s_objects.teamgrenades.curvalue );
		break;
	case ID_TEAMLIGHTNING:
		trap_Cvar_SetValue( "cg_teamlightning", s_objects.teamlightning.curvalue );
		break;
	case ID_TEAMPLASMA:
		trap_Cvar_SetValue( "cg_teamplasma", s_objects.teamplasma.curvalue );
		break;
	}
}


/*
=================
Misc_Event
=================
*/
static void Misc_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TAB_HUD:
		UI_PopMenu();
		UI_PreferencesMenu();
		break;
	case ID_TAB_RENDER:
		UI_PopMenu();
		UI_Preferences_RenderMenu();
		break;
	case ID_TAB_OBJECTS:
		UI_PopMenu();
		UI_Preferences_ObjectsMenu();
		break;
	case ID_TAB_MISC:
		break;
	case ID_TAB_CONFIG:
		UI_PopMenu();
		UI_Preferences_ConfigMenu();
		break;

	case ID_ALLOWDOWNLOAD:
		trap_Cvar_SetValue( "cl_allowDownload", s_misc.allowdownload.curvalue );
		break;
	case ID_AUTOCLOSEBOTMENU:
		trap_Cvar_SetValue( "uie_autoclosebotmenu", s_misc.autoclosebotmenu.curvalue );
		break;
	case ID_PREDICTITEMS:
		trap_Cvar_SetValue( "cg_predictItems", s_misc.predictitems.curvalue );
		break;
	case ID_PREDICTGRAPPLE:
		trap_Cvar_SetValue( "cg_predictGrapple", s_misc.predictgrapple.curvalue );
		break;
	case ID_SMOOTHCLIENTS:
		trap_Cvar_SetValue( "cg_smoothClients", s_misc.smoothclients.curvalue );
		break;
	case ID_DYNAMICMENU:
		trap_Cvar_SetValue( "uie_ingame_dynamicmenu", s_misc.dynamicmenu.curvalue );
		break;
	case ID_BACK:
		UI_PopMenu();
		break;
	case ID_DRAWTEAMHEALTH:
		trap_Cvar_SetValue( "cg_drawTeamHealth", s_misc.drawteamhealth.curvalue );
		break;
	case ID_TRUELIGHTNING:
		trap_Cvar_SetValue( "cg_truelightning", s_misc.truelightning.curvalue );
		break;
	case ID_SELECTEMPTY:
		trap_Cvar_SetValue( "cg_selectempty", s_misc.selectempty.curvalue );
		break;
	case ID_AUTOSCREENSHOT:
		trap_Cvar_SetValue( "cg_autoScreenshot", s_misc.autoscreenshot.curvalue );
		break;
	case ID_AUTORECORD:
		trap_Cvar_SetValue( "cg_autoRecord", s_misc.autorecord.curvalue );
		break;
	}
}


/*
=================
EnemyModel_Draw
=================
*/
static void EnemyModel_Draw( void *self ) {
	menutext_s	*s;
	float		*color;
	int			x, y;
	int			style;
	qboolean	focus;
	char		buf[64];

	s = (menutext_s *)self;
	x = s->generic.x;
	y =	s->generic.y;

	style = UI_SMALLFONT;
	focus = (s->generic.parent->cursor == s->generic.menuPosition);

	if ( s->generic.flags & QMF_GRAYED )
		color = text_color_disabled;
	else if ( focus )
	{
		color = text_color_highlight;
		style |= UI_PULSE;
	}
	else if ( s->generic.flags & QMF_BLINK )
	{
		color = text_color_highlight;
		style |= UI_BLINK;
	}
	else
		color = text_color_normal;

	if ( focus )
	{
		UI_FillRect( s->generic.left, s->generic.top, s->generic.right-s->generic.left+1, s->generic.bottom-s->generic.top+1, listbar_color );
	}

	UI_DrawString( x - SMALLCHAR_WIDTH, y, s->generic.name, style|UI_RIGHT, color );
	if ( s->generic.id == ID_ENEMYMODEL ) {
		trap_Cvar_VariableStringBuffer( "cg_enemymodel", buf, MAX_QPATH );
		UI_DrawString( x + SMALLCHAR_WIDTH, y, buf, style, color );
	}
	if ( s->generic.id == ID_ENEMYHEADMODEL ) {
		trap_Cvar_VariableStringBuffer( "cg_enemyheadmodel", buf, MAX_QPATH );
		UI_DrawString( x + SMALLCHAR_WIDTH, y, buf, style, color );
	}
}


/*
=================
Crosshair_Draw
=================
*/
static void Crosshair_Draw( void *self ) {
	menulist_s	*s;
	float		*color;
	int			x, y;
	int			style;
	qboolean	focus;

	s = (menulist_s *)self;
	x = s->generic.x;
	y =	s->generic.y;

	style = UI_SMALLFONT;
	focus = (s->generic.parent->cursor == s->generic.menuPosition);

	if ( s->generic.flags & QMF_GRAYED )
		color = text_color_disabled;
	else if ( focus )
	{
		color = text_color_highlight;
		style |= UI_PULSE;
	}
	else if ( s->generic.flags & QMF_BLINK )
	{
		color = text_color_highlight;
		style |= UI_BLINK;
	}
	else
		color = text_color_normal;

	if ( focus )
	{
		// draw cursor
		UI_FillRect( s->generic.left, s->generic.top, s->generic.right-s->generic.left+1, s->generic.bottom-s->generic.top+1, listbar_color ); 
		UI_DrawChar( x, y, 13, UI_CENTER|UI_BLINK|UI_SMALLFONT, color);
	}

	UI_DrawString( x - SMALLCHAR_WIDTH, y, s->generic.name, style|UI_RIGHT, color );
	if( !s->curvalue ) {
		return;
	}
	UI_DrawHandlePic( x + SMALLCHAR_WIDTH, y - 4, 24, 24, s_hud.crosshairShader[s->curvalue] );
}


/*
=================
Preferences_StatusBar
=================
*/
static void Preferences_StatusBar( void *ptr ) {
	const char *text;

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_SYNCEVERYFRAME:
		text = "on = game waits for OpenGL calls to finish";
		break;
	case ID_OVERBRIGHT:
		text = "Map light saturation (default = 2)";
		break;
	case ID_FOV:
		text = "Field of view angle (default = 90)";
		break;
	case ID_ZOOMFOV:
		text = "Zoomed view angle";
		break;
	case ID_SIMPLEITEMS:
		text = "Picture instead of 3d object";
		break;
	case ID_HIGHQUALITYSKY:
		text = "off = no portal view of destination as well";
		break;
	case ID_DRAWTEAMOVERLAY:
		text = "Team specific messages and info";
		break;
	case ID_TEAMCHATHEIGHT:
		text = "Lines of team chat text visible";
		break;
	case ID_TEAMCHATTIME:
		text = "Max time in view (milli-seconds)";
		break;
	case ID_SMOOTHCLIENTS:
		text = "Other players movement predicted";
		break;
	case ID_PREDICTITEMS:
		text = "Item pickup predicted";
		break;
	case ID_PREDICTGRAPPLE:
		text = "Grapple movement is predicted";
		break;
	case ID_DRAWTEAMHEALTH:
		text = "Draw teammates health over crosshair";
		break;
	case ID_TRUELIGHTNING:
		text = "Align lightning shaft to crosshair";
		break;
	default:
		text = " ";
		break;
	}

	if ( text ) {
		UI_DrawString( 320, 416, text, UI_CENTER|UI_SMALLFONT, color_white );
	}
}


/*
=================
Hud_MenuInit
=================
*/
static void Hud_MenuInit( void ) {
	int y;

	memset( &s_hud, 0, sizeof( s_hud ) );
	Preferences_Cache();

	s_hud.menu.wrapAround = qtrue;
	s_hud.menu.fullscreen = qtrue;

	s_hud.banner.generic.type  = MTYPE_BTEXT;
	s_hud.banner.generic.flags = QMF_CENTER_JUSTIFY;
	s_hud.banner.generic.x     = 320;
	s_hud.banner.generic.y     = 16;
	s_hud.banner.string        = "GAME OPTIONS";
	s_hud.banner.color         = color_white;
	s_hud.banner.style         = UI_CENTER;

	s_hud.framel.generic.type  = MTYPE_BITMAP;
	s_hud.framel.generic.name  = ART_FRAMEL;
	s_hud.framel.generic.flags = QMF_INACTIVE;
	s_hud.framel.generic.x     = 0;
	s_hud.framel.generic.y     = 78;
	s_hud.framel.width         = 256;
	s_hud.framel.height        = 329;

	s_hud.framer.generic.type  = MTYPE_BITMAP;
	s_hud.framer.generic.name  = ART_FRAMER;
	s_hud.framer.generic.flags = QMF_INACTIVE;
	s_hud.framer.generic.x     = 376;
	s_hud.framer.generic.y     = 76;
	s_hud.framer.width         = 256;
	s_hud.framer.height        = 334;

	s_hud.tab_hud.generic.type     = MTYPE_PTEXT;
	s_hud.tab_hud.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.tab_hud.generic.id       = ID_TAB_HUD;
	s_hud.tab_hud.generic.callback = Hud_Event;
	s_hud.tab_hud.generic.x        = 190;
	s_hud.tab_hud.generic.y        = 186;
	s_hud.tab_hud.string           = "HUD";
	s_hud.tab_hud.style            = UI_RIGHT;
	s_hud.tab_hud.color            = color_red;

	s_hud.tab_render.generic.type     = MTYPE_PTEXT;
	s_hud.tab_render.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.tab_render.generic.id       = ID_TAB_RENDER;
	s_hud.tab_render.generic.callback = Hud_Event;
	s_hud.tab_render.generic.x        = 190;
	s_hud.tab_render.generic.y        = 213;
	s_hud.tab_render.string           = "RENDER";
	s_hud.tab_render.style            = UI_RIGHT;
	s_hud.tab_render.color            = color_red;

	s_hud.tab_objects.generic.type     = MTYPE_PTEXT;
	s_hud.tab_objects.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.tab_objects.generic.id       = ID_TAB_OBJECTS;
	s_hud.tab_objects.generic.callback = Hud_Event;
	s_hud.tab_objects.generic.x        = 190;
	s_hud.tab_objects.generic.y        = 240;
	s_hud.tab_objects.string           = "OBJECTS";
	s_hud.tab_objects.style            = UI_RIGHT;
	s_hud.tab_objects.color            = color_red;

	s_hud.tab_misc.generic.type     = MTYPE_PTEXT;
	s_hud.tab_misc.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.tab_misc.generic.id       = ID_TAB_MISC;
	s_hud.tab_misc.generic.callback = Hud_Event;
	s_hud.tab_misc.generic.x        = 190;
	s_hud.tab_misc.generic.y        = 267;
	s_hud.tab_misc.string           = "MISC";
	s_hud.tab_misc.style            = UI_RIGHT;
	s_hud.tab_misc.color            = color_red;

	s_hud.tab_config.generic.type     = MTYPE_PTEXT;
	s_hud.tab_config.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.tab_config.generic.id       = ID_TAB_CONFIG;
	s_hud.tab_config.generic.callback = Hud_Event;
	s_hud.tab_config.generic.x        = 190;
	s_hud.tab_config.generic.y        = 294;
	s_hud.tab_config.string           = "CONFIG";
	s_hud.tab_config.style            = UI_RIGHT;
	s_hud.tab_config.color            = color_red;

	y = 144;
	s_hud.crosshair.generic.type      = MTYPE_TEXT;
	s_hud.crosshair.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT|QMF_NODEFAULTINIT|QMF_OWNERDRAW;
	s_hud.crosshair.generic.x         = PREFERENCES_X_POS;
	s_hud.crosshair.generic.y         = y;
	s_hud.crosshair.generic.name      = "Crosshair:";
	s_hud.crosshair.generic.callback  = Hud_Event;
	s_hud.crosshair.generic.ownerdraw = Crosshair_Draw;
	s_hud.crosshair.generic.id        = ID_CROSSHAIR;
	s_hud.crosshair.generic.top       = y - 4;
	s_hud.crosshair.generic.bottom    = y + 20;
	s_hud.crosshair.generic.left      = PREFERENCES_X_POS - ( ( strlen( s_hud.crosshair.generic.name ) + 1 ) * SMALLCHAR_WIDTH );
	s_hud.crosshair.generic.right     = PREFERENCES_X_POS + 48;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.identifytarget.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.identifytarget.generic.name     = "Identify Target:";
	s_hud.identifytarget.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.identifytarget.generic.callback = Hud_Event;
	s_hud.identifytarget.generic.id       = ID_IDENTIFYTARGET;
	s_hud.identifytarget.generic.x        = PREFERENCES_X_POS;
	s_hud.identifytarget.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.drawteamoverlay.generic.type      = MTYPE_SPINCONTROL;
	s_hud.drawteamoverlay.generic.name      = "Draw Team Overlay:";
	s_hud.drawteamoverlay.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.drawteamoverlay.generic.callback  = Hud_Event;
	s_hud.drawteamoverlay.generic.statusbar = Preferences_StatusBar;
	s_hud.drawteamoverlay.generic.id        = ID_DRAWTEAMOVERLAY;
	s_hud.drawteamoverlay.generic.x         = PREFERENCES_X_POS;
	s_hud.drawteamoverlay.generic.y         = y;
	s_hud.drawteamoverlay.itemnames         = teamoverlay_names;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.drawfps.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.drawfps.generic.name     = "Draw FPS:";
	s_hud.drawfps.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.drawfps.generic.callback = Hud_Event;
	s_hud.drawfps.generic.id       = ID_DRAWFPS;
	s_hud.drawfps.generic.x        = PREFERENCES_X_POS;
	s_hud.drawfps.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.drawtimer.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.drawtimer.generic.name     = "Draw Timer:";
	s_hud.drawtimer.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.drawtimer.generic.callback = Hud_Event;
	s_hud.drawtimer.generic.id       = ID_DRAWTIMER;
	s_hud.drawtimer.generic.x        = PREFERENCES_X_POS;
	s_hud.drawtimer.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.lagometer.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.lagometer.generic.name     = "Draw Lagometer:";
	s_hud.lagometer.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.lagometer.generic.callback = Hud_Event;
	s_hud.lagometer.generic.id       = ID_LAGOMETER;
	s_hud.lagometer.generic.x        = PREFERENCES_X_POS;
	s_hud.lagometer.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.ammowarning.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.ammowarning.generic.name     = "Draw Ammo Warning:";
	s_hud.ammowarning.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.ammowarning.generic.callback = Hud_Event;
	s_hud.ammowarning.generic.id       = ID_AMMOWARNING;
	s_hud.ammowarning.generic.x        = PREFERENCES_X_POS;
	s_hud.ammowarning.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.drawgun.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.drawgun.generic.name     = "Draw Gun:";
	s_hud.drawgun.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.drawgun.generic.callback = Hud_Event;
	s_hud.drawgun.generic.id       = ID_DRAWGUN;
	s_hud.drawgun.generic.x        = PREFERENCES_X_POS;
	s_hud.drawgun.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.statusbar.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.statusbar.generic.name     = "Threewave Status Bar:";
	s_hud.statusbar.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.statusbar.generic.callback = Hud_Event;
	s_hud.statusbar.generic.id       = ID_STATUSBAR;
	s_hud.statusbar.generic.x        = PREFERENCES_X_POS;
	s_hud.statusbar.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.oldflagstatus.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.oldflagstatus.generic.name     = "Old Style Flag Status:";
	s_hud.oldflagstatus.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.oldflagstatus.generic.callback = Hud_Event;
	s_hud.oldflagstatus.generic.id       = ID_OLDFLAGSTATUS;
	s_hud.oldflagstatus.generic.x        = PREFERENCES_X_POS;
	s_hud.oldflagstatus.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.teamnumbers.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.teamnumbers.generic.name     = "Draw Team Numbers:";
	s_hud.teamnumbers.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.teamnumbers.generic.callback = Hud_Event;
	s_hud.teamnumbers.generic.id       = ID_TEAMNUMBERS;
	s_hud.teamnumbers.generic.x        = PREFERENCES_X_POS;
	s_hud.teamnumbers.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_hud.damagefeedback.generic.type     = MTYPE_RADIOBUTTON;
	s_hud.damagefeedback.generic.name     = "Damage feedback:";
	s_hud.damagefeedback.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_hud.damagefeedback.generic.callback = Hud_Event;
	s_hud.damagefeedback.generic.id       = ID_DAMAGEFEEDBACK;
	s_hud.damagefeedback.generic.x        = PREFERENCES_X_POS;
	s_hud.damagefeedback.generic.y        = y;

	s_hud.back.generic.type     = MTYPE_BITMAP;
	s_hud.back.generic.name     = ART_BACK0;
	s_hud.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_hud.back.generic.callback = Hud_Event;
	s_hud.back.generic.id       = ID_BACK;
	s_hud.back.generic.x        = 0;
	s_hud.back.generic.y        = 480-64;
	s_hud.back.width            = 128;
	s_hud.back.height           = 64;
	s_hud.back.focuspic         = ART_BACK1;

	Menu_AddItem( &s_hud.menu, &s_hud.banner );
	Menu_AddItem( &s_hud.menu, &s_hud.framel );
	Menu_AddItem( &s_hud.menu, &s_hud.framer );
	Menu_AddItem( &s_hud.menu, &s_hud.tab_hud );
	Menu_AddItem( &s_hud.menu, &s_hud.tab_render );
	Menu_AddItem( &s_hud.menu, &s_hud.tab_objects );
	Menu_AddItem( &s_hud.menu, &s_hud.tab_misc );
	Menu_AddItem( &s_hud.menu, &s_hud.tab_config );

	Menu_AddItem( &s_hud.menu, &s_hud.crosshair );
	Menu_AddItem( &s_hud.menu, &s_hud.identifytarget );
	Menu_AddItem( &s_hud.menu, &s_hud.drawteamoverlay );
	Menu_AddItem( &s_hud.menu, &s_hud.drawfps );
	Menu_AddItem( &s_hud.menu, &s_hud.drawtimer );
	Menu_AddItem( &s_hud.menu, &s_hud.lagometer );
	Menu_AddItem( &s_hud.menu, &s_hud.ammowarning );
	Menu_AddItem( &s_hud.menu, &s_hud.drawgun );
	Menu_AddItem( &s_hud.menu, &s_hud.statusbar );
	Menu_AddItem( &s_hud.menu, &s_hud.oldflagstatus );
	Menu_AddItem( &s_hud.menu, &s_hud.teamnumbers );
	Menu_AddItem( &s_hud.menu, &s_hud.damagefeedback );

	Menu_AddItem( &s_hud.menu, &s_hud.back );

	Hud_SetMenuItems();
}


/*
=================
Render_MenuInit
=================
*/
static void Render_MenuInit( void ) {
	int y;

	memset( &s_render, 0, sizeof( s_render ) );
	Render_Cache();

	s_render.menu.wrapAround = qtrue;
	s_render.menu.fullscreen = qtrue;

	s_render.banner.generic.type  = MTYPE_BTEXT;
	s_render.banner.generic.flags = QMF_CENTER_JUSTIFY;
	s_render.banner.generic.x     = 320;
	s_render.banner.generic.y     = 16;
	s_render.banner.string        = "GAME OPTIONS";
	s_render.banner.color         = color_white;
	s_render.banner.style         = UI_CENTER;

	s_render.framel.generic.type  = MTYPE_BITMAP;
	s_render.framel.generic.name  = ART_FRAMEL;
	s_render.framel.generic.flags = QMF_INACTIVE;
	s_render.framel.generic.x     = 0;
	s_render.framel.generic.y     = 78;
	s_render.framel.width         = 256;
	s_render.framel.height        = 329;

	s_render.framer.generic.type  = MTYPE_BITMAP;
	s_render.framer.generic.name  = ART_FRAMER;
	s_render.framer.generic.flags = QMF_INACTIVE;
	s_render.framer.generic.x     = 376;
	s_render.framer.generic.y     = 76;
	s_render.framer.width         = 256;
	s_render.framer.height        = 334;

	s_render.tab_hud.generic.type     = MTYPE_PTEXT;
	s_render.tab_hud.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.tab_hud.generic.id       = ID_TAB_HUD;
	s_render.tab_hud.generic.callback = Render_Event;
	s_render.tab_hud.generic.x        = 190;
	s_render.tab_hud.generic.y        = 186;
	s_render.tab_hud.string           = "HUD";
	s_render.tab_hud.style            = UI_RIGHT;
	s_render.tab_hud.color            = color_red;

	s_render.tab_render.generic.type     = MTYPE_PTEXT;
	s_render.tab_render.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.tab_render.generic.id       = ID_TAB_RENDER;
	s_render.tab_render.generic.callback = Render_Event;
	s_render.tab_render.generic.x        = 190;
	s_render.tab_render.generic.y        = 213;
	s_render.tab_render.string           = "RENDER";
	s_render.tab_render.style            = UI_RIGHT;
	s_render.tab_render.color            = color_red;

	s_render.tab_objects.generic.type     = MTYPE_PTEXT;
	s_render.tab_objects.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.tab_objects.generic.id       = ID_TAB_OBJECTS;
	s_render.tab_objects.generic.callback = Render_Event;
	s_render.tab_objects.generic.x        = 190;
	s_render.tab_objects.generic.y        = 240;
	s_render.tab_objects.string           = "OBJECTS";
	s_render.tab_objects.style            = UI_RIGHT;
	s_render.tab_objects.color            = color_red;

	s_render.tab_misc.generic.type     = MTYPE_PTEXT;
	s_render.tab_misc.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.tab_misc.generic.id       = ID_TAB_MISC;
	s_render.tab_misc.generic.callback = Render_Event;
	s_render.tab_misc.generic.x        = 190;
	s_render.tab_misc.generic.y        = 267;
	s_render.tab_misc.string           = "MISC";
	s_render.tab_misc.style            = UI_RIGHT;
	s_render.tab_misc.color            = color_red;

	s_render.tab_config.generic.type     = MTYPE_PTEXT;
	s_render.tab_config.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.tab_config.generic.id       = ID_TAB_CONFIG;
	s_render.tab_config.generic.callback = Render_Event;
	s_render.tab_config.generic.x        = 190;
	s_render.tab_config.generic.y        = 294;
	s_render.tab_config.string           = "CONFIG";
	s_render.tab_config.style            = UI_RIGHT;
	s_render.tab_config.color            = color_red;

	y = 176;
	s_render.shadows.generic.type     = MTYPE_SPINCONTROL;
	s_render.shadows.generic.name     = "Shadow type:";
	s_render.shadows.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.shadows.generic.callback = Render_Event;
	s_render.shadows.generic.id       = ID_SHADOWS;
	s_render.shadows.generic.x        = PREFERENCES_X_POS;
	s_render.shadows.generic.y        = y;
	s_render.shadows.itemnames        = shadow_names;

	y += BIGCHAR_HEIGHT + 2;
	s_render.highqualitysky.generic.type      = MTYPE_RADIOBUTTON;
	s_render.highqualitysky.generic.name      = "High Quality Sky:";
	s_render.highqualitysky.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.highqualitysky.generic.callback  = Render_Event;
	s_render.highqualitysky.generic.statusbar = Preferences_StatusBar;
	s_render.highqualitysky.generic.id        = ID_HIGHQUALITYSKY;
	s_render.highqualitysky.generic.x         = PREFERENCES_X_POS;
	s_render.highqualitysky.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_render.overbright.generic.type      = MTYPE_SPINCONTROL;
	s_render.overbright.generic.name      = "Over Bright Bits:";
	s_render.overbright.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.overbright.generic.callback  = Render_Event;
	s_render.overbright.generic.statusbar = Preferences_StatusBar;
	s_render.overbright.generic.id        = ID_OVERBRIGHT;
	s_render.overbright.generic.x         = PREFERENCES_X_POS;
	s_render.overbright.generic.y         = y;
	s_render.overbright.itemnames         = overbright_names;

	y += BIGCHAR_HEIGHT + 2;
	s_render.blood.generic.type     = MTYPE_RADIOBUTTON;
	s_render.blood.generic.name     = "Blood:";
	s_render.blood.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.blood.generic.callback = Render_Event;
	s_render.blood.generic.id       = ID_BLOOD;
	s_render.blood.generic.x        = PREFERENCES_X_POS;
	s_render.blood.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_render.fov.generic.type      = MTYPE_FIELD;
	s_render.fov.generic.name      = "FOV:";
	s_render.fov.generic.id        = ID_FOV;
	s_render.fov.generic.callback  = Preferences_TextFieldEvent;
	s_render.fov.generic.statusbar = Preferences_StatusBar;
	s_render.fov.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT|QMF_NUMBERSONLY;
	s_render.fov.generic.x         = PREFERENCES_X_POS;
	s_render.fov.generic.y         = y;
	s_render.fov.field.widthInChars = 3;
	s_render.fov.field.maxchars     = 3;

	y += BIGCHAR_HEIGHT + 2;
	s_render.zoomfov.generic.type      = MTYPE_FIELD;
	s_render.zoomfov.generic.name      = "Zoom FOV:";
	s_render.zoomfov.generic.id        = ID_ZOOMFOV;
	s_render.zoomfov.generic.callback  = Preferences_TextFieldEvent;
	s_render.zoomfov.generic.statusbar = Preferences_StatusBar;
	s_render.zoomfov.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT|QMF_NUMBERSONLY;
	s_render.zoomfov.generic.x         = PREFERENCES_X_POS;
	s_render.zoomfov.generic.y         = y;
	s_render.zoomfov.field.widthInChars = 3;
	s_render.zoomfov.field.maxchars     = 3;

	y += BIGCHAR_HEIGHT + 2;
	s_render.synceveryframe.generic.type      = MTYPE_RADIOBUTTON;
	s_render.synceveryframe.generic.name      = "Sync Every Frame:";
	s_render.synceveryframe.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.synceveryframe.generic.callback  = Render_Event;
	s_render.synceveryframe.generic.id        = ID_SYNCEVERYFRAME;
	s_render.synceveryframe.generic.x         = PREFERENCES_X_POS;
	s_render.synceveryframe.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_render.coloredliquids.generic.type     = MTYPE_RADIOBUTTON;
	s_render.coloredliquids.generic.name     = "Colored Liquids:";
	s_render.coloredliquids.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_render.coloredliquids.generic.callback = Render_Event;
	s_render.coloredliquids.generic.id       = ID_COLOREDLIQUIDS;
	s_render.coloredliquids.generic.x        = PREFERENCES_X_POS;
	s_render.coloredliquids.generic.y        = y;

	s_render.back.generic.type     = MTYPE_BITMAP;
	s_render.back.generic.name     = ART_BACK0;
	s_render.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_render.back.generic.callback = Render_Event;
	s_render.back.generic.id       = ID_BACK;
	s_render.back.generic.x        = 0;
	s_render.back.generic.y        = 480-64;
	s_render.back.width            = 128;
	s_render.back.height           = 64;
	s_render.back.focuspic         = ART_BACK1;

	Menu_AddItem( &s_render.menu, &s_render.banner );
	Menu_AddItem( &s_render.menu, &s_render.framel );
	Menu_AddItem( &s_render.menu, &s_render.framer );
	Menu_AddItem( &s_render.menu, &s_render.tab_hud );
	Menu_AddItem( &s_render.menu, &s_render.tab_render );
	Menu_AddItem( &s_render.menu, &s_render.tab_objects );
	Menu_AddItem( &s_render.menu, &s_render.tab_misc );
	Menu_AddItem( &s_render.menu, &s_render.tab_config );

	Menu_AddItem( &s_render.menu, &s_render.shadows );
	Menu_AddItem( &s_render.menu, &s_render.highqualitysky );
	Menu_AddItem( &s_render.menu, &s_render.overbright );
	Menu_AddItem( &s_render.menu, &s_render.blood );
	Menu_AddItem( &s_render.menu, &s_render.synceveryframe );
	Menu_AddItem( &s_render.menu, &s_render.fov );
	Menu_AddItem( &s_render.menu, &s_render.zoomfov );
	Menu_AddItem( &s_render.menu, &s_render.coloredliquids );

	Menu_AddItem( &s_render.menu, &s_render.back );

	Render_SetMenuItems();
}


/*
=================
Objects_MenuInit
=================
*/
static void Objects_MenuInit( void ) {
	int y;

	memset( &s_objects, 0, sizeof( s_objects ) );
	Objects_Cache();

	s_objects.menu.wrapAround = qtrue;
	s_objects.menu.fullscreen = qtrue;

	s_objects.banner.generic.type  = MTYPE_BTEXT;
	s_objects.banner.generic.flags = QMF_CENTER_JUSTIFY;
	s_objects.banner.generic.x     = 320;
	s_objects.banner.generic.y     = 16;
	s_objects.banner.string        = "GAME OPTIONS";
	s_objects.banner.color         = color_white;
	s_objects.banner.style         = UI_CENTER;

	s_objects.framel.generic.type  = MTYPE_BITMAP;
	s_objects.framel.generic.name  = ART_FRAMEL;
	s_objects.framel.generic.flags = QMF_INACTIVE;
	s_objects.framel.generic.x     = 0;
	s_objects.framel.generic.y     = 78;
	s_objects.framel.width         = 256;
	s_objects.framel.height        = 329;

	s_objects.framer.generic.type  = MTYPE_BITMAP;
	s_objects.framer.generic.name  = ART_FRAMER;
	s_objects.framer.generic.flags = QMF_INACTIVE;
	s_objects.framer.generic.x     = 376;
	s_objects.framer.generic.y     = 76;
	s_objects.framer.width         = 256;
	s_objects.framer.height        = 334;

	s_objects.tab_hud.generic.type     = MTYPE_PTEXT;
	s_objects.tab_hud.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.tab_hud.generic.id       = ID_TAB_HUD;
	s_objects.tab_hud.generic.callback = Objects_Event;
	s_objects.tab_hud.generic.x        = 190;
	s_objects.tab_hud.generic.y        = 186;
	s_objects.tab_hud.string           = "HUD";
	s_objects.tab_hud.style            = UI_RIGHT;
	s_objects.tab_hud.color            = color_red;

	s_objects.tab_render.generic.type     = MTYPE_PTEXT;
	s_objects.tab_render.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.tab_render.generic.id       = ID_TAB_RENDER;
	s_objects.tab_render.generic.callback = Objects_Event;
	s_objects.tab_render.generic.x        = 190;
	s_objects.tab_render.generic.y        = 213;
	s_objects.tab_render.string           = "RENDER";
	s_objects.tab_render.style            = UI_RIGHT;
	s_objects.tab_render.color            = color_red;

	s_objects.tab_objects.generic.type     = MTYPE_PTEXT;
	s_objects.tab_objects.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.tab_objects.generic.id       = ID_TAB_OBJECTS;
	s_objects.tab_objects.generic.callback = Objects_Event;
	s_objects.tab_objects.generic.x        = 190;
	s_objects.tab_objects.generic.y        = 240;
	s_objects.tab_objects.string           = "OBJECTS";
	s_objects.tab_objects.style            = UI_RIGHT;
	s_objects.tab_objects.color            = color_red;

	s_objects.tab_misc.generic.type     = MTYPE_PTEXT;
	s_objects.tab_misc.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.tab_misc.generic.id       = ID_TAB_MISC;
	s_objects.tab_misc.generic.callback = Objects_Event;
	s_objects.tab_misc.generic.x        = 190;
	s_objects.tab_misc.generic.y        = 267;
	s_objects.tab_misc.string           = "MISC";
	s_objects.tab_misc.style            = UI_RIGHT;
	s_objects.tab_misc.color            = color_red;

	s_objects.tab_config.generic.type     = MTYPE_PTEXT;
	s_objects.tab_config.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.tab_config.generic.id       = ID_TAB_CONFIG;
	s_objects.tab_config.generic.callback = Objects_Event;
	s_objects.tab_config.generic.x        = 190;
	s_objects.tab_config.generic.y        = 294;
	s_objects.tab_config.string           = "CONFIG";
	s_objects.tab_config.style            = UI_RIGHT;
	s_objects.tab_config.color            = color_red;

	y = 96;
	s_objects.simpleitems.generic.type      = MTYPE_RADIOBUTTON;
	s_objects.simpleitems.generic.name      = "Simple Items:";
	s_objects.simpleitems.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.simpleitems.generic.callback  = Objects_Event;
	s_objects.simpleitems.generic.statusbar = Preferences_StatusBar;
	s_objects.simpleitems.generic.id        = ID_SIMPLEITEMS;
	s_objects.simpleitems.generic.x         = PREFERENCES_X_POS;
	s_objects.simpleitems.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.wallmarks.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.wallmarks.generic.name     = "Marks on Walls:";
	s_objects.wallmarks.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.wallmarks.generic.callback = Objects_Event;
	s_objects.wallmarks.generic.id       = ID_WALLMARKS;
	s_objects.wallmarks.generic.x        = PREFERENCES_X_POS;
	s_objects.wallmarks.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.brass.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.brass.generic.name     = "Ejecting Brass:";
	s_objects.brass.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.brass.generic.callback = Objects_Event;
	s_objects.brass.generic.id       = ID_EJECTINGBRASS;
	s_objects.brass.generic.x        = PREFERENCES_X_POS;
	s_objects.brass.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.dynamiclights.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.dynamiclights.generic.name     = "Dynamic Lights:";
	s_objects.dynamiclights.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.dynamiclights.generic.callback = Objects_Event;
	s_objects.dynamiclights.generic.id       = ID_DYNAMICLIGHTS;
	s_objects.dynamiclights.generic.x        = PREFERENCES_X_POS;
	s_objects.dynamiclights.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.itemlights.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.itemlights.generic.name     = "Item Dynamic Lights:";
	s_objects.itemlights.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.itemlights.generic.callback = Objects_Event;
	s_objects.itemlights.generic.id       = ID_ITEMLIGHTS;
	s_objects.itemlights.generic.x        = PREFERENCES_X_POS;
	s_objects.itemlights.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.gibs.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.gibs.generic.name     = "Body Gibs:";
	s_objects.gibs.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.gibs.generic.callback = Objects_Event;
	s_objects.gibs.generic.id       = ID_GIBS;
	s_objects.gibs.generic.x        = PREFERENCES_X_POS;
	s_objects.gibs.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.forcemodel.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.forcemodel.generic.name     = "Force Player Models:";
	s_objects.forcemodel.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.forcemodel.generic.callback = Objects_Event;
	s_objects.forcemodel.generic.id       = ID_FORCEMODEL;
	s_objects.forcemodel.generic.x        = PREFERENCES_X_POS;
	s_objects.forcemodel.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.deferplayers.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.deferplayers.generic.name     = "Defer model loading:";
	s_objects.deferplayers.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.deferplayers.generic.callback = Objects_Event;
	s_objects.deferplayers.generic.id       = ID_DEFERPLAYERS;
	s_objects.deferplayers.generic.x        = PREFERENCES_X_POS;
	s_objects.deferplayers.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamrails.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamrails.generic.name     = "Team Colored Rails:";
	s_objects.teamrails.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamrails.generic.callback = Objects_Event;
	s_objects.teamrails.generic.id       = ID_TEAMRAILS;
	s_objects.teamrails.generic.x        = PREFERENCES_X_POS;
	s_objects.teamrails.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamgrapples.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamgrapples.generic.name     = "Team Colored Grapples:";
	s_objects.teamgrapples.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamgrapples.generic.callback = Objects_Event;
	s_objects.teamgrapples.generic.id       = ID_TEAMGRAPPLES;
	s_objects.teamgrapples.generic.x        = PREFERENCES_X_POS;
	s_objects.teamgrapples.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamrockets.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamrockets.generic.name     = "Team Colored Rockets:";
	s_objects.teamrockets.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamrockets.generic.callback = Objects_Event;
	s_objects.teamrockets.generic.id       = ID_TEAMROCKETS;
	s_objects.teamrockets.generic.x        = PREFERENCES_X_POS;
	s_objects.teamrockets.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamgrenades.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamgrenades.generic.name     = "Team Colored Grenades:";
	s_objects.teamgrenades.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamgrenades.generic.callback = Objects_Event;
	s_objects.teamgrenades.generic.id       = ID_TEAMGRENADES;
	s_objects.teamgrenades.generic.x        = PREFERENCES_X_POS;
	s_objects.teamgrenades.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamlightning.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamlightning.generic.name     = "Team Colored Lightning:";
	s_objects.teamlightning.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamlightning.generic.callback = Objects_Event;
	s_objects.teamlightning.generic.id       = ID_TEAMLIGHTNING;
	s_objects.teamlightning.generic.x        = PREFERENCES_X_POS;
	s_objects.teamlightning.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.teamplasma.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.teamplasma.generic.name     = "Team Colored Plasma:";
	s_objects.teamplasma.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.teamplasma.generic.callback = Objects_Event;
	s_objects.teamplasma.generic.id       = ID_TEAMPLASMA;
	s_objects.teamplasma.generic.x        = PREFERENCES_X_POS;
	s_objects.teamplasma.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.flagtrails.generic.type     = MTYPE_SPINCONTROL;
	s_objects.flagtrails.generic.name     = "FC Flag Trails:";
	s_objects.flagtrails.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.flagtrails.generic.callback = Objects_Event;
	s_objects.flagtrails.generic.id       = ID_FLAGTRAILS;
	s_objects.flagtrails.generic.x        = PREFERENCES_X_POS;
	s_objects.flagtrails.generic.y        = y;
	s_objects.flagtrails.itemnames        = flagtrails_names;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.railtrail.generic.type     = MTYPE_SPINCONTROL;
	s_objects.railtrail.generic.name     = "Railgun trail:";
	s_objects.railtrail.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.railtrail.generic.callback = Objects_Event;
	s_objects.railtrail.generic.id       = ID_RAILTRAILTYPE;
	s_objects.railtrail.generic.x        = PREFERENCES_X_POS;
	s_objects.railtrail.generic.y        = y;
	s_objects.railtrail.itemnames        = railtrail_names;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.noprojectiletrail.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.noprojectiletrail.generic.name     = "Disable projectile trails:";
	s_objects.noprojectiletrail.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.noprojectiletrail.generic.callback = Objects_Event;
	s_objects.noprojectiletrail.generic.id       = ID_NOPROJECTILETRAIL;
	s_objects.noprojectiletrail.generic.x        = PREFERENCES_X_POS;
	s_objects.noprojectiletrail.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.promodeskins.generic.type     = MTYPE_RADIOBUTTON;
	s_objects.promodeskins.generic.name     = "Use Promode Skins:";
	s_objects.promodeskins.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.promodeskins.generic.callback = Objects_Event;
	s_objects.promodeskins.generic.id       = ID_PROMODESKINS;
	s_objects.promodeskins.generic.x        = PREFERENCES_X_POS;
	s_objects.promodeskins.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_objects.grapplemodel.generic.type     = MTYPE_SPINCONTROL;
	s_objects.grapplemodel.generic.name     = "Grappling hook:";
	s_objects.grapplemodel.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_objects.grapplemodel.generic.callback = Objects_Event;
	s_objects.grapplemodel.generic.id       = ID_GRAPPLEMODEL;
	s_objects.grapplemodel.generic.x        = PREFERENCES_X_POS;
	s_objects.grapplemodel.generic.y        = y;
	s_objects.grapplemodel.itemnames        = grapplemodel_names;

	s_objects.back.generic.type     = MTYPE_BITMAP;
	s_objects.back.generic.name     = ART_BACK0;
	s_objects.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_objects.back.generic.callback = Objects_Event;
	s_objects.back.generic.id       = ID_BACK;
	s_objects.back.generic.x        = 0;
	s_objects.back.generic.y        = 480-64;
	s_objects.back.width            = 128;
	s_objects.back.height           = 64;
	s_objects.back.focuspic         = ART_BACK1;

	Menu_AddItem( &s_objects.menu, &s_objects.banner );
	Menu_AddItem( &s_objects.menu, &s_objects.framel );
	Menu_AddItem( &s_objects.menu, &s_objects.framer );
	Menu_AddItem( &s_objects.menu, &s_objects.tab_hud );
	Menu_AddItem( &s_objects.menu, &s_objects.tab_render );
	Menu_AddItem( &s_objects.menu, &s_objects.tab_objects );
	Menu_AddItem( &s_objects.menu, &s_objects.tab_misc );
	Menu_AddItem( &s_objects.menu, &s_objects.tab_config );

	Menu_AddItem( &s_objects.menu, &s_objects.simpleitems );
	Menu_AddItem( &s_objects.menu, &s_objects.wallmarks );
	Menu_AddItem( &s_objects.menu, &s_objects.brass );
	Menu_AddItem( &s_objects.menu, &s_objects.dynamiclights );
	Menu_AddItem( &s_objects.menu, &s_objects.itemlights );
	Menu_AddItem( &s_objects.menu, &s_objects.gibs );
	Menu_AddItem( &s_objects.menu, &s_objects.forcemodel );
	Menu_AddItem( &s_objects.menu, &s_objects.deferplayers );
	Menu_AddItem( &s_objects.menu, &s_objects.teamrails );
	Menu_AddItem( &s_objects.menu, &s_objects.teamgrapples );
	Menu_AddItem( &s_objects.menu, &s_objects.teamrockets );
	Menu_AddItem( &s_objects.menu, &s_objects.teamgrenades );
	Menu_AddItem( &s_objects.menu, &s_objects.teamlightning );
	Menu_AddItem( &s_objects.menu, &s_objects.teamplasma );
	Menu_AddItem( &s_objects.menu, &s_objects.flagtrails );
	Menu_AddItem( &s_objects.menu, &s_objects.railtrail );
	Menu_AddItem( &s_objects.menu, &s_objects.noprojectiletrail );
	Menu_AddItem( &s_objects.menu, &s_objects.promodeskins );
	Menu_AddItem( &s_objects.menu, &s_objects.grapplemodel );

	Menu_AddItem( &s_objects.menu, &s_objects.back );

	Objects_SetMenuItems();
}


/*
=================
Misc_MenuInit
=================
*/
static void Misc_MenuInit( void ) {
	int y;

	memset( &s_misc, 0, sizeof( s_misc ) );
	Misc_Cache();

	s_misc.menu.wrapAround = qtrue;
	s_misc.menu.fullscreen = qtrue;

	s_misc.banner.generic.type  = MTYPE_BTEXT;
	s_misc.banner.generic.flags = QMF_CENTER_JUSTIFY;
	s_misc.banner.generic.x     = 320;
	s_misc.banner.generic.y     = 16;
	s_misc.banner.string        = "GAME OPTIONS";
	s_misc.banner.color         = color_white;
	s_misc.banner.style         = UI_CENTER;

	s_misc.framel.generic.type  = MTYPE_BITMAP;
	s_misc.framel.generic.name  = ART_FRAMEL;
	s_misc.framel.generic.flags = QMF_INACTIVE;
	s_misc.framel.generic.x     = 0;
	s_misc.framel.generic.y     = 78;
	s_misc.framel.width         = 256;
	s_misc.framel.height        = 329;

	s_misc.framer.generic.type  = MTYPE_BITMAP;
	s_misc.framer.generic.name  = ART_FRAMER;
	s_misc.framer.generic.flags = QMF_INACTIVE;
	s_misc.framer.generic.x     = 376;
	s_misc.framer.generic.y     = 76;
	s_misc.framer.width         = 256;
	s_misc.framer.height        = 334;

	s_misc.tab_hud.generic.type     = MTYPE_PTEXT;
	s_misc.tab_hud.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.tab_hud.generic.id       = ID_TAB_HUD;
	s_misc.tab_hud.generic.callback = Misc_Event;
	s_misc.tab_hud.generic.x        = 190;
	s_misc.tab_hud.generic.y        = 186;
	s_misc.tab_hud.string           = "HUD";
	s_misc.tab_hud.style            = UI_RIGHT;
	s_misc.tab_hud.color            = color_red;

	s_misc.tab_render.generic.type     = MTYPE_PTEXT;
	s_misc.tab_render.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.tab_render.generic.id       = ID_TAB_RENDER;
	s_misc.tab_render.generic.callback = Misc_Event;
	s_misc.tab_render.generic.x        = 190;
	s_misc.tab_render.generic.y        = 213;
	s_misc.tab_render.string           = "RENDER";
	s_misc.tab_render.style            = UI_RIGHT;
	s_misc.tab_render.color            = color_red;

	s_misc.tab_objects.generic.type     = MTYPE_PTEXT;
	s_misc.tab_objects.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.tab_objects.generic.id       = ID_TAB_OBJECTS;
	s_misc.tab_objects.generic.callback = Misc_Event;
	s_misc.tab_objects.generic.x        = 190;
	s_misc.tab_objects.generic.y        = 240;
	s_misc.tab_objects.string           = "OBJECTS";
	s_misc.tab_objects.style            = UI_RIGHT;
	s_misc.tab_objects.color            = color_red;

	s_misc.tab_misc.generic.type     = MTYPE_PTEXT;
	s_misc.tab_misc.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.tab_misc.generic.id       = ID_TAB_MISC;
	s_misc.tab_misc.generic.callback = Misc_Event;
	s_misc.tab_misc.generic.x        = 190;
	s_misc.tab_misc.generic.y        = 267;
	s_misc.tab_misc.string           = "MISC";
	s_misc.tab_misc.style            = UI_RIGHT;
	s_misc.tab_misc.color            = color_red;

	s_misc.tab_config.generic.type     = MTYPE_PTEXT;
	s_misc.tab_config.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.tab_config.generic.id       = ID_TAB_CONFIG;
	s_misc.tab_config.generic.callback = Misc_Event;
	s_misc.tab_config.generic.x        = 190;
	s_misc.tab_config.generic.y        = 294;
	s_misc.tab_config.string           = "CONFIG";
	s_misc.tab_config.style            = UI_RIGHT;
	s_misc.tab_config.color            = color_red;

	y = 144;
	s_misc.teamChatHeight.generic.type       = MTYPE_FIELD;
	s_misc.teamChatHeight.generic.name       = "Team Chat Height:";
	s_misc.teamChatHeight.generic.id         = ID_TEAMCHATHEIGHT;
	s_misc.teamChatHeight.generic.callback   = Preferences_TextFieldEvent;
	s_misc.teamChatHeight.generic.statusbar  = Preferences_StatusBar;
	s_misc.teamChatHeight.generic.flags      = QMF_PULSEIFFOCUS|QMF_SMALLFONT|QMF_NUMBERSONLY;
	s_misc.teamChatHeight.generic.x          = PREFERENCES_X_POS;
	s_misc.teamChatHeight.generic.y          = y;
	s_misc.teamChatHeight.field.widthInChars = 2;
	s_misc.teamChatHeight.field.maxchars     = 2;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.teamChatTime.generic.type       = MTYPE_FIELD;
	s_misc.teamChatTime.generic.name       = "Team Chat Time:";
	s_misc.teamChatTime.generic.id         = ID_TEAMCHATTIME;
	s_misc.teamChatTime.generic.callback   = Preferences_TextFieldEvent;
	s_misc.teamChatTime.generic.statusbar  = Preferences_StatusBar;
	s_misc.teamChatTime.generic.flags      = QMF_PULSEIFFOCUS|QMF_SMALLFONT|QMF_NUMBERSONLY;
	s_misc.teamChatTime.generic.x          = PREFERENCES_X_POS;
	s_misc.teamChatTime.generic.y          = y;
	s_misc.teamChatTime.field.widthInChars = 5;
	s_misc.teamChatTime.field.maxchars     = 5;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.smoothclients.generic.type      = MTYPE_RADIOBUTTON;
	s_misc.smoothclients.generic.name      = "Smooth Clients:";
	s_misc.smoothclients.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.smoothclients.generic.callback  = Misc_Event;
	s_misc.smoothclients.generic.statusbar = Preferences_StatusBar;
	s_misc.smoothclients.generic.id        = ID_SMOOTHCLIENTS;
	s_misc.smoothclients.generic.x         = PREFERENCES_X_POS;
	s_misc.smoothclients.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.allowdownload.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.allowdownload.generic.name     = "Automatic Downloading:";
	s_misc.allowdownload.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.allowdownload.generic.callback = Misc_Event;
	s_misc.allowdownload.generic.id       = ID_ALLOWDOWNLOAD;
	s_misc.allowdownload.generic.x        = PREFERENCES_X_POS;
	s_misc.allowdownload.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.autoclosebotmenu.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.autoclosebotmenu.generic.name     = "AutoClose Bot Menu:";
	s_misc.autoclosebotmenu.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.autoclosebotmenu.generic.callback = Misc_Event;
	s_misc.autoclosebotmenu.generic.id       = ID_AUTOCLOSEBOTMENU;
	s_misc.autoclosebotmenu.generic.x        = PREFERENCES_X_POS;
	s_misc.autoclosebotmenu.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.dynamicmenu.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.dynamicmenu.generic.name     = "Dynamic Escape Menu:";
	s_misc.dynamicmenu.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.dynamicmenu.generic.callback = Misc_Event;
	s_misc.dynamicmenu.generic.id       = ID_DYNAMICMENU;
	s_misc.dynamicmenu.generic.x        = PREFERENCES_X_POS;
	s_misc.dynamicmenu.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.predictitems.generic.type      = MTYPE_RADIOBUTTON;
	s_misc.predictitems.generic.name      = "Predict Items:";
	s_misc.predictitems.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.predictitems.generic.callback  = Misc_Event;
	s_misc.predictitems.generic.statusbar = Preferences_StatusBar;
	s_misc.predictitems.generic.id        = ID_PREDICTITEMS;
	s_misc.predictitems.generic.x         = PREFERENCES_X_POS;
	s_misc.predictitems.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.predictgrapple.generic.type      = MTYPE_RADIOBUTTON;
	s_misc.predictgrapple.generic.name      = "Predict Grapple:";
	s_misc.predictgrapple.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.predictgrapple.generic.callback  = Misc_Event;
	s_misc.predictgrapple.generic.statusbar = Preferences_StatusBar;
	s_misc.predictgrapple.generic.id        = ID_PREDICTGRAPPLE;
	s_misc.predictgrapple.generic.x         = PREFERENCES_X_POS;
	s_misc.predictgrapple.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.drawteamhealth.generic.type      = MTYPE_RADIOBUTTON;
	s_misc.drawteamhealth.generic.name      = "Draw Team Health:";
	s_misc.drawteamhealth.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.drawteamhealth.generic.callback  = Misc_Event;
	s_misc.drawteamhealth.generic.statusbar = Preferences_StatusBar;
	s_misc.drawteamhealth.generic.id        = ID_DRAWTEAMHEALTH;
	s_misc.drawteamhealth.generic.x         = PREFERENCES_X_POS;
	s_misc.drawteamhealth.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.truelightning.generic.type      = MTYPE_RADIOBUTTON;
	s_misc.truelightning.generic.name      = "True Lightning:";
	s_misc.truelightning.generic.flags     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.truelightning.generic.callback  = Misc_Event;
	s_misc.truelightning.generic.statusbar = Preferences_StatusBar;
	s_misc.truelightning.generic.id        = ID_TRUELIGHTNING;
	s_misc.truelightning.generic.x         = PREFERENCES_X_POS;
	s_misc.truelightning.generic.y         = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.selectempty.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.selectempty.generic.name     = "Select empty weapons:";
	s_misc.selectempty.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.selectempty.generic.callback = Misc_Event;
	s_misc.selectempty.generic.id       = ID_SELECTEMPTY;
	s_misc.selectempty.generic.x        = PREFERENCES_X_POS;
	s_misc.selectempty.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.autoscreenshot.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.autoscreenshot.generic.name     = "Auto screenshot:";
	s_misc.autoscreenshot.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.autoscreenshot.generic.callback = Misc_Event;
	s_misc.autoscreenshot.generic.id       = ID_AUTOSCREENSHOT;
	s_misc.autoscreenshot.generic.x        = PREFERENCES_X_POS;
	s_misc.autoscreenshot.generic.y        = y;

	y += BIGCHAR_HEIGHT + 2;
	s_misc.autorecord.generic.type     = MTYPE_RADIOBUTTON;
	s_misc.autorecord.generic.name     = "Auto record matches:";
	s_misc.autorecord.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	s_misc.autorecord.generic.callback = Misc_Event;
	s_misc.autorecord.generic.id       = ID_AUTORECORD;
	s_misc.autorecord.generic.x        = PREFERENCES_X_POS;
	s_misc.autorecord.generic.y        = y;

	s_misc.back.generic.type     = MTYPE_BITMAP;
	s_misc.back.generic.name     = ART_BACK0;
	s_misc.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_misc.back.generic.callback = Misc_Event;
	s_misc.back.generic.id       = ID_BACK;
	s_misc.back.generic.x        = 0;
	s_misc.back.generic.y        = 480-64;
	s_misc.back.width            = 128;
	s_misc.back.height           = 64;
	s_misc.back.focuspic         = ART_BACK1;

	Menu_AddItem( &s_misc.menu, &s_misc.banner );
	Menu_AddItem( &s_misc.menu, &s_misc.framel );
	Menu_AddItem( &s_misc.menu, &s_misc.framer );
	Menu_AddItem( &s_misc.menu, &s_misc.tab_hud );
	Menu_AddItem( &s_misc.menu, &s_misc.tab_render );
	Menu_AddItem( &s_misc.menu, &s_misc.tab_objects );
	Menu_AddItem( &s_misc.menu, &s_misc.tab_misc );
	Menu_AddItem( &s_misc.menu, &s_misc.tab_config );

	Menu_AddItem( &s_misc.menu, &s_misc.teamChatHeight );
	Menu_AddItem( &s_misc.menu, &s_misc.teamChatTime );
	Menu_AddItem( &s_misc.menu, &s_misc.smoothclients );
	Menu_AddItem( &s_misc.menu, &s_misc.allowdownload );
	Menu_AddItem( &s_misc.menu, &s_misc.autoclosebotmenu );
	Menu_AddItem( &s_misc.menu, &s_misc.dynamicmenu );
	Menu_AddItem( &s_misc.menu, &s_misc.predictitems );
	Menu_AddItem( &s_misc.menu, &s_misc.predictgrapple );
	Menu_AddItem( &s_misc.menu, &s_misc.drawteamhealth );
	Menu_AddItem( &s_misc.menu, &s_misc.truelightning );
	Menu_AddItem( &s_misc.menu, &s_misc.selectempty );
	Menu_AddItem( &s_misc.menu, &s_misc.autoscreenshot );
	Menu_AddItem( &s_misc.menu, &s_misc.autorecord );

	Menu_AddItem( &s_misc.menu, &s_misc.back );

	Misc_SetMenuItems();
}


/*
=================
Config_Cache
=================
*/
static void Config_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
}


/*
=================
Config_Event
=================
*/
static void Config_Event( void *ptr, int notification ) {
	if ( notification != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_TAB_HUD:
		UI_PopMenu();
		UI_PreferencesMenu();
		break;
	case ID_TAB_RENDER:
		UI_PopMenu();
		UI_Preferences_RenderMenu();
		break;
	case ID_TAB_OBJECTS:
		UI_PopMenu();
		UI_Preferences_ObjectsMenu();
		break;
	case ID_TAB_MISC:
		UI_PopMenu();
		UI_Preferences_MiscMenu();
		break;
	case ID_TAB_CONFIG:
		break;

	case ID_LOADCONFIG:
		UI_LoadConfigMenu();
		break;
	case ID_SAVECONFIG:
		UI_SaveConfigMenu();
		break;
	}
}


/*
=================
Config_MenuInit
=================
*/
static void Config_MenuInit( void ) {
	int y;
	int flags;

	flags = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS;
	memset( &s_config, 0, sizeof( s_config ) );
	Config_Cache();

	y = 94;
	s_config.menu.wrapAround = qtrue;
	s_config.menu.fullscreen = qtrue;

	s_config.banner.generic.type  = MTYPE_BTEXT;
	s_config.banner.generic.flags = QMF_CENTER_JUSTIFY;
	s_config.banner.generic.x     = 320;
	s_config.banner.generic.y     = 16;
	s_config.banner.string        = "GAME OPTIONS";
	s_config.banner.color         = color_white;
	s_config.banner.style         = UI_CENTER;

	s_config.framel.generic.type  = MTYPE_BITMAP;
	s_config.framel.generic.name  = ART_FRAMEL;
	s_config.framel.generic.flags = QMF_INACTIVE;
	s_config.framel.generic.x     = 0;
	s_config.framel.generic.y     = 78;
	s_config.framel.width         = 256;
	s_config.framel.height        = 329;

	s_config.framer.generic.type  = MTYPE_BITMAP;
	s_config.framer.generic.name  = ART_FRAMER;
	s_config.framer.generic.flags = QMF_INACTIVE;
	s_config.framer.generic.x     = 376;
	s_config.framer.generic.y     = 76;
	s_config.framer.width         = 256;
	s_config.framer.height        = 334;

	s_config.tab_hud.generic.type     = MTYPE_PTEXT;
	s_config.tab_hud.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.tab_hud.generic.id       = ID_TAB_HUD;
	s_config.tab_hud.generic.callback = Config_Event;
	s_config.tab_hud.generic.x        = 190;
	s_config.tab_hud.generic.y        = 186;
	s_config.tab_hud.string           = "HUD";
	s_config.tab_hud.style            = UI_RIGHT;
	s_config.tab_hud.color            = color_red;

	s_config.tab_render.generic.type     = MTYPE_PTEXT;
	s_config.tab_render.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.tab_render.generic.id       = ID_TAB_RENDER;
	s_config.tab_render.generic.callback = Config_Event;
	s_config.tab_render.generic.x        = 190;
	s_config.tab_render.generic.y        = 213;
	s_config.tab_render.string           = "RENDER";
	s_config.tab_render.style            = UI_RIGHT;
	s_config.tab_render.color            = color_red;

	s_config.tab_objects.generic.type     = MTYPE_PTEXT;
	s_config.tab_objects.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.tab_objects.generic.id       = ID_TAB_OBJECTS;
	s_config.tab_objects.generic.callback = Config_Event;
	s_config.tab_objects.generic.x        = 190;
	s_config.tab_objects.generic.y        = 240;
	s_config.tab_objects.string           = "OBJECTS";
	s_config.tab_objects.style            = UI_RIGHT;
	s_config.tab_objects.color            = color_red;

	s_config.tab_misc.generic.type     = MTYPE_PTEXT;
	s_config.tab_misc.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.tab_misc.generic.id       = ID_TAB_MISC;
	s_config.tab_misc.generic.callback = Config_Event;
	s_config.tab_misc.generic.x        = 190;
	s_config.tab_misc.generic.y        = 267;
	s_config.tab_misc.string           = "MISC";
	s_config.tab_misc.style            = UI_RIGHT;
	s_config.tab_misc.color            = color_red;

	s_config.tab_config.generic.type     = MTYPE_PTEXT;
	s_config.tab_config.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.tab_config.generic.id       = ID_TAB_CONFIG;
	s_config.tab_config.generic.callback = Config_Event;
	s_config.tab_config.generic.x        = 190;
	s_config.tab_config.generic.y        = 294;
	s_config.tab_config.string           = "CONFIG";
	s_config.tab_config.style            = UI_RIGHT;
	s_config.tab_config.color            = color_red;

	y += 34;
	s_config.loadconfig.generic.type     = MTYPE_PTEXT;
	s_config.loadconfig.generic.flags    = flags;
	s_config.loadconfig.generic.x        = 320;
	s_config.loadconfig.generic.y        = y;
	s_config.loadconfig.generic.id       = ID_LOADCONFIG;
	s_config.loadconfig.generic.callback = Config_Event;
	s_config.loadconfig.string           = "LOAD/EXEC CONFIG";
	s_config.loadconfig.color            = color_red;
	s_config.loadconfig.style            = UI_CENTER;

	y += 34;
	s_config.saveconfig.generic.type     = MTYPE_PTEXT;
	s_config.saveconfig.generic.flags    = flags;
	s_config.saveconfig.generic.x        = 320;
	s_config.saveconfig.generic.y        = y;
	s_config.saveconfig.generic.id       = ID_SAVECONFIG;
	s_config.saveconfig.generic.callback = Config_Event;
	s_config.saveconfig.string           = "SAVE CONFIG";
	s_config.saveconfig.color            = color_red;
	s_config.saveconfig.style            = UI_CENTER;

	s_config.back.generic.type     = MTYPE_BITMAP;
	s_config.back.generic.name     = ART_BACK0;
	s_config.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_config.back.generic.callback = Misc_Event;
	s_config.back.generic.id       = ID_BACK;
	s_config.back.generic.x        = 0;
	s_config.back.generic.y        = 480-64;
	s_config.back.width            = 128;
	s_config.back.height           = 64;
	s_config.back.focuspic         = ART_BACK1;

	Menu_AddItem( &s_config.menu, &s_config.banner );
	Menu_AddItem( &s_config.menu, &s_config.framel );
	Menu_AddItem( &s_config.menu, &s_config.framer );
	Menu_AddItem( &s_config.menu, &s_config.tab_hud );
	Menu_AddItem( &s_config.menu, &s_config.tab_render );
	Menu_AddItem( &s_config.menu, &s_config.tab_objects );
	Menu_AddItem( &s_config.menu, &s_config.tab_misc );
	Menu_AddItem( &s_config.menu, &s_config.tab_config );

	Menu_AddItem( &s_config.menu, &s_config.loadconfig );
	Menu_AddItem( &s_config.menu, &s_config.saveconfig );

	Menu_AddItem( &s_config.menu, &s_config.back );
}


/*
===============
Preferences_Cache
===============
*/
void Preferences_Cache( void ) {
	int		n;

	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
	for( n = 0; n < NUM_CROSSHAIRS; n++ ) {
		s_hud.crosshairShader[n] = trap_R_RegisterShaderNoMip( va("gfx/2d/crosshair%c", 'a' + n ) );
	}
}

void Render_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
}

void Objects_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
}

void Misc_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
}


/*
===============
Tab Menu Entrypoints
===============
*/
void UI_PreferencesMenu( void ) {
	Hud_MenuInit();
	s_hud.tab_hud.generic.flags &= ~QMF_PULSEIFFOCUS;
	s_hud.tab_hud.generic.flags |= QMF_HIGHLIGHT|QMF_HIGHLIGHT_IF_FOCUS;
	UI_PushMenu( &s_hud.menu );
	Menu_SetCursorToItem( &s_hud.menu, &s_hud.tab_hud );
}

static void UI_Preferences_RenderMenu( void ) {
	Render_MenuInit();
	s_render.tab_render.generic.flags &= ~QMF_PULSEIFFOCUS;
	s_render.tab_render.generic.flags |= QMF_HIGHLIGHT|QMF_HIGHLIGHT_IF_FOCUS;
	UI_PushMenu( &s_render.menu );
	Menu_SetCursorToItem( &s_render.menu, &s_render.tab_render );
}

static void UI_Preferences_ObjectsMenu( void ) {
	Objects_MenuInit();
	s_objects.tab_objects.generic.flags &= ~QMF_PULSEIFFOCUS;
	s_objects.tab_objects.generic.flags |= QMF_HIGHLIGHT|QMF_HIGHLIGHT_IF_FOCUS;
	UI_PushMenu( &s_objects.menu );
	Menu_SetCursorToItem( &s_objects.menu, &s_objects.tab_objects );
}

static void UI_Preferences_MiscMenu( void ) {
	Misc_MenuInit();
	s_misc.tab_misc.generic.flags &= ~QMF_PULSEIFFOCUS;
	s_misc.tab_misc.generic.flags |= QMF_HIGHLIGHT|QMF_HIGHLIGHT_IF_FOCUS;
	UI_PushMenu( &s_misc.menu );
	Menu_SetCursorToItem( &s_misc.menu, &s_misc.tab_misc );
}

static void UI_Preferences_ConfigMenu( void ) {
	Config_MenuInit();
	s_config.tab_config.generic.flags &= ~QMF_PULSEIFFOCUS;
	s_config.tab_config.generic.flags |= QMF_HIGHLIGHT|QMF_HIGHLIGHT_IF_FOCUS;
	UI_PushMenu( &s_config.menu );
	Menu_SetCursorToItem( &s_config.menu, &s_config.tab_config );
}
