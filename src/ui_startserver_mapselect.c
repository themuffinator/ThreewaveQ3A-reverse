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
// ui_startserver_mapselect.c -- UI Enhanced v1.0 Map Select grid / list / multi-select menu
//
#include "ui_startserver_q3.h"

#define MAPSEL_ARROWS0			"menu/art/arrows_horz_0"
#define MAPSEL_ARROWS_RIGHT		"menu/art/arrows_horz_right"
#define MAPSEL_ARROWS_LEFT		"menu/art/arrows_horz_left"
#define MAPSEL_BACK0			"menu/art/back_0"
#define MAPSEL_BACK1			"menu/art/back_1"
#define MAPSEL_ACCEPT0			"menu/art/accept_0"
#define MAPSEL_ACCEPT1			"menu/art/accept_1"
#define MAPSEL_UNKNOWNMAP		"menu/art/unknownmap"
#define MAPSEL_MAPFOCUS			"menu/uie_art/mapfocus"
#define MAPSEL_MAPS_SELECTED	"menu/art/maps_selected"
#define MAPSEL_UIE_NAME			"menu/uie_art/uie_name"

#define MAX_MAPSEL_PICS			12
#define MAX_MAPSEL_LIST			36
#define MAX_MAPSEL_MAPS			512
#define MAX_MAPSEL_MULTI		32

#define ID_MAPSEL_BACK			10
#define ID_MAPSEL_NEXT			11
#define ID_MAPSEL_PREV			12
#define ID_MAPSEL_ACCEPT		13
#define ID_MAPSEL_ALLMAPS		14
#define ID_MAPSEL_FILTER		15
#define ID_MAPSEL_ICONS			16
#define ID_MAPSEL_MULTISEL		17
#define ID_MAPSEL_LISTVIEW		18

typedef struct mapselect_s {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		mappics[MAX_MAPSEL_PICS];
	menubitmap_s		icon1;
	menubitmap_s		icon2;
	menubitmap_s		arrows;
	menubitmap_s		nextpage;
	menubitmap_s		prevpage;
	menubitmap_s		back;
	menubitmap_s		accept;
	menutext_s			gametypeTitle;
	menuradiobutton_s	allmaps;
	menulist_s			mapfilter;
	menulist_s			icons;
	menuradiobutton_s	multisel;
	menuradiobutton_s	listview;
	menulist_s			maplist;
	menubitmap_s		uie_logo;

	int					gametype;
	int					nummaps;
	int					maxpages;
	int					page;
	int					currentmap;
	int					targetIndex;
	qboolean			nomaps;
	int					mapsPerPage;

	mappic_t			mapinfo[MAX_MAPSEL_LIST];
	const char			*maplist_ptrs[MAX_MAPSEL_LIST];
	float				*map_color[MAX_MAPSEL_LIST];

	int					map_arenas[MAX_MAPSEL_MAPS];
	char				map_longname[MAX_MAPSEL_MAPS][64];
	char				map_wrappedname[MAX_MAPSEL_MAPS][64];
	int					map_wrapoffset[MAX_MAPSEL_MAPS];

	int					previewY;
	int					multisel_list[MAX_MAPSEL_MULTI];
	int					multisel_count;
} mapselect_t;

static mapselect_t s_mapselect;

const char *mapfilter_items[MAX_CUSTOM_MAPTYPES + 4] = {
	"Off",
	"Id",
	"Others",
	NULL
};

static const char *mapicons_items[] = {
	"All",
	"Custom",
	"None",
	NULL
};

static int last_gametype = -1;
static int last_allmaps = 0;
static int last_mapfilter = 0;

static vec4_t mapsel_color_nomaps = { 0.75f, 0.0f, 0.0f, 1.0f };

/*
=================
MapSelect_FindMultiSel
=================
*/
static int MapSelect_FindMultiSel( int mapIdx ) {
	int i;

	for ( i = 0; i < s_mapselect.multisel_count; i++ ) {
		if ( s_mapselect.multisel_list[i] == mapIdx ) {
			return i;
		}
	}
	return -1;
}

/*
=================
MapSelect_RemoveMultiSel
=================
*/
static void MapSelect_RemoveMultiSel( int pos ) {
	int i;

	if ( pos < 0 || pos >= s_mapselect.multisel_count ) {
		return;
	}

	for ( i = pos; i < s_mapselect.multisel_count - 1; i++ ) {
		s_mapselect.multisel_list[i] = s_mapselect.multisel_list[i + 1];
	}
	s_mapselect.multisel_count--;
}

/*
=================
MapSelect_ToggleMultiSel
=================
*/
static void MapSelect_ToggleMultiSel( int mapIdx ) {
	int pos;

	if ( s_mapselect.multisel_count == MAX_MAPSEL_MULTI || mapIdx < 0 ) {
		return;
	}

	pos = MapSelect_FindMultiSel( mapIdx );
	if ( pos >= 0 ) {
		MapSelect_RemoveMultiSel( pos );
	} else {
		s_mapselect.multisel_list[s_mapselect.multisel_count] = mapIdx;
		s_mapselect.multisel_count++;
	}
}

/*
=================
MapSelect_ClearMultiSel
=================
*/
static void MapSelect_ClearMultiSel( void ) {
	s_mapselect.multisel_count = 0;
}

/*
=================
MapSelect_ToggleMultiMode
=================
*/
static void MapSelect_ToggleMultiMode( void ) {
	trap_Cvar_SetValue( "uie_map_multisel", s_mapselect.multisel.curvalue );

	if ( s_mapselect.multisel.curvalue ) {
		if ( s_mapselect.multisel_count > 0 && s_mapselect.currentmap != s_mapselect.multisel_list[0] ) {
			MapSelect_ClearMultiSel();
			MapSelect_ToggleMultiSel( s_mapselect.currentmap );
		} else if ( s_mapselect.multisel_count == 0 ) {
			MapSelect_ToggleMultiSel( s_mapselect.currentmap );
		}
		s_mapselect.currentmap = -1;
	} else {
		if ( s_mapselect.multisel_count != 0 ) {
			s_mapselect.currentmap = s_mapselect.multisel_list[0];
		} else {
			s_mapselect.currentmap = -1;
		}
	}
}

