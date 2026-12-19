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
// ui_startserver_script.c -- UI Enhanced v1.0 Start Server script generation & loading
//
#include "ui_startserver_q3.h"

#define SCRIPT_BUFFER_SIZE		16384
#define MAX_SCRIPT_BOTS			1024
#define MAX_SCRIPT_MAPS			512

typedef struct {
	char		buffer[SCRIPT_BUFFER_SIZE];
	int			numBots;
	int			botlist[MAX_SCRIPT_BOTS];
	int			botlist_first[MAX_SCRIPT_BOTS];
	int			firstMapBotCount;
	int			numRandomMapsAvail;
	int			numMaps;
	qboolean	isRandomMaps;
	qboolean	isShuffled;
	int			totalMapEntries;
	int			mapOrder[MAX_SCRIPT_MAPS];
	int			randomMapArena[MAX_SCRIPT_MAPS];
	int			firstArenaBotCount;
	int			maxArenaBotCount;
	qboolean	wroteMapParams;
	qboolean	wroteBotParams;
} script_t;

typedef struct {
	int			gametype;
	const char	*cvar;
} gametype_cvar_t;

static script_t s_script;
static char ss_com_token[MAX_TOKEN_CHARS];
static int ss_com_lines;
static char ss_mapname_buf[MAX_MAPNAME_LENGTH];

static const char *ss_param_cvars[] = {
	"uie_gametype",
	"uie_pure",
	"uie_inactivity",
	"uie_allowmaxrate",
	"uie_maxrate",
	"uie_allowpass",
	"uie_password",
	"uie_allowvote",
	"uie_allowdownload",
	"uie_smoothclients",
	"uie_pmove_fixed",
	"uie_pmove_msec",
	"uie_syncclients",
	"uie_minPing",
	"uie_maxPing",
	"uie_allowMinPing",
	"uie_allowMaxPing",

	"*fragtype",
	"*timetype",
	"*customfraglimits",
	"*customcapturelimits",
	"*customtimelimits",
	"*maplist",
	"*maplistexclude",
	"*MapRepeat",
	"*MapSource",
	"*RandomMapCount",
	"*RandomMapType",
	"*slottype",
	"*botname",
	"*botexclude",
	"*botskill",
	"*BotSelection",
	"*BotCount",
	"*BotChange",
	"*OpenSlotCount",
	"*BotSkillType",
	"*BotSkillValue",
	"*BotSkillBias",
	"*PlayerJoinAs",
	"*hostname",
	"*ForceRespawn",
	"*itemGroups",
	"*itemsHidden",
	"*Warmup",
	"*doWarmup",
	"*AutoJoin",
	"*TeamBalance",
	"*TeamSwapped",
	"*AutoJoin",
	"*TeamBalance",
	"*TeamSwapped",
	NULL
};

static const gametype_cvar_t ss_gametype_cvars[] = {
	{ GT_FFA,			"ui_ffa_fraglimit" },
	{ GT_FFA,			"ui_ffa_timelimit" },
	{ GT_TOURNAMENT,	"ui_tourney_fraglimit" },
	{ GT_TOURNAMENT,	"ui_tourney_timelimit" },
	{ GT_TEAM,			"ui_team_fraglimit" },
	{ GT_TEAM,			"ui_team_timelimit" },
	{ GT_TEAM,			"ui_team_friendly" },
	{ GT_CTF,			"ui_ctf_capturelimit" },
	{ GT_CTF,			"ui_ffa_timelimit" },
	{ GT_CTF,			"ui_ctf_friendly" },
	{ 5,				"ui_ctfs_pointlimit" },
	{ 5,				"ui_ffa_timelimit" },
	{ 5,				"ui_ctfs_friendly" }
};

static char ss_script_error[64] = "";

static int ss_botChangeCount[6] = { 0, 1, 2, 3, 4, 0 };
static int ss_primes[4] = { 7, 11, 17, 23 };
static int ss_num_primes = sizeof( ss_primes ) / sizeof( ss_primes[0] );
static const char *ss_teamname[2] = { "blue", "red" };

/*
=================
StartServer_IsCaptureGametype
=================
*/
static qboolean StartServer_IsCaptureGametype( int gt ) {
	if ( gt == GT_CTF ) {
		return qtrue;
	}
	if ( gt == GT_CTF || gt == GT_CCTF ) {
		return qtrue;
	}
	return qfalse;
}

/*
=================
UIE_Random
=================
*/
int UIE_Random( int max ) {
	int r;

	max++;
	do {
		r = (int)( (float)max * random() );
	} while ( r == max );

	return r;
}

/*
=================
StartServer_WriteScript
=================
*/
static void StartServer_WriteScript( const char *s ) {
	Q_strcat( s_script.buffer, SCRIPT_BUFFER_SIZE - 1, s );
}

/*
=================
StartServer_GetLastScriptError
=================
*/
const char *StartServer_GetLastScriptError( void ) {
	return ss_script_error;
}

/*
=================
StartServer_SetScriptError
=================
*/
static void StartServer_SetScriptError( const char *msg ) {
	if ( !msg ) {
		return;
	}
	trap_Print( va( S_COLOR_RED "StartServer: %s", msg ) );
	Q_strncpyz( ss_script_error, msg, sizeof( ss_script_error ) );
}

