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
// cg_servercmds.c -- reliably sequenced text commands sent by the server
// these are processed at snapshot transition time, so there will definately
// be a valid snapshot this frame

#include "cg_local.h"
#include "menudef.h" // bk001205 - for Q3_ui as well

typedef struct {
	const char *order;
	int taskNum;
} orderTask_t;

static const orderTask_t validOrders[] = {
	{ VOICECHAT_GETFLAG,						TEAMTASK_OFFENSE },
	{ VOICECHAT_OFFENSE,						TEAMTASK_OFFENSE },
	{ VOICECHAT_DEFEND,							TEAMTASK_DEFENSE },
	{ VOICECHAT_DEFENDFLAG,					TEAMTASK_DEFENSE },
	{ VOICECHAT_PATROL,							TEAMTASK_PATROL },
	{ VOICECHAT_CAMP,								TEAMTASK_CAMP },
	{ VOICECHAT_FOLLOWME,						TEAMTASK_FOLLOW },
	{ VOICECHAT_RETURNFLAG,					TEAMTASK_RETRIEVE },
	{ VOICECHAT_FOLLOWFLAGCARRIER,	TEAMTASK_ESCORT }
};

static const int numValidOrders = sizeof(validOrders) / sizeof(orderTask_t);

static int CG_ValidOrder(const char *p) {
	int i;
	for (i = 0; i < numValidOrders; i++) {
		if (Q_stricmp(p, validOrders[i].order) == 0) {
			return validOrders[i].taskNum;
		}
	}
	return -1;
}

void CG_RemapPortalShader( int portalIndex ) {
	if ( portalIndex < 64 ) {
		if ( strcmp( "none", portals[portalIndex + 1].mapName ) != 0 ) {
			if ( portals[portalIndex + 1].active ) {
				trap_R_RemapShader( va( "textures/q3start/pm%s%i", ( portalIndex + 1 ) > 9 ? "" : "0", portalIndex + 1 ),
					va( "levelshots/%s", portals[portalIndex + 1].mapName ), "0.001" );
			} else {
				trap_R_RemapShader( va( "textures/q3start/pm%s%i", ( portalIndex + 1 ) > 9 ? "" : "0", portalIndex + 1 ),
					va( "levelshots/%s_disabled", portals[portalIndex + 1].mapName ), "0.0" );
			}
		} else {
			trap_R_RemapShader( va( "textures/q3start/pm%s%i", ( portalIndex + 1 ) > 9 ? "" : "0", portalIndex + 1 ),
				"textures/q3start/x.tga", "0.0" );
		}
	} else if ( portalIndex >= 64 && portalIndex < MAX_PORTALS ) {
		if ( portals[portalIndex + 1].active ) {
			trap_R_RemapShader( va( "textures/q3start/gv%i", portalIndex - 64 + 1 ),
				va( "textures/q3start/gt%i.tga", portals[portalIndex + 1].gametype & 255 ), "0.0" );
		} else {
			trap_R_RemapShader( va( "textures/q3start/gv%i", portalIndex - 64 + 1 ),
				"textures/q3start/gvx.tga", "0.0" );
		}
	}
}

static void CG_PortalGametypeMods( int gtFlags, char *out ) {
	memset( out, 0, MAX_STRING_CHARS );
	if ( gtFlags & 256 ) {
		strcat( out, "^3[^7Lithium^3]" );
	}
	if ( gtFlags & 512 ) {
		strcat( out, "^3[^7Offhand^3]" );
	}
	if ( gtFlags & 1024 ) {
		strcat( out, "^3[^7InstaGib^3]" );
	}
	if ( gtFlags & 2048 ) {
		strcat( out, "^3[^7No Runes^3]" );
	}
}

