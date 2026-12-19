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
// ui_startserver_data.c -- UI Enhanced v1.0 Start Server shared data & cvar serialization
//
#include "ui_startserver_q3.h"

scriptdata_t s_scriptdata;

int gametype_remap[6] = { 0, 1, 3, 4, 5, 6 };

int gametype_remap2[11] = { 0, 1, 0, 2, 3, 4, 3, 0, 0, 0, 0 };

const char *gametype_cvar_base[6] = {
	"uie_ffa_%s",
	"uie_tourney_%s",
	"uie_team_%s",
	"uie_ctf_%s",
	"uie_ctfs_%s",
	NULL
};

static const char *idmap_list[] = {
	"q3dm0", "q3dm1", "q3dm2", "q3dm3", "q3dm4",
	"q3dm5", "q3dm6", "q3dm7", "q3dm8", "q3dm9",
	"q3dm10", "q3dm11", "q3dm12", "q3dm13", "q3dm14",
	"q3dm15", "q3dm16", "q3dm17", "q3dm18", "q3dm19",
	"q3tourney1", "q3tourney2", "q3tourney3", "q3tourney4", "q3tourney5", "q3tourney6",
	"q3ctf1", "q3ctf2", "q3ctf3", "q3ctf4",
	"q3tourney6_ctf",
	"q3wctf1", "q3wctf2", "q3wctf3",
	NULL
};

const char *gametype_items[7] = {
	"Free For All",
	"Tournament",
	"Team Deathmatch",
	"Capture the Flag",
	"CaptureStrike",
	"Classic CTF",
	NULL
};

iteminfo_t serveritemlist[ITEM_COUNT] = {
	{ ITEMGROUP_WEAPON,		0,	"weapon_machinegun",		"mg" },
	{ ITEMGROUP_WEAPON,		1,	"weapon_shotgun",			"sg" },
	{ ITEMGROUP_WEAPON,		2,	"weapon_grenadelauncher",	"gl" },
	{ ITEMGROUP_WEAPON,		3,	"weapon_rocketlauncher",	"rl" },
	{ ITEMGROUP_WEAPON,		4,	"weapon_plasmagun",			"pg" },
	{ ITEMGROUP_WEAPON,		5,	"weapon_lightning",			"lg" },
	{ ITEMGROUP_WEAPON,		6,	"weapon_railgun",			"rg" },
	{ ITEMGROUP_WEAPON,		7,	"weapon_bfg",				"bfg" },

	{ ITEMGROUP_AMMO,		8,	"ammo_bullets",				"amg" },
	{ ITEMGROUP_AMMO,		9,	"ammo_shells",				"asg" },
	{ ITEMGROUP_AMMO,		10,	"ammo_grenades",			"agl" },
	{ ITEMGROUP_AMMO,		11,	"ammo_rockets",				"arl" },
	{ ITEMGROUP_AMMO,		12,	"ammo_cells",				"apg" },
	{ ITEMGROUP_AMMO,		13,	"ammo_lightning",			"alg" },
	{ ITEMGROUP_AMMO,		14,	"ammo_slugs",				"arg" },
	{ ITEMGROUP_AMMO,		15,	"ammo_bfg",					"abfg" },

	{ ITEMGROUP_HEALTH,		16,	"item_health_mega",			"mega" },
	{ ITEMGROUP_HEALTH,		17,	"item_health_small",		"hs" },
	{ ITEMGROUP_HEALTH,		18,	"item_health",				"hm" },
	{ ITEMGROUP_HEALTH,		19,	"item_health_large",		"hl" },

	{ ITEMGROUP_ARMOUR,		20,	"item_armor_body",			"ar" },
	{ ITEMGROUP_ARMOUR,		21,	"item_armor_combat",		"ay" },
	{ ITEMGROUP_ARMOUR,		22,	"item_armor_shard",			"as" },

	{ ITEMGROUP_POWERUPS,	23,	"item_quad",				"quad" },
	{ ITEMGROUP_POWERUPS,	24,	"item_regen",				"reg" },
	{ ITEMGROUP_POWERUPS,	25,	"item_haste",				"hst" },
	{ ITEMGROUP_POWERUPS,	26,	"item_enviro",				"bs" },
	{ ITEMGROUP_POWERUPS,	27,	"item_invis",				"inv" },
	{ ITEMGROUP_POWERUPS,	28,	"item_flight",				"flt" },

	{ ITEMGROUP_HOLDABLES,	29,	"holdable_medkit",			"mk" },
	{ ITEMGROUP_HOLDABLES,	30,	"holdable_teleporter",		"tel" }
};

static char ss_botTmpBuf[PLAYER_SLOTS][4];
static char ss_arenaFragBuf[16];

/*
=================
StartServer_InitDisableItems
=================
*/
void StartServer_InitDisableItems( qboolean registerCvars ) {
	int i;
	char *name;

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		name = va( "disable_%s", serveritemlist[i].mapitem );
		if ( registerCvars ) {
			trap_Cvar_Register( NULL, name, "0", 0 );
		} else {
			trap_Cvar_Set( name, "0" );
		}
	}
}

/*
=================
StartServer_CanFight
=================
*/
qboolean StartServer_CanFight( void ) {
	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) ) {
		if ( s_scriptdata.map.SourceCount == 0 ) {
			return qfalse;
		}
	} else {
		if ( s_scriptdata.map.num_maps == 0 ) {
			return qfalse;
		}
	}
	return qtrue;
}

/*
=================
StartServer_SaveListToCvar
=================
*/
static void StartServer_SaveListToCvar( const char *cvar, char *(*get)( int ), int count, int step, char delim ) {
	char buf[MAX_STRING_CHARS];
	int i, pos;
	char *s;

	if ( step * count >= MAX_STRING_CHARS ) {
		trap_Error( "size*step >= MAX_STRING_CHARS" );
		return;
	}

	pos = 0;
	for ( i = 0; i < count; i++ ) {
		s = get( i );
		Q_strncpyz( buf + pos, s, step );
		pos += strlen( s );
		buf[pos++] = delim;
	}
	buf[pos] = '\0';

	trap_Cvar_Set( cvar, buf );
}

