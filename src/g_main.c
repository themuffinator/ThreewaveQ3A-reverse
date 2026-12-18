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

#include "g_local.h"

level_locals_t	level;

typedef struct {
	vmCvar_t	*vmCvar;
	char		*cvarName;
	char		*defaultString;
	int			cvarFlags;
	int			modificationCount;  // for tracking changes
	qboolean	trackChange;	    // track this variable, and announce if changed
  qboolean teamShader;        // track and if changed, update shader state
} cvarTable_t;

gentity_t		g_entities[MAX_GENTITIES];
gclient_t		g_clients[MAX_CLIENTS];
clientStats_t	g_clientStats[MAX_CLIENTS];

// Highscore working table (reloaded per type 1..3)
static qboolean	hsIsNew[10];
static float	hsScore[10];
static char		hsName[10][40];
static char		hsDate[10][12];

static int		effWeaponWeights[16] = {
	0, 0, 15, 15, 25, 40, 20, 100, 25, 20, 16, 0, 0, 0, 0, 0
};

vmCvar_t	g_gametype;
vmCvar_t	g_dmflags;
vmCvar_t	g_fraglimit;
vmCvar_t	g_timelimit;
vmCvar_t	g_capturelimit;
vmCvar_t	g_friendlyFire;
vmCvar_t	g_adminpassword;
vmCvar_t	g_password;
vmCvar_t	g_needpass;
vmCvar_t	g_maxclients;
vmCvar_t	g_maxGameClients;
vmCvar_t	g_dedicated;
vmCvar_t	g_speed;
vmCvar_t	g_gravity;
vmCvar_t	g_cheats;
vmCvar_t	g_knockback;
vmCvar_t	g_quadfactor;
vmCvar_t	g_forcerespawn;
vmCvar_t	g_inactivity;
vmCvar_t	g_debugMove;
vmCvar_t	g_debugDamage;
vmCvar_t	g_debugAlloc;
vmCvar_t	g_weaponRespawn;
vmCvar_t	g_weaponTeamRespawn;
vmCvar_t	g_motd;
vmCvar_t	g_synchronousClients;
vmCvar_t	g_warmup;
vmCvar_t	g_doWarmup;
vmCvar_t	g_restarted;
vmCvar_t	g_log;
vmCvar_t	g_logSync;
vmCvar_t	g_blood;
vmCvar_t	g_podiumDist;
vmCvar_t	g_podiumDrop;
vmCvar_t	g_allowVote;
vmCvar_t	g_teamAutoJoin;
vmCvar_t	g_teamForceBalance;
vmCvar_t	g_banIPs;
vmCvar_t	g_filterBan;
vmCvar_t	g_smoothClients;
vmCvar_t	pmove_fixed;
vmCvar_t	pmove_msec;
vmCvar_t	g_rankings;
vmCvar_t	g_listEntity;
vmCvar_t	p_miniGame;
vmCvar_t	p_voteSeconds;
vmCvar_t	p_randomPortal;
vmCvar_t	p_gametypeVote;
vmCvar_t	p_enablePortal;
vmCvar_t	p_defaultGametype;
vmCvar_t	p_tourneyRounds;
vmCvar_t	p_disableLastPlayedPortals;
vmCvar_t	p_disablePortalList;
vmCvar_t	p_disablePortalTemp;
vmCvar_t	p_gtPortal01;
vmCvar_t	p_gtPortal02;
vmCvar_t	p_gtPortal03;
vmCvar_t	p_gtPortal04;
vmCvar_t	p_gtPortal05;
vmCvar_t	g_pointlimit;
vmCvar_t	g_botQuickRound;
vmCvar_t	g_maxTeamKnockback;
vmCvar_t	g_CTFSswitch;
vmCvar_t	g_roundlimit;
vmCvar_t	g_runerepick;
vmCvar_t	g_weaponRespawnCCTF;
vmCvar_t	g_fixedRunes;
vmCvar_t	g_runes;
vmCvar_t	g_highscores;
vmCvar_t	g_safeFloodProtect;
vmCvar_t	g_specLaggedClients;
vmCvar_t	g_overtime;
vmCvar_t	g_describeServer;
vmCvar_t	g_minPlayersForHighscores;
vmCvar_t	g_minTimeForHighscores;
vmCvar_t	g_instagib;
vmCvar_t	g_keepTeams;
vmCvar_t	g_lithium;
vmCvar_t	g_motdfile;
vmCvar_t	g_reportScores;
vmCvar_t	g_profanity;
vmCvar_t	g_matchMode;
vmCvar_t	g_lockedTeams;
vmCvar_t	g_coaching;
vmCvar_t	g_minNudge;
vmCvar_t	g_maxNudge;
vmCvar_t	g_minPackets;
vmCvar_t	g_maxPackets;
vmCvar_t	g_offhandGrapple;
vmCvar_t	g_ctfs_roundswap;
vmCvar_t	g_ctfsRoundTimeLimit;
vmCvar_t	g_cctfBonusQuadTime;
vmCvar_t	g_cctfNewRunes;
vmCvar_t	g_ctfsFlagHoldForBonus;
vmCvar_t	g_ctfsQuickMatchEnd;
vmCvar_t	g_arenaRoundLimitExit;
vmCvar_t	p_portalMap[64];
vmCvar_t	g_trigger;
vmCvar_t	echo_svfps;
vmCvar_t	echo_version;
vmCvar_t	g_serverData;
#ifdef MISSIONPACK
vmCvar_t	g_obeliskHealth;
vmCvar_t	g_obeliskRegenPeriod;
vmCvar_t	g_obeliskRegenAmount;
vmCvar_t	g_obeliskRespawnDelay;
vmCvar_t	g_cubeTimeout;
vmCvar_t	g_redteam;
vmCvar_t	g_blueteam;
vmCvar_t	g_singlePlayer;
vmCvar_t	g_enableDust;
vmCvar_t	g_enableBreath;
vmCvar_t	g_proxMineTimeout;
#endif

// bk001129 - made static to avoid aliasing
static cvarTable_t		gameCvarTable[] = {
	// don't override the cheat state set by the system
	{ &g_cheats, "sv_cheats", "", 0, 0, qfalse },

	// noset vars
	{ NULL, "gamename", GAMEVERSION , CVAR_SERVERINFO | CVAR_ROM, 0, qfalse  },
	{ NULL, "gamedate", "Mar 30 2004" , CVAR_ROM, 0, qfalse  },
	{ &g_restarted, "g_restarted", "0", CVAR_ROM, 0, qfalse  },
	{ NULL, "sv_mapname", "", CVAR_SERVERINFO | CVAR_ROM, 0, qfalse  },

	// latched vars
	{ &g_gametype, "g_gametype", "0", CVAR_SERVERINFO | CVAR_USERINFO | CVAR_LATCH, 0, qfalse  },

	{ &g_maxclients, "sv_maxclients", "8", CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, 0, qfalse  },
	{ &g_maxGameClients, "g_maxGameClients", "0", CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, 0, qfalse  },

	// change anytime vars
	{ &g_dmflags, "dmflags", "0", CVAR_SERVERINFO | CVAR_ARCHIVE, 0, qtrue  },
	{ &g_fraglimit, "fraglimit", "20", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },
	{ &g_timelimit, "timelimit", "0", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },
	{ &g_capturelimit, "capturelimit", "8", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },

	{ &g_synchronousClients, "g_synchronousClients", "0", CVAR_SYSTEMINFO, 0, qfalse  },

	{ &g_friendlyFire, "g_friendlyFire", "0", CVAR_ARCHIVE, 0, qtrue  },

	{ &g_adminpassword, "g_adminpassword", "", CVAR_ARCHIVE, 0, qfalse },

	{ &g_teamAutoJoin, "g_teamAutoJoin", "0", CVAR_ARCHIVE  },
	{ &g_teamForceBalance, "g_teamForceBalance", "0", CVAR_ARCHIVE  },

	{ &g_warmup, "g_warmup", "20", CVAR_ARCHIVE, 0, qtrue  },
	{ &g_doWarmup, "g_doWarmup", "0", 0, 0, qtrue  },
	{ &g_log, "g_log", "games.log", CVAR_ARCHIVE, 0, qfalse  },
	{ &g_logSync, "g_logSync", "0", CVAR_ARCHIVE, 0, qfalse  },

	{ &g_password, "g_password", "", CVAR_USERINFO, 0, qfalse  },

	{ &g_banIPs, "g_banIPs", "", CVAR_ARCHIVE, 0, qfalse  },
	{ &g_filterBan, "g_filterBan", "1", CVAR_ARCHIVE, 0, qfalse  },

	{ &g_needpass, "g_needpass", "0", CVAR_SERVERINFO | CVAR_ROM, 0, qfalse },

	{ &g_dedicated, "dedicated", "0", 0, 0, qfalse  },

	{ &g_speed, "g_speed", "320", 0, 0, qtrue  },
	{ &g_gravity, "g_gravity", "800", 0, 0, qtrue  },
	{ &g_knockback, "g_knockback", "1000", 0, 0, qtrue  },
	{ &g_quadfactor, "g_quadfactor", "3", 0, 0, qtrue  },
	{ &g_weaponRespawn, "g_weaponrespawn", "5", 0, 0, qtrue  },
	{ &g_weaponTeamRespawn, "g_weaponTeamRespawn", "30", 0, 0, qtrue },
	{ &g_forcerespawn, "g_forcerespawn", "20", 0, 0, qtrue },
	{ &g_inactivity, "g_inactivity", "0", 0, 0, qtrue },
	{ &g_debugMove, "g_debugMove", "0", 0, 0, qfalse },
	{ &g_debugDamage, "g_debugDamage", "0", 0, 0, qfalse },
	{ &g_debugAlloc, "g_debugAlloc", "0", 0, 0, qfalse },
	{ &g_motd, "g_motd", "", 0, 0, qfalse },
	{ &g_blood, "com_blood", "1", 0, 0, qfalse },

	{ &g_podiumDist, "g_podiumDist", "80", 0, 0, qfalse },
	{ &g_podiumDrop, "g_podiumDrop", "70", 0, 0, qfalse },

	{ &g_allowVote, "g_allowVote", "1", CVAR_ARCHIVE, 0, qfalse },
	{ &g_listEntity, "g_listEntity", "0", 0, 0, qfalse },

#ifdef MISSIONPACK
	{ &g_obeliskHealth, "g_obeliskHealth", "2500", 0, 0, qfalse },
	{ &g_obeliskRegenPeriod, "g_obeliskRegenPeriod", "1", 0, 0, qfalse },
	{ &g_obeliskRegenAmount, "g_obeliskRegenAmount", "15", 0, 0, qfalse },
	{ &g_obeliskRespawnDelay, "g_obeliskRespawnDelay", "10", CVAR_SERVERINFO, 0, qfalse },

	{ &g_cubeTimeout, "g_cubeTimeout", "30", 0, 0, qfalse },
	{ &g_redteam, "g_redteam", "Stroggs", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_USERINFO , 0, qtrue, qtrue },
	{ &g_blueteam, "g_blueteam", "Pagans", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_USERINFO , 0, qtrue, qtrue  },
	{ &g_singlePlayer, "ui_singlePlayerActive", "", 0, 0, qfalse, qfalse  },

	{ &g_enableDust, "g_enableDust", "0", CVAR_SERVERINFO, 0, qtrue, qfalse },
	{ &g_enableBreath, "g_enableBreath", "0", CVAR_SERVERINFO, 0, qtrue, qfalse },
	{ &g_proxMineTimeout, "g_proxMineTimeout", "20000", 0, 0, qfalse },
#endif
	{ &p_miniGame, "p_miniGame", "0", CVAR_TEMP | CVAR_ROM, 0, qfalse },
	{ &p_voteSeconds, "p_voteSeconds", "60", CVAR_LATCH, 0, qfalse },
	{ &p_randomPortal, "p_randomPortal", "1", CVAR_LATCH, 0, qfalse },
	{ &p_gametypeVote, "p_gametypeVote", "1", CVAR_LATCH, 0, qfalse },
	{ &p_enablePortal, "p_enablePortal", "1", CVAR_ARCHIVE | CVAR_SERVERINFO, 0, qfalse },
	{ &p_defaultGametype, "p_defaultGametype", "4", 0, 0, qfalse },
	{ &p_tourneyRounds, "p_tourneyRounds", "1", CVAR_LATCH, 0, qfalse },
	{ &p_disableLastPlayedPortals, "p_disableLastPlayedPortals", "4", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &p_disablePortalList, "p_disablePortalList", "", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_disablePortalTemp, "p_disablePortalTemp", "", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_gtPortal01, "p_gtPortal01", "-1", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_gtPortal02, "p_gtPortal02", "-1", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_gtPortal03, "p_gtPortal03", "-1", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_gtPortal04, "p_gtPortal04", "-1", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_gtPortal05, "p_gtPortal05", "-1", CVAR_TEMP | CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[0], "p_portalMap01", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[1], "p_portalMap02", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[2], "p_portalMap03", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[3], "p_portalMap04", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[4], "p_portalMap05", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[5], "p_portalMap06", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[6], "p_portalMap07", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[7], "p_portalMap08", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[8], "p_portalMap09", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[9], "p_portalMap10", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[10], "p_portalMap11", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[11], "p_portalMap12", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[12], "p_portalMap13", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[13], "p_portalMap14", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[14], "p_portalMap15", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[15], "p_portalMap16", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[16], "p_portalMap17", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[17], "p_portalMap18", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[18], "p_portalMap19", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[19], "p_portalMap20", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[20], "p_portalMap21", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[21], "p_portalMap22", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[22], "p_portalMap23", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[23], "p_portalMap24", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[24], "p_portalMap25", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[25], "p_portalMap26", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[26], "p_portalMap27", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[27], "p_portalMap28", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[28], "p_portalMap29", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[29], "p_portalMap30", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[30], "p_portalMap31", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[31], "p_portalMap32", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[32], "p_portalMap33", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[33], "p_portalMap34", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[34], "p_portalMap35", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[35], "p_portalMap36", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[36], "p_portalMap37", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[37], "p_portalMap38", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[38], "p_portalMap39", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[39], "p_portalMap40", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[40], "p_portalMap41", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[41], "p_portalMap42", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[42], "p_portalMap43", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[43], "p_portalMap44", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[44], "p_portalMap45", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[45], "p_portalMap46", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[46], "p_portalMap47", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[47], "p_portalMap48", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[48], "p_portalMap49", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[49], "p_portalMap50", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[50], "p_portalMap51", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[51], "p_portalMap52", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[52], "p_portalMap53", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[53], "p_portalMap54", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[54], "p_portalMap55", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[55], "p_portalMap56", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[56], "p_portalMap57", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[57], "p_portalMap58", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[58], "p_portalMap59", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[59], "p_portalMap60", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[60], "p_portalMap61", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[61], "p_portalMap62", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[62], "p_portalMap63", "", CVAR_LATCH, 0, qfalse },
	{ &p_portalMap[63], "p_portalMap64", "", CVAR_LATCH, 0, qfalse },
	{ &g_trigger, "trigger", "0", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ NULL, "Score_red", "", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ NULL, "Score_blue", "", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ NULL, "Players_red", "", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ NULL, "Players_blue", "", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ NULL, "Score_time", "", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ &echo_svfps, "echo_svfps", "0", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ &echo_version, "echo_version", "0", CVAR_TEMP | CVAR_ROM | CVAR_SERVERINFO, 0, qfalse },
	{ &g_serverData, "g_serverData", "", CVAR_ROM | CVAR_SERVERINFO, 0, qtrue },
	{ NULL, "arenaselected", "0", CVAR_TEMP, 0, qfalse },
	{ &g_smoothClients, "g_smoothClients", "1", 0, 0, qfalse},
	{ &pmove_fixed, "pmove_fixed", "0", CVAR_SYSTEMINFO, 0, qfalse},
	{ &pmove_msec, "pmove_msec", "8", CVAR_SYSTEMINFO, 0, qfalse},
	{ &g_pointlimit, "g_pointlimit", "15", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_NORESTART, 0, qtrue },
	{ &g_botQuickRound, "g_botQuickRound", "0", 0, 0, qfalse },
	{ &g_maxTeamKnockback, "g_maxTeamKnockback", "5", 0, 1, qfalse },
	{ &g_CTFSswitch, "g_CTFSswitch", "0", 0, 1, qfalse },
	{ &g_roundlimit, "g_roundlimit", "5", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_NORESTART, 0, qtrue },
	{ &g_runerepick, "g_runerepick", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_weaponRespawnCCTF, "g_weaponRespawnCCTF", "0", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_fixedRunes, "g_fixedRunes", "0", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_runes, "g_runes", "1", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_highscores, "g_highscores", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_safeFloodProtect, "g_safeFloodProtect", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_specLaggedClients, "g_specLaggedClients", "10", CVAR_ARCHIVE, 0, qtrue },
	{ &g_overtime, "g_overtime", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_describeServer, "g_describeServer", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_minPlayersForHighscores, "g_minPlayersForHighscores", "4", CVAR_ARCHIVE, 0, qtrue },
	{ &g_minTimeForHighscores, "g_minTimeForHighscores", "3", CVAR_ARCHIVE, 0, qtrue },
	{ &g_instagib, "g_instagib", "0", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_keepTeams, "g_keepTeams", "2", CVAR_ARCHIVE, 0, qtrue },
	{ &g_lithium, "g_lithium", "1", CVAR_ARCHIVE | CVAR_USERINFO | CVAR_SERVERINFO | CVAR_LATCH, 0, qtrue },
	{ &g_motdfile, "g_motdfile", "motd.txt", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_reportScores, "g_reportScores", "0", CVAR_ARCHIVE | CVAR_LATCH, 0, qtrue },
	{ &g_profanity, "g_profanity", "1", CVAR_ARCHIVE, 0, qtrue },
	{ &g_matchMode, "g_matchMode", "0", CVAR_TEMP, 0, qfalse },
	{ &g_lockedTeams, "g_lockedTeams", "0", CVAR_TEMP, 0, qfalse },
	{ &g_coaching, "g_coaching", "0", CVAR_TEMP, 0, qfalse },
	{ &g_minNudge, "g_minNudge", "-50", CVAR_ARCHIVE | CVAR_SERVERINFO, 0, qfalse },
	{ &g_maxNudge, "g_maxNudge", "50", CVAR_ARCHIVE | CVAR_SERVERINFO, 0, qfalse },
	{ &g_minPackets, "g_minPackets", "30", CVAR_ARCHIVE | CVAR_SERVERINFO, 0, qfalse },
	{ &g_maxPackets, "g_maxPackets", "100", CVAR_ARCHIVE | CVAR_SERVERINFO, 0, qfalse },
	{ &g_offhandGrapple, "g_offhandGrapple", "0", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_LATCH, 0, qfalse },
	{ &g_ctfs_roundswap, "g_ctfs_roundswap", "1", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_ctfsRoundTimeLimit, "g_ctfsRoundTimeLimit", "150", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_cctfBonusQuadTime, "g_cctfBonusQuadTime", "120", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_cctfNewRunes, "g_cctfNewRunes", "1", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_ctfsFlagHoldForBonus, "g_ctfsFlagHoldForBonus", "10", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_ctfsQuickMatchEnd, "g_ctfsQuickMatchEnd", "1", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },
	{ &g_arenaRoundLimitExit, "g_arenaRoundLimitExit", "0", CVAR_ARCHIVE | CVAR_LATCH, 0, qfalse },

	{ &g_rankings, "g_rankings", "0", 0, 0, qfalse}

};

// bk001129 - made static to avoid aliasing
static int gameCvarTableSize = sizeof( gameCvarTable ) / sizeof( gameCvarTable[0] );

void G_InitGame( int levelTime, int randomSeed, int restart );
void G_RunFrame( int levelTime );
void G_ShutdownGame( int restart );
void CheckExitRules( void );
void LogExit( const char *string );


/*
================
vmMain

This is the only way control passes into the module.
This must be the very first function compiled into the .q3vm file
================
*/
int vmMain( int command, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, int arg11  ) {
	switch ( command ) {
	case GAME_INIT:
		G_InitGame( arg0, arg1, arg2 );
		return 0;
	case GAME_SHUTDOWN:
		G_ShutdownGame( arg0 );
		return 0;
	case GAME_CLIENT_CONNECT:
		return (int)ClientConnect( arg0, arg1, arg2 );
	case GAME_CLIENT_THINK:
		ClientThink( arg0 );
		return 0;
	case GAME_CLIENT_USERINFO_CHANGED:
		ClientUserinfoChanged( arg0 );
		return 0;
	case GAME_CLIENT_DISCONNECT:
		ClientDisconnect( arg0 );
		return 0;
	case GAME_CLIENT_BEGIN:
		ClientBegin( arg0 );
		return 0;
	case GAME_CLIENT_COMMAND:
		ClientCommand( arg0 );
		return 0;
	case GAME_RUN_FRAME:
		G_RunFrame( arg0 );
		return 0;
	case GAME_CONSOLE_COMMAND:
		return ConsoleCommand();
	case BOTAI_START_FRAME:
		return BotAIStartFrame( arg0 );
	}

	return -1;
}

