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
=============================================================================

UIE IN-GAME MAP CALLVOTE MENU

=============================================================================
*/

#include "ui_local.h"

#define MAPVOTE_FRAME		"menu/art/addbotframe"
#define MAPVOTE_ARROWS		"menu/art/arrows_vert_0"
#define MAPVOTE_ARROWUP		"menu/art/arrows_vert_top"
#define MAPVOTE_ARROWDOWN	"menu/art/arrows_vert_bot"
#define MAPVOTE_VOTE0		"menu/uie_art/vote_0"
#define MAPVOTE_VOTE1		"menu/uie_art/vote_1"
#define MAPVOTE_BACK0		"menu/art/back_0"
#define MAPVOTE_BACK1		"menu/art/back_1"

#define MAX_MAPS_LIST		512
#define MAPS_PER_PAGE		12
#define MAX_MAP_LINELEN		44

#define ID_VOTE				1
#define ID_BACK				2
#define ID_MAPLIST			3
#define ID_UP				4
#define ID_DOWN				5
#define ID_GAMETYPE			6

static int mapvote_gametype_remap[] = {
	-1,
	GT_FFA,
	GT_TOURNAMENT,
	GT_TEAM,
	GT_CTF,
	GT_CCTF,
	GT_CTFS
};

static const char *mapvote_gametype_names[] = {
	"All",
	"Free for All",
	"Tournament",
	"Team DM",
	"Capture the Flag",
	"CaptureStrike",
	"Classic CTF",
	0
};

typedef struct {
	menuframework_s	menu;

	menubitmap_s	frame;
	menutext_s		banner;
	menubitmap_s	vote;
	menubitmap_s	back;

	menulist_s		list;
	menulist_s		gametype;

	menubitmap_s	arrows;
	menubitmap_s	up;
	menubitmap_s	down;

	int				numMaps;
	int				page;
	int				maxPages;
	int				mapList[MAX_MAPS_LIST];
	char			mapNames[MAPS_PER_PAGE][MAX_MAP_LINELEN];
	char			*mapNamePtrs[MAPS_PER_PAGE];
} mapvote_t;

static mapvote_t s_mapvote;

/*
=================
UIE_GametypeBits
=================
*/
int UIE_GametypeBits( char *string ) {
	int		bits;
	char	*p;
	char	*token;

	bits = 0;
	p = string;
	while ( 1 ) {
		token = COM_ParseExt( &p, qfalse );
		if ( token[0] == 0 ) {
			break;
		}

		if ( Q_stricmp( token, "ffa" ) == 0 ) {
			bits |= 1 << GT_FFA;
			continue;
		}

		if ( Q_stricmp( token, "tourney" ) == 0 ) {
			bits |= 1 << GT_TOURNAMENT;
			continue;
		}

		if ( Q_stricmp( token, "single" ) == 0 ) {
			bits |= 1 << GT_SINGLE_PLAYER;
			continue;
		}

		if ( Q_stricmp( token, "team" ) == 0 ) {
			bits |= 1 << GT_TEAM;
			continue;
		}

		if ( Q_stricmp( token, "ctf" ) == 0 ) {
			bits |= 1 << GT_CTF;
			continue;
		}

		if ( Q_stricmp( token, "ctfs" ) == 0 ) {
			bits |= 1 << GT_CTFS;
			continue;
		}

		if ( Q_stricmp( token, "cctf" ) == 0 ) {
			bits |= 1 << GT_CCTF;
			continue;
		}
	}

	return bits;
}

/*
=================
UI_BuildMapListByType
=================
*/
int UI_BuildMapListByType( int *list, int listmax, int gametype, callbackMapList callback ) {
	int			i;
	int			count;
	int			matchbits;
	int			nummaps;
	int			gamebits;
	const char	*info;

	count = 0;
	if ( gametype == -1 ) {
		matchbits = 0x0fff;
	} else {
		matchbits = 1 << gametype;
		if ( gametype == GT_FFA ) {
			matchbits |= ( 1 << GT_SINGLE_PLAYER );
		}
	}

	nummaps = UI_GetNumArenas();
	for ( i = 0; i < nummaps; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		gamebits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );
		if ( !( gamebits & matchbits ) ) {
			continue;
		}

		if ( callback && !callback( info ) ) {
			continue;
		}

		count++;
		if ( !list ) {
			continue;
		}

		list[count - 1] = i;
		if ( count == listmax ) {
			break;
		}
	}

	return count;
}

