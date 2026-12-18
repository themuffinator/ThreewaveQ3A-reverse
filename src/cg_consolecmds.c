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
// cg_consolecmds.c -- text commands typed in at the local console, or
// executed by a key binding

#include "cg_local.h"
#include "ui_shared.h"
#ifdef MISSIONPACK
extern menuDef_t *menuScoreboard;
#endif



void CG_TargetCommand_f( void ) {
	int		targetNum;
	char	test[4];

	targetNum = CG_CrosshairPlayer();
	if (!targetNum ) {
		return;
	}

	trap_Argv( 1, test, 4 );
	trap_SendConsoleCommand( va( "gc %i %i", targetNum, atoi( test ) ) );
}



/*
=================
CG_SizeUp_f

Keybinding command
=================
*/
static void CG_SizeUp_f (void) {
	trap_Cvar_Set("cg_viewsize", va("%i",(int)(cg_viewsize.integer+10)));
}


/*
=================
CG_SizeDown_f

Keybinding command
=================
*/
static void CG_SizeDown_f (void) {
	trap_Cvar_Set("cg_viewsize", va("%i",(int)(cg_viewsize.integer-10)));
}


/*
=============
CG_Viewpos_f

Debugging command to print the current position
=============
*/
static void CG_Viewpos_f (void) {
	CG_Printf ("(%i %i %i) : %i\n", (int)cg.refdef.vieworg[0],
		(int)cg.refdef.vieworg[1], (int)cg.refdef.vieworg[2], 
		(int)cg.refdefViewAngles[YAW]);
}

void CG_ExecuteEventCommand( const char *eventName ) {
	char buffer[256];

	if ( !eventName || !eventName[0] ) {
		return;
	}

	memset( buffer, 0, sizeof( buffer ) );
	trap_Cvar_VariableStringBuffer( eventName, buffer, sizeof( buffer ) );
	if ( buffer[0] ) {
		trap_SendConsoleCommand( va( "vstr %s;\n", eventName ) );
		return;
	}

	if ( !Q_stricmp( eventName, "event_droprune" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl droprune \"^7Dropping ^2[^7$e^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_droparmor" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl droparmor \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_dropammo" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropammo \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_dropflag" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropflag \"^7Dropping ^2[^7Flag^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_dropweapon" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl dropweapon \"^7Dropping ^2[^7$i^2]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_gotquad" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl gotquad \"^7Got quad damage ^3[^7$h^3-^7$a^3]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_gotflag" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl ihaveflag \"^7Got flag ^3[^7$h^3-^7$a^3]^7 at ^3[^7$l^3]\";\n" );
	} else if ( !Q_stricmp( eventName, "event_seecarrier" ) ) {
		trap_SendConsoleCommand( "cmd vsay_teamnl flagcarrierhere \"^7Flag carrier spotted at ^3[^7$l^3]\";\n" );
	}
}

void CG_ExecuteEventItemCommand( const char *eventName, const char *itemName ) {
	char buffer[256];

	if ( !eventName || !eventName[0] ) {
		return;
	}

	memset( buffer, 0, sizeof( buffer ) );
	trap_Cvar_VariableStringBuffer( eventName, buffer, sizeof( buffer ) );
	if ( buffer[0] ) {
		trap_SendConsoleCommand( va( "vstr %s;\n", eventName ) );
		return;
	}

	if ( !itemName ) {
		itemName = "";
	}

	if ( !Q_stricmp( eventName, "event_megaavail" ) ) {
		trap_SendConsoleCommand( va( "cmd vsay_teamnl megaavailable \"^2[^7%s^2]^7 available at ^3[^7$l^3]\";\n", itemName ) );
	} else if ( !Q_stricmp( eventName, "event_armoravail" ) ) {
		trap_SendConsoleCommand( va( "cmd vsay_teamnl armoravailable \"^2[^7%s^2]^7 available at ^3[^7$l^3]\";\n", itemName ) );
	} else if ( !Q_stricmp( eventName, "event_runeavail" ) ) {
		trap_SendConsoleCommand( va( "cmd vsay_teamnl techavailable \"^2[^7%s^2]^7 available at ^3[^7$l^3]\";\n", itemName ) );
	} else if ( !Q_stricmp( eventName, "event_itemavail" ) ) {
		trap_SendConsoleCommand( va( "cmd vsay_teamnl itemavailable \"^2[^7%s^2]^7 available at ^3[^7$l^3]\";\n", itemName ) );
	}
}

