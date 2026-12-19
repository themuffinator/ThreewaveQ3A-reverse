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
// ui_startserver_server.c -- UI Enhanced v1.0 Start Server Server Options page
//
#include "ui_startserver_q3.h"

#define SERVER_SAVE0				"menu/art/save_0"
#define SERVER_SAVE1				"menu/art/save_1"
#define SERVER_LOAD0				"menu/art/load_0"
#define SERVER_LOAD1				"menu/art/load_1"

#define SRVC_SPIN					0
#define SRVC_RADIO					1
#define SRVC_TEXT					2
#define SRVC_NUM					3
#define SRVC_BLANK					4

#define COL_LEFT					0
#define COL_MID						1
#define COL_RIGHT					2
#define COL_LEFT_SUB				3
#define COL_MID_SUB					4
#define COL_RIGHT_SUB				5

#define MAX_SERVER_RADIO			24
#define MAX_SERVER_FIELD			12
#define MAX_SERVER_SPIN				4

#define ID_SERVER_GAMETYPE			300
#define ID_SERVER_HOSTNAME			301
#define ID_SERVER_RESPAWN			302
#define ID_SERVER_WARMUP			303
#define ID_SERVER_FRIENDLY			304
#define ID_SERVER_AUTOJOIN			305
#define ID_SERVER_TEAMBALANCE		306
#define ID_SERVER_PURE				307
#define ID_SERVER_DEDICATED			308
#define ID_SERVER_INACTIVITY		309
#define ID_SERVER_SAVE				311
#define ID_SERVER_LOAD				312
#define ID_SERVER_PMOVEFIXED		313
#define ID_SERVER_PMOVEMSEC			314
#define ID_SERVER_SMOOTHCLIENTS		315
#define ID_SERVER_MAXRATE			316
#define ID_SERVER_ALLOWDOWNLOAD		317
#define ID_SERVER_PASSWORD			318
#define ID_SERVER_ALLOWPASS			319
#define ID_SERVER_ALLOWVOTE			320
#define ID_SERVER_ALLOWMAXRATE		321
#define ID_SERVER_DOWARMUP			322
#define ID_SERVER_SYNCCLIENTS		323
#define ID_SERVER_MINPING			324
#define ID_SERVER_MAXPING			325
#define ID_SERVER_ALLOWMINPING		326
#define ID_SERVER_ALLOWMAXPING		327
#define ID_SERVER_PREVENTCONFIGBUG	328

typedef struct {
	int			type;
	int			id;
	int			column;
	const char	*title;
	int			*number;
	int			min;
	int			max;
	char		*string;
	int			width;
	int			maxchars;
	const char	**itemnames;
} servercontrol_t;

typedef struct {
	menuradiobutton_s	control;
	servercontrol_t		*item;
} radiocontrol_t;

typedef struct {
	menufield_s			control;
	servercontrol_t		*item;
} fieldcontrol_t;

typedef struct {
	menulist_s			control;
	servercontrol_t		*item;
} spincontrol_t;

typedef struct {
	menuframework_s		menu;
	commoncontrols_t	common;

	menulist_s			gameType;
	menubitmap_s		gameTypeIcon;

	radiocontrol_t		radio[MAX_SERVER_RADIO];
	fieldcontrol_t		field[MAX_SERVER_FIELD];
	spincontrol_t		spin[MAX_SERVER_SPIN];

	int					num_radio;
	int					num_field;
	int					num_spin;

	int					col_y[6];

	menubitmap_s		saveScript;
	menubitmap_s		loadScript;

	int					statusbar_height;
	int					savetime;
	char				statusbar_message[64];
} servercontrols_t;

static servercontrols_t s_serveroptions;

static const char *dedicated_list[] = {
	"No",
	"LAN",
	"Internet",
	NULL
};