/*
=================
MapVote_BuildMapList
=================
*/
static void MapVote_BuildMapList( void ) {
	if ( s_mapvote.gametype.curvalue > 4 ) {
		s_mapvote.numMaps = UI_BuildMapListByType( s_mapvote.mapList, MAX_MAPS_LIST, mapvote_gametype_remap[4], 0 );
	} else {
		s_mapvote.numMaps = UI_BuildMapListByType( s_mapvote.mapList, MAX_MAPS_LIST, mapvote_gametype_remap[s_mapvote.gametype.curvalue], 0 );
	}

	s_mapvote.page = 0;
	s_mapvote.maxPages = s_mapvote.numMaps / MAPS_PER_PAGE;
	if ( s_mapvote.numMaps % MAPS_PER_PAGE ) {
		s_mapvote.maxPages++;
	}
}

/*
=================
MapVote_SetMapList
=================
*/
static void MapVote_SetMapList( void ) {
	int			i;
	int			start;
	int			len;
	int			padlen;
	const char	*info;
	const char	*map;
	const char	*longname;
	const char	*spaces;

	if ( s_mapvote.numMaps == 0 ) {
		Q_strncpyz( s_mapvote.mapNames[0], "<<No maps found>>", MAX_MAP_LINELEN );
		s_mapvote.list.numitems = 1;
		return;
	}

	spaces = "                ";
	padlen = strlen( spaces ) - 1;

	start = s_mapvote.page * MAPS_PER_PAGE;
	s_mapvote.list.numitems = 0;

	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		if ( start + i >= s_mapvote.numMaps ) {
			break;
		}

		info = UI_GetArenaInfoByNumber( s_mapvote.mapList[start + i] );
		map = Info_ValueForKey( info, "map" );
		longname = Info_ValueForKey( info, "longname" );

		if ( !map[0] ) {
			continue;
		}

		len = strlen( map );
		if ( len > padlen ) {
			len = padlen;
		}

		Q_strncpyz( s_mapvote.mapNames[i], va( "%s%s - %s", spaces + len, map, longname ), MAX_MAP_LINELEN );
		s_mapvote.list.numitems++;
	}

	if ( s_mapvote.list.curvalue >= s_mapvote.list.numitems ) {
		s_mapvote.list.curvalue = s_mapvote.list.numitems - 1;
	}

	if ( s_mapvote.page == 0 || s_mapvote.maxPages == 1 ) {
		s_mapvote.up.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mapvote.up.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	if ( s_mapvote.page == s_mapvote.maxPages - 1 || s_mapvote.maxPages == 1 ) {
		s_mapvote.down.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_mapvote.down.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	if ( s_mapvote.maxPages == 1 ) {
		s_mapvote.arrows.generic.flags |= QMF_GRAYED;
	} else {
		s_mapvote.arrows.generic.flags &= ~QMF_GRAYED;
	}
}

/*
=================
UI_MapCallVote_Cache
=================
*/
void UI_MapCallVote_Cache( void ) {
	trap_R_RegisterShaderNoMip( MAPVOTE_FRAME );
	trap_R_RegisterShaderNoMip( MAPVOTE_ARROWS );
	trap_R_RegisterShaderNoMip( MAPVOTE_ARROWUP );
	trap_R_RegisterShaderNoMip( MAPVOTE_ARROWDOWN );
}

/*
=================
MapVote_DoVote
=================
*/
static void MapVote_DoVote( void ) {
	int			index;
	const char	*info;

	index = s_mapvote.page * MAPS_PER_PAGE + s_mapvote.list.curvalue;
	info = UI_GetArenaInfoByNumber( s_mapvote.mapList[index] );

	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote map %s\n", Info_ValueForKey( info, "map" ) ) );
}

/*
=================
MapVote_Event
=================
*/
static void MapVote_Event( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_VOTE:
	case ID_MAPLIST:
		MapVote_DoVote();
		break;

	case ID_BACK:
		UI_PopMenu();
		break;

	case ID_GAMETYPE:
		MapVote_BuildMapList();
		MapVote_SetMapList();
		break;

	case ID_UP:
		if ( s_mapvote.page > 0 ) {
			s_mapvote.page--;
			MapVote_SetMapList();
		}
		break;

	case ID_DOWN:
		if ( s_mapvote.page < s_mapvote.maxPages - 1 ) {
			s_mapvote.page++;
			MapVote_SetMapList();
		}
		break;
	}
}