static void CG_Radio_f( void ) {
	CG_RadioMenuToggle();
}

static void CG_RadioIgnore_f( void ) {
	char buf[8];
	int clientNum;

	trap_Args( buf, sizeof( buf ) );
	clientNum = atoi( buf );
	if ( clientNum < 0 || clientNum >= cgs.maxclients ) {
		return;
	}

	cg.radioIgnore[clientNum] = qtrue;
}

static void CG_RadioUnignore_f( void ) {
	char buf[8];
	int clientNum;

	trap_Args( buf, sizeof( buf ) );
	clientNum = atoi( buf );
	if ( clientNum < 0 || clientNum >= cgs.maxclients ) {
		return;
	}

	cg.radioIgnore[clientNum] = qfalse;
}

static void CG_RadioIgnoreList_f( void ) {
	int i;

	CG_Printf( "Radio ignore list:\n" );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		if ( cg.radioIgnore[i] ) {
			CG_Printf( "(%i) %s\n", i, cgs.clientinfo[i].cleanName );
		}
	}
}

static void CG_RadioUnignoreAll_f( void ) {
	int i;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		cg.radioIgnore[i] = qfalse;
	}
}

static void CG_ReportItem_f( void ) {
	int i;
	float bestDist = 1000000.0f;
	gitem_t *bestItem = NULL;

	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		centity_t *cent = &cg_entities[cg.snap->entities[i].number];
		entityState_t *es = &cent->currentState;
		gitem_t *item;
		trace_t tr;
		float dist;

		if ( es->eType != ET_ITEM || !es->modelindex || ( es->eFlags & EF_NODRAW ) ) {
			continue;
		}
		item = &bg_itemlist[es->modelindex];
		if ( !( ( item->giType == IT_HEALTH && item->quantity > 40 ) ||
				( item->giType == IT_ARMOR && item->quantity > 20 ) ||
				item->giType == IT_WEAPON ||
				item->giType == IT_AMMO ||
				item->giType == IT_HOLDABLE ||
				item->giType == IT_POWERUP ) ) {
			continue;
		}

		CG_Trace( &tr, cg.predictedPlayerState.origin, NULL, NULL, cent->lerpOrigin, -1, CONTENTS_SOLID );
		if ( tr.fraction != 1.0f ) {
			continue;
		}

		dist = Distance( cg.predictedPlayerState.origin, cent->lerpOrigin );
		if ( dist < bestDist ) {
			bestDist = dist;
			bestItem = item;
		}
	}

	if ( !bestItem ) {
		return;
	}

	if ( !Q_stricmp( bestItem->classname, "item_health_mega" ) ) {
		CG_ExecuteEventItemCommand( "event_megaavail", bestItem->pickup_name );
	} else if ( bestItem->giType == IT_ARMOR && bestItem->quantity > 10 ) {
		CG_ExecuteEventItemCommand( "event_armoravail", bestItem->pickup_name );
	} else if ( bestItem->giType == IT_POWERUP &&
				( bestItem->giTag == PW_STRENGTH || bestItem->giTag == PW_RESISTANCE ||
				  bestItem->giTag == PW_HASTE_RUNE || bestItem->giTag == PW_REGEN_RUNE ||
				  bestItem->giTag == PW_VAMPIRE || bestItem->giTag == PW_GRAPPLE_RUNE ) ) {
		CG_ExecuteEventItemCommand( "event_runeavail", bestItem->pickup_name );
	} else {
		CG_ExecuteEventItemCommand( "event_itemavail", bestItem->pickup_name );
	}
}

