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

RECENT SERVERS MENU

=======================================================================
*/


#include "ui_local.h"


#define MAX_GLOBALSERVERS		128
#undef MAX_PINGREQUESTS
#define MAX_PINGREQUESTS		16
#define MAX_ADDRESSLENGTH		64
#define MAX_HOSTNAMELENGTH		22
#define MAX_MAPNAMELENGTH		16
#define MAX_LISTBOXITEMS		128
#define MAX_LOCALSERVERS		128
#define MAX_STATUSLENGTH		64
#define MAX_LEAGUELENGTH		28
#define MAX_LISTBOXWIDTH		61
#define MAX_RECENTSERVERS		4

#define ART_BACK0				"menu/art/back_0"
#define ART_BACK1				"menu/art/back_1"
#define ART_CREATE0				"menu/art/create_0"
#define ART_CREATE1				"menu/art/create_1"
#define ART_SPECIFY0			"menu/art/specify_0"
#define ART_SPECIFY1			"menu/art/specify_1"
#define ART_REFRESH0			"menu/art/refresh_0"
#define ART_REFRESH1			"menu/art/refresh_1"
#define ART_CONNECT0			"menu/art/fight_0"
#define ART_CONNECT1			"menu/art/fight_1"
#define ART_ARROWS0				"menu/art/arrows_vert_0"
#define ART_ARROWS_UP			"menu/art/arrows_vert_top"
#define ART_ARROWS_DOWN			"menu/art/arrows_vert_bot"
#define ART_UNKNOWNMAP			"menu/art/unknownmap"
#define ART_REMOVE0				"menu/art/delete_0"
#define ART_REMOVE1				"menu/art/delete_1"
#define ART_SAVE0				"menu/art/save_0"
#define ART_SAVE1				"menu/art/save_1"
#define ART_GRLOGO				"menu/art/gr/grlogo"

#define ID_MASTER			10
#define ID_GAMETYPE			11
#define ID_SORTKEY			12
#define ID_SHOW_FULL		13
#define ID_SHOW_EMPTY		14
#define ID_LIST				15
#define ID_SCROLL_UP		16
#define ID_SCROLL_DOWN		17
#define ID_BACK				18
#define ID_REFRESH			19
#define ID_SPECIFY			20
#define ID_CREATE			21
#define ID_CONNECT			22
#define ID_REMOVE			23
#define ID_SAVE				24

#define AS_LOCAL			0
#define AS_MPLAYER			1
#define AS_GLOBAL			2
#define AS_FAVORITES		3

#define SORT_HOST			0
#define SORT_MAP			1
#define SORT_CLIENTS		2
#define SORT_GAME			3
#define SORT_PING			4

#define GAMES_ALL			0
#define GAMES_FFA			1
#define GAMES_TEAMPLAY		2
#define GAMES_TOURNEY		3
#define GAMES_CTF			4
#define GAMES_PORTAL		5
#define GAMES_CTFS			6
#define GAMES_CCTF			7

static const char *rs_master_items[] = {
	"Local",
	"Mplayer",
	"Internet",
	"Favorites",
	0
};

static const char *rs_servertype_items[] = {
	"All",
	"Free For All",
	"Team Deathmatch",
	"Tournament",
	"3W CTF",
	"3W Portal",
	"3W Capturestrike",
	"3W Classic CTF",
	0
};

static const char *rs_sortkey_items[] = {
	"Server Name",
	"Map Name",
	"Open Player Spots",
	"Game Type",
	"Ping Time",
	0
};

static char* rs_gamenames[] = {
	"DM ",
	"1v1",
	"SP ",
	"Team DM",
	"CTF",
	"One Flag CTF",
	"OverLoad",
	"Harvester",
	"Rocket Arena 3",
	"Q3F",
	"Urban Terror",
	"OSP",
	"???",
	0
};

static char* rs_netnames[] = {
	"???",
	"UDP",
	"IPX",
	NULL
};

static char rs_threewaveMessage[] = "Visit www.threewave.com - Updates, maps, news";
static char rs_globalrankingsMessage[] = "Visit www.globalrankings.com - you kick ass, we'll take names";

typedef struct {
	char	adrstr[MAX_ADDRESSLENGTH];
	int		start;
} rs_pinglist_t;

typedef struct {
	char	adrstr[MAX_ADDRESSLENGTH];
	char	hostname[MAX_HOSTNAMELENGTH];
	char	mapname[MAX_MAPNAMELENGTH];
	int		numclients;
	int		maxclients;
	int		pingtime;
	int		gametype;
	char	gamename[12];
	int		nettype;
	int		minPing;
	int		maxPing;
} rs_servernode_t;

typedef struct {
	char				buff[64];
	rs_servernode_t*	servernode;
} rs_table_t;

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menutext_s			practice;
	menubitmap_s		grlogo;
	menutext_s			grname;

	menulist_s			master;
	menulist_s			gametype;
	menulist_s			sortkey;
	menuradiobutton_s	showfull;
	menuradiobutton_s	showempty;

	menulist_s			list;
	menubitmap_s		mappic;
	menubitmap_s		arrows;
	menubitmap_s		up;
	menubitmap_s		down;
	menutext_s			status;
	menutext_s			statusbar;

	menubitmap_s		save;
	menubitmap_s		remove;
	menubitmap_s		back;
	menubitmap_s		refresh;
	menubitmap_s		specify;
	menubitmap_s		create;
	menubitmap_s		go;

	rs_pinglist_t		pinglist[MAX_PINGREQUESTS];
	rs_table_t			table[MAX_LISTBOXITEMS];
	char*				items[MAX_LISTBOXITEMS];
	int					numqueriedservers;
	int					*numservers;
	rs_servernode_t		*serverlist;
	int					currentping;
	qboolean			refreshservers;
	int					nextpingtime;
	int					maxservers;
	int					refreshtime;
	char				favoriteaddresses[MAX_RECENTSERVERS][MAX_ADDRESSLENGTH];
	int					numfavoriteaddresses;
} recentservers_t;

static recentservers_t	g_recentservers;

static rs_servernode_t	g_rs_globalserverlist[MAX_GLOBALSERVERS];
static int				g_rs_numglobalservers;
static rs_servernode_t	g_rs_localserverlist[MAX_LOCALSERVERS];
static int				g_rs_numlocalservers;
static rs_servernode_t	g_rs_favoriteserverlist[MAX_RECENTSERVERS];
static int				g_rs_numfavoriteservers;
static rs_servernode_t	g_rs_mplayerserverlist[MAX_GLOBALSERVERS];
static int				g_rs_nummplayerservers;
static int				g_rs_servertype;
static int				g_rs_gametype;
static int				g_rs_sortkey;
static int				g_rs_emptyservers;
static int				g_rs_fullservers;


