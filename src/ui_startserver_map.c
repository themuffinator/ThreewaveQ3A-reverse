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
// ui_startserver_map.c -- UI Enhanced v1.0 Start Server Map rotation configuration page
//
#include "ui_startserver_q3.h"

#define MAPPAGE_ARROWS_VERT0	"menu/art/arrows_vert_0"
#define MAPPAGE_ARROWS_TOP		"menu/art/arrows_vert_top"
#define MAPPAGE_ARROWS_BOT		"menu/art/arrows_vert_bot"
#define MAPPAGE_DEL0			"menu/uie_art/del_0"
#define MAPPAGE_DEL1			"menu/uie_art/del_1"
#define MAPPAGE_SWITCH_OFF		"menu/art/switch_off"
#define MAPPAGE_SWITCH_ON		"menu/art/switch_on"
#define MAPPAGE_ACTION0			"menu/uie_art/action0"
#define MAPPAGE_ACTION1			"menu/uie_art/action1"
#define MAPPAGE_MAPFOCUS		"menu/uie_art/mapfocus"
#define MAPPAGE_UIE_NAME		"menu/uie_art/uie_name"

#define ID_MAPPAGE_GAMETYPE		200
#define ID_MAPPAGE_TIMETYPE		201
#define ID_MAPPAGE_FRAGTYPE		202
#define ID_MAPPAGE_LISTSOURCE	203
#define ID_MAPPAGE_UP			204
#define ID_MAPPAGE_DOWN			205
#define ID_MAPPAGE_DELETE		206
#define ID_MAPPAGE_REPEAT		208
#define ID_MAPPAGE_SOURCECOUNT	209
#define ID_MAPPAGE_FRAGLIMIT	210
#define ID_MAPPAGE_TIMELIMIT	211
#define ID_MAPPAGE_PAGE			212
#define ID_MAPPAGE_ACTION		215
#define ID_MAPPAGE_SOURCETYPE	216
#define ID_MAPPAGE_COPYFROM		217

typedef struct mappage_s {
	menuframework_s		menu;
	commoncontrols_t	common;

	menulist_s			gameType;
	menubitmap_s		gameTypeIcon;

	menubitmap_s		map_selected[MAPS_PER_PAGE];
	menutext_s			map_name[MAPS_PER_PAGE];
	menufield_s			map_frag[MAPS_PER_PAGE];
	menufield_s			map_time[MAPS_PER_PAGE];

	menulist_s			timeLimitType;
	menulist_s			fragLimitType;
	menufield_s			timeLimit;
	menufield_s			fragLimit;
	menulist_s			listSource;
	menufield_s			sourceCount;
	menulist_s			sourceType;
	menuradiobutton_s	repeat;

	menutext_s			mapPage;
	menutext_s			titleMap;
	menutext_s			titleName;
	menutext_s			titleFrags;
	menutext_s			titleTime;

	menubitmap_s		arrows;
	menubitmap_s		up;
	menubitmap_s		down;
	menubitmap_s		del;

	menulist_s			copyFrom;
	menulist_s			copyTo;
	menubitmap_s		action;
	menubitmap_s		uie_logo;

	int					statusY;
	char				statusText[64];
	mappic_t			mapinfo;
	int					mapfadetime;
	int					page;
	int					selected;
	char				pageText[16];
} mappage_t;

static mappage_t s_mappage;
static int s_mappage_unused;

static const char *map_unused_fmt[] = {
	"%i: %s",
	" %i: %s"
};

static const char *limit_titles[6] = {
	"Frag Limit:",		"Frags",
	"Capture Limit:",	"Caps",
	"Point Limit:",		"Points"
};

static const char *timelimittype_items[] = {
	"Default",
	"None",
	"Custom",
	NULL
};

static const char *fraglimittype_items[] = {
	"Default",
	"None",
	"Custom",
	NULL
};

static const char *mapsource_items[] = {
	"List, in order",
	"List, random",
	"Randomly chosen",
	"Random, not list",
	NULL
};

static const char *copyfrom_items[] = {
	"arena frag limit",
	"time limit",
	"frag limit",
	"frag and time limit",
	"maps from list",
	"maps on this page",
	NULL
};

static const char *copyfrom_ctf[] = {
	"<<never shown>>",
	"time limit",
	"caps limit",
	"frag and caps limits",
	"maps from list",
	"maps on this page",
	NULL
};

static const char *copyto_items[] = {
	"selected map",
	"all maps on page",
	"all maps",
	NULL
};

/*
=================
MapPage_UpdatePageText
=================
*/
static void MapPage_UpdatePageText( void ) {
	int numpages, pageDisplay;
	char *fmt;

	fmt = "[Page %i of %i]";
	numpages = StartServer_MapPageCount();
	if ( s_mappage.page > numpages - 1 ) {
		s_mappage.page = numpages - 1;
	}

	if ( numpages == 1 ) {
		s_mappage.mapPage.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		pageDisplay = 1;
	} else {
		s_mappage.mapPage.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		pageDisplay = s_mappage.page + 1;
	}

	Q_strncpyz( s_mappage.pageText, va( fmt, pageDisplay, numpages ), sizeof( s_mappage.pageText ) );
}

/*
=================
MapPage_LoadMapList
=================
*/
static void MapPage_LoadMapList( void ) {
	int base, i;

	base = s_mappage.page * MAPS_PER_PAGE;
	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		memcpy( s_mappage.map_frag[i].field.buffer, s_scriptdata.map.data[base + i].fragLimit, MAX_LIMIT_LENGTH );
	}
	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		memcpy( s_mappage.map_time[i].field.buffer, s_scriptdata.map.data[base + i].timeLimit, MAX_LIMIT_LENGTH );
	}
}

/*
=================
MapPage_UpdateCopyControls
=================
*/
static void MapPage_UpdateCopyControls( void ) {
	int src;
	qboolean isDel;

	src = s_mappage.copyFrom.curvalue;
	if ( s_scriptdata.gametype >= GT_TEAM && src == 0 ) {
		src = 1;
		s_mappage.copyFrom.curvalue = src;
	}

	if ( src == 4 || src == 5 ) {
		isDel = qtrue;
	} else {
		isDel = qfalse;
	}
	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) && !isDel ) {
		src = 4;
		s_mappage.copyFrom.curvalue = src;
		isDel = qtrue;
	}

	if ( isDel ) {
		s_mappage.copyFrom.generic.name = "Delete all";
		s_mappage.copyTo.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mappage.copyFrom.generic.name = " Copy from";
		s_mappage.copyTo.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}
}