/*
=================
StartServer_LoadListFromCvar
=================
*/
static void StartServer_LoadListFromCvar( const char *cvar, char *(*get)( int ), int count, int step, char delim ) {
	char buf[MAX_STRING_CHARS];
	int pos, len, i;
	char *dest;

	Q_strncpyz( buf, UI_Cvar_VariableString( cvar ), sizeof( buf ) );

	len = strlen( buf );
	for ( pos = 0; pos < len; pos++ ) {
		if ( buf[pos] == delim ) {
			buf[pos] = '\0';
		}
	}

	pos = 0;
	i = 0;
	while ( pos < len && i < count ) {
		dest = get( i );
		Q_strncpyz( dest, &buf[pos], step );
		pos += strlen( &buf[pos] ) + 1;
		i++;
	}

	while ( i < count ) {
		dest = get( i );
		memset( dest, 0, step );
		i++;
	}
}

const char *randommaptype_items[MAX_CUSTOM_MAPTYPES + 6] = {
	"(Any)",
	"(Id only)",
	"(NonId only)",
	"(Bias Id)",
	"(Bias NonId)",
	NULL
};

/*
=================
StartServer_IsIdMap
=================
*/
qboolean StartServer_IsIdMap( const char *mapname ) {
	const char **p;

	p = idmap_list;
	while ( *p ) {
		if ( !Q_stricmp( *p, mapname ) ) {
			return qtrue;
		}
		p++;
	}

	return qfalse;
}

/*
=================
StartServer_IsRandomMapList
=================
*/
qboolean StartServer_IsRandomMapList( int type ) {
	if ( type == MAP_MS_RANDOM || type == MAP_MS_RANDOMEXCLUDE ) {
		return qtrue;
	}
	return qfalse;
}

/*
=================
StartServer_MapPageCount
=================
*/
int StartServer_MapPageCount( void ) {
	int p;

	p = s_scriptdata.map.num_maps / MAPS_PER_PAGE + 1;
	if ( p > MAX_MAP_PAGES ) {
		p = MAX_MAP_PAGES;
	}
	return p;
}

/*
=================
StartServer_RangeClipMapIndex
=================
*/
int StartServer_RangeClipMapIndex( int index ) {
	if ( index < 0 ) {
		return 0;
	}
	if ( index > s_scriptdata.map.num_maps ) {
		index = s_scriptdata.map.num_maps;
	}
	if ( index == MAX_MAPS_LIST ) {
		return MAX_MAPS_LIST - 1;
	}
	return index;
}

static char *StartServer_GetMapShortName( int index ) {
	return s_scriptdata.map.data[index].shortName;
}

static char *StartServer_GetMapFragLimit( int index ) {
	return s_scriptdata.map.data[index].fragLimit;
}

static char *StartServer_GetMapTimeLimit( int index ) {
	return s_scriptdata.map.data[index].timeLimit;
}

/*
=================
StartServer_LoadMapList
=================
*/
void StartServer_LoadMapList( void ) {
	const char *suffix;
	const char *base;

	suffix = "maplist";
	if ( s_scriptdata.map.listSource == MAP_MS_RANDOMEXCLUDE ) {
		suffix = "maplistexclude";
	}
	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	StartServer_LoadListFromCvar( va( (char *)base, suffix ), StartServer_GetMapShortName, MAX_MAPS_LIST, MAX_MAPNAME_LENGTH, ';' );
}

/*
=================
StartServer_SwapMaps
=================
*/
qboolean StartServer_SwapMaps( int a, int b ) {
	static mapinfo_t tmp;

	if ( a < 0 || b < 0 || a == b ) {
		return qfalse;
	}
	if ( a >= s_scriptdata.map.num_maps || b >= s_scriptdata.map.num_maps ) {
		return qfalse;
	}

	memcpy( &tmp, &s_scriptdata.map.data[a], sizeof( mapinfo_t ) );
	memcpy( &s_scriptdata.map.data[a], &s_scriptdata.map.data[b], sizeof( mapinfo_t ) );
	memcpy( &s_scriptdata.map.data[b], &tmp, sizeof( mapinfo_t ) );
	return qtrue;
}

/*
=================
StartServer_StoreMap
=================
*/
void StartServer_StoreMap( int index, int arenaNum ) {
	const char *info;
	const char *shortName;
	const char *longName;
	int len;

	index = StartServer_RangeClipMapIndex( index );
	info = UI_GetArenaInfoByNumber( arenaNum );

	shortName = Info_ValueForKey( info, "map" );
	len = strlen( shortName ) + 1;
	Q_strncpyz( s_scriptdata.map.data[index].shortName, shortName, len );

	longName = Info_ValueForKey( info, "longname" );
	if ( !longName || !longName[0] ) {
		longName = shortName;
	}
	len = strlen( longName ) + 1;
	Q_strncpyz( s_scriptdata.map.data[index].longName, longName, len );

	if ( index == s_scriptdata.map.num_maps ) {
		s_scriptdata.map.num_maps++;
		Q_strncpyz( s_scriptdata.map.data[index].fragLimit, va( "%i", s_scriptdata.map.fragLimit ), MAX_LIMIT_LENGTH );
		Q_strncpyz( s_scriptdata.map.data[index].timeLimit, va( "%i", s_scriptdata.map.timeLimit ), MAX_LIMIT_LENGTH );
	}
}

/*
=================
StartServer_InsertMap
=================
*/
void StartServer_InsertMap( int index, int arenaNum ) {
	int last, i;

	if ( index > MAX_MAPS_LIST - 1 ) {
		return;
	}

	index = StartServer_RangeClipMapIndex( index );
	last = s_scriptdata.map.num_maps - 1;
	if ( last == MAX_MAPS_LIST - 1 )
		last--;
	else
		s_scriptdata.map.num_maps++;

	for ( i = last; i >= index; i-- )
		memcpy( &s_scriptdata.map.data[i + 1], &s_scriptdata.map.data[i], sizeof( mapinfo_t ) );

	StartServer_StoreMap( index, arenaNum );
	Q_strncpyz( s_scriptdata.map.data[index].fragLimit, va( "%i", s_scriptdata.map.fragLimit ), MAX_LIMIT_LENGTH );
	Q_strncpyz( s_scriptdata.map.data[index].timeLimit, va( "%i", s_scriptdata.map.timeLimit ), MAX_LIMIT_LENGTH );
}