static servercontrol_t server_controls[33] = {
	{ SRVC_TEXT,  ID_SERVER_HOSTNAME,         COL_MID,      "Hostname:",       NULL, 0, 0, s_scriptdata.server.hostname, 32, 64, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_DOWARMUP,         COL_LEFT,     "Allow warmup:",   &s_scriptdata.server.allowWarmup, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_NUM,   ID_SERVER_WARMUP,           COL_LEFT_SUB, "seconds:",        &s_scriptdata.server.warmupTime, 0, 0, NULL, 4, 4, NULL },
	{ SRVC_NUM,   ID_SERVER_RESPAWN,          COL_LEFT,     "Respawn time:",   &s_scriptdata.server.forceRespawn, 0, 999, NULL, 4, 4, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWVOTE,        COL_LEFT,     "Allow voting:",   &s_scriptdata.server.allowvote, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWPASS,        COL_LEFT,     "Private server:", &s_scriptdata.server.allowpass, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_TEXT,  ID_SERVER_PASSWORD,         COL_LEFT_SUB, "password:",       NULL, 0, 0, s_scriptdata.server.password, 10, 24, NULL },
	{ SRVC_RADIO, ID_SERVER_PMOVEFIXED,       COL_LEFT,     "Pmove fixed:",    &s_scriptdata.server.pmove_fixed, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_NUM,   ID_SERVER_PMOVEMSEC,        COL_LEFT_SUB, "msec:",           &s_scriptdata.server.pmove_msec, 8, 999, NULL, 4, 4, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWMAXRATE,     COL_LEFT,     "Server maxrate:", &s_scriptdata.server.allowmaxrate, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_NUM,   ID_SERVER_MAXRATE,          COL_LEFT_SUB, "bytes/s:",        &s_scriptdata.server.maxrate, 0, 0, NULL, 6, 6, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWDOWNLOAD,    COL_LEFT,     "Allow download:", &s_scriptdata.server.allowdownload, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWMINPING,     COL_LEFT,     "Minimum ping:",   &s_scriptdata.server.allowMinPing, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_NUM,   ID_SERVER_MINPING,          COL_LEFT_SUB, "ping:",           &s_scriptdata.server.minPing, 0, 999, NULL, 4, 4, NULL },
	{ SRVC_RADIO, ID_SERVER_ALLOWMAXPING,     COL_LEFT,     "Maximum ping:",   &s_scriptdata.server.allowMaxPing, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_NUM,   ID_SERVER_MAXPING,          COL_LEFT_SUB, "ping:",           &s_scriptdata.server.maxPing, 0, 999, NULL, 4, 4, NULL },
	{ SRVC_BLANK, 0,                          COL_RIGHT,    NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_RIGHT,    NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_PURE,             COL_RIGHT,    "Pure server:",    &s_scriptdata.server.pure, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_SMOOTHCLIENTS,    COL_RIGHT,    "Smooth clients:", &s_scriptdata.server.smoothclients, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_SYNCCLIENTS,      COL_RIGHT,    "Sync clients:",   &s_scriptdata.server.syncClients, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_RIGHT,    NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_PREVENTCONFIGBUG, COL_RIGHT,    "Fix config bug:", &s_scriptdata.server.preventConfigBug, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_RIGHT,    NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_FRIENDLY,         COL_RIGHT,    "Friendly fire:",  &s_scriptdata.server.friendlyFire, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_AUTOJOIN,         COL_RIGHT,    "Team auto join:", &s_scriptdata.server.autoJoin, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_RADIO, ID_SERVER_TEAMBALANCE,      COL_RIGHT,    "Team balance:",   &s_scriptdata.server.teamBalance, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL },
	{ SRVC_BLANK, 0,                          COL_LEFT,     NULL,              NULL, 0, 0, NULL, 0, 0, NULL }
};

static int server_controls_count = 33;

static servercontrol_t multiplayer_controls[2] = {
	{ SRVC_SPIN, ID_SERVER_DEDICATED,  COL_MID, "Dedicated server:",   &s_scriptdata.server.dedicatedServer, 0, 0,   NULL, 0, 0, dedicated_list },
	{ SRVC_NUM,  ID_SERVER_INACTIVITY, COL_MID, "Inactivity timeout:", &s_scriptdata.server.inactivityTime,  0, 999, NULL, 3, 3, NULL }
};

static int multiplayer_controls_count = 2;

/*
=================
StartServer_ServerPage_SetControlFlag
=================
*/
static void StartServer_ServerPage_SetControlFlag( menucommon_s *ctrl, int flag ) {
	switch ( flag ) {
	default:
		ctrl->flags &= ~( QMF_HIDDEN | QMF_GRAYED | QMF_INACTIVE );
		break;
	case QMF_HIDDEN:
		ctrl->flags &= ~QMF_GRAYED;
		ctrl->flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		break;
	case QMF_GRAYED:
		ctrl->flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		ctrl->flags |= QMF_GRAYED;
		break;
	}
}