/*
=================
MapPage_SetSelected
=================
*/
static void MapPage_SetSelected( int index ) {
	if ( s_mappage.selected != -1 ) {
		s_mappage.map_selected[s_mappage.selected].generic.flags &= ~QMF_HIGHLIGHT;
	}

	if ( index == -1 || index == s_mappage.selected ) {
		s_mappage.up.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
		s_mappage.down.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
		s_mappage.arrows.generic.flags |= QMF_GRAYED;
		s_mappage.del.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
		index = -1;
	} else {
		s_mappage.map_selected[index].generic.flags |= QMF_HIGHLIGHT;
		s_mappage.up.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
		s_mappage.down.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
		s_mappage.arrows.generic.flags &= ~QMF_GRAYED;
		s_mappage.del.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
	}

	s_mappage.selected = index;
}

/*
=================
MapPage_UpdateInterface
=================
*/
static void MapPage_UpdateInterface( void ) {
	int top, addSlot, i, type;
	qboolean hideCustom;

	StartServer_SetIconFromGameType( &s_mappage.gameTypeIcon, s_scriptdata.gametype, qfalse );
	MapPage_UpdatePageText();

	top = s_scriptdata.map.num_maps + 1 - s_mappage.page * MAPS_PER_PAGE;
	addSlot = 1;
	if ( top > MAPS_PER_PAGE ) {
		top = MAPS_PER_PAGE;
		addSlot = 0;
	}

	for ( i = 0; i < top; i++ )
		s_mappage.map_name[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	for ( ; i < MAPS_PER_PAGE; i++ )
		s_mappage.map_name[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );

	top -= addSlot;

	type = s_mappage.timeLimitType.curvalue;
	if ( type == MAP_LT_NONE || type == MAP_LT_CUSTOM ) {
		s_mappage.timeLimit.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mappage.timeLimit.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	i = 0;
	hideCustom = qfalse;
	if ( type == MAP_LT_NONE || type == MAP_LT_DEFAULT )
		hideCustom = qtrue;
	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) )
		hideCustom = qtrue;
	if ( hideCustom ) {
		s_mappage.titleTime.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		for ( ; i < top; i++ )
			s_mappage.map_time[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mappage.titleTime.generic.flags &= ~QMF_HIDDEN;
		for ( ; i < top; i++ )
			s_mappage.map_time[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}
	for ( ; i < MAPS_PER_PAGE; i++ )
		s_mappage.map_time[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );

	type = s_mappage.fragLimitType.curvalue;
	if ( type == MAP_LT_NONE || type == MAP_LT_CUSTOM ) {
		s_mappage.fragLimit.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mappage.fragLimit.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	i = 0;
	hideCustom = qfalse;
	if ( type == MAP_LT_NONE || type == MAP_LT_DEFAULT )
		hideCustom = qtrue;
	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) )
		hideCustom = qtrue;
	if ( hideCustom ) {
		s_mappage.titleFrags.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		for ( ; i < top; i++ )
			s_mappage.map_frag[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mappage.titleFrags.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		for ( ; i < top; i++ )
			s_mappage.map_frag[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}
	for ( ; i < MAPS_PER_PAGE; i++ )
		s_mappage.map_frag[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );

	for ( i = 0; i < top; i++ )
		s_mappage.map_selected[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	for ( ; i < MAPS_PER_PAGE; i++ )
		s_mappage.map_selected[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );

	if ( s_scriptdata.map.listSource == MAP_MS_RANDOM ) {
		for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
			s_mappage.map_name[i].generic.flags |= QMF_GRAYED;
			s_mappage.map_selected[i].generic.flags |= QMF_GRAYED;
		}
		s_mappage.mapPage.generic.flags |= QMF_GRAYED;
	} else {
		for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
			s_mappage.map_name[i].generic.flags &= ~QMF_GRAYED;
			s_mappage.map_selected[i].generic.flags &= ~QMF_GRAYED;
		}
		s_mappage.mapPage.generic.flags &= ~QMF_GRAYED;
	}

	MapPage_UpdateCopyControls();

	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) ) {
		s_mappage.sourceCount.generic.flags &= ~QMF_GRAYED;
		s_mappage.sourceType.generic.flags &= ~QMF_GRAYED;
		MapPage_SetSelected( -1 );
	} else {
		s_mappage.sourceCount.generic.flags |= QMF_GRAYED;
		s_mappage.sourceType.generic.flags |= QMF_GRAYED;
	}

	if ( s_scriptdata.map.listSource == MAP_MS_RANDOM ) {
		s_mappage.action.generic.flags |= QMF_GRAYED;
		s_mappage.copyFrom.generic.flags |= QMF_GRAYED;
		s_mappage.copyTo.generic.flags |= QMF_GRAYED;
	} else {
		s_mappage.action.generic.flags &= ~QMF_GRAYED;
		s_mappage.copyFrom.generic.flags &= ~QMF_GRAYED;
		s_mappage.copyTo.generic.flags &= ~QMF_GRAYED;
	}

	StartServer_CheckFightReady( &s_mappage.common );
}

/*
=================
StartServer_MapPage_Cache
=================
*/
void StartServer_MapPage_Cache( void ) {
	trap_R_RegisterShaderNoMip( MAPPAGE_ARROWS_VERT0 );
	trap_R_RegisterShaderNoMip( MAPPAGE_ARROWS_TOP );
	trap_R_RegisterShaderNoMip( MAPPAGE_ARROWS_BOT );
	trap_R_RegisterShaderNoMip( MAPPAGE_DEL0 );
	trap_R_RegisterShaderNoMip( MAPPAGE_DEL1 );
	trap_R_RegisterShaderNoMip( MAPPAGE_SWITCH_OFF );
	trap_R_RegisterShaderNoMip( MAPPAGE_SWITCH_ON );
	trap_R_RegisterShaderNoMip( MAPPAGE_ACTION0 );
	trap_R_RegisterShaderNoMip( MAPPAGE_ACTION1 );
}