char *CG_BuildDemoName( void ) {
	char name1[64];
	char name2[64];
	char *p;
	qtime_t tm;

	strncpy( name1, cgs.clientinfo[cg.clientNum].name, 64 );
	name1[63] = '\0';
	Q_CleanStr( name1 );
	for ( p = name1; *p; p++ ) {
		if ( !Q_isalpha( *p ) && ( *p < '0' || *p > '9' ) ) {
			*p = '_';
		}
	}

	strncpy( name2, cgs.clientinfo[cg.snap->ps.clientNum].name, 64 );
	name2[63] = '\0';
	Q_CleanStr( name2 );
	for ( p = name2; *p; p++ ) {
		if ( !Q_isalpha( *p ) && ( *p < '0' || *p > '9' ) ) {
			*p = '_';
		}
	}

	trap_RealTime( &tm );
	return va( "%s-%s-(%s)%i.%i.%i-%i.%i.%i",
		name1, CG_GametypeShortName( cgs.gametype ), name2,
		tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
		tm.tm_hour, tm.tm_min, tm.tm_sec );
}

static void CG_StartRecording_f( void ) {
	if ( cgs.recordingDemo ) {
		return;
	}
	cgs.recordingDemo = qtrue;
	trap_SendConsoleCommand( va( "stoprecord; g_synchronousClients 1; wait; record %s; wait; g_synchronousClients 0;\n", CG_BuildDemoName() ) );
}

static void CG_StopRecording_f( void ) {
	trap_SendConsoleCommand( "stoprecord;\n" );
	cgs.recordingDemo = qfalse;
}

static void CG_FireWeapon_f( void ) {
	int i = 1;
	int weapon;
	qboolean fired = qfalse;

	if ( !cg.snap ) {
		return;
	}
	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		return;
	}

	while ( !fired && ( weapon = atoi( CG_Argv( i++ ) ) ) ) {
		if ( weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS ) {
			continue;
		}
		if ( !( cg.snap->ps.stats[STAT_WEAPONS] & ( 1 << weapon ) ) ) {
			continue;
		}
		if ( !cg.snap->ps.ammo[weapon] ) {
			continue;
		}
		trap_SendConsoleCommand( va( "weapon %i; wait 2; +attack;", weapon ) );
		fired = qtrue;
	}
}

static void CG_StopFire_f( void ) {
	trap_SendConsoleCommand( "-attack;" );
}


static void CG_ScoresDown_f( void ) {

#ifdef MISSIONPACK
		CG_BuildSpectatorString();
#endif
	if ( cg.scoresRequestTime + 2000 < cg.time ) {
		// the scores are more than two seconds out of data,
		// so request new ones
		cg.scoresRequestTime = cg.time;
		if ( !cg.demoPlayback ) {
			trap_SendClientCommand( "score" );
		}

		// leave the current scores up if they were already
		// displayed, but if this is the first hit, clear them out
		if ( !cg.showScores ) {
			cg.showScores = qtrue;
			cg.numScores = 0;
		}
	} else {
		// show the cached contents even if they just pressed if it
		// is within two seconds
		cg.showScores = qtrue;
	}
}

static void CG_ScoresUp_f( void ) {
	if ( cg.showScores ) {
		cg.showScores = qfalse;
		cg.scoreFadeTime = cg.time;
	}
}

#ifdef MISSIONPACK
extern menuDef_t *menuScoreboard;
void Menu_Reset();			// FIXME: add to right include file

static void CG_LoadHud_f( void) {
  char buff[1024];
	const char *hudSet;
  memset(buff, 0, sizeof(buff));

	String_Init();
	Menu_Reset();
	
	trap_Cvar_VariableStringBuffer("cg_hudFiles", buff, sizeof(buff));
	hudSet = buff;
	if (hudSet[0] == '\0') {
		hudSet = "ui/hud.txt";
	}

	CG_LoadMenus(hudSet);
  menuScoreboard = NULL;
}


static void CG_scrollScoresDown_f( void) {
	if (menuScoreboard && cg.scoreBoardShowing) {
		Menu_ScrollFeeder(menuScoreboard, FEEDER_SCOREBOARD, qtrue);
		Menu_ScrollFeeder(menuScoreboard, FEEDER_REDTEAM_LIST, qtrue);
		Menu_ScrollFeeder(menuScoreboard, FEEDER_BLUETEAM_LIST, qtrue);
	}
}


static void CG_scrollScoresUp_f( void) {
	if (menuScoreboard && cg.scoreBoardShowing) {
		Menu_ScrollFeeder(menuScoreboard, FEEDER_SCOREBOARD, qfalse);
		Menu_ScrollFeeder(menuScoreboard, FEEDER_REDTEAM_LIST, qfalse);
		Menu_ScrollFeeder(menuScoreboard, FEEDER_BLUETEAM_LIST, qfalse);
	}
}