void CG_ParsePortalInfo( int portalIndex ) {
	const char		*info;

	info = CG_ConfigString( CS_PORTALS + portalIndex );
	portals[portalIndex + 1].portalNum = portalIndex + 1;
	portals[portalIndex + 1].entityNum = atoi( Info_ValueForKey( info, "e" ) );
	portals[portalIndex + 1].active = atoi( Info_ValueForKey( info, "a" ) ) ? qtrue : qfalse;
	portals[portalIndex + 1].votes = atoi( Info_ValueForKey( info, "v" ) );

	if ( portalIndex < 64 ) {
		Q_strncpyz( portals[portalIndex + 1].mapName, Info_ValueForKey( info, "m" ), sizeof( portals[portalIndex + 1].mapName ) );
		if ( strcmp( "none", portals[portalIndex + 1].mapName ) != 0 ) {
			portals[portalIndex + 1].levelshot = trap_R_RegisterShaderNoMip( va( "levelshots/%s", portals[portalIndex + 1].mapName ) );
		}
		Q_strncpyz( portals[portalIndex + 1].author, "none", sizeof( portals[portalIndex + 1].author ) );
		Q_strncpyz( portals[portalIndex + 1].longName, "none", sizeof( portals[portalIndex + 1].longName ) );
		portals[portalIndex + 1].gametype = -1;
	} else if ( portalIndex >= 64 && portalIndex < MAX_PORTALS ) {
		portals[portalIndex + 1].gametype = atoi( Info_ValueForKey( info, "g" ) );
		switch ( portals[portalIndex + 1].gametype & 255 ) {
		case GT_FFA:
			Q_strncpyz( portals[portalIndex + 1].longName, "Free for all", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_TOURNAMENT:
			Q_strncpyz( portals[portalIndex + 1].longName, "Head to head", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_TEAM:
			Q_strncpyz( portals[portalIndex + 1].longName, "Team deathmatch", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_CTF:
			Q_strncpyz( portals[portalIndex + 1].longName, "Capture the flag", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_1FCTF:
			Q_strncpyz( portals[portalIndex + 1].longName, "One flag CTF", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_CTFS:
			Q_strncpyz( portals[portalIndex + 1].longName, "Capture Strike", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_CCTF:
			Q_strncpyz( portals[portalIndex + 1].longName, "Classic CTF", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		case GT_ARENA:
			Q_strncpyz( portals[portalIndex + 1].longName, "Arena", sizeof( portals[portalIndex + 1].longName ) );
			CG_PortalGametypeMods( portals[portalIndex + 1].gametype, portals[portalIndex + 1].author );
			break;
		default:
			portals[portalIndex + 1].active = qfalse;
			break;
		}
		CG_RemapPortalShader( portalIndex );
	}
}

void CG_InitPortalRemaps( void ) {
	int i;

	memset( portals, 0, sizeof( portals ) );
	for ( i = 0; i < MAX_PORTALS; i++ ) {
		CG_ParsePortalInfo( i );
		CG_RemapPortalShader( i );
	}
}

void CG_ParseCTFSInfo( void ) {
	const char		*info;
	ctfsInfoType_t	type;

	info = CG_ConfigString( CS_CTFSINFO );
	type = atoi( Info_ValueForKey( info, "type" ) );
	switch ( type ) {
	case CTFS_NONE:
		break;
	case CTFS_START_ROUND:
		cg.ctfsRound = atoi( Info_ValueForKey( info, "round" ) );
		cg.ctfsLastRoundInfo = atoi( Info_ValueForKey( info, "info" ) );
		cg.ctfsCountdownEnd = cg.time + 5000;
		cg.ctfsRoundEndTime = 0;
		cg.ctfsCounted3 = 0;
		cg.ctfsCounted2 = 0;
		cg.ctfsCounted1 = 0;
		cg.ctfsCountedFight = 0;
		cg.ctfsCountedPrep = 0;
		cg.timelimitWarnings &= 1;
		break;
	case CTFS_FIGHT:
		cg.ctfsRoundEndTime = cg.time + cg.ctfsRoundDuration;
		break;
	case CTFS_END_ROUND:
		cg.ctfsRoundEndTime = 0;
		if ( atoi( Info_ValueForKey( info, "team" ) ) == TEAM_RED ) {
			int resultInfo = atoi( Info_ValueForKey( info, "info" ) );
			if ( ( cg.ctfsRound % 2 ) == 0 ) {
				if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
					if ( resultInfo == 0 ) {
						CG_AddBufferedSound( cgs.media.perfectSound );
					}
				} else {
					if ( resultInfo == 0 ) {
						CG_AddBufferedSound( cgs.media.deniedSound );
					}
				}
			} else if ( cgs.clientinfo[cg.clientNum].team == TEAM_RED ) {
				if ( resultInfo == 1 ) {
					if ( ( rand() % 2 ) == 0 ) {
						CG_AddBufferedSound( cgs.media.excellentSound );
					} else {
						CG_AddBufferedSound( cgs.media.impressiveSound );
					}
				}
			}
		} else {
			int resultInfo = atoi( Info_ValueForKey( info, "info" ) );
			if ( ( cg.ctfsRound % 2 ) == 1 ) {
				if ( cgs.clientinfo[cg.clientNum].team == TEAM_BLUE ) {
					if ( resultInfo == 0 ) {
						CG_AddBufferedSound( cgs.media.perfectSound );
					}
				} else {
					if ( resultInfo == 0 ) {
						CG_AddBufferedSound( cgs.media.deniedSound );
					}
				}
			} else if ( cgs.clientinfo[cg.clientNum].team == TEAM_BLUE && resultInfo == 1 ) {
				if ( ( rand() % 2 ) == 0 ) {
					CG_AddBufferedSound( cgs.media.excellentSound );
				} else {
					CG_AddBufferedSound( cgs.media.impressiveSound );
				}
			}
		}
		break;
	default:
		break;
	}
}

/*
=================
CG_ParseScores

=================
*/
static void CG_ParseScores( void ) {
	int		i, powerups;

	cg.numScores = atoi( CG_Argv( 1 ) );
	if ( cg.numScores > MAX_CLIENTS ) {
		cg.numScores = MAX_CLIENTS;
	}

	cg.teamScores[0] = atoi( CG_Argv( 2 ) );
	cg.teamScores[1] = atoi( CG_Argv( 3 ) );

	memset( cg.scores, 0, sizeof( cg.scores ) );
	for ( i = 0 ; i < cg.numScores ; i++ ) {
		cg.scores[i].client = atoi( CG_Argv( i * 14 + 4 ) );
		cg.scores[i].score = atoi( CG_Argv( i * 14 + 5 ) );
		cg.scores[i].ping = atoi( CG_Argv( i * 14 + 6 ) );
		cg.scores[i].time = atoi( CG_Argv( i * 14 + 7 ) );
		cg.scores[i].damageGiven = atoi( CG_Argv( i * 14 + 8 ) );
		cg.scores[i].scoreFlags = 0;
		powerups = atoi( CG_Argv( i * 14 + 9 ) );
		cg.scores[i].ready = atoi( CG_Argv( i * 14 + 10 ) );
		cg.scores[i].accuracy = 0;
		cg.scores[i].impressiveCount = atoi( CG_Argv( i * 14 + 11 ) );
		cg.scores[i].excellentCount = atoi( CG_Argv( i * 14 + 12 ) );
		cg.scores[i].guantletCount = atoi( CG_Argv( i * 14 + 13 ) );
		cg.scores[i].defendCount = atoi( CG_Argv( i * 14 + 14 ) );
		cg.scores[i].assistCount = atoi( CG_Argv( i * 14 + 15 ) );
		cg.scores[i].perfect = atoi( CG_Argv( i * 14 + 16 ) );
		cg.scores[i].captures = atoi( CG_Argv( i * 14 + 17 ) );

		if ( cg.scores[i].coachTeam != ( ( cg.scores[i].captures & 0x00FF0000 ) >> 16 ) ) {
			cg.scores[i].coachTeam = ( cg.scores[i].captures & 0x00FF0000 ) >> 16;
			CG_ForceModelChange();
		}
		cgs.clientinfo[cg.scores[i].client].coachTeam = cg.scores[i].coachTeam;
		cgs.clientinfo[cg.scores[i].client].joinedMidRound = ( (unsigned int)cg.scores[i].captures & 0xFF000000 ) >> 24;
		cg.scores[i].captures &= 0x0000FFFF;

		cg.scores[i].efficiency = (float)( ( cg.scores[i].perfect & 0x00FFFFFF ) / 100 );
		cg.scores[i].perfect = ( (unsigned int)cg.scores[i].perfect & 0xFF000000 ) >> 24;

		if ( cg.scores[i].client < 0 || cg.scores[i].client >= MAX_CLIENTS ) {
			cg.scores[i].client = 0;
		}
		cgs.clientinfo[ cg.scores[i].client ].score = cg.scores[i].score;
		cgs.clientinfo[ cg.scores[i].client ].powerups = powerups;

		cg.scores[i].team = cgs.clientinfo[cg.scores[i].client].team;
	}
#ifdef MISSIONPACK
	CG_SetScoreSelection(NULL);
#endif
}

static void CG_ParseCTFScores( void ) {
	int		i, powerups;

	cg.numScores = atoi( CG_Argv( 1 ) );
	if ( cg.numScores > MAX_CLIENTS ) {
		cg.numScores = MAX_CLIENTS;
	}

	cg.teamScores[0] = atoi( CG_Argv( 2 ) );
	cg.teamScores[1] = atoi( CG_Argv( 3 ) );

	memset( cg.scores, 0, sizeof( cg.scores ) );
	for ( i = 0 ; i < cg.numScores ; i++ ) {
		cg.scores[i].client = atoi( CG_Argv( i * 14 + 4 ) );
		cg.scores[i].realClient = cg.scores[i].client;
		cg.scores[i].score = atoi( CG_Argv( i * 14 + 5 ) );
		cg.scores[i].ping = atoi( CG_Argv( i * 14 + 6 ) );
		cg.scores[i].time = atoi( CG_Argv( i * 14 + 7 ) );
		cg.scores[i].damageGiven = atoi( CG_Argv( i * 14 + 8 ) );
		cg.scores[i].scoreFlags = 0;
		powerups = atoi( CG_Argv( i * 14 + 9 ) );
		cg.scores[i].ready = atoi( CG_Argv( i * 14 + 10 ) );
		cg.scores[i].accuracy = 0;
		cg.scores[i].impressiveCount = atoi( CG_Argv( i * 14 + 11 ) );
		cg.scores[i].excellentCount = atoi( CG_Argv( i * 14 + 12 ) );
		cg.scores[i].guantletCount = atoi( CG_Argv( i * 14 + 13 ) );
		cg.scores[i].defendCount = atoi( CG_Argv( i * 14 + 14 ) );
		cg.scores[i].assistCount = atoi( CG_Argv( i * 14 + 15 ) );
		cg.scores[i].team = atoi( CG_Argv( i * 14 + 16 ) );
		cg.scores[i].captures = atoi( CG_Argv( i * 14 + 17 ) );

		if ( cgs.clientinfo[cg.scores[i].client].coachTeam != ( ( cg.scores[i].captures & 0x00FF0000 ) >> 16 ) ) {
			cg.scores[i].coachTeam = ( cg.scores[i].captures & 0x00FF0000 ) >> 16;
			if ( cg.scores[i].client == cg.clientNum ) {
				CG_ForceModelChange();
			}
		}
		cg.scores[i].coachTeam = ( cg.scores[i].captures & 0x00FF0000 ) >> 16;
		cgs.clientinfo[cg.scores[i].client].coachTeam = cg.scores[i].coachTeam;
		cgs.clientinfo[cg.scores[i].client].joinedMidRound = ( (unsigned int)cg.scores[i].captures & 0xFF000000 ) >> 24;
		cg.scores[i].captures &= 0x0000FFFF;

		cg.scores[i].efficiency = (float)( ( cg.scores[i].team & 0x00FFFFFF ) / 100 );
		cg.scores[i].team = ( (unsigned int)cg.scores[i].team & 0xFF000000 ) >> 24;

		if ( cg.scores[i].client < 0 || cg.scores[i].client >= MAX_CLIENTS ) {
			cg.scores[i].client = 0;
		}
		cgs.clientinfo[ cg.scores[i].client ].score = cg.scores[i].score;
		cgs.clientinfo[ cg.scores[i].client ].powerups = powerups;

		cg.scores[i].team = cgs.clientinfo[cg.scores[i].client].team;
	}
#ifdef MISSIONPACK
	CG_SetScoreSelection(NULL);
#endif
}

static void CG_ParseScoreStats( void ) {
	cgs.scoreStats.clientNum = atoi( CG_Argv( 1 ) );
	cgs.scoreStats.kills = atoi( CG_Argv( 2 ) );
	cgs.scoreStats.deaths = atoi( CG_Argv( 3 ) );
	cgs.scoreStats.impressive = atoi( CG_Argv( 4 ) );
	cgs.scoreStats.excellent = atoi( CG_Argv( 5 ) );
	cgs.scoreStats.gauntlet = atoi( CG_Argv( 6 ) );
	cgs.scoreStats.flagPickups = atoi( CG_Argv( 7 ) );
	cgs.scoreStats.captures = atoi( CG_Argv( 8 ) );
	cgs.scoreStats.assists = atoi( CG_Argv( 9 ) );
	cgs.scoreStats.defends = atoi( CG_Argv( 10 ) );

	// 9 weapons (hits, shots) pairs matching retail fn#295 and g_cmds.c ScoreStatsMessage
	cgs.scoreStats.hits[WP_MACHINEGUN] = atoi( CG_Argv( 11 ) );
	cgs.scoreStats.shots[WP_MACHINEGUN] = atoi( CG_Argv( 12 ) );
	cgs.scoreStats.hits[WP_SHOTGUN] = atoi( CG_Argv( 13 ) );
	cgs.scoreStats.shots[WP_SHOTGUN] = atoi( CG_Argv( 14 ) );
	cgs.scoreStats.hits[WP_GRENADE_LAUNCHER] = atoi( CG_Argv( 15 ) );
	cgs.scoreStats.shots[WP_GRENADE_LAUNCHER] = atoi( CG_Argv( 16 ) );
	cgs.scoreStats.hits[WP_LIGHTNING] = atoi( CG_Argv( 17 ) );
	cgs.scoreStats.shots[WP_LIGHTNING] = atoi( CG_Argv( 18 ) );
	cgs.scoreStats.hits[WP_ROCKET_LAUNCHER] = atoi( CG_Argv( 19 ) );
	cgs.scoreStats.shots[WP_ROCKET_LAUNCHER] = atoi( CG_Argv( 20 ) );
	cgs.scoreStats.hits[WP_RAILGUN] = atoi( CG_Argv( 21 ) );
	cgs.scoreStats.shots[WP_RAILGUN] = atoi( CG_Argv( 22 ) );
	cgs.scoreStats.hits[WP_PLASMAGUN] = atoi( CG_Argv( 23 ) );
	cgs.scoreStats.shots[WP_PLASMAGUN] = atoi( CG_Argv( 24 ) );
	cgs.scoreStats.hits[WP_NAILGUN] = atoi( CG_Argv( 25 ) );
	cgs.scoreStats.shots[WP_NAILGUN] = atoi( CG_Argv( 26 ) );
	cgs.scoreStats.hits[WP_BFG] = atoi( CG_Argv( 27 ) );
	cgs.scoreStats.shots[WP_BFG] = atoi( CG_Argv( 28 ) );
}

static void CG_ParseHighscores( int category ) {
	int i;

	for ( i = 0; i < MAX_HIGHSCORES; i++ ) {
		cgs.highscoreNew[category - 1][i] = atoi( CG_Argv( i * 4 + 1 ) );
		cgs.highscoreScore[category - 1][i] = atof( CG_Argv( i * 4 + 2 ) );
		strcpy( cgs.highscoreName[category - 1][i], CG_Argv( i * 4 + 3 ) );
		while ( Q_PrintStrlen( cgs.highscoreName[category - 1][i] ) > 28 )
			cgs.highscoreName[category - 1][i][strlen( cgs.highscoreName[category - 1][i] ) - 1] = '\0';
		strcpy( cgs.highscoreDate[category - 1][i], CG_Argv( i * 4 + 4 ) );
	}
}

qboolean CG_IsDigit( char c ) {
	if ( c >= '0' && c <= '9' ) {
		return qtrue;
	}
	return qfalse;
}

static void CG_AutoScreenshot( qboolean forced ) {
	if ( !cg_autoScreenshot.integer && !forced ) {
		return;
	}
	trap_SendConsoleCommand( va( "screenshotJPEG %s\n", CG_BuildDemoName() ) );
}

static void CG_AutoRecord( qboolean start ) {
	if ( !cg_autoRecord.integer ) {
		return;
	}
	if ( start ) {
		trap_SendConsoleCommand( "stoprecording;startrecording;\n" );
	} else {
		trap_SendConsoleCommand( "stoprecording;\n" );
	}
}

static void CG_ExecuteEventCommand( const char *eventName ) {
	char buffer[256];

	memset( buffer, 0, sizeof( buffer ) );
	trap_Cvar_VariableStringBuffer( eventName, buffer, sizeof( buffer ) );
	if ( strlen( buffer ) > 0 ) {
		trap_SendConsoleCommand( va( "vstr %s;\n", eventName ) );
		return;
	}

	if ( !strcmp( eventName, "event_droprune" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl droprune \"^7Dropping ^2[^7$e^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_droparmor" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl droparmor \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_dropammo" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropammo \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_dropflag" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropflag \"^7Dropping ^2[^7Flag^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_dropweapon" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropweapon \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_gotquad" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl gotquad \"^7Got quad damage ^3[^7$h^3-^7$a^3]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_gotflag" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl ihaveflag \"^7Got flag ^3[^7$h^3-^7$a^3]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !strcmp( eventName, "event_seecarrier" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl flagcarrierhere \"^7Flag carrier spotted at ^3[^7$l^3]\";\n" );
	}
}

/*
=================
CG_ParseTeamInfo

=================
*/
static void CG_ParseTeamInfo( void ) {
	int		i;
	int		client;

	numSortedTeamPlayers = atoi( CG_Argv( 1 ) );

	for ( i = 0 ; i < numSortedTeamPlayers ; i++ ) {
		client = atoi( CG_Argv( i * 6 + 2 ) );

		sortedTeamPlayers[i] = client;

		cgs.clientinfo[ client ].location = atoi( CG_Argv( i * 6 + 3 ) );
		cgs.clientinfo[ client ].health = atoi( CG_Argv( i * 6 + 4 ) );
		cgs.clientinfo[ client ].armor = atoi( CG_Argv( i * 6 + 5 ) );
		if ( cgs.gametype == GT_CCTF || cgs.lithium ) {
			cgs.clientinfo[ client ].armorType = cgs.clientinfo[ client ].armor / 1000;
			cgs.clientinfo[ client ].armor %= 1000;
		} else {
			cgs.clientinfo[ client ].armorType = ARMOR_YELLOW;
		}
		cgs.clientinfo[ client ].curWeapon = atoi( CG_Argv( i * 6 + 6 ) );
		cgs.clientinfo[ client ].powerups = atoi( CG_Argv( i * 6 + 7 ) );
	}
}


/*
================
CG_ParseServerinfo

This is called explicitly when the gamestate is first received,
and whenever the server updates any serverinfo flagged cvars
================
*/
void CG_ParseServerinfo( void ) {
	const char	*info;
	char	*mapname;

	info = CG_ConfigString( CS_SERVERINFO );
	cgs.gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	trap_Cvar_Set("g_gametype", va("%i", cgs.gametype));
	cgs.dmflags = atoi( Info_ValueForKey( info, "dmflags" ) );
	cgs.teamflags = atoi( Info_ValueForKey( info, "teamflags" ) );
	cgs.fraglimit = atoi( Info_ValueForKey( info, "fraglimit" ) );
	cgs.capturelimit = atoi( Info_ValueForKey( info, "capturelimit" ) );
	cgs.timelimit = atoi( Info_ValueForKey( info, "timelimit" ) );
	cgs.maxclients = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
	mapname = Info_ValueForKey( info, "mapname" );
	Com_sprintf( cgs.mapname, sizeof( cgs.mapname ), "maps/%s.bsp", mapname );
	Q_strncpyz( cgs.redTeam, Info_ValueForKey( info, "g_redTeam" ), sizeof(cgs.redTeam) );
	trap_Cvar_Set("g_redTeam", cgs.redTeam);
	Q_strncpyz( cgs.blueTeam, Info_ValueForKey( info, "g_blueTeam" ), sizeof(cgs.blueTeam) );
	trap_Cvar_Set("g_blueTeam", cgs.blueTeam);

	if ( cgs.gametype == GT_PORTAL ) {
		cgs.enablePortal = atoi( Info_ValueForKey( info, "p_enablePortal" ) );
	}
	if ( cgs.gametype <= GT_TEAM || cgs.gametype == GT_1FCTF ) {
		cgs.lithium = atoi( Info_ValueForKey( info, "g_lithium" ) );
	}
	if ( cgs.gametype == GT_CTFS ) {
		cgs.pointlimit = atoi( Info_ValueForKey( info, "g_pointlimit" ) );
	}
	if ( cgs.gametype == GT_ARENA ) {
		cgs.roundlimit = atoi( Info_ValueForKey( info, "g_roundlimit" ) );
	}
	cgs.minNudge = atoi( Info_ValueForKey( info, "g_minNudge" ) );
	cgs.maxNudge = atoi( Info_ValueForKey( info, "g_maxNudge" ) );
	cgs.minPackets = atoi( Info_ValueForKey( info, "g_minPackets" ) );
	cgs.maxPackets = atoi( Info_ValueForKey( info, "g_maxPackets" ) );
	cgs.offhandGrapple = atoi( Info_ValueForKey( info, "g_offhandGrapple" ) );
}

/*
==================
CG_ParseWarmup
==================
*/
static void CG_ParseWarmup( void ) {
	const char	*info;
	int			warmup;

	info = CG_ConfigString( CS_WARMUP );

	warmup = atoi( info );
	cg.warmupCount = -1;

	if ( warmup == 0 && cg.warmup ) {

	} else if ( warmup > 0 && cg.warmup <= 0 ) {
#ifdef MISSIONPACK
		if ( BG_IsTeamObjectiveGametype( cgs.gametype ) ) {
			trap_S_StartLocalSound( cgs.media.countPrepareTeamSound, CHAN_ANNOUNCER );
		} else
#endif
		{
			if ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
			} else {
				trap_S_StartLocalSound( cgs.media.countPrepareSound, CHAN_ANNOUNCER );
			}
		}
	}

	cg.warmup = warmup;
}

void CG_ParseFlagStatus( void ) {
	char	buf[64];
	int		val;
	char	*p;

	strncpy( buf, CG_ConfigString( CS_FLAGSTATUS ), sizeof( buf ) );
	p = buf;

	if ( cgs.gametype == GT_1FCTF ) {
		if ( strlen( buf ) < 4 ) {
			return;
		}
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.flagStatus = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.neutralFlagCarrier = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.redFlagLoc = val;
	} else {
		if ( strlen( buf ) < 8 ) {
			return;
		}
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.redflag = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.redFlagCarrier = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.blueflag = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.blueFlagCarrier = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.redFlagLoc = val;
		val = atoi( p );
		p = strstr( p, " " );
		p++;
		cgs.blueFlagLoc = val;
	}
}

/*
================
CG_SetConfigValues

Called on load to set the initial values from configure strings
================
*/
void CG_SetConfigValues( void ) {
	cgs.scores1 = atoi( CG_ConfigString( CS_SCORES1 ) );
	cgs.scores2 = atoi( CG_ConfigString( CS_SCORES2 ) );
	cgs.levelStartTime = atoi( CG_ConfigString( CS_LEVEL_START_TIME ) );
	if ( cgs.gametype == GT_CTF || cgs.gametype == GT_CTFS || cgs.gametype == GT_CCTF ) {
		CG_ParseFlagStatus();
		if ( cgs.gametype == GT_CTFS ) {
			const char *tinfo = CG_ConfigString( CS_TIMER );
			if ( strlen( tinfo ) <= 0 ) {
				cg.ctfsRoundEndTime = 0;
				cg.ctfsRoundDuration = 0;
			} else {
				cg.ctfsRoundDuration = 1000 * atoi( Info_ValueForKey( tinfo, "duration" ) );
				cg.ctfsRoundEndTime = atoi( Info_ValueForKey( tinfo, "start" ) ) + cg.ctfsRoundDuration;
			}
		}
	}
	cg.warmup = atoi( CG_ConfigString( CS_WARMUP ) );
}

/*
=====================
CG_ShaderStateChanged
=====================
*/
void CG_ShaderStateChanged(void) {
	char originalShader[MAX_QPATH];
	char newShader[MAX_QPATH];
	char timeOffset[16];
	const char *o;
	char *n,*t;

	o = CG_ConfigString( CS_SHADERSTATE );
	while (o && *o) {
		n = strstr(o, "=");
		if (n && *n) {
			strncpy(originalShader, o, n-o);
			originalShader[n-o] = 0;
			n++;
			t = strstr(n, ":");
			if (t && *t) {
				strncpy(newShader, n, t-n);
				newShader[t-n] = 0;
			} else {
				break;
			}
			t++;
			o = strstr(t, "@");
			if (o) {
				strncpy(timeOffset, t, o-t);
				timeOffset[o-t] = 0;
				o++;
				trap_R_RemapShader( originalShader, newShader, timeOffset );
			}
		} else {
			break;
		}
	}
}

static void CG_PauseGame( void ) {
	if ( cgs.loadingStage > 2 ) {
		trap_S_StartLocalSound( cgs.media.wearOffSound, CHAN_AUTO );
	}
	cg.paused = 1;
	cg.pauseResumeTime = cg.time;
}

static void CG_PauseCountdown( void ) {
	if ( cgs.loadingStage > 2 ) {
		trap_S_StartLocalSound( cgs.media.wearOffSound, CHAN_AUTO );
	}
	cg.paused = 2;
	cg.pauseResumeTime = cg.time + 5000;
}

static void CG_UnpauseGame( void ) {
	cg.paused = 0;
}

void CG_ParsePaused( void ) {
	int val = atoi( CG_ConfigString( CS_PAUSED ) );

	if ( val == 2 ) {
		CG_PauseCountdown();
	}
	if ( val == 1 ) {
		CG_PauseGame();
	}
	if ( val == 0 ) {
		CG_UnpauseGame();
	}
}

void CG_ParseMatchMode( void ) {
	int val = atoi( CG_ConfigString( CS_MATCHMODE ) );
	if ( cgs.loadingStage > 2 ) {
		trap_S_StartLocalSound( cgs.media.wearOffSound, CHAN_AUTO );
	}
	cg.matchMode = val;
	if ( val == 3 ) {
		cg.showScores = qfalse;
	}
}

void CG_ParseLockedTeams( void ) {
	int val = atoi( CG_ConfigString( CS_LOCKEDTEAMS ) );
	if ( cgs.loadingStage > 2 ) {
		trap_S_StartLocalSound( cgs.media.wearOffSound, CHAN_AUTO );
	}
	if ( val ) {
		cg.lockedTeams = qtrue;
	} else {
		cg.lockedTeams = qfalse;
	}
}

void CG_ParseCoaching( void ) {
	int val = atoi( CG_ConfigString( CS_COACHING ) );
	if ( cgs.loadingStage > 2 ) {
		trap_S_StartLocalSound( cgs.media.wearOffSound, CHAN_AUTO );
	}
	if ( val ) {
		cg.coaching = qtrue;
	} else {
		cg.coaching = qfalse;
	}
}

/*
================
CG_ConfigStringModified

================
*/
static void CG_ConfigStringModified( void ) {
	const char	*str;
	int		num;

	num = atoi( CG_Argv( 1 ) );

	// get the gamestate from the client system, which will have the
	// new configstring already integrated
	trap_GetGameState( &cgs.gameState );

	// look up the individual string that was modified
	str = CG_ConfigString( num );

	// do something with it if necessary
	if ( num == CS_MUSIC ) {
		CG_StartMusic();
	} else if ( num == CS_SERVERINFO ) {
		CG_ParseServerinfo();
	} else if ( num == CS_WARMUP ) {
		CG_ParseWarmup();
	} else if ( num == CS_SCORES1 ) {
		cgs.scores1 = atoi( str );
	} else if ( num == CS_SCORES2 ) {
		cgs.scores2 = atoi( str );
	} else if ( num == CS_TIMER ) {
		const char *tinfo = CG_ConfigString( CS_TIMER );
		if ( strlen( tinfo ) <= 0 ) {
			cg.ctfsRoundEndTime = 0;
			cg.ctfsRoundDuration = 0;
		} else {
			cg.ctfsRoundDuration = 1000 * atoi( Info_ValueForKey( tinfo, "duration" ) );
			cg.ctfsRoundEndTime = atoi( Info_ValueForKey( tinfo, "start" ) ) + cg.ctfsRoundDuration;
		}
	} else if ( num == CS_LEVEL_START_TIME ) {
		cgs.levelStartTime = atoi( str );
	} else if ( num == CS_VOTE_TIME ) {
		cgs.voteTime = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_YES ) {
		cgs.voteYes = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_NO ) {
		cgs.voteNo = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_STRING ) {
		Q_strncpyz( cgs.voteString, str, sizeof( cgs.voteString ) );
#ifdef MISSIONPACK
		trap_S_StartLocalSound( cgs.media.voteNow, CHAN_ANNOUNCER );
#endif //MISSIONPACK
	} else if ( num >= CS_TEAMVOTE_TIME && num <= CS_TEAMVOTE_TIME + 1) {
		cgs.teamVoteTime[num-CS_TEAMVOTE_TIME] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_TIME] = qtrue;
	} else if ( num >= CS_TEAMVOTE_YES && num <= CS_TEAMVOTE_YES + 1) {
		cgs.teamVoteYes[num-CS_TEAMVOTE_YES] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_YES] = qtrue;
	} else if ( num >= CS_TEAMVOTE_NO && num <= CS_TEAMVOTE_NO + 1) {
		cgs.teamVoteNo[num-CS_TEAMVOTE_NO] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_NO] = qtrue;
	} else if ( num >= CS_TEAMVOTE_STRING && num <= CS_TEAMVOTE_STRING + 1) {
		Q_strncpyz( cgs.teamVoteString[num-CS_TEAMVOTE_STRING], str, sizeof( cgs.teamVoteString ) );
#ifdef MISSIONPACK
		trap_S_StartLocalSound( cgs.media.voteNow, CHAN_ANNOUNCER );
#endif
	} else if ( num == CS_INTERMISSION ) {
		cg.intermissionStarted = atoi( str );
		if ( cg.intermissionStarted == 1 || cg.intermissionStarted == 3 ) {
			trap_S_StartLocalSound( cgs.media.gongSound, CHAN_ANNOUNCER );
		}
		if ( cg.intermissionStarted == 2 ) {
		}
	} else if ( num >= CS_MODELS && num < CS_MODELS+MAX_MODELS ) {
		cgs.gameModels[ num-CS_MODELS ] = trap_R_RegisterModel( str );
	} else if ( num >= CS_SOUNDS && num < CS_SOUNDS+MAX_SOUNDS ) {
		if ( str[0] != '*' ) {	// player specific sounds don't register here
			cgs.gameSounds[ num-CS_SOUNDS] = trap_S_RegisterSound( str, qfalse );
		}
	} else if ( num >= CS_PLAYERS && num < CS_PLAYERS+MAX_CLIENTS ) {
		int cnum = num - CS_PLAYERS;
		if ( cg_forceModel.integer && cnum == cg.clientNum ) {
			cg.forceModelReloadTime = cg.time + 500;
		}
		CG_NewClientInfo( cnum );
		CG_BuildSpectatorString();
	} else if ( num == CS_FLAGSTATUS ) {
		if ( BG_IsFlagGametype( cgs.gametype ) ) {
			CG_ParseFlagStatus();
		}
	} else if ( num == CS_SHADERSTATE ) {
		CG_ShaderStateChanged();
	} else if ( num == CS_PAUSED ) {
		CG_ParsePaused();
	} else if ( num == CS_MATCHMODE ) {
		CG_ParseMatchMode();
	} else if ( num == CS_LOCKEDTEAMS ) {
		CG_ParseLockedTeams();
	} else if ( num == CS_COACHING ) {
		CG_ParseCoaching();
	} else if ( num == CS_CTFSINFO ) {
		CG_ParseCTFSInfo();
	} else if ( num >= CS_PORTALS && num < CS_PORTALS + MAX_PORTALS ) {
		CG_ParsePortalInfo( num - CS_PORTALS );
	}
		
}


/*
=======================
CG_AddToTeamChat

=======================
*/
static void CG_AddToTeamChat( const char *str ) {
	int len;
	char *p, *ls;
	int lastcolor;
	int chatHeight;

	if (cg_teamChatHeight.integer < TEAMCHAT_HEIGHT) {
		chatHeight = cg_teamChatHeight.integer;
	} else {
		chatHeight = TEAMCHAT_HEIGHT;
	}

	if (chatHeight <= 0 || cg_teamChatTime.integer <= 0) {
		// team chat disabled, dump into normal chat
		cgs.teamChatPos = cgs.teamLastChatPos = 0;
		return;
	}

	len = 0;

	p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
	*p = 0;

	lastcolor = '7';

	ls = NULL;
	while (*str) {
		if (len > TEAMCHAT_WIDTH - 1) {
			if (ls) {
				str -= (p - ls);
				str++;
				p -= (p - ls);
			}
			*p = 0;

			cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;

			cgs.teamChatPos++;
			p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
			*p = 0;
			*p++ = Q_COLOR_ESCAPE;
			*p++ = lastcolor;
			len = 0;
			ls = NULL;
		}

		if ( Q_IsColorString( str ) ) {
			*p++ = *str++;
			lastcolor = *str;
			*p++ = *str++;
			continue;
		}
		if (*str == ' ') {
			ls = p;
		}
		*p++ = *str++;
		len++;
	}
	*p = 0;

	cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;
	cgs.teamChatPos++;

	if (cgs.teamChatPos - cgs.teamLastChatPos > chatHeight)
		cgs.teamLastChatPos = cgs.teamChatPos - chatHeight;
}

/*
===============
CG_MapRestart

The server has issued a map_restart, so the next snapshot
is completely new and should not be interpolated to.

A tournement restart will clear everything, but doesn't
require a reload of all the media
===============
*/
static void CG_MapRestart( void ) {
	if ( cg_showmiss.integer ) {
		CG_Printf( "CG_MapRestart\n" );
	}

	CG_InitLocalEntities();
	CG_InitMarkPolys();
#ifdef MISSIONPACK
	CG_ClearParticles ();
#endif

	// make sure the "3 frags left" warnings play again
	cg.fraglimitWarnings = 0;

	cg.timelimitWarnings = 0;

	cg.intermissionStarted = qfalse;

	cgs.voteTime = 0;

	cg.mapRestart = qtrue;

	memset( &cg.predictedPlayerState, 0, sizeof( cg.predictedPlayerState ) );

	CG_StartMusic();

	if ( cgs.gametype == GT_PORTAL ) {
		CG_InitPortalRemaps();
	}

	trap_S_ClearLoopingSounds(qtrue);

	// we really should clear more parts of cg here and stop sounds

	// play the "fight" sound if this is a restart without warmup
	if ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
		return;
	}
	if ( cg.warmup == 0 ) {
		trap_S_StartLocalSound( cgs.media.countFightSound, CHAN_ANNOUNCER );
		CG_CenterPrint( "FIGHT!", 120, GIANTCHAR_WIDTH*2 );
	}
#ifdef MISSIONPACK
	if (cg_singlePlayerActive.integer) {
		trap_Cvar_Set("ui_matchStartTime", va("%i", cg.time));
		if (cg_recordSPDemo.integer && cg_recordSPDemoName.string && *cg_recordSPDemoName.string) {
			trap_SendConsoleCommand(va("set g_synchronousclients 1 ; record %s \n", cg_recordSPDemoName.string));
		}
	}
	trap_Cvar_Set("cg_thirdPerson", "0");
#endif
}

#define MAX_VOICEFILESIZE	16384
#define MAX_VOICEFILES		8
#define MAX_VOICECHATS		96
#define MAX_VOICESOUNDS		96
#define MAX_CHATSIZE		64
#define MAX_HEADMODELS		64

typedef struct voiceChat_s
{
	char id[64];
	int numSounds;
	sfxHandle_t sounds[MAX_VOICESOUNDS];
	char chats[MAX_VOICESOUNDS][MAX_CHATSIZE];
} voiceChat_t;

typedef struct voiceChatList_s
{
	char name[64];
	int gender;
	int numVoiceChats;
	voiceChat_t voiceChats[MAX_VOICECHATS];
} voiceChatList_t;

typedef struct headModelVoiceChat_s
{
	char headmodel[64];
	int voiceChatNum;
} headModelVoiceChat_t;

voiceChatList_t voiceChatLists[MAX_VOICEFILES];
headModelVoiceChat_t headModelVoiceChat[MAX_HEADMODELS];

/*
=================
CG_ParseVoiceChats
=================
*/
int CG_ParseVoiceChats( const char *filename, voiceChatList_t *voiceChatList, int maxVoiceChats ) {
	int	len, i;
	fileHandle_t f;
	char buf[MAX_VOICEFILESIZE];
	char **p, *ptr;
	char *token;
	voiceChat_t *voiceChats;
	qboolean compress;

	compress = qtrue;
	if (cg_buildScript.integer) {
		compress = qfalse;
	}

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		trap_Print( va( S_COLOR_RED "voice chat file not found: %s\n", filename ) );
		return qfalse;
	}
	if ( len >= MAX_VOICEFILESIZE ) {
		trap_Print( va( S_COLOR_RED "voice chat file too large: %s is %i, max allowed is %i", filename, len, MAX_VOICEFILESIZE ) );
		trap_FS_FCloseFile( f );
		return qfalse;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	ptr = buf;
	p = &ptr;

	Com_sprintf(voiceChatList->name, sizeof(voiceChatList->name), "%s", filename);
	voiceChats = voiceChatList->voiceChats;
	for ( i = 0; i < maxVoiceChats; i++ ) {
		voiceChats[i].id[0] = 0;
	}
	token = COM_ParseExt(p, qtrue);
	if (!token || token[0] == 0) {
		return qtrue;
	}
	if (!Q_stricmp(token, "female")) {
		voiceChatList->gender = GENDER_FEMALE;
	}
	else if (!Q_stricmp(token, "male")) {
		voiceChatList->gender = GENDER_MALE;
	}
	else if (!Q_stricmp(token, "neuter")) {
		voiceChatList->gender = GENDER_NEUTER;
	}
	else {
		trap_Print( va( S_COLOR_RED "expected gender not found in voice chat file: %s\n", filename ) );
		return qfalse;
	}

	voiceChatList->numVoiceChats = 0;
	while ( 1 ) {
		token = COM_ParseExt(p, qtrue);
		if (!token || token[0] == 0) {
			return qtrue;
		}
		Com_sprintf(voiceChats[voiceChatList->numVoiceChats].id, sizeof( voiceChats[voiceChatList->numVoiceChats].id ), "%s", token);
		token = COM_ParseExt(p, qtrue);
		if (Q_stricmp(token, "{")) {
			trap_Print( va( S_COLOR_RED "expected { found %s in voice chat file: %s\n", token, filename ) );
			return qfalse;
		}
		voiceChats[voiceChatList->numVoiceChats].numSounds = 0;
		while(1) {
			token = COM_ParseExt(p, qtrue);
			if (!token || token[0] == 0) {
				return qtrue;
			}
			if (!Q_stricmp(token, "}"))
				break;
			voiceChats[voiceChatList->numVoiceChats].sounds[voiceChats[voiceChatList->numVoiceChats].numSounds] = trap_S_RegisterSound( token, compress );
			token = COM_ParseExt(p, qtrue);
			if (!token || token[0] == 0) {
				return qtrue;
			}
			Com_sprintf(voiceChats[voiceChatList->numVoiceChats].chats[
							voiceChats[voiceChatList->numVoiceChats].numSounds], MAX_CHATSIZE, "%s", token);
			voiceChats[voiceChatList->numVoiceChats].numSounds++;
			if (voiceChats[voiceChatList->numVoiceChats].numSounds >= MAX_VOICESOUNDS)
				break;
		}
		voiceChatList->numVoiceChats++;
		if (voiceChatList->numVoiceChats >= maxVoiceChats)
			return qtrue;
	}
	return qtrue;
}

/*
=================
CG_LoadVoiceChats
=================
*/
void CG_LoadVoiceChats( void ) {
	CG_ParseVoiceChats( "scripts/male.voice", &voiceChatLists[0], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/female.voice", &voiceChatLists[1], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/default.voice", &voiceChatLists[2], MAX_VOICECHATS );
}

/*
=================
CG_HeadModelVoiceChats
=================
*/
int CG_HeadModelVoiceChats( char *filename ) {
	int	len, i;
	fileHandle_t f;
	char buf[MAX_VOICEFILESIZE];
	char **p, *ptr;
	char *token;

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		trap_Print( va( "voice chat file not found: %s\n", filename ) );
		return -1;
	}
	if ( len >= MAX_VOICEFILESIZE ) {
		trap_Print( va( S_COLOR_RED "voice chat file too large: %s is %i, max allowed is %i", filename, len, MAX_VOICEFILESIZE ) );
		trap_FS_FCloseFile( f );
		return -1;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	ptr = buf;
	p = &ptr;

	token = COM_ParseExt(p, qtrue);
	if (!token || token[0] == 0) {
		return -1;
	}

	for ( i = 0; i < MAX_VOICEFILES; i++ ) {
		if ( !Q_stricmp(token, voiceChatLists[i].name) ) {
			return i;
		}
	}

	//FIXME: maybe try to load the .voice file which name is stored in token?

	return -1;
}


/*
=================
CG_GetVoiceChat
=================
*/
int CG_GetVoiceChat( voiceChatList_t *voiceChatList, const char *id, sfxHandle_t *snd, char **chat) {
	int i, rnd;

	for ( i = 0; i < voiceChatList->numVoiceChats; i++ ) {
		if ( !Q_stricmp( id, voiceChatList->voiceChats[i].id ) ) {
			rnd = random() * voiceChatList->voiceChats[i].numSounds;
			*snd = voiceChatList->voiceChats[i].sounds[rnd];
			*chat = voiceChatList->voiceChats[i].chats[rnd];
			return qtrue;
		}
	}
	return qfalse;
}

/*
=================
CG_VoiceChatListForClient
=================
*/
voiceChatList_t *CG_VoiceChatListForClient( int clientNum ) {
	clientInfo_t *ci;
	int voiceChatNum, i, j, k, gender;
	char filename[128], *headModelName;

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}
	ci = &cgs.clientinfo[ clientNum ];

	if ( cg_forceVoice.integer >= 1 && cg_forceVoice.integer <= 3 ) {
		return &voiceChatLists[ cg_forceVoice.integer - 1 ];
	}

	if ( ci->voiceType >= 1 && ci->voiceType <= 3 ) {
		return &voiceChatLists[ ci->voiceType - 1 ];
	}

	return &voiceChatLists[ ci->gender ];

	return &voiceChatLists[0];

	headModelName = ci->headModelName;
	if ( headModelName[0] == '*' ) {
		headModelName++;
	}
	// find the voice file for the head model the client uses
	for ( i = 0; i < MAX_HEADMODELS; i++ ) {
		if ( !Q_stricmp( headModelVoiceChat[i].headmodel, headModelName ) ) {
			break;
		}
	}
	if ( i < MAX_HEADMODELS ) {
		return &voiceChatLists[headModelVoiceChat[i].voiceChatNum];
	}
	// find a <headmodelname>.vc file
	for ( i = 0; i < MAX_HEADMODELS; i++ ) {
		if ( !strlen( headModelVoiceChat[i].headmodel ) ) {
			Com_sprintf( filename, sizeof( filename ), "scripts/%s.vc", headModelName );
			voiceChatNum = CG_HeadModelVoiceChats( filename );
			if ( voiceChatNum == -1 ) {
				break;
			}
			Com_sprintf( headModelVoiceChat[i].headmodel, sizeof( headModelVoiceChat[i].headmodel ), "%s", headModelName );
			headModelVoiceChat[i].voiceChatNum = voiceChatNum;
			return &voiceChatLists[headModelVoiceChat[i].voiceChatNum];
		}
	}
	gender = ci->gender;
	for ( k = 0; k < 2; k++ ) {
		// just pick the first with the right gender
		for ( i = 0; i < MAX_VOICEFILES; i++ ) {
			if ( strlen( voiceChatLists[i].name ) ) {
				if ( voiceChatLists[i].gender == gender ) {
					// store this head model with voice chat for future reference
					for ( j = 0; j < MAX_HEADMODELS; j++ ) {
						if ( !strlen( headModelVoiceChat[j].headmodel ) ) {
							Com_sprintf( headModelVoiceChat[j].headmodel, sizeof( headModelVoiceChat[j].headmodel ), "%s", headModelName );
							headModelVoiceChat[j].voiceChatNum = i;
							break;
						}
					}
					return &voiceChatLists[i];
				}
			}
		}
		// fall back to male gender because we don't have neuter in the mission pack
		if ( gender == GENDER_MALE ) {
			break;
		}
		gender = GENDER_MALE;
	}
	// store this head model with voice chat for future reference
	for ( j = 0; j < MAX_HEADMODELS; j++ ) {
		if ( !strlen( headModelVoiceChat[j].headmodel ) ) {
			Com_sprintf( headModelVoiceChat[j].headmodel, sizeof( headModelVoiceChat[j].headmodel ), "%s", headModelName );
			headModelVoiceChat[j].voiceChatNum = 0;
			break;
		}
	}
	// just return the first voice chat list
	return &voiceChatLists[0];
}