/*
=================
G_SetServerData
=================
*/
static void G_SetServerData( void ) {
	char		buf[MAX_STRING_CHARS] = "";
	vmCvar_t	*gtCvars[5] = { &p_gtPortal01, &p_gtPortal02, &p_gtPortal03, &p_gtPortal04, &p_gtPortal05 };
	int			i;

	if ( p_enablePortal.integer ) {
		strcat( buf, va( "P0%i ", p_enablePortal.integer ) );
	}

	if ( p_gametypeVote.integer && p_enablePortal.integer ) {
		for ( i = 0; i < 5; i++ ) {
			int gt = gtCvars[i]->integer;
			if ( gt == -1 ) {
				continue;
			}
			gt &= 255;
			if ( gt >= 10 ) {
				strcat( buf, va( "G%i ", gt ) );
			} else {
				strcat( buf, va( "G0%i ", gt ) );
			}
		}
	} else if ( p_enablePortal.integer && !p_gametypeVote.integer ) {
		if ( p_enablePortal.integer >= 10 ) {
			strcat( buf, va( "G%i ", p_defaultGametype.integer ) );
		} else {
			strcat( buf, va( "G0%i ", p_defaultGametype.integer ) );
		}
	} else {
		if ( g_gametype.integer >= 10 ) {
			strcat( buf, va( "G%i ", g_gametype.integer ) );
		} else {
			strcat( buf, va( "G0%i ", g_gametype.integer ) );
		}
	}

	trap_Cvar_Set( "g_serverData", buf );
}

/*
=================
G_LoadMotdFile
=================
*/
static void G_LoadMotdFile( void ) {
	fileHandle_t	f;
	int				len;

	memset( level.motdText, 0, sizeof( level.motdText ) );
	len = trap_FS_FOpenFile( g_motdfile.string, &f, FS_READ );
	if ( len < 0 || !f ) {
		return;
	}
	if ( len > (int)sizeof( level.motdText ) - 1 ) {
		len = sizeof( level.motdText ) - 1;
	}
	trap_FS_Read( level.motdText, len, f );
	level.motdText[len] = '\0';
	trap_FS_FCloseFile( f );
}

/*
=================
G_ClientEfficiency
=================
*/
float G_ClientEfficiency( gclient_t *cl ) {
	int			i;
	float		eff = 0.0f;
	int			term;

	if ( !cl ) {
		return 0.0f;
	}
	if ( level.time - cl->pers.enterTime < 30000 ) {
		return 0.0f;
	}

	if ( level.time < cl->stats->efficiencyTime && !level.intermissiontime ) {
		return cl->stats->efficiency;
	}

	for ( i = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( i == WP_GAUNTLET || i == WP_BFG || i == WP_GRAPPLING_HOOK ) {
			continue;
		}
		if ( cl->stats->weaponShots[i] < 10 ) {
			continue;
		}
		eff += ( (float)cl->stats->weaponHits[i] / (float)cl->stats->weaponShots[i] ) * (float)effWeaponWeights[i];
	}

	if ( cl->stats->damageGiven + cl->stats->damageTaken >= 1000 ) {
		term = (int)( 150.0f * ( (float)cl->stats->damageGiven / (float)( cl->stats->damageGiven + cl->stats->damageTaken ) ) );
		if ( term > 0 ) {
			eff += (float)term;
		}
	}

	if ( cl->stats->frags + cl->stats->deaths >= 5 ) {
		term = (int)( 50.0f * ( (float)cl->stats->frags / (float)( cl->stats->frags + cl->stats->deaths ) ) );
		if ( term > 0 ) {
			eff += (float)term;
		}
	}

	if ( cl->stats->captures >= 1 ) {
		eff += (float)( ( cl->stats->captures * cl->stats->captures ) * 2 );
	}
	if ( cl->stats->assists >= 1 ) {
		eff += (float)( cl->stats->assists * 3 );
	}
	if ( cl->stats->defends >= 5 ) {
		eff += (float)( cl->stats->defends * 1 );
	}
	if ( cl->stats->impressiveCount >= 5 ) {
		eff += (float)( cl->stats->impressiveCount * 1 );
	}
	if ( cl->stats->excellentCount >= 5 ) {
		eff += (float)( cl->stats->excellentCount * 1 );
	}
	if ( cl->stats->gauntletCount >= 1 ) {
		eff += (float)( cl->stats->gauntletCount * 1 );
	}

	cl->stats->efficiencyTime = level.time + 1000;
	cl->stats->efficiency = eff;

	return eff >= 0.0f ? eff : 0.0f;
}

/*
=================
Highscores (fn#24..28)
=================
*/
static void G_LoadHighscores( int type ) {
	char			mapname[256];
	fileHandle_t	f;
	int				len;
	int				i;
	char			buf[2048];
	char			*p, *tab;

	trap_Cvar_VariableStringBuffer( "mapname", mapname, sizeof( mapname ) );
	len = trap_FS_FOpenFile( va( "topten/g%d_%s.%d.v17.t10", g_gametype.integer, mapname, type ), &f, FS_READ );
	if ( len < 0 ) {
		for ( i = 0; i < 10; i++ ) {
			hsIsNew[i] = qfalse;
			hsScore[i] = 0.0f;
			Q_strncpyz( hsName[i], "<free>", sizeof( hsName[i] ) );
			Q_strncpyz( hsDate[i], "YYYY/MM/DD", sizeof( hsDate[i] ) );
		}
		return;
	}

	if ( len > (int)sizeof( buf ) ) {
		return;
	}

	memset( buf, 0, sizeof( buf ) );
	trap_FS_Read( buf, sizeof( buf ), f );
	p = buf;
	for ( i = 0; i < 30; i++ ) {
		tab = strstr( p, "\t" );
		if ( !tab ) {
			break;
		}
		*tab = '\0';
		switch ( i % 3 ) {
		case 0:
			hsIsNew[i / 3] = qfalse;
			hsScore[i / 3] = (float)atof( p );
			break;
		case 1:
			Q_strncpyz( hsName[i / 3], p, sizeof( hsName[i / 3] ) );
			break;
		case 2:
			Q_strncpyz( hsDate[i / 3], p, sizeof( hsDate[i / 3] ) );
			tab++; // skip newline after trailing tab
			break;
		}
		tab++;
		p = tab;
	}
	trap_FS_FCloseFile( f );
}

static qboolean G_InsertHighscore( float val, const char *name, const char *date, int type ) {
	int i, j;

	for ( i = 0; i < 10; i++ ) {
		qboolean better = qfalse;
		if ( ( type == 1 || type == 2 ) && val > 0.0f && val > hsScore[i] ) {
			better = qtrue;
		} else if ( type == 3 && val > 0.0f && ( val < hsScore[i] || hsScore[i] == 0.0f ) ) {
			better = qtrue;
		}

		if ( better ) {
			for ( j = 9; j > i; j-- ) {
				hsIsNew[j] = hsIsNew[j - 1];
				hsScore[j] = hsScore[j - 1];
				Q_strncpyz( hsName[j], hsName[j - 1], sizeof( hsName[j] ) );
				Q_strncpyz( hsDate[j], hsDate[j - 1], sizeof( hsDate[j] ) );
			}
			hsIsNew[i] = qtrue;
			hsScore[i] = val;
			Q_strncpyz( hsName[i], name, sizeof( hsName[i] ) );
			Q_strncpyz( hsDate[i], date, sizeof( hsDate[i] ) );
			return qtrue;
		}
	}
	return qfalse;
}

static void G_SendHighscores( int type ) {
	char	cmd[MAX_STRING_CHARS];
	int		i;

	strcpy( cmd, va( "highscores%d", type ) );
	for ( i = 0; i < 10; i++ ) {
		strcat( cmd, va( " %d %.3f \"%s\" %s",
			hsIsNew[i] ? 1 : 0, hsScore[i], hsName[i], hsDate[i] ) );
	}
	trap_SendServerCommand( -1, cmd );
}

static char *G_FormatDate( void ) {
	qtime_t qt;

	trap_RealTime( &qt );
	return va( "%d/%d/%d%c", qt.tm_year + 1900, qt.tm_mon + 1, qt.tm_mday, '\0' );
}

void G_UpdateHighscores( int type ) {
	qboolean	updated = qfalse;
	char		dateStr[256];
	char		cleanName[256];
	int			i;

	memset( hsIsNew, 0, sizeof( hsIsNew ) );
	memset( hsScore, 0, sizeof( hsScore ) );
	memset( hsName, 0, sizeof( hsName ) );
	memset( hsDate, 0, sizeof( hsDate ) );

	if ( type < 1 || type > 3 || level.highscoreUpdated[type] ) {
		return;
	}
	level.highscoreUpdated[type] = qtrue;

	G_LoadHighscores( type );
	Q_strncpyz( dateStr, G_FormatDate(), sizeof( dateStr ) );

	if ( level.numPlayingClients >= g_minPlayersForHighscores.integer ) {
		for ( i = 0; i < level.numConnectedClients; i++ ) {
			gclient_t *cl = &level.clients[level.sortedClients[i]];
			float val = 0.0f;
			char *caret;

			if ( cl->pers.connected != CON_CONNECTED ) {
				continue;
			}

			Q_strncpyz( cleanName, cl->pers.netname, sizeof( cleanName ) );
			Q_CleanStr( cleanName );
			while ( ( caret = strstr( cleanName, "^" ) ) != NULL ) {
				*caret = ' ';
			}
			cleanName[Q_PrintStrlen( cleanName )] = '\0';

			if ( type == 1 ) {
				val = (float)cl->ps.persistant[PERS_SCORE];
			} else if ( type == 2 ) {
				int mins = ( level.time - cl->pers.enterTime ) / 60000;
				if ( mins >= g_minTimeForHighscores.integer ) {
					val = G_ClientEfficiency( cl ) * 100.0f;
				} else {
					val = 0.0f;
				}
			} else if ( type == 3 ) {
				val = (float)cl->stats->fastestCap;
			}

			if ( G_InsertHighscore( val, cleanName, dateStr, type ) ) {
				updated = qtrue;
			}
		}
	}

	G_SendHighscores( type );

	if ( updated && hsScore[0] > 0.0f ) {
		char			mapname[64];
		fileHandle_t	f;
		char			line[256];

		trap_Cvar_VariableStringBuffer( "mapname", mapname, sizeof( mapname ) );
		trap_FS_FOpenFile( va( "topten/g%d_%s.%d.v17.t10", g_gametype.integer, mapname, type ), &f, FS_WRITE );
		if ( f ) {
			for ( i = 0; i < 10; i++ ) {
				memset( line, 0, sizeof( line ) );
				Com_sprintf( line, sizeof( line ), "%.3f\t%s\t%s\t\n", hsScore[i], hsName[i], hsDate[i] );
				trap_FS_Write( line, strlen( line ), f );
			}
			trap_FS_FCloseFile( f );
		}
	}
}

/*
=================
Portal Helpers (fn#4..14, fn#31..39, fn#63..67, fn#76..77, fn#96)
=================
*/
qboolean G_PortalCvarHasValue( vmCvar_t *cv ) {
	if ( strlen( cv->string ) == 0 ) {
		return qfalse;
	}
	return qtrue;
}

static void G_PortalAddVote( int portalNum, int *votes ) {
	votes[portalNum - 1]++;
}

qboolean G_IsDigit( char c ) {
	if ( c >= '0' && c <= '9' ) {
		return qtrue;
	}
	return qfalse;
}

int G_ParsePortalNumber( const char *s ) {
	char	digits[MAX_TOKEN_CHARS];
	char	*d = digits;
	const char *p = s;

	while ( *p ) {
		if ( G_IsDigit( *p ) ) {
			while ( G_IsDigit( *p ) ) {
				*d++ = *p++;
			}
			*d = '\0';
			return atoi( digits );
		}
		p++;
	}
	return 0;
}

char *G_SplitString( const char *in, char *out, int index, char delim ) {
	const char	*p = in;
	char		*d = out;
	int			count = 0;

	if ( index != 0 ) {
		while ( count < index ) {
			p++;
			if ( *p == delim ) {
				count++;
			}
			if ( !*p ) {
				return NULL;
			}
		}
		p++;
	}

	while ( *p && *p != delim ) {
		*d++ = *p++;
	}
	*d = '\0';
	return out;
}

int G_CountDelimitedTokens( const char *str, char delim ) {
	const char	*p = str;
	int			count = 0;

	while ( *p ) {
		if ( *p == delim ) {
			count++;
		}
		p++;
	}
	return count + 1;
}

vmCvar_t *G_FindCvar( const char *name ) {
	int i;

	for ( i = 0; i < gameCvarTableSize; i++ ) {
		if ( !strcmp( name, gameCvarTable[i].cvarName ) ) {
			return gameCvarTable[i].vmCvar;
		}
	}
	return NULL;
}

static int G_FindFirstPortalCvarIndex( void ) {
	static int cached = -1;
	int i;

	if ( cached != -1 ) {
		return cached;
	}
	for ( i = 0; i < gameCvarTableSize; i++ ) {
		if ( !Q_stricmp( "p_portalMap01", gameCvarTable[i].cvarName ) ) {
			cached = i;
			return i;
		}
	}
	return -1;
}

char *G_GametypeName( int gt, char *buf ) {
	switch ( gt ) {
	case GT_FFA:
		strcpy( buf, "Free For All" );
		return buf;
	case GT_TOURNAMENT:
		strcpy( buf, "Tournament" );
		return buf;
	case GT_SINGLE_PLAYER:
		strcpy( buf, "Single Player" );
		return buf;
	case GT_TEAM:
		strcpy( buf, "Team Deathmatch" );
		return buf;
	case GT_CTF:
		strcpy( buf, "Capture The Flag" );
		return buf;
	case GT_1FCTF:
		strcpy( buf, "One Flag CTF" );
		return buf;
	case GT_OBELISK:
		strcpy( buf, "Obelisk" );
		return buf;
	case GT_HARVESTER:
		strcpy( buf, "Harvester" );
		return buf;
	case GT_PORTAL:
		strcpy( buf, "Threewave Portal" );
		return buf;
	case GT_CTFS:
		strcpy( buf, "Threewave CaptureStrike" );
		return buf;
	case GT_CCTF:
		strcpy( buf, "Classic CTF" );
		return buf;
	case GT_ARENA:
		strcpy( buf, "Threewave Arena" );
		return buf;
	default:
		strcpy( buf, "Unknown" );
		return buf;
	}
}

void G_PortalUpdateVote( int portalNum, int delta ) {
	char	cs[MAX_STRING_CHARS];
	int		entNum, active, votes;

	if ( portalNum >= 1 && portalNum <= 64 ) {
		char mapBuf[64];

		trap_GetConfigstring( CS_PORTALS + portalNum - 1, cs, sizeof( cs ) );
		entNum = atoi( Info_ValueForKey( cs, "e" ) );
		Q_strncpyz( mapBuf, Info_ValueForKey( cs, "m" ), sizeof( mapBuf ) );
		active = atoi( Info_ValueForKey( cs, "a" ) );
		votes = atoi( Info_ValueForKey( cs, "v" ) ) + delta;
		trap_SetConfigstring( CS_PORTALS + portalNum - 1,
			va( "\\e\\%i\\m\\%s\\a\\%i\\v\\%i", entNum, mapBuf, active, votes ) );
	} else if ( portalNum >= 65 && portalNum <= 69 ) {
		int gt;

		trap_GetConfigstring( CS_PORTALS + portalNum - 1, cs, sizeof( cs ) );
		entNum = atoi( Info_ValueForKey( cs, "e" ) );
		gt = atoi( Info_ValueForKey( cs, "g" ) );
		active = atoi( Info_ValueForKey( cs, "a" ) );
		votes = atoi( Info_ValueForKey( cs, "v" ) ) + delta;
		trap_SetConfigstring( CS_PORTALS + portalNum - 1,
			va( "\\e\\%i\\g\\%i\\a\\%i\\v\\%i", entNum, gt, active, votes ) );
	}
}

static int *G_PortalCountVotes( void ) {
	static int	voteCounts[70];
	int			i;

	memset( voteCounts, 0, sizeof( voteCounts ) );
	for ( i = 0; i < g_maxclients.integer; i++ ) {
		gentity_t *ent = &g_entities[i];
		if ( ent->votedPortal > 0 &&
			ent->client->pers.connected == CON_CONNECTED &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR ) {
			G_PortalAddVote( ent->votedPortal, voteCounts );
		}
	}
	return voteCounts;
}

static int G_PortalPickWinningMap( void ) {
	int	*counts = G_PortalCountVotes();
	int	best[2] = { -1, -1 };
	int	i;

	for ( i = 0; i < 64; i++ ) {
		if ( counts[i] > best[1] ) {
			best[0] = i;
			best[1] = counts[i];
		}
		if ( counts[i] == best[1] ) {
			if ( ( (int)( 10.0f * ( (float)( rand() & 0x7fff ) / 32767.0f ) ) % 2 ) != 0 ) {
				best[0] = i;
				best[1] = counts[i];
			}
		}
	}
	return best[0] + 1;
}

#define NUM_MINIGAMES 7

static void G_PickPortalMinigame( void ) {
	int	i;
	int	enabledCount = 0;
	int	lastEnabled = 0;
	int	prev = p_miniGame.integer;
	int	chosen = p_miniGame.integer;

	if ( NUM_MINIGAMES < 2 ) {
		Com_Error( ERR_FATAL, "There needs to be at least two minigames hardcoded." );
	}

	for ( i = 0; i < NUM_MINIGAMES; i++ ) {
		if ( level.minigamesEnabled[i] ) {
			enabledCount++;
			lastEnabled = i;
		}
	}

	if ( enabledCount == 1 ) {
		chosen = lastEnabled;
	} else {
		do {
			chosen = (int)( 10.0f * ( (float)( rand() & 0x7fff ) / 32767.0f ) ) % NUM_MINIGAMES;
			if ( !level.minigamesEnabled[chosen] ) {
				continue;
			}
			if ( chosen == 3 ) {
				if ( ( (int)( 10.0f * ( (float)( rand() & 0x7fff ) / 32767.0f ) ) % 2 ) != 0 ) {
					continue;
				}
			}
		} while ( chosen == prev || !level.minigamesEnabled[chosen] );
	}

	prev = chosen;
	trap_Cvar_Set( "p_miniGame", va( "%i", chosen ) );
}

static void G_ParseDisabledPortals( void ) {
	int		i, count, num;
	char	tok[64];

	memset( level.portalDisabled, 0, sizeof( level.portalDisabled ) );
	level.numDisabledPortals = 0;
	if ( strlen( p_disablePortalList.string ) <= 0 ) {
		return;
	}

	count = G_CountDelimitedTokens( p_disablePortalList.string, ',' );
	for ( i = 0; i < count; i++ ) {
		G_SplitString( p_disablePortalList.string, tok, i, ',' );
		num = atoi( tok );
		if ( num <= 0 || num > 64 ) {
			G_Printf( "%sWarning: p_disablePortalList illegal entry: \"%s\" is not a valid portal number.  Ignored.\n",
				"^3", tok );
			continue;
		}
		level.portalDisabled[num] = 1;
		level.numDisabledPortals++;
		if ( level.numDisabledPortals >= 65 ) {
			break;
		}
	}
	G_Printf( "Total disabled portals: %i\n", level.numDisabledPortals );
}

static void G_ResetDisabledPortalTemp( void ) {
	char	buf[512];
	int		pos = 0;
	int		i;

	if ( p_enablePortal.integer == 2 ) {
		trap_Cvar_Set( "p_disablePortalTemp", "-1" );
		return;
	}

	memset( buf, 0, sizeof( buf ) );
	if ( p_disableLastPlayedPortals.integer > 64 ) {
		trap_Cvar_Set( "p_disableLastPlayedPortals", va( "%d", 64 ) );
	}
	for ( i = 0; i < p_disableLastPlayedPortals.integer; i++ ) {
		pos += Q_sprintf( buf + pos, "-1," );
	}
	trap_Cvar_Set( "p_disablePortalTemp", buf );
}

static void G_ParseDisabledPortalTemp( void ) {
	const char	*p = p_disablePortalTemp.string;
	int			commas = 0;
	int			i, num;
	char		tok[512];

	if ( p_enablePortal.integer == 2 ) {
		return;
	}

	while ( *p ) {
		if ( *p == ',' ) {
			commas++;
		}
		p++;
	}
	if ( commas != p_disableLastPlayedPortals.integer ) {
		G_ResetDisabledPortalTemp();
	}

	for ( i = 0; i < p_disableLastPlayedPortals.integer; i++ ) {
		G_SplitString( p_disablePortalTemp.string, tok, i, ',' );
		num = atoi( tok );
		if ( num == -1 ) {
			continue;
		}
		if ( num <= 0 || num > 64 ) {
			G_Printf( "%sWarning: p_disableTempPortalList illegal entry: \"%s\" is not a valid portal number.  Ignored.\n",
				"^3", tok );
		} else if ( !level.portalDisabled[num] ) {
			level.portalDisabled[num] = 1;
			level.numDisabledPortals++;
		}
		if ( level.numDisabledPortals >= 65 ) {
			break;
		}
	}
	G_Printf( "Total disabled portals: %i\n", level.numDisabledPortals );
}