/*
=================
StartServer_ServerPage_SetControlState
=================
*/
static void StartServer_ServerPage_SetControlState( int id, int flag ) {
	menucommon_s *ctrl;
	int i;

	ctrl = NULL;
	for ( i = 0; i < s_serveroptions.num_radio; i++ ) {
		if ( s_serveroptions.radio[i].item->id == id ) {
			ctrl = &s_serveroptions.radio[i].control.generic;
			break;
		}
	}

	for ( i = s_serveroptions.num_field - 1; i >= 0 && !ctrl; i-- ) {
		if ( s_serveroptions.field[i].item->id == id ) {
			ctrl = &s_serveroptions.field[i].control.generic;
		}
	}

	for ( i = s_serveroptions.num_spin - 1; i >= 0 && !ctrl; i-- ) {
		if ( s_serveroptions.spin[i].item->id == id ) {
			ctrl = &s_serveroptions.spin[i].control.generic;
		}
	}

	if ( !ctrl ) {
		return;
	}

	StartServer_ServerPage_SetControlFlag( ctrl, flag );
}

/*
=================
StartServer_ServerPage_UpdateInterface
=================
*/
static void StartServer_ServerPage_UpdateInterface( void ) {
	int flag;

	flag = 0;
	if ( s_scriptdata.gametype < GT_TEAM ) {
		flag = QMF_HIDDEN;
	}
	StartServer_ServerPage_SetControlState( ID_SERVER_FRIENDLY, flag );
	StartServer_ServerPage_SetControlState( ID_SERVER_AUTOJOIN, flag );
	StartServer_ServerPage_SetControlState( ID_SERVER_TEAMBALANCE, flag );

	StartServer_SetIconFromGameType( &s_serveroptions.gameTypeIcon, s_scriptdata.gametype, qfalse );

	if ( s_scriptdata.server.pmove_fixed ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_PMOVEMSEC, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_PMOVEMSEC, QMF_HIDDEN );
	}

	if ( s_scriptdata.server.allowmaxrate ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_MAXRATE, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_MAXRATE, QMF_HIDDEN );
	}

	if ( s_scriptdata.server.allowpass ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_PASSWORD, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_PASSWORD, QMF_HIDDEN );
	}

	if ( s_scriptdata.server.allowWarmup ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_WARMUP, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_WARMUP, QMF_HIDDEN );
	}

	if ( s_scriptdata.server.allowMinPing ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_MINPING, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_MINPING, QMF_HIDDEN );
	}

	if ( s_scriptdata.server.allowMaxPing ) {
		StartServer_ServerPage_SetControlState( ID_SERVER_MAXPING, 0 );
	} else {
		StartServer_ServerPage_SetControlState( ID_SERVER_MAXPING, QMF_HIDDEN );
	}

	StartServer_CheckFightReady( &s_serveroptions.common );
}

/*
=================
StartServer_ServerPage_Cache
=================
*/
void StartServer_ServerPage_Cache( void ) {
	trap_R_RegisterShaderNoMip( SERVER_SAVE0 );
	trap_R_RegisterShaderNoMip( SERVER_SAVE1 );
}

/*
=================
StartServer_ServerPage_Save
=================
*/
static void StartServer_ServerPage_Save( void ) {
	StartServer_SaveScriptData();
}

/*
=================
StartServer_ServerPage_LoadControls
=================
*/
static void StartServer_ServerPage_LoadControls( void ) {
	int i;
	radiocontrol_t *r;
	fieldcontrol_t *f;

	for ( i = 0; i < s_serveroptions.num_radio; i++ ) {
		r = &s_serveroptions.radio[i];
		r->control.curvalue = *r->item->number;
	}

	for ( i = 0; i < s_serveroptions.num_field; i++ ) {
		f = &s_serveroptions.field[i];
		if ( f->item->type == SRVC_NUM ) {
			Q_strncpyz( f->control.field.buffer, va( "%i", *f->item->number ), f->item->maxchars );
		} else if ( f->item->type == SRVC_TEXT ) {
			Q_strncpyz( f->control.field.buffer, f->item->string, f->item->maxchars );
		}
		f->control.field.cursor = 0;
		f->control.field.scroll = 0;
	}
}