static void CG_spWin_f( void) {
	trap_Cvar_Set("cg_cameraOrbit", "2");
	trap_Cvar_Set("cg_cameraOrbitDelay", "35");
	trap_Cvar_Set("cg_thirdPerson", "1");
	trap_Cvar_Set("cg_thirdPersonAngle", "0");
	trap_Cvar_Set("cg_thirdPersonRange", "100");
	CG_AddBufferedSound(cgs.media.winnerSound);
	//trap_S_StartLocalSound(cgs.media.winnerSound, CHAN_ANNOUNCER);
	CG_CenterPrint("YOU WIN!", SCREEN_HEIGHT * .30, 0);
}

static void CG_spLose_f( void) {
	trap_Cvar_Set("cg_cameraOrbit", "2");
	trap_Cvar_Set("cg_cameraOrbitDelay", "35");
	trap_Cvar_Set("cg_thirdPerson", "1");
	trap_Cvar_Set("cg_thirdPersonAngle", "0");
	trap_Cvar_Set("cg_thirdPersonRange", "100");
	CG_AddBufferedSound(cgs.media.loserSound);
	//trap_S_StartLocalSound(cgs.media.loserSound, CHAN_ANNOUNCER);
	CG_CenterPrint("YOU LOSE...", SCREEN_HEIGHT * .30, 0);
}

#endif

static void CG_TellTarget_f( void ) {
	int		clientNum;
	char	command[128];
	char	message[128];

	clientNum = CG_CrosshairPlayer();
	if ( clientNum == -1 ) {
		return;
	}

	trap_Args( message, 128 );
	Com_sprintf( command, 128, "tell %i %s", clientNum, message );
	trap_SendClientCommand( command );
}

static void CG_TellAttacker_f( void ) {
	int		clientNum;
	char	command[128];
	char	message[128];

	clientNum = CG_LastAttacker();
	if ( clientNum == -1 ) {
		return;
	}

	trap_Args( message, 128 );
	Com_sprintf( command, 128, "tell %i %s", clientNum, message );
	trap_SendClientCommand( command );
}

static void CG_VoiceTellTarget_f( void ) {
	int		clientNum;
	char	command[128];
	char	message[128];

	clientNum = CG_CrosshairPlayer();
	if ( clientNum == -1 ) {
		return;
	}

	trap_Args( message, 128 );
	Com_sprintf( command, 128, "vtell %i %s", clientNum, message );
	trap_SendClientCommand( command );
}

static void CG_VoiceTellAttacker_f( void ) {
	int		clientNum;
	char	command[128];
	char	message[128];

	clientNum = CG_LastAttacker();
	if ( clientNum == -1 ) {
		return;
	}

	trap_Args( message, 128 );
	Com_sprintf( command, 128, "vtell %i %s", clientNum, message );
	trap_SendClientCommand( command );
}

#ifdef MISSIONPACK
static void CG_NextTeamMember_f( void ) {
  CG_SelectNextPlayer();
}

static void CG_PrevTeamMember_f( void ) {
  CG_SelectPrevPlayer();
}

// ASS U ME's enumeration order as far as task specific orders, OFFENSE is zero, CAMP is last
//
static void CG_NextOrder_f( void ) {
	clientInfo_t *ci = cgs.clientinfo + cg.snap->ps.clientNum;
	if (ci) {
		if (!ci->teamLeader && sortedTeamPlayers[cg_currentSelectedPlayer.integer] != cg.snap->ps.clientNum) {
			return;
		}
	}
	if (cgs.currentOrder < TEAMTASK_CAMP) {
		cgs.currentOrder++;

		if (cgs.currentOrder == TEAMTASK_RETRIEVE) {
			if (!CG_OtherTeamHasFlag()) {
				cgs.currentOrder++;
			}
		}

		if (cgs.currentOrder == TEAMTASK_ESCORT) {
			if (!CG_YourTeamHasFlag()) {
				cgs.currentOrder++;
			}
		}

	} else {
		cgs.currentOrder = TEAMTASK_OFFENSE;
	}
	cgs.orderPending = qtrue;
	cgs.orderTime = cg.time + 3000;
}