static void G_RecordPlayedPortal( int portalNum ) {
	const char	*p = p_disablePortalTemp.string;
	int			commas = 0;
	int			vals[64];
	char		tok[64];
	char		buf[512];
	int			pos = 0;
	int			i;

	while ( *p ) {
		if ( *p == ',' ) {
			commas++;
		}
		p++;
	}
	if ( commas != p_disableLastPlayedPortals.integer ) {
		G_ResetDisabledPortalTemp();
	}

	for ( i = 0; i < p_disableLastPlayedPortals.integer && i < 64; i++ ) {
		G_SplitString( p_disablePortalTemp.string, tok, i, ',' );
		vals[i] = atoi( tok );
	}

	memset( buf, 0, sizeof( buf ) );
	for ( i = 1; i < p_disableLastPlayedPortals.integer; i++ ) {
		pos += Q_sprintf( buf + pos, "%d,", vals[i] );
	}
	pos += Q_sprintf( buf + pos, "%d,", portalNum );
	trap_Cvar_Set( "p_disablePortalTemp", buf );
}

static void G_InitPortalConfigstrings( void ) {
	int		i;
	char	buf[1024];

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		gentity_t	*ent = &g_entities[i];
		int			portalNum;
		vmCvar_t	*cv;

		if ( !ent->target ) {
			continue;
		}
		if ( !Q_strncmp( ent->target, "p_portalMap", 11 ) ) {
			portalNum = atoi( ent->target + 11 );
		} else if ( !Q_strncmp( ent->target, "p_gtPortal", 10 ) ) {
			portalNum = atoi( ent->target + 10 ) + 64;
		} else {
			continue;
		}

		cv = G_FindCvar( ent->target );
		if ( !cv ) {
			Com_Error( ERR_FATAL, "trigger_button votemap targetname needs to be votemap##->%s.  Consult the portal editing documentation.\n",
				buf );
		}

		if ( portalNum < 65 ) {
			if ( strlen( cv->string ) > 0 ) {
				const char *info;
				char *longname;
				char *author;

				info = G_GetArenaInfoByMap( cv->string );
				if ( info ) {
					longname = Info_ValueForKey( info, "longname" );
					if ( strstr( info, "author" ) ) {
						author = Info_ValueForKey( info, "author" );
					} else {
						author = "none";
					}
				} else {
					longname = "none";
					author = "none";
				}
				trap_SetConfigstring( CS_PORTALS + portalNum - 1,
					va( "\\e\\%i\\m\\%s\\a\\%i\\v\\0", i, cv->string, ent->s.generic1 ) );
			}
		} else {
			if ( strlen( cv->string ) > 0 ) {
				int gt = atoi( cv->string );
				switch ( gt & 255 ) {
				case GT_FFA:
				case GT_TOURNAMENT:
				case GT_TEAM:
				case GT_CTF:
				case GT_1FCTF:
				case GT_CTFS:
				case GT_CCTF:
				case GT_ARENA:
					trap_SetConfigstring( CS_PORTALS + portalNum - 1,
						va( "\\e\\%i\\g\\%i\\a\\%i\\v\\0", i, gt, ent->s.generic1 ) );
					break;
				default:
					trap_SetConfigstring( CS_PORTALS + portalNum - 1,
						va( "\\e\\%i\\g\\-1\\a\\0\\v\\0", i ) );
					break;
				}
			} else {
				trap_SetConfigstring( CS_PORTALS + portalNum - 1,
					va( "\\e\\%i\\g\\-1\\a\\0\\v\\0", i ) );
			}
		}
	}
}

void G_SendSplitConfigstring( int cs, const char *str, int numParts ) {
	int			i;
	char		buf[1024];
	int			isLast = 0;
	int			len = strlen( str );
	const char	*p = str;

	if ( len < numParts ) {
		G_Printf( "Warning: Sending all of configstring %i in one part because of it's size\n", cs );
		trap_SetConfigstring( cs, str );
		for ( i = cs + 1; i < cs + numParts; i++ ) {
			trap_SetConfigstring( i, "" );
		}
		return;
	}

	for ( i = cs; i < cs + numParts; i++ ) {
		if ( i == cs + numParts - 1 ) {
			isLast = 1;
		}
		if ( isLast ) {
			strcpy( buf, p );
		} else {
			strncpy( buf, p, len / numParts );
		}
		p += len / numParts;
		if ( !isLast ) {
			buf[len / numParts] = '\0';
		}
		trap_SetConfigstring( i, buf );
		memset( buf, 0, sizeof( buf ) );
	}
}

void G_RemapPortalMapShaders( void ) {
	int		i;
	char	mapName[1024];
	char	shader[1024];
	char	img[1024];
	int		firstIdx = G_FindFirstPortalCvarIndex();

	for ( i = 0; i < 64; i++ ) {
		strcpy( mapName, gameCvarTable[firstIdx + i].vmCvar->string );
		if ( !mapName ) {
			G_Printf( "Invalid map description in cvar %s.  Please read the ThreeWave docs.\n",
				gameCvarTable[firstIdx + i].cvarName );
		}
		if ( !strlen( mapName ) ) {
			if ( i + 1 > 9 ) {
				Com_sprintf( shader, sizeof( shader ), "textures/q3start/pm%i", i + 1 );
			} else {
				Com_sprintf( shader, sizeof( shader ), "textures/q3start/pm0%i", i + 1 );
			}
			AddRemap( shader, "textures/q3start/x.tga", level.time * 0.001f );
		} else {
			if ( level.portalDisabled[i] ) {
				Com_sprintf( img, sizeof( img ), "levelshots/%s_disabled.tga", mapName );
			} else {
				Com_sprintf( img, sizeof( img ), "levelshots/%s.tga", mapName );
			}
			if ( i + 1 > 9 ) {
				Com_sprintf( shader, sizeof( shader ), "textures/q3start/pm%i", i + 1 );
			} else {
				Com_sprintf( shader, sizeof( shader ), "textures/q3start/pm0%i", i + 1 );
			}
			AddRemap( shader, img, level.time * 0.001f );
		}
	}
}

void G_RemapPortalGametypeShaders( void ) {
	int			i;
	vmCvar_t	*gtCvars[5] = { &p_gtPortal01, &p_gtPortal02, &p_gtPortal03, &p_gtPortal04, &p_gtPortal05 };
	int			bad = 0;
	char		oldShader[50];
	char		newShader[50];

	for ( i = 0; i < 5; i++ ) {
		switch ( gtCvars[i]->integer ) {
		case GT_SINGLE_PLAYER:
		case GT_OBELISK:
		case GT_HARVESTER:
		case GT_PORTAL:
			G_Printf( "^3WARNING: Gametype %i is unusable with the p_gtPortal cvars until the portal works with Team Arena\n",
				gtCvars[i]->integer );
			bad = 1;
			break;
		default:
			break;
		}
		if ( gtCvars[i]->integer == -1 || bad == 1 ) {
			Com_sprintf( newShader, sizeof( newShader ), "textures/q3start/gvx.tga" );
		} else {
			Com_sprintf( newShader, sizeof( newShader ), "textures/q3start/gt%i.tga", gtCvars[i]->integer );
		}
		Com_sprintf( oldShader, sizeof( oldShader ), "textures/q3start/gv%i.tga", i + 1 );
		AddRemap( oldShader, newShader, level.time * 0.001f );
		bad = 0;
	}
}

char *G_GetCvarString( const char *name ) {
	char buf[1024];

	memset( buf, 0, sizeof( buf ) );
	trap_Cvar_VariableStringBuffer( name, buf, sizeof( buf ) );
	return va( "%s", buf );
}

int G_CountConnectedClients( qboolean includeBots ) {
	int i;
	int count = 0;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		if ( !g_entities[i].client ) {
			continue;
		}
		if ( g_entities[i].client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( !includeBots && ( g_entities[i].r.svFlags & SVF_BOT ) ) {
			continue;
		}
		count++;
	}
	return count;
}

static int G_PortalPickWinningGametype( void ) {
	int			votes[5] = { 0, 0, 0, 0, 0 };
	int			gtList[5];
	int			totalVotes = 0;
	int			best[2] = { -1, -1 };
	int			i;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		gentity_t *ent = &g_entities[i];
		if ( ent->votedGametype >= 65 && ent->votedGametype <= 69 &&
			ent->client->pers.connected == CON_CONNECTED &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR ) {
			votes[ent->votedGametype - 65]++;
			totalVotes++;
		}
	}

	if ( !totalVotes ) {
		G_Printf( "No gametype votes, defaulting to gametype %i\n", p_defaultGametype.integer );
		return p_defaultGametype.integer;
	}

	for ( i = 0; i < 5; i++ ) {
		if ( votes[i] > best[1] ) {
			best[0] = i;
			best[1] = votes[i];
		}
		if ( votes[i] == best[1] ) {
			if ( ( (int)( 10.0f * ( (float)( rand() & 0x7fff ) / 32767.0f ) ) % 2 ) != 0 ) {
				best[0] = i;
				best[1] = votes[i];
			}
		}
	}

	if ( level.portalCustomGametypes ) {
		gtList[0] = level.portalGametypes[0];
		gtList[1] = level.portalGametypes[1];
		gtList[2] = level.portalGametypes[2];
		gtList[3] = level.portalGametypes[3];
		gtList[4] = level.portalGametypes[4];
	} else {
		vmCvar_t *gtCvars[5] = { &p_gtPortal01, &p_gtPortal02, &p_gtPortal03, &p_gtPortal04, &p_gtPortal05 };
		gtList[0] = gtCvars[0]->integer;
		gtList[1] = gtCvars[1]->integer;
		gtList[2] = gtCvars[2]->integer;
		gtList[3] = gtCvars[3]->integer;
		gtList[4] = gtCvars[4]->integer;
	}

	return gtList[best[0]];
}

static void G_PortalFinishGametypeVote( void ) {
	int		winGt;
	char	gtName[256];

	winGt = G_PortalPickWinningGametype();
	trap_SendServerCommand( -1, "print \"Map voting complete.\n\"" );
	LogExit( "Map voting complete." );
	level.portalVoteGametype = winGt;
	G_GametypeName( winGt & 255, gtName );
	trap_SendServerCommand( -1, va( "print \"%s%s%s will be played in %s%s%s mode\n\"",
		"^3", level.portalVoteMap, "^7", "^3", gtName, "^7" ) );
}

static void G_PortalActivateGametypePortals( qboolean custom ) {
	vmCvar_t	*gtCvars[5] = { &p_gtPortal01, &p_gtPortal02, &p_gtPortal03, &p_gtPortal04, &p_gtPortal05 };
	int			i;

	if ( !custom ) {
		for ( i = 0; i < 5; i++ ) {
			gentity_t *ent = level.gtPortalEnts[i];
			if ( gtCvars[i]->integer != -1 ) {
				ent->s.generic1 = i + 64;
				ent->touch = func_portal_touch;
				ent->r.contents = CONTENTS_TRIGGER;
			} else {
				ent->s.generic1 = 0;
				ent->touch = 0;
				ent->r.contents = CONTENTS_SOLID;
			}
		}
	} else {
		for ( i = 0; i < 5; i++ ) {
			gentity_t *ent = level.gtPortalEnts[i];
			if ( level.portalGametypes[i] != -1 ) {
				ent->s.generic1 = i + 64;
				ent->touch = func_portal_touch;
				ent->r.contents = CONTENTS_TRIGGER;
			} else {
				ent->s.generic1 = 0;
				ent->touch = 0;
				ent->r.contents = CONTENTS_SOLID;
			}
		}
	}
}

static void G_PortalSetupMapGametypes( int portalNum ) {
	char	buf[256];
	char	cs[MAX_STRING_CHARS];
	char	*p;
	int		i;

	for ( i = 0; i < 5; i++ ) {
		level.portalGametypes[i] = -1;
	}

	trap_Cvar_VariableStringBuffer(
		va( "p_portalGametypes%s", va( "%s%d", portalNum <= 9 ? "0" : "", portalNum ) ),
		buf, sizeof( buf ) );
	if ( !strlen( buf ) ) {
		level.portalCustomGametypes = qfalse;
		G_PortalActivateGametypePortals( qfalse );
		return;
	}

	p = buf;
	i = 0;
	while ( i < 5 && *p ) {
		level.portalGametypes[i] = atoi( p );
		p = strstr( p, "," );
		if ( !p ) {
			break;
		}
		p++;
		i++;
	}

	for ( i = 0; i < 5; i++ ) {
		trap_GetConfigstring( CS_PORTALS + 64 + i, cs, sizeof( cs ) );
		switch ( level.portalGametypes[i] & 255 ) {
		case GT_FFA:
		case GT_TOURNAMENT:
		case GT_TEAM:
		case GT_CTF:
		case GT_1FCTF:
		case GT_CTFS:
		case GT_CCTF:
		case GT_ARENA:
			trap_SetConfigstring( CS_PORTALS + 64 + i,
				va( "\\e\\%s\\g\\%i\\a\\%i\\v\\0",
					Info_ValueForKey( cs, "e" ),
					level.portalGametypes[i],
					Info_ValueForKey( cs, "a" ) ) );
			break;
		default:
			trap_SetConfigstring( CS_PORTALS + 64 + i,
				va( "\\e\\%s\\g\\0\\a\\0\\v\\0", Info_ValueForKey( cs, "e" ) ) );
			break;
		}
	}

	level.portalCustomGametypes = qtrue;
	G_PortalActivateGametypePortals( level.portalCustomGametypes );
}

static void G_PortalStartGametypeVote( void ) {
	int			i;
	int			moved = 0;
	gentity_t	*dest;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		gentity_t *ent = &g_entities[i];
		if ( ent->client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		{
			char target[16] = "g_gametypeVote";
			moved++;
			memset( ent->client->ps.powerups, 0, sizeof( ent->client->ps.powerups ) );
			dest = G_PickTarget( target );
			if ( dest ) {
				TeleportPlayer( ent, dest->s.origin, dest->s.angles );
			}
		}
		ent->inMinigame = 2;
		ent->client->ps.weapon = WP_GAUNTLET;
		ent->client->ps.stats[STAT_WEAPONS] = ( 1 << WP_GAUNTLET );
		memset( ent->client->ps.ammo, 0, sizeof( ent->client->ps.ammo ) );
		ent->client->ps.ammo[WP_GAUNTLET] = -1;
		ent->client->ps.stats[STAT_PERSISTANT_POWERUP] = -1;
		ent->client->ps.powerups[PW_FLIGHT] = 0;
	}

	if ( moved ) {
		level.portalVoteState = 2;
	} else {
		trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
	}
}

static void G_PortalCountdown( void ) {
	int voteSecs;

	if ( level.portalVoteStarted && level.portalVoteElapsedSec == -1 ) {
		level.portalVoteStartSec = level.time / 1000;
		level.portalVoteElapsedSec = 1;
	}
	if ( level.portalVoteStarted ) {
		level.portalVoteElapsedSec = ( level.time / 1000 ) - level.portalVoteStartSec;
	}

	if ( ( p_voteSeconds.integer < 20 ? 20 : p_voteSeconds.integer ) < level.portalVoteElapsedSec ) {
		level.portalVoteComplete = qtrue;
	}
	if ( level.portalVoteElapsedSec == -1 ) {
		return;
	}
	voteSecs = p_voteSeconds.integer < 20 ? 20 : p_voteSeconds.integer;
	if ( level.portalVoteElapsedSec == 0 ) {
		level.portalVoteElapsedSec = 1;
	}

	if ( !( level.portalCountdownMask & 0x80000000 ) ) {
		trap_SendServerCommand( -1, va( "cp \"%i seconds until voting ends\"",
			voteSecs - level.portalVoteElapsedSec + 1 ) );
		level.portalCountdownMask |= 0x80000000;
	}
	if ( !( level.portalCountdownMask & 0x40000000 ) && ( voteSecs / 2 ) < level.portalVoteElapsedSec ) {
		trap_SendServerCommand( -1, va( "cp \"%i seconds until voting ends\"",
			voteSecs - level.portalVoteElapsedSec + 1 ) );
		level.portalCountdownMask |= 0x40000000;
	}
	if ( !( level.portalCountdownMask & 0x20000000 ) &&
		( voteSecs - level.portalVoteElapsedSec ) < 5 && voteSecs > 30 ) {
		trap_SendServerCommand( -1, va( "cp \"%i seconds until voting ends\"",
			voteSecs - level.portalVoteElapsedSec + 1 ) );
		level.portalCountdownMask |= 0x20000000;
	}
}

void G_PortalExecEpisode( const char *episodeName ) {
	int			ep = 0;
	int			mapIdx = 1;
	int			firstIdx;
	int			i;
	vmCvar_t	*lastValid = NULL;

	if ( !strcmp( episodeName, "Episode 1" ) ) ep = 1;
	else if ( !strcmp( episodeName, "Episode 2" ) ) ep = 2;
	else if ( !strcmp( episodeName, "Episode 3" ) ) ep = 3;
	else if ( !strcmp( episodeName, "Episode 4" ) ) ep = 4;

	firstIdx = G_FindFirstPortalCvarIndex();
	if ( firstIdx < 0 || ep < 1 || ep > 4 ) {
		return;
	}
	firstIdx += ( ep - 1 ) * 8;

	for ( i = 0; i < 8; i++ ) {
		vmCvar_t *cv = gameCvarTable[firstIdx + i].vmCvar;
		if ( cv && strlen( cv->string ) > 0 ) {
			if ( i < 7 ) {
				trap_SendConsoleCommand( EXEC_APPEND,
					va( "set episode_map%d \"map %s;set nextmap vstr episode_map%d\"\n",
						mapIdx, cv->string, mapIdx + 1 ) );
				mapIdx++;
				lastValid = cv;
			} else {
				trap_SendConsoleCommand( EXEC_APPEND,
					va( "set episode_map%d \"map %s;set nextmap vstr GotoPortal\"\n",
						mapIdx, cv->string ) );
			}
		}
		if ( i == 7 && mapIdx != 8 && lastValid ) {
			trap_SendConsoleCommand( EXEC_APPEND,
				va( "set episode_map%d \"map %s;set nextmap vstr GotoPortal\"\n",
					mapIdx - 1, lastValid->string ) );
		}
	}
}