static int RecentServers_MaxPing( void ) {
	int		maxPing;

	maxPing = (int)trap_Cvar_VariableValue( "cl_maxPing" );
	if( maxPing < 100 ) {
		maxPing = 100;
	}
	return maxPing;
}


static int QDECL RecentServers_Compare( const void *arg1, const void *arg2 ) {
	float			f1;
	float			f2;
	rs_servernode_t*	t1;
	rs_servernode_t*	t2;

	t1 = (rs_servernode_t *)arg1;
	t2 = (rs_servernode_t *)arg2;

	switch( g_rs_sortkey ) {
	case SORT_HOST:
		return Q_stricmp( t1->hostname, t2->hostname );

	case SORT_MAP:
		return Q_stricmp( t1->mapname, t2->mapname );

	case SORT_CLIENTS:
		f1 = t1->maxclients - t1->numclients;
		if( f1 < 0 ) {
			f1 = 0;
		}
		f2 = t2->maxclients - t2->numclients;
		if( f2 < 0 ) {
			f2 = 0;
		}
		if( f1 < f2 ) {
			return 1;
		}
		if( f1 == f2 ) {
			return 0;
		}
		return -1;

	case SORT_GAME:
		if( t1->gametype < t2->gametype ) {
			return -1;
		}
		if( t1->gametype == t2->gametype ) {
			return 0;
		}
		return 1;

	case SORT_PING:
		if( t1->pingtime < t2->pingtime ) {
			return -1;
		}
		if( t1->pingtime > t2->pingtime ) {
			return 1;
		}
		return Q_stricmp( t1->hostname, t2->hostname );
	}

	return 0;
}


static void RecentServers_Go( void ) {
	rs_servernode_t*	servernode;

	servernode = g_recentservers.table[g_recentservers.list.curvalue].servernode;
	if( servernode ) {
		trap_Cmd_ExecuteText( EXEC_APPEND, va( "connect %s\n", servernode->adrstr ) );
	}
}


static void RecentServers_UpdatePicture( void ) {
	static char			picname[64];
	rs_servernode_t*	servernodeptr;

	if( !g_recentservers.list.numitems ) {
		g_recentservers.mappic.generic.name = NULL;
	}
	else {
		servernodeptr = g_recentservers.table[g_recentservers.list.curvalue].servernode;
		Com_sprintf( picname, sizeof(picname), "levelshots/%s.tga", servernodeptr->mapname );
		g_recentservers.mappic.generic.name = picname;
	}

	g_recentservers.mappic.shader = 0;
}


static void RecentServers_UpdateMenu( void ) {
	int					i;
	int					j;
	int					count;
	char*				buff;
	rs_servernode_t*	servernodeptr;
	rs_table_t*			tableptr;
	char				*pingColor;

	if( g_recentservers.numqueriedservers > 0 ) {
		if( g_recentservers.refreshservers && ( g_recentservers.currentping <= g_recentservers.numqueriedservers ) ) {
			Com_sprintf( g_recentservers.status.string, MAX_STATUSLENGTH, "%d of %d Arena Servers.", g_recentservers.currentping, g_recentservers.numqueriedservers );
			g_recentservers.statusbar.string = "Press SPACE to stop";
			qsort( g_recentservers.serverlist, *g_recentservers.numservers, sizeof( rs_servernode_t ), RecentServers_Compare );
		}
		else {
			g_recentservers.master.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.gametype.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.sortkey.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.showempty.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.showfull.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.list.generic.flags			&= ~QMF_GRAYED;
			g_recentservers.refresh.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.go.generic.flags			&= ~QMF_GRAYED;
			g_recentservers.remove.generic.flags		&= ~QMF_GRAYED;

			if( g_rs_servertype == AS_GLOBAL || g_rs_servertype == AS_MPLAYER ) {
				g_recentservers.statusbar.string = rs_threewaveMessage;
			}
			else {
				g_recentservers.statusbar.string = "";
			}

			if( !( g_recentservers.grlogo.generic.flags & QMF_HIDDEN ) ) {
				g_recentservers.statusbar.string = rs_globalrankingsMessage;
			}
		}
	}
	else {
		if( g_recentservers.refreshservers ) {
			strcpy( g_recentservers.status.string, "Scanning For Servers." );
			g_recentservers.statusbar.string = "Press SPACE to stop";

			g_recentservers.master.generic.flags		|= QMF_GRAYED;
			g_recentservers.gametype.generic.flags		|= QMF_GRAYED;
			g_recentservers.sortkey.generic.flags		|= QMF_GRAYED;
			g_recentservers.showempty.generic.flags		|= QMF_GRAYED;
			g_recentservers.showfull.generic.flags		|= QMF_GRAYED;
			g_recentservers.list.generic.flags			|= QMF_GRAYED;
			g_recentservers.refresh.generic.flags		|= QMF_GRAYED;
			g_recentservers.go.generic.flags			|= QMF_GRAYED;
			g_recentservers.remove.generic.flags		|= QMF_GRAYED;
		}
		else {
			if( g_recentservers.numqueriedservers < 0 ) {
				strcpy( g_recentservers.status.string, "No Response From Master Server." );
			}
			else {
				strcpy( g_recentservers.status.string, "No Servers Found." );
			}

			if( g_rs_servertype == AS_GLOBAL || g_rs_servertype == AS_MPLAYER ) {
				g_recentservers.statusbar.string = rs_threewaveMessage;
			}
			else {
				g_recentservers.statusbar.string = "";
			}

			g_recentservers.master.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.gametype.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.sortkey.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.showempty.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.showfull.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.list.generic.flags			|= QMF_GRAYED;
			g_recentservers.refresh.generic.flags		&= ~QMF_GRAYED;
			g_recentservers.go.generic.flags			|= QMF_GRAYED;
			g_recentservers.remove.generic.flags		|= QMF_GRAYED;
		}

		g_recentservers.list.numitems = 0;
		g_recentservers.list.curvalue = 0;
		g_recentservers.list.top      = 0;

		RecentServers_UpdatePicture();
		return;
	}

	servernodeptr = g_recentservers.serverlist;
	count         = *g_recentservers.numservers;
	for( i = 0, j = 0; i < count; i++, servernodeptr++ ) {
		tableptr = &g_recentservers.table[j];
		tableptr->servernode = servernodeptr;
		buff = tableptr->buff;

		if( !g_rs_emptyservers && !servernodeptr->numclients ) {
			continue;
		}

		if( !g_rs_fullservers && ( servernodeptr->numclients == servernodeptr->maxclients ) ) {
			continue;
		}

		if( servernodeptr->gametype >= 5 ) {
			Com_Printf( "Gametype: %i, curserver: %i\n", g_rs_gametype, servernodeptr->gametype );
		}

		switch( g_rs_gametype ) {
		case GAMES_ALL:
			break;
		case GAMES_FFA:
			if( servernodeptr->gametype != GT_FFA ) {
				continue;
			}
			break;
		case GAMES_TEAMPLAY:
			if( servernodeptr->gametype != GT_TEAM ) {
				continue;
			}
			break;
		case GAMES_TOURNEY:
			if( servernodeptr->gametype != GT_TOURNAMENT ) {
				continue;
			}
			break;
		case GAMES_CTF:
			if( servernodeptr->gametype != GT_CTF ) {
				continue;
			}
			break;
		case GAMES_PORTAL:
			if( servernodeptr->gametype != 5 ) {
				continue;
			}
			break;
		case GAMES_CTFS:
			if( servernodeptr->gametype != GT_CTFS ) {
				continue;
			}
			break;
		case GAMES_CCTF:
			if( servernodeptr->gametype != GT_CCTF ) {
				continue;
			}
			break;
		}

		if( servernodeptr->pingtime < servernodeptr->minPing ) {
			pingColor = S_COLOR_BLUE;
		}
		else if( servernodeptr->maxPing && servernodeptr->pingtime > servernodeptr->maxPing ) {
			pingColor = S_COLOR_BLUE;
		}
		else if( servernodeptr->pingtime < 200 ) {
			pingColor = S_COLOR_GREEN;
		}
		else if( servernodeptr->pingtime < 400 ) {
			pingColor = S_COLOR_YELLOW;
		}
		else {
			pingColor = S_COLOR_RED;
		}

		Com_sprintf( buff, MAX_LISTBOXWIDTH, "%-20.20s %-12.12s %2d/%2d %-8.8s %3s %s%3d",
			servernodeptr->hostname, servernodeptr->mapname, servernodeptr->numclients,
			servernodeptr->maxclients, servernodeptr->gamename,
			rs_netnames[servernodeptr->nettype], pingColor, servernodeptr->pingtime );
		j++;
	}

	g_recentservers.list.numitems = j;
	g_recentservers.list.curvalue = 0;
	g_recentservers.list.top      = 0;

	RecentServers_UpdatePicture();
}