/*
=================
StartServer_InitScriptBuffer
=================
*/
static qboolean StartServer_InitScriptBuffer( void ) {
	int numMaps, src;

	memset( &s_script, 0, sizeof( script_t ) );

	numMaps = s_scriptdata.map.num_maps;
	src = s_scriptdata.map.listSource;
	if ( StartServer_IsRandomMapList( src ) ) {
		numMaps = s_scriptdata.map.SourceCount;
	}
	s_script.numMaps = numMaps;

	s_script.numBots = UI_GetNumBots();
	if ( s_script.numBots >= MAX_SCRIPT_BOTS ) {
		s_script.numBots = MAX_SCRIPT_BOTS - 1;
	}

	s_script.isRandomMaps = qfalse;
	s_script.isShuffled = qfalse;
	s_script.totalMapEntries = 0;
	s_script.firstArenaBotCount = 0;
	s_script.maxArenaBotCount = 0;
	s_script.wroteMapParams = qfalse;
	s_script.wroteBotParams = qfalse;

	return qtrue;
}

/*
=================
StartServer_WriteServerParams
=================
*/
static qboolean StartServer_WriteServerParams( void ) {
	int i, val, bots;
	qboolean pingOk;
	const char *pass;
	int open;

	StartServer_WriteScript( "\n// WriteServerParams()\n\n" );

	if ( !s_script.wroteBotParams ) {
		trap_Print( S_COLOR_RED "WriteServerParams called before WriteBotParams\n" );
		return qfalse;
	}

	if ( s_scriptdata.gametype == 5 || s_scriptdata.gametype == 6 )
		StartServer_WriteScript( va( "g_gametype %i\n", s_scriptdata.gametype + 4 ) );
	else
		StartServer_WriteScript( va( "g_gametype %i\n", s_scriptdata.gametype ) );

	if ( s_scriptdata.server.hostname[0] )
		StartServer_WriteScript( va( "sv_hostname \"%s\"\n", s_scriptdata.server.hostname ) );

	StartServer_WriteScript( va( "sv_pure %i\n", s_scriptdata.server.pure ) );

	if ( s_scriptdata.multiplayer ) {
		StartServer_WriteScript( va( "dedicated %i\n", s_scriptdata.server.dedicatedServer ) );
		StartServer_WriteScript( va( "g_inactivity %i\n", s_scriptdata.server.inactivityTime ) );
	}

	StartServer_WriteScript( va( "set g_forcerespawn %i\n", s_scriptdata.server.forceRespawn ) );

	if ( s_scriptdata.server.allowWarmup ) {
		val = s_scriptdata.server.warmupTime;
		if ( val == 0 ) {
			StartServer_WriteScript( va( "g_doWarmup 0\n" ) );
		} else {
			StartServer_WriteScript( va( "g_doWarmup 1\n" ) );
			StartServer_WriteScript( va( "g_warmup %i\n", val ) );
		}
	} else {
		StartServer_WriteScript( va( "g_doWarmup 0\n" ) );
	}

	if ( s_scriptdata.server.allowmaxrate )
		val = s_scriptdata.server.maxrate;
	else
		val = 0;
	StartServer_WriteScript( va( "sv_maxrate %i\n", val ) );

	pass = "";
	if ( s_scriptdata.server.allowpass ) {
		pass = s_scriptdata.server.password;
	}
	if ( !pass[0] ) {
		StartServer_WriteScript( "g_needpass 0\n" );
	} else {
		StartServer_WriteScript( va( "g_needpass %i\n", s_scriptdata.server.allowpass ) );
		StartServer_WriteScript( va( "g_Password \"%s\"\n", pass ) );
	}

	StartServer_WriteScript( va( "sv_allowDownload %i\n", s_scriptdata.server.allowdownload ) );
	StartServer_WriteScript( va( "g_allowVote %i\n", s_scriptdata.server.allowvote ) );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		StartServer_WriteScript( va( "g_friendlyFire %i\n", s_scriptdata.server.friendlyFire ) );
		StartServer_WriteScript( va( "g_teamAutoJoin %i\n", s_scriptdata.server.autoJoin ) );
		StartServer_WriteScript( va( "g_teamForceBalance %i\n", s_scriptdata.server.teamBalance ) );
	}

	bots = 0;
	if ( s_scriptdata.bot.typeSelect == BOTTYPE_SELECT ) {
		val = 0;
		open = 0;
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_BOT ) {
				val++;
				if ( s_scriptdata.bot.name[i][0] ) {
					bots++;
				}
			} else if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_OPEN ) {
				val++;
			}
		}
	} else if ( StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) {
		open = s_scriptdata.bot.numberOpen;
		bots = s_script.firstArenaBotCount;
		val = s_script.maxArenaBotCount + open;
	} else {
		open = s_scriptdata.bot.numberOpen;
		bots = s_scriptdata.bot.numberBots;
		val = bots + open;
	}

	if ( s_scriptdata.bot.joinAs == 1 || open == 0 ) {
		val++;
	}

	if ( val > MAX_CLIENTS ) {
		val = MAX_CLIENTS;
	}

	s_script.firstMapBotCount = bots;
	StartServer_WriteScript( va( "sv_maxclients %i\n", val ) );

	val = s_scriptdata.server.pmove_fixed;
	StartServer_WriteScript( va( "pmove_fixed %i\n", val ) );
	if ( val ) {
		StartServer_WriteScript( va( "pmove_msec %i\n", s_scriptdata.server.pmove_msec ) );
	}

	StartServer_WriteScript( va( "g_smoothClients %i\n", s_scriptdata.server.smoothclients ) );
	StartServer_WriteScript( va( "g_synchronousClients %i\n", s_scriptdata.server.syncClients ) );

	pingOk = qtrue;
	if ( s_scriptdata.server.allowMinPing && s_scriptdata.server.allowMaxPing && s_scriptdata.server.minPing > s_scriptdata.server.maxPing ) {
		pingOk = qfalse;
	}
	if ( s_scriptdata.server.allowMinPing && pingOk )
		StartServer_WriteScript( va( "sv_minPing %i\n", s_scriptdata.server.minPing ) );
	if ( s_scriptdata.server.allowMaxPing && pingOk )
		StartServer_WriteScript( va( "sv_maxPing %i\n", s_scriptdata.server.maxPing ) );

	StartServer_WriteScript( "\nwait 5\n" );
	return qtrue;
}