void G_DescribeServer( void ) {
	char	hostname[256];
	char	*p;
	char	*newName;

	trap_Cvar_VariableStringBuffer( "sv_hostname", hostname, sizeof( hostname ) );
	p = hostname;

	if ( !Q_strncmp( hostname, "[PORT]", 6 ) ||
		 !Q_strncmp( hostname, "[VCTF]", 6 ) ||
		 !Q_strncmp( hostname, "[CTFS]", 6 ) ||
		 !Q_strncmp( hostname, "[ARNA]", 6 ) ||
		 !Q_strncmp( hostname, "[CCTF]", 6 ) ||
		 !Q_strncmp( hostname, "[INST]", 6 ) ) {
		p += 7;
	}

	if ( p_enablePortal.integer ) {
		if ( p_gametypeVote.integer ) {
			newName = va( "[PORT] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( p_defaultGametype.integer == GT_CTF ) {
			newName = va( "[VCTF] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( p_defaultGametype.integer == GT_CTFS ) {
			newName = va( "[CTFS] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( p_defaultGametype.integer == GT_ARENA ) {
			newName = va( "[ARNA] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( p_defaultGametype.integer == GT_CCTF ) {
			if ( g_instagib.integer ) {
				newName = va( "[INST] %s", p );
				trap_Cvar_Set( "sv_hostname", newName );
			} else {
				newName = va( "[CCTF] %s", p );
				trap_Cvar_Set( "sv_hostname", newName );
			}
		}
	} else {
		if ( g_gametype.integer == GT_CTF ) {
			newName = va( "[VCTF] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( g_gametype.integer == GT_CTFS ) {
			newName = va( "[CTFS] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( g_gametype.integer == GT_ARENA ) {
			newName = va( "[ARNA] %s", p );
			trap_Cvar_Set( "sv_hostname", newName );
		} else if ( g_gametype.integer == GT_CCTF ) {
			if ( g_instagib.integer ) {
				newName = va( "[INST] %s", p );
				trap_Cvar_Set( "sv_hostname", newName );
			} else {
				newName = va( "[CCTF] %s", p );
				trap_Cvar_Set( "sv_hostname", newName );
			}
		}
	}
}

void G_GotoPortal( void ) {
	char buf[1024];

	trap_Cvar_VariableStringBuffer( "GotoPortal", buf, sizeof( buf ) );
	trap_Cvar_Set( "g_gametype", va( "%i", GT_PORTAL ) );
	if ( !buf[0] ) {
		G_Printf( "GotoPortal not set, reverting to \"%s\"\n", "g_gametype 8; map q3start\n" );
		trap_SendConsoleCommand( EXEC_APPEND, "g_gametype 8; map q3start\n" );
	} else {
		trap_SendConsoleCommand( EXEC_APPEND, "vstr GotoPortal\n" );
	}
}

void G_RespawnMissingRune( powerup_t pw ) {
	gitem_t *item;

	item = BG_FindItemForPowerup( pw );
	Com_Printf( "Missing %s! respawning it\n", item->pickup_name );
	SpawnNewRune( NULL, item );
}

void G_RespawnMissingFlag( powerup_t pw ) {
	gitem_t		*item;
	gentity_t	*ent;
	int			team;

	item = BG_FindItemForPowerup( pw );
	Com_Printf( "Missing %s! respawning it\n", item->pickup_name );

	ent = G_Spawn();
	switch ( pw ) {
	case PW_REDFLAG:
		team = TEAM_RED;
		ent->classname = "team_CTF_redflag";
		break;
	case PW_BLUEFLAG:
		team = TEAM_BLUE;
		ent->classname = "team_CTF_blueflag";
		break;
	case PW_NEUTRALFLAG:
		team = TEAM_FREE;
		ent->classname = "team_CTF_neutralflag";
		break;
	default:
		return;
	}

	G_SpawnItem( ent, item );
	Team_SetFlagStatus( team, FLAG_ATBASE );
}

void G_SpawnBonusQuad( team_t team ) {
	gentity_t	*ent;
	gentity_t	*flag;
	gitem_t		*item;
	char		*flagClass;

	ent = G_Spawn();
	ent->s.generic1 = 666;

	if ( team == TEAM_RED ) {
		flagClass = "team_CTF_redflag";
		level.bonusQuadRed = ent;
	} else if ( team == TEAM_BLUE ) {
		flagClass = "team_CTF_blueflag";
		level.bonusQuadBlue = ent;
	}

	item = BG_FindItemForPowerup( PW_QUAD );
	flag = G_Find( NULL, FOFS(classname), flagClass );
	if ( !flag ) {
		Com_Printf( "Couldn't find flag to spawn bonus quad!\n" );
		return;
	}

	ent->classname = "item_quad";
	G_SetOrigin( ent, flag->r.currentOrigin );
	VectorCopy( flag->r.currentOrigin, ent->s.origin );
	VectorCopy( flag->r.currentOrigin, ent->r.currentOrigin );
	ent->s.origin[2] += 75.0f;
	ent->r.currentOrigin[2] += 75.0f;

	G_SpawnItem( ent, item );
	ent->wait = (float)( 1000 * g_cctfBonusQuadTime.integer );
	ent->spawnflags = 1;
}

void G_ActivateBonusQuad( int team ) {
	if ( team == TEAM_RED && level.bonusQuadRed && ( level.bonusQuadRed->s.eFlags & EF_NODRAW ) ) {
		G_BonusQuadWarningThink( level.bonusQuadRed );
	} else if ( team == TEAM_BLUE && level.bonusQuadBlue && ( level.bonusQuadBlue->s.eFlags & EF_NODRAW ) ) {
		G_BonusQuadWarningThink( level.bonusQuadBlue );
	}
}

static void G_TrackMissingItems( gentity_t *ent ) {
	if ( ent->client ) {
		if ( ent->client->ps.powerups[PW_STRENGTH] > 0 ) {
			level.lastSeenRune[0] = level.time;
		}
		if ( ent->client->ps.powerups[PW_HASTE_RUNE] > 0 ) {
			level.lastSeenRune[1] = level.time;
		}
		if ( ent->client->ps.powerups[PW_REGEN_RUNE] > 0 ) {
			level.lastSeenRune[2] = level.time;
		}
		if ( ent->client->ps.powerups[PW_RESISTANCE] > 0 ) {
			level.lastSeenRune[3] = level.time;
		}
		if ( ent->client->ps.powerups[PW_VAMPIRE] > 0 ) {
			level.lastSeenRune[4] = level.time;
		}
		if ( ent->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 ) {
			level.lastSeenRune[5] = level.time;
		}
		if ( ent->client->ps.powerups[PW_REDFLAG] > 0 ) {
			level.lastSeenFlag[0] = level.time;
		}
		if ( ent->client->ps.powerups[PW_BLUEFLAG] > 0 ) {
			level.lastSeenFlag[1] = level.time;
		}
		if ( ent->client->ps.powerups[PW_NEUTRALFLAG] > 0 ) {
			level.lastSeenFlag[2] = level.time;
		}
	} else if ( ent->item ) {
		if ( ent->item->giType == IT_POWERUP ) {
			if ( ent->item->giTag == PW_STRENGTH && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[0] = level.time;
			}
			if ( ent->item->giTag == PW_HASTE_RUNE && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[1] = level.time;
			}
			if ( ent->item->giTag == PW_REGEN_RUNE && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[2] = level.time;
			}
			if ( ent->item->giTag == PW_RESISTANCE && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[3] = level.time;
			}
			if ( ent->item->giTag == PW_VAMPIRE && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[4] = level.time;
			}
			if ( ent->item->giTag == PW_GRAPPLE_RUNE && ent->nextthink - level.time <= 60000 && ent->think == FinishSpawningRune ) {
				level.lastSeenRune[5] = level.time;
			}
		} else if ( ent->item->giType == IT_TEAM ) {
			if ( ent->item->giTag == PW_REDFLAG ) {
				level.lastSeenFlag[0] = level.time;
			}
			if ( ent->item->giTag == PW_BLUEFLAG ) {
				level.lastSeenFlag[1] = level.time;
			}
			if ( ent->item->giTag == PW_NEUTRALFLAG ) {
				level.lastSeenFlag[2] = level.time;
			}
		}
	}
}

void G_LoadArenaConfig( void ) {
	char			serverinfo[MAX_INFO_STRING];
	char			mapname[64];
	char			buf[4096];
	char			line[256];
	fileHandle_t	f;
	int				len;
	char			*p, *s;
	int				linePos, lineNum;
	int				curIdx = 0;

	memset( &level.arenaConfig, 0, sizeof( level.arenaConfig ) );
	trap_GetServerinfo( serverinfo, sizeof( serverinfo ) );
	Q_strncpyz( mapname, Info_ValueForKey( serverinfo, "mapname" ), sizeof( mapname ) );

	len = trap_FS_FOpenFile( va( "%s.cfg", mapname ), &f, FS_READ );
	if ( !f ) {
		level.hasArenaConfig = qfalse;
		return;
	}
	if ( len >= (int)sizeof( buf ) ) {
		trap_FS_FCloseFile( f );
		return;
	}

	level.hasArenaConfig = qtrue;
	trap_FS_Read( buf, len, f );
	buf[len] = '\0';
	trap_FS_FCloseFile( f );

	p = buf;
	linePos = 0;
	lineNum = 0;
	memset( line, 0, sizeof( line ) );

	while ( *p ) {
		if ( *p != '\0' && *p != '\n' && *p != '\r' ) {
			line[linePos++] = *p;
			p++;
			continue;
		}
		lineNum++;
		if ( lineNum == 1 ) {
			char *tokPtr = line;
			char *tok = COM_Parse( &tokPtr );
			strncpy( level.arenaConfig.mapTitle, tok, 64 );
		} else {
			s = line;
			while ( *s == '\t' || *s == ' ' ) {
				s++;
			}
			if ( G_IsDigit( *s ) ) {
				int arenaNum = atoi( s );
				curIdx = level.arenaConfig.numArenas++;
				level.arenaConfig.arenas[curIdx].number = arenaNum;
				while ( *s != '/' ) {
					s++;
				}
				if ( *s == '/' ) {
					s += 2;
					strcpy( level.arenaConfig.arenas[curIdx].name, s );
				}
			} else if ( strstr( s, "pickup" ) || strstr( s, "clanarena" ) ) {
				level.arenaConfig.arenas[curIdx].valid = qtrue;
				if ( !trap_Cvar_VariableIntegerValue( "arenaselected" ) ) {
					level.selectedArena = curIdx;
				} else {
					level.selectedArena = trap_Cvar_VariableIntegerValue( "arenaselected" ) - 1;
					if ( !level.warmupTime ) {
						trap_SendConsoleCommand( EXEC_APPEND, "set arenaselected 0;" );
					}
				}
			}
		}
		memset( line, 0, sizeof( line ) );
		linePos = 0;
		p++;
	}
}

void QDECL G_Printf( const char *fmt, ... ) {
	va_list		argptr;
	char		text[1024];

	va_start (argptr, fmt);
	vsprintf (text, fmt, argptr);
	va_end (argptr);

	trap_Printf( text );
}

void QDECL G_Error( const char *fmt, ... ) {
	va_list		argptr;
	char		text[1024];

	va_start (argptr, fmt);
	vsprintf (text, fmt, argptr);
	va_end (argptr);

	trap_Error( text );
}

/*
================
G_FindTeams

Chain together all entities with a matching team field.
Entity teams are used for item groups and multi-entity mover groups.

All but the first will have the FL_TEAMSLAVE flag set and teammaster field set
All but the last will have the teamchain field set to the next one
================
*/
void G_FindTeams( void ) {
	gentity_t	*e, *e2;
	int		i, j;
	int		c, c2;

	c = 0;
	c2 = 0;
	for ( i=1, e=g_entities+i ; i < level.num_entities ; i++,e++ ){
		if (!e->inuse)
			continue;
		if (!e->team)
			continue;
		if (e->flags & FL_TEAMSLAVE)
			continue;
		e->teammaster = e;
		c++;
		c2++;
		for (j=i+1, e2=e+1 ; j < level.num_entities ; j++,e2++)
		{
			if (!e2->inuse)
				continue;
			if (!e2->team)
				continue;
			if (e2->flags & FL_TEAMSLAVE)
				continue;
			if (!strcmp(e->team, e2->team))
			{
				c2++;
				e2->teamchain = e->teamchain;
				e->teamchain = e2;
				e2->teammaster = e;
				e2->flags |= FL_TEAMSLAVE;

				// make sure that targets only point at the master
				if ( e2->targetname ) {
					e->targetname = e2->targetname;
					e2->targetname = NULL;
				}
			}
		}
	}

	G_Printf ("%i teams with %i entities\n", c, c2);
}

void G_RemapTeamShaders() {
#ifdef MISSIONPACK
	char string[1024];
	float f = level.time * 0.001;
	Com_sprintf( string, sizeof(string), "team_icon/%s_red", g_redteam.string );
	AddRemap("textures/ctf2/redteam01", string, f); 
	AddRemap("textures/ctf2/redteam02", string, f); 
	Com_sprintf( string, sizeof(string), "team_icon/%s_blue", g_blueteam.string );
	AddRemap("textures/ctf2/blueteam01", string, f); 
	AddRemap("textures/ctf2/blueteam02", string, f); 
	trap_SetConfigstring(CS_SHADERSTATE, BuildShaderStateConfig());
#endif
}


/*
=================
G_RegisterCvars
=================
*/
void G_RegisterCvars( void ) {
	int			i;
	cvarTable_t	*cv;
	qboolean remapped = qfalse;

	for ( i = 0, cv = gameCvarTable ; i < gameCvarTableSize ; i++, cv++ ) {
		trap_Cvar_Register( cv->vmCvar, cv->cvarName,
			cv->defaultString, cv->cvarFlags );
		if ( cv->vmCvar )
			cv->modificationCount = cv->vmCvar->modificationCount;

		if (cv->teamShader) {
			remapped = qtrue;
		}
	}

	if (remapped) {
		G_RemapTeamShaders();
	}

	// check some things
	if ( g_gametype.integer < 0 || g_gametype.integer >= GT_MAX_GAME_TYPE ) {
		G_Printf( "g_gametype %i is out of range, defaulting to 0\n", g_gametype.integer );
		trap_Cvar_Set( "g_gametype", "0" );
	}

	level.warmupModificationCount = g_warmup.modificationCount;

	{
		char svfps[16];
		trap_Cvar_VariableStringBuffer( "sv_fps", svfps, sizeof( svfps ) );
		if ( strcmp( echo_svfps.string, svfps ) != 0 ) {
			trap_Cvar_Set( "echo_svfps", svfps );
		}
		trap_Cvar_Set( "echo_version", GAME_VERSION );
	}
}

static int G_CheckServerInfoCvars( void ) {
	if ( g_gametype.modificationCount != level.serverInfoLastMod[0] ) {
		level.serverInfoLastMod[0] = g_gametype.modificationCount;
		return 1;
	}
	if ( g_dmflags.modificationCount != level.serverInfoLastMod[1] ) {
		level.serverInfoLastMod[1] = g_dmflags.modificationCount;
		return 2;
	}
	if ( g_fraglimit.modificationCount != level.serverInfoLastMod[2] ) {
		level.serverInfoLastMod[2] = g_fraglimit.modificationCount;
		return 3;
	}
	if ( g_capturelimit.modificationCount != level.serverInfoLastMod[3] ) {
		level.serverInfoLastMod[3] = g_capturelimit.modificationCount;
		return 4;
	}
	if ( g_pointlimit.modificationCount != level.serverInfoLastMod[4] ) {
		level.serverInfoLastMod[4] = g_pointlimit.modificationCount;
		return 5;
	}
	if ( g_timelimit.modificationCount != level.serverInfoLastMod[5] ) {
		level.serverInfoLastMod[5] = g_timelimit.modificationCount;
		return 6;
	}
	if ( g_maxclients.modificationCount != level.serverInfoLastMod[6] ) {
		level.serverInfoLastMod[6] = g_maxclients.modificationCount;
		return 7;
	}
	if ( g_minNudge.modificationCount != level.serverInfoLastMod[7] ) {
		level.serverInfoLastMod[7] = g_minNudge.modificationCount;
		return 8;
	}
	if ( g_maxNudge.modificationCount != level.serverInfoLastMod[8] ) {
		level.serverInfoLastMod[8] = g_maxNudge.modificationCount;
		return 9;
	}
	if ( g_minPackets.modificationCount != level.serverInfoLastMod[9] ) {
		level.serverInfoLastMod[9] = g_minPackets.modificationCount;
		return 10;
	}
	if ( g_maxPackets.modificationCount != level.serverInfoLastMod[10] ) {
		level.serverInfoLastMod[10] = g_maxPackets.modificationCount;
		return 11;
	}
	if ( g_roundlimit.modificationCount != level.serverInfoLastMod[11] ) {
		level.serverInfoLastMod[11] = g_roundlimit.modificationCount;
		return 12;
	}
	return 0;
}

static void G_SetNoServerInfo( qboolean enable ) {
	int i;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( enable ) {
			g_entities[i].r.svFlags |= SVF_NOSERVERINFO;
		} else {
			g_entities[i].r.svFlags &= ~SVF_NOSERVERINFO;
		}
	}
}

static char *G_ScoreTimeString( int startTime ) {
	int msec, seconds, mins, tens;

	if ( g_gametype.integer == GT_PORTAL ) {
		return va( "%s", "Portal" );
	}
	if ( level.intermissiontime ) {
		return va( "%s", "Intermission" );
	}
	if ( level.warmupTime == -1 ) {
		return va( "%s", "Waiting for players" );
	}
	if ( level.warmupTime == -2 ) {
		return va( "%s", "Waiting for ready up" );
	}
	if ( level.warmupTime > 0 ) {
		return va( "%s", "Warmup" );
	}

	msec = level.time - startTime;
	seconds = msec / 1000;
	mins = seconds / 60;
	seconds -= mins * 60;
	tens = seconds / 10;
	seconds -= tens * 10;
	return va( "%i:%i%i", mins, tens, seconds );
}

static char *G_TeamPlayersString( int team ) {
	char	buf[MAX_STRING_CHARS];
	int		i;

	memset( buf, 0, sizeof( buf ) );
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *ent = &g_entities[i];

		if ( !ent->client || ent->client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
			if ( ent->client->sess.realTeam == team ) {
				Com_sprintf( buf + strlen( buf ), sizeof( buf ) - strlen( buf ), "%i ", i );
			}
		} else {
			if ( ent->client->sess.sessionTeam == team ) {
				Com_sprintf( buf + strlen( buf ), sizeof( buf ) - strlen( buf ), "%i ", i );
			}
		}
	}
	return va( "%s", buf );
}

static void G_UpdateServerScoreCvars( void ) {
	if ( level.scoreUpdateTime > level.time ) {
		return;
	}
	level.scoreUpdateTime = level.time + 1000;

	if ( g_gametype.integer < GT_TEAM ) {
		return;
	}

	G_SetNoServerInfo( qtrue );
	trap_Cvar_Set( "Score_time", G_ScoreTimeString( level.startTime ) );

	if ( level.scoreDirty ) {
		level.scoreDirty = qfalse;
		trap_Cvar_Set( "Score_red", va( "%d", level.teamScores[TEAM_RED] ) );
		trap_Cvar_Set( "Score_blue", va( "%d", level.teamScores[TEAM_BLUE] ) );
	}
	if ( level.playersDirty ) {
		level.playersDirty = qfalse;
		trap_Cvar_Set( "Players_red", G_TeamPlayersString( TEAM_RED ) );
		trap_Cvar_Set( "Players_blue", G_TeamPlayersString( TEAM_BLUE ) );
	}
}

/*
=================
G_UpdateCvars
=================
*/
void G_UpdateCvars( void ) {
	int			i;
	cvarTable_t	*cv;
	qboolean	remapped = qfalse;

	if ( g_reportScores.integer ) {
		if ( G_CheckServerInfoCvars() && level.serverInfoSyncTime < level.time ) {
			G_SetNoServerInfo( qfalse );
			level.serverInfoSyncTime = level.time + 1000;
			trap_Cvar_Set( "trigger", g_trigger.integer == 1 ? "0" : "1" );
			level.scoreUpdateTime = level.time + 2000;
		}
		G_UpdateServerScoreCvars();
	}

	for ( i = 0, cv = gameCvarTable ; i < gameCvarTableSize ; i++, cv++ ) {
		if ( cv->vmCvar ) {
			trap_Cvar_Update( cv->vmCvar );

			if ( cv->modificationCount != cv->vmCvar->modificationCount ) {
				cv->modificationCount = cv->vmCvar->modificationCount;

				if ( cv->trackChange ) {
					trap_SendServerCommand( -1, va("print \"Server: %s changed to %s\n\"", 
						cv->cvarName, cv->vmCvar->string ) );
				}

				if (cv->teamShader) {
					remapped = qtrue;
				}
			}
		}
	}

	if (remapped) {
		G_RemapTeamShaders();
	}
}

/*
============
G_InitGame

============
*/
void G_InitGame( int levelTime, int randomSeed, int restart ) {
	int					i;

	G_Printf ("------- Game Initialization -------\n");
	G_Printf ("gamename: %s\n", GAMEVERSION);
	G_Printf ("gamedate: %s\n", "Mar 30 2004");

	srand( randomSeed );

	G_RegisterCvars();
	G_SetServerData();

	G_ProcessIPBans();
	G_InitMemory();
	if ( g_describeServer.integer ) {
		G_DescribeServer();
	}

	// set some level globals
	memset( &level, 0, sizeof( level ) );
	level.time = levelTime;
	level.startTime = levelTime;
	level.portalVoteElapsedSec = -1;
	level.scoreDirty = qtrue;
	level.playersDirty = qtrue;
	level.paused = qfalse;
	level.pauseTime = 0;
	level.pauseResumeTime = 0;

	level.snd_fry = G_SoundIndex("sound/player/fry.wav");	// FIXME standing in lava / slime

	if ( g_gametype.integer != GT_SINGLE_PLAYER && g_log.string[0] ) {
		if ( g_logSync.integer ) {
			trap_FS_FOpenFile( g_log.string, &level.logFile, FS_APPEND_SYNC );
		} else {
			trap_FS_FOpenFile( g_log.string, &level.logFile, FS_APPEND );
		}
		if ( !level.logFile ) {
			G_Printf( "WARNING: Couldn't open logfile: %s\n", g_log.string );
		} else {
			char	serverinfo[MAX_INFO_STRING];

			trap_GetServerinfo( serverinfo, sizeof( serverinfo ) );

			G_LogPrintf("------------------------------------------------------------\n" );
			G_LogPrintf("InitGame: %s\n", serverinfo );
		}
	} else {
		G_Printf( "Not logging to disk.\n" );
	}

	level.isLithium = ( g_lithium.integer && ( g_gametype.integer <= GT_TEAM || g_gametype.integer == GT_1FCTF ) ) ? qtrue : qfalse;

	G_InitWorldSession();

	// initialize all entities for this game
	memset( g_entities, 0, MAX_GENTITIES * sizeof(g_entities[0]) );
	level.gentities = g_entities;

	// initialize all clients for this game
	level.maxclients = g_maxclients.integer;
	memset( g_clients, 0, MAX_CLIENTS * sizeof(g_clients[0]) );
	level.clients = g_clients;

	memset( g_clientStats, 0, MAX_CLIENTS * sizeof(g_clientStats[0]) );
	level.clientStats = g_clientStats;

	// set client fields on player ents
	for ( i=0 ; i<level.maxclients ; i++ ) {
		g_entities[i].client = level.clients + i;
		g_entities[i].client->lastMessageTime = 0;
		if ( g_gametype.integer == GT_PORTAL ) {
			g_entities[i].inMinigame = 0;
			g_entities[i].votedGametype = -1;
		}
	}

	// always leave room for the max number of clients,
	// even if they aren't all used, so numbers inside that
	// range are NEVER anything but clients
	level.num_entities = MAX_CLIENTS;

	trap_SetConfigstring( CS_INTERMISSION, "0" );
	G_LoadMotdFile();
	trap_SetConfigstring( CS_MOTD_EXT, level.motdText );

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		level.roundNumber = -2;
		level.roundCountdown = qtrue;
		level.roundInit = qtrue;
		level.roundWinner = -1;
	}
	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		level.lastRuneTeam = -1;
	}

	// let the server system know where the entites are
	trap_LocateGameData( level.gentities, level.num_entities, sizeof( gentity_t ), 
		&level.clients[0].ps, sizeof( level.clients[0] ) );

	// reserve some spots for dead player bodies
	InitBodyQue();

	ClearRegisteredItems();

	if ( g_gametype.integer == GT_PORTAL ) {
		G_ParseDisabledPortals();
		if ( p_disableLastPlayedPortals.integer ) {
			G_ParseDisabledPortalTemp();
		}
	}

	// parse the key/value pairs and spawn gentities
	G_SpawnEntitiesFromString();

	// general initialization
	G_FindTeams();

	// make sure we have flags for CTF, etc
	if( g_gametype.integer >= GT_TEAM ) {
		G_CheckTeamItems();
	}

	SaveRegisteredItems();

	G_Printf ("-----------------------------------\n");

	if( g_gametype.integer == GT_SINGLE_PLAYER || trap_Cvar_VariableIntegerValue( "com_buildScript" ) ) {
		G_ModelIndex( SP_PODIUM_MODEL );
		G_SoundIndex( "sound/player/gurp1.wav" );
		G_SoundIndex( "sound/player/gurp2.wav" );
	}

	if ( trap_Cvar_VariableIntegerValue( "bot_enable" ) ) {
		BotAISetup( restart );
		BotAILoadMap( restart );
		G_InitBots( restart );
	} else {
		G_LoadArenas();
	}

	G_RemapTeamShaders();

	if ( g_gametype.integer == GT_PORTAL ) {
		trap_Cvar_Set( "g_teamautojoin", "1" );
	}
	if ( g_gametype.integer != GT_CCTF && g_weaponRespawn.integer == 0 ) {
		trap_Cvar_Set( "g_weaponRespawn", "5" );
	}
	if ( g_gametype.integer == GT_PORTAL ) {
		G_PickPortalMinigame();
		G_InitPortalConfigstrings();
	}
	level.portalVoteState = 0;

	if ( !level.warmupTime && g_gametype.integer != GT_PORTAL ) {
		trap_SendServerCommand( -1, "print \"Match has begun!\n\"" );
	}
	if ( !level.warmupTime && g_gametype.integer != GT_PORTAL ) {
		trap_SendServerCommand( -1, "record \"1\"" );
	}

	Team_CountDeathmatchSpawns();
	G_LoadArenaConfig();

	if ( g_gametype.integer == GT_CCTF ) {
		G_SpawnBonusQuad( TEAM_RED );
		G_SpawnBonusQuad( TEAM_BLUE );
	}
}



/*
=================
G_ShutdownGame
=================
*/
void G_ShutdownGame( int restart ) {
	G_Printf ("==== ShutdownGame ====\n");

	if ( level.logFile ) {
		G_LogPrintf("ShutdownGame:\n" );
		G_LogPrintf("------------------------------------------------------------\n" );
		trap_FS_FCloseFile( level.logFile );
	}

	// write all the client session data so we can get it back
	G_WriteSessionData();

	if ( trap_Cvar_VariableIntegerValue( "bot_enable" ) ) {
		BotAIShutdown( restart );
	}
}



//===================================================================

#ifndef GAME_HARD_LINKED
// this is only here so the functions in q_shared.c and bg_*.c can link

void QDECL Com_Error ( int level, const char *error, ... ) {
	va_list		argptr;
	char		text[1024];

	va_start (argptr, error);
	vsprintf (text, error, argptr);
	va_end (argptr);

	G_Error( "%s", text);
}

void QDECL Com_Printf( const char *msg, ... ) {
	va_list		argptr;
	char		text[1024];

	va_start (argptr, msg);
	vsprintf (text, msg, argptr);
	va_end (argptr);

	G_Printf ("%s", text);
}

#endif

/*
========================================================================

PLAYER COUNTING / SCORE SORTING

========================================================================
*/

/*
=============
AddTournamentPlayer

If there are less than two tournament players, put a
spectator in the game and restart
=============
*/
void AddTournamentPlayer( void ) {
	int			i;
	gclient_t	*client;
	gclient_t	*nextInLine;

	if ( level.numPlayingClients >= 2 ) {
		return;
	}

	// never change during intermission
	if ( level.intermissiontime ) {
		return;
	}

	nextInLine = NULL;

	for ( i = 0 ; i < level.maxclients ; i++ ) {
		client = &level.clients[i];
		if ( client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( client->sess.sessionTeam != TEAM_SPECTATOR ) {
			continue;
		}
		// never select the dedicated follow or scoreboard clients
		if ( client->sess.spectatorState == SPECTATOR_SCOREBOARD || 
			client->sess.spectatorClient < 0  ) {
			continue;
		}

		if ( !nextInLine || client->sess.spectatorTime < nextInLine->sess.spectatorTime ) {
			nextInLine = client;
		}
	}

	if ( !nextInLine ) {
		return;
	}

	level.warmupTime = -1;

	// set them to free-for-all team
	SetTeam( &g_entities[ nextInLine - level.clients ], "f" );
}

/*
=======================
RemoveTournamentLoser

Make the loser a spectator at the back of the line
=======================
*/
void RemoveTournamentLoser( void ) {
	int			clientNum;

	if ( level.numPlayingClients != 2 ) {
		return;
	}

	clientNum = level.sortedClients[1];

	if ( level.clients[ clientNum ].pers.connected != CON_CONNECTED ) {
		return;
	}

	// make them a spectator
	SetTeam( &g_entities[ clientNum ], "s" );
}

/*
=======================
RemoveTournamentWinner
=======================
*/
void RemoveTournamentWinner( void ) {
	int			clientNum;

	if ( level.numPlayingClients != 2 ) {
		return;
	}

	clientNum = level.sortedClients[0];

	if ( level.clients[ clientNum ].pers.connected != CON_CONNECTED ) {
		return;
	}

	// make them a spectator
	SetTeam( &g_entities[ clientNum ], "s" );
}

/*
=======================
AdjustTournamentScores
=======================
*/
void AdjustTournamentScores( void ) {
	int			clientNum;

	clientNum = level.sortedClients[0];
	if ( level.clients[ clientNum ].pers.connected == CON_CONNECTED ) {
		level.clients[ clientNum ].sess.wins++;
		ClientUserinfoChanged( clientNum );
	}

	clientNum = level.sortedClients[1];
	if ( level.clients[ clientNum ].pers.connected == CON_CONNECTED ) {
		level.clients[ clientNum ].sess.losses++;
		ClientUserinfoChanged( clientNum );
	}

}

/*
=============
SortRanksByEfficiency
=============
*/
static int QDECL SortRanksByEfficiency( const void *a, const void *b ) {
	gclient_t	*ca, *cb;
	float		ea, eb;

	ca = &level.clients[*(int *)a];
	cb = &level.clients[*(int *)b];

	// sort special clients last
	if ( ca->sess.spectatorState == SPECTATOR_SCOREBOARD || ca->sess.spectatorClient < 0 ) {
		return 1;
	}
	if ( cb->sess.spectatorState == SPECTATOR_SCOREBOARD || cb->sess.spectatorClient < 0  ) {
		return -1;
	}

	// then connecting clients
	if ( ca->pers.connected == CON_CONNECTING ) {
		return 1;
	}
	if ( cb->pers.connected == CON_CONNECTING ) {
		return -1;
	}

	// then spectators
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ca->sess.realTeam == TEAM_SPECTATOR && cb->sess.realTeam == TEAM_SPECTATOR ) {
			if ( ca->sess.spectatorTime < cb->sess.spectatorTime ) {
				return -1;
			}
			if ( ca->sess.spectatorTime > cb->sess.spectatorTime ) {
				return 1;
			}
			return 0;
		}
	} else {
		if ( ca->sess.sessionTeam == TEAM_SPECTATOR && cb->sess.sessionTeam == TEAM_SPECTATOR ) {
			if ( ca->sess.spectatorTime < cb->sess.spectatorTime ) {
				return -1;
			}
			if ( ca->sess.spectatorTime > cb->sess.spectatorTime ) {
				return 1;
			}
			return 0;
		}
	}
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ca->sess.realTeam == TEAM_SPECTATOR ) {
			return 1;
		}
	} else {
		if ( ca->sess.sessionTeam == TEAM_SPECTATOR ) {
			return 1;
		}
	}
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( cb->sess.realTeam == TEAM_SPECTATOR ) {
			return -1;
		}
	} else {
		if ( cb->sess.sessionTeam == TEAM_SPECTATOR ) {
			return -1;
		}
	}

	// then sort by efficiency
	ea = G_ClientEfficiency( ca );
	eb = G_ClientEfficiency( cb );
	if ( ea > eb ) {
		return -1;
	}
	if ( ea < eb ) {
		return 1;
	}
	return 0;
}