static void RecentServers_Remove( void ) {
	int					i;
	rs_servernode_t*	servernodeptr;
	rs_table_t*			tableptr;

	if( !g_recentservers.list.numitems ) {
		return;
	}

	tableptr      = &g_recentservers.table[g_recentservers.list.curvalue];
	servernodeptr = tableptr->servernode;

	for( i = 0; i < g_recentservers.numfavoriteaddresses; i++ ) {
		if( !Q_stricmp( g_recentservers.favoriteaddresses[i], servernodeptr->adrstr ) ) {
			break;
		}
	}

	if( i <= g_recentservers.numfavoriteaddresses - 1 ) {
		if( i < g_recentservers.numfavoriteaddresses - 1 ) {
			memcpy( &g_recentservers.favoriteaddresses[i], &g_recentservers.favoriteaddresses[i+1],
				( g_recentservers.numfavoriteaddresses - i - 1 ) * MAX_ADDRESSLENGTH );
		}
		g_recentservers.numfavoriteaddresses--;
	}

	for( i = 0; i < g_rs_numfavoriteservers; i++ ) {
		if( &g_rs_favoriteserverlist[i] == servernodeptr ) {
			break;
		}
	}

	if( i <= g_rs_numfavoriteservers - 1 ) {
		if( i < g_rs_numfavoriteservers - 1 ) {
			memcpy( &g_rs_favoriteserverlist[i], &g_rs_favoriteserverlist[i+1],
				( g_rs_numfavoriteservers - i - 1 ) * sizeof( rs_servernode_t ) );
		}
		g_rs_numfavoriteservers--;
	}

	g_recentservers.numqueriedservers = g_recentservers.numfavoriteaddresses;
	g_recentservers.currentping       = g_recentservers.numfavoriteaddresses;
}


static void RecentServers_Insert( char* adrstr, char* info, int pingtime ) {
	rs_servernode_t*	servernodeptr;
	char*				s;
	int					i;

	if( ( pingtime >= RecentServers_MaxPing() ) && ( g_rs_servertype != AS_FAVORITES ) ) {
		return;
	}

	if( *g_recentservers.numservers >= g_recentservers.maxservers ) {
		servernodeptr = g_recentservers.serverlist + ( *g_recentservers.numservers ) - 1;
	}
	else {
		servernodeptr = g_recentservers.serverlist + ( *g_recentservers.numservers );
		( *g_recentservers.numservers )++;
	}

	Q_strncpyz( servernodeptr->adrstr, adrstr, MAX_ADDRESSLENGTH );

	Q_strncpyz( servernodeptr->hostname, Info_ValueForKey( info, "hostname" ), MAX_HOSTNAMELENGTH );
	Q_CleanStr( servernodeptr->hostname );
	Q_strupr( servernodeptr->hostname );

	Q_strncpyz( servernodeptr->mapname, Info_ValueForKey( info, "mapname" ), MAX_MAPNAMELENGTH );
	Q_CleanStr( servernodeptr->mapname );
	Q_strupr( servernodeptr->mapname );

	servernodeptr->numclients = atoi( Info_ValueForKey( info, "clients" ) );
	servernodeptr->maxclients = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
	servernodeptr->pingtime   = pingtime;
	servernodeptr->minPing    = atoi( Info_ValueForKey( info, "minPing" ) );
	servernodeptr->maxPing    = atoi( Info_ValueForKey( info, "maxPing" ) );
	servernodeptr->nettype    = atoi( Info_ValueForKey( info, "nettype" ) );

	s = Info_ValueForKey( info, "game" );
	i = atoi( Info_ValueForKey( info, "gametype" ) );
	if( i < 0 ) {
		i = 0;
	}
	else if( i > 11 ) {
		i = 12;
	}
	if( *s ) {
		servernodeptr->gametype = i;
		Q_strncpyz( servernodeptr->gamename, s, sizeof( servernodeptr->gamename ) );
	}
	else {
		servernodeptr->gametype = i;
		Q_strncpyz( servernodeptr->gamename, rs_gamenames[i], sizeof( servernodeptr->gamename ) );
	}
}