static void CG_ConfirmOrder_f (void ) {
	trap_SendConsoleCommand(va("cmd vtell %d %s\n", cgs.acceptLeader, VOICECHAT_YES));
	trap_SendConsoleCommand("+button5; wait; -button5");
	if (cg.time < cgs.acceptOrderTime) {
		trap_SendClientCommand(va("teamtask %d\n", cgs.acceptTask));
		cgs.acceptOrderTime = 0;
	}
}

static void CG_DenyOrder_f (void ) {
	trap_SendConsoleCommand(va("cmd vtell %d %s\n", cgs.acceptLeader, VOICECHAT_NO));
	trap_SendConsoleCommand("+button6; wait; -button6");
	if (cg.time < cgs.acceptOrderTime) {
		cgs.acceptOrderTime = 0;
	}
}

static void CG_TaskOffense_f (void ) {
	if ( BG_IsFlagGametype( cgs.gametype ) ) {
		trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONGETFLAG));
	} else {
		trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONOFFENSE));
	}
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_OFFENSE));
}

static void CG_TaskDefense_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONDEFENSE));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_DEFENSE));
}

static void CG_TaskPatrol_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONPATROL));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_PATROL));
}

static void CG_TaskCamp_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONCAMPING));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_CAMP));
}

static void CG_TaskFollow_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONFOLLOW));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_FOLLOW));
}

static void CG_TaskRetrieve_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONRETURNFLAG));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_RETRIEVE));
}

static void CG_TaskEscort_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_ONFOLLOWCARRIER));
	trap_SendClientCommand(va("teamtask %d\n", TEAMTASK_ESCORT));
}

static void CG_TaskOwnFlag_f (void ) {
	trap_SendConsoleCommand(va("cmd vsay_team %s\n", VOICECHAT_IHAVEFLAG));
}

static void CG_TauntKillInsult_f (void ) {
	trap_SendConsoleCommand("cmd vsay kill_insult\n");
}

static void CG_TauntPraise_f (void ) {
	trap_SendConsoleCommand("cmd vsay praise\n");
}

static void CG_TauntTaunt_f (void ) {
	trap_SendConsoleCommand("cmd vtaunt\n");
}

static void CG_TauntDeathInsult_f (void ) {
	trap_SendConsoleCommand("cmd vsay death_insult\n");
}

static void CG_TauntGauntlet_f (void ) {
	trap_SendConsoleCommand("cmd vsay kill_guantlet\n");
}

static void CG_TaskSuicide_f (void ) {
	int		clientNum;
	char	command[128];

	clientNum = CG_CrosshairPlayer();
	if ( clientNum == -1 ) {
		return;
	}

	Com_sprintf( command, 128, "tell %i suicide", clientNum );
	trap_SendClientCommand( command );
}



/*
==================
CG_TeamMenu_f
==================
*/
/*
static void CG_TeamMenu_f( void ) {
  if (trap_Key_GetCatcher() & KEYCATCH_CGAME) {
    CG_EventHandling(CGAME_EVENT_NONE);
    trap_Key_SetCatcher(0);
  } else {
    CG_EventHandling(CGAME_EVENT_TEAMMENU);
    //trap_Key_SetCatcher(KEYCATCH_CGAME);
  }
}
*/

/*
==================
CG_EditHud_f
==================
*/
/*
static void CG_EditHud_f( void ) {
  //cls.keyCatchers ^= KEYCATCH_CGAME;
  //VM_Call (cgvm, CG_EVENT_HANDLING, (cls.keyCatchers & KEYCATCH_CGAME) ? CGAME_EVENT_EDITHUD : CGAME_EVENT_NONE);
}
*/

#endif

/*
==================
CG_StartOrbit_f
==================
*/

static void CG_StartOrbit_f( void ) {
	if (cg_cameraOrbit.value != 0) {
		trap_Cvar_Set ("cg_cameraOrbit", "0");
		trap_Cvar_Set("cg_thirdPerson", "0");
	} else {
		trap_Cvar_Set("cg_cameraOrbit", "5");
		trap_Cvar_Set("cg_thirdPerson", "1");
		trap_Cvar_Set("cg_thirdPersonAngle", "0");
		trap_Cvar_Set("cg_thirdPersonRange", "100");
	}
}