/*
============
CalculateEfficiencyRanks
============
*/
static void CalculateEfficiencyRanks( void ) {
	int		i;

	level.follow1 = -1;
	level.follow2 = -1;
	level.numConnectedClients = 0;
	level.numNonSpectatorClients = 0;
	level.numPlayingClients = 0;
	level.numVotingClients = 0;		// don't count bots
	for ( i = 0; i < TEAM_NUM_TEAMS; i++ ) {
		level.numteamVotingClients[i] = 0;
	}
	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if ( level.clients[i].pers.connected != CON_DISCONNECTED ) {
			level.sortedClients[level.numConnectedClients] = i;
			level.numConnectedClients++;

			if ( !(g_entities[i].r.svFlags & SVF_BOT) && level.clients[i].pers.connected == CON_CONNECTED ) {
				level.numVotingClients++;
			}

			if ( level.clients[i].sess.sessionTeam != TEAM_SPECTATOR ||
				( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
				  level.clients[i].sess.realTeam != TEAM_SPECTATOR ) ) {
				level.numNonSpectatorClients++;

				// decide if this should be auto-followed
				if ( level.clients[i].pers.connected == CON_CONNECTED ) {
					level.numPlayingClients++;
					if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
						if ( level.clients[i].sess.sessionTeam == TEAM_RED ||
							( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
							  level.clients[i].sess.realTeam == TEAM_RED ) ) {
							level.numteamVotingClients[0]++;
						} else if ( level.clients[i].sess.sessionTeam == TEAM_BLUE ||
							( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
							  level.clients[i].sess.realTeam == TEAM_RED ) ) {
							level.numteamVotingClients[1]++;
						}
					}
					if ( level.follow1 == -1 ) {
						level.follow1 = i;
					} else if ( level.follow2 == -1 ) {
						level.follow2 = i;
					}
				}
			}
		}
	}

	qsort( level.sortedClients, level.numConnectedClients,
		sizeof(level.sortedClients[0]), SortRanksByEfficiency );
}

/*
=============
SortRanks

=============
*/
int QDECL SortRanks( const void *a, const void *b ) {
	gclient_t	*ca, *cb;

	ca = &level.clients[*(int *)a];
	cb = &level.clients[*(int *)b];

	// sort special clients last
	if ( ca->sess.spectatorState == SPECTATOR_SCOREBOARD || ca->sess.spectatorClient < 0 ) {
		return 1;
	}
	if ( cb->sess.spectatorState == SPECTATOR_SCOREBOARD || cb->sess.spectatorClient < 0  ) {
		return -1;
	}

	// then connecting clients
	if ( ca->pers.connected == CON_CONNECTING ) {
		return 1;
	}
	if ( cb->pers.connected == CON_CONNECTING ) {
		return -1;
	}


	// then spectators
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ca->sess.realTeam == TEAM_SPECTATOR && cb->sess.realTeam == TEAM_SPECTATOR ) {
			if ( ca->sess.spectatorTime < cb->sess.spectatorTime ) {
				return -1;
			}
			if ( ca->sess.spectatorTime > cb->sess.spectatorTime ) {
				return 1;
			}
			return 0;
		}
	} else {
		if ( ca->sess.sessionTeam == TEAM_SPECTATOR && cb->sess.sessionTeam == TEAM_SPECTATOR ) {
			if ( ca->sess.spectatorTime < cb->sess.spectatorTime ) {
				return -1;
			}
			if ( ca->sess.spectatorTime > cb->sess.spectatorTime ) {
				return 1;
			}
			return 0;
		}
	}
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ca->sess.realTeam == TEAM_SPECTATOR ) {
			return 1;
		}
	} else {
		if ( ca->sess.sessionTeam == TEAM_SPECTATOR ) {
			return 1;
		}
	}
	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( cb->sess.realTeam == TEAM_SPECTATOR ) {
			return -1;
		}
	} else {
		if ( cb->sess.sessionTeam == TEAM_SPECTATOR ) {
			return -1;
		}
	}

	// then sort by score
	if ( ca->ps.persistant[PERS_SCORE]
		> cb->ps.persistant[PERS_SCORE] ) {
		return -1;
	}
	if ( ca->ps.persistant[PERS_SCORE]
		< cb->ps.persistant[PERS_SCORE] ) {
		return 1;
	}
	return 0;
}

/*
============
CalculateRanks

Recalculates the score ranks of all players
This will be called on every client connect, begin, disconnect, death,
and team change.
============
*/
void CalculateRanks( void ) {
	int		i;
	int		rank;
	int		score;
	int		newScore;
	gclient_t	*cl;

	level.follow1 = -1;
	level.follow2 = -1;
	level.numConnectedClients = 0;
	level.numNonSpectatorClients = 0;
	level.numPlayingClients = 0;
	level.numVotingClients = 0;		// don't count bots
	for ( i = 0; i < TEAM_NUM_TEAMS; i++ ) {
		level.numteamVotingClients[i] = 0;
	}
	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if ( level.clients[i].pers.connected != CON_DISCONNECTED ) {
			level.sortedClients[level.numConnectedClients] = i;
			level.numConnectedClients++;

			if ( !(g_entities[i].r.svFlags & SVF_BOT) && level.clients[i].pers.connected == CON_CONNECTED ) {
				level.numVotingClients++;
			}

			if ( level.clients[i].sess.sessionTeam != TEAM_SPECTATOR ||
				( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
				  level.clients[i].sess.realTeam != TEAM_SPECTATOR ) ) {
				level.numNonSpectatorClients++;
			
				// decide if this should be auto-followed
				if ( level.clients[i].pers.connected == CON_CONNECTED ) {
					level.numPlayingClients++;
					if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
						if ( level.clients[i].sess.sessionTeam == TEAM_RED ||
							( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
							  level.clients[i].sess.realTeam == TEAM_RED ) ) {
							level.numteamVotingClients[0]++;
						} else if ( level.clients[i].sess.sessionTeam == TEAM_BLUE ||
							( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
							  level.clients[i].sess.realTeam == TEAM_RED ) ) {
							level.numteamVotingClients[1]++;
						}
					}
					if ( level.follow1 == -1 ) {
						level.follow1 = i;
					} else if ( level.follow2 == -1 ) {
						level.follow2 = i;
					}
				}
			}
		}
	}

	qsort( level.sortedClients, level.numConnectedClients, 
		sizeof(level.sortedClients[0]), SortRanks );

	// set the rank value for all clients that are connected and not spectators
	if ( g_gametype.integer >= GT_TEAM && g_gametype.integer != GT_PORTAL ) {
		// in team games, rank is just the order of the teams, 0=red, 1=blue, 2=tied
		for ( i = 0;  i < level.numConnectedClients; i++ ) {
			cl = &level.clients[ level.sortedClients[i] ];
			if ( level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE] ) {
				cl->ps.persistant[PERS_RANK] = 2;
			} else if ( level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE] ) {
				cl->ps.persistant[PERS_RANK] = 0;
			} else {
				cl->ps.persistant[PERS_RANK] = 1;
			}
		}
	} else {	
		rank = -1;
		score = 0;
		for ( i = 0;  i < level.numPlayingClients; i++ ) {
			cl = &level.clients[ level.sortedClients[i] ];
			newScore = cl->ps.persistant[PERS_SCORE];
			if ( i == 0 || newScore != score ) {
				rank = i;
				// assume we aren't tied until the next client is checked
				level.clients[ level.sortedClients[i] ].ps.persistant[PERS_RANK] = rank;
			} else {
				// we are tied with the previous client
				level.clients[ level.sortedClients[i-1] ].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
				level.clients[ level.sortedClients[i] ].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
			score = newScore;
			if ( g_gametype.integer == GT_SINGLE_PLAYER && level.numPlayingClients == 1 ) {
				level.clients[ level.sortedClients[i] ].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
		}
	}

	// set the CS_SCORES1/2 configstrings, which will be visible to everyone
	if ( g_gametype.integer >= GT_TEAM && g_gametype.integer != GT_PORTAL ) {
		trap_SetConfigstring( CS_SCORES1, va("%i", level.teamScores[TEAM_RED] ) );
		trap_SetConfigstring( CS_SCORES2, va("%i", level.teamScores[TEAM_BLUE] ) );
	} else {
		if ( level.numConnectedClients == 0 ) {
			trap_SetConfigstring( CS_SCORES1, va("%i", SCORE_NOT_PRESENT) );
			trap_SetConfigstring( CS_SCORES2, va("%i", SCORE_NOT_PRESENT) );
		} else if ( level.numConnectedClients == 1 ) {
			trap_SetConfigstring( CS_SCORES1, va("%i", level.clients[ level.sortedClients[0] ].ps.persistant[PERS_SCORE] ) );
			trap_SetConfigstring( CS_SCORES2, va("%i", SCORE_NOT_PRESENT) );
		} else {
			trap_SetConfigstring( CS_SCORES1, va("%i", level.clients[ level.sortedClients[0] ].ps.persistant[PERS_SCORE] ) );
			trap_SetConfigstring( CS_SCORES2, va("%i", level.clients[ level.sortedClients[1] ].ps.persistant[PERS_SCORE] ) );
		}
	}

	// see if it is time to end the level
	CheckExitRules();

	// if we are at the intermission, send the new info to everyone
	if ( level.intermissiontime ) {
		SendScoreboardMessageToAllClients();
	}
}


/*
========================================================================

MAP CHANGING

========================================================================
*/

/*
========================
SendScoreboardMessageToAllClients

Do this at BeginIntermission time and whenever ranks are recalculated
due to enters/exits/forced team changes
========================
*/
void SendScoreboardMessageToAllClients( void ) {
	int		i;

	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if ( level.clients[ i ].pers.connected == CON_CONNECTED ) {
			DeathmatchScoreboardMessage( g_entities + i );
			G_SendScoreStats( g_entities + i );
		}
	}
}

/*
========================
MoveClientToIntermission

When the intermission starts, this will be called for all players.
If a new client connects, this will be called after the spawn function.
========================
*/
void MoveClientToIntermission( gentity_t *ent ) {
	// take out of follow mode if needed
	if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
		StopFollowing( ent );
	}


	// move to the spot
	VectorCopy( level.intermission_origin, ent->s.origin );
	VectorCopy( level.intermission_origin, ent->client->ps.origin );
	VectorCopy (level.intermission_angle, ent->client->ps.viewangles);
	ent->client->ps.pm_type = PM_INTERMISSION;

	// clean up powerup info
	memset( ent->client->ps.powerups, 0, sizeof(ent->client->ps.powerups) );

	ent->client->ps.eFlags = 0;
	ent->s.eFlags = 0;
	ent->s.eType = ET_GENERAL;
	ent->s.modelindex = 0;
	ent->s.loopSound = 0;
	ent->s.event = 0;
	ent->r.contents = 0;
}

/*
==================
FindIntermissionPoint

This is also used for spectator spawns
==================
*/
void FindIntermissionPoint( void ) {
	gentity_t	*ent, *target;
	vec3_t		dir;

	// find the intermission spot
	ent = NULL;
	while ( ( ent = G_Find (ent, FOFS(classname), "info_player_intermission") ) != NULL ) {
		if ( !level.hasArenaConfig ) {
			break;
		}
		if ( ent->arena == level.arenaConfig.arenas[level.selectedArena].number ) {
			break;
		}
	}
	if ( !ent ) {	// the map creator forgot to put in an intermission point...
		SelectSpawnPoint ( vec3_origin, level.intermission_origin, level.intermission_angle );
	} else {
		VectorCopy (ent->s.origin, level.intermission_origin);
		VectorCopy (ent->s.angles, level.intermission_angle);
		// if it has a target, look towards it
		if ( ent->target ) {
			target = G_PickTarget( ent->target );
			if ( target ) {
				VectorSubtract( target->s.origin, level.intermission_origin, dir );
				vectoangles( dir, level.intermission_angle );
			}
		}
	}

}

/*
==================
BeginIntermission
==================
*/
void BeginIntermission( void ) {
	int			i;
	gentity_t	*client;

	if ( level.intermissiontime ) {
		return;		// already active
	}

	// if in tournement mode, change the wins / losses
	if ( g_gametype.integer == GT_TOURNAMENT ) {
		AdjustTournamentScores();
	}

	level.intermissiontime = level.time;
	FindIntermissionPoint();

#ifdef MISSIONPACK
	if (g_singlePlayer.integer) {
		trap_Cvar_Set("ui_singlePlayerActive", "0");
		UpdateTournamentInfo();
	}
#else
	// if single player game
	if ( g_gametype.integer == GT_SINGLE_PLAYER ) {
		UpdateTournamentInfo();
		SpawnModelsOnVictoryPads();
	}
#endif

	// free active missiles and grapples before moving clients to intermission
	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		if ( g_entities[i].s.eType == ET_MISSILE || g_entities[i].s.eType == ET_GRAPPLE ) {
			G_FreeEntity( &g_entities[i] );
		}
	}

	// move all clients to the intermission point
	for (i=0 ; i< level.maxclients ; i++) {
		client = g_entities + i;
		if (!client->inuse)
			continue;
		// respawn if dead
		if (client->health <= 0) {
			respawn(client);
		}
		if ( !client->client->isBot ) {
			StopFollowing( client );
		}
		MoveClientToIntermission( client );
	}

	// send the current scoring to all clients
	SendScoreboardMessageToAllClients();

}