/*
=================
StartServer_DeleteMap
=================
*/
void StartServer_DeleteMap( int index ) {
	int i, count;

	if ( index < 0 || index >= MAX_MAPS_LIST ) {
		return;
	}

	count = MAX_MAPS_LIST - index - 1;
	if ( count ) {
		for ( i = 0; i < count; i++ ) {
			memcpy( &s_scriptdata.map.data[index + i], &s_scriptdata.map.data[index + i + 1], sizeof( mapinfo_t ) );
		}
	}
	memset( &s_scriptdata.map.data[MAX_MAPS_LIST - 1], 0, sizeof( mapinfo_t ) );

	if ( index < s_scriptdata.map.num_maps ) {
		s_scriptdata.map.num_maps--;
	}
}

/*
=================
StartServer_RefreshMapNames
=================
*/
void StartServer_RefreshMapNames( void ) {
	int i, j, count;
	const char *info;
	const char *map;

	i = 0;
	count = UI_GetNumArenas();
	while ( i < MAX_MAPS_LIST && s_scriptdata.map.data[i].shortName[0] ) {
		for ( j = 0; j < count; j++ ) {
			info = UI_GetArenaInfoByNumber( j );
			if ( !info ) {
				continue;
			}
			map = Info_ValueForKey( info, "map" );
			if ( !map || !map[0] ) {
				continue;
			}
			if ( !Q_stricmp( s_scriptdata.map.data[i].shortName, map ) ) {
				Q_strncpyz( s_scriptdata.map.data[i].longName, Info_ValueForKey( info, "longname" ), MAX_MAPLONGNAME_LENGTH );
				break;
			}
		}
		if ( j == count ) {
			StartServer_DeleteMap( i );
		} else {
			i++;
		}
	}
	s_scriptdata.map.num_maps = i;
}

/*
=================
StartServer_GetArenaFragLimit
=================
*/
static const char *StartServer_GetArenaFragLimit( int index ) {
	const char *info;
	char *val;

	info = UI_GetArenaInfoByMap( s_scriptdata.map.data[index].shortName );
	val = Info_ValueForKey( info, "fraglimit" );
	if ( val[0] )
		Q_strncpyz( ss_arenaFragBuf, val, sizeof( ss_arenaFragBuf ) );
	else
		Q_strncpyz( ss_arenaFragBuf, va( "%i", s_scriptdata.map.fragLimit ), sizeof( ss_arenaFragBuf ) );

	return ss_arenaFragBuf;
}

/*
=================
StartServer_MapDoAction
=================
*/
void StartServer_MapDoAction( int action, int target, int page, int selected ) {
	int pageStart;
	int i;
	const char *fragStr;
	const char *timeStr;

	pageStart = page * MAPS_PER_PAGE;

	if ( action == 4 ) {
		while ( s_scriptdata.map.num_maps != 0 ) {
			StartServer_DeleteMap( 0 );
		}
		return;
	}

	if ( action == 5 ) {
		for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
			StartServer_DeleteMap( pageStart );
		}
		return;
	}

	if ( action == 0 ) {
		switch ( target ) {
		case 0:
			if ( selected >= 0 ) {
				fragStr = StartServer_GetArenaFragLimit( pageStart + selected );
				Q_strncpyz( s_scriptdata.map.data[pageStart + selected].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 1:
			for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
				fragStr = StartServer_GetArenaFragLimit( pageStart + i );
				Q_strncpyz( s_scriptdata.map.data[pageStart + i].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 2:
			for ( i = 0; i < s_scriptdata.map.num_maps; i++ ) {
				fragStr = StartServer_GetArenaFragLimit( i );
				Q_strncpyz( s_scriptdata.map.data[i].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		}
		return;
	}

	timeStr = va( "%i", s_scriptdata.map.timeLimit );
	if ( action != 2 ) {
		switch ( target ) {
		case 0:
			if ( selected >= 0 ) {
				Q_strncpyz( s_scriptdata.map.data[pageStart + selected].timeLimit, timeStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 1:
			for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
				Q_strncpyz( s_scriptdata.map.data[pageStart + i].timeLimit, timeStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 2:
			for ( i = 0; i < s_scriptdata.map.num_maps; i++ ) {
				Q_strncpyz( s_scriptdata.map.data[i].timeLimit, timeStr, MAX_LIMIT_LENGTH );
			}
			break;
		}
	}

	fragStr = va( "%i", s_scriptdata.map.fragLimit );
	if ( action != 1 ) {
		switch ( target ) {
		case 0:
			if ( selected >= 0 ) {
				Q_strncpyz( s_scriptdata.map.data[pageStart + selected].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 1:
			for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
				Q_strncpyz( s_scriptdata.map.data[pageStart + i].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		case 2:
			for ( i = 0; i < s_scriptdata.map.num_maps; i++ ) {
				Q_strncpyz( s_scriptdata.map.data[i].fragLimit, fragStr, MAX_LIMIT_LENGTH );
			}
			break;
		}
	}
}

/*
=================
StartServer_CountMapsByType
=================
*/
void StartServer_CountMapsByType( void ) {
	int i, j, count, gt, bit, bits, idIdx;
	const char *info;
	char *mapname;

	for ( i = 0; i < 11; i++ ) {
		for ( j = 0; j < 2; j++ ) {
			s_scriptdata.map.type_count[i][j] = 0;
		}
	}

	count = UI_GetNumArenas();
	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !info ) {
			continue;
		}
		mapname = Info_ValueForKey( info, "map" );
		if ( !mapname || !mapname[0] ) {
			continue;
		}

		if ( StartServer_IsIdMap( mapname ) ) {
			idIdx = 0;
		} else {
			idIdx = 1;
		}
		bits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );

		for ( j = 0; j < 6; j++ ) {
			gt = gametype_remap[j];
			bit = ( 1 << gt );
			if ( gt == 0 ) {
				bit |= ( 1 << GT_SINGLE_PLAYER );
			}
			if ( bit & bits ) {
				s_scriptdata.map.type_count[ gametype_remap2[gt] ][ idIdx ]++;
			}
		}
	}
}

/*
=================
StartServer_SaveMapList
=================
*/
void StartServer_SaveMapList( void ) {
	const char *suffix;
	const char *base;

	suffix = "maplist";
	if ( s_scriptdata.map.listSource == MAP_MS_RANDOMEXCLUDE ) {
		suffix = "maplistexclude";
	}
	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	StartServer_SaveListToCvar( va( (char *)base, suffix ), StartServer_GetMapShortName, MAX_MAPS_LIST, MAX_MAPNAME_LENGTH, ';' );
}

/*
=================
StartServer_LoadMapData
=================
*/
static void StartServer_LoadMapData( void ) {
	const char *base;
	const char *fragCvar;
	const char *fragTypeCvar;
	char buf[64];
	int i, numCustom;
	qboolean isCapture;

	isCapture = qfalse;
	fragCvar = "customfraglimits";
	fragTypeCvar = "fragtype";

	switch ( s_scriptdata.gametype ) {
	case GT_FFA:
	default:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ffa_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ffa_timelimit" ) );
		break;
	case GT_TOURNAMENT:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_tourney_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_tourney_timelimit" ) );
		break;
	case GT_TEAM:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_team_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_team_timelimit" ) );
		break;
	case GT_CTF:
	case GT_CCTF:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 100, trap_Cvar_VariableValue( "ui_ctf_capturelimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ctf_timelimit" ) );
		fragCvar = "customcapturelimits";
		fragTypeCvar = "capturetype";
		break;
	case GT_CTFS:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 100, trap_Cvar_VariableValue( "ui_ctfs_pointlimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ctfs_timelimit" ) );
		break;
	}

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	StartServer_LoadListFromCvar( va( (char *)base, fragCvar ), StartServer_GetMapFragLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );
	StartServer_LoadListFromCvar( va( (char *)base, "customtimelimits" ), StartServer_GetMapTimeLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );

	s_scriptdata.map.fragLimitType = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( va( (char *)base, fragTypeCvar ) ) );
	s_scriptdata.map.timeLimitType = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( va( (char *)base, "timetype" ) ) );
	s_scriptdata.map.Repeat = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "MapRepeat" ) ) );
	s_scriptdata.map.listSource = (int)Com_Clamp( 0, 3, trap_Cvar_VariableValue( va( (char *)base, "MapSource" ) ) );

	StartServer_LoadMapList();

	s_scriptdata.map.Repeat = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "MapRepeat" ) ) );
	s_scriptdata.map.SourceCount = (int)Com_Clamp( 2, 99, trap_Cvar_VariableValue( va( (char *)base, "RandomMapCount" ) ) );

	trap_Cvar_VariableStringBuffer( va( (char *)base, "RandomMapType" ), buf, sizeof( buf ) );
	s_scriptdata.map.SourceType = (int)Com_Clamp( 0, 4, (float)atoi( buf ) );
	numCustom = StartServer_NumCustomMapTypes();
	for ( i = 0; i < numCustom; i++ ) {
		if ( !Q_stricmp( buf, randommaptype_items[5 + i] ) ) {
			s_scriptdata.map.SourceType = 5 + i;
			break;
		}
	}

	StartServer_RefreshMapNames();
}