/*
=================
MapSelect_GetCellSize
=================
*/
static void MapSelect_GetCellSize( int *h, int *w ) {
	*w = 160;
	*h = 116;
}

/*
=================
MapSelect_CalcPages
=================
*/
static void MapSelect_CalcPages( void ) {
	if ( s_mapselect.listview.curvalue ) {
		s_mapselect.mapsPerPage = MAX_MAPSEL_LIST;
	} else {
		s_mapselect.mapsPerPage = MAX_MAPSEL_PICS;
	}
	s_mapselect.maxpages = s_mapselect.nummaps / s_mapselect.mapsPerPage;
	if ( s_mapselect.nummaps % s_mapselect.mapsPerPage ) {
		s_mapselect.maxpages++;
	}
	s_mapselect.page = 0;
	if ( s_mapselect.currentmap >= 0 ) {
		s_mapselect.page = s_mapselect.currentmap / s_mapselect.mapsPerPage;
	}
}

/*
=================
MapSelect_FindMapByName
=================
*/
static int MapSelect_FindMapByName( const char *mapname ) {
	int i;
	const char *info;

	if ( !mapname || !mapname[0] ) {
		return -1;
	}

	for ( i = 0; i < s_mapselect.nummaps; i++ ) {
		info = UI_GetArenaInfoByNumber( s_mapselect.map_arenas[i] );
		if ( !Q_stricmp( mapname, Info_ValueForKey( info, "map" ) ) ) {
			return i;
		}
	}

	return -1;
}

/*
=================
MapSelect_MapInGametype
=================
*/
static qboolean MapSelect_MapInGametype( const char *mapname ) {
	const char *info;
	const char *name;
	int i, bits, count, matchbits;

	if ( !mapname || !mapname[0] ) {
		return qtrue;
	}

	count = UI_GetNumArenas();
	if ( count > MAX_MAPSEL_MAPS ) {
		count = MAX_MAPSEL_MAPS;
	}

	matchbits = 1 << s_mapselect.gametype;
	if ( s_mapselect.gametype == GT_FFA ) {
		matchbits |= ( 1 << GT_SINGLE_PLAYER );
	}
	if ( s_mapselect.gametype == GT_CCTF || s_mapselect.gametype == GT_CTFS ) {
		matchbits = ( 1 << GT_CTF );
	}

	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !info ) {
			continue;
		}
		name = Info_ValueForKey( info, "map" );
		if ( !name || !name[0] ) {
			continue;
		}
		bits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );
		if ( !( bits & matchbits ) ) {
			continue;
		}
		if ( !Q_stricmp( mapname, name ) ) {
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
MapSelect_FilterCheck
=================
*/
static qboolean MapSelect_FilterCheck( const char *mapname ) {
	int custom;
	qboolean isId;

	if ( s_mapselect.mapfilter.curvalue == 0 ) {
		return qtrue;
	}
	if ( s_mapselect.mapfilter.curvalue < 3 ) {
		isId = StartServer_IsIdMap( mapname );
		if ( s_mapselect.mapfilter.curvalue == 2 ) {
			if ( isId ) {
				return qfalse;
			}
			return qtrue;
		}
		return isId;
	}
	custom = s_mapselect.mapfilter.curvalue - 3;
	return StartServer_IsCustomMapType( mapname, custom );
}

/*
=================
MapSelect_UpdateIcons
=================
*/
static void MapSelect_UpdateIcons( void ) {
	int custom;
	menubitmap_s *iconA;
	int gt;
	menubitmap_s *iconB;

	iconA = &s_mapselect.icon1;
	iconB = &s_mapselect.icon2;

	gt = s_mapselect.gametype;
	if ( s_mapselect.allmaps.curvalue ) {
		gt = -1;
	}
	custom = s_mapselect.mapfilter.curvalue - 3;
	if ( custom >= 0 ) {
		iconB = iconA;
		iconA = &s_mapselect.icon2;
	}

	StartServer_SetIconFromGameType( iconA, gt, qfalse );
	StartServer_SetIconFromGameType( iconB, custom, qtrue );
}

/*
=================
MapSelect_AcceptArena
=================
*/
static qboolean MapSelect_AcceptArena( const char *info, int matchbits, qboolean precache ) {
	char *map;
	int bits;

	map = Info_ValueForKey( info, "map" );
	if ( !map || !map[0] ) {
		return qfalse;
	}

	bits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );
	if ( !( bits & matchbits ) && !s_mapselect.allmaps.curvalue ) {
		return qfalse;
	}

	if ( !MapSelect_FilterCheck( map ) ) {
		return qfalse;
	}

	if ( precache ) {
		trap_R_RegisterShaderNoMip( va( "levelshots/%s.tga", map ) );
	}

	return qtrue;
}

/*
=================
MapSelect_BuildMapList
=================
*/
static void MapSelect_BuildMapList( const char *selectMap, qboolean precache ) {
	int count, matchbits, i, j;
	int wrapOffset, maxLineLen, lastSpace, lineLen;
	const char *info;
	char *str;

	count = UI_GetNumArenas();
	if ( count > MAX_MAPSEL_MAPS ) {
		count = MAX_MAPSEL_MAPS;
	}
	s_mapselect.nummaps = 0;

	matchbits = 1 << s_mapselect.gametype;
	if ( s_mapselect.gametype == GT_FFA ) {
		matchbits |= ( 1 << GT_SINGLE_PLAYER );
	}
	if ( s_mapselect.gametype == 6 || s_mapselect.gametype == 5 ) {
		matchbits = ( 1 << GT_CTF );
	}

	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !info || !MapSelect_AcceptArena( info, matchbits, precache ) ) {
			if ( !info ) {
				trap_Print( va( "Load Map error (%i)\n", i ) );
			}
			continue;
		}

		s_mapselect.map_arenas[s_mapselect.nummaps] = i;
		Q_strncpyz( s_mapselect.map_longname[s_mapselect.nummaps], Info_ValueForKey( info, "longname" ), 64 );
		Q_strncpyz( s_mapselect.map_wrappedname[s_mapselect.nummaps], s_mapselect.map_longname[s_mapselect.nummaps], 64 );

		str = s_mapselect.map_wrappedname[s_mapselect.nummaps];
		str[63] = '\0';
		maxLineLen = 19;
		lastSpace = 0;
		lineLen = 0;
		wrapOffset = 0;
		for ( j = 0; j < 64; j++ ) {
			if ( str[j] == '\0' ) {
				break;
			}
			if ( str[j] == ' ' ) {
				lastSpace = j;
			}
			lineLen++;
			if ( ( lineLen % maxLineLen ) == 0 ) {
				if ( lastSpace != 0 ) {
					str[lastSpace] = '\0';
					lineLen = j - lastSpace;
					if ( !wrapOffset ) {
						wrapOffset = lastSpace + 1;
					}
					lastSpace = 0;
					continue;
				}
				memcpy( &str[j + 1], &str[j], 64 - j - 2 );
				str[j] = '\0';
				lineLen = 0;
				if ( !wrapOffset ) {
					wrapOffset = j + 1;
				}
			}
		}
		s_mapselect.map_wrapoffset[s_mapselect.nummaps] = wrapOffset;
		s_mapselect.nummaps++;
	}

	s_mapselect.currentmap = MapSelect_FindMapByName( selectMap );
	MapSelect_CalcPages();
}