/*
=================
MapPage_MapNameDraw
=================
*/
static void MapPage_MapNameDraw( void *self ) {
	menutext_s *t;
	float *color;
	int x, y, style, index;
	qboolean focus;
	const char *str;

	t = (menutext_s *)self;
	x = t->generic.x;
	y = t->generic.y;
	style = UI_SMALLFONT;
	focus = ( t->generic.parent->cursor == t->generic.menuPosition );

	if ( t->generic.flags & QMF_GRAYED ) {
		color = text_color_disabled;
	} else if ( focus ) {
		color = text_color_highlight;
		style |= UI_PULSE;
	} else if ( t->generic.flags & QMF_BLINK ) {
		color = text_color_highlight;
		style |= UI_BLINK;
	} else {
		color = text_color_normal;
	}

	if ( focus ) {
		UI_FillRect( (float)t->generic.left, (float)t->generic.top,
			(float)( t->generic.right - t->generic.left + 1 ),
			(float)( t->generic.bottom - t->generic.top + 1 ), listbar_color );
		UI_DrawChar( x, y, 13, UI_CENTER | UI_BLINK | UI_SMALLFONT, color );
	}

	str = NULL;
	index = t->generic.id + s_mappage.page * MAPS_PER_PAGE;
	if ( index < s_scriptdata.map.num_maps ) {
		str = s_scriptdata.map.data[index].shortName;
	} else if ( index == s_scriptdata.map.num_maps ) {
		str = "<-- add map -->";
	}
	if ( str ) {
		UI_DrawString( x + SMALLCHAR_WIDTH, y, str, style, color );
	}

	str = NULL;
	if ( index < s_scriptdata.map.num_maps ) {
		str = s_scriptdata.map.data[index].longName;
	}
	if ( str ) {
		UI_DrawString( x + SMALLCHAR_WIDTH + 17 * SMALLCHAR_WIDTH, y, str, style, color );
	}
}

/*
=================
MapPage_DoAction
=================
*/
static void MapPage_DoAction( void ) {
	int copyto, copyfrom;

	copyfrom = s_mappage.copyFrom.curvalue;
	copyto = s_mappage.copyTo.curvalue;
	StartServer_MapDoAction( copyfrom, copyto, s_mappage.page, s_mappage.selected );
	MapPage_LoadMapList();
	MapPage_UpdateInterface();
}

/*
=================
MapPage_LoadScriptData
=================
*/
static void MapPage_LoadScriptData( void ) {
	int idx;
	menulist_s *ctrl;

	Com_sprintf( s_mappage.fragLimit.field.buffer, MAX_LIMIT_LENGTH, "%i", s_scriptdata.map.fragLimit );
	Com_sprintf( s_mappage.timeLimit.field.buffer, MAX_LIMIT_LENGTH, "%i", s_scriptdata.map.timeLimit );

	idx = 0;
	if ( s_scriptdata.gametype == 4 || s_scriptdata.gametype == 6 ) {
		idx = 2;
	} else if ( s_scriptdata.gametype == 5 ) {
		idx = 4;
	}

	ctrl = &s_mappage.fragLimitType;
	ctrl->generic.name = limit_titles[idx];
	s_mappage.titleFrags.generic.name = limit_titles[idx + 1];
	ctrl->generic.left = ctrl->generic.x - ( (int)strlen( ctrl->generic.name ) * SMALLCHAR_WIDTH + SMALLCHAR_WIDTH );

	s_mappage.fragLimitType.curvalue = s_scriptdata.map.fragLimitType;
	s_mappage.timeLimitType.curvalue = s_scriptdata.map.timeLimitType;
	s_mappage.repeat.curvalue = s_scriptdata.map.Repeat;
	s_mappage.listSource.curvalue = s_scriptdata.map.listSource;
	Q_strncpyz( s_mappage.sourceCount.field.buffer, va( "%i", s_scriptdata.map.SourceCount ), 3 );
	s_mappage.sourceType.curvalue = s_scriptdata.map.SourceType;

	if ( s_scriptdata.gametype >= GT_CTF ) {
		s_mappage.copyFrom.itemnames = copyfrom_ctf;
	} else {
		s_mappage.copyFrom.itemnames = copyfrom_items;
	}

	MapPage_SetSelected( -1 );
	MapPage_LoadMapList();
}

/*
=================
MapPage_ValidateLimitTypes
=================
*/
static void MapPage_ValidateLimitTypes( void ) {
	if ( !StartServer_IsRandomMapList( s_mappage.listSource.curvalue ) ) {
		return;
	}

	if ( s_mappage.fragLimitType.curvalue == MAP_LT_CUSTOM ) {
		s_mappage.fragLimitType.curvalue++;
		if ( s_mappage.fragLimitType.curvalue >= s_mappage.fragLimitType.numitems ) {
			s_mappage.fragLimitType.curvalue = 0;
		}
	}
	if ( s_mappage.timeLimitType.curvalue == MAP_LT_CUSTOM ) {
		s_mappage.timeLimitType.curvalue++;
		if ( s_mappage.timeLimitType.curvalue >= s_mappage.timeLimitType.numitems ) {
			s_mappage.timeLimitType.curvalue = 0;
		}
	}
}

/*
=================
MapPage_InitValues
=================
*/
static void MapPage_InitValues( void ) {
	s_mappage.gameType.curvalue = gametype_remap2[s_scriptdata.gametype];
	MapPage_LoadScriptData();
	MapPage_ValidateLimitTypes();
}

/*
=================
MapPage_SaveScriptData
=================
*/
static void MapPage_SaveScriptData( void ) {
	StartServer_SaveScriptData();
}

/*
=================
MapPage_SelectEvent
=================
*/
static void MapPage_SelectEvent( void *ptr, int event ) {
	if ( event == QM_ACTIVATED ) {
		MapPage_SetSelected( ( (menucommon_s *)ptr )->id );
	}
}

/*
=================
MapPage_SetStatusText
=================
*/
static void MapPage_SetStatusText( const char *text ) {
	if ( !text || !text[0] ) {
		s_mappage.statusText[0] = '\0';
	} else {
		Q_strncpyz( s_mappage.statusText, text, sizeof( s_mappage.statusText ) );
	}
}