static void RecentServers_InsertFavorites( void ) {
	int		i;
	int		j;
	char	info[MAX_INFO_STRING];

	info[0] = '\0';
	Info_SetValueForKey( info, "hostname", "No Response" );
	for( i = 0; i < g_recentservers.numfavoriteaddresses; i++ ) {
		for( j = 0; j < g_rs_numfavoriteservers; j++ ) {
			if( !Q_stricmp( g_recentservers.favoriteaddresses[i], g_rs_favoriteserverlist[j].adrstr ) ) {
				break;
			}
		}

		if( j >= g_rs_numfavoriteservers ) {
			RecentServers_Insert( g_recentservers.favoriteaddresses[i], info, RecentServers_MaxPing() );
		}
	}
}


static void RecentServers_LoadFavorites( void ) {
	int				i;
	int				j;
	int				numtempitems;
	char			emptyinfo[MAX_INFO_STRING];
	char			adrstr[MAX_ADDRESSLENGTH];
	rs_servernode_t	templist[MAX_RECENTSERVERS];
	qboolean		found;

	found        = qfalse;
	emptyinfo[0] = '\0';

	memcpy( templist, g_rs_favoriteserverlist, sizeof( rs_servernode_t ) * MAX_RECENTSERVERS );
	numtempitems = g_rs_numfavoriteservers;

	memset( g_rs_favoriteserverlist, 0, sizeof( rs_servernode_t ) * MAX_RECENTSERVERS );
	g_rs_numfavoriteservers = 0;

	for( i = 0; i < MAX_RECENTSERVERS; i++ ) {
		trap_Cvar_VariableStringBuffer( va( "ui_lastServer%d", i + 1 ), adrstr, MAX_ADDRESSLENGTH );
		if( !adrstr[0] ) {
			continue;
		}
		if( adrstr[0] < '0' || adrstr[0] > '9' ) {
			continue;
		}

		strcpy( g_recentservers.favoriteaddresses[g_rs_numfavoriteservers], adrstr );

		for( j = 0; j < numtempitems; j++ ) {
			if( !Q_stricmp( templist[j].adrstr, adrstr ) ) {
				break;
			}
		}

		if( j < numtempitems ) {
			memcpy( &g_rs_favoriteserverlist[g_rs_numfavoriteservers], &templist[j], sizeof( rs_servernode_t ) );
			found = qtrue;
		}
		else {
			Q_strncpyz( g_rs_favoriteserverlist[g_rs_numfavoriteservers].adrstr, adrstr, MAX_ADDRESSLENGTH );
			g_rs_favoriteserverlist[g_rs_numfavoriteservers].pingtime = RecentServers_MaxPing();
		}

		g_rs_numfavoriteservers++;
	}

	g_recentservers.numfavoriteaddresses = g_rs_numfavoriteservers;

	if( !found ) {
		g_rs_numfavoriteservers = 0;
	}
}


static void RecentServers_StopRefresh( void ) {
	if( !g_recentservers.refreshservers ) {
		return;
	}

	g_recentservers.refreshservers = qfalse;

	if( g_rs_servertype == AS_FAVORITES ) {
		RecentServers_InsertFavorites();
	}

	if( g_recentservers.numqueriedservers >= 0 ) {
		g_recentservers.currentping       = *g_recentservers.numservers;
		g_recentservers.numqueriedservers = *g_recentservers.numservers;
	}

	qsort( g_recentservers.serverlist, *g_recentservers.numservers, sizeof( rs_servernode_t ), RecentServers_Compare );

	RecentServers_UpdateMenu();
}


static void RecentServers_DoRefresh( void ) {
	int		i;
	int		j;
	int		time;
	int		maxPing;
	char	adrstr[MAX_ADDRESSLENGTH];
	char	info[MAX_INFO_STRING];

	if( uis.realtime < g_recentservers.refreshtime ) {
		if( g_rs_servertype != AS_FAVORITES ) {
			if( g_rs_servertype == AS_LOCAL ) {
				if( !trap_LAN_GetServerCount( g_rs_servertype ) ) {
					return;
				}
			}
			if( trap_LAN_GetServerCount( g_rs_servertype ) < 0 ) {
				return;
			}
		}
	}

	if( uis.realtime < g_recentservers.nextpingtime ) {
		return;
	}

	g_recentservers.nextpingtime = uis.realtime + 25;

	maxPing = RecentServers_MaxPing();
	for( i = 0; i < MAX_PINGREQUESTS; i++ ) {
		trap_LAN_GetPing( i, adrstr, MAX_ADDRESSLENGTH, &time );
		if( !adrstr[0] ) {
			continue;
		}

		for( j = 0; j < MAX_PINGREQUESTS; j++ ) {
			if( !Q_stricmp( adrstr, g_recentservers.pinglist[j].adrstr ) ) {
				break;
			}
		}

		if( j < MAX_PINGREQUESTS ) {
			if( !time ) {
				time = uis.realtime - g_recentservers.pinglist[j].start;
				if( time < maxPing ) {
					continue;
				}
			}

			if( time > maxPing ) {
				info[0] = '\0';
				time    = maxPing;
			}
			else {
				trap_LAN_GetPingInfo( i, info, MAX_INFO_STRING );
			}

			if( !Q_stricmp( Info_ValueForKey( info, "game" ), "threewave" ) ) {
				RecentServers_Insert( adrstr, info, time );
			}

			g_recentservers.pinglist[j].adrstr[0] = '\0';
		}

		trap_LAN_ClearPing( i );
	}

	if( g_rs_servertype == AS_FAVORITES ) {
		g_recentservers.numqueriedservers = g_recentservers.numfavoriteaddresses;
	}
	else {
		g_recentservers.numqueriedservers = trap_LAN_GetServerCount( g_rs_servertype );
	}

	for( i = 0; i < MAX_PINGREQUESTS && g_recentservers.currentping < g_recentservers.numqueriedservers; i++ ) {
		if( trap_LAN_GetPingQueueCount() >= MAX_PINGREQUESTS ) {
			break;
		}

		for( j = 0; j < MAX_PINGREQUESTS; j++ ) {
			if( !g_recentservers.pinglist[j].adrstr[0] ) {
				break;
			}
		}

		if( j >= MAX_PINGREQUESTS ) {
			break;
		}

		if( g_rs_servertype == AS_FAVORITES ) {
			strcpy( adrstr, g_recentservers.favoriteaddresses[g_recentservers.currentping] );
		}
		else {
			trap_LAN_GetServerAddressString( g_rs_servertype, g_recentservers.currentping, adrstr, MAX_ADDRESSLENGTH );
		}

		strcpy( g_recentservers.pinglist[j].adrstr, adrstr );
		g_recentservers.pinglist[j].start = uis.realtime;

		trap_Cmd_ExecuteText( EXEC_NOW, va( "ping %s\n", adrstr ) );

		g_recentservers.currentping++;
	}

	if( !trap_LAN_GetPingQueueCount() ) {
		RecentServers_StopRefresh();
		return;
	}

	RecentServers_UpdateMenu();
}