/*
=================
StartServer_CalculateBotSkill
=================
*/
static int StartServer_CalculateBotSkill( botskill_t *s ) {
	int i;
	float cumul[5];
	int low, high;
	float r, w, step;

	if ( !s->range ) {
		return s->value + 1;
	}

	low = s->low;
	high = s->high;
	if ( low == high ) {
		return low + 1;
	}

	switch ( s_scriptdata.bot.skillBias ) {
	case 1:
		w = (float)( high - low ) + 1.0f;
		step = -1.0f;
		break;
	case 2:
		w = 0.5f * (float)( high - low ) + 0.5f;
		step = -0.5f;
		break;
	case 3:
		w = 1.0f;
		step = 0.5f;
		break;
	case 4:
		w = 1.0f;
		step = 1.0f;
		break;
	case 0:
	default:
		w = 1.0f;
		step = 0.0f;
		break;
	}

	for ( i = 0; i < 5; i++ ) {
		if ( i < low || i > high ) {
			cumul[i] = 0.0f;
		} else {
			cumul[i] = w;
			w += step;
		}
		if ( i > 0 ) {
			cumul[i] += cumul[i - 1];
		}
	}

	r = cumul[4] * ( ( rand() & 0x7fff ) / 32767.0f );
	for ( i = 0; i < 5; i++ ) {
		if ( r < cumul[i] ) {
			return i + 1;
		}
	}

	return 5;
}

/*
=================
StartServer_FirstTeam
=================
*/
static int StartServer_FirstTeam( void ) {
	if ( s_scriptdata.bot.teamSwapped ) {
		return 1;
	}
	return 0;
}

/*
=================
StartServer_WriteSelectedBots
=================
*/
static void StartServer_WriteSelectedBots( void ) {
	int i, j, k, skill;
	botskill_t *sk;
	qboolean usePerBot;
	int team;

	sk = &s_scriptdata.bot.globalSkill;
	usePerBot = qfalse;
	if ( s_scriptdata.bot.skillType >= BOTSKILL_CUSTOMSINGLE ) {
		usePerBot = qtrue;
	}

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		team = StartServer_FirstTeam();
		i = 0;
		j = PLAYER_SLOTS_PERCOL;
		do {
			for ( ; i < PLAYER_SLOTS_PERCOL; i++ ) {
				if ( s_scriptdata.bot.slotType[i] != SLOTTYPE_BOT ) {
					continue;
				}
				if ( !s_scriptdata.bot.name[i][0] ) {
					continue;
				}
				break;
			}
			for ( ; j < PLAYER_SLOTS; j++ ) {
				if ( s_scriptdata.bot.slotType[j] != SLOTTYPE_BOT ) {
					continue;
				}
				if ( !s_scriptdata.bot.name[j][0] ) {
					continue;
				}
				break;
			}
			if ( i < PLAYER_SLOTS_PERCOL ) {
				if ( usePerBot ) {
					sk = &s_scriptdata.bot.skill[i];
				}
				skill = StartServer_CalculateBotSkill( sk );
				StartServer_WriteScript( va( "addbot %s %i %s; ", s_scriptdata.bot.name[i], skill, ss_teamname[team] ) );
				i++;
			}
			if ( j < PLAYER_SLOTS ) {
				if ( usePerBot ) {
					sk = &s_scriptdata.bot.skill[j];
				}
				skill = StartServer_CalculateBotSkill( sk );
				StartServer_WriteScript( va( "addbot %s %i %s; ", s_scriptdata.bot.name[j], skill, ss_teamname[1 - team] ) );
				j++;
			}
		} while ( i < PLAYER_SLOTS_PERCOL && j < PLAYER_SLOTS );
	} else {
		for ( k = 0; k < PLAYER_SLOTS; k++ ) {
			if ( s_scriptdata.bot.slotType[k] != SLOTTYPE_BOT ) {
				continue;
			}
			if ( !s_scriptdata.bot.name[k][0] ) {
				continue;
			}
			if ( usePerBot ) {
				sk = &s_scriptdata.bot.skill[k];
			}
			skill = StartServer_CalculateBotSkill( sk );
			StartServer_WriteScript( va( "addbot %s %i; ", s_scriptdata.bot.name[k], skill ) );
		}
	}
}