/*
=================
StartServer_SaveMapData
=================
*/
static void StartServer_SaveMapData( void ) {
	const char *base;
	const char *fragCvar;
	const char *fragTypeCvar;
	int srcType;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	fragCvar = "customfraglimits";
	fragTypeCvar = "fragtype";

	switch ( s_scriptdata.gametype ) {
	case GT_FFA:
	default:
		trap_Cvar_SetValue( "ui_ffa_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_ffa_timelimit", s_scriptdata.map.timeLimit );
		break;
	case GT_TOURNAMENT:
		trap_Cvar_SetValue( "ui_tourney_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_tourney_timelimit", s_scriptdata.map.timeLimit );
		break;
	case GT_TEAM:
		trap_Cvar_SetValue( "ui_team_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_team_timelimit", s_scriptdata.map.timeLimit );
		break;
	case GT_CTF:
		trap_Cvar_SetValue( "ui_ctf_capturelimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_ctf_timelimit", s_scriptdata.map.timeLimit );
		fragCvar = "customcapturelimits";
		fragTypeCvar = "capturetype";
		break;
	}

	StartServer_SaveMapList();

	trap_Cvar_SetValue( va( (char *)base, "MapSource" ), s_scriptdata.map.listSource );

	StartServer_SaveListToCvar( va( (char *)base, fragCvar ), StartServer_GetMapFragLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );
	StartServer_SaveListToCvar( va( (char *)base, "customtimelimits" ), StartServer_GetMapTimeLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );

	trap_Cvar_SetValue( va( (char *)base, fragTypeCvar ), s_scriptdata.map.fragLimitType );
	trap_Cvar_SetValue( va( (char *)base, "timetype" ), s_scriptdata.map.timeLimitType );
	trap_Cvar_SetValue( va( (char *)base, "MapRepeat" ), s_scriptdata.map.Repeat );
	trap_Cvar_SetValue( va( (char *)base, "RandomMapCount" ), s_scriptdata.map.SourceCount );

	srcType = s_scriptdata.map.SourceType;
	if ( srcType < 5 )
		trap_Cvar_SetValue( va( (char *)base, "RandomMapType" ), srcType );
	else
		trap_Cvar_Set( va( (char *)base, "RandomMapType" ), randommaptype_items[srcType] );
}

/*
=================
StartServer_IsBotArenaScript
=================
*/
qboolean StartServer_IsBotArenaScript( int type ) {
	if ( type == BOTTYPE_ARENASCRIPT || type == BOTTYPE_RANDOMARENASCRIPT ) {
		return qtrue;
	}
	return qfalse;
}

/*
=================
StartServer_IsRandomBotExclude
=================
*/
qboolean StartServer_IsRandomBotExclude( int type ) {
	if ( type == BOTTYPE_RANDOMEXCLUDE || type == BOTTYPE_RANDOMARENASCRIPT ) {
		return qtrue;
	}
	return qfalse;
}

/*
=================
StartServer_IsRandomBotList
=================
*/
qboolean StartServer_IsRandomBotList( int type ) {
	if ( type == BOTTYPE_RANDOM || type == BOTTYPE_RANDOMEXCLUDE || type == BOTTYPE_RANDOMARENASCRIPT ) {
		return qtrue;
	}
	return qfalse;
}

/*
=================
StartServer_DecodeBotSkill
=================
*/
static void StartServer_DecodeBotSkill( botskill_t *s, int val ) {
	val = (int)Com_Clamp( 0, 999, (float)val );
	s->value = (int)Com_Clamp( 0, 4, (float)( ( val / 100 ) % 10 ) );
	s->low = (int)Com_Clamp( 0, 4, (float)( ( val / 10 ) % 10 ) );
	s->high = (int)Com_Clamp( 0, 4, (float)( val % 10 ) );
}