/*
=================
MapPage_CustomMapCallback
=================
*/
static qboolean MapPage_CustomMapCallback( const char *info ) {
	int group;
	const char *mapname;

	group = s_scriptdata.map.SourceType;
	if ( group < 5 ) {
		return qfalse;
	}
	group -= 5;
	mapname = Info_ValueForKey( info, "map" );
	return StartServer_IsCustomMapType( mapname, group );
}

/*
=================
MapPage_UpdateSourceStatus
=================
*/
static void MapPage_UpdateSourceStatus( void ) {
	int gtIdx, idCount, nonIdCount, total, customType, count;
	const char *detail;
	const char *msg;

	gtIdx = gametype_remap2[s_scriptdata.gametype];
	idCount = s_scriptdata.map.type_count[gtIdx][0];
	nonIdCount = s_scriptdata.map.type_count[gtIdx][1];
	total = idCount + nonIdCount;

	if ( total != 0 ) {
		if ( idCount == 0 ) {
			detail = "all non-Id";
		} else if ( nonIdCount == 0 ) {
			detail = "all by Id";
		} else {
			detail = va( "%i by Id", idCount );
		}

		customType = s_mappage.sourceType.curvalue - 5;
		if ( customType >= 0 ) {
			count = UI_BuildMapListByType( NULL, 0, s_scriptdata.gametype, MapPage_CustomMapCallback );
			detail = va( "%i of this type", count );
		}

		msg = va( "There are %i maps total, %s", total, detail );
	} else {
		msg = "No maps";
	}

	MapPage_SetStatusText( msg );
}

/*
=================
MapPage_LimitStatusBar
=================
*/
static void MapPage_LimitStatusBar( void *self ) {
	UI_DrawString( 320, s_mappage.statusY, "0 = Unlimited", UI_CENTER | UI_SMALLFONT, color_white );
}

/*
=================
MapPage_MapTimeEvent
=================
*/
static void MapPage_MapTimeEvent( void *ptr, int event ) {
	int base, id;

	base = s_mappage.page * MAPS_PER_PAGE;
	id = ( (menucommon_s *)ptr )->id;
	if ( event != QM_LOSTFOCUS ) {
		return;
	}

	Q_strncpyz( s_scriptdata.map.data[id + base].timeLimit,
		s_mappage.map_time[id].field.buffer, MAX_LIMIT_LENGTH );
}

/*
=================
MapPage_MapFragEvent
=================
*/
static void MapPage_MapFragEvent( void *ptr, int event ) {
	int base, id;

	base = s_mappage.page * MAPS_PER_PAGE;
	id = ( (menucommon_s *)ptr )->id;
	if ( event != QM_LOSTFOCUS ) {
		return;
	}

	Q_strncpyz( s_scriptdata.map.data[id + base].fragLimit,
		s_mappage.map_frag[id].field.buffer, MAX_LIMIT_LENGTH );
}

/*
=================
MapPage_Event
=================
*/
static void MapPage_Event( void *ptr, int event ) {
	static char *buf;
	static int val;
	static int sel;

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_MAPPAGE_GAMETYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_SaveScriptData();
		StartServer_LoadScriptDataFromType( gametype_remap[s_mappage.gameType.curvalue] );
		MapPage_LoadScriptData();
		MapPage_UpdateInterface();
		break;

	case ID_MAPPAGE_LISTSOURCE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_SaveMapList();
		s_scriptdata.map.listSource = s_mappage.listSource.curvalue;
		StartServer_LoadMapList();
		StartServer_RefreshMapNames();
		MapPage_ValidateLimitTypes();
		MapPage_UpdateInterface();
		break;

	case ID_MAPPAGE_SOURCECOUNT:
		if ( event == QM_LOSTFOCUS ) {
			buf = s_mappage.sourceCount.field.buffer;
			val = (int)Com_Clamp( 2, 99, (float)atoi( buf ) );
			Q_strncpyz( buf, va( "%i", val ), 3 );
			s_mappage.sourceCount.field.cursor = 0;
			s_scriptdata.map.SourceCount = atoi( s_mappage.sourceCount.field.buffer );
		}
		break;

	case ID_MAPPAGE_REPEAT:
		if ( event == QM_ACTIVATED ) {
			s_scriptdata.map.Repeat = s_mappage.repeat.curvalue;
		}
		break;

	case ID_MAPPAGE_TIMETYPE:
	case ID_MAPPAGE_FRAGTYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		MapPage_ValidateLimitTypes();
		s_scriptdata.map.fragLimitType = s_mappage.fragLimitType.curvalue;
		s_scriptdata.map.timeLimitType = s_mappage.timeLimitType.curvalue;
		MapPage_UpdateInterface();
		break;

	case ID_MAPPAGE_TIMELIMIT:
		if ( event == QM_LOSTFOCUS ) {
			buf = s_mappage.timeLimit.field.buffer;
			if ( atoi( buf ) < 0 ) {
				Q_strncpyz( buf, "0", 3 );
				s_mappage.timeLimit.field.cursor = 0;
			}
			s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, (float)atoi( s_mappage.timeLimit.field.buffer ) );
		}
		break;

	case ID_MAPPAGE_FRAGLIMIT:
		if ( event == QM_LOSTFOCUS ) {
			buf = s_mappage.fragLimit.field.buffer;
			if ( atoi( buf ) < 0 ) {
				Q_strncpyz( buf, "0", 3 );
				s_mappage.fragLimit.field.cursor = 0;
			}
			s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, (float)atoi( s_mappage.fragLimit.field.buffer ) );
		}
		break;

	case ID_MAPPAGE_DELETE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		sel = s_mappage.selected;
		if ( sel == -1 ) {
			break;
		}
		val = s_mappage.page * MAPS_PER_PAGE;
		StartServer_DeleteMap( val + sel );
		if ( val + sel == s_scriptdata.map.num_maps ) {
			if ( sel == 0 ) {
				if ( s_mappage.page > 0 ) {
					s_mappage.page--;
					sel = MAPS_PER_PAGE - 1;
				} else {
					sel = -1;
				}
			} else {
				sel--;
			}
			MapPage_SetSelected( sel );
		}
		MapPage_LoadMapList();
		MapPage_UpdateInterface();
		break;

	case ID_MAPPAGE_UP:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		sel = s_mappage.selected;
		if ( sel == -1 ) {
			break;
		}
		val = s_mappage.page * MAPS_PER_PAGE;
		if ( StartServer_SwapMaps( val + sel, val + sel - 1 ) ) {
			if ( sel > 0 ) {
				sel--;
			} else if ( s_mappage.page > 0 ) {
				s_mappage.page--;
				sel = MAPS_PER_PAGE - 1;
			}
		}
		MapPage_LoadMapList();
		MapPage_UpdateInterface();
		if ( sel != s_mappage.selected ) {
			MapPage_SetSelected( sel );
		}
		break;

	case ID_MAPPAGE_DOWN:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		sel = s_mappage.selected;
		if ( sel == -1 ) {
			break;
		}
		val = s_mappage.page * MAPS_PER_PAGE;
		if ( StartServer_SwapMaps( val + sel, val + sel + 1 ) ) {
			if ( sel < MAPS_PER_PAGE - 1 ) {
				sel++;
			} else if ( val + sel + 1 < s_scriptdata.map.num_maps ) {
				s_mappage.page++;
				sel = 0;
			}
		}
		MapPage_LoadMapList();
		MapPage_UpdateInterface();
		if ( sel != s_mappage.selected ) {
			MapPage_SetSelected( sel );
		}
		break;

	case ID_MAPPAGE_PAGE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		s_mappage.page++;
		if ( s_mappage.page == StartServer_MapPageCount() ) {
			s_mappage.page = 0;
		}
		MapPage_SetSelected( -1 );
		MapPage_LoadMapList();
		MapPage_UpdateInterface();
		break;

	case ID_MAPPAGE_COPYFROM:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		MapPage_UpdateCopyControls();
		break;

	case ID_MAPPAGE_ACTION:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		MapPage_DoAction();
		break;

	case ID_MAPPAGE_SOURCETYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		MapPage_UpdateSourceStatus();
		s_scriptdata.map.SourceType = s_mappage.sourceType.curvalue;
		break;
	}
}