static void RecentServers_StartRefresh( void ) {
	int		i;
	char	myargs[32], protocol[32];

	memset( g_recentservers.serverlist, 0, g_recentservers.maxservers * sizeof( rs_table_t ) );

	for( i = 0; i < MAX_PINGREQUESTS; i++ ) {
		g_recentservers.pinglist[i].adrstr[0] = '\0';
		trap_LAN_ClearPing( i );
	}

	g_recentservers.refreshservers    = qtrue;
	g_recentservers.currentping       = 0;
	g_recentservers.nextpingtime      = 0;
	*g_recentservers.numservers       = 0;
	g_recentservers.numqueriedservers = 0;

	g_recentservers.refreshtime = uis.realtime + 5000;

	RecentServers_UpdateMenu();

	if( g_rs_servertype == AS_LOCAL ) {
		trap_Cmd_ExecuteText( EXEC_APPEND, "localservers\n" );
		return;
	}

	if( g_rs_servertype == AS_GLOBAL || g_rs_servertype == AS_MPLAYER ) {
		if( g_rs_servertype == AS_GLOBAL ) {
			i = 0;
		}
		else {
			i = 1;
		}

		switch( g_recentservers.gametype.curvalue ) {
		default:
		case GAMES_ALL:
			myargs[0] = 0;
			break;
		case GAMES_FFA:
			strcpy( myargs, " ffa" );
			break;
		case GAMES_TEAMPLAY:
			strcpy( myargs, " team" );
			break;
		case GAMES_TOURNEY:
			strcpy( myargs, " tourney" );
			break;
		case GAMES_CTF:
			strcpy( myargs, " ctf" );
			break;
		}

		if( g_rs_emptyservers ) {
			strcat( myargs, " empty" );
		}

		if( g_rs_fullservers ) {
			strcat( myargs, " full" );
		}

		protocol[0] = '\0';
		trap_Cvar_VariableStringBuffer( "debug_protocol", protocol, sizeof( protocol ) );
		if( strlen( protocol ) ) {
			trap_Cmd_ExecuteText( EXEC_APPEND, va( "globalservers %d %s%s\n", i, protocol, myargs ) );
		}
		else {
			trap_Cmd_ExecuteText( EXEC_APPEND, va( "globalservers %d %d%s\n", i, (int)trap_Cvar_VariableValue( "protocol" ), myargs ) );
		}
	}
}


static void RecentServers_SaveChanges( void ) {
	int	i;

	for( i = 0; i < g_recentservers.numfavoriteaddresses; i++ ) {
		trap_Cvar_Set( va( "server%d", i + 1 ), g_recentservers.favoriteaddresses[i] );
	}

	for( ; i < MAX_RECENTSERVERS; i++ ) {
		trap_Cvar_Set( va( "server%d", i + 1 ), "" );
	}
}


static void RecentServers_Sort( int type ) {
	if( g_rs_sortkey == type ) {
		return;
	}

	g_rs_sortkey = type;
	qsort( g_recentservers.serverlist, *g_recentservers.numservers, sizeof( rs_servernode_t ), RecentServers_Compare );
}


static void RecentServers_SetType( int type ) {
	if( g_rs_servertype == type ) {
		return;
	}

	g_rs_servertype = type;

	switch( type ) {
	default:
	case AS_LOCAL:
		g_recentservers.remove.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.save.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.serverlist = g_rs_localserverlist;
		g_recentservers.numservers = &g_rs_numlocalservers;
		g_recentservers.maxservers = MAX_LOCALSERVERS;
		break;

	case AS_GLOBAL:
		g_recentservers.remove.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.save.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.serverlist = g_rs_globalserverlist;
		g_recentservers.numservers = &g_rs_numglobalservers;
		g_recentservers.maxservers = MAX_GLOBALSERVERS;
		break;

	case AS_FAVORITES:
		g_recentservers.remove.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.save.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.serverlist = g_rs_favoriteserverlist;
		g_recentservers.numservers = &g_rs_numfavoriteservers;
		g_recentservers.maxservers = MAX_RECENTSERVERS;
		break;

	case AS_MPLAYER:
		g_recentservers.remove.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.save.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_recentservers.serverlist = g_rs_mplayerserverlist;
		g_recentservers.numservers = &g_rs_nummplayerservers;
		g_recentservers.maxservers = MAX_GLOBALSERVERS;
		break;
	}

	if( !*g_recentservers.numservers ) {
		RecentServers_StartRefresh();
	}
	else {
		g_recentservers.currentping       = *g_recentservers.numservers;
		g_recentservers.numqueriedservers = *g_recentservers.numservers;
		RecentServers_UpdateMenu();
	}
	strcpy( g_recentservers.status.string, "hit refresh to update" );
}


static void RecentServers_SaveToFavorites( void ) {
	int					i;
	rs_servernode_t*	servernode;

	if( g_rs_numfavoriteservers == MAX_RECENTSERVERS ) {
		return;
	}
	if( !g_recentservers.list.numitems ) {
		return;
	}

	servernode = g_recentservers.table[g_recentservers.list.curvalue].servernode;
	for( i = 0; i < g_rs_numfavoriteservers; i++ ) {
		if( !Q_stricmp( g_recentservers.favoriteaddresses[i], servernode->adrstr ) ) {
			return;
		}
	}

	strcpy( g_recentservers.favoriteaddresses[g_rs_numfavoriteservers], servernode->adrstr );
	memcpy( &g_rs_favoriteserverlist[g_rs_numfavoriteservers], servernode, sizeof( rs_servernode_t ) );
	g_rs_numfavoriteservers++;
	g_recentservers.numfavoriteaddresses = g_rs_numfavoriteservers;
}