/*
=================
StartServer_ServerPage_Load
=================
*/
static void StartServer_ServerPage_Load( void ) {
	s_serveroptions.gameType.curvalue = gametype_remap2[s_scriptdata.gametype];
	StartServer_ServerPage_LoadControls();
}

/*
=================
StartServer_ServerPage_CommonEvent
=================
*/
static void StartServer_ServerPage_CommonEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	StartServer_ServerPage_Save();

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVERCOMMON_SERVER:
		break;
	case ID_SERVERCOMMON_ITEMS:
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_BOTS:
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_MAPS:
		UI_PopMenu();
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_BACK:
		UI_PopMenu();
		UI_PopMenu();
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_FIGHT:
		StartServer_CreateServer( NULL );
		break;
	}
}

/*
=================
StartServer_ServerPage_DrawStatusBar
=================
*/
static void StartServer_ServerPage_DrawStatusBar( void ) {
	vec4_t color;
	int diff;
	float alpha;

	if ( uis.realtime > s_serveroptions.savetime ) {
		return;
	}
	if ( !s_serveroptions.statusbar_message[0] ) {
		return;
	}

	diff = s_serveroptions.savetime - uis.realtime;
	alpha = (float)diff / 1500.0f;

	color[0] = 1.0f;
	color[1] = 1.0f;
	color[2] = 1.0f;
	color[3] = alpha;

	UI_DrawString( 320, s_serveroptions.statusbar_height, s_serveroptions.statusbar_message, UI_CENTER | UI_SMALLFONT, color );
}

/*
=================
StartServer_ServerPage_MenuKey
=================
*/
static sfxHandle_t StartServer_ServerPage_MenuKey( int key ) {
	switch ( key ) {
	case K_MOUSE2:
	case K_ESCAPE:
		StartServer_ServerPage_Save();
		UI_PopMenu();
		UI_PopMenu();
		UI_PopMenu();
		break;
	}
	return Menu_DefaultKey( &s_serveroptions.menu, key );
}

/*
=================
StartServer_ServerPage_SetStatusBar
=================
*/
static void StartServer_ServerPage_SetStatusBar( const char *text ) {
	s_serveroptions.savetime = uis.realtime + 1500;
	if ( text ) {
		Q_strncpyz( s_serveroptions.statusbar_message, text, sizeof( s_serveroptions.statusbar_message ) );
	}
}

/*
=================
StartServer_ServerPage_SaveScript
=================
*/
static qboolean StartServer_ServerPage_SaveScript( const char *filename ) {
	UI_PopMenu();
	if ( StartServer_CreateServer( filename ) ) {
		StartServer_ServerPage_SetStatusBar( "Saved!" );
		return qtrue;
	}
	StartServer_ServerPage_SetStatusBar( StartServer_GetLastScriptError() );
	return qfalse;
}

/*
=================
StartServer_ServerPage_LoadScript
=================
*/
static qboolean StartServer_ServerPage_LoadScript( const char *filename ) {
	UI_PopMenu();
	if ( StartServer_LoadFromConfig( filename ) ) {
		StartServer_ServerPage_Load();
		StartServer_ServerPage_UpdateInterface();
		StartServer_ServerPage_SetStatusBar( "Loaded!" );
	}
	return qtrue;
}

/*
=================
StartServer_ServerPage_Event
=================
*/
static void StartServer_ServerPage_Event( void *ptr, int event ) {
	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVER_GAMETYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_SaveScriptData();
		StartServer_LoadScriptDataFromType( gametype_remap[s_serveroptions.gameType.curvalue] );
		StartServer_ServerPage_LoadControls();
		StartServer_ServerPage_UpdateInterface();
		break;
	case ID_SERVER_SAVE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_ServerPage_Save();
		break;
	case ID_SERVER_LOAD:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_ServerPage_Save();
		break;
	}
}

/*
=================
StartServer_ServerPage_CheckFieldRange
=================
*/
static qboolean StartServer_ServerPage_CheckFieldRange( servercontrol_t *item ) {
	int val;

	if ( item->min == item->max ) {
		return qfalse;
	}

	val = *item->number;
	if ( val < item->min ) {
		*item->number = item->min;
		return qtrue;
	}
	if ( val > item->max ) {
		*item->number = item->max;
		return qtrue;
	}
	return qfalse;
}