/*
=================
StartServer_SetBotSkillRangeType
=================
*/
void StartServer_SetBotSkillRangeType( int skillType ) {
	qboolean isRange;
	int i;

	if ( ( StartServer_IsRandomBotList( s_scriptdata.bot.typeSelect ) ||
		StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) && skillType >= BOTSKILL_CUSTOMSINGLE ) {
		skillType = BOTSKILL_SAME;
	}

	s_scriptdata.bot.skillType = skillType;
	if ( skillType == BOTSKILL_SAME || skillType == BOTSKILL_CUSTOMSINGLE ) {
		isRange = qfalse;
	} else {
		isRange = qtrue;
	}

	s_scriptdata.bot.globalSkill.range = isRange;
	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		s_scriptdata.bot.skill[i].range = isRange;
	}
}

static char *StartServer_GetBotName( int index ) {
	return s_scriptdata.bot.name[index];
}

static char *StartServer_GetBotTmp( int index ) {
	return ss_botTmpBuf[index];
}

/*
=================
StartServer_BotOnSelectionList
=================
*/
qboolean StartServer_BotOnSelectionList( const char *name ) {
	int i;

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		if ( s_scriptdata.bot.slotType[i] != SLOTTYPE_BOT ) {
			continue;
		}
		if ( !Q_stricmp( name, s_scriptdata.bot.name[i] ) ) {
			return qtrue;
		}
	}
	return qfalse;
}

/*
=================
StartServer_DeleteBotSlot
=================
*/
qboolean StartServer_DeleteBotSlot( int index ) {
	int count, i, last;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return qfalse;
	}

	count = PLAYER_SLOTS - index - 1;
	if ( s_scriptdata.gametype >= GT_TEAM && !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) && index < PLAYER_SLOTS_PERCOL ) {
		count -= PLAYER_SLOTS_PERCOL;
	}

	if ( count ) {
		for ( i = index; i < index + count; i++ ) {
			memcpy( s_scriptdata.bot.name[i], s_scriptdata.bot.name[i + 1], MAX_BOTNAME_LENGTH );
			memcpy( &s_scriptdata.bot.skill[i], &s_scriptdata.bot.skill[i + 1], sizeof( botskill_t ) );
			s_scriptdata.bot.slotType[i] = s_scriptdata.bot.slotType[i + 1];
		}
	}

	last = index + count;
	memset( s_scriptdata.bot.name[last], 0, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.skill[last].value = 0;
	s_scriptdata.bot.skill[last].low = 0;
	s_scriptdata.bot.skill[last].high = 0;
	s_scriptdata.bot.slotType[last] = SLOTTYPE_EMPTY;

	return qtrue;
}

/*
=================
StartServer_InsertBotSlot
=================
*/
qboolean StartServer_InsertBotSlot( int index ) {
	int count, i;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return qfalse;
	}

	count = PLAYER_SLOTS - index - 1;
	if ( s_scriptdata.gametype >= GT_TEAM && index < PLAYER_SLOTS_PERCOL ) {
		count -= PLAYER_SLOTS_PERCOL;
	}

	if ( count ) {
		for ( i = index + count - 1; i >= index; i-- ) {
			memcpy( s_scriptdata.bot.name[i + 1], s_scriptdata.bot.name[i], MAX_BOTNAME_LENGTH );
			memcpy( &s_scriptdata.bot.skill[i + 1], &s_scriptdata.bot.skill[i], sizeof( botskill_t ) );
			s_scriptdata.bot.slotType[i + 1] = s_scriptdata.bot.slotType[i];
		}
	}

	memset( s_scriptdata.bot.name[index], 0, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.skill[index].value = 0;
	s_scriptdata.bot.skill[index].low = 0;
	s_scriptdata.bot.skill[index].high = 0;
	s_scriptdata.bot.slotType[index] = SLOTTYPE_EMPTY;

	return qtrue;
}

/*
=================
StartServer_SetNamedBot
=================
*/
void StartServer_SetNamedBot( int index, const char *name ) {
	if ( index < 0 || index >= PLAYER_SLOTS || !name ) {
		return;
	}

	if ( s_scriptdata.bot.name[index][0] == '\0' ) {
		s_scriptdata.bot.skill[index] = s_scriptdata.bot.globalSkill;
	}

	Q_strncpyz( s_scriptdata.bot.name[index], name, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.slotType[index] = SLOTTYPE_BOT;
}

/*
=================
StartServer_InsertNamedBot
=================
*/
void StartServer_InsertNamedBot( int index, const char *name ) {
	if ( index < 0 || index >= PLAYER_SLOTS || !name ) {
		return;
	}

	StartServer_InsertBotSlot( index );
	StartServer_SetNamedBot( index, name );
}

/*
=================
StartServer_SlotTeam
=================
*/
int StartServer_SlotTeam( int index ) {
	if ( index < 0 ) {
		return SLOTTEAM_INVALID;
	}

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		if ( index < PLAYER_SLOTS_PERCOL ) {
			return SLOTTEAM_ONE;
		}
		if ( index < PLAYER_SLOTS ) {
			return SLOTTEAM_TWO;
		}
	} else {
		if ( index < PLAYER_SLOTS ) {
			return SLOTTEAM_NORMAL;
		}
	}

	return SLOTTEAM_INVALID;
}

/*
=================
StartServer_MoveBotToOtherTeam
=================
*/
void StartServer_MoveBotToOtherTeam( int index ) {
	int start, end, i, target, openSlot;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return;
	}
	if ( s_scriptdata.bot.slotType[index] != SLOTTYPE_BOT )
		return;

	openSlot = -1;
	end = PLAYER_SLOTS_PERCOL;
	start = 0;
	if ( index < PLAYER_SLOTS_PERCOL ) {
		end = PLAYER_SLOTS;
		start = PLAYER_SLOTS_PERCOL;
	}

	target = -1;
	for ( i = start; i < end; i++ ) {
		if ( openSlot == -1 && s_scriptdata.bot.slotType[i] == SLOTTYPE_OPEN ) {
			openSlot = i;
		}
		if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_EMPTY ) {
			target = i;
			break;
		}
	}

	if ( target == -1 ) {
		if ( openSlot == -1 ) {
			return;
		}
		target = openSlot;
	}

	Q_strncpyz( s_scriptdata.bot.name[target], s_scriptdata.bot.name[index], MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.slotType[target] = s_scriptdata.bot.slotType[index];
	s_scriptdata.bot.skill[target].value = s_scriptdata.bot.skill[index].value;
	s_scriptdata.bot.skill[target].high = s_scriptdata.bot.skill[index].high;
	s_scriptdata.bot.skill[target].low = s_scriptdata.bot.skill[index].low;

	StartServer_DeleteBotSlot( index );
}