/*
=============
ExitLevel

When the intermission has been exited, the server is either killed
or moved to a new level based on the "nextmap" cvar 

=============
*/
void ExitLevel (void) {
	int		i;
	gclient_t *cl;

	//bot interbreeding
	BotInterbreedEndMatch();

	// if we are running a tournement map, kick the loser to spectator status,
	// which will automatically grab the next spectator and restart
	if ( g_gametype.integer == GT_TOURNAMENT ) {
		if ( !level.restarted ) {
			RemoveTournamentLoser();
			trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
			level.restarted = qtrue;
			level.changemap = NULL;
			level.intermissiontime = 0;
			level.portalTourneyRound++;
		}
		return;
	}

	if ( g_gametype.integer == GT_PORTAL ) {
		char cmd[MAX_STRING_CHARS];
		char gtBuf[4];

		if ( !p_gametypeVote.integer ) {
			Com_sprintf( gtBuf, sizeof( gtBuf ), "%i", p_defaultGametype.integer );
			trap_Cvar_Set( "g_gametype", gtBuf );
		} else {
			Com_sprintf( gtBuf, sizeof( gtBuf ), "%i", level.portalVoteGametype & 255 );
			if ( level.portalVoteGametype & 256 ) {
				trap_Cvar_Set( "g_lithium", "1" );
			} else {
				trap_Cvar_Set( "g_lithium", "0" );
			}
			if ( level.portalVoteGametype & 512 ) {
				trap_Cvar_Set( "g_offhandGrapple", "1" );
			} else {
				trap_Cvar_Set( "g_offhandGrapple", "0" );
			}
			if ( level.portalVoteGametype & 1024 ) {
				trap_Cvar_Set( "g_instagib", "1" );
			} else {
				trap_Cvar_Set( "g_instagib", "0" );
			}
			if ( level.portalVoteGametype & 2048 ) {
				trap_Cvar_Set( "g_runes", "0" );
			} else {
				trap_Cvar_Set( "g_runes", "1" );
			}
			trap_Cvar_Set( "g_gametype", gtBuf );
		}

		if ( strlen( level.portalVoteMap ) ) {
			if ( strstr( level.portalVoteMap, "Episode " ) ) {
				G_PortalExecEpisode( level.portalVoteMap );
				Com_sprintf( cmd, sizeof( cmd ), "vstr episode_map1\n" );
			} else {
				Com_sprintf( cmd, sizeof( cmd ), "map %s\n", level.portalVoteMap );
			}
		} else {
			Com_sprintf( cmd, sizeof( cmd ), "map %s\n", "q3ctf3" );
		}

		trap_SendConsoleCommand( EXEC_APPEND, cmd );
		level.changemap = NULL;
		level.intermissiontime = 0;
	} else {
		if ( p_enablePortal.integer == 1 ) {
			G_GotoPortal();
		} else {
			trap_SendConsoleCommand( EXEC_APPEND, "vstr nextmap\n" );
		}
		level.changemap = NULL;
		level.intermissiontime = 0;
	}

	// reset all the scores so we don't enter the intermission again
	level.teamScores[TEAM_RED] = 0;
	level.teamScores[TEAM_BLUE] = 0;

	if ( !g_matchMode.integer && g_keepTeams.integer != 1 &&
		g_gametype.integer >= GT_TEAM && g_gametype.integer != GT_PORTAL ) {
		int num = level.numConnectedClients;

		if ( g_keepTeams.integer == 0 ) {
			for ( i = 0; i < num; i++ ) {
				cl = &level.clients[level.sortedClients[i]];
				if ( cl->pers.connected != CON_CONNECTED ) {
					continue;
				}
				cl->sess.sessionTeam = TEAM_SPECTATOR;
				cl->sess.realTeam = TEAM_SPECTATOR;
			}
		}
		if ( g_keepTeams.integer == 2 ) {
			CalculateEfficiencyRanks();
			if ( level.numPlayingClients > 0 ) {
				int team;

				team = OtherTeam( level.clients[level.sortedClients[0]].sess.sessionTeam );
				if ( team != TEAM_RED && team != TEAM_BLUE ) {
					team = TEAM_RED;
				}
				num = level.numPlayingClients;
				for ( i = 0; i < num; i++ ) {
					cl = &level.clients[level.sortedClients[i]];
					cl->sess.sessionTeam = (team_t)team;
					cl->sess.realTeam = (team_t)team;
					if ( i != 1 || ( num % 2 ) == 0 ) {
						team = OtherTeam( team );
					}
				}
			}
		}
	}

	for ( i=0 ; i< g_maxclients.integer ; i++ ) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		cl->ps.persistant[PERS_SCORE] = 0;
	}

	// we need to do this here before chaning to CON_CONNECTING
	G_WriteSessionData();

	// change all client states to connecting, so the early players into the
	// next level will know the others aren't done reconnecting
	for (i=0 ; i< g_maxclients.integer ; i++) {
		if ( level.clients[i].pers.connected == CON_CONNECTED ) {
			level.clients[i].pers.connected = CON_CONNECTING;
		}
	}
}

/*
=================
G_LogPrintf

Print to the logfile with a time stamp if it is open
=================
*/
void QDECL G_LogPrintf( const char *fmt, ... ) {
	va_list		argptr;
	char		string[1024];
	int			min, tens, sec;

	sec = level.time / 1000;

	min = sec / 60;
	sec -= min * 60;
	tens = sec / 10;
	sec -= tens * 10;

	Com_sprintf( string, sizeof(string), "%3i:%i%i ", min, tens, sec );

	va_start( argptr, fmt );
	vsprintf( string +7 , fmt,argptr );
	va_end( argptr );

	if ( g_dedicated.integer ) {
		G_Printf( "%s", string + 7 );
	}

	if ( !level.logFile ) {
		return;
	}

	trap_FS_Write( string, strlen( string ), level.logFile );
}

/*
================
LogExit

Append information about this game to the log file
================
*/
void LogExit( const char *string ) {
	int				i, numSorted;
	gclient_t		*cl;
	char			serverinfo[MAX_INFO_STRING];
	char			mapname[64];
#ifdef MISSIONPACK // bk001205
	qboolean won = qtrue;
#endif
	trap_GetServerinfo( serverinfo, sizeof( serverinfo ) );
	Q_strncpyz( mapname, Info_ValueForKey( serverinfo, "mapname" ), sizeof( mapname ) );
	trap_SendServerCommand( -1, va( "print \"Map: %s\n\"", mapname ) );
	if ( g_gametype.integer >= GT_TEAM && g_gametype.integer != GT_PORTAL ) {
		trap_SendServerCommand( -1, va( "print \"^1Red^7 score: %d, ^4Blue^7 score: %d\n\"",
			level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE] ) );
		G_SendPreciseStats( NULL, -1 );
	}

	G_LogPrintf( "Exit: %s\n", string );

	level.intermissionQueued = level.time;

	// this will keep the clients from playing any voice sounds
	// that will get cut off when the queued intermission starts
	trap_SetConfigstring( CS_INTERMISSION, "1" );

	// don't send more than 32 scores (FIXME?)
	numSorted = level.numConnectedClients;
	if ( numSorted > 32 ) {
		numSorted = 32;
	}

	if ( g_gametype.integer >= GT_TEAM ) {
		G_LogPrintf( "red:%i  blue:%i\n",
			level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE] );
	}

	for (i=0 ; i < numSorted ; i++) {
		int		ping;

		cl = &level.clients[level.sortedClients[i]];

		if ( cl->sess.sessionTeam == TEAM_SPECTATOR ) {
			continue;
		}
		if ( cl->pers.connected == CON_CONNECTING ) {
			continue;
		}

		ping = cl->ps.ping < 999 ? cl->ps.ping : 999;

		G_LogPrintf( "score: %i  ping: %i  client: %i %s\n", cl->ps.persistant[PERS_SCORE], ping, level.sortedClients[i],	cl->pers.netname );
#ifdef MISSIONPACK
		if (g_singlePlayer.integer && g_gametype.integer == GT_TOURNAMENT) {
			if (g_entities[cl - level.clients].r.svFlags & SVF_BOT && cl->ps.persistant[PERS_RANK] == 0) {
				won = qfalse;
			}
		}
#endif

	}

#ifdef MISSIONPACK
	if (g_singlePlayer.integer) {
		if (g_gametype.integer >= GT_CTF) {
			won = level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE];
		}
		trap_SendConsoleCommand( EXEC_APPEND, (won) ? "spWin\n" : "spLose\n" );
	}
#endif


}


/*
=================
CheckIntermissionExit

The level will stay at the intermission for a minimum of 5 seconds
If all players wish to continue, the level will then exit.
If one or more players have not acknowledged the continue, the game will
wait 10 seconds before going on.
=================
*/
void CheckIntermissionExit( void ) {
	int			ready, notReady;
	int			i;
	gclient_t	*cl;
	int			readyMask;
	static qboolean sentStats = qfalse;
	static qboolean sentShot = qfalse;
	static qboolean sentRec = qfalse;
	static qboolean sentHighscores = qfalse;

	if ( g_gametype.integer == GT_SINGLE_PLAYER ) {
		return;
	}

	if ( G_CountConnectedClients( qfalse ) == 0 && p_enablePortal.integer == 1 ) {
		ExitLevel();
	}

	// see which players are ready
	ready = 0;
	notReady = 0;
	readyMask = 0;
	for (i=0 ; i< g_maxclients.integer ; i++) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( g_entities[cl->ps.clientNum].r.svFlags & SVF_BOT ) {
			continue;
		}

		if ( cl->readyToExit ) {
			ready++;
			if ( i < 16 ) {
				readyMask |= 1 << i;
			}
		} else {
			notReady++;
		}
	}

	// copy the readyMask to each player's stats so
	// it can be displayed on the scoreboard
	for (i=0 ; i< g_maxclients.integer ; i++) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		cl->ps.stats[STAT_CLIENTS_READY] = readyMask;
	}

	// 1s into intermission: send individual stats to each client
	if ( level.time > level.intermissiontime + 1000 && g_gametype.integer != GT_PORTAL && !sentStats ) {
		for ( i = 0; i < level.maxclients; i++ ) {
			G_SendStatsTable( &g_entities[i], qfalse );
		}
		sentStats = qtrue;
	}

	// 2s into intermission: trigger client auto-screenshot
	if ( level.time > level.intermissiontime + 2000 && g_gametype.integer != GT_PORTAL && !sentShot ) {
		trap_SendServerCommand( -1, "screenshot \"0\"" );
		sentShot = qtrue;
	}

	// 20s into intermission: stop client auto-record
	if ( level.time > level.intermissiontime + 20000 && g_gametype.integer != GT_PORTAL && !sentRec ) {
		trap_SendServerCommand( -1, "record \"0\"" );
		sentRec = qtrue;
	}

	if ( g_matchMode.integer ) {
		if ( level.numPlayingClients == 0 ) {
			trap_SendConsoleCommand( EXEC_APPEND, "set g_matchMode 0\n" );
			trap_SetConfigstring( CS_MATCHMODE, "0" );
			trap_SendConsoleCommand( EXEC_APPEND, "set g_lockedTeams 0\n" );
			trap_SetConfigstring( CS_LOCKEDTEAMS, "0" );
			trap_SendConsoleCommand( EXEC_APPEND, "set g_coaching 0\n" );
			trap_SetConfigstring( CS_COACHING, "0" );
			trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
			level.restarted = qtrue;
			trap_SendServerCommand( -1, "print \"^2Admin: Matchmode is now ^1OFF^2.\n\"" );
			ExitLevel();
		} else {
			if ( !notReady && level.time > level.intermissiontime + 5000 ) {
				trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
				level.restarted = qtrue;
			}
			return;
		}
	}

	if ( g_gametype.integer == GT_PORTAL ) {
		if ( level.time < level.intermissiontime + 5000 ) {
			return;
		}
		ExitLevel();
		return;
	}

	if ( g_highscores.integer && g_gametype.integer != GT_PORTAL && g_gametype.integer != GT_TOURNAMENT ) {
		G_UpdateHighscores( 1 );
		G_UpdateHighscores( 2 );
		if ( g_gametype.integer > GT_TEAM && g_gametype.integer != GT_PORTAL && g_gametype.integer != GT_ARENA ) {
			G_UpdateHighscores( 3 );
		}
		if ( level.time > level.intermissiontime + 15000 && !sentHighscores ) {
			sentHighscores = qtrue;
			trap_SetConfigstring( CS_INTERMISSION, "2" );
		}
	}

	if ( g_highscores.integer && g_gametype.integer != GT_PORTAL && g_gametype.integer != GT_TOURNAMENT ) {
		if ( level.time < level.intermissiontime + 25000 ) {
			return;
		}
		ExitLevel();
		return;
	}

	// never exit in less than five seconds
	if ( level.time < level.intermissiontime + 5000 ) {
		return;
	}

	// if nobody wants to go, clear timer
	if ( !ready ) {
		level.readyToExit = qfalse;
		return;
	}

	// if everyone wants to go, go now
	if ( !notReady ) {
		ExitLevel();
		return;
	}

	// the first person to ready starts the ten second timeout
	if ( !level.readyToExit ) {
		level.readyToExit = qtrue;
		level.exitTime = level.time;
	}

	// if we have waited ten seconds since at least one player
	// wanted to exit, go ahead
	if ( level.time < level.exitTime + 10000 ) {
		return;
	}

	ExitLevel();
}

/*
=============
ScoreIsTied
=============
*/
qboolean ScoreIsTied( void ) {
	int		a, b;

	if ( level.numPlayingClients < 2 ) {
		return qfalse;
	}
	if ( !g_overtime.integer ) {
		return qfalse;
	}
	
	if ( g_gametype.integer >= GT_TEAM ) {
		return level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE];
	}

	a = level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE];
	b = level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE];

	return a == b;
}

qboolean CTFS_ScoreIsTied( void ) {
	int		a, b;

	if ( level.numPlayingClients < 2 ) {
		return qfalse;
	}
	if ( ( level.roundNumber % 2 ) != 0 ) {
		return qtrue;
	}

	if ( g_gametype.integer >= GT_TEAM ) {
		return level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE];
	}

	a = level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE];
	b = level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE];

	return a == b;
}

/*
=================
CheckExitRules

There will be a delay between the time the exit is qualified for
and the time everyone is moved to the intermission spot, so you
can see the last frag.
=================
*/
void CheckExitRules( void ) {
 	int			i;
	gclient_t	*cl;

	// if at the intermission, wait for all non-bots to
	// signal ready, then go to next level
	if ( level.intermissiontime ) {
		CheckIntermissionExit ();
		return;
	}

	if ( p_enablePortal.integer && g_gametype.integer != GT_PORTAL ) {
		if ( G_CountConnectedClients( qfalse ) == 0 ) {
			if ( !level.emptyServerPortalTime ) {
				level.emptyServerPortalTime = level.time + 120000;
			} else if ( level.emptyServerPortalTime < level.time ) {
				G_ResetDisabledPortalTemp();
				G_GotoPortal();
			}
		}
	}

	if ( level.warmupTime ) {
		return;
	}

	if ( p_enablePortal.integer && g_gametype.integer == GT_TOURNAMENT &&
		( level.portalTourneyRound / 2 ) >= p_tourneyRounds.integer ) {
		level.portalTourneyRound = 0;
		trap_SendServerCommand( -1, "print \"p_tourneyRounds roundlimit hit.\n\"" );
		G_GotoPortal();
	}

	if ( level.intermissionQueued ) {
		if ( g_gametype.integer == GT_PORTAL ) {
			if ( level.time - level.intermissionQueued >= 0 ) {
				level.intermissionQueued = 0;
				BeginIntermission();
			}
			return;
		}
		if ( level.time - level.intermissionQueued >= INTERMISSION_DELAY_TIME ) {
			level.intermissionQueued = 0;
			BeginIntermission();
		}
		return;
	}

	if ( g_matchMode.integer ) {
		if ( level.numConnectedClients == 0 ) {
			if ( !level.emptyMatchModeTime ) {
				level.emptyMatchModeTime = level.time;
			}
			if ( level.time - level.emptyMatchModeTime > 30000 ) {
				trap_SendConsoleCommand( EXEC_APPEND, "set g_matchMode 0\n" );
				trap_SetConfigstring( CS_MATCHMODE, "0" );
				trap_SendConsoleCommand( EXEC_APPEND, "set g_lockedTeams 0\n" );
				trap_SetConfigstring( CS_LOCKEDTEAMS, "0" );
				trap_SendConsoleCommand( EXEC_APPEND, "set g_coaching 0\n" );
				trap_SetConfigstring( CS_COACHING, "0" );
				trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
				level.restarted = qtrue;
				trap_SendServerCommand( -1, "print \"^2Admin: Matchmode is now ^1OFF^2.\n\"" );
			}
		} else {
			level.emptyMatchModeTime = 0;
		}
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		return;
	}

	// check for sudden death
	if ( ScoreIsTied() && g_gametype.integer != GT_PORTAL ) {
		// always wait for sudden death
		return;
	}

	if ( g_timelimit.integer && !level.warmupTime && g_gametype.integer != GT_PORTAL ) {
		if ( level.time - level.startTime >= g_timelimit.integer*60000 ) {
			trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"");
			LogExit( "Timelimit hit." );
			return;
		}
	}

	if ( g_gametype.integer == GT_PORTAL && level.portalVoteComplete ) {
		int		winPortal;
		char	mapBuf[MAX_TOKEN_CHARS];

		if ( p_gametypeVote.integer ) {
			if ( !level.portalGtVoteTransitioned ) {
				level.portalGtVoteTransitioned = qtrue;
				G_PortalStartGametypeVote();
				winPortal = G_PortalPickWinningMap();
				G_PortalSetupMapGametypes( winPortal );

				if ( p_enablePortal.integer == 2 ) {
					int ep = 4;
					const char *cname = gameCvarTable[G_FindFirstPortalCvarIndex() + winPortal - 1].cvarName;
					if ( !strcmp( cname, "p_portalMap01" ) ) ep = 1;
					else if ( !strcmp( cname, "p_portalMap09" ) ) ep = 2;
					else if ( !strcmp( cname, "p_portalMap17" ) ) ep = 3;
					else if ( !strcmp( cname, "p_portalMap25" ) ) ep = 4;

					if ( p_disableLastPlayedPortals.integer ) {
						trap_Cvar_Set( "p_disablePortalTemp", va( "%d", ep ) );
					}
					trap_SendServerCommand( -1, va( "displaychampion episode%i", ep ) );
					trap_SendServerCommand( -1, va( "print \"^3Episode %i^7 has won the election!\n\"", ep ) );
					strcpy( level.portalVoteMap, va( "Episode %i", ep ) );
				} else {
					G_RecordPlayedPortal( winPortal );
					G_SplitString( gameCvarTable[G_FindFirstPortalCvarIndex() + winPortal - 1].vmCvar->string, mapBuf, 0, ';' );
					trap_SendServerCommand( -1, va( "displaychampion %s", mapBuf ) );
					trap_SendServerCommand( -1, va( "cp \"%s has won the election!\"", mapBuf ) );
					strcpy( level.portalVoteMap, mapBuf );
				}
			}
		} else {
			winPortal = G_PortalPickWinningMap();

			if ( p_enablePortal.integer == 2 ) {
				int ep = 4;
				const char *cname = gameCvarTable[G_FindFirstPortalCvarIndex() + winPortal - 1].cvarName;
				if ( !strcmp( cname, "p_portalMap01" ) ) ep = 1;
				else if ( !strcmp( cname, "p_portalMap09" ) ) ep = 2;
				else if ( !strcmp( cname, "p_portalMap17" ) ) ep = 3;
				else if ( !strcmp( cname, "p_portalMap25" ) ) ep = 4;

				trap_SendServerCommand( -1, va( "print \"^3Episode %i^7 has won the election!\"", ep ) );
				strcpy( level.portalVoteMap, va( "Episode %i", ep ) );
				trap_SendServerCommand( -1, "print \"Episode voting complete.\n\"" );
				LogExit( "Map voting complete." );
			} else {
				G_RecordPlayedPortal( winPortal );
				G_SplitString( gameCvarTable[G_FindFirstPortalCvarIndex() + winPortal - 1].vmCvar->string, mapBuf, 0, ';' );
				trap_SendServerCommand( -1, va( "print \"%s%s%s has won the election!\n\"", "^3", mapBuf, "^7" ) );
				strcpy( level.portalVoteMap, mapBuf );
				trap_SendServerCommand( -1, "print \"Map voting complete.\n\"" );
				LogExit( "Map voting complete." );
			}
		}
	}

	if ( g_gametype.integer == GT_PORTAL ) {
		int votedCount = 0;
		qboolean allVoted = qtrue;

		for ( i = 0; i < level.maxclients; i++ ) {
			gentity_t *ent = &g_entities[i];
			if ( ent->client->pers.connected != CON_CONNECTED ) {
				continue;
			}
			if ( ent->client->sess.sessionTeam == TEAM_RED || ent->client->sess.sessionTeam == TEAM_BLUE ) {
				if ( ent->inMinigame == 3 ) {
					votedCount++;
				} else {
					allVoted = qfalse;
					break;
				}
			}
		}
		if ( allVoted && votedCount > 0 ) {
			G_PortalFinishGametypeVote();
		}
	}

	if ( g_gametype.integer == GT_PORTAL ) {
		if ( level.portalVoteState == 2 && level.portalGtVoteStartTime &&
			( level.time / 1000 ) >= ( level.portalGtVoteStartTime / 1000 ) + 20 ) {
			G_PortalFinishGametypeVote();
		}
	}

	if ( level.numPlayingClients < 2 ) {
		return;
	}

	if ( g_gametype.integer < GT_CTF && g_fraglimit.integer ) {
		if ( level.teamScores[TEAM_RED] >= g_fraglimit.integer ) {
			trap_SendServerCommand( -1, "print \"Red hit the fraglimit.\n\"" );
			LogExit( "Fraglimit hit." );
			return;
		}

		if ( level.teamScores[TEAM_BLUE] >= g_fraglimit.integer ) {
			trap_SendServerCommand( -1, "print \"Blue hit the fraglimit.\n\"" );
			LogExit( "Fraglimit hit." );
			return;
		}

		for ( i=0 ; i< g_maxclients.integer ; i++ ) {
			cl = level.clients + i;
			if ( cl->pers.connected != CON_CONNECTED ) {
				continue;
			}
			if ( cl->sess.sessionTeam != TEAM_FREE ) {
				continue;
			}

			if ( cl->ps.persistant[PERS_SCORE] >= g_fraglimit.integer ) {
				LogExit( "Fraglimit hit." );
				trap_SendServerCommand( -1, va("print \"%s" S_COLOR_WHITE " hit the fraglimit.\n\"",
					cl->pers.netname ) );
				return;
			}
		}
	}

	if ( g_gametype.integer >= GT_CTF && g_capturelimit.integer ) {
		if ( level.teamScores[TEAM_RED] >= g_capturelimit.integer ) {
			trap_SendServerCommand( -1, "print \"Red hit the capturelimit.\n\"" );
			LogExit( "Capturelimit hit." );
			return;
		}

		if ( level.teamScores[TEAM_BLUE] >= g_capturelimit.integer ) {
			trap_SendServerCommand( -1, "print \"Blue hit the capturelimit.\n\"" );
			LogExit( "Capturelimit hit." );
			return;
		}
	}
}