/*
=================
StartServer_BotExcludedOrUsed
=================
*/
static qboolean StartServer_BotExcludedOrUsed( int botIdx, int *list, int count ) {
	int i;
	const char *info;
	char name[MAX_BOTNAME_LENGTH];

	for ( i = 0; i < count; i++ ) {
		if ( botIdx == list[i] ) {
			return qtrue;
		}
	}

	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		info = UI_GetBotInfoByNumber( botIdx );
		Q_strncpyz( name, Info_ValueForKey( info, "name" ), sizeof( name ) );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			if ( !Q_stricmp( s_scriptdata.bot.name[i], name ) ) {
				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
=================
StartServer_PickRandomBots
=================
*/
static void StartServer_PickRandomBots( int *out, int totalBots, int count ) {
	qboolean reject;
	int tries, pick, i;

	for ( i = 0; i < count; i++ ) {
		tries = 0;
		do {
			reject = qfalse;
			pick = UIE_Random( totalBots - 1 );
			if ( StartServer_BotExcludedOrUsed( pick, out, i ) ) {
				reject = qtrue;
			}
			tries++;
		} while ( reject && tries < 32 );
		out[i] = pick;
	}
}

/*
=================
StartServer_WriteBotList
=================
*/
static void StartServer_WriteBotList( int *indices, int count, qboolean kick ) {
	int i;
	char buf[MAX_BOTNAME_LENGTH];
	const char *info;
	char *funname;
	int skill, team;
	botskill_t *sk;
	int firstTeam;

	sk = &s_scriptdata.bot.globalSkill;
	firstTeam = StartServer_FirstTeam();

	for ( i = 0; i < count; i++ ) {
		info = UI_GetBotInfoByNumber( indices[i] );
		Q_strncpyz( buf, Info_ValueForKey( info, "name" ), MAX_BOTNAME_LENGTH );

		if ( kick ) {
			funname = Info_ValueForKey( info, "funname" );
			if ( funname[0] ) {
				Q_strncpyz( buf, funname, MAX_BOTNAME_LENGTH );
				Q_CleanStr( buf );
				Q_strncpyz( buf, va( "\"%s\"", buf ), MAX_BOTNAME_LENGTH );
			}
			StartServer_WriteScript( va( "kick %s; ", buf ) );
		} else {
			skill = StartServer_CalculateBotSkill( sk );
			if ( s_scriptdata.gametype >= GT_TEAM ) {
				team = ( firstTeam + i + 1 ) % 2;
				if ( i == count - 1 && team == firstTeam ) {
					team = 1 - team;
				}
				StartServer_WriteScript( va( "addbot %s %i %s; ", buf, skill, ss_teamname[team] ) );
			} else {
				StartServer_WriteScript( va( "addbot %s %i; ", buf, skill ) );
			}
		}
	}
}

/*
=================
StartServer_WriteRandomBots
=================
*/
static void StartServer_WriteRandomBots( void ) {
	int idx, next, k, total, changeEvery, i, count;
	int *prevList;
	int *curList;
	int p;

	changeEvery = ss_botChangeCount[s_scriptdata.bot.changeBots];
	count = s_scriptdata.bot.numberBots;
	if ( count > s_script.numBots ) {
		count = s_script.numBots;
	}

	if ( changeEvery == 0 || count == 0 ) {
		StartServer_WriteScript( "set uie_kb0 \"set uie_kb vstr uie_kb0\"\n" );
		StartServer_WriteScript( "set uie_ab0 \"" );
		if ( count > 0 ) {
			StartServer_PickRandomBots( s_script.botlist, s_script.numBots, count );
			StartServer_WriteBotList( s_script.botlist, count, qfalse );
		}
		StartServer_WriteScript( "set uie_ab vstr uie_ab1\"\n" );
		StartServer_WriteScript( "set uie_ab1 \"\"\n" );
		return;
	}

	StartServer_PickRandomBots( s_script.botlist_first, s_script.numBots, count );

	p = ss_primes[ss_num_primes - 1];
	for ( i = 0; i < ss_num_primes; i++ ) {
		if ( ss_primes[i] > s_script.numMaps ) {
			p = ss_primes[i];
			break;
		}
	}

	idx = 0;
	total = changeEvery * p;
	prevList = s_script.botlist_first;
	curList = s_script.botlist;

	for ( i = p - 1; i >= 0; i-- ) {
		next = ( idx + 1 ) % total;
		StartServer_WriteScript( va( "set uie_kb%i \"", idx ) );
		if ( count > 0 ) {
			StartServer_WriteBotList( prevList, count, qtrue );
		}
		StartServer_WriteScript( va( "set uie_kb vstr uie_kb%i\"\n", next ) );

		StartServer_WriteScript( va( "set uie_ab%i \"", idx ) );
		if ( count > 0 ) {
			if ( i == 0 ) {
				curList = s_script.botlist_first;
			} else {
				StartServer_PickRandomBots( curList, s_script.numBots, count );
			}
			StartServer_WriteBotList( curList, count, qfalse );
			prevList = s_script.botlist;
		}
		StartServer_WriteScript( va( "set uie_ab vstr uie_ab%i\"\n\n", next ) );

		for ( k = 1; k < changeEvery; k++ ) {
			idx++;
			next = ( idx + 1 ) % total;
			StartServer_WriteScript( va( "set uie_kb%i \"set uie_kb vstr uie_kb%i\"\n", idx, next ) );
			StartServer_WriteScript( va( "set uie_ab%i \"set uie_ab vstr uie_ab%i\"\n\n", idx, next ) );
		}
		idx++;
	}
}

/*
=================
StartServer_GetArenaBots
=================
*/
static int StartServer_GetArenaBots( int *out, int maxBots, const char *mapname ) {
	const char *info;
	char buf[MAX_STRING_CHARS];
	char *p;
	char *tok;
	int count, botNum;

	info = UI_GetArenaInfoByMap( mapname );
	count = 0;

	if ( info ) {
		Q_strncpyz( buf, Info_ValueForKey( info, "bots" ), sizeof( buf ) );
		if ( buf[0] ) {
			p = buf;
			while ( count < maxBots ) {
				tok = COM_Parse( &p );
				if ( !tok || !tok[0] ) {
					break;
				}
				botNum = UI_GetBotNumByName( tok );
				if ( botNum < 0 ) {
					continue;
				}
				out[count] = botNum;
				count++;
			}
			if ( s_scriptdata.bot.typeSelect == BOTTYPE_ARENASCRIPT ) {
				return count;
			}
		}
	}

	if ( count == 0 ) {
		count = s_scriptdata.bot.numberBots;
	}
	if ( count > maxBots ) {
		count = maxBots;
	}
	if ( count != 0 ) {
		StartServer_PickRandomBots( out, UI_GetNumBots(), count );
	}
	return count;
}

/*
=================
StartServer_GetMapNameAt
=================
*/
static const char *StartServer_GetMapNameAt( int idx ) {
	const char *name;
	const char *info;

	if ( idx < 0 ) {
		return NULL;
	}

	if ( s_script.isShuffled ) {
		idx %= s_script.totalMapEntries;
		if ( s_script.isRandomMaps ) {
			int arenaNum = s_script.randomMapArena[s_script.mapOrder[idx]];
			info = UI_GetArenaInfoByNumber( arenaNum );
			name = Info_ValueForKey( info, "map" );
		} else {
			name = s_scriptdata.map.data[s_script.mapOrder[idx]].shortName;
		}
	} else {
		name = s_scriptdata.map.data[idx].shortName;
	}

	if ( name && name[0] ) {
		Q_strncpyz( ss_mapname_buf, name, sizeof( ss_mapname_buf ) );
	} else {
		ss_mapname_buf[0] = '\0';
	}

	return ss_mapname_buf;
}

/*
=================
StartServer_WriteArenaScriptBots
=================
*/
static void StartServer_WriteArenaScriptBots( void ) {
	int i, count, next, total;
	int *curList;
	int *prevList;
	int numMaps;
	const char *mapname;
	int firstCount;

	numMaps = s_script.numMaps;
	total = numMaps;
	if ( s_script.isShuffled ) {
		total = s_script.totalMapEntries;
	}

	mapname = StartServer_GetMapNameAt( total - 1 );
	firstCount = StartServer_GetArenaBots( s_script.botlist_first, s_script.numBots, mapname );
	s_script.maxArenaBotCount = firstCount;
	prevList = s_script.botlist_first;
	curList = s_script.botlist;
	count = firstCount;

	for ( i = 0; i < total; i++ ) {
		next = ( i + 1 ) % numMaps;

		StartServer_WriteScript( va( "set uie_kb%i \"", i ) );
		if ( count > 0 ) {
			StartServer_WriteBotList( prevList, count, qtrue );
		}
		StartServer_WriteScript( va( "set uie_kb vstr uie_kb%i\"\n", next ) );

		StartServer_WriteScript( va( "set uie_ab%i \"", i ) );
		if ( i == total - 1 ) {
			curList = s_script.botlist_first;
			count = firstCount;
		} else {
			mapname = StartServer_GetMapNameAt( i );
			count = StartServer_GetArenaBots( curList, s_script.numBots, mapname );
		}

		if ( i == 0 ) {
			s_script.firstArenaBotCount = count;
		}
		if ( count > s_script.maxArenaBotCount ) {
			s_script.maxArenaBotCount = count;
		}

		StartServer_WriteBotList( curList, count, qfalse );
		prevList = s_script.botlist;
		StartServer_WriteScript( va( "set uie_ab vstr uie_ab%i\"\n\n", next ) );
	}
}

/*
=================
StartServer_WriteBotParams
=================
*/
static qboolean StartServer_WriteBotParams( void ) {
	StartServer_WriteScript( "\n// WriteBotParams()\n\n" );

	if ( !s_script.wroteMapParams ) {
		trap_Print( S_COLOR_RED "WriteBotParams called before WriteMapParams\n" );
		return qfalse;
	}

	if ( s_scriptdata.bot.typeSelect == BOTTYPE_SELECT ) {
		StartServer_WriteScript( "// allows 'reset uie_ab' to clear uie_ab\n" );
		StartServer_WriteScript( "set uie_ab \"\"\n" );
		StartServer_WriteScript( "set uie_ab \"" );
		StartServer_WriteSelectedBots();
		StartServer_WriteScript( "reset uie_ab \"\n" );
		StartServer_WriteScript( "set uie_kb \"\"\n" );
		s_script.wroteBotParams = qtrue;
		return qtrue;
	}

	if ( StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) {
		StartServer_WriteArenaScriptBots();
	} else {
		StartServer_WriteRandomBots();
	}
	StartServer_WriteScript( "\nset uie_ab \"vstr uie_ab0\"\n" );
	StartServer_WriteScript( "set uie_kb \"set uie_kb vstr uie_kb1\"\n" );

	s_script.wroteBotParams = qtrue;
	return qtrue;
}

/*
=================
StartServer_MapRecentlyUsed
=================
*/
static qboolean StartServer_MapRecentlyUsed( int pos, int arenaIdx ) {
	int i, start, avail;

	avail = s_script.numRandomMapsAvail;
	if ( pos == 0 || avail < 2 ) {
		return qfalse;
	}

	start = pos - ( avail / 2 );
	if ( start < 0 ) {
		start = 0;
	}

	for ( i = start; i < pos; i++ ) {
		if ( s_script.randomMapArena[i] == arenaIdx ) {
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
StartServer_RejectBiasedMap
=================
*/
static qboolean StartServer_RejectBiasedMap( int biasType, int arenaIdx ) {
	qboolean isId;
	const char *info;

	if ( biasType != 3 && biasType != 4 ) {
		return qfalse;
	}

	info = UI_GetArenaInfoByNumber( arenaIdx );
	isId = StartServer_IsIdMap( Info_ValueForKey( info, "map" ) );

	if ( biasType == 3 && isId ) {
		return qfalse;
	}
	if ( biasType == 4 && !isId ) {
		return qfalse;
	}
	if ( ( ( rand() & 0x7fff ) / 32767.0f ) < 0.25f ) {
		return qfalse;
	}

	return qtrue;
}

/*
=================
StartServer_RandomMapFilterCallback
=================
*/
static qboolean StartServer_RandomMapFilterCallback( const char *info ) {
	int i;
	char *mapname;
	int custom, srcType;
	qboolean isId;

	custom = s_scriptdata.map.SourceType;
	if ( custom < 5 ) {
		srcType = custom;
		custom = -1;
	} else {
		srcType = 0;
		custom -= 5;
	}

	mapname = Info_ValueForKey( info, "map" );
	if ( !StartServer_MapSupportsBots( mapname ) ) {
		return qfalse;
	}

	isId = StartServer_IsIdMap( mapname );
	if ( isId && srcType == 2 ) {
		return qfalse;
	}
	if ( !isId && srcType == 1 ) {
		return qfalse;
	}
	if ( custom >= 0 && !StartServer_IsCustomMapType( mapname, custom ) ) {
		return qfalse;
	}

	if ( s_scriptdata.map.listSource != MAP_MS_RANDOMEXCLUDE ) {
		return qtrue;
	}

	for ( i = 0; i < s_scriptdata.map.num_maps; i++ ) {
		if ( !Q_stricmp( mapname, s_scriptdata.map.data[i].shortName ) ) {
			return qfalse;
		}
	}

	return qtrue;
}

/*
=================
StartServer_BuildRandomMaps
=================
*/
static qboolean StartServer_BuildRandomMaps( int count ) {
	int pick;
	int avail[1024];
	int i, tries, biasType;
	qboolean (*filter)( const char * );

	biasType = s_scriptdata.map.SourceType;
	if ( biasType >= 5 ) {
		biasType = 0;
	}
	filter = StartServer_RandomMapFilterCallback;

	s_script.numRandomMapsAvail = UI_BuildMapListByType( avail, 1024, s_scriptdata.gametype, filter );
	if ( s_script.numRandomMapsAvail == 0 ) {
		StartServer_SetScriptError( "No random maps available" );
		return qfalse;
	}

	for ( i = 0; i < count; i++ ) {
		tries = 0;
		do {
			pick = UIE_Random( s_script.numRandomMapsAvail - 1 );
			if ( StartServer_RejectBiasedMap( biasType, avail[pick] ) ) {
				continue;
			}
		} while ( StartServer_MapRecentlyUsed( i, avail[pick] ) && tries++ < 32 );
		s_script.randomMapArena[i] = avail[pick];
	}

	return qtrue;
}

/*
=================
StartServer_ShuffleIndices
=================
*/
static void StartServer_ShuffleIndices( int n, int avoidFirst, int *out ) {
	int a, b, i, tmp, tries, unused;

	for ( i = 0; i < n; i++ ) {
		out[i] = i;
	}

	tries = 0;
	do {
		for ( i = 0; i < n * 2; i++ ) {
			a = UIE_Random( n - 1 );
			b = UIE_Random( n - 1 );
			if ( a != b ) {
				tmp = out[a];
				out[a] = out[b];
				out[b] = tmp;
			}
		}
		tries++;
	} while ( avoidFirst == out[0] && n > 1 && tries < 32 );
}

/*
=================
StartServer_WriteMapParams
=================
*/
static qboolean StartServer_WriteMapParams( void ) {
	int i, idx, time, next, total, frag;
	const char *mapname;
	qboolean isShuf, isRand;
	const char *info;
	int avoid, src;

	StartServer_WriteScript( "\n// WriteMapParams()\n\n" );

	frag = s_scriptdata.map.fragLimit;
	time = s_scriptdata.map.timeLimit;
	if ( s_scriptdata.map.fragLimitType == MAP_LT_NONE ) {
		frag = 0;
	}
	if ( s_scriptdata.map.timeLimitType == MAP_LT_NONE ) {
		time = 0;
	}

	if ( StartServer_IsCaptureGametype( s_scriptdata.gametype ) ) {
		StartServer_WriteScript( "fraglimit 0\n" );
	}

	src = s_scriptdata.map.listSource;
	total = s_script.numMaps;
	isRand = StartServer_IsRandomMapList( src );
	isShuf = ( src == MAP_MS_RANDOMLIST || isRand ) ? qtrue : qfalse;

	if ( isShuf ) {
		if ( total < 20 ) {
			total <<= 2;
		} else if ( total < 40 ) {
			total <<= 1;
		}
		if ( total > MAX_SCRIPT_MAPS ) {
			total = MAX_SCRIPT_MAPS;
		}
	}
	s_script.isRandomMaps = isRand;
	s_script.isShuffled = isShuf;
	s_script.totalMapEntries = total;

	if ( StartServer_IsRandomMapList( src ) )
		if ( !StartServer_BuildRandomMaps( s_script.numMaps ) ) {
			return qfalse;
		}

	if ( isShuf ) {
		avoid = -1;
		for ( i = 0; i < total; i += s_script.numMaps ) {
			if ( i > 0 ) {
				avoid = s_script.mapOrder[i - 1];
			}
			StartServer_ShuffleIndices( s_script.numMaps, avoid, &s_script.mapOrder[i] );
		}
	}

	for ( i = 0; i < total; i++ ) {
		idx = i % s_script.numMaps;
		if ( isShuf ) {
			if ( idx == 0 && i > 0 ) {
				StartServer_WriteScript( "\n" );
			}
			idx = s_script.mapOrder[i];
		}

		StartServer_WriteScript( va( "set m%i \"", i ) );

		if ( s_scriptdata.map.fragLimitType == MAP_LT_CUSTOM )
			frag = atoi( s_scriptdata.map.data[idx].fragLimit );
		if ( s_scriptdata.map.timeLimitType == MAP_LT_CUSTOM )
			time = atoi( s_scriptdata.map.data[idx].timeLimit );

		if ( time == 0 && frag == 0 && s_script.numMaps > 1 ) {
			time = 30;
		}

		StartServer_WriteScript( va( "timelimit %i; ", time ) );
		if ( StartServer_IsCaptureGametype( s_scriptdata.gametype ) )
			StartServer_WriteScript( va( "capturelimit %i; ", frag ) );
		else
			StartServer_WriteScript( va( "fraglimit %i; ", frag ) );

		if ( s_scriptdata.server.preventConfigBug ) {
			StartServer_WriteScript( "writeconfig q3config; " );
		}

		if ( isRand ) {
			info = UI_GetArenaInfoByNumber( s_script.randomMapArena[idx] );
			mapname = Info_ValueForKey( info, "map" );
		} else {
			mapname = s_scriptdata.map.data[idx].shortName;
		}

		StartServer_WriteScript( va( "map %s; ", mapname ) );
		StartServer_WriteScript( "vstr uie_kb; vstr uie_ab; " );

		next = ( i + 1 ) % total;
		if ( next == 0 && !s_scriptdata.map.Repeat ) {
			StartServer_WriteScript( "\"\n" );
			continue;
		}
		StartServer_WriteScript( va( "set nextmap vstr m%i\"\n", next ) );
	}

	s_script.wroteMapParams = qtrue;
	return qtrue;
}

/*
=================
StartServer_WriteItemParams
=================
*/
static qboolean StartServer_WriteItemParams( void ) {
	int i, disabled, gstate;

	StartServer_WriteScript( "\n// WriteItemParams()\n\n" );

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		disabled = 0;
		gstate = s_scriptdata.item.groupstate[ serveritemlist[i].group ];
		if ( gstate == ALLGROUPS_HIDDEN ) {
			disabled = 1;
		} else if ( gstate == ALLGROUPS_CUSTOM ) {
			disabled = 1;
			if ( s_scriptdata.item.enabled[i] ) {
				disabled = 0;
			}
		}
		StartServer_WriteScript( va( "set disable_%s %i\n", serveritemlist[i].mapitem, disabled ) );
	}

	return qtrue;
}

/*
=================
StartServer_ParseParamToken
=================
*/
static char *StartServer_ParseParamToken( char **data_p ) {
	int c = 0, c2, len;
	qboolean hasNewLines = qfalse;
	qboolean allowLineBreaks = qtrue;
	char *data;

	data = *data_p;
	len = 0;
	ss_com_token[0] = 0;

	if ( !data ) {
		*data_p = NULL;
		return ss_com_token;
	}

	while ( 1 ) {
		while ( ( c2 = *data ) <= ' ' ) {
			if ( !c2 ) {
				data = NULL;
				break;
			}
			if ( c2 == '\n' ) {
				ss_com_lines++;
				hasNewLines = qtrue;
			}
			data++;
		}
		if ( !data ) {
			*data_p = NULL;
			return ss_com_token;
		}
		if ( hasNewLines && !allowLineBreaks ) {
			*data_p = data;
			return ss_com_token;
		}

		c = *data;

		// skip /* */ comments only (keep // lines for parameter block)
		if ( c == '/' && data[1] == '*' ) {
			data += 2;
			while ( *data && ( *data != '*' || data[1] != '/' ) ) {
				data++;
			}
			if ( *data ) {
				data += 2;
			}
		} else {
			break;
		}
	}

	// handle quoted strings
	if ( c == '\"' ) {
		data++;
		while ( 1 ) {
			c = *data++;
			if ( c == '\"' || !c ) {
				ss_com_token[len] = 0;
				*data_p = (char *)data;
				return ss_com_token;
			}
			if ( len < MAX_TOKEN_CHARS ) {
				ss_com_token[len] = (char)c;
				len++;
			}
		}
	}

	// parse a regular word
	do {
		if ( len < MAX_TOKEN_CHARS ) {
			ss_com_token[len] = (char)c;
			len++;
		}
		data++;
		c = *data;
		if ( c == '\n' ) {
			ss_com_lines++;
		}
	} while ( c > 32 );

	if ( len == MAX_TOKEN_CHARS ) {
		len = 0;
	}
	ss_com_token[len] = 0;

	*data_p = (char *)data;
	return ss_com_token;
}

/*
=================
StartServer_LoadFromConfig
=================
*/
qboolean StartServer_LoadFromConfig( const char *filename ) {
	fileHandle_t f;
	int len, gt;
	char *begin;
	char *end;
	char *ptr;
	char *tok;
	char cvarname[64];

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		Com_Printf( "Config file not found: %s\n", filename );
		return qfalse;
	}

	if ( len >= SCRIPT_BUFFER_SIZE - 1 ) {
		len = SCRIPT_BUFFER_SIZE - 2;
	}

	trap_FS_Read( s_script.buffer, len, f );
	s_script.buffer[len] = '\0';
	trap_FS_FCloseFile( f );

	begin = strstr( s_script.buffer, "BEGIN_UIE_PARAMETER_BLOCK" );
	end = strstr( s_script.buffer, "END_UIE_PARAMETER_BLOCK" );

	if ( !begin ) {
		StartServer_SetScriptError( va( "Config file %s has no BEGIN block\n", filename ) );
		return qfalse;
	}
	if ( !end ) {
		StartServer_SetScriptError( va( "Config file %s has no END block\n", filename ) );
		return qfalse;
	}
	if ( begin > end ) {
		StartServer_SetScriptError( va( "Config file %s has bad parameter block\n", filename ) );
		return qfalse;
	}

	ptr = begin;
	gt = -1;
	COM_Parse( &ptr );

	do {
		tok = StartServer_ParseParamToken( &ptr );
		if ( !tok ) {
			StartServer_SetScriptError( va( "Unexpected end of %s, possible corruption or tampering\n", filename ) );
			return qtrue;
		}

		if ( strlen( tok ) > 2 && tok[0] == '/' && tok[1] == '/' ) {
			tok += 2;
		}

		if ( !Q_stricmp( tok, "END_UIE_PARAMETER_BLOCK" ) ) {
			break;
		}

		if ( tok[0] == '*' ) {
			if ( gt == -1 ) {
				StartServer_SetScriptError( va( "Unknown gametype from %s, possible corruption or tampering\n", filename ) );
				return qfalse;
			}
			Q_strncpyz( cvarname, va( (char *)gametype_cvar_base[ gametype_remap2[gt] ], tok + 1 ), sizeof( cvarname ) );
		} else {
			Q_strncpyz( cvarname, tok, sizeof( cvarname ) );
		}

		tok = StartServer_ParseParamToken( &ptr );
		if ( UI_CvarRegistered( cvarname ) ) {
			trap_Cvar_Set( cvarname, tok );
		}

		if ( !Q_stricmp( cvarname, "uie_gametype" ) ) {
			gt = (int)Com_Clamp( 0, 10, (float)atoi( tok ) );
		}
	} while ( 1 );

	return qtrue;
}

/*
=================
StartServer_WriteParamCvar
=================
*/
static void StartServer_WriteParamCvar( const char *name ) {
	const char *cvar;
	const char *fmt;
	char val[MAX_STRING_CHARS];
	char cvarname[64];

	fmt = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	if ( name[0] == '*' ) {
		Q_strncpyz( cvarname, va( (char *)fmt, name + 1 ), 64 );
		cvar = cvarname;
	} else {
		cvar = name;
	}

	if ( UI_CvarRegistered( cvar ) ) {
		trap_Cvar_VariableStringBuffer( cvar, val, MAX_STRING_CHARS );
		StartServer_WriteScript( va( "//%s \"%s\"\n", name, val ) );
	}
}

/*
=================
StartServer_WriteScriptParams
=================
*/
static qboolean StartServer_WriteScriptParams( void ) {
	int i, num;

	StartServer_WriteScript( "\n// WriteScriptParams()\n\n" );
	StartServer_WriteScript( "// This block of data allows UIE to load\n" );
	StartServer_WriteScript( "// this script back into the map/bot setup pages.\n" );
	StartServer_WriteScript( "// Don't edit the contents!!!\n" );
	StartServer_WriteScript( "//BEGIN_UIE_PARAMETER_BLOCK\n" );

	for ( i = 0; ss_param_cvars[i]; i++ ) {
		StartServer_WriteParamCvar( ss_param_cvars[i] );
	}

	num = sizeof( ss_gametype_cvars ) / sizeof( ss_gametype_cvars[0] );
	for ( i = 0; i < num; i++ ) {
		if ( ss_gametype_cvars[i].gametype != s_scriptdata.gametype ) {
			continue;
		}
		StartServer_WriteParamCvar( ss_gametype_cvars[i].cvar );
	}

	StartServer_WriteScript( "//END_UIE_PARAMETER_BLOCK\n\n" );
	return qtrue;
}

/*
=================
StartServer_ExecuteOrWriteScript
=================
*/
static qboolean StartServer_ExecuteOrWriteScript( const char *filename ) {
	fileHandle_t f;
	int len;

	if ( !s_script.buffer[0] ) {
		return qfalse;
	}

	if ( filename ) {
		len = strlen( s_script.buffer );
		trap_FS_FOpenFile( filename, &f, FS_WRITE );
		if ( !f ) {
			StartServer_SetScriptError( va( "Can't open file (%s)", filename ) );
			return qfalse;
		}
		trap_FS_Write( s_script.buffer, len, f );
		trap_FS_FCloseFile( f );
	} else {
		trap_Cmd_ExecuteText( EXEC_APPEND, s_script.buffer );
	}

	return qtrue;
}

/*
=================
StartServer_CreateServer
=================
*/
qboolean StartServer_CreateServer( const char *scriptFile ) {
	int i;
	float dummy;
	const char *fmt;

	i = uis.realtime % 200;
	for ( ; i; i-- )
		dummy = random();

	if ( !StartServer_InitScriptBuffer() ) {
		return qfalse;
	}

	if ( scriptFile ) {
		StartServer_WriteScript( "// Script generated by \"UI Enhanced\" v1.0\n" );
		StartServer_WriteScript( "// \"UI Enhanced\" written by HypoThermia\n" );
		StartServer_WriteScript( "// Homepage and latest version: http://www.planetquake.com/uie/\n" );
		StartServer_WriteScript( "// Q3 coding: http://www.planetquake.com/code3arena/\n\n" );
	}

	if ( scriptFile )
		if ( !StartServer_WriteScriptParams() ) {
			return qfalse;
		}

	if ( !StartServer_WriteItemParams() ) {
		return qfalse;
	}
	if ( !StartServer_WriteMapParams() ) {
		return qfalse;
	}
	if ( !StartServer_WriteBotParams() ) {
		return qfalse;
	}
	if ( !StartServer_WriteServerParams() ) {
		return qfalse;
	}

	if ( s_scriptdata.server.dedicatedServer == 0 ) {
		if ( scriptFile ) {
			StartServer_WriteScript( "\n// Things that need to be done when first map starts\n" );
		}
		StartServer_WriteScript( "set activeAction \"" );

		fmt = "forceteam %i free";
		if ( s_scriptdata.bot.joinAs != 0 ) {
			fmt = "forceteam %i spectator";
		} else if ( s_scriptdata.gametype >= GT_TEAM ) {
			fmt = va( "forceteam %%i %s", ss_teamname[ StartServer_FirstTeam() ] );
		} else if ( s_scriptdata.gametype == GT_TOURNAMENT ) {
			for ( i = 0; i < s_script.firstMapBotCount; i++ ) {
				StartServer_WriteScript( va( "forceteam %i spectator;", i ) );
			}
		}

		StartServer_WriteScript( va( (char *)fmt, s_script.firstMapBotCount ) );
		StartServer_WriteScript( "\"\n" );
	}

	StartServer_WriteScript( "\n" );
	if ( scriptFile ) {
		StartServer_WriteScript( "// start map rotation\n" );
	}
	StartServer_WriteScript( "vstr m0\n" );

	return StartServer_ExecuteOrWriteScript( scriptFile );
}