/*
=================
StartServer_SetBotDrawName
=================
*/
void StartServer_SetBotDrawName( int index, qboolean draw ) {
	s_scriptdata.bot.drawName[index] = draw;
}

/*
=================
StartServer_BotDoAction
=================
*/
void StartServer_BotDoAction( int action, int selected ) {
	int i, slot, type, count, openCount, pos;

	switch ( action ) {
	case 0:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_BOT || s_scriptdata.bot.slotType[i] == SLOTTYPE_OPEN ) {
				s_scriptdata.bot.slotType[i] = SLOTTYPE_EMPTY;
				StartServer_SetBotDrawName( i, qfalse );
				memset( s_scriptdata.bot.name[i], 0, MAX_BOTNAME_LENGTH );
			}
		}
		break;
	case 1:
		if ( selected >= 0 ) {
			s_scriptdata.bot.skill[selected].value = s_scriptdata.bot.globalSkill.value;
		}
		break;
	case 2:
		if ( selected >= 0 ) {
			s_scriptdata.bot.skill[selected].low = s_scriptdata.bot.globalSkill.low;
			s_scriptdata.bot.skill[selected].high = s_scriptdata.bot.globalSkill.high;
		}
		break;
	case 3:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.skill[i].value = s_scriptdata.bot.globalSkill.value;
		}
		break;
	case 4:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.skill[i].low = s_scriptdata.bot.globalSkill.low;
			s_scriptdata.bot.skill[i].high = s_scriptdata.bot.globalSkill.high;
		}
		break;
	case 5:
		pos = 0;
		do {
			openCount = 0;
			count = PLAYER_SLOTS;
			slot = pos;
			if ( s_scriptdata.gametype >= GT_TEAM && !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
				count = PLAYER_SLOTS_PERCOL;
			}
			while ( count > 0 ) {
				type = s_scriptdata.bot.slotType[slot];
				if ( type == SLOTTYPE_OPEN ) {
					openCount++;
				}
				if ( type == SLOTTYPE_BOT || type == SLOTTYPE_HUMAN ) {
					slot++;
				} else {
					StartServer_DeleteBotSlot( slot );
				}
				count--;
				pos++;
			}
			for ( i = 0; i < openCount; i++ ) {
				s_scriptdata.bot.slotType[slot] = SLOTTYPE_OPEN;
				slot++;
			}
		} while ( pos < PLAYER_SLOTS );
		break;
	}
}

/*
=================
StartServer_ValidateBotSlotCount
=================
*/
void StartServer_ValidateBotSlotCount( int bots, int open ) {
	if ( bots < 0 ) {
		bots = 0;
	}
	if ( open < 0 ) {
		open = 0;
	}
	if ( bots > MAX_CLIENTS - 1 ) {
		bots = MAX_CLIENTS - 1;
	}
	if ( open > MAX_CLIENTS - 1 ) {
		open = MAX_CLIENTS - 1;
	}
	if ( bots + open > MAX_CLIENTS - 1 ) {
		open = MAX_CLIENTS - bots - 1;
	}
	s_scriptdata.bot.numberBots = bots;
	s_scriptdata.bot.numberOpen = open;
}

/*
=================
StartServer_CheckBotSelectionType
=================
*/
static void StartServer_CheckBotSelectionType( void ) {
	if ( s_scriptdata.gametype >= GT_TEAM && StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) {
		s_scriptdata.bot.typeSelect = BOTTYPE_SELECT;
	}
}

/*
=================
StartServer_LoadBotNameList
=================
*/
void StartServer_LoadBotNameList( int typeSelect ) {
	const char *base;
	const char *suffix;
	int i;

	s_scriptdata.bot.typeSelect = typeSelect;
	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	memset( s_scriptdata.bot.name, 0, sizeof( s_scriptdata.bot.name ) );
	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		s_scriptdata.bot.slotType[i] = SLOTTYPE_EMPTY;
		StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], 0 );
	}

	StartServer_CheckBotSelectionType();

	if ( s_scriptdata.bot.typeSelect == BOTTYPE_ARENASCRIPT ) {
		return;
	}

	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		suffix = "botexclude";
	} else {
		suffix = "botname";
	}
	StartServer_LoadListFromCvar( va( (char *)base, suffix ), StartServer_GetBotName, PLAYER_SLOTS, MAX_BOTNAME_LENGTH, ';' );

	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			if ( s_scriptdata.bot.name[i][0] ) {
				s_scriptdata.bot.slotType[i] = SLOTTYPE_BOT;
			} else {
				s_scriptdata.bot.slotType[i] = SLOTTYPE_EMPTY;
			}
			StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], 0 );
		}
	} else {
		StartServer_LoadListFromCvar( va( (char *)base, "slottype" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.slotType[i] = (int)Com_Clamp( 0, 4, (float)atoi( ss_botTmpBuf[i] ) );
		}

		StartServer_LoadListFromCvar( va( (char *)base, "botskill" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], atoi( ss_botTmpBuf[i] ) );
		}

		if ( s_scriptdata.bot.joinAs == 0 ) {
			s_scriptdata.bot.slotType[0] = SLOTTYPE_HUMAN;
		}
	}

	for ( i = 1; i < PLAYER_SLOTS; i++ ) {
		if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_HUMAN ) {
			s_scriptdata.bot.slotType[i] = SLOTTYPE_OPEN;
		}
	}
}