/*
=================
StartServer_ServerPage_SpinEvent
=================
*/
static void StartServer_ServerPage_SpinEvent( void *ptr, int event ) {
	int id;
	spincontrol_t *s;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	id = ( (menucommon_s *)ptr )->id;
	s = &s_serveroptions.spin[id];
	*s->item->number = s_serveroptions.spin[id].control.curvalue;
	StartServer_ServerPage_UpdateInterface();
}

/*
=================
StartServer_ServerPage_RadioEvent
=================
*/
static void StartServer_ServerPage_RadioEvent( void *ptr, int event ) {
	int id;
	radiocontrol_t *r;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	id = ( (menucommon_s *)ptr )->id;
	r = &s_serveroptions.radio[id];
	*r->item->number = s_serveroptions.radio[id].control.curvalue;
	StartServer_ServerPage_UpdateInterface();
}

/*
=================
StartServer_ServerPage_FieldEvent
=================
*/
static void StartServer_ServerPage_FieldEvent( void *ptr, int event ) {
	int id;
	fieldcontrol_t *f;
	servercontrol_t *item;

	if ( event != QM_LOSTFOCUS ) {
		return;
	}

	id = ( (menucommon_s *)ptr )->id;
	f = &s_serveroptions.field[id];
	item = f->item;

	if ( item->type == SRVC_NUM ) {
		*item->number = atoi( f->control.field.buffer );
		if ( StartServer_ServerPage_CheckFieldRange( item ) ) {
			Q_strncpyz( f->control.field.buffer, va( "%i", *item->number ), item->maxchars );
		}
	} else if ( item->type == SRVC_TEXT ) {
		Q_strncpyz( item->string, f->control.field.buffer, item->maxchars );
	}

	StartServer_ServerPage_UpdateInterface();
}

/*
=================
StartServer_ServerPage_MenuDraw
=================
*/
static void StartServer_ServerPage_MenuDraw( void ) {
	if ( uis.firstdraw ) {
		StartServer_ServerPage_Load();
		StartServer_ServerPage_UpdateInterface();
	}

	StartServer_BackgroundDraw( qfalse );
	Menu_Draw( &s_serveroptions.menu );
	StartServer_ServerPage_DrawStatusBar();
}

/*
=================
StartServer_ServerPage_SaveLoadStatusBar
=================
*/
static void StartServer_ServerPage_SaveLoadStatusBar( void *ptr ) {
	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVER_LOAD:
		StartServer_ServerPage_SetStatusBar( "Load a previously saved UIE script" );
		break;
	}
}

/*
=================
StartServer_ServerPage_StatusBar
=================
*/
static void StartServer_ServerPage_StatusBar( void *ptr ) {
	menucommon_s *m;
	servercontrol_t *item;

	m = (menucommon_s *)ptr;
	switch ( m->type ) {
	case MTYPE_RADIOBUTTON:
		item = s_serveroptions.radio[m->id].item;
		break;
	case MTYPE_SPINCONTROL:
		item = s_serveroptions.spin[m->id].item;
		break;
	case MTYPE_FIELD:
		item = s_serveroptions.field[m->id].item;
		break;
	default:
		Com_Printf( "Status bar: unsupported control type (%i)\n", m->id );
		return;
	}

	switch ( item->id ) {
	case ID_SERVER_PREVENTCONFIGBUG:
		StartServer_ServerPage_SetStatusBar( "prevents unexpected change of time and frag limits" );
		break;
	case ID_SERVER_PMOVEMSEC:
		StartServer_ServerPage_SetStatusBar( "pmove step time, minimum 8 (recommended)" );
		break;
	case ID_SERVER_PMOVEFIXED:
		StartServer_ServerPage_SetStatusBar( "on = same movement physics for all players" );
		break;
	case ID_SERVER_ALLOWMAXRATE:
		StartServer_ServerPage_SetStatusBar( "max quantity of data sent to a single client" );
		break;
	case ID_SERVER_MAXRATE:
		StartServer_ServerPage_SetStatusBar( "8000 or 10000 are typical, 0 = no limit" );
		break;
	case ID_SERVER_DEDICATED:
		StartServer_ServerPage_SetStatusBar( "LAN = local game, Internet = announced to master server" );
		break;
	case ID_SERVER_SMOOTHCLIENTS:
		StartServer_ServerPage_SetStatusBar( "on = server allows a client to predict other player movement" );
		break;
	case ID_SERVER_SYNCCLIENTS:
		StartServer_ServerPage_SetStatusBar( "on = allows client to record demos, may affect performance" );
		break;
	case ID_SERVER_MINPING:
	case ID_SERVER_MAXPING:
	case ID_SERVER_ALLOWMINPING:
	case ID_SERVER_ALLOWMAXPING:
		StartServer_ServerPage_SetStatusBar( "Client ping limit, tested on first connection" );
		break;
	}
}