/*
========================================================================

FUNCTIONS CALLED EVERY FRAME

========================================================================
*/


static void G_ResetCTFSRoundTimer( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( ent->client->pers.connected == CON_DISCONNECTED ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->client->ps.powerups[PW_BLUEFLAG] ) {
			ent->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
		if ( ent->client->ps.powerups[PW_REDFLAG] ) {
			ent->client->ps.powerups[PW_REDFLAG] = 0;
		}
	}

	level.lastRoundWinner = level.roundWinner;
	trap_SetConfigstring( CS_TIMER, va( "duration\\%d\\start\\0", g_ctfsRoundTimeLimit.integer ) );
}

static void G_ClearCTFSRoundFlags( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( ent->client->pers.connected == CON_DISCONNECTED ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		ent->client->ps.powerups[PW_REDFLAG] = 0;
		ent->client->ps.powerups[PW_BLUEFLAG] = 0;
	}
}

static qboolean CheckCTFSExitRules( void ) {
	if ( !level.roundNumber ) {
		return qfalse;
	}

	if ( g_pointlimit.integer && !ScoreIsTied() ) {
		if ( g_ctfsQuickMatchEnd.integer && !g_matchMode.integer ) {
			if ( level.teamScores[TEAM_RED] >= g_pointlimit.integer &&
				 level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE] &&
				 ( level.roundNumber % 2 ) == 1 ) {
				CalculateRanks();
				trap_SendServerCommand( -1, "print \"Pointlimit hit.\n\"" );
				LogExit( "Pointlimit hit." );
				return qtrue;
			}
			if ( level.teamScores[TEAM_BLUE] >= g_pointlimit.integer &&
				 ( level.teamScores[TEAM_BLUE] - level.teamScores[TEAM_RED] ) > 4 &&
				 ( level.roundNumber % 2 ) == 1 ) {
				CalculateRanks();
				trap_SendServerCommand( -1, "print \"Pointlimit hit.\n\"" );
				LogExit( "Pointlimit hit." );
				return qtrue;
			}
		}
		if ( ( level.roundNumber % 2 ) == 0 &&
			 ( level.teamScores[TEAM_RED] >= g_pointlimit.integer ||
			   level.teamScores[TEAM_BLUE] >= g_pointlimit.integer ) ) {
			CalculateRanks();
			trap_SendServerCommand( -1, "print \"Pointlimit hit.\n\"" );
			LogExit( "Pointlimit hit." );
			return qtrue;
		}
	}

	if ( g_timelimit.integer && !ScoreIsTied() ) {
		if ( level.time - level.startTime >= g_timelimit.integer * 60000 ) {
			if ( g_ctfsQuickMatchEnd.integer && !g_matchMode.integer ) {
				if ( level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE] && ( level.roundNumber % 2 ) == 1 ) {
					CalculateRanks();
					trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"" );
					LogExit( "Timelimit hit." );
					return qtrue;
				}
				if ( ( level.teamScores[TEAM_RED] - level.teamScores[TEAM_BLUE] ) > 4 && ( level.roundNumber % 2 ) == 0 ) {
					CalculateRanks();
					trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"" );
					LogExit( "Timelimit hit." );
					return qtrue;
				}
				if ( ( level.teamScores[TEAM_BLUE] - level.teamScores[TEAM_RED] ) > 4 ) {
					CalculateRanks();
					trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"" );
					LogExit( "Timelimit hit." );
					return qtrue;
				}
				return qfalse;
			}
			CalculateRanks();
			trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"" );
			LogExit( "Timelimit hit." );
			return qtrue;
		}
	}

	return qfalse;
}

static void CheckCTFS( void ) {
	int		i;
	int		defTeam, offTeam;
	int		info = 0;

	if ( level.intermissiontime ) {
		level.roundStarted = qfalse;
		CheckIntermissionExit();
		return;
	}

	if ( g_botQuickRound.integer ) {
		qboolean hasHuman = qfalse;
		qboolean hasBot = qfalse;
		char tsBuf[16];

		for ( i = 0; i < MAX_CLIENTS; i++ ) {
			gentity_t *e = &g_entities[i];
			if ( !e->client ) continue;
			if ( e->client->sess.sessionTeam != TEAM_RED && e->client->sess.sessionTeam != TEAM_BLUE ) continue;
			if ( e->r.svFlags & SVF_BOT ) {
				hasBot = qtrue;
			} else {
				hasHuman = qtrue;
			}
		}
		if ( !hasHuman && hasBot ) {
			trap_Cvar_VariableStringBuffer( "timescale", tsBuf, 6 );
			if ( atof( tsBuf ) != 2.5f ) {
				trap_Cvar_Set( "timescale", "2.5" );
			}
		} else {
			trap_Cvar_VariableStringBuffer( "timescale", tsBuf, 6 );
			if ( atof( tsBuf ) != 1.0f ) {
				trap_Cvar_Set( "timescale", "1.0" );
			}
		}
	}

	if ( p_enablePortal.integer && g_gametype.integer != GT_PORTAL ) {
		if ( G_CountConnectedClients( qfalse ) == 0 ) {
			if ( !level.emptyServerPortalTime ) {
				level.emptyServerPortalTime = level.time + 120000;
			} else if ( level.emptyServerPortalTime < level.time ) {
				G_GotoPortal();
			}
		}
	}

	if ( level.warmupTime ) {
		return;
	}

	if ( level.roundInit ) {
		level.roundInit = qfalse;
		level.roundNextStartTime = level.time + 500;
		level.roundCheckTeamTime = level.time + 5000;
	} else if ( !level.roundStarted ) {
		return;
	}

	if ( level.time > level.roundCheckTeamTime ) {
		if ( Team_PlayerCount( TEAM_RED ) < 1 || Team_PlayerCount( TEAM_BLUE ) < 1 ) {
			level.roundStarted = qfalse;
			level.warmupTime = 1;
			return;
		}
	}

	if ( ( level.roundNumber % 2 ) == 0 ) {
		defTeam = TEAM_RED;
		offTeam = TEAM_BLUE;
	} else {
		defTeam = TEAM_BLUE;
		offTeam = TEAM_RED;
	}

	if ( level.roundNextStartTime >= level.time ) {
		level.roundStarted = qtrue;
		level.roundPreStart = qtrue;
		return;
	}

	if ( level.roundPreStart ) {
		level.roundPreStart = qfalse;
		level.roundCountdown = qtrue;
		level.roundCountdownTime = level.time + 5000;
		level.roundFlagWasCaptured = qfalse;
		level.roundNumber++;

		if ( level.roundNumber >= 0 ) {
			// Safe carrier bonus check for previous round
			if ( level.lastRoundWinner == TEAM_RED && !level.roundFlagDropped && level.roundFlagTaken &&
				 ( level.roundNumber % 2 ) == 0 &&
				 ( level.roundFlagCaptured || level.roundLastDefenderSuicided ||
				   ( level.roundFlagHoldBonusTime && level.time > level.roundFlagHoldBonusTime ) ) ) {
				level.teamScores[TEAM_RED]++;
				level.scoreDirty = qtrue;
			} else if ( level.lastRoundWinner == TEAM_BLUE && !level.roundFlagDropped && level.roundFlagTaken &&
				 ( level.roundNumber % 2 ) == 1 &&
				 ( level.roundFlagCaptured || level.roundLastDefenderSuicided ||
				   ( level.roundFlagHoldBonusTime && level.time > level.roundFlagHoldBonusTime ) ) ) {
				level.teamScores[TEAM_BLUE]++;
				level.scoreDirty = qtrue;
			}
		}

		if ( CheckCTFSExitRules() ) {
			return;
		}

		if ( level.roundNumber >= 0 ) {
			if ( level.lastRoundWinner == TEAM_RED ) {
				info = 1;
				if ( !level.roundFlagDropped && level.roundFlagTaken && ( level.roundNumber % 2 ) == 0 &&
					 ( level.roundFlagCaptured || level.roundLastDefenderSuicided ||
					   ( level.roundFlagHoldBonusTime && level.time > level.roundFlagHoldBonusTime ) ) ) {
					info = 4;
				}
			} else if ( level.lastRoundWinner == TEAM_BLUE ) {
				info = 2;
				if ( !level.roundFlagDropped && level.roundFlagTaken && ( level.roundNumber % 2 ) == 1 &&
					 ( level.roundFlagCaptured || level.roundLastDefenderSuicided ||
					   ( level.roundFlagHoldBonusTime && level.time > level.roundFlagHoldBonusTime ) ) ) {
					info = 5;
				}
			}
		}

		level.roundLastDefenderSuicided = qfalse;
		level.roundFlagCaptured = qfalse;
		level.roundFlagHoldBonusTime = 0;
		level.roundFlagTaken = qfalse;
		level.roundFlagDropped = qfalse;
		if ( level.roundNumber < 0 ) {
			level.roundNumber = 0;
		}

		for ( i = 0; i < MAX_GENTITIES; i++ ) {
			if ( g_entities[i].s.eType == ET_MISSILE ) {
				G_FreeEntity( &g_entities[i] );
			}
		}

		trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\round\\%d\\info\\%d", 1, level.roundNumber, info ) );
		Team_SetupCTFSFlags();
		Team_StartNewRound();
		Team_ResetFlag( TEAM_BLUE );
		Team_ResetFlag( TEAM_RED );
		CalculateRanks();
	}

	if ( level.roundCountdownTime > level.time ) {
		return;
	}

	if ( level.roundCountdown ) {
		level.roundStarted = qtrue;
		level.roundCountdown = qfalse;
		level.roundStartTime = level.time;
		trap_SetConfigstring( CS_TIMER, va( "duration\\%d\\start\\%d", g_ctfsRoundTimeLimit.integer, level.roundStartTime ) );
		trap_SendServerCommand( -1, "print \"Round starts!\n\"" );
		G_LogPrintf( "Round starts!\n" );
		trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d", 3 ) );
		return;
	}

	if ( level.roundEnding ) {
		if ( level.roundEndWaitTime >= level.time ) {
			if ( level.roundFlagCaptured ) {
				level.roundFlagCaptured = qfalse;
				level.roundFlagWasCaptured = qtrue;
				level.roundEndWaitTime = level.time;
				trap_SendServerCommand( -1, va( "cp \"Flag captured!\nOffensive team wins!\"" ) );
				level.roundBonusPending = qtrue;
				level.roundWinner = offTeam;
			}
			return;
		}

		level.roundEnding = qfalse;
		if ( Team_AliveCount( offTeam ) == 0 && Team_AliveCount( defTeam ) == 0 && !level.roundBonusPending ) {
			level.roundNextStartTime = level.time + 2000;
			level.roundWinner = defTeam;
			trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\team\\%d\\info\\%d", 2, defTeam, ( !level.roundFlagDropped && level.roundFlagTaken ) ? 1 : 0 ) );
			G_ResetCTFSRoundTimer();
			G_ClearCTFSRoundFlags();
			CalculateRanks();
			return;
		}
		if ( level.roundBonusPending ) {
			level.roundBonusPending = qfalse;
			if ( level.roundWinner == offTeam ) {
				level.teamScores[offTeam] += 2;
				level.scoreDirty = qtrue;
				trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\team\\%d\\info\\%d", 2, offTeam, ( !level.roundFlagDropped && level.roundFlagTaken ) ? 1 : 0 ) );
			} else {
				trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\team\\%d\\info\\%d", 2, defTeam, ( !level.roundFlagDropped && level.roundFlagTaken ) ? 1 : 0 ) );
			}
			G_ResetCTFSRoundTimer();
			G_ClearCTFSRoundFlags();
			level.roundNextStartTime = level.time + 2000;
			CalculateRanks();
			return;
		}
		if ( Team_AliveCount( offTeam ) == 0 ) {
			level.roundNextStartTime = level.time + 2000;
			level.roundWinner = defTeam;
			trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\team\\%d\\info\\%d", 2, defTeam, ( !level.roundFlagDropped && level.roundFlagTaken ) ? 1 : 0 ) );
			G_ResetCTFSRoundTimer();
			G_ClearCTFSRoundFlags();
			CalculateRanks();
			return;
		}
		if ( Team_AliveCount( defTeam ) == 0 ) {
			level.roundNextStartTime = level.time + 2000;
			level.roundWinner = offTeam;
			level.teamScores[offTeam] += 2;
			level.scoreDirty = qtrue;
			trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\team\\%d\\info\\%d", 2, offTeam, ( !level.roundFlagDropped && level.roundFlagTaken ) ? 1 : 0 ) );
			G_ResetCTFSRoundTimer();
			G_ClearCTFSRoundFlags();
			CalculateRanks();
			return;
		}
		return;
	}

	if ( level.time > level.roundStartTime + g_ctfsRoundTimeLimit.integer * 1000 ) {
		level.roundEnding = qtrue;
		level.roundEndWaitTime = level.time;
		trap_SendServerCommand( -1, va( "cp \"Round timelimit hit!\nDefensive team wins!\"" ) );
		level.roundBonusPending = qtrue;
		level.roundWinner = defTeam;
		for ( i = 0; i < level.maxclients; i++ ) {
			gentity_t *e = &g_entities[i];
			if ( e->client->sess.sessionTeam == offTeam ) {
				e->health = -100;
				e->client->ps.stats[STAT_HEALTH] = -100;
				player_die( e, NULL, NULL, 1000000, MOD_TIMELIMIT );
			}
		}
	}

	if ( level.roundFlagCaptured ) {
		level.roundFlagCaptured = qfalse;
		level.roundFlagWasCaptured = qtrue;
		level.roundEnding = qtrue;
		level.roundEndWaitTime = level.time;
		trap_SendServerCommand( -1, va( "cp \"Flag captured!\nOffensive team wins!\"" ) );
		level.roundBonusPending = qtrue;
		level.roundWinner = offTeam;
	}

	if ( Team_AliveCount( offTeam ) == 0 ) {
		level.roundEnding = qtrue;
		level.roundEndWaitTime = level.time + 2000;
	}
	if ( Team_AliveCount( defTeam ) == 0 ) {
		level.roundEnding = qtrue;
		level.roundEndWaitTime = level.time + 2000;
	}
}

static qboolean CheckArenaExitRules( void ) {
	if ( p_enablePortal.integer && g_gametype.integer != GT_PORTAL ) {
		if ( G_CountConnectedClients( qfalse ) == 0 ) {
			if ( !level.emptyServerPortalTime ) {
				level.emptyServerPortalTime = level.time + 120000;
			} else if ( level.emptyServerPortalTime < level.time ) {
				G_GotoPortal();
			}
		}
	}

	if ( level.warmupTime ) {
		return qfalse;
	}

	if ( g_roundlimit.integer ) {
		if ( level.teamScores[TEAM_RED] >= g_roundlimit.integer ||
			 level.teamScores[TEAM_BLUE] >= g_roundlimit.integer ) {
			CalculateRanks();
			trap_SendServerCommand( -1, va( "cp \"%s team wins!\"",
				( level.roundWinner == TEAM_RED ) ? "^1RED^7" : "^4BLUE^7" ) );
			if ( g_arenaRoundLimitExit.integer ) {
				LogExit( "Roundlimit hit." );
			} else if ( g_timelimit.integer && level.time - level.startTime >= g_timelimit.integer * 60000 ) {
				LogExit( "Timelimit hit." );
			} else {
				level.roundNextStartTime = level.time + 10000;
				level.roundNumber = -1;
				trap_SetConfigstring( CS_INTERMISSION, "3" );
				SendScoreboardMessageToAllClients();
			}
			return qtrue;
		}
	} else if ( g_timelimit.integer ) {
		if ( level.time - level.startTime >= g_timelimit.integer * 60000 ) {
			CalculateRanks();
			trap_SendServerCommand( -1, "print \"Timelimit hit.\n\"" );
			LogExit( "Timelimit hit." );
			return qtrue;
		}
	}

	return qfalse;
}

static void CheckArena( void ) {
	int i;
	int info = 0;

	if ( level.intermissiontime ) {
		level.roundStarted = qfalse;
		CheckIntermissionExit();
		return;
	}
	if ( level.warmupTime ) {
		return;
	}

	if ( level.roundInit ) {
		level.roundInit = qfalse;
		level.roundNextStartTime = level.time + 500;
		level.roundCheckTeamTime = level.time + 5000;
	} else if ( !level.roundStarted ) {
		return;
	}

	if ( level.time > level.roundCheckTeamTime ) {
		if ( Team_PlayerCount( TEAM_RED ) < 1 || Team_PlayerCount( TEAM_BLUE ) < 1 ) {
			level.roundStarted = qfalse;
			level.warmupTime = 1;
			return;
		}
	}

	if ( level.roundNextStartTime > level.time ) {
		level.roundStarted = qtrue;
		level.roundPreStart = qtrue;
		return;
	}

	if ( level.roundPreStart ) {
		level.roundPreStart = qfalse;
		level.roundCountdownTime = level.time + 5000;
		level.roundCountdown = qtrue;
		level.roundNumber++;

		if ( level.roundNumber == 0 ) {
			level.teamScores[TEAM_RED] = 0;
			level.teamScores[TEAM_BLUE] = 0;
			trap_SetConfigstring( CS_INTERMISSION, "0" );
		}

		if ( CheckArenaExitRules() ) {
			return;
		}

		if ( level.roundNumber >= 0 ) {
			if ( level.roundWinner == TEAM_RED ) info = 1;
			else if ( level.roundWinner == TEAM_BLUE ) info = 2;
			else if ( level.roundWinner == -1 ) info = 3;
			else info = 0;
		}
		if ( level.roundNumber < 0 ) {
			level.roundNumber = 0;
		}

		for ( i = 0; i < MAX_GENTITIES; i++ ) {
			if ( g_entities[i].s.eType == ET_MISSILE ) {
				G_FreeEntity( &g_entities[i] );
			}
		}

		trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d\\round\\%d\\info\\%d", 1, level.roundNumber, info ) );
		Team_StartNewRound();
	}

	if ( level.roundCountdownTime > level.time ) {
		return;
	}

	if ( level.roundCountdown ) {
		level.roundStarted = qtrue;
		level.roundCountdown = qfalse;
		level.roundStartTime = level.time;
		trap_SendServerCommand( -1, "print \"Round starts!\n\"" );
		G_LogPrintf( "Round starts!\n" );
		trap_SetConfigstring( CS_CTFSINFO, va( "type\\%d", 3 ) );
		return;
	}

	if ( level.roundEnding ) {
		if ( level.roundEndWaitTime >= level.time ) {
			return;
		}
		level.roundEnding = qfalse;
		if ( Team_AliveCount( TEAM_RED ) == 0 && Team_AliveCount( TEAM_BLUE ) == 0 ) {
			level.roundNextStartTime = level.time + 100;
			level.roundWinner = -1;
			level.roundNumber--;
			CalculateRanks();
			return;
		}
		if ( Team_AliveCount( TEAM_RED ) == 0 ) {
			level.roundNextStartTime = level.time + 100;
			level.roundWinner = TEAM_BLUE;
			level.teamScores[TEAM_BLUE]++;
			level.scoreDirty = qtrue;
			CalculateRanks();
			return;
		}
		if ( Team_AliveCount( TEAM_BLUE ) == 0 ) {
			level.roundNextStartTime = level.time + 100;
			level.roundWinner = TEAM_RED;
			level.teamScores[TEAM_RED]++;
			level.scoreDirty = qtrue;
			CalculateRanks();
			return;
		}
		return;
	}

	if ( Team_AliveCount( TEAM_RED ) == 0 || Team_AliveCount( TEAM_BLUE ) == 0 ) {
		level.roundEnding = qtrue;
		level.roundEndWaitTime = level.time + 2000;
	}
}