static void RecentServers_Event( void* ptr, int event ) {
	int		id;

	id = ((menucommon_s*)ptr)->id;

	if( event != QM_ACTIVATED && id != ID_LIST ) {
		return;
	}

	switch( id ) {
	case ID_MASTER:
		trap_Cvar_SetValue( "ui_browserMaster", g_recentservers.master.curvalue );
		RecentServers_SetType( g_recentservers.master.curvalue );
		break;

	case ID_GAMETYPE:
		trap_Cvar_SetValue( "ui_browserGameType", g_recentservers.gametype.curvalue );
		g_rs_gametype = g_recentservers.gametype.curvalue;
		RecentServers_UpdateMenu();
		break;

	case ID_SORTKEY:
		trap_Cvar_SetValue( "ui_browserSortKey", g_recentservers.sortkey.curvalue );
		RecentServers_Sort( g_recentservers.sortkey.curvalue );
		RecentServers_UpdateMenu();
		break;

	case ID_SHOW_FULL:
		trap_Cvar_SetValue( "ui_browserShowFull", g_recentservers.showfull.curvalue );
		g_rs_fullservers = g_recentservers.showfull.curvalue;
		RecentServers_UpdateMenu();
		break;

	case ID_SHOW_EMPTY:
		trap_Cvar_SetValue( "ui_browserShowEmpty", g_recentservers.showempty.curvalue );
		g_rs_emptyservers = g_recentservers.showempty.curvalue;
		RecentServers_UpdateMenu();
		break;

	case ID_LIST:
		if( event == QM_GOTFOCUS ) {
			RecentServers_UpdatePicture();
		}
		break;

	case ID_SAVE:
		RecentServers_SaveToFavorites();
		RecentServers_SaveChanges();
		break;

	case ID_SCROLL_UP:
		ScrollList_Key( &g_recentservers.list, K_UPARROW );
		break;

	case ID_SCROLL_DOWN:
		ScrollList_Key( &g_recentservers.list, K_DOWNARROW );
		break;

	case ID_BACK:
		RecentServers_StopRefresh();
		RecentServers_SaveChanges();
		UI_PopMenu();
		break;

	case ID_REFRESH:
		RecentServers_StartRefresh();
		break;

	case ID_SPECIFY:
		UI_SpecifyServerMenu();
		break;

	case ID_CREATE:
		UI_StartServerMenu( qtrue );
		break;

	case ID_CONNECT:
		RecentServers_Go();
		break;

	case ID_REMOVE:
		RecentServers_Remove();
		RecentServers_UpdateMenu();
		break;
	}
}


static void RecentServers_MenuDraw( void ) {
	if( g_recentservers.refreshservers ) {
		RecentServers_DoRefresh();
	}

	Menu_Draw( &g_recentservers.menu );
}


static sfxHandle_t RecentServers_MenuKey( int key ) {
	if( key == K_SPACE && g_recentservers.refreshservers ) {
		RecentServers_StopRefresh();
		return menu_move_sound;
	}

	if( ( key == K_DEL || key == K_KP_DEL ) && ( g_rs_servertype == AS_FAVORITES ) &&
		( Menu_ItemAtCursor( &g_recentservers.menu ) == &g_recentservers.list ) ) {
		RecentServers_Remove();
		RecentServers_UpdateMenu();
		return menu_move_sound;
	}

	if( key == K_MOUSE2 || key == K_ESCAPE ) {
		RecentServers_StopRefresh();
		RecentServers_SaveChanges();
	}

	return Menu_DefaultKey( &g_recentservers.menu, key );
}


void RecentServers_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
	trap_R_RegisterShaderNoMip( ART_CREATE0 );
	trap_R_RegisterShaderNoMip( ART_CREATE1 );
	trap_R_RegisterShaderNoMip( ART_SPECIFY0 );
	trap_R_RegisterShaderNoMip( ART_SPECIFY1 );
	trap_R_RegisterShaderNoMip( ART_REFRESH0 );
	trap_R_RegisterShaderNoMip( ART_REFRESH1 );
	trap_R_RegisterShaderNoMip( ART_CONNECT0 );
	trap_R_RegisterShaderNoMip( ART_CONNECT1 );
	trap_R_RegisterShaderNoMip( ART_ARROWS0 );
	trap_R_RegisterShaderNoMip( ART_ARROWS_UP );
	trap_R_RegisterShaderNoMip( ART_ARROWS_DOWN );
	trap_R_RegisterShaderNoMip( ART_UNKNOWNMAP );
	trap_R_RegisterShaderNoMip( ART_SAVE0 );
	trap_R_RegisterShaderNoMip( ART_SAVE1 );
	trap_R_RegisterShaderNoMip( ART_GRLOGO );
}