/*
=================
StartServer_ServerPage_GetColumnX
=================
*/
static int StartServer_ServerPage_GetColumnX( int col ) {
	switch ( col ) {
	case COL_LEFT:		return 160;
	case COL_MID:
	default:			return 320;
	case COL_RIGHT:		return 520;
	case COL_LEFT_SUB:	return 296;
	case COL_MID_SUB:	return 456;
	case COL_RIGHT_SUB:	return 656;
	}
}

/*
=================
StartServer_ServerPage_GetColumnY
=================
*/
static int StartServer_ServerPage_GetColumnY( int col ) {
	int *col_y;
	int y;

	col_y = s_serveroptions.col_y;

	switch ( col ) {
	case COL_LEFT:
		if ( col_y[COL_LEFT_SUB] > col_y[COL_LEFT] )
			col_y[COL_LEFT] = col_y[COL_LEFT_SUB];
		break;
	case COL_MID:
		if ( col_y[COL_MID_SUB] > col_y[COL_MID] )
			col_y[COL_MID] = col_y[COL_MID_SUB];
		break;
	case COL_RIGHT:
		if ( col_y[COL_RIGHT_SUB] > col_y[COL_RIGHT] )
			col_y[COL_RIGHT] = col_y[COL_RIGHT_SUB];
		break;
	}

	y = col_y[col];

	switch ( col ) {
	case COL_LEFT:
		col_y[COL_LEFT_SUB] = col_y[COL_LEFT];
		break;
	case COL_MID:
		col_y[COL_MID_SUB] = col_y[COL_MID];
		break;
	case COL_RIGHT:
		col_y[COL_RIGHT_SUB] = col_y[COL_RIGHT];
		break;
	}

	col_y[col] += LINE_HEIGHT;
	return y;
}

/*
=================
StartServer_ServerPage_InitSpin
=================
*/
static void StartServer_ServerPage_InitSpin( servercontrol_t *item ) {
	spincontrol_t *s;

	if ( s_serveroptions.num_spin == MAX_SERVER_SPIN ) {
		Com_Printf( "ServerPage: Max spin controls (%i) reached\n", s_serveroptions.num_spin );
		return;
	}
	if ( !item->number ) {
		Com_Printf( "ServerPage: Spin control (id:%i) has no data\n", item->id );
		return;
	}
	if ( !item->itemnames ) {
		Com_Printf( "ServerPage: Spin control (id:%i) has no strings\n", item->id );
		return;
	}

	s = &s_serveroptions.spin[s_serveroptions.num_spin];
	s->item							= item;
	s->control.generic.type			= MTYPE_SPINCONTROL;
	s->control.generic.name			= item->title;
	s->control.generic.id			= s_serveroptions.num_spin;
	s->control.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s->control.generic.callback		= StartServer_ServerPage_SpinEvent;
	s->control.generic.statusbar	= StartServer_ServerPage_StatusBar;
	s->control.generic.x			= StartServer_ServerPage_GetColumnX( item->column );
	s->control.generic.y			= StartServer_ServerPage_GetColumnY( item->column );
	s->control.itemnames			= item->itemnames;
	s->control.curvalue				= *item->number;

	s_serveroptions.num_spin++;
}