/*
static void CG_Camera_f( void ) {
	char name[1024];
	trap_Argv( 1, name, sizeof(name));
	if (trap_loadCamera(name)) {
		cg.cameraMode = qtrue;
		trap_startCamera(cg.time);
	} else {
		CG_Printf ("Unable to load camera %s\n",name);
	}
}
*/


typedef struct {
	char	*cmd;
	void	(*function)(void);
} consoleCommand_t;

static consoleCommand_t	commands[] = {
	{ "testgun", CG_TestGun_f },
	{ "testmodel", CG_TestModel_f },
	{ "nextframe", CG_TestModelNextFrame_f },
	{ "prevframe", CG_TestModelPrevFrame_f },
	{ "nextskin", CG_TestModelNextSkin_f },
	{ "prevskin", CG_TestModelPrevSkin_f },
	{ "viewpos", CG_Viewpos_f },
	{ "+scores", CG_ScoresDown_f },
	{ "-scores", CG_ScoresUp_f },
	{ "+zoom", CG_ZoomDown_f },
	{ "-zoom", CG_ZoomUp_f },
	{ "+hook", CG_HookDown_f },
	{ "-hook", CG_HookUp_f },
	{ "sizeup", CG_SizeUp_f },
	{ "sizedown", CG_SizeDown_f },
	{ "weapnext", CG_NextWeapon_f },
	{ "weapprev", CG_PrevWeapon_f },
	{ "weaplast", CG_LastWeapon_f },
	{ "weapon", CG_Weapon_f },
	{ "+fire", CG_FireWeapon_f },
	{ "-fire", CG_StopFire_f },
	{ "tell_target", CG_TellTarget_f },
	{ "tell_attacker", CG_TellAttacker_f },
	{ "vtell_target", CG_VoiceTellTarget_f },
	{ "vtell_attacker", CG_VoiceTellAttacker_f },
	{ "tcmd", CG_TargetCommand_f },
	{ "radio", CG_Radio_f },
	{ "radio_ignore", CG_RadioIgnore_f },
	{ "radio_unignore", CG_RadioUnignore_f },
	{ "radio_ignorelist", CG_RadioIgnoreList_f },
	{ "radio_unignoreall", CG_RadioUnignoreAll_f },
	{ "reportItem", CG_ReportItem_f },
	{ "startrecording", CG_StartRecording_f },
	{ "stoprecording", CG_StopRecording_f },
#ifdef MISSIONPACK
	{ "loadhud", CG_LoadHud_f },
	{ "nextTeamMember", CG_NextTeamMember_f },
	{ "prevTeamMember", CG_PrevTeamMember_f },
	{ "nextOrder", CG_NextOrder_f },
	{ "confirmOrder", CG_ConfirmOrder_f },
	{ "denyOrder", CG_DenyOrder_f },
	{ "taskOffense", CG_TaskOffense_f },
	{ "taskDefense", CG_TaskDefense_f },
	{ "taskPatrol", CG_TaskPatrol_f },
	{ "taskCamp", CG_TaskCamp_f },
	{ "taskFollow", CG_TaskFollow_f },
	{ "taskRetrieve", CG_TaskRetrieve_f },
	{ "taskEscort", CG_TaskEscort_f },
	{ "taskSuicide", CG_TaskSuicide_f },
	{ "taskOwnFlag", CG_TaskOwnFlag_f },
	{ "tauntKillInsult", CG_TauntKillInsult_f },
	{ "tauntPraise", CG_TauntPraise_f },
	{ "tauntTaunt", CG_TauntTaunt_f },
	{ "tauntDeathInsult", CG_TauntDeathInsult_f },
	{ "tauntGauntlet", CG_TauntGauntlet_f },
	{ "spWin", CG_spWin_f },
	{ "spLose", CG_spLose_f },
	{ "scoresDown", CG_scrollScoresDown_f },
	{ "scoresUp", CG_scrollScoresUp_f },
#endif
	{ "startOrbit", CG_StartOrbit_f },
	//{ "camera", CG_Camera_f },
	{ "loaddeferred", CG_LoadDeferredPlayers }	
};