/*
=================
StartServer_SaveBotNameList
=================
*/
void StartServer_SaveBotNameList( void ) {
	const char *base;
	const char *suffix;
	qboolean exclude;
	botskill_t *sk;
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		exclude = qtrue;
		suffix = "botexclude";
	} else {
		exclude = qfalse;
		suffix = "botname";
	}

	StartServer_SaveListToCvar( va( (char *)base, suffix ), StartServer_GetBotName, PLAYER_SLOTS, MAX_BOTNAME_LENGTH, ';' );

	if ( !exclude ) {
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			Q_strncpyz( ss_botTmpBuf[i], va( "%i", s_scriptdata.bot.slotType[i] ), 4 );
		}
		StartServer_SaveListToCvar( va( (char *)base, "slottype" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );

		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			sk = &s_scriptdata.bot.skill[i];
			Q_strncpyz( ss_botTmpBuf[i], va( "%i%i%i", sk->value, sk->low, sk->high ), 4 );
		}
		StartServer_SaveListToCvar( va( (char *)base, "botskill" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
	}
}

/*
=================
StartServer_LoadBotData
=================
*/
static void StartServer_LoadBotData( void ) {
	const char *base;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	s_scriptdata.bot.joinAs = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "PlayerJoinAs" ) ) );
	StartServer_SetBotSkillRangeType( (int)Com_Clamp( 0, 4, trap_Cvar_VariableValue( va( (char *)base, "BotSkillType" ) ) ) );

	s_scriptdata.bot.numberBots = (int)Com_Clamp( 0, 99, trap_Cvar_VariableValue( va( (char *)base, "BotCount" ) ) );
	s_scriptdata.bot.changeBots = (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotChange" ) ) );
	s_scriptdata.bot.numberOpen = (int)Com_Clamp( 0, 99, trap_Cvar_VariableValue( va( (char *)base, "OpenSlotCount" ) ) );

	StartServer_DecodeBotSkill( &s_scriptdata.bot.globalSkill, (int)trap_Cvar_VariableValue( va( (char *)base, "BotSkillValue" ) ) );

	s_scriptdata.bot.skillBias = (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotSkillBias" ) ) );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		s_scriptdata.bot.teamSwapped = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "TeamSwapped" ) ) );
	}

	StartServer_LoadBotNameList( (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotSelection" ) ) ) );
}

/*
=================
StartServer_SaveBotData
=================
*/
static void StartServer_SaveBotData( void ) {
	const char *base;
	botskill_t *sk;
	int val;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	trap_Cvar_SetValue( va( (char *)base, "BotSelection" ), s_scriptdata.bot.typeSelect );
	trap_Cvar_SetValue( va( (char *)base, "BotCount" ), s_scriptdata.bot.numberBots );
	trap_Cvar_SetValue( va( (char *)base, "BotChange" ), s_scriptdata.bot.changeBots );
	trap_Cvar_SetValue( va( (char *)base, "OpenSlotCount" ), s_scriptdata.bot.numberOpen );
	trap_Cvar_SetValue( va( (char *)base, "BotSkillType" ), s_scriptdata.bot.skillType );

	sk = &s_scriptdata.bot.globalSkill;
	val = 100 * sk->value + 10 * sk->low + sk->high;
	trap_Cvar_SetValue( va( (char *)base, "BotSkillValue" ), val );
	trap_Cvar_SetValue( va( (char *)base, "BotSkillBias" ), s_scriptdata.bot.skillBias );
	trap_Cvar_SetValue( va( (char *)base, "PlayerJoinAs" ), s_scriptdata.bot.joinAs );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		trap_Cvar_SetValue( va( (char *)base, "TeamSwapped" ), s_scriptdata.bot.teamSwapped );
	}

	StartServer_SaveBotNameList();
}

/*
=================
StartServer_LoadItemDataInternal
=================
*/
static void StartServer_LoadItemDataInternal( void ) {
	const char *base;
	char buf[256];
	char *p;
	char *tok;
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( va( (char *)base, "itemGroups" ), buf, sizeof( buf ) );
	p = buf;
	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		if ( *p ) {
			s_scriptdata.item.groupstate[i] = (int)Com_Clamp( 0, 2, (float)( *p - '0' ) );
			p++;
		} else {
			s_scriptdata.item.groupstate[i] = ALLGROUPS_ENABLED;
		}
	}

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		s_scriptdata.item.enabled[i] = qtrue;
	}

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( va( (char *)base, "itemsHidden" ), buf, sizeof( buf ) );
	p = buf;
	while ( *p ) {
		tok = strchr( p, '\\' );
		if ( !tok ) {
			break;
		}
		*tok = '\0';
		for ( i = 0; i < ITEM_COUNT; i++ ) {
			if ( !Q_stricmp( p, serveritemlist[i].shortitem ) ) {
				s_scriptdata.item.enabled[i] = qfalse;
				break;
			}
		}
		p = tok + 1;
	}
}

/*
=================
StartServer_LoadItemData
=================
*/
static void StartServer_LoadItemData( void ) {
	StartServer_LoadItemDataInternal();
}

/*
=================
StartServer_SaveItemData
=================
*/
static void StartServer_SaveItemData( void ) {
	const char *base;
	char buf[256];
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		buf[i] = (char)( '0' + s_scriptdata.item.groupstate[i] );
	}
	buf[ITEMGROUP_COUNT] = '\0';
	trap_Cvar_Set( va( (char *)base, "itemGroups" ), buf );

	buf[0] = '\0';
	for ( i = 0; i < ITEM_COUNT; i++ ) {
		if ( !s_scriptdata.item.enabled[i] ) {
			strcat( buf, va( "%s\\", serveritemlist[i].shortitem ) );
		}
	}
	trap_Cvar_Set( va( (char *)base, "itemsHidden" ), buf );
}