/*
=================
StartServer_ServerPage_InitRadio
=================
*/
static void StartServer_ServerPage_InitRadio( servercontrol_t *item ) {
	radiocontrol_t *r;

	if ( s_serveroptions.num_radio == MAX_SERVER_RADIO ) {
		Com_Printf( "ServerPage: Max radio controls (%i) reached\n", s_serveroptions.num_radio );
		return;
	}
	if ( !item->number ) {
		Com_Printf( "ServerPage: Radio control (id:%i) has no data\n", item->id );
		return;
	}

	r = &s_serveroptions.radio[s_serveroptions.num_radio];
	r->item							= item;
	r->control.generic.type			= MTYPE_RADIOBUTTON;
	r->control.generic.name			= item->title;
	r->control.generic.id			= s_serveroptions.num_radio;
	r->control.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	r->control.generic.callback		= StartServer_ServerPage_RadioEvent;
	r->control.generic.statusbar	= StartServer_ServerPage_StatusBar;
	r->control.generic.x			= StartServer_ServerPage_GetColumnX( item->column );
	r->control.generic.y			= StartServer_ServerPage_GetColumnY( item->column );
	r->control.curvalue				= *item->number;

	s_serveroptions.num_radio++;
}

/*
=================
StartServer_ServerPage_InitField
=================
*/
static void StartServer_ServerPage_InitField( servercontrol_t *item ) {
	fieldcontrol_t *f;
	int flags;

	if ( s_serveroptions.num_field == MAX_SERVER_FIELD ) {
		Com_Printf( "ServerPage: Max field controls (%i) reached\n", s_serveroptions.num_field );
		return;
	}

	if ( item->type == SRVC_NUM && !item->number ) {
		Com_Printf( "ServerPage: NumField control (id:%i) has no data\n", item->id );
		return;
	}
	if ( item->type == SRVC_TEXT && !item->string ) {
		Com_Printf( "ServerPage: TextField control (id:%i) has no data\n", item->id );
		return;
	}

	f = &s_serveroptions.field[s_serveroptions.num_field];
	f->item = item;

	flags = QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	if ( item->type == SRVC_NUM ) {
		flags |= QMF_NUMBERSONLY;
	}

	f->control.generic.type			= MTYPE_FIELD;
	f->control.generic.name			= item->title;
	f->control.generic.id			= s_serveroptions.num_field;
	f->control.generic.callback		= StartServer_ServerPage_FieldEvent;
	f->control.generic.statusbar	= StartServer_ServerPage_StatusBar;
	f->control.generic.flags		= flags;
	f->control.generic.x			= StartServer_ServerPage_GetColumnX( item->column );
	f->control.generic.y			= StartServer_ServerPage_GetColumnY( item->column );
	f->control.field.widthInChars	= item->width;
	f->control.field.maxchars		= item->maxchars;

	if ( item->type == SRVC_NUM ) {
		Q_strncpyz( f->control.field.buffer, va( "%i", *item->number ), item->maxchars );
	} else if ( item->type == SRVC_TEXT ) {
		Q_strncpyz( f->control.field.buffer, item->string, item->maxchars );
	}

	s_serveroptions.num_field++;
}

/*
=================
StartServer_ServerPage_InitControlsFromList
=================
*/
static void StartServer_ServerPage_InitControlsFromList( servercontrol_t *list, int count ) {
	int i;

	for ( i = 0; i < count; i++ ) {
		switch ( list[i].type ) {
		case SRVC_SPIN:
			StartServer_ServerPage_InitSpin( &list[i] );
			break;
		case SRVC_RADIO:
			StartServer_ServerPage_InitRadio( &list[i] );
			break;
		case SRVC_TEXT:
		case SRVC_NUM:
			StartServer_ServerPage_InitField( &list[i] );
			break;
		case SRVC_BLANK:
			s_serveroptions.col_y[ list[i].column ] += LINE_HEIGHT;
			break;
		}
	}
}