static void RecentServers_MenuInit( void ) {
	int			i;
	int			type;
	int			y;
	static char	statusbuffer[MAX_STATUSLENGTH];
	static char	grname_buf[64];

	memset( &g_recentservers, 0, sizeof( recentservers_t ) );

	RecentServers_Cache();

	g_recentservers.menu.fullscreen = qtrue;
	g_recentservers.menu.wrapAround = qtrue;
	g_recentservers.menu.draw       = RecentServers_MenuDraw;
	g_recentservers.menu.key        = RecentServers_MenuKey;

	g_recentservers.banner.generic.type  = MTYPE_BTEXT;
	g_recentservers.banner.generic.flags = QMF_CENTER_JUSTIFY;
	g_recentservers.banner.generic.x     = 320;
	g_recentservers.banner.generic.y     = 16;
	g_recentservers.banner.string        = "RECENT SERVERS";
	g_recentservers.banner.style         = UI_CENTER;
	g_recentservers.banner.color         = color_white;

	g_recentservers.grlogo.generic.type  = MTYPE_BITMAP;
	g_recentservers.grlogo.generic.name  = ART_GRLOGO;
	g_recentservers.grlogo.generic.flags = QMF_INACTIVE|QMF_HIDDEN;
	g_recentservers.grlogo.generic.x     = 530;
	g_recentservers.grlogo.generic.y     = 40;
	g_recentservers.grlogo.width         = 32;
	g_recentservers.grlogo.height        = 64;

	g_recentservers.grname.generic.type  = MTYPE_TEXT;
	g_recentservers.grname.generic.flags = QMF_HIDDEN;
	g_recentservers.grname.generic.x     = g_recentservers.grlogo.generic.x + g_recentservers.grlogo.width / 2;
	g_recentservers.grname.generic.y     = g_recentservers.grlogo.generic.y + g_recentservers.grlogo.height + 2;
	g_recentservers.grname.string        = grname_buf;
	g_recentservers.grname.style         = UI_CENTER|UI_SMALLFONT;
	g_recentservers.grname.color         = menu_text_color;

	g_recentservers.practice.generic.type  = MTYPE_TEXT;
	g_recentservers.practice.generic.flags = QMF_HIDDEN;
	g_recentservers.practice.generic.x     = 546;
	g_recentservers.practice.generic.y     = 46;
	g_recentservers.practice.string        = "practice";
	g_recentservers.practice.style         = UI_CENTER|UI_SMALLFONT;
	g_recentservers.practice.color         = menu_text_color;

	y = 80;
	g_recentservers.master.generic.type     = MTYPE_SPINCONTROL;
	g_recentservers.master.generic.name     = "Servers:";
	g_recentservers.master.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	g_recentservers.master.generic.callback = RecentServers_Event;
	g_recentservers.master.generic.id       = ID_MASTER;
	g_recentservers.master.generic.x        = 320;
	g_recentservers.master.generic.y        = y;
	g_recentservers.master.itemnames        = rs_master_items;

	y += SMALLCHAR_HEIGHT;
	g_recentservers.gametype.generic.type     = MTYPE_SPINCONTROL;
	g_recentservers.gametype.generic.name     = "Game Type:";
	g_recentservers.gametype.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	g_recentservers.gametype.generic.callback = RecentServers_Event;
	g_recentservers.gametype.generic.id       = ID_GAMETYPE;
	g_recentservers.gametype.generic.x        = 320;
	g_recentservers.gametype.generic.y        = y;
	g_recentservers.gametype.itemnames        = rs_servertype_items;

	y += SMALLCHAR_HEIGHT;
	g_recentservers.sortkey.generic.type     = MTYPE_SPINCONTROL;
	g_recentservers.sortkey.generic.name     = "Sort By:";
	g_recentservers.sortkey.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	g_recentservers.sortkey.generic.callback = RecentServers_Event;
	g_recentservers.sortkey.generic.id       = ID_SORTKEY;
	g_recentservers.sortkey.generic.x        = 320;
	g_recentservers.sortkey.generic.y        = y;
	g_recentservers.sortkey.itemnames        = rs_sortkey_items;

	y += SMALLCHAR_HEIGHT;
	g_recentservers.showfull.generic.type     = MTYPE_RADIOBUTTON;
	g_recentservers.showfull.generic.name     = "Show Full:";
	g_recentservers.showfull.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	g_recentservers.showfull.generic.callback = RecentServers_Event;
	g_recentservers.showfull.generic.id       = ID_SHOW_FULL;
	g_recentservers.showfull.generic.x        = 320;
	g_recentservers.showfull.generic.y        = y;

	y += SMALLCHAR_HEIGHT;
	g_recentservers.showempty.generic.type     = MTYPE_RADIOBUTTON;
	g_recentservers.showempty.generic.name     = "Show Empty:";
	g_recentservers.showempty.generic.flags    = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
	g_recentservers.showempty.generic.callback = RecentServers_Event;
	g_recentservers.showempty.generic.id       = ID_SHOW_EMPTY;
	g_recentservers.showempty.generic.x        = 320;
	g_recentservers.showempty.generic.y        = y;

	y += 3 * SMALLCHAR_HEIGHT;
	g_recentservers.list.generic.type     = MTYPE_SCROLLLIST;
	g_recentservers.list.generic.flags    = QMF_HIGHLIGHT_IF_FOCUS;
	g_recentservers.list.generic.id       = ID_LIST;
	g_recentservers.list.generic.callback = RecentServers_Event;
	g_recentservers.list.generic.x        = 72;
	g_recentservers.list.generic.y        = y;
	g_recentservers.list.width            = MAX_LISTBOXWIDTH;
	g_recentservers.list.height           = 11;
	g_recentservers.list.itemnames        = (const char **)g_recentservers.items;
	for( i = 0; i < MAX_LISTBOXITEMS; i++ ) {
		g_recentservers.items[i] = g_recentservers.table[i].buff;
	}

	g_recentservers.mappic.generic.type  = MTYPE_BITMAP;
	g_recentservers.mappic.generic.flags = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	g_recentservers.mappic.generic.x     = 256;
	g_recentservers.mappic.generic.y     = 80;
	g_recentservers.mappic.width         = 128;
	g_recentservers.mappic.height        = 96;
	g_recentservers.mappic.errorpic      = ART_UNKNOWNMAP;

	g_recentservers.arrows.generic.type     = MTYPE_BITMAP;
	g_recentservers.arrows.generic.name     = ART_ARROWS0;
	g_recentservers.arrows.generic.flags    = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	g_recentservers.arrows.generic.callback = RecentServers_Event;
	g_recentservers.arrows.generic.x        = 512 + 48;
	g_recentservers.arrows.generic.y        = 240 - 64 + 16;
	g_recentservers.arrows.width            = 64;
	g_recentservers.arrows.height           = 128;

	g_recentservers.up.generic.type     = MTYPE_BITMAP;
	g_recentservers.up.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_MOUSEONLY;
	g_recentservers.up.generic.callback = RecentServers_Event;
	g_recentservers.up.generic.id       = ID_SCROLL_UP;
	g_recentservers.up.generic.x        = 512 + 48;
	g_recentservers.up.generic.y        = 240 - 64 + 16;
	g_recentservers.up.width            = 64;
	g_recentservers.up.height           = 64;
	g_recentservers.up.focuspic         = ART_ARROWS_UP;

	g_recentservers.down.generic.type     = MTYPE_BITMAP;
	g_recentservers.down.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_MOUSEONLY;
	g_recentservers.down.generic.callback = RecentServers_Event;
	g_recentservers.down.generic.id       = ID_SCROLL_DOWN;
	g_recentservers.down.generic.x        = 512 + 48;
	g_recentservers.down.generic.y        = 240 + 16;
	g_recentservers.down.width            = 64;
	g_recentservers.down.height           = 64;
	g_recentservers.down.focuspic         = ART_ARROWS_DOWN;

	y = 376;
	g_recentservers.status.generic.type = MTYPE_TEXT;
	g_recentservers.status.generic.x    = 320;
	g_recentservers.status.generic.y    = y;
	g_recentservers.status.string       = statusbuffer;
	g_recentservers.status.style        = UI_CENTER|UI_SMALLFONT;
	g_recentservers.status.color        = menu_text_color;

	y += SMALLCHAR_HEIGHT;
	g_recentservers.statusbar.generic.type = MTYPE_TEXT;
	g_recentservers.statusbar.generic.x    = 320;
	g_recentservers.statusbar.generic.y    = y;
	g_recentservers.statusbar.string       = "";
	g_recentservers.statusbar.style        = UI_CENTER|UI_SMALLFONT;
	g_recentservers.statusbar.color        = text_color_normal;

	g_recentservers.remove.generic.type     = MTYPE_BITMAP;
	g_recentservers.remove.generic.name     = ART_REMOVE0;
	g_recentservers.remove.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.remove.generic.callback = RecentServers_Event;
	g_recentservers.remove.generic.id       = ID_REMOVE;
	g_recentservers.remove.generic.x        = 450;
	g_recentservers.remove.generic.y        = 86;
	g_recentservers.remove.width            = 96;
	g_recentservers.remove.height           = 48;
	g_recentservers.remove.focuspic         = ART_REMOVE1;

	g_recentservers.save.generic.type     = MTYPE_BITMAP;
	g_recentservers.save.generic.name     = ART_SAVE0;
	g_recentservers.save.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.save.generic.callback = RecentServers_Event;
	g_recentservers.save.generic.id       = ID_SAVE;
	g_recentservers.save.generic.x        = 440;
	g_recentservers.save.generic.y        = 88;
	g_recentservers.save.width            = 128;
	g_recentservers.save.height           = 64;
	g_recentservers.save.focuspic         = ART_SAVE1;

	g_recentservers.back.generic.type     = MTYPE_BITMAP;
	g_recentservers.back.generic.name     = ART_BACK0;
	g_recentservers.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.back.generic.callback = RecentServers_Event;
	g_recentservers.back.generic.id       = ID_BACK;
	g_recentservers.back.generic.x        = 0;
	g_recentservers.back.generic.y        = 480 - 64;
	g_recentservers.back.width            = 128;
	g_recentservers.back.height           = 64;
	g_recentservers.back.focuspic         = ART_BACK1;

	g_recentservers.specify.generic.type     = MTYPE_BITMAP;
	g_recentservers.specify.generic.name     = ART_SPECIFY0;
	g_recentservers.specify.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.specify.generic.callback = RecentServers_Event;
	g_recentservers.specify.generic.id       = ID_SPECIFY;
	g_recentservers.specify.generic.x        = 128;
	g_recentservers.specify.generic.y        = 480 - 64;
	g_recentservers.specify.width            = 128;
	g_recentservers.specify.height           = 64;
	g_recentservers.specify.focuspic         = ART_SPECIFY1;

	g_recentservers.refresh.generic.type     = MTYPE_BITMAP;
	g_recentservers.refresh.generic.name     = ART_REFRESH0;
	g_recentservers.refresh.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.refresh.generic.callback = RecentServers_Event;
	g_recentservers.refresh.generic.id       = ID_REFRESH;
	g_recentservers.refresh.generic.x        = 256;
	g_recentservers.refresh.generic.y        = 480 - 64;
	g_recentservers.refresh.width            = 128;
	g_recentservers.refresh.height           = 64;
	g_recentservers.refresh.focuspic         = ART_REFRESH1;

	g_recentservers.create.generic.type     = MTYPE_BITMAP;
	g_recentservers.create.generic.name     = ART_CREATE0;
	g_recentservers.create.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.create.generic.callback = RecentServers_Event;
	g_recentservers.create.generic.id       = ID_CREATE;
	g_recentservers.create.generic.x        = 384;
	g_recentservers.create.generic.y        = 480 - 64;
	g_recentservers.create.width            = 128;
	g_recentservers.create.height           = 64;
	g_recentservers.create.focuspic         = ART_CREATE1;

	g_recentservers.go.generic.type     = MTYPE_BITMAP;
	g_recentservers.go.generic.name     = ART_CONNECT0;
	g_recentservers.go.generic.flags    = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
	g_recentservers.go.generic.callback = RecentServers_Event;
	g_recentservers.go.generic.id       = ID_CONNECT;
	g_recentservers.go.generic.x        = 640;
	g_recentservers.go.generic.y        = 480 - 64;
	g_recentservers.go.width            = 128;
	g_recentservers.go.height           = 64;
	g_recentservers.go.focuspic         = ART_CONNECT1;

	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.banner );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.grlogo );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.grname );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.practice );

	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.mappic );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.list );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.status );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.statusbar );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.arrows );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.up );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.down );

	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.save );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.back );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.refresh );
	Menu_AddItem( &g_recentservers.menu, (void*) &g_recentservers.go );

	RecentServers_LoadFavorites();

	g_rs_servertype = AS_FAVORITES;
	g_recentservers.master.curvalue = g_rs_servertype;

	g_rs_gametype = Com_Clamp( 0, 7, ui_browserGameType.integer );
	g_recentservers.gametype.curvalue = g_rs_gametype;

	g_rs_sortkey = Com_Clamp( 0, 4, ui_browserSortKey.integer );
	g_recentservers.sortkey.curvalue = g_rs_sortkey;

	g_rs_fullservers = Com_Clamp( 0, 1, ui_browserShowFull.integer );
	g_recentservers.showfull.curvalue = g_rs_fullservers;

	g_rs_emptyservers = Com_Clamp( 0, 1, ui_browserShowEmpty.integer );
	g_recentservers.showempty.curvalue = g_rs_emptyservers;

	type = g_rs_servertype;
	g_rs_servertype = -1;
	RecentServers_SetType( type );

	trap_Cvar_Register( NULL, "debug_protocol", "", 0 );
}