/*
=============
CheckTournament

Once a frame, check for changes in tournement player state
=============
*/
void CheckTournament( void ) {
	// check because we run 3 game frames before calling Connect and/or ClientBegin
	// for clients on a map_restart
	if ( level.numPlayingClients == 0 ) {
		return;
	}

	if ( g_gametype.integer == GT_TOURNAMENT ) {

		// pull in a spectator if needed
		if ( level.numPlayingClients < 2 ) {
			AddTournamentPlayer();
		}

		// if we don't have two players, go back to "waiting for players"
		if ( level.numPlayingClients != 2 ) {
			if ( level.warmupTime != -1 ) {
				level.warmupTime = -1;
				trap_SetConfigstring( CS_WARMUP, va("%i", level.warmupTime) );
				G_LogPrintf( "Warmup:\n" );
			}
			return;
		}

		if ( level.warmupTime == 0 ) {
			return;
		}

		// if the warmup is changed at the console, restart it
		if ( g_warmup.modificationCount != level.warmupModificationCount ) {
			level.warmupModificationCount = g_warmup.modificationCount;
			level.warmupTime = -1;
		}

		// if all players have arrived, start the countdown
		if ( level.warmupTime < 0 ) {
			if ( level.numPlayingClients == 2 ) {
				// fudge by -1 to account for extra delays
				level.warmupTime = level.time + ( g_warmup.integer - 1 ) * 1000;
				trap_SetConfigstring( CS_WARMUP, va("%i", level.warmupTime) );
			}
			return;
		}

		// if the warmup time has counted down, restart
		if ( level.time > level.warmupTime ) {
			level.warmupTime += 10000;
			trap_Cvar_Set( "g_restarted", "1" );
			trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
			level.restarted = qtrue;
			return;
		}
	} else if ( g_gametype.integer != GT_SINGLE_PLAYER && level.warmupTime != 0 ) {
		int		counts[TEAM_NUM_TEAMS];
		qboolean	notEnough = qfalse;

		if ( g_gametype.integer > GT_TEAM ) {
			if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
				counts[TEAM_BLUE] = Team_PlayerCount( TEAM_BLUE );
				counts[TEAM_RED] = Team_PlayerCount( TEAM_RED );
			} else {
				counts[TEAM_BLUE] = TeamCount( -1, TEAM_BLUE );
				counts[TEAM_RED] = TeamCount( -1, TEAM_RED );
			}

			if (counts[TEAM_RED] < 1 || counts[TEAM_BLUE] < 1) {
				notEnough = qtrue;
			}
		} else if ( level.numPlayingClients < 2 ) {
			notEnough = qtrue;
		}

		if ( notEnough ) {
			if ( level.warmupTime != -1 ) {
				level.warmupTime = -1;
				trap_SetConfigstring( CS_WARMUP, va("%i", level.warmupTime) );
				if ( g_gametype.integer == GT_CTFS ) {
					trap_SetConfigstring( CS_TIMER, va( "duration\\%d\\start\\0", g_ctfsRoundTimeLimit.integer ) );
				}
				G_LogPrintf( "Warmup:\n" );
			}
			return; // still waiting for team members
		}

		if ( g_matchMode.integer && !level.matchReadyDone ) {
			level.warmupTime = -2;
			trap_SetConfigstring( CS_WARMUP, va( "%i", level.warmupTime ) );
			if ( Team_BlueReady() && Team_RedReady() ) {
				level.matchReadyDone = qtrue;
				trap_SetConfigstring( CS_MATCHMODE, "3" );
				Team_RespawnAllPlayers();
			} else {
				if ( level.time - level.lastMatchScoreboardTime > 1000 ) {
					SendScoreboardMessageToAllClients();
					trap_SetConfigstring( CS_MATCHMODE, "2" );
					level.lastMatchScoreboardTime = level.time;
				}
				return;
			}
		}

		if ( level.warmupTime == 0 ) {
			return;
		}

		// if the warmup is changed at the console, restart it
		if ( g_warmup.modificationCount != level.warmupModificationCount ) {
			level.warmupModificationCount = g_warmup.modificationCount;
			level.warmupTime = -1;
		}

		// if all players have arrived, start the countdown
		if ( level.warmupTime < 0 ) {
			// fudge by -1 to account for extra delays
			level.warmupTime = level.time + ( g_warmup.integer - 1 ) * 1000;
			if ( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
				 level.warmupTime - level.time <= 9000 ) {
				level.warmupTime = level.time + 9000;
			}
			trap_SetConfigstring( CS_WARMUP, va("%i", level.warmupTime) );
			return;
		}

		// if the warmup time has counted down, restart
		if ( level.time > level.warmupTime ) {
			level.warmupTime += 10000;
			trap_Cvar_Set( "g_restarted", "1" );
			trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
			level.restarted = qtrue;
			return;
		}
	}
}


/*
==================
CheckVote
==================
*/
void CheckVote( void ) {
	if ( level.voteExecuteTime && level.voteExecuteTime < level.time ) {
		level.voteExecuteTime = 0;
		if ( !strcmp( level.voteString, "GotoPortal" ) ) {
			G_GotoPortal();
		} else {
			G_LogPrintf( "VoteLog: vote passed (%s) called by %d\n", level.voteString, level.voteCallerClient );
			trap_SendConsoleCommand( EXEC_APPEND, va( "%s\n", level.voteString ) );
		}
		if ( strstr( level.voteString, "g_runes" ) || strstr( level.voteString, "g_lithium" ) ) {
			trap_SendServerCommand( -1, "vid_restart" );
		}
	}
	if ( !level.voteTime ) {
		return;
	}
	if ( level.time - level.voteTime >= VOTE_TIME ) {
		trap_SendServerCommand( -1, "print \"Vote failed.\n\"" );
	} else {
		if ( level.voteYes > level.numVotingClients/2 ) {
			// execute the command, then remove the vote
			trap_SendServerCommand( -1, "print \"Vote passed.\n\"" );
			level.voteExecuteTime = level.time + 3000;
			if ( level.voteCallerClient >= 0 && level.voteCallerClient < MAX_CLIENTS ) {
				level.clients[level.voteCallerClient].pers.voteCount--;
			}
		} else if ( level.voteNo >= level.numVotingClients/2 ) {
			// same behavior as a timeout
			trap_SendServerCommand( -1, "print \"Vote failed.\n\"" );
		} else {
			// still waiting for a majority
			return;
		}
	}
	level.voteTime = 0;
	trap_SetConfigstring( CS_VOTE_TIME, "" );

}

/*
==================
PrintTeam
==================
*/
void PrintTeam(int team, char *message) {
	int i;

	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		trap_SendServerCommand( i, message );
	}
}

/*
==================
SetLeader
==================
*/
void SetLeader(int team, int client) {
	int i;

	if ( level.clients[client].pers.connected == CON_DISCONNECTED ) {
		PrintTeam(team, va("print \"%s is not connected\n\"", level.clients[client].pers.netname) );
		return;
	}
	if (level.clients[client].sess.sessionTeam != team) {
		PrintTeam(team, va("print \"%s is not on the team anymore\n\"", level.clients[client].pers.netname) );
		return;
	}
	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		if (level.clients[i].sess.teamLeader) {
			level.clients[i].sess.teamLeader = qfalse;
			ClientUserinfoChanged(i);
		}
	}
	level.clients[client].sess.teamLeader = qtrue;
	ClientUserinfoChanged( client );
	PrintTeam(team, va("print \"%s is the new team leader\n\"", level.clients[client].pers.netname) );
}

/*
==================
CheckTeamLeader
==================
*/
void CheckTeamLeader( int team ) {
	int i;

	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		if (level.clients[i].sess.teamLeader)
			break;
	}
	if (i >= level.maxclients) {
		for ( i = 0 ; i < level.maxclients ; i++ ) {
			if (level.clients[i].sess.sessionTeam != team)
				continue;
			if (!(g_entities[i].r.svFlags & SVF_BOT)) {
				level.clients[i].sess.teamLeader = qtrue;
				break;
			}
		}
		for ( i = 0 ; i < level.maxclients ; i++ ) {
			if (level.clients[i].sess.sessionTeam != team)
				continue;
			level.clients[i].sess.teamLeader = qtrue;
			break;
		}
	}
}

/*
==================
CheckTeamVote
==================
*/
void CheckTeamVote( int team ) {
	int cs_offset;

	if ( team == TEAM_RED )
		cs_offset = 0;
	else if ( team == TEAM_BLUE )
		cs_offset = 1;
	else
		return;

	if ( !level.teamVoteTime[cs_offset] ) {
		return;
	}
	if ( level.time - level.teamVoteTime[cs_offset] >= VOTE_TIME ) {
		trap_SendServerCommand( -1, "print \"Team vote failed.\n\"" );
	} else {
		if ( level.teamVoteYes[cs_offset] > level.numteamVotingClients[cs_offset]/2 ) {
			// execute the command, then remove the vote
			trap_SendServerCommand( -1, "print \"Team vote passed.\n\"" );
			//
			if ( !Q_strncmp( "leader", level.teamVoteString[cs_offset], 6) ) {
				//set the team leader
				SetLeader(team, atoi(level.teamVoteString[cs_offset] + 7));
			}
			else {
				trap_SendConsoleCommand( EXEC_APPEND, va("%s\n", level.teamVoteString[cs_offset] ) );
			}
		} else if ( level.teamVoteNo[cs_offset] >= level.numteamVotingClients[cs_offset]/2 ) {
			// same behavior as a timeout
			trap_SendServerCommand( -1, "print \"Team vote failed.\n\"" );
		} else {
			// still waiting for a majority
			return;
		}
	}
	level.teamVoteTime[cs_offset] = 0;
	trap_SetConfigstring( CS_TEAMVOTE_TIME + cs_offset, "" );

}


/*
==================
CheckCvars
==================
*/
void CheckCvars( void ) {
	static int lastMod = -1;

	if ( g_password.modificationCount != lastMod ) {
		lastMod = g_password.modificationCount;
		if ( *g_password.string && Q_stricmp( g_password.string, "none" ) ) {
			trap_Cvar_Set( "g_needpass", "1" );
		} else {
			trap_Cvar_Set( "g_needpass", "0" );
		}
	}
}

/*
=============
G_RunThink

Runs thinking code for this frame if necessary
=============
*/
void G_RunThink (gentity_t *ent) {
	float	thinktime;

	thinktime = ent->nextthink;
	if (thinktime <= 0) {
		return;
	}
	if (thinktime > level.time) {
		return;
	}
	
	ent->nextthink = 0;
	if (!ent->think) {
		G_Error ( "NULL ent->think");
	}
	ent->think (ent);
}

/*
================
G_RunFrame

Advances the non-player objects in the world
================
*/
void G_RunFrame( int levelTime ) {
	int			i;
	gentity_t	*ent;
	int			msec;
int start, end;

	// if we are waiting for the level to restart, do nothing
	if ( level.restarted ) {
		return;
	}

	// check scheduled unpause
	if ( level.pauseResumeTime && level.time + level.pauseElapsed > level.pauseResumeTime ) {
		level.paused = qfalse;
		level.startTime += level.pauseElapsed;
		level.pauseTotal += level.pauseElapsed;
		trap_SetConfigstring( CS_PAUSED, "0" );
		level.pauseResumeTime = 0;
		trap_SetConfigstring( CS_LEVEL_START_TIME, va( "%i", level.startTime ) );
		trap_SetConfigstring( CS_TIMER, va( "duration\\%d\\start\\%d", g_ctfsRoundTimeLimit.integer, level.roundStartTime ) );
	}

	if ( level.paused ) {
		int delta = levelTime - level.pauseLastTime;
		int j;

		level.pauseLastTime = levelTime;
		level.pauseElapsed = levelTime - level.pauseStartTime;

		if ( g_gametype.integer == GT_CTFS ) {
			level.roundStartTime += delta;
			level.roundEndWaitTime += delta;
			level.roundCountdownTime += delta;
			level.roundNextStartTime += delta;
			if ( level.roundFlagHoldBonusTime ) {
				level.roundFlagHoldBonusTime += delta;
			}
		}
		if ( g_gametype.integer == GT_CCTF ) {
			if ( level.bonusQuadRedTime ) {
				level.bonusQuadRedTime += delta;
			}
			if ( level.bonusQuadBlueTime ) {
				level.bonusQuadBlueTime += delta;
			}
		}
		if ( level.warmupTime > 0 ) {
			level.warmupTime += delta;
		}
		level.lastSeeCarrierTime[0] += delta;
		level.lastSeeCarrierTime[1] += delta;
		level.lastSeeCarrierTime[2] += delta;

		ent = &g_entities[0];
		for ( i = 0; i < level.num_entities; i++, ent++ ) {
			if ( !ent->inuse ) {
				continue;
			}
			if ( ent->s.event ) {
				ent->eventTime += delta;
			}
			if ( ent->s.eType ) {
				ent->s.pos.trTime += delta;
			}
			if ( ent->think && ent->item && !ent->targetname && ent->nextthink > level.time ) {
				ent->nextthink += delta;
			}
			if ( ent->client ) {
				for ( j = 0; j < MAX_POWERUPS; j++ ) {
					if ( j == PW_REDFLAG || j == PW_BLUEFLAG || j == PW_NEUTRALFLAG ||
						( j >= PW_STRENGTH && j <= PW_GRAPPLE_RUNE ) ) {
						continue;
					}
					if ( ent->client->ps.powerups[j] > 0 ) {
						ent->client->ps.powerups[j] += delta;
					}
				}
				ent->client->inactivityTime += delta;
				ent->client->airOutTime += delta;
				ent->pain_debounce_time += delta;
			}
			if ( ent->timestamp ) {
				ent->timestamp += delta;
			}
		}
		return;
	}

	level.pauseLastTime = levelTime;
	level.framenum++;
	level.previousTime = level.time;
	level.time = levelTime;
	msec = level.time - level.previousTime;

	// get any cvar changes
	G_UpdateCvars();

	//
	// go through all allocated objects
	//
	start = trap_Milliseconds();
	ent = &g_entities[0];
	for (i=0 ; i<level.num_entities ; i++, ent++) {
		if ( !ent->inuse ) {
			continue;
		}

		if ( g_gametype.integer == GT_CCTF || g_gametype.integer == GT_CTF ||
			 g_gametype.integer == GT_1FCTF || level.isLithium ) {
			G_TrackMissingItems( ent );
		}

		// clear events that are too old
		if ( level.time - ent->eventTime > EVENT_VALID_MSEC ) {
			if ( ent->s.event ) {
				ent->s.event = 0;	// &= EV_EVENT_BITS;
				if ( ent->client ) {
					ent->client->ps.externalEvent = 0;
					ent->client->ps.events[0] = 0;
					ent->client->ps.events[1] = 0;
				}
			}
			if ( ent->freeAfterEvent ) {
				// tempEntities or dropped items completely go away after their event
				G_FreeEntity( ent );
				continue;
			} else if ( ent->unlinkAfterEvent ) {
				// items that will respawn will hide themselves after their pickup event
				ent->unlinkAfterEvent = qfalse;
				trap_UnlinkEntity( ent );
			}
		}

		// temporary entities don't think
		if ( ent->freeAfterEvent ) {
			continue;
		}

		if ( !ent->r.linked && ent->neverFree ) {
			continue;
		}

		if ( ent->s.eType == ET_MISSILE ) {
			G_RunMissile( ent );
			continue;
		}

		if ( ent->s.eType == ET_ITEM || ent->physicsObject ) {
			G_RunItem( ent );
			continue;
		}

		if ( ent->s.eType == ET_MOVER ) {
			G_RunMover( ent );
			continue;
		}

		if ( i < MAX_CLIENTS ) {
			G_RunClient( ent );
			continue;
		}

		G_RunThink( ent );
	}
end = trap_Milliseconds();

	if ( g_gametype.integer == GT_CCTF || g_gametype.integer == GT_CTF ||
		 g_gametype.integer == GT_1FCTF || level.isLithium ) {
		if ( level.lastSeenRune[0] && level.time > level.lastSeenRune[0] + 60000 ) {
			G_RespawnMissingRune( PW_STRENGTH );
		}
		if ( level.lastSeenRune[1] && level.time > level.lastSeenRune[1] + 60000 ) {
			G_RespawnMissingRune( PW_HASTE_RUNE );
		}
		if ( level.lastSeenRune[2] && level.time > level.lastSeenRune[2] + 60000 ) {
			G_RespawnMissingRune( PW_REGEN_RUNE );
		}
		if ( level.lastSeenRune[3] && level.time > level.lastSeenRune[3] + 60000 ) {
			G_RespawnMissingRune( PW_RESISTANCE );
		}
		if ( level.lastSeenRune[4] && level.time > level.lastSeenRune[4] + 60000 ) {
			G_RespawnMissingRune( PW_VAMPIRE );
		}
		if ( level.lastSeenRune[5] && level.time > level.lastSeenRune[5] + 60000 ) {
			G_RespawnMissingRune( PW_GRAPPLE_RUNE );
		}
		if ( level.lastSeenFlag[0] && level.time > level.lastSeenFlag[0] + 5000 ) {
			G_RespawnMissingFlag( PW_REDFLAG );
		}
		if ( level.lastSeenFlag[1] && level.time > level.lastSeenFlag[1] + 5000 ) {
			G_RespawnMissingFlag( PW_BLUEFLAG );
		}
		if ( level.lastSeenFlag[2] && level.time > level.lastSeenFlag[2] + 5000 ) {
			G_RespawnMissingFlag( PW_NEUTRALFLAG );
		}
	}

	if ( g_cctfBonusQuadTime.integer && !g_instagib.integer && g_gametype.integer == GT_CCTF ) {
		if ( level.teamScores[TEAM_RED] - level.teamScores[TEAM_BLUE] > 1 ) {
			if ( !level.bonusQuadBlueActive ) {
				level.bonusQuadBlueActive = qtrue;
				level.bonusQuadBlueTime = level.time + 1000 * g_cctfBonusQuadTime.integer;
			} else if ( level.bonusQuadBlueTime && level.bonusQuadBlueTime - 10000 < level.time ) {
				G_ActivateBonusQuad( TEAM_BLUE );
				level.bonusQuadBlueTime = 0;
			}
		} else {
			level.bonusQuadBlueActive = qfalse;
			level.bonusQuadBlueTime = 0;
			if ( level.bonusQuadBlue ) {
				level.bonusQuadBlue->r.svFlags |= SVF_NOCLIENT;
				level.bonusQuadBlue->s.eFlags |= EF_NODRAW;
				level.bonusQuadBlue->r.contents = 0;
				if ( level.bonusQuadBlue->think == G_BonusQuadWarningThink ||
					 level.bonusQuadBlue->think == RespawnItem ) {
					level.bonusQuadBlue->nextthink = 0;
					level.bonusQuadBlue->think = 0;
				}
			}
		}

		if ( level.teamScores[TEAM_BLUE] - level.teamScores[TEAM_RED] > 1 ) {
			if ( !level.bonusQuadRedActive ) {
				level.bonusQuadRedActive = qtrue;
				level.bonusQuadRedTime = level.time + 1000 * g_cctfBonusQuadTime.integer;
			} else if ( level.bonusQuadRedTime && level.bonusQuadRedTime - 10000 < level.time ) {
				G_ActivateBonusQuad( TEAM_RED );
				level.bonusQuadRedTime = 0;
			}
		} else {
			level.bonusQuadRedActive = qfalse;
			level.bonusQuadRedTime = 0;
			if ( level.bonusQuadRed ) {
				level.bonusQuadRed->r.svFlags |= SVF_NOCLIENT;
				level.bonusQuadRed->s.eFlags |= EF_NODRAW;
				level.bonusQuadRed->r.contents = 0;
				if ( level.bonusQuadRed->think == G_BonusQuadWarningThink ||
					 level.bonusQuadRed->think == RespawnItem ) {
					level.bonusQuadRed->nextthink = 0;
					level.bonusQuadRed->think = 0;
				}
			}
		}
	}

start = trap_Milliseconds();
	// perform final fixups on the players
	ent = &g_entities[0];
	for (i=0 ; i < level.maxclients ; i++, ent++ ) {
		if ( ent->inuse ) {
			ClientEndFrame( ent );
		}
	}
end = trap_Milliseconds();

	// see if it is time to do a tournement restart
	CheckTournament();

	// see if it is time to end the level
	CheckExitRules();

	// gametype-specific state machines
	if ( g_gametype.integer == GT_CTFS ) {
		CheckCTFS();
	}
	if ( g_gametype.integer == GT_ARENA ) {
		CheckArena();
	}
	if ( g_gametype.integer == GT_PORTAL ) {
		G_PortalCountdown();
	}

	// update to team status?
	CheckTeamStatus();

	// cancel vote if timed out
	CheckVote();

	// check team votes
	CheckTeamVote( TEAM_RED );
	CheckTeamVote( TEAM_BLUE );

	// for tracking changes
	CheckCvars();

	if (g_listEntity.integer) {
		for (i = 0; i < MAX_GENTITIES; i++) {
			G_Printf("%4i: %s\n", i, g_entities[i].classname);
		}
		trap_Cvar_Set("g_listEntity", "0");
	}
}