/*
=================
InGameMapVote_MenuInit
=================
*/
static void InGameMapVote_MenuInit( void ) {
	int i;
	int y;

	memset( &s_mapvote, 0, sizeof( mapvote_t ) );

	UI_MapCallVote_Cache();

	s_mapvote.menu.wrapAround = qtrue;
	s_mapvote.menu.fullscreen = qfalse;

	s_mapvote.frame.generic.type	= MTYPE_BITMAP;
	s_mapvote.frame.generic.flags	= QMF_INACTIVE;
	s_mapvote.frame.generic.name	= MAPVOTE_FRAME;
	s_mapvote.frame.generic.x		= 40;
	s_mapvote.frame.generic.y		= 60;
	s_mapvote.frame.width			= 560;
	s_mapvote.frame.height			= 360;

	s_mapvote.banner.generic.type	= MTYPE_BTEXT;
	s_mapvote.banner.generic.x		= 320;
	s_mapvote.banner.generic.y		= 16;
	s_mapvote.banner.color			= color_white;
	s_mapvote.banner.style			= UI_CENTER;
	s_mapvote.banner.string			= "CALLVOTE MAP";

	for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
		s_mapvote.mapNamePtrs[i] = s_mapvote.mapNames[i];
	}

	s_mapvote.list.generic.type		= MTYPE_SCROLLLIST;
	s_mapvote.list.generic.flags	= QMF_PULSEIFFOCUS;
	s_mapvote.list.generic.callback	= MapVote_Event;
	s_mapvote.list.generic.id		= ID_MAPLIST;
	s_mapvote.list.generic.x		= 176;
	s_mapvote.list.generic.y		= 98;
	s_mapvote.list.width			= MAX_MAP_LINELEN;
	s_mapvote.list.height			= MAPS_PER_PAGE;
	s_mapvote.list.numitems			= 0;
	s_mapvote.list.itemnames		= (const char **)s_mapvote.mapNamePtrs;
	s_mapvote.list.columns			= 1;

	y = 180;
	s_mapvote.arrows.generic.type	= MTYPE_BITMAP;
	s_mapvote.arrows.generic.name	= MAPVOTE_ARROWS;
	s_mapvote.arrows.generic.flags	= QMF_INACTIVE;
	s_mapvote.arrows.generic.x		= 120;
	s_mapvote.arrows.generic.y		= y;
	s_mapvote.arrows.width			= 64;
	s_mapvote.arrows.height			= 128;

	s_mapvote.up.generic.type		= MTYPE_BITMAP;
	s_mapvote.up.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapvote.up.generic.callback	= MapVote_Event;
	s_mapvote.up.generic.id			= ID_UP;
	s_mapvote.up.generic.x			= 120;
	s_mapvote.up.generic.y			= y;
	s_mapvote.up.width				= 64;
	s_mapvote.up.height				= 64;
	s_mapvote.up.focuspic			= MAPVOTE_ARROWUP;

	s_mapvote.down.generic.type		= MTYPE_BITMAP;
	s_mapvote.down.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapvote.down.generic.callback	= MapVote_Event;
	s_mapvote.down.generic.id		= ID_DOWN;
	s_mapvote.down.generic.x		= 120;
	s_mapvote.down.generic.y		= y + 64;
	s_mapvote.down.width			= 64;
	s_mapvote.down.height			= 64;
	s_mapvote.down.focuspic			= MAPVOTE_ARROWDOWN;

	s_mapvote.vote.generic.type		= MTYPE_BITMAP;
	s_mapvote.vote.generic.name		= MAPVOTE_VOTE0;
	s_mapvote.vote.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapvote.vote.generic.callback	= MapVote_Event;
	s_mapvote.vote.generic.id		= ID_VOTE;
	s_mapvote.vote.generic.x		= 320;
	s_mapvote.vote.generic.y		= 320;
	s_mapvote.vote.width			= 128;
	s_mapvote.vote.height			= 64;
	s_mapvote.vote.focuspic			= MAPVOTE_VOTE1;

	s_mapvote.back.generic.type		= MTYPE_BITMAP;
	s_mapvote.back.generic.name		= MAPVOTE_BACK0;
	s_mapvote.back.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_mapvote.back.generic.callback	= MapVote_Event;
	s_mapvote.back.generic.id		= ID_BACK;
	s_mapvote.back.generic.x		= 192;
	s_mapvote.back.generic.y		= 320;
	s_mapvote.back.width			= 128;
	s_mapvote.back.height			= 64;
	s_mapvote.back.focuspic			= MAPVOTE_BACK1;

	s_mapvote.gametype.generic.type		= MTYPE_SPINCONTROL;
	s_mapvote.gametype.generic.flags	= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_mapvote.gametype.generic.callback	= MapVote_Event;
	s_mapvote.gametype.generic.name		= "Gametype:";
	s_mapvote.gametype.generic.id		= ID_GAMETYPE;
	s_mapvote.gametype.generic.x		= 320;
	s_mapvote.gametype.generic.y		= 304;
	s_mapvote.gametype.itemnames		= mapvote_gametype_names;
	s_mapvote.gametype.curvalue			= 4;

	Menu_AddItem( &s_mapvote.menu, &s_mapvote.frame );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.banner );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.list );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.arrows );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.up );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.down );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.vote );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.back );
	Menu_AddItem( &s_mapvote.menu, &s_mapvote.gametype );

	MapVote_BuildMapList();
	MapVote_SetMapList();
}

/*
=================
UI_MapCallVote
=================
*/
void UI_MapCallVote( void ) {
	InGameMapVote_MenuInit();
	UI_PushMenu( &s_mapvote.menu );
}