/*
=================
MapPage_CommonEvent
=================
*/
static void MapPage_CommonEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	MapPage_SaveScriptData();

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVERCOMMON_SERVER:
		StartServer_BotPage_MenuInit();
		StartServer_ItemPage_MenuInit( qfalse );
		StartServer_ServerPage_MenuInit();
		break;
	case ID_SERVERCOMMON_BOTS:
		StartServer_BotPage_MenuInit();
		break;
	case ID_SERVERCOMMON_ITEMS:
		StartServer_BotPage_MenuInit();
		StartServer_ItemPage_MenuInit( qfalse );
		break;
	case ID_SERVERCOMMON_BACK:
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_FIGHT:
		StartServer_CreateServer( NULL );
		break;
	}
}

/*
=================
MapPage_MapNameEvent
=================
*/
static void MapPage_MapNameEvent( void *ptr, int event ) {
	int index;

	index = ( (menucommon_s *)ptr )->id + s_mappage.page * MAPS_PER_PAGE;
	switch ( event ) {
	case QM_ACTIVATED:
		StartServer_MapSelect( s_scriptdata.gametype, index, s_scriptdata.map.data[index].shortName );
		break;
	case QM_GOTFOCUS:
		if ( index < s_scriptdata.map.num_maps ) {
			StartServer_InitMapPicture( &s_mappage.mapinfo, s_scriptdata.map.data[index].shortName );
		}
		break;
	}
}

/*
=================
MapPage_PageTextInit
=================
*/
static void MapPage_PageTextInit( menutext_s *t ) {
	int len, cw, ch;

	if ( t->generic.name )
		len = strlen( t->generic.name );
	else
		len = 0;

	if ( t->generic.flags & QMF_SMALLFONT ) {
		ch = SMALLCHAR_HEIGHT;
		cw = SMALLCHAR_WIDTH;
	} else {
		ch = BIGCHAR_HEIGHT;
		cw = BIGCHAR_WIDTH;
	}

	t->generic.left = t->generic.x;
	t->generic.right = t->generic.x + len * cw;
	t->generic.top = t->generic.y;
	t->generic.bottom = t->generic.y + ch;
}

/*
=================
MapPage_PageTextDraw
=================
*/
static void MapPage_PageTextDraw( void *self ) {
	menutext_s *t;
	float *color;
	int x, y, style;
	qboolean focus;

	t = (menutext_s *)self;
	x = t->generic.x;
	y = t->generic.y;
	style = UI_SMALLFONT;
	focus = ( t->generic.parent->cursor == t->generic.menuPosition );

	if ( t->generic.flags & QMF_GRAYED ) {
		color = text_color_disabled;
	} else if ( focus ) {
		color = text_color_highlight;
		style |= UI_PULSE;
	} else if ( t->generic.flags & QMF_BLINK ) {
		color = text_color_highlight;
		style |= UI_BLINK;
	} else {
		color = text_color_normal;
	}

	if ( focus ) {
		UI_FillRect( (float)t->generic.left, (float)t->generic.top,
			(float)( t->generic.right - t->generic.left + 1 ),
			(float)( t->generic.bottom - t->generic.top + 1 ), listbar_color );
	}

	UI_DrawString( x, y, t->generic.name, style, color );
}

/*
=================
MapPage_SourceStatusBar
=================
*/
static void MapPage_SourceStatusBar( void *self ) {
	UI_DrawString( 320, s_mappage.statusY, s_mappage.statusText, UI_CENTER | UI_SMALLFONT, color_white );
}

/*
=================
MapPage_MenuDraw
=================
*/
static void MapPage_MenuDraw( void ) {
	int count, i;
	qboolean excluded;
	float alpha;
	menucommon_s *m;

	if ( uis.firstdraw ) {
		MapPage_InitValues();
		MapPage_UpdateInterface();
	}

	excluded = qfalse;
	if ( s_scriptdata.map.listSource == MAP_MS_RANDOMEXCLUDE ) {
		excluded = qtrue;
	}
	StartServer_BackgroundDraw( excluded );

	count = s_scriptdata.map.num_maps - s_mappage.page * MAPS_PER_PAGE;
	if ( count > MAPS_PER_PAGE ) {
		count = MAPS_PER_PAGE;
	}

	for ( i = 0; i < count; i++ ) {
		m = &s_mappage.map_name[i].generic;
		if ( m->flags & ( QMF_HIDDEN | QMF_GRAYED | QMF_INACTIVE ) ) {
			continue;
		}
		if ( UI_CursorInRect( m->left, m->top, m->right - m->left, m->bottom - m->top ) ) {
			s_mappage.mapfadetime = uis.realtime + 1000;
			break;
		}
	}

	if ( uis.realtime < s_mappage.mapfadetime ) {
		alpha = (float)( s_mappage.mapfadetime - uis.realtime ) / 1000.0f;
		color_fade_white[3] = alpha;
		color_fade_red[3] = alpha;

		trap_R_SetColor( color_fade_red );
		UI_DrawNamedPic( 494.0f, 17.0f, 144.0f, 106.0f, MAPPAGE_MAPFOCUS );
		trap_R_SetColor( NULL );

		StartServer_DrawMapPicture( 504, 24, 124, 85, &s_mappage.mapinfo, color_fade_white );
	}

	Menu_Draw( &s_mappage.menu );
}