/*
=================
MapSelect_HighlightPic
=================
*/
static void MapSelect_HighlightPic( int mapIdx ) {
	int i;

	i = mapIdx - s_mapselect.page * MAX_MAPSEL_PICS;
	if ( i >= 0 && i < MAX_MAPSEL_PICS ) {
		s_mapselect.mappics[i].generic.flags |= QMF_HIGHLIGHT;
		s_mapselect.mappics[i].generic.flags &= ~QMF_PULSEIFFOCUS;
	}
}

/*
=================
MapSelect_IsOnCurrentPage
=================
*/
static qboolean MapSelect_IsOnCurrentPage( int mapIdx ) {
	int base;

	base = s_mapselect.page * s_mapselect.mapsPerPage;
	if ( mapIdx < base ) {
		return qfalse;
	}
	if ( mapIdx >= base + s_mapselect.mapsPerPage ) {
		return qfalse;
	}
	if ( mapIdx >= s_mapselect.nummaps ) {
		return qfalse;
	}
	return qtrue;
}

/*
=================
MapSelect_UpdateAccept
=================
*/
static void MapSelect_UpdateAccept( void ) {
	if ( s_mapselect.multisel.curvalue ) {
		if ( s_mapselect.multisel_count == 0 )
			s_mapselect.accept.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
		else
			s_mapselect.accept.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
	} else {
		if ( s_mapselect.currentmap == -1 ) {
			s_mapselect.accept.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
		} else {
			s_mapselect.accept.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
		}
	}
}