/*
=================
CG_ConcatArgs
=================
*/
static char *CG_ConcatArgs( int start ) {
	int		i, c, tlen;
	static char	line[MAX_STRING_CHARS];
	int		len;
	char	arg[MAX_STRING_CHARS];

	len = 0;
	c = trap_Argc();
	for ( i = start ; i < c ; i++ ) {
		trap_Argv( i, arg, sizeof( arg ) );
		tlen = strlen( arg );
		if ( len + tlen >= MAX_STRING_CHARS - 1 ) {
			break;
		}
		memcpy( line + len, arg, tlen );
		len += tlen;
		if ( i != c - 1 ) {
			line[len] = ' ';
			len++;
		}
	}

	line[len] = 0;

	return line;
}


/*
=================
CG_ConsoleCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
qboolean CG_ConsoleCommand( void ) {
	const char	*cmd;
	int		i;

	cmd = CG_Argv(0);

	if ( cg.radioMenuPage > 0 ) {
		int key = trap_Key_GetKey( CG_ConcatArgs( 0 ) );
		if ( key == '1' || key == '2' || key == '3' ||
			 key == '4' || key == '5' || key == '6' ||
			 key == ' ' ) {
			return qtrue;
		}
	}

	for ( i = 0 ; i < sizeof( commands ) / sizeof( commands[0] ) ; i++ ) {
		if ( !Q_stricmp( cmd, commands[i].cmd ) ) {
			commands[i].function();
			return qtrue;
		}
	}

	return qfalse;
}


/*
=================
CG_InitConsoleCommands

Let the client system know about all of our commands
so it can perform tab completion
=================
*/
void CG_InitConsoleCommands( void ) {
	int		i;

	for ( i = 0 ; i < sizeof( commands ) / sizeof( commands[0] ) ; i++ ) {
		trap_AddCommand( commands[i].cmd );
	}

	//
	// the game server will interpret these commands, which will be automatically
	// forwarded to the server after they are not recognized locally
	//
	trap_AddCommand ("kill");
	trap_AddCommand ("say");
	trap_AddCommand ("say_team");
	trap_AddCommand ("say_teamnl");
	trap_AddCommand ("tell");
	trap_AddCommand ("vsay");
	trap_AddCommand ("vsay_team");
	trap_AddCommand ("vsay_teamnl");
	trap_AddCommand ("vtell");
	trap_AddCommand ("give");
	trap_AddCommand ("god");
	trap_AddCommand ("notarget");
	trap_AddCommand ("noclip");
	trap_AddCommand ("team");
	trap_AddCommand ("follow");
	trap_AddCommand ("levelshot");
	trap_AddCommand ("addbot");
	trap_AddCommand ("setviewpos");
	trap_AddCommand ("callvote");
	trap_AddCommand ("vote");
	trap_AddCommand ("callteamvote");
	trap_AddCommand ("teamvote");
	trap_AddCommand ("stats");
	trap_AddCommand ("teamtask");
	trap_AddCommand ("loaddefered");
	trap_AddCommand ("drop");
	trap_AddCommand ("motd");
	trap_AddCommand ("listmacros");
	trap_AddCommand ("stopfollowing");
	trap_AddCommand ("players");
	trap_AddCommand ("adm_matchmode");
	trap_AddCommand ("adm_lockteams");
	trap_AddCommand ("adm_pause");
	trap_AddCommand ("adm_capturelimit");
	trap_AddCommand ("adm_timelimit");
	trap_AddCommand ("adm_pointlimit");
	trap_AddCommand ("adm_fraglimit");
	trap_AddCommand ("adm_roundlimit");
	trap_AddCommand ("adm_status");
	trap_AddCommand ("adm_kick");
	trap_AddCommand ("adm_clientkick");
	trap_AddCommand ("adm_banlist");
	trap_AddCommand ("adm_banip");
	trap_AddCommand ("adm_ban");
	trap_AddCommand ("adm_clientban");
	trap_AddCommand ("adm_unbanip");
	trap_AddCommand ("adm_changemap");
	trap_AddCommand ("adm_restart");
	trap_AddCommand ("adm_coaching");
	trap_AddCommand ("adm_ready");
	trap_AddCommand ("adm_forceteam");
	trap_AddCommand ("adm_screenshot");
	trap_AddCommand ("adm_gametype");
	trap_AddCommand ("ready");
	trap_AddCommand ("notready");
	trap_AddCommand ("specblue");
	trap_AddCommand ("specnone");
	trap_AddCommand ("specred");
}