/*
=================
StartServer_MapPage_MenuInit
=================
*/
void StartServer_MapPage_MenuInit( void ) {
	menuframework_s *menu;
	int y, i;

	memset( &s_mappage, 0, sizeof( mappage_t ) );

	StartServer_MapPage_Cache();

	menu = &s_mappage.menu;
	menu->wrapAround = qtrue;
	menu->fullscreen = qtrue;
	menu->draw = MapPage_MenuDraw;

	StartServer_CommonControls_Init( menu, &s_mappage.common, MapPage_CommonEvent, SERVERPAGE_MAPS );

	s_mappage.selected = -1;
	y = GAMETYPECOLUMN_Y;

	s_mappage.gameType.generic.type			= MTYPE_SPINCONTROL;
	s_mappage.gameType.generic.name			= "Game Type:";
	s_mappage.gameType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.gameType.generic.id			= ID_MAPPAGE_GAMETYPE;
	s_mappage.gameType.generic.callback		= MapPage_Event;
	s_mappage.gameType.generic.x			= 320;
	s_mappage.gameType.generic.y			= y;
	s_mappage.gameType.itemnames			= gametype_items;

	s_mappage.gameTypeIcon.generic.type		= MTYPE_BITMAP;
	s_mappage.gameTypeIcon.generic.flags	= QMF_INACTIVE;
	s_mappage.gameTypeIcon.generic.x		= GAMETYPEICON_X;
	s_mappage.gameTypeIcon.generic.y		= y;
	s_mappage.gameTypeIcon.width			= 32;
	s_mappage.gameTypeIcon.height			= 32;

	y += LINE_HEIGHT;
	s_mappage.listSource.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.listSource.generic.name		= "Map Source:";
	s_mappage.listSource.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.listSource.generic.id			= ID_MAPPAGE_LISTSOURCE;
	s_mappage.listSource.generic.callback	= MapPage_Event;
	s_mappage.listSource.generic.x			= 320;
	s_mappage.listSource.generic.y			= y;
	s_mappage.listSource.itemnames			= mapsource_items;

	y += 2 * LINE_HEIGHT;
	s_mappage.timeLimitType.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.timeLimitType.generic.name		= "Time limit:";
	s_mappage.timeLimitType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.timeLimitType.generic.id			= ID_MAPPAGE_TIMETYPE;
	s_mappage.timeLimitType.generic.callback	= MapPage_Event;
	s_mappage.timeLimitType.generic.x			= 144;
	s_mappage.timeLimitType.generic.y			= y;
	s_mappage.timeLimitType.itemnames			= timelimittype_items;

	s_mappage.timeLimit.generic.type		= MTYPE_FIELD;
	s_mappage.timeLimit.generic.name		= NULL;
	s_mappage.timeLimit.generic.flags		= QMF_NUMBERSONLY | QMF_SMALLFONT;
	s_mappage.timeLimit.generic.x			= 216;
	s_mappage.timeLimit.generic.y			= y;
	s_mappage.timeLimit.generic.id			= ID_MAPPAGE_TIMELIMIT;
	s_mappage.timeLimit.generic.callback	= MapPage_Event;
	s_mappage.timeLimit.generic.statusbar	= MapPage_LimitStatusBar;
	s_mappage.timeLimit.field.widthInChars	= 3;
	s_mappage.timeLimit.field.maxchars		= 3;

	s_mappage.sourceCount.generic.type			= MTYPE_FIELD;
	s_mappage.sourceCount.generic.name			= "Randomly choose:";
	s_mappage.sourceCount.generic.flags			= QMF_NUMBERSONLY | QMF_SMALLFONT;
	s_mappage.sourceCount.generic.x				= 480;
	s_mappage.sourceCount.generic.y				= y;
	s_mappage.sourceCount.generic.id			= ID_MAPPAGE_SOURCECOUNT;
	s_mappage.sourceCount.generic.callback		= MapPage_Event;
	s_mappage.sourceCount.field.widthInChars	= 3;
	s_mappage.sourceCount.field.maxchars		= 2;

	s_mappage.sourceType.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.sourceType.generic.name		= NULL;
	s_mappage.sourceType.generic.flags		= QMF_NUMBERSONLY | QMF_SMALLFONT;
	s_mappage.sourceType.generic.x			= 512;
	s_mappage.sourceType.generic.y			= y;
	s_mappage.sourceType.generic.id			= ID_MAPPAGE_SOURCETYPE;
	s_mappage.sourceType.generic.callback	= MapPage_Event;
	s_mappage.sourceType.generic.statusbar	= MapPage_SourceStatusBar;
	s_mappage.sourceType.itemnames			= randommaptype_items;

	y += LINE_HEIGHT;
	s_mappage.fragLimitType.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.fragLimitType.generic.name		= NULL;
	s_mappage.fragLimitType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.fragLimitType.generic.id			= ID_MAPPAGE_FRAGTYPE;
	s_mappage.fragLimitType.generic.callback	= MapPage_Event;
	s_mappage.fragLimitType.generic.x			= 144;
	s_mappage.fragLimitType.generic.y			= y;
	s_mappage.fragLimitType.itemnames			= fraglimittype_items;

	s_mappage.fragLimit.generic.type		= MTYPE_FIELD;
	s_mappage.fragLimit.generic.name		= NULL;
	s_mappage.fragLimit.generic.flags		= QMF_NUMBERSONLY | QMF_SMALLFONT;
	s_mappage.fragLimit.generic.x			= 216;
	s_mappage.fragLimit.generic.y			= y;
	s_mappage.fragLimit.generic.id			= ID_MAPPAGE_FRAGLIMIT;
	s_mappage.fragLimit.generic.callback	= MapPage_Event;
	s_mappage.fragLimit.generic.statusbar	= MapPage_LimitStatusBar;
	s_mappage.fragLimit.field.widthInChars	= 3;
	s_mappage.fragLimit.field.maxchars		= 3;

	s_mappage.repeat.generic.type		= MTYPE_RADIOBUTTON;
	s_mappage.repeat.generic.name		= "Repeat forever:";
	s_mappage.repeat.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.repeat.generic.id			= ID_MAPPAGE_REPEAT;
	s_mappage.repeat.generic.callback	= MapPage_Event;
	s_mappage.repeat.generic.x			= 480;
	s_mappage.repeat.generic.y			= y;

	y += 2 * LINE_HEIGHT;
	s_mappage.titleMap.generic.type		= MTYPE_TEXT;
	s_mappage.titleMap.generic.x		= 104;
	s_mappage.titleMap.generic.y		= y;
	s_mappage.titleMap.style			= UI_SMALLFONT;
	s_mappage.titleMap.string			= "Map";
	s_mappage.titleMap.color			= color_white;

	s_mappage.titleName.generic.type	= MTYPE_TEXT;
	s_mappage.titleName.generic.x		= 240;
	s_mappage.titleName.generic.y		= y;
	s_mappage.titleName.style			= UI_SMALLFONT;
	s_mappage.titleName.string			= "Name";
	s_mappage.titleName.color			= color_white;

	s_mappage.titleFrags.generic.type	= MTYPE_TEXT;
	s_mappage.titleFrags.generic.x		= 544;
	s_mappage.titleFrags.generic.y		= y;
	s_mappage.titleFrags.style			= UI_CENTER | UI_SMALLFONT;
	s_mappage.titleFrags.string			= NULL;
	s_mappage.titleFrags.color			= color_white;

	s_mappage.titleTime.generic.type	= MTYPE_TEXT;
	s_mappage.titleTime.generic.x		= 608;
	s_mappage.titleTime.generic.y		= y;
	s_mappage.titleTime.style			= UI_CENTER | UI_SMALLFONT;
	s_mappage.titleTime.string			= "Time";
	s_mappage.titleTime.color			= color_white;

	s_mappage.arrows.generic.type		= MTYPE_BITMAP;
	s_mappage.arrows.generic.name		= MAPPAGE_ARROWS_VERT0;
	s_mappage.arrows.generic.flags		= QMF_INACTIVE;
	s_mappage.arrows.generic.x			= 8;
	s_mappage.arrows.generic.y			= y;
	s_mappage.arrows.width				= 64;
	s_mappage.arrows.height				= 128;

	s_mappage.up.generic.type			= MTYPE_BITMAP;
	s_mappage.up.generic.flags			= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mappage.up.generic.callback		= MapPage_Event;
	s_mappage.up.generic.id				= ID_MAPPAGE_UP;
	s_mappage.up.generic.x				= 8;
	s_mappage.up.generic.y				= y;
	s_mappage.up.width					= 64;
	s_mappage.up.height					= 64;
	s_mappage.up.focuspic				= MAPPAGE_ARROWS_TOP;

	s_mappage.down.generic.type			= MTYPE_BITMAP;
	s_mappage.down.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mappage.down.generic.callback		= MapPage_Event;
	s_mappage.down.generic.id			= ID_MAPPAGE_DOWN;
	s_mappage.down.generic.x			= 8;
	s_mappage.down.generic.y			= y + 64;
	s_mappage.down.width				= 64;
	s_mappage.down.height				= 64;
	s_mappage.down.focuspic				= MAPPAGE_ARROWS_BOT;

	s_mappage.del.generic.type			= MTYPE_BITMAP;
	s_mappage.del.generic.name			= MAPPAGE_DEL0;
	s_mappage.del.generic.flags			= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mappage.del.generic.callback		= MapPage_Event;
	s_mappage.del.generic.id			= ID_MAPPAGE_DELETE;
	s_mappage.del.generic.x				= 8;
	s_mappage.del.generic.y				= y + 128;
	s_mappage.del.width					= 48;
	s_mappage.del.height				= 96;
	s_mappage.del.focuspic				= MAPPAGE_DEL1;

	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		y += 22;

		s_mappage.map_selected[i].generic.type		= MTYPE_BITMAP;
		s_mappage.map_selected[i].generic.name		= MAPPAGE_SWITCH_OFF;
		s_mappage.map_selected[i].generic.flags		= QMF_PULSEIFFOCUS;
		s_mappage.map_selected[i].generic.x			= 84;
		s_mappage.map_selected[i].generic.y			= y;
		s_mappage.map_selected[i].generic.id		= i;
		s_mappage.map_selected[i].generic.callback	= MapPage_SelectEvent;
		s_mappage.map_selected[i].generic.ownerdraw	= StartServer_SelectionDraw;
		s_mappage.map_selected[i].width				= 16;
		s_mappage.map_selected[i].height			= 16;
		s_mappage.map_selected[i].focuspic			= MAPPAGE_SWITCH_ON;

		s_mappage.map_name[i].generic.type		= MTYPE_TEXT;
		s_mappage.map_name[i].generic.flags		= QMF_NODEFAULTINIT | QMF_SMALLFONT;
		s_mappage.map_name[i].generic.x			= 104;
		s_mappage.map_name[i].generic.y			= y;
		s_mappage.map_name[i].generic.id		= i;
		s_mappage.map_name[i].generic.callback	= MapPage_MapNameEvent;
		s_mappage.map_name[i].generic.ownerdraw	= MapPage_MapNameDraw;
		s_mappage.map_name[i].generic.top		= y;
		s_mappage.map_name[i].generic.bottom	= y + 16;
		s_mappage.map_name[i].generic.left		= 100;
		s_mappage.map_name[i].generic.right		= 524;
		s_mappage.map_name[i].style				= UI_SMALLFONT;
		s_mappage.map_name[i].color				= color_orange;

		s_mappage.map_frag[i].generic.type		= MTYPE_FIELD;
		s_mappage.map_frag[i].generic.name		= NULL;
		s_mappage.map_frag[i].generic.flags		= QMF_PULSEIFFOCUS | QMF_NUMBERSONLY | QMF_SMALLFONT;
		s_mappage.map_frag[i].generic.x			= 528;
		s_mappage.map_frag[i].generic.y			= y;
		s_mappage.map_frag[i].generic.id		= i;
		s_mappage.map_frag[i].generic.callback	= MapPage_MapFragEvent;
		s_mappage.map_frag[i].generic.statusbar	= MapPage_LimitStatusBar;
		s_mappage.map_frag[i].field.widthInChars = 3;
		s_mappage.map_frag[i].field.maxchars	= 3;

		s_mappage.map_time[i].generic.type		= MTYPE_FIELD;
		s_mappage.map_time[i].generic.name		= NULL;
		s_mappage.map_time[i].generic.flags		= QMF_PULSEIFFOCUS | QMF_NUMBERSONLY | QMF_SMALLFONT;
		s_mappage.map_time[i].generic.x			= 592;
		s_mappage.map_time[i].generic.y			= y;
		s_mappage.map_time[i].generic.id		= i;
		s_mappage.map_time[i].generic.callback	= MapPage_MapTimeEvent;
		s_mappage.map_time[i].generic.statusbar	= MapPage_LimitStatusBar;
		s_mappage.map_time[i].field.widthInChars = 3;
		s_mappage.map_time[i].field.maxchars	= 3;
	}

	y += 2 * LINE_HEIGHT;
	s_mappage.mapPage.generic.type		= MTYPE_TEXT;
	s_mappage.mapPage.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.mapPage.generic.callback	= MapPage_Event;
	s_mappage.mapPage.generic.id		= ID_MAPPAGE_PAGE;
	s_mappage.mapPage.generic.x			= 104;
	s_mappage.mapPage.generic.y			= y;
	s_mappage.mapPage.generic.ownerdraw	= MapPage_PageTextDraw;
	s_mappage.mapPage.generic.name		= s_mappage.pageText;
	s_mappage.mapPage.color				= text_color_normal;
	MapPage_UpdatePageText();

	s_mappage.copyFrom.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.copyFrom.generic.flags	= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.copyFrom.generic.id		= ID_MAPPAGE_COPYFROM;
	s_mappage.copyFrom.generic.name		= "Delete all";
	s_mappage.copyFrom.generic.callback	= MapPage_Event;
	s_mappage.copyFrom.generic.x		= 392;
	s_mappage.copyFrom.generic.y		= y;
	s_mappage.copyFrom.itemnames		= copyfrom_items;

	s_mappage.copyTo.generic.type		= MTYPE_SPINCONTROL;
	s_mappage.copyTo.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mappage.copyTo.generic.name		= "to";
	s_mappage.copyTo.generic.x			= 392;
	s_mappage.copyTo.generic.y			= y + LINE_HEIGHT;
	s_mappage.copyTo.itemnames			= copyto_items;

	s_mappage.action.generic.type		= MTYPE_BITMAP;
	s_mappage.action.generic.name		= MAPPAGE_ACTION0;
	s_mappage.action.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mappage.action.generic.callback	= MapPage_Event;
	s_mappage.action.generic.id			= ID_MAPPAGE_ACTION;
	s_mappage.action.generic.x			= 240;
	s_mappage.action.generic.y			= y;
	s_mappage.action.width				= 64;
	s_mappage.action.height				= 32;
	s_mappage.action.focuspic			= MAPPAGE_ACTION1;

	s_mappage.uie_logo.generic.type		= MTYPE_BITMAP;
	s_mappage.uie_logo.generic.flags	= QMF_INACTIVE | QMF_HIGHLIGHT;
	s_mappage.uie_logo.generic.x		= 570;
	s_mappage.uie_logo.generic.y		= 400;
	s_mappage.uie_logo.width			= 64;
	s_mappage.uie_logo.height			= 16;
	s_mappage.uie_logo.focuspic			= MAPPAGE_UIE_NAME;
	s_mappage.uie_logo.focuscolor		= uie_name_color;

	y += 50;
	s_mappage.statusY = y;

	StartServer_LoadCustomMapData();

	Menu_AddItem( menu, &s_mappage.gameType );
	Menu_AddItem( menu, &s_mappage.gameTypeIcon );
	Menu_AddItem( menu, &s_mappage.timeLimitType );
	Menu_AddItem( menu, &s_mappage.timeLimit );
	Menu_AddItem( menu, &s_mappage.repeat );
	Menu_AddItem( menu, &s_mappage.fragLimitType );
	Menu_AddItem( menu, &s_mappage.fragLimit );
	Menu_AddItem( menu, &s_mappage.listSource );
	Menu_AddItem( menu, &s_mappage.sourceCount );
	Menu_AddItem( menu, &s_mappage.sourceType );

	Menu_AddItem( menu, &s_mappage.titleMap );
	Menu_AddItem( menu, &s_mappage.titleName );
	Menu_AddItem( menu, &s_mappage.titleFrags );
	Menu_AddItem( menu, &s_mappage.titleTime );

	MapPage_PageTextInit( &s_mappage.mapPage );
	Menu_AddItem( menu, &s_mappage.mapPage );

	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		Menu_AddItem( menu, &s_mappage.map_selected[i] );
		Menu_AddItem( menu, &s_mappage.map_name[i] );
		Menu_AddItem( menu, &s_mappage.map_frag[i] );
		Menu_AddItem( menu, &s_mappage.map_time[i] );
	}

	Menu_AddItem( menu, &s_mappage.arrows );
	Menu_AddItem( menu, &s_mappage.up );
	Menu_AddItem( menu, &s_mappage.down );
	Menu_AddItem( menu, &s_mappage.del );
	Menu_AddItem( menu, &s_mappage.copyFrom );
	Menu_AddItem( menu, &s_mappage.copyTo );
	Menu_AddItem( menu, &s_mappage.action );

	if ( ( ( rand() & 0x7fff ) / 32767.0f ) < 0.1f ) {
		Menu_AddItem( menu, &s_mappage.uie_logo );
	}

	UI_PushMenu( &s_mappage.menu );
}

/*
=================
UI_StartServerMenu
=================
*/
void UI_StartServerMenu( qboolean multiplayer ) {
	StartServer_Cache();
	StartServer_InitScriptData( multiplayer );
	StartServer_MapPage_MenuInit();
}