/*
=================
MapSelect_UpdatePageControls
=================
*/
static void MapSelect_UpdatePageControls( void ) {
	int i, base;

	if ( s_mapselect.listview.curvalue ) {
		for ( i = 0; i < MAX_MAPSEL_PICS; i++ ) {
			s_mapselect.mappics[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		}
		s_mapselect.maplist.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		base = MAX_MAPSEL_PICS * s_mapselect.page;
		for ( i = 0; i < MAX_MAPSEL_PICS; i++ ) {
			if ( base + i >= s_mapselect.nummaps ) {
				break;
			}
			s_mapselect.mappics[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE | QMF_HIGHLIGHT );
			s_mapselect.mappics[i].generic.flags |= QMF_PULSEIFFOCUS;
		}
		for ( ; i < MAX_MAPSEL_PICS; i++ ) {
			s_mapselect.mappics[i].generic.flags &= ~( QMF_HIGHLIGHT | QMF_PULSEIFFOCUS );
			s_mapselect.mappics[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		}

		s_mapselect.maplist.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );

		if ( s_mapselect.multisel.curvalue ) {
			for ( i = 0; i < s_mapselect.multisel_count; i++ ) {
				MapSelect_HighlightPic( s_mapselect.multisel_list[i] );
			}
		} else {
			MapSelect_HighlightPic( s_mapselect.currentmap );
		}
	}

	MapSelect_UpdateAccept();
}

/*
=================
MapSelect_LoadPageMaps
=================
*/
static void MapSelect_LoadPageMaps( void ) {
	int j, i;
	const char *info;
	int base;

	base = s_mapselect.page * s_mapselect.mapsPerPage;

	for ( i = 0; i < s_mapselect.mapsPerPage; i++ ) {
		if ( base + i >= s_mapselect.nummaps ) {
			break;
		}
		StartServer_InitMapPictureFromIndex( &s_mapselect.mapinfo[i], s_mapselect.map_arenas[base + i] );
		s_mapselect.map_color[i] = color_orange;

		if ( s_mapselect.targetIndex < 0 || s_mapselect.targetIndex >= MAX_MAPS_LIST ) {
			continue;
		}
		for ( j = 0; j < s_scriptdata.map.num_maps; j++ ) {
			info = UI_GetArenaInfoByNumber( s_mapselect.map_arenas[base + i] );
			if ( !Q_stricmp( Info_ValueForKey( info, "map" ), s_scriptdata.map.data[j].shortName ) ) {
				s_mapselect.map_color[i] = color_red;
				break;
			}
		}
	}

	if ( !s_mapselect.listview.curvalue ) {
		for ( ; i < MAX_MAPSEL_PICS; i++ ) {
			s_mapselect.mappics[i].generic.name = NULL;
			s_mapselect.mappics[i].shader = 0;
		}
	}

	if ( s_mapselect.nummaps == 0 ) {
		s_mapselect.nomaps = qtrue;
		s_mapselect.accept.generic.flags |= QMF_INACTIVE;
	} else {
		s_mapselect.nomaps = qfalse;
	}
}

/*
=================
MapSelect_PopulateList
=================
*/
static void MapSelect_PopulateList( void ) {
	int i, base;

	base = s_mapselect.page * s_mapselect.mapsPerPage;
	s_mapselect.maplist.numitems = 0;

	for ( i = 0; i < s_mapselect.mapsPerPage; i++ ) {
		if ( base + i == s_mapselect.nummaps ) {
			break;
		}
		s_mapselect.maplist_ptrs[i] = s_mapselect.mapinfo[i].mapname;
		s_mapselect.maplist.numitems++;
	}

	if ( MapSelect_IsOnCurrentPage( s_mapselect.currentmap ) ) {
		s_mapselect.maplist.curvalue = s_mapselect.currentmap % s_mapselect.mapsPerPage;
	} else {
		s_mapselect.maplist.curvalue = -1;
	}
	s_mapselect.maplist.oldvalue = s_mapselect.maplist.curvalue;
}

/*
=================
MapSelect_RefreshPage
=================
*/
static void MapSelect_RefreshPage( void ) {
	MapSelect_LoadPageMaps();
	if ( s_mapselect.listview.curvalue ) {
		MapSelect_PopulateList();
	}
	MapSelect_UpdatePageControls();
}

/*
=================
MapSelect_FilterChanged
=================
*/
static void MapSelect_FilterChanged( void ) {
	int j, i;
	qboolean found;
	int idx;
	char savedName[MAX_MAPNAME_LENGTH];
	const char *info;

	if ( s_mapselect.currentmap >= 0 ) {
		info = UI_GetArenaInfoByNumber( s_mapselect.map_arenas[s_mapselect.currentmap] );
		Q_strncpyz( savedName, Info_ValueForKey( info, "map" ), MAX_MAPNAME_LENGTH );
	} else {
		savedName[0] = '\0';
	}

	for ( i = 0; i < s_mapselect.multisel_count; i++ ) {
		idx = s_mapselect.multisel_list[i];
		s_mapselect.multisel_list[i] = s_mapselect.map_arenas[idx];
	}

	MapSelect_BuildMapList( savedName, qfalse );
	MapSelect_RefreshPage();
	MapSelect_UpdateIcons();

	while ( i < s_mapselect.multisel_count ) {
		found = qfalse;
		for ( j = 0; j < s_mapselect.nummaps; j++ ) {
			if ( s_mapselect.map_arenas[j] == s_mapselect.multisel_list[i] ) {
				found = qtrue;
				break;
			}
		}
		if ( found ) {
			s_mapselect.multisel_list[i] = j;
			i++;
		} else {
			MapSelect_RemoveMultiSel( i );
		}
	}
}

/*
=================
MapSelect_CommitSelection
=================
*/
static void MapSelect_CommitSelection( void ) {
	int i;

	if ( s_mapselect.multisel.curvalue ) {
		if ( s_mapselect.multisel_count == 0 ) {
			return;
		}
		StartServer_StoreMap( s_mapselect.targetIndex, s_mapselect.map_arenas[s_mapselect.multisel_list[0]] );
		for ( i = 1; i < s_mapselect.multisel_count; i++ ) {
			StartServer_InsertMap( s_mapselect.targetIndex + i, s_mapselect.map_arenas[s_mapselect.multisel_list[i]] );
		}
	} else {
		StartServer_StoreMap( s_mapselect.targetIndex, s_mapselect.map_arenas[s_mapselect.currentmap] );
	}
}

/*
=================
MapSelect_MenuEvent
=================
*/
static void MapSelect_MenuEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_MAPSEL_BACK:
		UI_PopMenu();
		break;
	case ID_MAPSEL_ACCEPT:
		last_allmaps = s_mapselect.allmaps.curvalue;
		last_mapfilter = s_mapselect.mapfilter.curvalue;
		MapSelect_CommitSelection();
		UI_PopMenu();
		break;
	case ID_MAPSEL_PREV:
		if ( s_mapselect.page > 0 ) {
			s_mapselect.page--;
			MapSelect_RefreshPage();
		}
		break;
	case ID_MAPSEL_NEXT:
		if ( s_mapselect.page < s_mapselect.maxpages - 1 ) {
			s_mapselect.page++;
			MapSelect_RefreshPage();
		}
		break;
	case ID_MAPSEL_ALLMAPS:
	case ID_MAPSEL_FILTER:
		MapSelect_FilterChanged();
		break;
	case ID_MAPSEL_MULTISEL:
		MapSelect_ToggleMultiMode();
		MapSelect_UpdatePageControls();
		break;
	case ID_MAPSEL_LISTVIEW:
		trap_Cvar_SetValue( "uie_map_list", s_mapselect.listview.curvalue );
		MapSelect_CalcPages();
		MapSelect_RefreshPage();
		MapSelect_UpdatePageControls();
		break;
	case ID_MAPSEL_ICONS:
		trap_Cvar_SetValue( "uie_mapicons", s_mapselect.icons.curvalue );
		break;
	}
}

/*
=================
MapSelect_PicEvent
=================
*/
static void MapSelect_PicEvent( void *ptr, int event ) {
	int idx;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	idx = s_mapselect.page * MAX_MAPSEL_PICS + ( (menucommon_s *)ptr )->id;
	if ( s_mapselect.multisel.curvalue ) {
		MapSelect_ToggleMultiSel( idx );
	} else {
		s_mapselect.currentmap = idx;
	}
	MapSelect_UpdatePageControls();
}