/*
=================
UI_RecentServersMenu
=================
*/
void UI_RecentServersMenu( void ) {
	RecentServers_MenuInit();
	UI_PushMenu( &g_recentservers.menu );
}


/*
=================
UI_ShiftRecentServers
=================
*/
static void UI_ShiftRecentServers( int count, const char *newServer ) {
	char	buf[MAX_ADDRESSLENGTH];

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( "ui_lastServer3", buf, sizeof( buf ) );
	trap_Cvar_Set( "ui_lastServer4", buf );

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( "ui_lastServer2", buf, sizeof( buf ) );
	trap_Cvar_Set( "ui_lastServer3", buf );

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( "ui_lastServer1", buf, sizeof( buf ) );
	trap_Cvar_Set( "ui_lastServer2", buf );

	trap_Cvar_Set( "ui_lastServer1", newServer );
}


/*
=================
UI_AddToRecentServers
=================
*/
void UI_AddToRecentServers( const char *address ) {
	int		i;
	int		pingtime;
	char	adrstr[MAX_ADDRESSLENGTH];
	char	resolved[MAX_ADDRESSLENGTH];

	for( i = 0; i < MAX_RECENTSERVERS; i++ ) {
		trap_Cvar_VariableStringBuffer( va( "ui_lastServer%d", i + 1 ), adrstr, sizeof( adrstr ) );
		if( !strcmp( adrstr, address ) || !strcmp( adrstr, va( "%s:27960", address ) ) ) {
			return;
		}
	}

	if( address[0] < '0' || address[0] > '9' ) {
		trap_LAN_ClearPing( 0 );
		trap_Cmd_ExecuteText( EXEC_NOW, va( "ping %s\n", address ) );
		trap_LAN_GetPing( 0, resolved, sizeof( resolved ), &pingtime );
		if( !strstr( resolved, ":" ) ) {
			UI_ShiftRecentServers( MAX_RECENTSERVERS, va( "%s:27960", resolved ) );
		}
		else {
			UI_ShiftRecentServers( MAX_RECENTSERVERS, resolved );
		}
	}
	else {
		if( !strstr( address, ":" ) ) {
			UI_ShiftRecentServers( MAX_RECENTSERVERS, va( "%s:27960", address ) );
		}
		else {
			UI_ShiftRecentServers( MAX_RECENTSERVERS, address );
		}
	}
}