/*
=================
StartServer_LoadServerData
=================
*/
static void StartServer_LoadServerData( void ) {
	const char *base;
	const char *ffCvar;
	int gt;

	s_scriptdata.server.pure = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_pure" ) );
	s_scriptdata.server.pmove_fixed = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_pmove_fixed" ) );
	s_scriptdata.server.pmove_msec = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_pmove_msec" ) );
	s_scriptdata.server.smoothclients = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_smoothclients" ) );
	s_scriptdata.server.syncClients = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_syncclients" ) );
	s_scriptdata.server.minPing = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_minping" ) );
	s_scriptdata.server.maxPing = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_maxping" ) );
	s_scriptdata.server.allowMinPing = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowMinPing" ) );
	s_scriptdata.server.allowMaxPing = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowMaxPing" ) );
	s_scriptdata.server.allowmaxrate = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowmaxrate" ) );
	s_scriptdata.server.maxrate = (int)Com_Clamp( 0, 99999, trap_Cvar_VariableValue( "uie_maxrate" ) );
	s_scriptdata.server.allowdownload = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowdownload" ) );
	s_scriptdata.server.allowvote = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowvote" ) );
	s_scriptdata.server.allowpass = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowpass" ) );
	trap_Cvar_VariableStringBuffer( "uie_password", s_scriptdata.server.password, sizeof( s_scriptdata.server.password ) );
	s_scriptdata.server.preventConfigBug = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_preventConfigBug" ) );

	if ( s_scriptdata.multiplayer ) {
		s_scriptdata.server.dedicatedServer = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( "uie_dedicated" ) );
		s_scriptdata.server.inactivityTime = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_inactivity" ) );
	} else {
		s_scriptdata.server.dedicatedServer = 0;
		s_scriptdata.server.inactivityTime = 0;
	}

	gt = s_scriptdata.gametype;
	base = gametype_cvar_base[ gametype_remap2[gt] ];

	Q_strncpyz( s_scriptdata.server.hostname, UI_Cvar_VariableString( va( (char *)base, "hostname" ) ), sizeof( s_scriptdata.server.hostname ) );
	s_scriptdata.server.forceRespawn = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( va( (char *)base, "ForceRespawn" ) ) );
	s_scriptdata.server.allowWarmup = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "doWarmUp" ) ) );
	s_scriptdata.server.warmupTime = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( va( (char *)base, "WarmUp" ) ) );

	if ( gt >= GT_TEAM ) {
		ffCvar = NULL;
		if ( gt == GT_TEAM ) {
			ffCvar = "ui_team_friendly";
		} else if ( gt == GT_CTF ) {
			ffCvar = "ui_ctf_friendly";
		}
		if ( ffCvar )
			s_scriptdata.server.friendlyFire = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( ffCvar ) );
		s_scriptdata.server.autoJoin = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "AutoJoin" ) ) );
		s_scriptdata.server.teamBalance = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "TeamBalance" ) ) );
	} else {
		s_scriptdata.server.autoJoin = 0;
		s_scriptdata.server.teamBalance = 0;
		s_scriptdata.server.friendlyFire = 0;
	}
}

/*
=================
StartServer_SaveServerData
=================
*/
static void StartServer_SaveServerData( void ) {
	const char *base;
	int gt, ff;

	trap_Cvar_SetValue( "uie_pure", s_scriptdata.server.pure );
	trap_Cvar_SetValue( "uie_pmove_fixed", s_scriptdata.server.pmove_fixed );
	trap_Cvar_SetValue( "uie_pmove_msec", s_scriptdata.server.pmove_msec );
	trap_Cvar_SetValue( "uie_smoothclients", s_scriptdata.server.smoothclients );
	trap_Cvar_SetValue( "uie_syncclients", s_scriptdata.server.syncClients );
	trap_Cvar_SetValue( "uie_minping", s_scriptdata.server.minPing );
	trap_Cvar_SetValue( "uie_maxping", s_scriptdata.server.maxPing );
	trap_Cvar_SetValue( "uie_allowMinPing", s_scriptdata.server.allowMinPing );
	trap_Cvar_SetValue( "uie_allowMaxPing", s_scriptdata.server.allowMaxPing );
	trap_Cvar_SetValue( "uie_maxrate", s_scriptdata.server.maxrate );
	trap_Cvar_SetValue( "uie_allowmaxrate", s_scriptdata.server.allowmaxrate );
	trap_Cvar_SetValue( "uie_allowdownload", s_scriptdata.server.allowdownload );
	trap_Cvar_SetValue( "uie_allowvote", s_scriptdata.server.allowvote );
	trap_Cvar_SetValue( "uie_allowpass", s_scriptdata.server.allowpass );
	trap_Cvar_Set( "uie_password", s_scriptdata.server.password );
	trap_Cvar_SetValue( "uie_preventConfigBug", s_scriptdata.server.preventConfigBug );

	if ( s_scriptdata.multiplayer ) {
		trap_Cvar_SetValue( "uie_dedicated", s_scriptdata.server.dedicatedServer );
		trap_Cvar_SetValue( "uie_inactivity", s_scriptdata.server.inactivityTime );
	}

	gt = s_scriptdata.gametype;
	base = gametype_cvar_base[ gametype_remap2[gt] ];

	trap_Cvar_Set( va( (char *)base, "hostname" ), s_scriptdata.server.hostname );
	trap_Cvar_SetValue( va( (char *)base, "ForceRespawn" ), s_scriptdata.server.forceRespawn );
	trap_Cvar_SetValue( va( (char *)base, "doWarmup" ), s_scriptdata.server.allowWarmup );
	trap_Cvar_SetValue( va( (char *)base, "WarmUp" ), s_scriptdata.server.warmupTime );

	if ( gt >= GT_TEAM ) {
		ff = s_scriptdata.server.friendlyFire;
		if ( gt == GT_TEAM ) {
			trap_Cvar_SetValue( "ui_team_friendly", ff );
		} else if ( gt == GT_CTF ) {
			trap_Cvar_SetValue( "ui_ctf_friendly", ff );
		}
		trap_Cvar_SetValue( va( (char *)base, "AutoJoin" ), s_scriptdata.server.autoJoin );
		trap_Cvar_SetValue( va( (char *)base, "TeamBalance" ), s_scriptdata.server.teamBalance );
	}
}

/*
=================
StartServer_LoadScriptDataFromType
=================
*/
void StartServer_LoadScriptDataFromType( int gametype ) {
	s_scriptdata.gametype = gametype;
	StartServer_LoadMapData();
	StartServer_LoadBotData();
	StartServer_LoadItemData();
	StartServer_LoadServerData();
}

/*
=================
StartServer_InitScriptData
=================
*/
void StartServer_InitScriptData( qboolean multiplayer ) {
	memset( &s_scriptdata, 0, sizeof( scriptdata_t ) );
	s_scriptdata.multiplayer = multiplayer;
	StartServer_LoadScriptDataFromType( (int)Com_Clamp( 0, 11, trap_Cvar_VariableValue( "uie_gametype" ) ) );
	StartServer_CountMapsByType();
}

/*
=================
StartServer_SaveScriptData
=================
*/
void StartServer_SaveScriptData( void ) {
	trap_Cvar_SetValue( "uie_gametype", s_scriptdata.gametype );
	StartServer_SaveMapData();
	StartServer_SaveBotData();
	StartServer_SaveItemData();
	StartServer_SaveServerData();
}