/*
=================
MapSelect_MapPicDraw
=================
*/
static void MapSelect_MapPicDraw( void *self ) {
	menubitmap_s *b;
	int k, x, y;
	vec4_t col;
	float *colPtr;
	int mapIdx, id, order, w, h;
	qboolean pulse;
	int wrapOff, lineOff;

	b = (menubitmap_s *)self;

	if ( b->focuspic && !b->focusshader ) {
		b->focusshader = trap_R_RegisterShaderNoMip( b->focuspic );
	}

	if ( !( b->generic.flags & QMF_INACTIVE ) ) {
		x = b->generic.left;
		y = b->generic.top;
		w = b->generic.right - b->generic.left;
		h = b->generic.bottom - b->generic.top;

		pulse = ( ( b->generic.flags & QMF_PULSE ) ||
			( ( b->generic.flags & QMF_PULSEIFFOCUS ) && Menu_ItemAtCursor( b->generic.parent ) == b ) ) ? qtrue : qfalse;

		if ( pulse ) {
			if ( b->focuscolor ) {
				col[0] = b->focuscolor[0];
				col[1] = b->focuscolor[1];
				col[2] = b->focuscolor[2];
				colPtr = col;
			} else {
				colPtr = color_fade_white;
			}
			colPtr[3] = 0.7f + 0.3f * (float)sin( (double)( uis.realtime / 75 ) );

			trap_R_SetColor( colPtr );
			UI_DrawHandlePic( (float)x, (float)y, (float)w, (float)h, b->focusshader );
			trap_R_SetColor( NULL );
		}

		order = -1;
		mapIdx = s_mapselect.page * s_mapselect.mapsPerPage + b->generic.id;
		if ( s_mapselect.multisel.curvalue ) {
			for ( k = 0; k < s_mapselect.multisel_count; k++ ) {
				if ( s_mapselect.multisel_list[k] == mapIdx ) {
					order = k + 1;
					break;
				}
			}
		}
	}

	x = b->generic.x;
	y = b->generic.y;
	w = b->width;
	h = b->height;
	id = b->generic.id;

	StartServer_DrawMapPicture( x, y, w, h, &s_mapselect.mapinfo[id], NULL );

	if ( b->generic.flags & QMF_HIGHLIGHT ) {
		UI_DrawNamedPic( (float)x, (float)y, (float)w, (float)h, MAPSEL_MAPS_SELECTED );
	}

	x = b->generic.x + b->width / 2;
	y = b->generic.y + b->height + 2;

	if ( pulse ) {
		col[0] = s_mapselect.map_color[id][0];
		col[1] = s_mapselect.map_color[id][1];
		col[2] = s_mapselect.map_color[id][2];
		colPtr = col;
		colPtr[3] = 0.7f + 0.3f * (float)sin( (double)( uis.realtime / 75 ) );
	} else {
		colPtr = s_mapselect.map_color[id];
	}

	wrapOff = s_mapselect.map_wrapoffset[mapIdx];
	lineOff = LINE_HEIGHT;
	if ( wrapOff != 0 ) {
		lineOff += LINE_HEIGHT;
		UI_DrawString( x, y - LINE_HEIGHT, &s_mapselect.map_wrappedname[mapIdx][wrapOff], UI_CENTER | UI_SMALLFONT, colPtr );
	}
	UI_DrawString( x, y - lineOff, s_mapselect.map_wrappedname[mapIdx], UI_CENTER | UI_SMALLFONT, colPtr );
	UI_DrawString( x, y, s_mapselect.mapinfo[id].mapname, UI_CENTER | UI_SMALLFONT, colPtr );

	if ( order < 0 ) {
		return;
	}

	x = b->generic.x + b->width / 2;
	y = b->generic.y + b->height / 2 - 24;
	col[0] = 1.0f;
	col[1] = 1.0f;
	col[2] = 1.0f;
	col[3] = 0.8f;
	colPtr = col;
	if ( pulse )
		colPtr[3] = 0.7f + 0.3f * (float)sin( (double)( uis.realtime / 75 ) );
	UI_DrawString( x, y, va( "%i", order ), UI_CENTER | UI_GIANTFONT | UI_DROPSHADOW, colPtr );
}

/*
=================
StartServer_MapSelect_Cache
=================
*/
void StartServer_MapSelect_Cache( void ) {
	trap_R_RegisterShaderNoMip( MAPSEL_ARROWS0 );
	trap_R_RegisterShaderNoMip( MAPSEL_ARROWS_RIGHT );
	trap_R_RegisterShaderNoMip( MAPSEL_ARROWS_LEFT );
	trap_R_RegisterShaderNoMip( MAPSEL_BACK0 );
	trap_R_RegisterShaderNoMip( MAPSEL_BACK1 );
	trap_R_RegisterShaderNoMip( MAPSEL_ACCEPT0 );
	trap_R_RegisterShaderNoMip( MAPSEL_ACCEPT1 );
	trap_R_RegisterShaderNoMip( MAPSEL_UNKNOWNMAP );
	trap_R_RegisterShaderNoMip( MAPSEL_MAPFOCUS );
	trap_R_RegisterShaderNoMip( MAPSEL_MAPS_SELECTED );
}

/*
=================
MapSelect_GetListMetrics
=================
*/
static void MapSelect_GetListMetrics( int *ch, int *cw, int *lh ) {
	*ch = 16;
	*cw = 8;
	*lh = 18;
}

/*
=================
MapSelect_ListDraw
=================
*/
static void MapSelect_ListDraw( void *self ) {
	int item;
	menulist_s *l;
	int style, order, y, lh;
	float *colPtr;
	int x, cw, ch, mapIdx, u, indent, base;
	qboolean hasfocus;
	int col;

	l = (menulist_s *)self;
	hasfocus = ( l->generic.parent->cursor == l->generic.menuPosition ) ? qtrue : qfalse;
	MapSelect_GetListMetrics( &ch, &cw, &lh );

	x = l->generic.x;
	for ( col = 0; col < l->columns; col++ ) {
		y = l->generic.y;
		base = l->top + col * l->height;
		for ( item = base; item < base + l->height; item++ ) {
			if ( item >= l->numitems ) {
				break;
			}

			style = UI_SMALLFONT;
			colPtr = s_mapselect.map_color[item];

			if ( item == l->curvalue ) {
				u = x - 2;
				if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
					u -= ( l->width * cw ) / 2 + 1;
				}
				UI_FillRect( (float)u, (float)y, (float)( l->width * cw ), (float)lh, listbar_color );
				if ( colPtr != color_red ) {
					colPtr = text_color_highlight;
				}
				if ( hasfocus ) {
					style |= UI_PULSE;
				} else {
					style |= UI_LEFT;
				}
			} else {
				style |= UI_INVERSE;
			}

			if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
				style |= UI_CENTER;
			}

			order = 0;
			mapIdx = item + s_mapselect.page * s_mapselect.mapsPerPage;
			if ( s_mapselect.multisel.curvalue ) {
				order = MapSelect_FindMultiSel( mapIdx ) + 1;
			}
			if ( order > 0 ) {
				indent = 0;
				if ( order < 10 ) {
					indent += cw;
				}
				UI_DrawString( x + indent, y + ( lh - ch ) / 2, va( "%i", order ), style, color_white );
			}

			UI_DrawString( x + 3 * cw, y + ( lh - ch ) / 2, l->itemnames[item], style, colPtr );
			y += lh;
		}
		x += ( l->width + l->seperation ) * cw;
	}
}