#define MAX_VOICECHATBUFFER		32

typedef struct bufferedVoiceChat_s
{
	int clientNum;
	sfxHandle_t snd;
	int voiceOnly;
	char cmd[MAX_SAY_TEXT];
	char message[MAX_SAY_TEXT];
} bufferedVoiceChat_t;

bufferedVoiceChat_t voiceChatBuffer[MAX_VOICECHATBUFFER];
int voiceChatBufferIn;
int voiceChatBufferOut;
int voiceChatTime;

/*
=================
CG_PlayVoiceChat
=================
*/
void CG_PlayVoiceChat( bufferedVoiceChat_t *vchat ) {
	if ( !cg_noVoiceChats.integer ) {
		clientInfo_t *ci = &cgs.clientinfo[vchat->clientNum];
		if ( ci ) {
			ci->radioSpriteTime = cg.time + 2500;
		}
		trap_S_StartLocalSound( vchat->snd, CHAN_VOICE );
	}
	if ( !vchat->voiceOnly && !cg_noVoiceText.integer ) {
		CG_AddToTeamChat( vchat->message );
		CG_Printf( "%s\n", vchat->message );
	}
	voiceChatBuffer[voiceChatBufferOut].snd = 0;
}

void CG_PlayBufferedVoiceChats( void ) {
	if ( voiceChatTime < cg.time ) {
		if ( voiceChatBufferOut != voiceChatBufferIn && voiceChatBuffer[voiceChatBufferOut].snd ) {
			CG_PlayVoiceChat( &voiceChatBuffer[voiceChatBufferOut] );
			voiceChatBufferOut = ( voiceChatBufferOut + 1 ) % MAX_VOICECHATBUFFER;
			voiceChatTime = cg.time + 1000;
		}
	}
}