/*
=================
StartServer_ServerPage_MenuInit
=================
*/
void StartServer_ServerPage_MenuInit( void ) {
	menuframework_s *menu;
	int y, i, maxy;

	memset( &s_serveroptions, 0, sizeof( servercontrols_t ) );

	StartServer_ServerPage_Cache();

	menu = &s_serveroptions.menu;
	menu->key = StartServer_ServerPage_MenuKey;
	menu->wrapAround = qtrue;
	menu->fullscreen = qtrue;
	menu->draw = StartServer_ServerPage_MenuDraw;

	StartServer_CommonControls_Init( menu, &s_serveroptions.common, StartServer_ServerPage_CommonEvent, SERVERPAGE_SERVER );

	y = GAMETYPECOLUMN_Y;

	s_serveroptions.gameType.generic.type		= MTYPE_SPINCONTROL;
	s_serveroptions.gameType.generic.id			= ID_SERVER_GAMETYPE;
	s_serveroptions.gameType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_serveroptions.gameType.generic.callback	= StartServer_ServerPage_Event;
	s_serveroptions.gameType.generic.x			= 320;
	s_serveroptions.gameType.generic.y			= y;
	s_serveroptions.gameType.generic.name		= "Game Type:";
	s_serveroptions.gameType.itemnames			= gametype_items;

	s_serveroptions.gameTypeIcon.generic.type	= MTYPE_BITMAP;
	s_serveroptions.gameTypeIcon.generic.flags	= QMF_INACTIVE;
	s_serveroptions.gameTypeIcon.generic.x		= GAMETYPEICON_X;
	s_serveroptions.gameTypeIcon.generic.y		= y;
	s_serveroptions.gameTypeIcon.width			= 32;
	s_serveroptions.gameTypeIcon.height			= 32;

	s_serveroptions.num_radio = 0;
	s_serveroptions.num_field = 0;
	s_serveroptions.num_spin = 0;

	y += LINE_HEIGHT;
	for ( i = 0; i < 6; i++ ) {
		s_serveroptions.col_y[i] = y;
	}

	StartServer_ServerPage_InitControlsFromList( server_controls, server_controls_count );

	if ( s_scriptdata.multiplayer ) {
		maxy = 0;
		for ( i = 0; i < 6; i++ ) {
			if ( s_serveroptions.col_y[i] > maxy ) {
				maxy = s_serveroptions.col_y[i];
			}
		}
		for ( i = 0; i < 6; i++ ) {
			s_serveroptions.col_y[i] = maxy;
		}
		StartServer_ServerPage_InitControlsFromList( multiplayer_controls, multiplayer_controls_count );
	}

	s_serveroptions.saveScript.generic.type			= MTYPE_BITMAP;
	s_serveroptions.saveScript.generic.name			= SERVER_SAVE0;
	s_serveroptions.saveScript.generic.flags		= QMF_PULSEIFFOCUS;
	s_serveroptions.saveScript.generic.x			= 192;
	s_serveroptions.saveScript.generic.y			= 416;
	s_serveroptions.saveScript.generic.id			= ID_SERVER_SAVE;
	s_serveroptions.saveScript.generic.callback		= StartServer_ServerPage_Event;
	s_serveroptions.saveScript.generic.statusbar	= StartServer_ServerPage_SaveLoadStatusBar;
	s_serveroptions.saveScript.width				= 128;
	s_serveroptions.saveScript.height				= 64;
	s_serveroptions.saveScript.focuspic				= SERVER_SAVE1;

	s_serveroptions.loadScript.generic.type			= MTYPE_BITMAP;
	s_serveroptions.loadScript.generic.name			= SERVER_LOAD0;
	s_serveroptions.loadScript.generic.flags		= QMF_PULSEIFFOCUS;
	s_serveroptions.loadScript.generic.x			= 320;
	s_serveroptions.loadScript.generic.y			= 416;
	s_serveroptions.loadScript.generic.id			= ID_SERVER_LOAD;
	s_serveroptions.loadScript.generic.callback		= StartServer_ServerPage_Event;
	s_serveroptions.loadScript.generic.statusbar	= StartServer_ServerPage_SaveLoadStatusBar;
	s_serveroptions.loadScript.width				= 128;
	s_serveroptions.loadScript.height				= 64;
	s_serveroptions.loadScript.focuspic				= SERVER_LOAD1;

	s_serveroptions.statusbar_height = 398;

	Menu_AddItem( menu, &s_serveroptions.gameType );
	Menu_AddItem( menu, &s_serveroptions.gameTypeIcon );

	for ( i = 0; i < s_serveroptions.num_radio; i++ ) {
		Menu_AddItem( menu, &s_serveroptions.radio[i].control );
	}
	for ( i = 0; i < s_serveroptions.num_field; i++ ) {
		Menu_AddItem( menu, &s_serveroptions.field[i].control );
	}
	for ( i = 0; i < s_serveroptions.num_spin; i++ ) {
		Menu_AddItem( menu, &s_serveroptions.spin[i].control );
	}

	Menu_AddItem( menu, &s_serveroptions.saveScript );
	Menu_AddItem( menu, &s_serveroptions.loadScript );

	UI_PushMenu( &s_serveroptions.menu );
}