/*
=================
MapSelect_ListHitTest
=================
*/
static qboolean MapSelect_ListHitTest( int *outIndex ) {
	menulist_s *l;
	int x, y, cw, lh, w, cx, row, col, ch;

	l = &s_mapselect.maplist;
	MapSelect_GetListMetrics( &ch, &cw, &lh );
	*outIndex = -1;

	x = l->generic.x;
	y = l->generic.y;
	w = ( ( l->width + l->seperation ) * l->columns - l->seperation ) * cw;
	if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
		x -= w / 2;
	}

	if ( !UI_CursorInRect( x, y, w, l->height * lh - 1 ) ) {
		return qfalse;
	}

	cx = ( uis.cursorx - x ) / cw;
	col = cx / ( l->width + l->seperation );
	row = ( uis.cursory - y ) / lh;
	*outIndex = col * l->height + row;
	return qtrue;
}

/*
=================
MapSelect_DrawListPreview
=================
*/
static void MapSelect_DrawListPreview( void ) {
	static int lastmap = 0;
	static int fadetime = 0;
	vec4_t col;
	int idx, py, px, cellW, base, cellH, dt;

	col[0] = 1.0f;
	col[1] = 1.0f;
	col[2] = 1.0f;
	col[3] = 1.0f;

	base = s_mapselect.page * s_mapselect.mapsPerPage;
	if ( MapSelect_ListHitTest( &idx ) && MapSelect_IsOnCurrentPage( base + idx ) ) {
		fadetime = uis.realtime;
		lastmap = idx;
	} else {
		idx = lastmap;
		dt = uis.realtime - fadetime;
		if ( dt >= 1000 ) {
			return;
		}
		col[3] = 1.0f - (float)dt / 1000.0f;
	}

	color_fade_red[3] = col[3];
	px = 251;
	py = s_mapselect.previewY;
	MapSelect_GetCellSize( &cellH, &cellW );

	trap_R_SetColor( color_fade_red );
	UI_DrawNamedPic( (float)( px - ( cellW - 138 ) / 2 ), (float)( py - 8 ), (float)cellW, (float)cellH, MAPSEL_MAPFOCUS );
	trap_R_SetColor( NULL );

	StartServer_DrawMapPicture( px, py, 138, 92, &s_mapselect.mapinfo[idx], col );
	UI_DrawString( 320, py + 92 + 8, s_mapselect.map_longname[base + idx], UI_CENTER | UI_SMALLFONT, col );
}

/*
=================
MapSelect_MenuDraw
=================
*/
static void MapSelect_MenuDraw( void ) {
	StartServer_BackgroundDraw( qfalse );
	Menu_Draw( &s_mapselect.menu );

	if ( s_mapselect.nomaps ) {
		UI_DrawProportionalString( 320, 208, "NO MAPS FOUND", UI_CENTER, mapsel_color_nomaps );
	} else if ( s_mapselect.listview.curvalue ) {
		MapSelect_DrawListPreview();
	}
}

/*
=================
MapSelect_ListKey
=================
*/
static qboolean MapSelect_ListKey( int key, sfxHandle_t *sound ) {
	menulist_s *l;
	int idx, mapIdx;

	l = &s_mapselect.maplist;
	switch ( key ) {
	case K_MOUSE1:
		if ( l->generic.flags & QMF_HASMOUSEFOCUS ) {
			*sound = menu_null_sound;
			if ( !MapSelect_ListHitTest( &idx ) ) {
				return qtrue;
			}
			if ( l->top + idx < l->numitems ) {
				l->oldvalue = l->curvalue;
				l->curvalue = l->top + idx;
				if ( l->oldvalue != l->curvalue && l->generic.callback ) {
					l->generic.callback( l, QM_GOTFOCUS );
				}
				mapIdx = s_mapselect.page * s_mapselect.mapsPerPage;
				mapIdx += l->curvalue;
				s_mapselect.currentmap = mapIdx;
				if ( s_mapselect.multisel.curvalue ) {
					MapSelect_ToggleMultiSel( mapIdx );
				}
				MapSelect_UpdateAccept();
				*sound = menu_move_sound;
			}
		}
		return qtrue;

	case K_ESCAPE:
		*sound = Menu_DefaultKey( &s_mapselect.menu, key );
		return qtrue;
	}

	return qfalse;
}

/*
=================
MapSelect_MenuKey
=================
*/
static sfxHandle_t MapSelect_MenuKey( int key ) {
	menulist_s *item;
	sfxHandle_t sound;

	item = (menulist_s *)Menu_ItemAtCursor( &s_mapselect.menu );
	sound = menu_null_sound;
	if ( item == &s_mapselect.maplist ) {
		if ( !MapSelect_ListKey( key, &sound ) ) {
			return menu_buzz_sound;
		}
	} else {
		sound = Menu_DefaultKey( &s_mapselect.menu, key );
	}
	return sound;
}

/*
=================
MapSelect_ScrollListInit
=================
*/
static void MapSelect_ScrollListInit( menulist_s *l ) {
	int ch, cw, lh, w;

	l->oldvalue = 0;
	l->curvalue = 0;
	l->top = 0;
	MapSelect_GetListMetrics( &ch, &cw, &lh );

	if ( !l->columns ) {
		l->columns = 1;
		l->seperation = 0;
	} else if ( !l->seperation ) {
		l->seperation = 3;
	}

	w = ( ( l->width + l->seperation ) * l->columns - l->seperation ) * cw;

	l->generic.left = l->generic.x;
	l->generic.top = l->generic.y;
	l->generic.right = l->generic.x + w;
	l->generic.bottom = l->generic.y + l->height * lh;

	if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
		l->generic.left -= w / 2;
		l->generic.right -= w / 2;
	}
}