void CG_AddBufferedVoiceChat( bufferedVoiceChat_t *vchat ) {
	memcpy( &voiceChatBuffer[voiceChatBufferIn], vchat, sizeof( bufferedVoiceChat_t ) );
	voiceChatBufferIn = ( voiceChatBufferIn + 1 ) % MAX_VOICECHATBUFFER;
	if ( voiceChatBufferIn == voiceChatBufferOut ) {
		CG_PlayVoiceChat( &voiceChatBuffer[voiceChatBufferOut] );
		voiceChatBufferOut++;
	}
}

static void CG_DisplayChampion( const char *name ) {
	cg.portalChampionTime = cg.time + 15000;
	strcpy( cg.portalChampion, name );
}

void CG_VoiceChatLocal( int mode, qboolean voiceOnly, int clientNum, int color, const char *cmd ) {
	char *chat;
	voiceChatList_t *voiceChatList;
	clientInfo_t *ci;
	sfxHandle_t snd;
	bufferedVoiceChat_t vchat;

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}

	if ( cg.radioIgnore[clientNum] ) {
		return;
	}

	ci = &cgs.clientinfo[clientNum];

	cgs.currentVoiceClient = clientNum;
	voiceChatList = CG_VoiceChatListForClient( clientNum );

	if ( CG_GetVoiceChat( voiceChatList, cmd, &snd, &chat ) ) {
		if ( mode == SAY_TEAM || !cg_teamVoiceOnly.integer ) {
			vchat.clientNum = clientNum;
			vchat.snd = snd;
			vchat.voiceOnly = voiceOnly;
			Q_strncpyz( vchat.cmd, cmd, sizeof( vchat.cmd ) );
			if ( mode == SAY_TELL ) {
				Com_sprintf( vchat.message, sizeof( vchat.message ), "[%s]: %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat );
			} else if ( mode == SAY_TEAM ) {
				Com_sprintf( vchat.message, sizeof( vchat.message ), "(%s): %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat );
			} else {
				Com_sprintf( vchat.message, sizeof( vchat.message ), "%s: %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat );
			}
			CG_AddBufferedVoiceChat( &vchat );
		}
	}
}

void CG_VoiceChat( int mode ) {
	const char *cmd;
	int clientNum, color;
	qboolean voiceOnly;

	voiceOnly = atoi( CG_Argv( 1 ) );
	clientNum = atoi( CG_Argv( 2 ) );
	color = atoi( CG_Argv( 3 ) );
	cmd = CG_Argv( 4 );

	if ( cg_noTaunt.integer != 0 ) {
		if ( !strcmp( cmd, VOICECHAT_KILLINSULT ) || !strcmp( cmd, VOICECHAT_TAUNT ) ||
			 !strcmp( cmd, VOICECHAT_DEATHINSULT ) || !strcmp( cmd, VOICECHAT_KILLGAUNTLET ) ||
			 !strcmp( cmd, VOICECHAT_PRAISE ) ) {
			return;
		}
	}

	if ( cg_noTaunt.integer != 0 ) {
		if ( !strcmp( cmd, "yeah" ) || !strcmp( cmd, "haha" ) ||
			 !strcmp( cmd, "yousuck" ) || !strcmp( cmd, "rocketmagnet" ) ||
			 !strcmp( cmd, "nicetry" ) || !strcmp( cmd, "trythatagain" ) ||
			 !strcmp( cmd, "andstayout" ) || !strcmp( cmd, "ikickyourass" ) ||
			 !strcmp( cmd, "allyourbase" ) || !strcmp( cmd, "thatsourflag" ) ) {
			return;
		}
	}

	CG_VoiceChatLocal( mode, voiceOnly, clientNum, color, cmd );
}

/*
=================
CG_RemoveChatEscapeChar
=================
*/
static void CG_RemoveChatEscapeChar( char *text ) {
	int i, l;

	l = 0;
	for ( i = 0; text[i]; i++ ) {
		if (text[i] == '\x19')
			continue;
		text[l++] = text[i];
	}
	text[l] = '\0';
}

/*
=================
CG_ServerCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
static void CG_ServerCommand( void ) {
	const char	*cmd;
	char		text[MAX_SAY_TEXT];

	cmd = CG_Argv(0);

	if ( !cmd[0] ) {
		// server claimed the command
		return;
	}

	if ( !strcmp( cmd, "cp" ) ) {
		CG_CenterPrint( CG_Argv(1), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
		return;
	}

	if ( !strcmp( cmd, "cs" ) ) {
		CG_ConfigStringModified();
		return;
	}

	if ( !strcmp( cmd, "print" ) ) {
		CG_Print( CG_Argv(1) );
#ifdef MISSIONPACK
		cmd = CG_Argv(1);			// yes, this is obviously a hack, but so is the way we hear about
									// votes passing or failing
		if ( !Q_stricmpn( cmd, "vote failed", 11 ) || !Q_stricmpn( cmd, "team vote failed", 16 )) {
			trap_S_StartLocalSound( cgs.media.voteFailed, CHAN_ANNOUNCER );
		} else if ( !Q_stricmpn( cmd, "vote passed", 11 ) || !Q_stricmpn( cmd, "team vote passed", 16 ) ) {
			trap_S_StartLocalSound( cgs.media.votePassed, CHAN_ANNOUNCER );
		}
#endif
		return;
	}

	if ( !strcmp( cmd, "chat" ) ) {
		if ( !cg_teamChatsOnly.integer ) {
			if ( !cg_nochatbeep.integer ) {
				trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
			}
			Q_strncpyz( text, CG_Argv(1), MAX_SAY_TEXT );
			CG_RemoveChatEscapeChar( text );
			CG_Printf( "%s\n", text );
		}
		return;
	}

	if ( !strcmp( cmd, "tchat" ) ) {
		trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
		Q_strncpyz( text, CG_Argv(1), MAX_SAY_TEXT );
		CG_RemoveChatEscapeChar( text );
		CG_AddToTeamChat( text );
		CG_Printf( "%s\n", text );
		return;
	}
	if ( !strcmp( cmd, "vchat" ) ) {
		CG_VoiceChat( SAY_ALL );
		return;
	}

	if ( !strcmp( cmd, "vtchat" ) ) {
		CG_VoiceChat( SAY_TEAM );
		return;
	}

	if ( !strcmp( cmd, "vtell" ) ) {
		CG_VoiceChat( SAY_TELL );
		return;
	}

	if ( !strcmp( cmd, "scores" ) ) {
		if ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) {
			CG_ParseCTFScores();
		} else {
			CG_ParseScores();
		}
		return;
	}

	if ( !strcmp( cmd, "scorestats" ) ) {
		CG_ParseScoreStats();
		return;
	}

	if ( !strcmp( cmd, "highscores1" ) ) {
		CG_ParseHighscores( 1 );
		return;
	}

	if ( !strcmp( cmd, "highscores2" ) ) {
		CG_ParseHighscores( 2 );
		return;
	}

	if ( !strcmp( cmd, "highscores3" ) ) {
		CG_ParseHighscores( 3 );
		return;
	}

	if ( !strcmp( cmd, "motd" ) ) {
		cg.motdStartTime = cg.time + 1500;
		return;
	}

	if ( !strcmp( cmd, "autoradio" ) ) {
		CG_ExecuteEventCommand( CG_Argv( 1 ) );
		return;
	}

	if ( !strcmp( cmd, "screenshot" ) ) {
		if ( !cg.demoPlayback ) {
			CG_AutoScreenshot( atoi( CG_Argv( 1 ) ) );
		}
		return;
	}

	if ( !strcmp( cmd, "record" ) ) {
		if ( !cg.demoPlayback ) {
			CG_AutoRecord( atoi( CG_Argv( 1 ) ) );
		}
		return;
	}

	if ( !strcmp( cmd, "vid_restart" ) ) {
		trap_SendConsoleCommand( "vid_restart" );
		return;
	}

	if ( !strcmp( cmd, "displaychampion" ) ) {
		CG_DisplayChampion( CG_Argv( 1 ) );
		return;
	}

	if ( !strcmp( cmd, "tinfo" ) ) {
		CG_ParseTeamInfo();
		return;
	 }

	if ( !strcmp( cmd, "map_restart" ) ) {
		CG_MapRestart();
		return;
	}

	if ( Q_strncmp( cmd, "remapShader", 11 ) == 0 ) {
		if ( trap_Argc() == 4 ) {
			char shader1[MAX_QPATH];
			char shader2[MAX_QPATH];

			Q_strncpyz( shader1, CG_Argv( 1 ), sizeof( shader1 ) );
			Q_strncpyz( shader2, CG_Argv( 2 ), sizeof( shader2 ) );
			trap_R_RemapShader( shader1, shader2, CG_Argv( 3 ) );
			return;
		}
	}

	// loaddeferred can be both a servercmd and a consolecmd
	if ( !strcmp( cmd, "loaddefered" ) ) {	// FIXME: spelled wrong, but not changing for demo
		CG_LoadDeferredPlayers();
		return;
	}

	// clientLevelShot is sent before taking a special screenshot for
	// the menu system during development
	if ( !strcmp( cmd, "clientLevelShot" ) ) {
		cg.levelShot = qtrue;
		return;
	}

	CG_Printf( "Unknown client game command: %s\n", cmd );
}


/*
====================
CG_ExecuteNewServerCommands

Execute all of the server commands that were received along
with this this snapshot.
====================
*/
void CG_ExecuteNewServerCommands( int latestSequence ) {
	while ( cgs.serverCommandSequence < latestSequence ) {
		if ( trap_GetServerCommand( ++cgs.serverCommandSequence ) ) {
			CG_ServerCommand();
		}
	}
}