/*
=================
StartServer_MapSelect_MenuInit
=================
*/
static void StartServer_MapSelect_MenuInit( int gametype, int targetIndex, const char *mapname ) {
	int i, cellW, x, y, cellH, savedPage, total;

	savedPage = -1;
	if ( last_gametype == gametype ) {
		savedPage = s_mapselect.page;
	} else {
		last_gametype = gametype;
	}

	memset( &s_mapselect, 0, sizeof( mapselect_t ) );

	s_mapselect.gametype = gametype;
	s_mapselect.menu.key = MapSelect_MenuKey;

	StartServer_MapSelect_Cache();

	if ( gametype != GT_CTF || gametype != GT_CCTF || ( gametype != GT_CTFS && MapSelect_MapInGametype( mapname ) ) ) {
		s_mapselect.allmaps.curvalue = last_allmaps;
	} else {
		s_mapselect.allmaps.curvalue = 0;
	}

	if ( mapname && mapname[0] ) {
		if ( last_mapfilter < 3 ) {
			if ( StartServer_IsIdMap( mapname ) ) {
				if ( last_mapfilter == 2 ) {
					last_mapfilter = 0;
				}
			} else {
				if ( last_mapfilter == 1 ) {
					last_mapfilter = 0;
				}
			}
		} else if ( !StartServer_IsCustomMapType( mapname, last_mapfilter - 3 ) ) {
			last_mapfilter = 0;
		}
	}

	s_mapselect.mapfilter.curvalue = last_mapfilter;
	if ( s_mapselect.currentmap == -1 && savedPage != -1 ) {
		s_mapselect.page = savedPage;
	}
	s_mapselect.targetIndex = targetIndex;

	s_mapselect.menu.wrapAround = qtrue;
	s_mapselect.menu.fullscreen = qtrue;
	s_mapselect.menu.draw = MapSelect_MenuDraw;

	s_mapselect.banner.generic.type		= MTYPE_BTEXT;
	s_mapselect.banner.generic.x		= 160;
	s_mapselect.banner.generic.y		= 4;
	s_mapselect.banner.string			= "MAP SELECT";
	s_mapselect.banner.color			= color_white;
	s_mapselect.banner.style			= UI_CENTER | UI_GIANTFONT;

	s_mapselect.gametypeTitle.generic.type	= MTYPE_TEXT;
	s_mapselect.gametypeTitle.generic.x		= 160;
	s_mapselect.gametypeTitle.generic.y		= 40;
	s_mapselect.gametypeTitle.string		= (char *)gametype_items[ gametype_remap2[gametype] ];
	s_mapselect.gametypeTitle.color			= color_white;
	s_mapselect.gametypeTitle.style			= UI_CENTER;

	s_mapselect.icon1.generic.type		= MTYPE_BITMAP;
	s_mapselect.icon1.generic.flags		= QMF_INACTIVE;
	s_mapselect.icon1.generic.x			= 380;
	s_mapselect.icon1.generic.y			= 0;
	s_mapselect.icon1.width				= 32;
	s_mapselect.icon1.height			= 32;

	s_mapselect.icon2.generic.type		= MTYPE_BITMAP;
	s_mapselect.icon2.generic.flags		= QMF_INACTIVE;
	s_mapselect.icon2.generic.x			= 348;
	s_mapselect.icon2.generic.y			= 0;
	s_mapselect.icon2.width				= 32;
	s_mapselect.icon2.height			= 32;

	s_mapselect.mapfilter.generic.type		= MTYPE_SPINCONTROL;
	s_mapselect.mapfilter.generic.x			= 484;
	s_mapselect.mapfilter.generic.y			= 8;
	s_mapselect.mapfilter.generic.name		= "Filter:";
	s_mapselect.mapfilter.generic.id		= ID_MAPSEL_FILTER;
	s_mapselect.mapfilter.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.mapfilter.itemnames			= mapfilter_items;

	s_mapselect.allmaps.generic.type		= MTYPE_RADIOBUTTON;
	s_mapselect.allmaps.generic.x			= 416;
	s_mapselect.allmaps.generic.y			= 34;
	s_mapselect.allmaps.generic.name		= "All maps:";
	s_mapselect.allmaps.generic.id			= ID_MAPSEL_ALLMAPS;
	s_mapselect.allmaps.generic.callback	= MapSelect_MenuEvent;

	s_mapselect.icons.generic.type		= MTYPE_SPINCONTROL;
	s_mapselect.icons.generic.x			= 544;
	s_mapselect.icons.generic.y			= 34;
	s_mapselect.icons.generic.name		= "Icons:";
	s_mapselect.icons.generic.id		= ID_MAPSEL_ICONS;
	s_mapselect.icons.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.icons.itemnames			= mapicons_items;
	s_mapselect.icons.curvalue			= (int)Com_Clamp( 0, 2, (float)uie_mapicons.integer );

	s_mapselect.arrows.generic.type		= MTYPE_BITMAP;
	s_mapselect.arrows.generic.name		= MAPSEL_ARROWS0;
	s_mapselect.arrows.generic.flags	= QMF_INACTIVE;
	s_mapselect.arrows.generic.x		= 320;
	s_mapselect.arrows.generic.y		= 416;
	s_mapselect.arrows.width			= 192;
	s_mapselect.arrows.height			= 64;

	s_mapselect.prevpage.generic.type		= MTYPE_BITMAP;
	s_mapselect.prevpage.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapselect.prevpage.generic.id			= ID_MAPSEL_PREV;
	s_mapselect.prevpage.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.prevpage.generic.x			= 320;
	s_mapselect.prevpage.generic.y			= 416;
	s_mapselect.prevpage.width				= 96;
	s_mapselect.prevpage.height				= 64;
	s_mapselect.prevpage.focuspic			= MAPSEL_ARROWS_LEFT;

	s_mapselect.nextpage.generic.type		= MTYPE_BITMAP;
	s_mapselect.nextpage.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapselect.nextpage.generic.id			= ID_MAPSEL_NEXT;
	s_mapselect.nextpage.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.nextpage.generic.x			= 416;
	s_mapselect.nextpage.generic.y			= 416;
	s_mapselect.nextpage.width				= 96;
	s_mapselect.nextpage.height				= 64;
	s_mapselect.nextpage.focuspic			= MAPSEL_ARROWS_RIGHT;

	s_mapselect.back.generic.type		= MTYPE_BITMAP;
	s_mapselect.back.generic.name		= MAPSEL_BACK0;
	s_mapselect.back.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapselect.back.generic.id			= ID_MAPSEL_BACK;
	s_mapselect.back.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.back.generic.x			= 0;
	s_mapselect.back.generic.y			= 416;
	s_mapselect.back.width				= 128;
	s_mapselect.back.height				= 64;
	s_mapselect.back.focuspic			= MAPSEL_BACK1;

	s_mapselect.accept.generic.type		= MTYPE_BITMAP;
	s_mapselect.accept.generic.name		= MAPSEL_ACCEPT0;
	s_mapselect.accept.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapselect.accept.generic.id		= ID_MAPSEL_ACCEPT;
	s_mapselect.accept.generic.callback	= MapSelect_MenuEvent;
	s_mapselect.accept.generic.x		= 512;
	s_mapselect.accept.generic.y		= 416;
	s_mapselect.accept.width			= 128;
	s_mapselect.accept.height			= 64;
	s_mapselect.accept.focuspic			= MAPSEL_ACCEPT1;

	s_mapselect.maplist.generic.type		= MTYPE_SCROLLLIST;
	s_mapselect.maplist.generic.flags		= QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS;
	s_mapselect.maplist.generic.x			= 40;
	s_mapselect.maplist.generic.y			= 64;
	s_mapselect.maplist.generic.ownerdraw	= MapSelect_ListDraw;
	s_mapselect.maplist.columns				= 3;
	s_mapselect.maplist.seperation			= 2;
	s_mapselect.maplist.height				= 12;
	s_mapselect.maplist.width				= 22;
	s_mapselect.maplist.itemnames			= s_mapselect.maplist_ptrs;
	MapSelect_ScrollListInit( &s_mapselect.maplist );
	total = s_mapselect.page * s_mapselect.mapsPerPage;

	MapSelect_GetCellSize( &cellH, &cellW );
	s_mapselect.previewY = cellH * 2 + 64;

	for ( i = 0; i < MAX_MAPSEL_PICS; i++ ) {
		x = cellW * ( i % 4 ) + ( cellW - 138 ) / 2;
		y = ( i / 4 ) * cellH + 64;

		s_mapselect.mappics[i].generic.type			= MTYPE_BITMAP;
		s_mapselect.mappics[i].generic.name			= NULL;
		s_mapselect.mappics[i].generic.flags		= QMF_NODEFAULTINIT;
		s_mapselect.mappics[i].generic.ownerdraw	= MapSelect_MapPicDraw;
		s_mapselect.mappics[i].generic.callback		= MapSelect_PicEvent;
		s_mapselect.mappics[i].generic.id			= i;
		s_mapselect.mappics[i].generic.x			= x;
		s_mapselect.mappics[i].generic.y			= y;
		s_mapselect.mappics[i].width				= 138;
		s_mapselect.mappics[i].height				= 92;
		s_mapselect.mappics[i].focuspic				= MAPSEL_MAPS_SELECTED;
		s_mapselect.mappics[i].errorpic				= MAPSEL_UNKNOWNMAP;
		s_mapselect.mappics[i].generic.left			= x - ( cellW - 138 ) / 2;
		s_mapselect.mappics[i].generic.top			= y - 8;
		s_mapselect.mappics[i].generic.right		= x + ( cellW + 138 ) / 2;
		s_mapselect.mappics[i].generic.bottom		= y + cellH - 8;
		s_mapselect.mappics[i].focuspic				= MAPSEL_MAPFOCUS;
	}

	s_mapselect.multisel.generic.type		= MTYPE_RADIOBUTTON;
	s_mapselect.multisel.generic.x			= 248;
	s_mapselect.multisel.generic.y			= 432;
	s_mapselect.multisel.generic.name		= "Multi Select:";
	s_mapselect.multisel.generic.id			= ID_MAPSEL_MULTISEL;
	s_mapselect.multisel.generic.callback	= MapSelect_MenuEvent;

	s_mapselect.listview.generic.type		= MTYPE_RADIOBUTTON;
	s_mapselect.listview.generic.x			= 248;
	s_mapselect.listview.generic.y			= 448;
	s_mapselect.listview.generic.name		= "List view:";
	s_mapselect.listview.generic.id			= ID_MAPSEL_LISTVIEW;
	s_mapselect.listview.generic.callback	= MapSelect_MenuEvent;

	s_mapselect.multisel.curvalue			= (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_map_multisel" ) );
	s_mapselect.listview.curvalue			= (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_map_list" ) );

	s_mapselect.uie_logo.generic.type		= MTYPE_BITMAP;
	s_mapselect.uie_logo.generic.flags		= QMF_INACTIVE | QMF_HIGHLIGHT;
	s_mapselect.uie_logo.generic.x			= 570;
	s_mapselect.uie_logo.generic.y			= 400;
	s_mapselect.uie_logo.width				= 64;
	s_mapselect.uie_logo.height				= 16;
	s_mapselect.uie_logo.focuspic			= MAPSEL_UIE_NAME;
	s_mapselect.uie_logo.focuscolor			= uie_name_color;

	Menu_AddItem( &s_mapselect.menu, &s_mapselect.banner );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.arrows );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.prevpage );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.nextpage );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.back );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.accept );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.gametypeTitle );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.mapfilter );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.icons );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.icon1 );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.icon2 );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.multisel );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.listview );
	Menu_AddItem( &s_mapselect.menu, &s_mapselect.maplist );

	if ( gametype != GT_CTF && gametype != GT_CCTF && gametype != GT_CTFS ) {
		Menu_AddItem( &s_mapselect.menu, &s_mapselect.allmaps );
	}

	for ( i = 0; i < MAX_MAPSEL_PICS; i++ ) {
		Menu_AddItem( &s_mapselect.menu, &s_mapselect.mappics[i] );
	}

	MapSelect_BuildMapList( mapname, qfalse );
	MapSelect_ClearMultiSel();
	MapSelect_ToggleMultiSel( s_mapselect.currentmap );
	MapSelect_RefreshPage();
	MapSelect_UpdateIcons();

	if ( ( ( rand() & 0x7fff ) / 32767.0f ) < 0.1f ) {
		Menu_AddItem( &s_mapselect.menu, &s_mapselect.uie_logo );
	}

	UI_PushMenu( &s_mapselect.menu );
}

/*
=================
StartServer_MapSelect
=================
*/
void StartServer_MapSelect( int gametype, int targetIndex, const char *mapname ) {
	StartServer_MapSelect_MenuInit( gametype, targetIndex, mapname );
}
