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


typedef struct teamgame_s {
	float			last_flag_capture;
	int				last_capture_team;
	flagStatus_t	redStatus;	// CTF
	flagStatus_t	blueStatus;	// CTF
	flagStatus_t	flagStatus;	// One Flag CTF
	int				redTakenTime;
	int				blueTakenTime;
	int				redObeliskAttackedTime;
	int				blueObeliskAttackedTime;
} teamgame_t;

teamgame_t teamgame;

gentity_t	*neutralObelisk;

void Team_SetFlagStatus( int team, flagStatus_t status );

void Team_InitGame( void ) {
	memset(&teamgame, 0, sizeof teamgame);

	switch( g_gametype.integer ) {
	case GT_CTF:
	case GT_CCTF:
		teamgame.redStatus = teamgame.blueStatus = -1; // Invalid to force update
		Team_SetFlagStatus( TEAM_RED, FLAG_ATBASE );
		Team_SetFlagStatus( TEAM_BLUE, FLAG_ATBASE );
		break;
	case GT_CTFS:
		teamgame.redStatus = teamgame.blueStatus = -1; // Invalid to force update
		Team_SetFlagStatus( TEAM_RED, FLAG_ATBASE );
		Team_SetFlagStatus( TEAM_BLUE, FLAG_ATBASE );
		break;
	case GT_1FCTF:
		teamgame.flagStatus = -1; // Invalid to force update
		Team_SetFlagStatus( TEAM_FREE, FLAG_ATBASE );
		break;
	default:
		break;
	}
}

int OtherTeam(int team) {
	if (team==TEAM_RED)
		return TEAM_BLUE;
	else if (team==TEAM_BLUE)
		return TEAM_RED;
	return team;
}

qboolean Team_IsUnbalanced( int team, int joiningTeam ) {
	int			counts[TEAM_NUM_TEAMS];
	qboolean	ret = qfalse;

	if ( !g_teamForceBalance.integer ) {
		return qfalse;
	}
	if ( level.warmupTime ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		counts[team] = Team_PlayerCount( team );
		counts[OtherTeam( team )] = Team_PlayerCount( OtherTeam( team ) );
	} else {
		counts[team] = Team_AliveCount( team );
		counts[OtherTeam( team )] = Team_AliveCount( OtherTeam( team ) );
	}

	if ( joiningTeam > 0 )
		counts[joiningTeam]++;

	if ( counts[OtherTeam( team )] - counts[team] > g_teamForceBalance.integer ) {
		ret = qtrue;
	}
	return ret;
}

const char *TeamName(int team)  {
	if (team==TEAM_RED)
		return "RED";
	else if (team==TEAM_BLUE)
		return "BLUE";
	else if (team==TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

const char *OtherTeamName(int team) {
	if (team==TEAM_RED)
		return "BLUE";
	else if (team==TEAM_BLUE)
		return "RED";
	else if (team==TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

const char *TeamColorString(int team) {
	if (team==TEAM_RED)
		return S_COLOR_RED;
	else if (team==TEAM_BLUE)
		return S_COLOR_BLUE;
	else if (team==TEAM_SPECTATOR)
		return S_COLOR_YELLOW;
	return S_COLOR_WHITE;
}

// NULL for everyone
void QDECL PrintMsg( gentity_t *ent, const char *fmt, ... ) {
	char		msg[1024];
	va_list		argptr;
	char		*p;
	
	va_start (argptr,fmt);
	if (vsprintf (msg, fmt, argptr) > sizeof(msg)) {
		G_Error ( "PrintMsg overrun" );
	}
	va_end (argptr);

	// double quotes are bad
	while ((p = strchr(msg, '"')) != NULL)
		*p = '\'';

	trap_SendServerCommand ( ( (ent == NULL) ? -1 : ent-g_entities ), va("print \"%s\"", msg ));
}

/*
==============
AddTeamScore

 used for gametype > GT_TEAM
 for gametype GT_TEAM the level.teamScores is updated in AddScore in g_combat.c
==============
*/
void AddTeamScore(vec3_t origin, int team, int score) {
	gentity_t	*te;

	te = G_TempEntity(origin, EV_GLOBAL_TEAM_SOUND );
	te->r.svFlags |= SVF_BROADCAST;

	if ( team == TEAM_RED ) {
		if ( level.teamScores[ TEAM_RED ] + score == level.teamScores[ TEAM_BLUE ] ) {
			//teams are tied sound
			te->s.eventParm = GTS_TEAMS_ARE_TIED;
		}
		else if ( level.teamScores[ TEAM_RED ] <= level.teamScores[ TEAM_BLUE ] &&
					level.teamScores[ TEAM_RED ] + score > level.teamScores[ TEAM_BLUE ]) {
			// red took the lead sound
			te->s.eventParm = GTS_REDTEAM_TOOK_LEAD;
		}
		else {
			// red scored sound
			te->s.eventParm = GTS_REDTEAM_SCORED;
		}
	}
	else {
		if ( level.teamScores[ TEAM_BLUE ] + score == level.teamScores[ TEAM_RED ] ) {
			//teams are tied sound
			te->s.eventParm = GTS_TEAMS_ARE_TIED;
		}
		else if ( level.teamScores[ TEAM_BLUE ] <= level.teamScores[ TEAM_RED ] &&
					level.teamScores[ TEAM_BLUE ] + score > level.teamScores[ TEAM_RED ]) {
			// blue took the lead sound
			te->s.eventParm = GTS_BLUETEAM_TOOK_LEAD;
		}
		else {
			// blue scored sound
			te->s.eventParm = GTS_BLUETEAM_SCORED;
		}
	}
	level.teamScores[ team ] += score;
	level.scoreDirty = qtrue;
}

/*
==============
OnSameTeam
==============
*/
qboolean OnSameRealTeam( gentity_t *ent1, gentity_t *ent2 ) {
	if ( !ent1->client || !ent2->client ) {
		return qfalse;
	}

	if ( g_gametype.integer < GT_TEAM ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_PORTAL && ent1->inMinigame == 1 ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ent1->client->sess.realTeam == ent2->client->sess.realTeam ) {
			return qtrue;
		}
		return qfalse;
	}

	if ( ent1->client->sess.sessionTeam == ent2->client->sess.sessionTeam ) {
		return qtrue;
	}
	return qfalse;
}

qboolean OnSameTeam( gentity_t *ent1, gentity_t *ent2 ) {
	if ( !ent1->client || !ent2->client ) {
		return qfalse;
	}

	if ( g_gametype.integer < GT_TEAM ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_PORTAL && ent1->inMinigame == 1 ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( ent1->client->sess.realTeam == ent2->client->sess.realTeam &&
			 ent1->client->sess.sessionTeam == ent2->client->sess.sessionTeam ) {
			return qtrue;
		}
		return qfalse;
	}

	if ( ent1->client->sess.sessionTeam == ent2->client->sess.sessionTeam ) {
		return qtrue;
	}

	return qfalse;
}


static char ctfFlagStatusRemap[] = { '0', '1', '*', '*', '2' };
static char oneFlagStatusRemap[] = { '0', '1', '2', '3', '4' };

void Team_SetFlagStatus( int team, flagStatus_t status ) {
	qboolean	modified = qfalse;

	switch( team ) {
	case TEAM_RED:	// CTF
		if( teamgame.redStatus != status ) {
			teamgame.redStatus = status;
			modified = qtrue;
		}
		break;

	case TEAM_BLUE:	// CTF
		if( teamgame.blueStatus != status ) {
			teamgame.blueStatus = status;
			modified = qtrue;
		}
		break;

	case TEAM_FREE:	// One Flag CTF
		if( teamgame.flagStatus != status ) {
			teamgame.flagStatus = status;
			modified = qtrue;
		}
		break;
	}

	if( modified ) {
		char		st[64];
		int			redCarrier;
		int			blueCarrier;
		int			neutralCarrier;
		int			i;
		gentity_t	*ent;

		memset( st, 0, sizeof( st ) );
		blueCarrier = -1;
		redCarrier = -1;
		neutralCarrier = -1;
		for ( i = 0; i < level.maxclients; i++ ) {
			ent = &g_entities[i];
			if ( !ent->client ) {
				continue;
			}
			if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
				continue;
			}
			if ( ent->client->ps.powerups[PW_REDFLAG] > 0 ) {
				redCarrier = i;
			}
			if ( ent->client->ps.powerups[PW_BLUEFLAG] > 0 ) {
				blueCarrier = i;
			}
			if ( ent->client->ps.powerups[PW_REDFLAG] > 0 ) {
				redCarrier = i;
			}
			if ( ent->client->ps.powerups[PW_NEUTRALFLAG] > 0 ) {
				neutralCarrier = i;
			}
		}

		if( g_gametype.integer == GT_CTF || g_gametype.integer == GT_CTFS || g_gametype.integer == GT_CCTF ) {
			Com_sprintf( st, sizeof( st ), "%c %d %c %d %d %d ",
				ctfFlagStatusRemap[teamgame.redStatus], redCarrier,
				ctfFlagStatusRemap[teamgame.blueStatus], blueCarrier,
				level.redFlagDropLocation, level.blueFlagDropLocation );
		}
		else if( g_gametype.integer == GT_1FCTF ) {
			Com_sprintf( st, sizeof( st ), "%c %d %d %d ",
				oneFlagStatusRemap[teamgame.flagStatus], neutralCarrier,
				level.redFlagDropLocation );
		}

		trap_SetConfigstring( CS_FLAGSTATUS, st );
	}
}

void Team_CheckDroppedItem( gentity_t *dropped ) {
	gentity_t	*loc;

	loc = Team_GetLocation( dropped );
	if( dropped->item->giTag == PW_REDFLAG ) {
		if ( loc ) {
			level.redFlagDropLocation = loc->health;
		} else {
			level.redFlagDropLocation = 0;
		}
		Team_SetFlagStatus( TEAM_RED, FLAG_DROPPED );
	}
	else if( dropped->item->giTag == PW_BLUEFLAG ) {
		if ( loc ) {
			level.blueFlagDropLocation = loc->health;
		} else {
			level.blueFlagDropLocation = 0;
		}
		Team_SetFlagStatus( TEAM_BLUE, FLAG_DROPPED );
	}
	else if( dropped->item->giTag == PW_NEUTRALFLAG ) {
		if ( loc ) {
			level.redFlagDropLocation = loc->health;
		} else {
			level.redFlagDropLocation = 0;
		}
		Team_SetFlagStatus( TEAM_FREE, FLAG_DROPPED );
	}
}

/*
================
Team_ForceGesture
================
*/
void Team_ForceGesture(int team) {
	int i;
	gentity_t *ent;

	for (i = 0; i < MAX_CLIENTS; i++) {
		ent = &g_entities[i];
		if (!ent->inuse)
			continue;
		if (!ent->client)
			continue;
		if (ent->client->sess.sessionTeam != team)
			continue;
		//
		ent->flags |= FL_FORCE_GESTURE;
	}
}

/*
================
Team_FragBonuses

Calculate the bonuses for flag defense, flag carrier defense, etc.
Note that bonuses are not cumulative.  You get one, they are in importance
order.
================
*/
void Team_FragBonuses(gentity_t *targ, gentity_t *inflictor, gentity_t *attacker)
{
	int i;
	gentity_t *ent;
	int flag_pw, enemy_flag_pw;
	int otherteam;
	int tokens;
	gentity_t *flag, *carrier = NULL;
	char *c;
	vec3_t v1, v2;
	int team;

	if ( !targ || !attacker )
		return;
	if ( g_gametype.integer == GT_ARENA )
		return;

	// no bonus for fragging yourself or team mates
	if (!targ->client || !attacker->client || targ == attacker || OnSameTeam(targ, attacker))
		return;

	team = targ->client->sess.sessionTeam;
	otherteam = OtherTeam(targ->client->sess.sessionTeam);
	if ( g_gametype.integer == GT_CTFS ) {
		team = targ->client->sess.realTeam;
		otherteam = OtherTeam(targ->client->sess.realTeam);
	}
	if (otherteam < 0)
		return; // whoever died isn't on a team

	// same team, if the flag at base, check to he has the enemy flag
	if (team == TEAM_RED) {
		flag_pw = PW_REDFLAG;
		enemy_flag_pw = PW_BLUEFLAG;
	} else {
		flag_pw = PW_BLUEFLAG;
		enemy_flag_pw = PW_REDFLAG;
	}

	if (g_gametype.integer == GT_1FCTF) {
		enemy_flag_pw = PW_NEUTRALFLAG;
	} 

	// did the attacker frag the flag carrier?
	tokens = 0;
#ifdef MISSIONPACK
	if( g_gametype.integer == GT_HARVESTER ) {
		tokens = targ->client->ps.generic1;
	}
#endif
	if (targ->client->ps.powerups[enemy_flag_pw]) {
		attacker->client->pers.teamState.lastfraggedcarrier = level.time;
		if ( g_gametype.integer == GT_CTFS ) {
			AddScore(attacker, targ->r.currentOrigin, 3);
			G_LogPrintf("Kill_Carrier: %d (points=%d)\n", attacker - g_entities, 3);
		} else if ( g_gametype.integer == GT_CCTF ) {
			AddScore(attacker, targ->r.currentOrigin, 1);
			G_LogPrintf("Kill_Carrier: %d (points=%d)\n", attacker - g_entities, 1);
		} else {
			AddScore(attacker, targ->r.currentOrigin, CTF_FRAG_CARRIER_BONUS);
			G_LogPrintf("Kill_Carrier: %d (points=%d)\n", attacker - g_entities, CTF_FRAG_CARRIER_BONUS);
		}
		attacker->client->pers.teamState.fragcarrier++;
		PrintMsg(NULL, "%s" S_COLOR_WHITE " fragged %s's flag carrier!\n",
			attacker->client->pers.netname, TeamName(team));

		// the target had the flag, clear the hurt carrier
		// field on the other team
		for (i = 0; i < g_maxclients.integer; i++) {
			ent = g_entities + i;
			if (ent->inuse && ent->client->sess.sessionTeam == otherteam)
				ent->client->pers.teamState.lasthurtcarrier = 0;
		}
		return;
	}

	// did the attacker frag a head carrier? other->client->ps.generic1
	if (tokens) {
		attacker->client->pers.teamState.lastfraggedcarrier = level.time;
		if ( g_gametype.integer == GT_CTFS ) {
			AddScore(attacker, targ->r.currentOrigin, 3 * tokens * tokens);
		} else if ( g_gametype.integer == GT_CCTF ) {
			AddScore(attacker, targ->r.currentOrigin, 1 * tokens * tokens);
		} else
			AddScore(attacker, targ->r.currentOrigin, CTF_FRAG_CARRIER_BONUS * tokens * tokens);
		attacker->client->pers.teamState.fragcarrier++;
		PrintMsg(NULL, "%s" S_COLOR_WHITE " fragged %s's skull carrier!\n",
			attacker->client->pers.netname, TeamName(team));

		// the target had the flag, clear the hurt carrier
		// field on the other team
		for (i = 0; i < g_maxclients.integer; i++) {
			ent = g_entities + i;
			if (ent->inuse && ent->client->sess.sessionTeam == otherteam)
				ent->client->pers.teamState.lasthurtcarrier = 0;
		}
		return;
	}

	if (targ->client->pers.teamState.lasthurtcarrier &&
		level.time - targ->client->pers.teamState.lasthurtcarrier < CTF_CARRIER_DANGER_PROTECT_TIMEOUT &&
		!attacker->client->ps.powerups[flag_pw]) {
		// attacker is on the same team as the flag carrier and
		// fragged a guy who hurt our flag carrier
		if ( g_gametype.integer == GT_CTFS ) {
			AddScore(attacker, targ->r.currentOrigin, 5);
			G_LogPrintf("Defend_Hurt_Carrier: %d (points=%d)\n", attacker - g_entities, 5);
		} else if ( g_gametype.integer == GT_CCTF ) {
			AddScore(attacker, targ->r.currentOrigin, 2);
			G_LogPrintf("Defend_Hurt_Carrier: %d (points=%d)\n", attacker - g_entities, 2);
		} else {
			AddScore(attacker, targ->r.currentOrigin, CTF_CARRIER_DANGER_PROTECT_BONUS);
			G_LogPrintf("Defend_Hurt_Carrier: %d (points=%d)\n", attacker - g_entities, CTF_CARRIER_DANGER_PROTECT_BONUS);
		}

		attacker->client->pers.teamState.carrierdefense++;
		targ->client->pers.teamState.lasthurtcarrier = 0;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->stats->defends++;
		team = attacker->client->sess.sessionTeam;
		PrintMsg(NULL, "%s" S_COLOR_WHITE " defends the %s flag carrier against an agressive enemy!\n",
			attacker->client->pers.netname, TeamName(team));
		// add the sprite over the player's head
		attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
		attacker->client->ps.eFlags |= EF_AWARD_DEFEND;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	if (targ->client->pers.teamState.lasthurtcarrier &&
		level.time - targ->client->pers.teamState.lasthurtcarrier < CTF_CARRIER_DANGER_PROTECT_TIMEOUT) {
		if ( g_gametype.integer == GT_CTFS ) {
			AddScore(attacker, targ->r.currentOrigin, 5);
		} else if ( g_gametype.integer == GT_CCTF ) {
			AddScore(attacker, targ->r.currentOrigin, 2);
		} else {
			AddScore(attacker, targ->r.currentOrigin, CTF_CARRIER_DANGER_PROTECT_BONUS);
		}

		attacker->client->pers.teamState.carrierdefense++;
		targ->client->pers.teamState.lasthurtcarrier = 0;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->stats->defends++;
		team = attacker->client->sess.sessionTeam;
		// add the sprite over the player's head
		attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
		attacker->client->ps.eFlags |= EF_AWARD_DEFEND;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	// flag and flag carrier area defense bonuses

	// we have to find the flag and carrier entities

#ifdef MISSIONPACK	
	if( g_gametype.integer == GT_OBELISK ) {
		// find the team obelisk
		switch (attacker->client->sess.sessionTeam) {
		case TEAM_RED:
			c = "team_redobelisk";
			break;
		case TEAM_BLUE:
			c = "team_blueobelisk";
			break;		
		default:
			return;
		}
		
	} else if (g_gametype.integer == GT_HARVESTER ) {
		// find the center obelisk
		c = "team_neutralobelisk";
	} else {
#endif
	// find the flag
	switch (attacker->client->sess.sessionTeam) {
	case TEAM_RED:
		c = "team_CTF_redflag";
		break;
	case TEAM_BLUE:
		c = "team_CTF_blueflag";
		break;		
	default:
		return;
	}
	// find attacker's team's flag carrier
	for (i = 0; i < g_maxclients.integer; i++) {
		carrier = g_entities + i;
		if (carrier->inuse && carrier->client->ps.powerups[flag_pw])
			break;
		carrier = NULL;
	}
#ifdef MISSIONPACK
	}
#endif
	flag = NULL;
	while ((flag = G_Find (flag, FOFS(classname), c)) != NULL) {
		if (!(flag->flags & FL_DROPPED_ITEM))
			break;
	}

	if (!flag)
		return; // can't find attacker's flag

	// ok we have the attackers flag and a pointer to the carrier

	// check to see if we are defending the base's flag
	VectorSubtract(targ->r.currentOrigin, flag->r.currentOrigin, v1);
	VectorSubtract(attacker->r.currentOrigin, flag->r.currentOrigin, v2);

	if ( ( ( VectorLength(v1) < CTF_TARGET_PROTECT_RADIUS &&
		trap_InPVS(flag->r.currentOrigin, targ->r.currentOrigin ) ) ||
		( VectorLength(v2) < CTF_TARGET_PROTECT_RADIUS &&
		trap_InPVS(flag->r.currentOrigin, attacker->r.currentOrigin ) ) ) &&
		attacker->client->sess.sessionTeam != targ->client->sess.sessionTeam) {

		// In CTFS, only the defending team can get base flag defense credit
		if ( g_gametype.integer == GT_CTFS ) {
			if ( ( attacker->client->sess.sessionTeam == TEAM_RED && ( level.roundNumber % 2 ) == 0 ) ||
				 ( attacker->client->sess.sessionTeam == TEAM_BLUE && ( level.roundNumber % 2 ) == 1 ) ) {
				AddScore(attacker, targ->r.currentOrigin, 1);
				G_LogPrintf("Defend_Flag: %d (points=%d)\n", attacker - g_entities, 1);
			} else {
				return;
			}
		} else if ( g_gametype.integer == GT_CCTF ) {
			AddScore(attacker, targ->r.currentOrigin, 1);
			G_LogPrintf("Defend_Flag: %d (points=%d)\n", attacker - g_entities, 1);
		} else {
			AddScore(attacker, targ->r.currentOrigin, CTF_FLAG_DEFENSE_BONUS);
			G_LogPrintf("Defend_Flag: %d (points=%d)\n", attacker - g_entities, CTF_FLAG_DEFENSE_BONUS);
		}

		// we defended the base flag
		PrintMsg(NULL, "%s" S_COLOR_WHITE " defends the %s flag!\n",
			attacker->client->pers.netname, TeamName(attacker->client->sess.sessionTeam));
		attacker->client->pers.teamState.basedefense++;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->stats->defends++;
		// add the sprite over the player's head
		attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
		attacker->client->ps.eFlags |= EF_AWARD_DEFEND;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	if (carrier && carrier != attacker) {
		VectorSubtract(targ->r.currentOrigin, carrier->r.currentOrigin, v1);
		VectorSubtract(attacker->r.currentOrigin, carrier->r.currentOrigin, v1);

		if ( ( ( VectorLength(v1) < CTF_ATTACKER_PROTECT_RADIUS &&
			trap_InPVS(carrier->r.currentOrigin, targ->r.currentOrigin ) ) ||
			( VectorLength(v2) < CTF_ATTACKER_PROTECT_RADIUS &&
				trap_InPVS(carrier->r.currentOrigin, attacker->r.currentOrigin ) ) ) &&
			attacker->client->sess.sessionTeam != targ->client->sess.sessionTeam) {
			if ( g_gametype.integer == GT_CTFS ) {
				AddScore(attacker, targ->r.currentOrigin, 3);
				G_LogPrintf("Defend_Carrier: %d (points=%d)\n", attacker - g_entities, 3);
			} else if ( g_gametype.integer == GT_CCTF ) {
				AddScore(attacker, targ->r.currentOrigin, 1);
				G_LogPrintf("Defend_Carrier: %d (points=%d)\n", attacker - g_entities, 1);
			} else {
				AddScore(attacker, targ->r.currentOrigin, CTF_CARRIER_PROTECT_BONUS);
				G_LogPrintf("Defend_Carrier: %d (points=%d)\n", attacker - g_entities, CTF_CARRIER_PROTECT_BONUS);
			}
			attacker->client->pers.teamState.carrierdefense++;

			attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
			attacker->client->stats->defends++;
			team = attacker->client->sess.sessionTeam;
			PrintMsg(NULL, "%s" S_COLOR_WHITE " defends the %s flag carrier!\n",
				attacker->client->pers.netname, TeamName(team));
			// add the sprite over the player's head
			attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
			attacker->client->ps.eFlags |= EF_AWARD_DEFEND;
			attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

			return;
		}
	}
}

/*
================
Team_CheckHurtCarrier

Check to see if attacker hurt the flag carrier.  Needed when handing out bonuses for assistance to flag
carrier defense.
================
*/
void Team_CheckHurtCarrier(gentity_t *targ, gentity_t *attacker)
{
	int flag_pw;

	if (!targ->client || !attacker->client)
		return;

	if (targ->client->sess.sessionTeam == TEAM_RED)
		flag_pw = PW_BLUEFLAG;
	else
		flag_pw = PW_REDFLAG;

	// flags
	if (targ->client->ps.powerups[flag_pw] &&
		targ->client->sess.sessionTeam != attacker->client->sess.sessionTeam)
		attacker->client->pers.teamState.lasthurtcarrier = level.time;

	// skulls
	if (targ->client->ps.generic1 &&
		targ->client->sess.sessionTeam != attacker->client->sess.sessionTeam)
		attacker->client->pers.teamState.lasthurtcarrier = level.time;
}


gentity_t *Team_ResetFlag( int team ) {
	char *c;
	gentity_t *ent, *rent = NULL;

	switch (team) {
	case TEAM_RED:
		c = "team_CTF_redflag";
		break;
	case TEAM_BLUE:
		c = "team_CTF_blueflag";
		break;
	case TEAM_FREE:
		c = "team_CTF_neutralflag";
		break;
	default:
		return NULL;
	}

	ent = NULL;
	while ((ent = G_Find (ent, FOFS(classname), c)) != NULL) {
		if (ent->flags & FL_DROPPED_ITEM)
			G_FreeEntity(ent);
		else {
			rent = ent;
			RespawnItem(ent);
		}
	}

	Team_SetFlagStatus( team, FLAG_ATBASE );

	return rent;
}

qboolean Team_BlueReady( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( !ent->client->pers.connected ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->client->sess.sessionTeam == TEAM_BLUE ) {
			if ( !ent->client->ready ) {
				return qfalse;
			}
		}
	}
	return qtrue;
}

qboolean Team_RedReady( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( !ent->client->pers.connected ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->client->sess.sessionTeam == TEAM_RED ) {
			if ( !ent->client->ready ) {
				return qfalse;
			}
		}
	}
	return qtrue;
}

void Team_RespawnAllPlayers( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( !ent->client->pers.connected ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->client->sess.sessionTeam == TEAM_RED || ent->client->sess.sessionTeam == TEAM_BLUE ) {
			ClientSpawn( ent );
		}
	}
}

void Team_SetAllSpectator( void ) {
	int			i;
	gentity_t	*ent;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		ent->client->sess.sessionTeam = TEAM_SPECTATOR;
		ent->client->sess.realTeam = TEAM_SPECTATOR;
		ent->client->sess.sessionTeam = TEAM_SPECTATOR;
		ent->client->sess.realTeam = TEAM_SPECTATOR;
	}
}

void Team_SetupCTFSFlags( void ) {
	gentity_t	*redFlag;
	gentity_t	*blueFlag;
	char		*redClass = "team_CTF_redflag";
	char		*blueClass = "team_CTF_blueflag";

	redFlag = NULL;
	redFlag = G_Find( redFlag, FOFS(classname), redClass );
	blueFlag = NULL;
	blueFlag = G_Find( blueFlag, FOFS(classname), blueClass );
	if ( !redFlag || !blueFlag ) {
		return;
	}

	if ( level.ctfsRoundSwap ) {
		if ( level.roundNumber > 0 ) {
			vec3_t		tmpOrigin;

			VectorCopy( redFlag->r.currentOrigin, tmpOrigin );
			G_SetOrigin( redFlag, blueFlag->r.currentOrigin );
			G_SetOrigin( blueFlag, tmpOrigin );
		}
	}

	if ( ( level.roundNumber % 2 ) == 0 ) {
		redFlag->s.modelindex = 43;
		blueFlag->s.modelindex = 45;
		blueFlag->s.modelindex2 = 0;
	} else {
		redFlag->s.modelindex = 45;
		redFlag->s.modelindex2 = 1;
		blueFlag->s.modelindex = 44;
	}
}

int Team_AliveCount( int team ) {
	static int	cachedCount[TEAM_NUM_TEAMS] = { 0, 0, 0, 0 };
	static int	cachedTime[TEAM_NUM_TEAMS] = { 0, 0, 0, 0 };
	int			i;
	int			count = 0;

	if ( cachedTime[team] && cachedTime[team] == level.time ) {
		return cachedCount[team];
	}
	cachedTime[team] = level.time;
	for ( i = 0; i < level.maxclients; i++ ) {
		gclient_t *cl = &level.clients[i];
		if ( cl->sess.sessionTeam == team ) {
			if ( cl->roundDead == 0 ) {
				if ( cl->pers.connected == CON_CONNECTED ) {
					count++;
				}
			}
		}
	}
	cachedCount[team] = count;
	return cachedCount[team];
}

int Team_PlayerCount( int team ) {
	static int	cachedRealCount[TEAM_NUM_TEAMS] = { 0, 0, 0, 0 };
	static int	cachedRealTime[TEAM_NUM_TEAMS] = { 0, 0, 0, 0 };
	int			i;
	int			count = 0;

	if ( cachedRealTime[team] && cachedRealTime[team] == level.time ) {
		return cachedRealCount[team];
	}
	cachedRealTime[team] = level.time;
	for ( i = 0; i < level.maxclients; i++ ) {
		gclient_t *cl = &level.clients[i];
		if ( cl->sess.realTeam == team ) {
			if ( cl->pers.connected == CON_CONNECTED ) {
				count++;
			}
		}
	}
	cachedRealCount[team] = count;
	return cachedRealCount[team];
}

void Team_StartNewRound( void ) {
	int			i;
	int			unused1 = 0, unused2 = 0, unused3 = 0;
	gentity_t	*ent;

	(void)unused1;
	(void)unused2;
	(void)unused3;

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( !ent->client->pers.connected ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		ent->flags &= ~FL_TEAMCHANGE_NO_SUICIDE;
		if ( ent->client->wantsTeamChange ) {
			ent->client->wantsTeamChange = qfalse;
			ent->client->sess.sessionTeam = ent->client->sess.realTeam;
			ClientUserinfoChanged( i );
			ClientBegin( i );
		} else if ( ent->client->sess.realTeam != TEAM_SPECTATOR ) {
			ClientSpawn( ent );
		}
		ent->client->roundDead = 0;
	}

	for ( i = 0; i < g_maxclients.integer; i++ ) {
		ent = &g_entities[i];
		if ( !ent->client ) {
			continue;
		}
		if ( !ent->client->pers.connected ) {
			continue;
		}
		if ( !ent->inuse ) {
			continue;
		}
		if ( ent->client->sess.realTeam != TEAM_SPECTATOR ) {
			continue;
		}
		if ( !ent->client->sess.coachTeam ) {
			if ( ent->lastFollowClient >= 0 &&
				 ent->client->sess.spectatorClient != ent->lastFollowClient ) {
				if ( !Cmd_Follow_f( ent, ent->lastFollowClient ) ) {
					Cmd_FollowCycle_f( ent, 1 );
					ent->lastFollowClient = ent->client->sess.spectatorClient;
				}
			}
		} else {
			if ( ent->client->sess.spectatorClient >= 0 &&
				 ent->client->sess.spectatorClient == ent->lastFollowClient &&
				 g_entities[ent->client->sess.spectatorClient].client->sess.realTeam == ent->client->sess.coachTeam &&
				 ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
				continue;
			}
			if ( ent->lastFollowClient >= 0 &&
				 ent->client->sess.spectatorClient != ent->lastFollowClient ) {
				if ( !Cmd_Follow_f( ent, ent->lastFollowClient ) ) {
					Cmd_FollowCycle_f( ent, 1 );
					ent->lastFollowClient = ent->client->sess.spectatorClient;
				}
			} else {
				Cmd_FollowCycle_f( ent, 1 );
			}
		}
	}
}

void Team_ResetFlags( void ) {
	if( g_gametype.integer == GT_CTF || g_gametype.integer == GT_CCTF ) {
		Team_ResetFlag( TEAM_RED );
		Team_ResetFlag( TEAM_BLUE );
	}
	if( g_gametype.integer == GT_CTFS ) {
		Team_ResetFlag( TEAM_RED );
		Team_ResetFlag( TEAM_BLUE );
	}
	if( g_gametype.integer == GT_1FCTF ) {
		Team_ResetFlag( TEAM_FREE );
	}
}

void Team_ReturnFlagSound( gentity_t *ent, int team ) {
	gentity_t	*te;

	if (ent == NULL) {
		G_Printf ("Warning:  NULL passed to Team_ReturnFlagSound\n");
		return;
	}

	te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND );
	if( team == TEAM_BLUE ) {
		te->s.eventParm = GTS_RED_RETURN;
	}
	else {
		te->s.eventParm = GTS_BLUE_RETURN;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

void Team_TakeFlagSound( gentity_t *ent, int team, gentity_t *other ) {
	gentity_t	*te;

	(void)other;

	if (ent == NULL) {
		G_Printf ("Warning:  NULL passed to Team_TakeFlagSound\n");
		return;
	}

	// only play sound when the flag was at the base
	// or not picked up the last 10 seconds
	switch(team) {
		case TEAM_RED:
			if( teamgame.blueStatus != FLAG_ATBASE ) {
				if (teamgame.blueTakenTime > level.time - 10000)
					return;
			}
			teamgame.blueTakenTime = level.time;
			break;

		case TEAM_BLUE:	// CTF
			if( teamgame.redStatus != FLAG_ATBASE ) {
				if (teamgame.redTakenTime > level.time - 10000)
					return;
			}
			teamgame.redTakenTime = level.time;
			break;
	}

	te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND );
	if( team == TEAM_BLUE ) {
		te->s.eventParm = GTS_RED_TAKEN;
	}
	else {
		te->s.eventParm = GTS_BLUE_TAKEN;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

void Team_CaptureFlagSound( gentity_t *ent, int team ) {
	gentity_t	*te;

	if (ent == NULL) {
		G_Printf ("Warning:  NULL passed to Team_CaptureFlagSound\n");
		return;
	}

	te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND );
	if( team == TEAM_BLUE ) {
		te->s.eventParm = GTS_BLUE_CAPTURE;
	}
	else {
		te->s.eventParm = GTS_RED_CAPTURE;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

void Team_ReturnFlag( int team ) {
	Team_ReturnFlagSound(Team_ResetFlag(team), team);
	if( team == TEAM_FREE ) {
		PrintMsg(NULL, "The flag has returned!\n" );
	}
	else {
		PrintMsg(NULL, "The %s flag has returned!\n", TeamName(team));
	}
}

void Team_FreeEntity( gentity_t *ent ) {
	if( ent->item->giTag == PW_REDFLAG ) {
		Team_ReturnFlag( TEAM_RED );
	}
	else if( ent->item->giTag == PW_BLUEFLAG ) {
		Team_ReturnFlag( TEAM_BLUE );
	}
	else if( ent->item->giTag == PW_NEUTRALFLAG ) {
		Team_ReturnFlag( TEAM_FREE );
	}
}

/*
==============
Team_DroppedFlagThink

Automatically set in Launch_Item if the item is one of the flags

Flags are unique in that if they are dropped, the base flag must be respawned when they time out
==============
*/
void Team_DroppedFlagThink(gentity_t *ent) {
	int		team = TEAM_FREE;

	if( ent->item->giTag == PW_REDFLAG ) {
		team = TEAM_RED;
	}
	else if( ent->item->giTag == PW_BLUEFLAG ) {
		team = TEAM_BLUE;
	}
	else if( ent->item->giTag == PW_NEUTRALFLAG ) {
		team = TEAM_FREE;
	}

	Team_ReturnFlagSound( Team_ResetFlag( team ), team );
	// Reset Flag will delete this entity
}


static char *Team_CaptureTimeString( int startTime ) {
	int		mins, tens, msec, secs, tenths;

	msec = level.time - startTime;
	secs = msec / 1000;
	mins = secs / 60;
	secs -= mins * 60;
	tens = secs / 10;
	secs -= tens * 10;
	tenths = ( msec / 100 ) % 10;

	return va( "%i:%i%i.%i", mins, tens, secs, tenths );
}

/*
==============
Team_TouchOurFlag
==============
*/
int Team_TouchOurFlag( gentity_t *ent, gentity_t *other, int team ) {
	int			i;
	gentity_t	*player;
	gclient_t	*cl = other->client;
	int			enemy_flag;

	if( g_gametype.integer == GT_1FCTF ) {
		enemy_flag = PW_NEUTRALFLAG;
	}
	else {
		if (cl->sess.sessionTeam == TEAM_RED) {
			enemy_flag = PW_BLUEFLAG;
		} else {
			enemy_flag = PW_REDFLAG;
		}
	}

	if ( ( g_gametype.integer != GT_CTFS || ( g_gametype.integer == GT_CTFS && level.warmupTime ) ) && ( ent->flags & FL_DROPPED_ITEM ) ) {
		// hey, its not home.  return it by teleporting it back
		PrintMsg( NULL, "%s" S_COLOR_WHITE " returned the %s flag!\n", 
			cl->pers.netname, TeamName(team));
		if ( g_gametype.integer == GT_CCTF ) {
			AddScore(other, ent->r.currentOrigin, 1);
			G_LogPrintf("Flag_Return: %d (points=%d)\n", other - g_entities, 1);
		} else {
			AddScore(other, ent->r.currentOrigin, CTF_RECOVERY_BONUS);
			G_LogPrintf("Flag_Return: %d (points=%d)\n", other - g_entities, CTF_RECOVERY_BONUS);
		}
		other->client->pers.teamState.flagrecovery++;
		other->client->pers.teamState.lastreturnedflag = level.time;
		//ResetFlag will remove this entity!  We must return zero
		Team_ReturnFlagSound(Team_ResetFlag(team), team);
		return 0;
	}

	// the flag is at home base.  if the player has the enemy
	// flag, he's just won!
	if (!cl->ps.powerups[enemy_flag])
		return 0; // We don't have the flag

	if( g_gametype.integer == GT_1FCTF ) {
		PrintMsg( NULL, "%s" S_COLOR_WHITE " captured the flag! Capture took %s \n",
			cl->pers.netname, Team_CaptureTimeString( level.neutralFlagTakenTime ) );
		if ( cl->stats->fastestCap > ( level.time - level.neutralFlagTakenTime ) / 10 || cl->stats->fastestCap == 0 ) {
			cl->stats->fastestCap = ( level.time - level.neutralFlagTakenTime ) / 10;
		}
	}
	else {
		if ( OtherTeam( team ) == TEAM_RED ) {
			PrintMsg( NULL, "%s" S_COLOR_WHITE " captured the %s flag! Capture took %s \n",
				cl->pers.netname, TeamName(OtherTeam(team)), Team_CaptureTimeString( level.redFlagTakenTime ) );
			if ( cl->stats->fastestCap > ( level.time - level.redFlagTakenTime ) / 10 || cl->stats->fastestCap == 0 ) {
				cl->stats->fastestCap = ( level.time - level.redFlagTakenTime ) / 10;
			}
		}
		else if ( OtherTeam( team ) == TEAM_BLUE ) {
			PrintMsg( NULL, "%s" S_COLOR_WHITE " captured the %s flag! Capture took %s \n",
				cl->pers.netname, TeamName(OtherTeam(team)), Team_CaptureTimeString( level.blueFlagTakenTime ) );
			if ( cl->stats->fastestCap > ( level.time - level.blueFlagTakenTime ) / 10 || cl->stats->fastestCap == 0 ) {
				cl->stats->fastestCap = ( level.time - level.blueFlagTakenTime ) / 10;
			}
		}
	}

	cl->ps.powerups[enemy_flag] = 0;

	teamgame.last_flag_capture = level.time;
	teamgame.last_capture_team = team;

	// Increase the team's score (CTFS awards round score in CheckCTFS)
	if ( g_gametype.integer == GT_CTFS ) {
		level.roundFlagCaptured = qtrue;
	} else {
		AddTeamScore(ent->s.pos.trBase, other->client->sess.sessionTeam, 1);
	}
	Team_ForceGesture(other->client->sess.sessionTeam);

	other->client->pers.teamState.captures++;
	// add the sprite over the player's head
	other->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
	other->client->ps.eFlags |= EF_AWARD_CAP;
	other->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	other->client->ps.persistant[PERS_CAPTURES]++;
	other->client->stats->captures++;

	if ( g_gametype.integer == GT_CTFS ) {
		AddScore(other, ent->r.currentOrigin, 15);
		G_LogPrintf("Flag_Capture: %d (points=%d)\n", other - g_entities, 15);
	} else if ( g_gametype.integer == GT_CCTF ) {
		AddScore(other, ent->r.currentOrigin, 15);
		G_LogPrintf("Flag_Capture: %d (points=%d)\n", other - g_entities, 15);
	} else {
		AddScore(other, ent->r.currentOrigin, CTF_CAPTURE_BONUS);
		G_LogPrintf("Flag_Capture: %d (points=%d)\n", other - g_entities, CTF_CAPTURE_BONUS);
	}

	Team_CaptureFlagSound( ent, team );

	// Ok, let's do the player loop, hand out the bonuses
	for (i = 0; i < g_maxclients.integer; i++) {
		player = &g_entities[i];
		if (!player->inuse)
			continue;

		if ( player->client->sess.sessionTeam != cl->sess.sessionTeam &&
			 ( g_gametype.integer != GT_CTFS || player->client->sess.realTeam != cl->sess.realTeam ) ) {
			player->client->pers.teamState.lasthurtcarrier = -5;
		} else if ( player->client->sess.sessionTeam == cl->sess.sessionTeam ||
					( g_gametype.integer == GT_CTFS && player->client->sess.realTeam == cl->sess.realTeam ) ) {
			if (player != other) {
				if ( g_gametype.integer == GT_CTFS ) {
					AddScore(player, ent->r.currentOrigin, 10);
					G_LogPrintf("Flag_Capture_team: %d (points=%d)\n", player - g_entities, 10);
				} else if ( g_gametype.integer == GT_CCTF ) {
					AddScore(player, ent->r.currentOrigin, 10);
					G_LogPrintf("Flag_Capture_team: %d (points=%d)\n", player - g_entities, 10);
				} else {
					AddScore(player, ent->r.currentOrigin, CTF_TEAM_BONUS);
					G_LogPrintf("Flag_Capture_team: %d (points=%d)\n", player - g_entities, CTF_TEAM_BONUS);
				}
			}
			// award extra points for capture assists
			if (player->client->pers.teamState.lastreturnedflag + 
				CTF_RETURN_FLAG_ASSIST_TIMEOUT > level.time) {
				if ( g_gametype.integer == GT_CTFS ) {
					AddScore (player, ent->r.currentOrigin, CTF_RETURN_FLAG_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Return: %d (points=%d)\n", player - g_entities, CTF_RETURN_FLAG_ASSIST_BONUS);
				} else if ( g_gametype.integer == GT_CCTF ) {
					AddScore (player, ent->r.currentOrigin, CTF_RETURN_FLAG_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Return: %d (points=%d)\n", player - g_entities, CTF_RETURN_FLAG_ASSIST_BONUS);
				} else {
					AddScore (player, ent->r.currentOrigin, CTF_RETURN_FLAG_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Return: %d (points=%d)\n", player - g_entities, CTF_RETURN_FLAG_ASSIST_BONUS);
				}
				other->client->pers.teamState.assists++;

				player->client->ps.persistant[PERS_ASSIST_COUNT]++;
				player->client->stats->assists++;
				PrintMsg(NULL, "%s" S_COLOR_WHITE " got an assist for returning the flag!\n",
					player->client->pers.netname);
				// add the sprite over the player's head
				player->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
				player->client->ps.eFlags |= EF_AWARD_ASSIST;
				player->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			if (player->client->pers.teamState.lastfraggedcarrier + 
				CTF_FRAG_CARRIER_ASSIST_TIMEOUT > level.time) {
				if ( g_gametype.integer == GT_CTFS ) {
					AddScore(player, ent->r.currentOrigin, CTF_FRAG_CARRIER_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Frag: %d (points=%d)\n", player - g_entities, CTF_FRAG_CARRIER_ASSIST_BONUS);
				} else if ( g_gametype.integer == GT_CCTF ) {
					AddScore(player, ent->r.currentOrigin, CTF_FRAG_CARRIER_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Frag: %d (points=%d)\n", player - g_entities, CTF_FRAG_CARRIER_ASSIST_BONUS);
				} else {
					AddScore(player, ent->r.currentOrigin, CTF_FRAG_CARRIER_ASSIST_BONUS);
					G_LogPrintf("Flag_Assist_Frag: %d (points=%d)\n", player - g_entities, CTF_FRAG_CARRIER_ASSIST_BONUS);
				}
				other->client->pers.teamState.assists++;
				player->client->ps.persistant[PERS_ASSIST_COUNT]++;
				player->client->stats->assists++;
				PrintMsg(NULL, "%s" S_COLOR_WHITE " got an assist for fragging the enemy flag carrier!\n",
					player->client->pers.netname);
				// add the sprite over the player's head
				player->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
				player->client->ps.eFlags |= EF_AWARD_ASSIST;
				player->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
		}
	}
	Team_ResetFlags();

	CalculateRanks();

	return 0; // Do not respawn this automatically
}

int Team_TouchEnemyFlag( gentity_t *ent, gentity_t *other, int team ) {
	gclient_t	*cl = other->client;
	int			attackingTeam = TEAM_FREE;

	if ( g_gametype.integer == GT_CTFS && !level.warmupTime ) {
		if ( team == TEAM_RED && ( level.roundNumber % 2 ) == 1 ) {
			return 0;
		}
		if ( team == TEAM_BLUE && ( level.roundNumber % 2 ) == 0 ) {
			return 0;
		}
		if ( ( level.roundNumber % 2 ) == 0 ) {
			attackingTeam = TEAM_BLUE;
		} else {
			attackingTeam = TEAM_RED;
		}
	}

	if ( level.roundFlagWasCaptured ) {
		return 0;
	}

	if ( team == TEAM_RED ) {
		if ( teamgame.redStatus == FLAG_ATBASE ) {
			level.redFlagTakenTime = level.time;
		}
	} else if ( team == TEAM_BLUE ) {
		if ( teamgame.blueStatus == FLAG_ATBASE ) {
			level.blueFlagTakenTime = level.time;
		}
	}

	if( g_gametype.integer == GT_1FCTF ) {
		PrintMsg (NULL, "%s" S_COLOR_WHITE " got the flag!\n", other->client->pers.netname );

		cl->ps.powerups[PW_NEUTRALFLAG] = INT_MAX; // flags never expire
		if ( teamgame.flagStatus == FLAG_ATBASE ) {
			level.neutralFlagTakenTime = level.time;
		}

		if( team == TEAM_RED ) {
			Team_SetFlagStatus( TEAM_FREE, FLAG_TAKEN_RED );
		}
		else {
			Team_SetFlagStatus( TEAM_FREE, FLAG_TAKEN_BLUE );
		}
	}
	else {
		PrintMsg (NULL, "%s" S_COLOR_WHITE " got the %s flag!\n",
			other->client->pers.netname, TeamName(team));

		if (team == TEAM_RED)
			cl->ps.powerups[PW_REDFLAG] = INT_MAX; // flags never expire
		else
			cl->ps.powerups[PW_BLUEFLAG] = INT_MAX; // flags never expire

		Team_SetFlagStatus( team, FLAG_TAKEN );
	}

	// CTFS first flag pickup team bonus & hold timer
	if ( !level.roundFlagTaken && !level.warmupTime &&
		 ( attackingTeam == TEAM_RED || attackingTeam == TEAM_BLUE ) ) {
		level.roundFlagTaken = qtrue;
		level.roundFlagHoldBonusTime = level.time + 1000 * g_ctfsFlagHoldForBonus.integer;
		level.teamScores[attackingTeam]++;
		level.scoreDirty = qtrue;
	}

	if ( g_gametype.integer == GT_CTFS ) {
		AddScore(other, ent->r.currentOrigin, 5);
		G_LogPrintf("Flag_Pickup: %d (points=%d)\n", other - g_entities, 5);
	} else if ( g_gametype.integer == GT_CCTF ) {
		AddScore(other, ent->r.currentOrigin, 0);
		G_LogPrintf("Flag_Pickup: %d (points=%d)\n", other - g_entities, 0);
	} else {
		AddScore(other, ent->r.currentOrigin, CTF_FLAG_BONUS);
		G_LogPrintf("Flag_Pickup: %d (points=%d)\n", other - g_entities, CTF_FLAG_BONUS);
	}
	cl->pers.teamState.flagsince = level.time;
	Team_TakeFlagSound( ent, team, other );
	cl->stats->flagPickups++;

	if ( other->client->pers.autoradio && g_gametype.integer >= GT_TEAM ) {
		trap_SendServerCommand( other - g_entities, "autoradio event_gotflag" );
	}

	return -1; // Do not respawn this automatically, but do delete it if it was FL_DROPPED
}

int Pickup_Team( gentity_t *ent, gentity_t *other ) {
	int team;
	gclient_t *cl = other->client;

	// figure out what team this flag is
	if( strcmp(ent->classname, "team_CTF_redflag") == 0 ) {
		team = TEAM_RED;
	}
	else if( strcmp(ent->classname, "team_CTF_blueflag") == 0 ) {
		team = TEAM_BLUE;
	}
	else if( strcmp(ent->classname, "team_CTF_neutralflag") == 0  ) {
		team = TEAM_FREE;
	}
	else {
		PrintMsg ( other, "Don't know what team the flag is on.\n");
		return 0;
	}
	if( g_gametype.integer == GT_1FCTF ) {
		if( team == TEAM_FREE ) {
			return Team_TouchEnemyFlag( ent, other, cl->sess.sessionTeam );
		}
		if( team != cl->sess.sessionTeam) {
			return Team_TouchOurFlag( ent, other, cl->sess.sessionTeam );
		}
		return 0;
	}
	// GT_CTF / GT_CTFS / GT_CCTF
	if( team == cl->sess.sessionTeam) {
		return Team_TouchOurFlag( ent, other, team );
	}
	return Team_TouchEnemyFlag( ent, other, team );
}

/*
===========
Team_GetLocation

Report a location for the player. Uses placed nearby target_location entities
============
*/
gentity_t *Team_GetLocation(gentity_t *ent)
{
	gentity_t		*eloc, *best;
	float			bestlen, len;
	vec3_t			origin;

	best = NULL;
	bestlen = 3*8192.0*8192.0;

	VectorCopy( ent->r.currentOrigin, origin );

	for (eloc = level.locationHead; eloc; eloc = eloc->nextTrain) {
		len = ( origin[0] - eloc->r.currentOrigin[0] ) * ( origin[0] - eloc->r.currentOrigin[0] )
			+ ( origin[1] - eloc->r.currentOrigin[1] ) * ( origin[1] - eloc->r.currentOrigin[1] )
			+ ( origin[2] - eloc->r.currentOrigin[2] ) * ( origin[2] - eloc->r.currentOrigin[2] );

		if ( len > bestlen ) {
			continue;
		}

		if ( !trap_InPVS( origin, eloc->r.currentOrigin ) ) {
			continue;
		}

		bestlen = len;
		best = eloc;
	}

	return best;
}


/*
===========
Team_GetLocation

Report a location for the player. Uses placed nearby target_location entities
============
*/
qboolean Team_GetLocationMsg(gentity_t *ent, char *loc, int loclen)
{
	gentity_t	*best;
	char		buf[128];

	best = Team_GetLocation( ent );

	if (!best)
		return qfalse;

	memset( buf, 0, sizeof( buf ) );
	G_FixLocationName( best->message, buf );
	Com_sprintf( loc, loclen, "%s", buf );

	return qtrue;
}


/*---------------------------------------------------------------------------*/

/*
================
SelectRandomDeathmatchSpawnPoint

go to a random point that doesn't telefrag
================
*/
#define	MAX_TEAM_SPAWN_POINTS	32

static gentity_t *SelectNearestTeamSpawnPoint( vec3_t from, team_t team ) {
	gentity_t	*spot;
	vec3_t		delta;
	float		dist, nearestDist;
	gentity_t	*nearestSpot;
	char		*classname;

	nearestDist = 999999.0f;
	nearestSpot = NULL;
	spot = NULL;

	if ( team == TEAM_RED ) {
		classname = "team_CTF_redspawn";
	} else if ( team == TEAM_BLUE ) {
		classname = "team_CTF_bluespawn";
	}

	while ( ( spot = G_Find( spot, FOFS(classname), classname ) ) != NULL ) {
		VectorSubtract( spot->s.origin, from, delta );
		dist = VectorLength( delta );
		if ( dist < nearestDist ) {
			nearestDist = dist;
			nearestSpot = spot;
		}
	}
	return nearestSpot;
}

gentity_t *SelectRandomTeamSpawnPoint( int teamstate, team_t team, gentity_t *avoid ) {
	gentity_t	*spot;
	int			count;
	int			selection;
	gentity_t	*spots[MAX_TEAM_SPAWN_POINTS];
	char		*classname;

	// Classic CTF 25% midfield/enemy-side respawn chance
	if ( g_gametype.integer == GT_CCTF && teamstate == TEAM_ACTIVE ) {
		switch ( rand() & 3 ) {
		case 0:
		case 1:
		case 2:
			break;
		case 3:
			if ( team == TEAM_RED ) {
				team = TEAM_BLUE;
			} else {
				team = TEAM_RED;
			}
			break;
		}
	}

	if (teamstate == TEAM_BEGIN) {
		if (team == TEAM_RED)
			classname = "team_CTF_redplayer";
		else if (team == TEAM_BLUE)
			classname = "team_CTF_blueplayer";
		else
			return NULL;
	} else {
		if (team == TEAM_RED)
			classname = "team_CTF_redspawn";
		else if (team == TEAM_BLUE)
			classname = "team_CTF_bluespawn";
		else
			return NULL;
	}
	count = 0;

	spot = NULL;

	while ((spot = G_Find (spot, FOFS(classname), classname)) != NULL) {
		if ( SpotWouldTelefrag( spot ) ) {
			continue;
		}
		if ( avoid && spot == avoid ) {
			continue;
		}
		spots[ count ] = spot;
		if (++count == MAX_TEAM_SPAWN_POINTS)
			break;
	}

	if ( !count ) {	// no spots that won't telefrag
		return NULL;
	}

	selection = rand() % count;
	return spots[ selection ];
}

void Team_CountDeathmatchSpawns( void ) {
	char		*classname = "info_player_deathmatch";
	int			count = 0;
	gentity_t	*spot = NULL;

	while ( ( spot = G_Find( spot, FOFS(classname), classname ) ) != NULL ) {
		count++;
	}
	level.numDeathmatchSpawns = count;
}

static gentity_t *SelectAnyTeamSpawnPoint( int teamstate, team_t team ) {
	gentity_t	*spot;
	int			count;
	int			selection;
	gentity_t	*spots[MAX_TEAM_SPAWN_POINTS];
	char		*classname;

	if ( g_gametype.integer == GT_ARENA && level.numDeathmatchSpawns >= 4 ) {
		classname = "info_player_deathmatch";
	} else if ( teamstate == TEAM_BEGIN ) {
		if ( team == TEAM_RED )
			classname = "team_CTF_redplayer";
		else if ( team == TEAM_BLUE )
			classname = "team_CTF_blueplayer";
		else
			return NULL;
	} else {
		if ( team == TEAM_RED )
			classname = "team_CTF_redspawn";
		else if ( team == TEAM_BLUE )
			classname = "team_CTF_bluespawn";
		else
			return NULL;
	}

	count = 0;
	spot = NULL;
	while ( ( spot = G_Find( spot, FOFS(classname), classname ) ) != NULL ) {
		spots[count] = spot;
		if ( ++count == MAX_TEAM_SPAWN_POINTS ) {
			break;
		}
	}
	if ( !count ) {
		return NULL;
	}
	selection = rand() % count;
	return spots[selection];
}


/*
================
SelectPortalSpawnPoint
================
*/
gentity_t *SelectPortalSpawnPoint( team_t team, int teamstate, vec3_t origin, vec3_t angles, const char *targetname, qboolean checkTelefrag ) {
	gentity_t	*spot;
	gentity_t	*spots[32];
	int			count;
	int			selection;

	spot = NULL;
	count = 0;

	while ( ( spot = G_Find( spot, FOFS( targetname ), targetname ) ) != NULL ) {
		if ( checkTelefrag && SpotWouldTelefrag( spot ) ) {
			continue;
		}
		spots[count] = spot;
		count++;
		if ( count == 32 ) {
			break;
		}
	}

	if ( count == 0 && checkTelefrag ) {
		return SelectPortalSpawnPoint( team, teamstate, origin, angles, targetname, qfalse );
	}
	if ( count == 0 ) {
		return SelectCTFSpawnPoint( team, teamstate, origin, angles, NULL );
	}

	selection = rand() % count;
	VectorCopy( spots[selection]->s.origin, origin );
	origin[2] += 9;
	VectorCopy( spots[selection]->s.angles, angles );
	return spots[selection];
}


/*
===========
SelectCTFSpawnPoint

============
*/
gentity_t *SelectCTFSpawnPoint ( team_t team, int teamstate, vec3_t origin, vec3_t angles, gentity_t *ent ) {
	gentity_t			*spot;
	gentity_t			*avoid = NULL;
	gentity_t			*baseSpot;

	if ( g_gametype.integer == GT_CTFS && level.ctfsRoundSwap && ( level.roundNumber % 2 ) == 1 ) {
		if ( team == TEAM_RED ) {
			team = TEAM_BLUE;
		} else if ( team == TEAM_BLUE ) {
			team = TEAM_RED;
		}
	}

	if ( teamstate == TEAM_ACTIVE && ( team == TEAM_RED || team == TEAM_BLUE ) &&
		 ent && ent->enemy && ent->enemy->client ) {
		avoid = SelectNearestTeamSpawnPoint( ent->enemy->r.currentOrigin, team );
	}

	if ( g_gametype.integer == GT_ARENA && level.numDeathmatchSpawns >= 4 )
		spot = SelectRandomDeathmatchSpawnPoint();
	else
		spot = SelectRandomTeamSpawnPoint( teamstate, team, avoid );

	if ( !spot ) {
		int tries = 0;
		memset( &level.altSpot, 0, sizeof( level.altSpot ) );
		while ( !spot ) {
			baseSpot = SelectAnyTeamSpawnPoint( teamstate, team );
			if ( !baseSpot ) {
				break;
			}
			memcpy( &level.altSpot, baseSpot, sizeof( level.altSpot ) );
			switch ( rand() % 8 ) {
			case 0:
				level.altSpot.s.origin[0] += 64.0f;
				level.altSpot.s.origin[1] += 64.0f;
				break;
			case 1:
				level.altSpot.s.origin[0] += 64.0f;
				level.altSpot.s.origin[1] += 0.0f;
				break;
			case 2:
				level.altSpot.s.origin[0] += 64.0f;
				level.altSpot.s.origin[1] += -64.0f;
				break;
			case 3:
				level.altSpot.s.origin[0] += 0.0f;
				level.altSpot.s.origin[1] += 64.0f;
				break;
			case 4:
				level.altSpot.s.origin[0] += 0.0f;
				level.altSpot.s.origin[1] += -64.0f;
				break;
			case 5:
				level.altSpot.s.origin[0] += -64.0f;
				level.altSpot.s.origin[1] += 64.0f;
				break;
			case 6:
				level.altSpot.s.origin[0] += -64.0f;
				level.altSpot.s.origin[1] += 0.0f;
				break;
			case 7:
				level.altSpot.s.origin[0] += -64.0f;
				level.altSpot.s.origin[1] += -64.0f;
				break;
			}
			if ( !SpotWouldTelefrag( &level.altSpot ) &&
				 !SpotInSolid( baseSpot, &level.altSpot ) &&
				 !SpotOutsideWorld( &level.altSpot ) ) {
				spot = &level.altSpot;
			}
			if ( tries++ > 32 ) {
				Com_Printf( "failed finding alternate spawn spot\n" );
				return SelectSpawnPoint( vec3_origin, origin, angles );
			}
		}
	}

	if (!spot) {
		return SelectSpawnPoint( vec3_origin, origin, angles );
	}

	VectorCopy (spot->s.origin, origin);
	origin[2] += 9;
	VectorCopy (spot->s.angles, angles);

	return spot;
}

/*---------------------------------------------------------------------------*/

static int QDECL SortClients( const void *a, const void *b ) {
	return *(int *)a - *(int *)b;
}


/*
==================
TeamplayLocationsMessage

Format:
	clientNum location health armor weapon powerups

==================
*/
void TeamplayInfoMessage( gentity_t *ent ) {
	char		entry[1024];
	char		string[8192];
	int			stringlength;
	int			i, j;
	gentity_t	*player;
	int			cnt;
	int			h, a;
	int			clients[TEAM_MAXOVERLAY];

	if ( ! ent->client->pers.teamInfo )
		return;

	// figure out what client should be on the display
	for (i = 0, cnt = 0; i < g_maxclients.integer && cnt < TEAM_MAXOVERLAY; i++) {
		player = g_entities + level.sortedClients[i];
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
			if ( player->inuse &&
				 ( ( player->client->sess.sessionTeam == ent->client->sess.realTeam && player->client->sess.sessionTeam != TEAM_SPECTATOR ) ||
				   ( player->client->sess.sessionTeam == ent->client->ps.persistant[PERS_TEAM] && player->client->sess.sessionTeam != TEAM_SPECTATOR ) ||
				   ( ent->client->sess.realTeam == TEAM_SPECTATOR && ent->client->sess.coachTeam == player->client->sess.sessionTeam ) ) &&
				 player->client->roundDead == 0 ) {
				clients[cnt++] = level.sortedClients[i];
			}
		} else {
			if ( player->inuse && player->client->sess.sessionTeam == ent->client->ps.persistant[PERS_TEAM] ) {
				clients[cnt++] = level.sortedClients[i];
			}
		}
	}

	// Sort them by clientNum
	qsort( clients, cnt, sizeof( clients[0] ), SortClients );

	// send the latest information on all clients
	string[0] = 0;
	stringlength = 0;

	for (i = 0, cnt = 0; i < g_maxclients.integer && cnt < TEAM_MAXOVERLAY; i++) {
		player = g_entities + i;
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
			if ( player->inuse &&
				 ( ( player->client->sess.sessionTeam == ent->client->sess.realTeam && player->client->sess.sessionTeam != TEAM_SPECTATOR ) ||
				   ( player->client->sess.sessionTeam == ent->client->ps.persistant[PERS_TEAM] && player->client->sess.sessionTeam != TEAM_SPECTATOR ) ||
				   ( ent->client->sess.realTeam == TEAM_SPECTATOR && ent->client->sess.coachTeam == player->client->sess.sessionTeam ) ) &&
				 player->client->roundDead == 0 ) {

				h = player->client->ps.stats[STAT_HEALTH];
				a = player->client->ps.stats[STAT_ARMOR];
				if (h < 0) h = 0;
				if (a < 0) a = 0;

				Com_sprintf (entry, sizeof(entry),
					" %i %i %i %i %i %i", 
					i, player->client->pers.teamState.location, h, a, 
					player->client->ps.weapon, player->s.powerups);
				j = strlen(entry);
				if (stringlength + j > sizeof(string))
					break;
				strcpy (string + stringlength, entry);
				stringlength += j;
				cnt++;
			}
		} else {
			if ( player->inuse && player->client->sess.sessionTeam == ent->client->ps.persistant[PERS_TEAM] ) {

				h = player->client->ps.stats[STAT_HEALTH];
				a = player->client->ps.stats[STAT_ARMOR];
				if (h < 0) h = 0;
				if (a < 0) a = 0;

				if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
					if ( a > 0 ) {
						switch ( player->client->ps.stats[STAT_ARMOR_TYPE] ) {
						case ARMOR_GREEN:
							break;
						case ARMOR_YELLOW:
							a += 1000;
							break;
						case ARMOR_RED:
							a += 2000;
							break;
						}
					}
				}

				Com_sprintf (entry, sizeof(entry),
					" %i %i %i %i %i %i", 
					i, player->client->pers.teamState.location, h, a, 
					player->client->ps.weapon, player->s.powerups);
				j = strlen(entry);
				if (stringlength + j > sizeof(string))
					break;
				strcpy (string + stringlength, entry);
				stringlength += j;
				cnt++;
			}
		}
	}

	if ( g_gametype.integer != GT_PORTAL ) {
		trap_SendServerCommand( ent-g_entities, va("tinfo %i %s", cnt, string) );
	}
}

void CheckTeamStatus(void) {
	int i;
	gentity_t *loc, *ent;

	if (level.time - level.lastTeamLocationTime > TEAM_LOCATION_UPDATE_TIME) {

		level.lastTeamLocationTime = level.time;

		for (i = 0; i < g_maxclients.integer; i++) {
			ent = g_entities + i;

			if ( ent->client->pers.connected != CON_CONNECTED ) {
				continue;
			}

			if (ent->inuse && (ent->client->sess.sessionTeam == TEAM_RED ||	ent->client->sess.sessionTeam == TEAM_BLUE)) {
				loc = Team_GetLocation( ent );
				if (loc)
					ent->client->pers.teamState.location = loc->health;
				else
					ent->client->pers.teamState.location = 0;
			}
		}

		for (i = 0; i < g_maxclients.integer; i++) {
			ent = g_entities + i;

			if ( ent->client->pers.connected != CON_CONNECTED ) {
				continue;
			}

			if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
				if ( ent->inuse && ( ent->client->sess.realTeam == TEAM_RED || ent->client->sess.realTeam == TEAM_BLUE ) ) {
					TeamplayInfoMessage( ent );
				} else if ( ent->client->sess.realTeam == TEAM_SPECTATOR && ent->inuse ) {
					if ( ent->client->ps.persistant[PERS_TEAM] == TEAM_RED || ent->client->ps.persistant[PERS_TEAM] == TEAM_BLUE ) {
						TeamplayInfoMessage( ent );
					}
				}
			} else {
				if ( ent->inuse && ( ent->client->ps.persistant[PERS_TEAM] == TEAM_RED || ent->client->ps.persistant[PERS_TEAM] == TEAM_BLUE ) ) {
					TeamplayInfoMessage( ent );
				}
			}
		}
	}
}

/*-----------------------------------------------------------------*/

/*QUAKED team_CTF_redplayer (1 0 0) (-16 -16 -16) (16 16 32)
Only in CTF games.  Red players spawn here at game start.
*/
void SP_team_CTF_redplayer( gentity_t *ent ) {
}


/*QUAKED team_CTF_blueplayer (0 0 1) (-16 -16 -16) (16 16 32)
Only in CTF games.  Blue players spawn here at game start.
*/
void SP_team_CTF_blueplayer( gentity_t *ent ) {
}


/*QUAKED team_CTF_redspawn (1 0 0) (-16 -16 -24) (16 16 32)
potential spawning position for red team in CTF games.
Targets will be fired when someone spawns in on them.
*/
void SP_team_CTF_redspawn(gentity_t *ent) {
}

/*QUAKED team_CTF_bluespawn (0 0 1) (-16 -16 -24) (16 16 32)
potential spawning position for blue team in CTF games.
Targets will be fired when someone spawns in on them.
*/
void SP_team_CTF_bluespawn(gentity_t *ent) {
}

static const float acosTable[1024] = {
	3.14159274f, 3.07908249f, 3.05317545f, 3.03328657f, 3.0165112f, 3.00172448f, 2.98834968f, 2.97604418f,
	2.96458507f, 2.95381689f, 2.94362712f, 2.93393064f, 2.92466116f, 2.91576624f, 2.90720296f, 2.89893627f,
	2.89093709f, 2.88318014f, 2.87564445f, 2.86831188f, 2.86116624f, 2.85419369f, 2.84738159f, 2.8407197f,
	2.83419752f, 2.82780695f, 2.82153964f, 2.81538868f, 2.80934763f, 2.80341053f, 2.79757214f, 2.7918272f,
	2.78617144f, 2.78060055f, 2.77511072f, 2.76969814f, 2.76435995f, 2.75909257f, 2.75389314f, 2.74875927f,
	2.74368811f, 2.7386775f, 2.73372507f, 2.72882891f, 2.72398663f, 2.7191968f, 2.71445751f, 2.70976686f,
	2.70512366f, 2.70052624f, 2.69597292f, 2.69146276f, 2.68699431f, 2.6825664f, 2.67817783f, 2.67382741f,
	2.66951418f, 2.66523695f, 2.66099501f, 2.65678716f, 2.65261269f, 2.64847088f, 2.64436054f, 2.64028144f,
	2.63623214f, 2.6322124f, 2.62822127f, 2.62425828f, 2.6203227f, 2.61641407f, 2.61253142f, 2.60867429f,
	2.60484242f, 2.60103512f, 2.59725165f, 2.59349179f, 2.58975482f, 2.5860405f, 2.58234835f, 2.57867765f,
	2.57502842f, 2.57139969f, 2.5677917f, 2.5642035f, 2.56063509f, 2.55708599f, 2.55355573f, 2.55004406f,
	2.54655075f, 2.54307532f, 2.53961754f, 2.53617692f, 2.53275347f, 2.5293467f, 2.52595639f, 2.52258229f,
	2.51922417f, 2.51588154f, 2.51255441f, 2.5092423f, 2.50594521f, 2.5026629f, 2.49939466f, 2.49614096f,
	2.49290109f, 2.48967505f, 2.48646259f, 2.48326373f, 2.48007774f, 2.47690487f, 2.47374463f, 2.47059727f,
	2.46746206f, 2.46433926f, 2.46122861f, 2.45812988f, 2.4550426f, 2.45196724f, 2.44890308f, 2.44585037f,
	2.44280863f, 2.43977785f, 2.43675804f, 2.43374896f, 2.43075013f, 2.42776203f, 2.42478395f, 2.42181611f,
	2.41885853f, 2.41591048f, 2.41297221f, 2.41004372f, 2.40712476f, 2.4042151f, 2.40131497f, 2.39842367f,
	2.39554167f, 2.39266872f, 2.38980436f, 2.38694882f, 2.38410211f, 2.38126373f, 2.37843394f, 2.37561226f,
	2.37279916f, 2.36999393f, 2.36719704f, 2.36440802f, 2.36162663f, 2.35885334f, 2.35608768f, 2.35332966f,
	2.35057902f, 2.34783602f, 2.3451004f, 2.34237218f, 2.33965087f, 2.33693695f, 2.33422995f, 2.33153009f,
	2.32883716f, 2.32615089f, 2.32347155f, 2.32079887f, 2.31813288f, 2.31547332f, 2.31282043f, 2.31017399f,
	2.30753374f, 2.30489993f, 2.30227232f, 2.29965091f, 2.29703546f, 2.2944262f, 2.29182315f, 2.28922582f,
	2.28663445f, 2.2840488f, 2.28146911f, 2.2788949f, 2.27632642f, 2.27376366f, 2.27120638f, 2.26865458f,
	2.26610827f, 2.26356745f, 2.26103187f, 2.25850153f, 2.25597644f, 2.25345659f, 2.25094199f, 2.2484324f,
	2.24592781f, 2.24342847f, 2.2409339f, 2.23844409f, 2.23595953f, 2.2334795f, 2.23100448f, 2.22853398f,
	2.2260685f, 2.2236073f, 2.22115111f, 2.21869922f, 2.21625209f, 2.21380925f, 2.21137094f, 2.20893717f,
	2.20650768f, 2.20408249f, 2.20166159f, 2.19924521f, 2.1968329f, 2.19442463f, 2.19202065f, 2.18962097f,
	2.1872251f, 2.18483353f, 2.182446f, 2.18006229f, 2.17768264f, 2.1753068f, 2.17293501f, 2.17056704f,
	2.16820264f, 2.16584229f, 2.16348577f, 2.16113281f, 2.15878367f, 2.15643811f, 2.15409636f, 2.15175796f,
	2.14942336f, 2.14709234f, 2.14476466f, 2.14244056f, 2.14012003f, 2.13780284f, 2.13548899f, 2.13317871f,
	2.13087153f, 2.12856793f, 2.12626767f, 2.12397051f, 2.12167668f, 2.11938596f, 2.11709857f, 2.11481428f,
	2.11253333f, 2.11025524f, 2.10798049f, 2.1057086f, 2.10344005f, 2.10117435f, 2.09891152f, 2.09665179f,
	2.09439516f, 2.09214139f, 2.08989048f, 2.08764243f, 2.08539724f, 2.08315492f, 2.08091545f, 2.07867885f,
	2.07644486f, 2.07421374f, 2.07198548f, 2.06975985f, 2.06753683f, 2.06531644f, 2.06309891f, 2.06088376f,
	2.05867147f, 2.05646157f, 2.05425453f, 2.05204988f, 2.0498476f, 2.04764795f, 2.04545093f, 2.04325628f,
	2.04106402f, 2.03887439f, 2.03668714f, 2.03450203f, 2.03231955f, 2.03013945f, 2.02796149f, 2.02578616f,
	2.02361298f, 2.02144194f, 2.01927352f, 2.01710701f, 2.01494288f, 2.01278114f, 2.01062155f, 2.0084641f,
	2.00630879f, 2.00415564f, 2.00200462f, 1.99985576f, 1.99770892f, 1.99556434f, 1.99342167f, 1.99128115f,
	1.98914266f, 1.98700631f, 1.98487186f, 1.98273945f, 1.98060894f, 1.97848046f, 1.976354f, 1.97422945f,
	1.97210681f, 1.96998596f, 1.96786714f, 1.96575022f, 1.96363509f, 1.96152186f, 1.95941043f, 1.9573009f,
	1.95519304f, 1.95308709f, 1.95098293f, 1.94888055f, 1.94677985f, 1.94468093f, 1.94258368f, 1.94048822f,
	1.93839443f, 1.9363023f, 1.93421185f, 1.93212306f, 1.93003595f, 1.9279505f, 1.9258666f, 1.92378438f,
	1.9217037f, 1.91962457f, 1.91754711f, 1.91547108f, 1.91339672f, 1.9113239f, 1.90925252f, 1.90718269f,
	1.90511429f, 1.90304744f, 1.90098202f, 1.89891815f, 1.89685571f, 1.89479458f, 1.892735f, 1.89067686f,
	1.88862002f, 1.88656461f, 1.88451064f, 1.88245797f, 1.88040662f, 1.8783567f, 1.87630808f, 1.87426078f,
	1.87221479f, 1.87017012f, 1.86812663f, 1.86608458f, 1.86404371f, 1.86200416f, 1.8599658f, 1.85792863f,
	1.85589278f, 1.85385811f, 1.85182464f, 1.84979236f, 1.84776127f, 1.84573138f, 1.84370255f, 1.84167492f,
	1.83964849f, 1.83762312f, 1.83559895f, 1.83357584f, 1.83155382f, 1.82953286f, 1.8275131f, 1.82549429f,
	1.82347655f, 1.82145989f, 1.8194443f, 1.81742978f, 1.81541622f, 1.81340361f, 1.81139207f, 1.80938148f,
	1.80737197f, 1.8053633f, 1.80335569f, 1.80134904f, 1.79934323f, 1.79733849f, 1.79533458f, 1.79333162f,
	1.79132962f, 1.78932846f, 1.78732812f, 1.78532875f, 1.78333032f, 1.78133261f, 1.77933586f, 1.77733982f,
	1.77534473f, 1.77335048f, 1.77135694f, 1.76936424f, 1.76737237f, 1.76538134f, 1.76339102f, 1.76140153f,
	1.75941277f, 1.75742471f, 1.75543737f, 1.75345087f, 1.75146508f, 1.74948001f, 1.74749565f, 1.74551201f,
	1.74352896f, 1.74154675f, 1.73956513f, 1.73758411f, 1.73560393f, 1.73362422f, 1.73164523f, 1.72966695f,
	1.72768915f, 1.72571206f, 1.72373557f, 1.72175968f, 1.71978438f, 1.71780968f, 1.71583557f, 1.71386194f,
	1.71188903f, 1.70991647f, 1.70794463f, 1.70597327f, 1.70400238f, 1.70203209f, 1.70006227f, 1.69809294f,
	1.6961242f, 1.69415581f, 1.69218802f, 1.69022059f, 1.68825376f, 1.68628728f, 1.68432128f, 1.68235576f,
	1.6803906f, 1.67842591f, 1.67646158f, 1.67449772f, 1.67253423f, 1.67057121f, 1.66860843f, 1.66664612f,
	1.66468418f, 1.66272259f, 1.66076136f, 1.65880048f, 1.65683997f, 1.65487981f, 1.65291989f, 1.65096033f,
	1.649001f, 1.64704204f, 1.64508343f, 1.64312506f, 1.64116693f, 1.63920903f, 1.6372515f, 1.6352942f,
	1.63333714f, 1.63138032f, 1.62942362f, 1.62746727f, 1.62551117f, 1.62355518f, 1.62159944f, 1.61964393f,
	1.61768854f, 1.61573327f, 1.61377835f, 1.61182344f, 1.60986876f, 1.60791421f, 1.60595977f, 1.60400558f,
	1.60205138f, 1.60009742f, 1.59814346f, 1.59618974f, 1.59423602f, 1.5922823f, 1.59032881f, 1.58837533f,
	1.58642197f, 1.5844686f, 1.58251536f, 1.58056211f, 1.57860887f, 1.57665575f, 1.57470262f, 1.5727495f,
	1.57079637f, 1.56884325f, 1.56689012f, 1.56493688f, 1.56298375f, 1.56103051f, 1.55907726f, 1.55712402f,
	1.55517066f, 1.55321729f, 1.55126381f, 1.54931033f, 1.54735672f, 1.545403f, 1.54344916f, 1.5414952f,
	1.53954124f, 1.53758705f, 1.53563285f, 1.53367841f, 1.53172386f, 1.52976918f, 1.52781439f, 1.52585936f,
	1.52390409f, 1.52194881f, 1.51999319f, 1.51803744f, 1.51608157f, 1.51412535f, 1.512169f, 1.51021242f,
	1.5082556f, 1.50629854f, 1.50434113f, 1.50238359f, 1.50042582f, 1.49846768f, 1.49650931f, 1.49455059f,
	1.49259162f, 1.49063241f, 1.48867285f, 1.48671293f, 1.48475266f, 1.48279214f, 1.48083127f, 1.47887003f,
	1.47690845f, 1.4749465f, 1.47298419f, 1.47102153f, 1.46905839f, 1.4670949f, 1.46513104f, 1.46316671f,
	1.46120203f, 1.45923698f, 1.45727134f, 1.45530534f, 1.45333898f, 1.45137203f, 1.44940472f, 1.44743681f,
	1.44546854f, 1.44349968f, 1.44153035f, 1.43956053f, 1.43759024f, 1.43561935f, 1.43364799f, 1.43167615f,
	1.42970371f, 1.42773068f, 1.42575705f, 1.42378294f, 1.42180824f, 1.41983294f, 1.41785705f, 1.41588056f,
	1.41390347f, 1.41192567f, 1.4099474f, 1.4079684f, 1.40598881f, 1.40400851f, 1.40202761f, 1.40004599f,
	1.39806366f, 1.39608073f, 1.39409697f, 1.39211261f, 1.39012754f, 1.38814175f, 1.38615525f, 1.38416791f,
	1.38217998f, 1.38019121f, 1.3782016f, 1.37621129f, 1.37422025f, 1.37222838f, 1.37023568f, 1.36824226f,
	1.36624789f, 1.36425281f, 1.36225688f, 1.36026001f, 1.35826242f, 1.35626388f, 1.3542645f, 1.35226417f,
	1.35026312f, 1.348261f, 1.34625804f, 1.34425414f, 1.34224939f, 1.3402437f, 1.33823693f, 1.33622932f,
	1.33422077f, 1.33221114f, 1.33020055f, 1.32818902f, 1.32617652f, 1.32416296f, 1.32214832f, 1.32013273f,
	1.31811607f, 1.31609833f, 1.31407964f, 1.31205976f, 1.31003881f, 1.3080169f, 1.30599368f, 1.3039695f,
	1.30194414f, 1.2999177f, 1.29789007f, 1.29586136f, 1.29383147f, 1.29180026f, 1.28976798f, 1.28773451f,
	1.28569984f, 1.28366399f, 1.28162682f, 1.27958858f, 1.27754891f, 1.27550805f, 1.27346599f, 1.27142262f,
	1.26937783f, 1.26733184f, 1.26528454f, 1.26323593f, 1.261186f, 1.25913477f, 1.2570821f, 1.25502801f,
	1.2529726f, 1.25091588f, 1.24885762f, 1.24679804f, 1.24473703f, 1.24267447f, 1.2406106f, 1.23854518f,
	1.23647833f, 1.23441005f, 1.2323401f, 1.23026884f, 1.22819591f, 1.22612154f, 1.22404552f, 1.22196805f,
	1.21988893f, 1.21780837f, 1.21572602f, 1.21364224f, 1.21155667f, 1.20946956f, 1.20738077f, 1.20529032f,
	1.20319831f, 1.20110452f, 1.19900894f, 1.19691181f, 1.19481277f, 1.19271219f, 1.19060969f, 1.18850553f,
	1.18639958f, 1.18429184f, 1.18218219f, 1.18007076f, 1.17795753f, 1.1758424f, 1.17372549f, 1.17160666f,
	1.16948593f, 1.16736329f, 1.16523862f, 1.16311216f, 1.16098368f, 1.15885317f, 1.15672076f, 1.15458643f,
	1.15244997f, 1.15031147f, 1.14817095f, 1.1460284f, 1.14388371f, 1.14173698f, 1.13958812f, 1.13743711f,
	1.13528395f, 1.13312864f, 1.13097119f, 1.12881148f, 1.12664962f, 1.12448561f, 1.12231922f, 1.12015057f,
	1.11797976f, 1.11580658f, 1.11363113f, 1.11145329f, 1.10927308f, 1.10709059f, 1.10490561f, 1.10271835f,
	1.1005286f, 1.09833634f, 1.0961417f, 1.09394467f, 1.09174502f, 1.08954287f, 1.08733821f, 1.08513093f,
	1.08292115f, 1.08070874f, 1.07849383f, 1.07627618f, 1.07405579f, 1.0718329f, 1.06960726f, 1.06737888f,
	1.06514776f, 1.06291378f, 1.06067717f, 1.05843771f, 1.05619538f, 1.05395031f, 1.05170226f, 1.04945135f,
	1.04719758f, 1.04494083f, 1.0426811f, 1.04041839f, 1.03815269f, 1.03588402f, 1.03361225f, 1.03133738f,
	1.02905941f, 1.02677834f, 1.02449405f, 1.02220666f, 1.01991606f, 1.01762223f, 1.01532507f, 1.01302469f,
	1.01072097f, 1.00841403f, 1.00610363f, 1.0037899f, 1.00147271f, 0.999152064f, 0.99682796f, 0.994500399f,
	0.992169261f, 0.989834607f, 0.987496376f, 0.98515451f, 0.982809007f, 0.980459809f, 0.978106916f, 0.975750327f,
	0.973389924f, 0.971025705f, 0.968657732f, 0.966285825f, 0.963910103f, 0.961530387f, 0.959146738f, 0.956759095f,
	0.954367459f, 0.95197171f, 0.949571908f, 0.947167933f, 0.944759846f, 0.942347527f, 0.939930975f, 0.937510192f,
	0.935085058f, 0.932655573f, 0.930221677f, 0.92778343f, 0.925340652f, 0.922893405f, 0.920441628f, 0.91798526f,
	0.915524244f, 0.913058579f, 0.910588205f, 0.908113062f, 0.905633211f, 0.903148472f, 0.900658846f, 0.898164272f,
	0.895664811f, 0.893160284f, 0.89065069f, 0.888136029f, 0.885616183f, 0.883091152f, 0.880560875f, 0.878025293f,
	0.875484407f, 0.872938037f, 0.870386302f, 0.867829025f, 0.865266204f, 0.862697721f, 0.860123634f, 0.857543826f,
	0.854958296f, 0.852366865f, 0.849769533f, 0.847166359f, 0.844557106f, 0.841941774f, 0.839320362f, 0.83669275f,
	0.83405894f, 0.831418753f, 0.828772247f, 0.826119304f, 0.823459804f, 0.820793808f, 0.818121076f, 0.815441728f,
	0.812755585f, 0.810062528f, 0.807362616f, 0.804655671f, 0.801941693f, 0.799220562f, 0.796492219f, 0.793756545f,
	0.791013539f, 0.788263023f, 0.785504997f, 0.782739282f, 0.779965937f, 0.777184725f, 0.774395704f, 0.771598637f,
	0.768793523f, 0.765980303f, 0.763158798f, 0.760328889f, 0.757490635f, 0.754643738f, 0.751788259f, 0.748924017f,
	0.746050894f, 0.74316889f, 0.740277767f, 0.737377465f, 0.734467864f, 0.731548846f, 0.72862035f, 0.725682199f,
	0.722734272f, 0.719776452f, 0.716808617f, 0.71383065f, 0.710842371f, 0.707843781f, 0.70483458f, 0.701814711f,
	0.698783994f, 0.695742309f, 0.692689538f, 0.689625442f, 0.686549962f, 0.683462858f, 0.680364072f, 0.677253306f,
	0.674130499f, 0.670995414f, 0.667847931f, 0.664687812f, 0.661514938f, 0.65832901f, 0.655129969f, 0.651917517f,
	0.648691535f, 0.645451725f, 0.642197907f, 0.638929844f, 0.635647416f, 0.632350266f, 0.629038215f, 0.625711083f,
	0.622368515f, 0.61901027f, 0.61563617f, 0.612245858f, 0.608839095f, 0.605415642f, 0.601975143f, 0.598517358f,
	0.595041931f, 0.591548562f, 0.588036954f, 0.584506691f, 0.580957532f, 0.577389121f, 0.573800981f, 0.570192873f,
	0.566564322f, 0.562914968f, 0.559244394f, 0.555552125f, 0.551837802f, 0.548100889f, 0.544340968f, 0.540557563f,
	0.536750197f, 0.532918274f, 0.529061258f, 0.525178671f, 0.521269858f, 0.517334282f, 0.513371348f, 0.509380281f,
	0.505360484f, 0.501311302f, 0.49723199f, 0.493121773f, 0.488979876f, 0.484805465f, 0.480597734f, 0.476355731f,
	0.472078592f, 0.467765301f, 0.463414878f, 0.459026217f, 0.454598278f, 0.450129837f, 0.445619673f, 0.441066533f,
	0.436469018f, 0.431825757f, 0.427135259f, 0.422395885f, 0.417605996f, 0.412763864f, 0.407867551f, 0.40291512f,
	0.397904485f, 0.392833382f, 0.387699455f, 0.382500172f, 0.37723276f, 0.371894419f, 0.36648196f, 0.360992104f,
	0.355421185f, 0.34976542f, 0.344020545f, 0.338182032f, 0.332244962f, 0.326203912f, 0.320052981f, 0.313785732f,
	0.307395041f, 0.300873041f, 0.29421097f, 0.287399083f, 0.280426443f, 0.27328077f, 0.265948087f, 0.25841251f,
	0.250655651f, 0.242656365f, 0.234389767f, 0.225826517f, 0.216931462f, 0.207661986f, 0.197965458f, 0.187775746f,
	0.17700769f, 0.165548444f, 0.153243005f, 0.13986823f, 0.125081524f, 0.108306102f, 0.0884171501f, 0.0625101775f
};

static float Team_FastAcos( float x ) {
	int idx;

	if ( x < -1.0f ) {
		x = -1.0f;
	}
	if ( x > 1.0f ) {
		x = 1.0f;
	}
	idx = (int)( 511.9f * ( x + 1.0f ) );
	return acosTable[idx];
}

void Team_CheckSeeCarrier( gentity_t *ent ) {
	int			team;
	gclient_t	*cl;

	team = ent->client->sess.sessionTeam;
	cl = ent->client;

	if ( team == TEAM_RED ) {
		if ( teamgame.redStatus == FLAG_TAKEN ) {
			if ( level.time - level.redSeeCarrierTime < 10000 ) {
				return;
			}
			if ( level.time - cl->lastFlagSeeTime > 1000 ) {
				gentity_t	*carrier = NULL;
				int			i;
				trace_t		tr;

				cl->lastFlagSeeTime = level.time;
				for ( i = 0; i < level.maxclients; i++ ) {
					carrier = &g_entities[i];
					if ( carrier->client && ( carrier->client->ps.powerups[PW_REDFLAG] || carrier->client->ps.powerups[PW_NEUTRALFLAG] ) ) {
						break;
					}
				}
				if ( !carrier->client ) {
					return;
				}
				trap_Trace( &tr, cl->ps.origin, NULL, NULL, carrier->client->ps.origin, -1, MASK_SOLID );
				if ( tr.fraction == 1.0f ) {
					vec3_t	dir, forward;
					float	angle;

					AngleVectors( cl->ps.viewangles, forward, NULL, NULL );
					VectorSubtract( carrier->client->ps.origin, cl->ps.origin, dir );
					VectorNormalize( dir );
					VectorNormalize( forward );
					angle = Team_FastAcos( DotProduct( dir, forward ) );
					if ( angle > M_PI ) {
						angle = 2.0f * M_PI - angle;
					}
					if ( angle <= (float)( M_PI * 0.25 ) ) {
						trap_SendServerCommand( ent - g_entities, "autoradio event_seecarrier" );
						level.redSeeCarrierTime = level.time;
					}
				}
			}
		}
	}

	if ( team == TEAM_BLUE ) {
		if ( teamgame.blueStatus == FLAG_TAKEN ) {
			if ( level.time - level.blueSeeCarrierTime < 10000 ) {
				return;
			}
			if ( level.time - cl->lastFlagSeeTime > 1000 ) {
				gentity_t	*carrier = NULL;
				int			i;
				trace_t		tr;

				cl->lastFlagSeeTime = level.time;
				for ( i = 0; i < level.maxclients; i++ ) {
					carrier = &g_entities[i];
					if ( carrier->client && ( carrier->client->ps.powerups[PW_BLUEFLAG] || carrier->client->ps.powerups[PW_NEUTRALFLAG] ) ) {
						break;
					}
				}
				if ( !carrier->client ) {
					return;
				}
				if ( !carrier->client->ps.powerups[PW_BLUEFLAG] ) {
					return;
				}
				trap_Trace( &tr, cl->ps.origin, NULL, NULL, carrier->client->ps.origin, -1, MASK_SOLID );
				if ( tr.fraction == 1.0f ) {
					vec3_t	dir, forward;
					float	angle;

					AngleVectors( cl->ps.viewangles, forward, NULL, NULL );
					VectorSubtract( carrier->client->ps.origin, cl->ps.origin, dir );
					VectorNormalize( dir );
					VectorNormalize( forward );
					angle = Team_FastAcos( DotProduct( dir, forward ) );
					if ( angle > M_PI ) {
						angle = 2.0f * M_PI - angle;
					}
					if ( angle <= (float)( M_PI * 0.25 ) ) {
						trap_SendServerCommand( ent - g_entities, "autoradio event_seecarrier" );
						level.blueSeeCarrierTime = level.time;
					}
				}
			}
		}
	}
}


#ifdef MISSIONPACK
/*
================
Obelisks
================
*/

static void ObeliskRegen( gentity_t *self ) {
	self->nextthink = level.time + g_obeliskRegenPeriod.integer * 1000;
	if( self->health >= g_obeliskHealth.integer ) {
		return;
	}

	G_AddEvent( self, EV_POWERUP_REGEN, 0 );
	self->health += g_obeliskRegenAmount.integer;
	if ( self->health > g_obeliskHealth.integer ) {
		self->health = g_obeliskHealth.integer;
	}

	self->activator->s.modelindex2 = self->health * 0xff / g_obeliskHealth.integer;
	self->activator->s.frame = 0;
}


static void ObeliskRespawn( gentity_t *self ) {
	self->takedamage = qtrue;
	self->health = g_obeliskHealth.integer;

	self->think = ObeliskRegen;
	self->nextthink = level.time + g_obeliskRegenPeriod.integer * 1000;

	self->activator->s.frame = 0;
}


static void ObeliskDie( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod ) {
	int			otherTeam;

	otherTeam = OtherTeam( self->spawnflags );
	AddTeamScore(self->s.pos.trBase, otherTeam, 1);
	Team_ForceGesture(otherTeam);

	CalculateRanks();

	self->takedamage = qfalse;
	self->think = ObeliskRespawn;
	self->nextthink = level.time + g_obeliskRespawnDelay.integer * 1000;

	self->activator->s.modelindex2 = 0xff;
	self->activator->s.frame = 2;

	G_AddEvent( self->activator, EV_OBELISKEXPLODE, 0 );

	AddScore(attacker, self->r.currentOrigin, CTF_CAPTURE_BONUS);

	// add the sprite over the player's head
	attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
	attacker->client->ps.eFlags |= EF_AWARD_CAP;
	attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	attacker->client->ps.persistant[PERS_CAPTURES]++;

	teamgame.redObeliskAttackedTime = 0;
	teamgame.blueObeliskAttackedTime = 0;
}


static void ObeliskTouch( gentity_t *self, gentity_t *other, trace_t *trace ) {
	int			tokens;

	if ( !other->client ) {
		return;
	}

	if ( OtherTeam(other->client->sess.sessionTeam) != self->spawnflags ) {
		return;
	}

	tokens = other->client->ps.generic1;
	if( tokens <= 0 ) {
		return;
	}

	PrintMsg(NULL, "%s" S_COLOR_WHITE " brought in %i skull%s.\n",
					other->client->pers.netname, tokens, tokens ? "s" : "" );

	AddTeamScore(self->s.pos.trBase, other->client->sess.sessionTeam, tokens);
	Team_ForceGesture(other->client->sess.sessionTeam);

	AddScore(other, self->r.currentOrigin, CTF_CAPTURE_BONUS*tokens);

	// add the sprite over the player's head
	other->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
	other->client->ps.eFlags |= EF_AWARD_CAP;
	other->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	other->client->ps.persistant[PERS_CAPTURES] += tokens;
	
	other->client->ps.generic1 = 0;
	CalculateRanks();

	Team_CaptureFlagSound( self, self->spawnflags );
}

static void ObeliskPain( gentity_t *self, gentity_t *attacker, int damage ) {
	int actualDamage = damage / 10;
	if (actualDamage <= 0) {
		actualDamage = 1;
	}
	self->activator->s.modelindex2 = self->health * 0xff / g_obeliskHealth.integer;
	if (!self->activator->s.frame) {
		G_AddEvent(self, EV_OBELISKPAIN, 0);
	}
	self->activator->s.frame = 1;
	AddScore(attacker, self->r.currentOrigin, actualDamage);
}

gentity_t *SpawnObelisk( vec3_t origin, int team, int spawnflags) {
	trace_t		tr;
	vec3_t		dest;
	gentity_t	*ent;

	ent = G_Spawn();

	VectorCopy( origin, ent->s.origin );
	VectorCopy( origin, ent->s.pos.trBase );
	VectorCopy( origin, ent->r.currentOrigin );

	VectorSet( ent->r.mins, -15, -15, 0 );
	VectorSet( ent->r.maxs, 15, 15, 87 );

	ent->s.eType = ET_GENERAL;
	ent->flags = FL_NO_KNOCKBACK;

	if( g_gametype.integer == GT_OBELISK ) {
		ent->r.contents = CONTENTS_SOLID;
		ent->takedamage = qtrue;
		ent->health = g_obeliskHealth.integer;
		ent->die = ObeliskDie;
		ent->pain = ObeliskPain;
		ent->think = ObeliskRegen;
		ent->nextthink = level.time + g_obeliskRegenPeriod.integer * 1000;
	}
	if( g_gametype.integer == GT_HARVESTER ) {
		ent->r.contents = CONTENTS_TRIGGER;
		ent->touch = ObeliskTouch;
	}

	if ( spawnflags & 1 ) {
		// suspended
		G_SetOrigin( ent, ent->s.origin );
	} else {
		// mappers like to put them exactly on the floor, but being coplanar
		// will sometimes show up as starting in solid, so lif it up one pixel
		ent->s.origin[2] += 1;

		// drop to floor
		VectorSet( dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096 );
		trap_Trace( &tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID );
		if ( tr.startsolid ) {
			ent->s.origin[2] -= 1;
			G_Printf( "SpawnObelisk: %s startsolid at %s\n", ent->classname, vtos(ent->s.origin) );

			ent->s.groundEntityNum = ENTITYNUM_NONE;
			G_SetOrigin( ent, ent->s.origin );
		}
		else {
			// allow to ride movers
			ent->s.groundEntityNum = tr.entityNum;
			G_SetOrigin( ent, tr.endpos );
		}
	}

	ent->spawnflags = team;

	trap_LinkEntity( ent );

	return ent;
}

/*QUAKED team_redobelisk (1 0 0) (-16 -16 0) (16 16 8)
*/
void SP_team_redobelisk( gentity_t *ent ) {
	gentity_t *obelisk;

	if ( g_gametype.integer <= GT_TEAM ) {
		G_FreeEntity(ent);
		return;
	}
	ent->s.eType = ET_TEAM;
	if ( g_gametype.integer == GT_OBELISK ) {
		obelisk = SpawnObelisk( ent->s.origin, TEAM_RED, ent->spawnflags );
		obelisk->activator = ent;
		// initial obelisk health value
		ent->s.modelindex2 = 0xff;
		ent->s.frame = 0;
	}
	if ( g_gametype.integer == GT_HARVESTER ) {
		obelisk = SpawnObelisk( ent->s.origin, TEAM_RED, ent->spawnflags );
		obelisk->activator = ent;
	}
	ent->s.modelindex = TEAM_RED;
	trap_LinkEntity(ent);
}

/*QUAKED team_blueobelisk (0 0 1) (-16 -16 0) (16 16 88)
*/
void SP_team_blueobelisk( gentity_t *ent ) {
	gentity_t *obelisk;

	if ( g_gametype.integer <= GT_TEAM ) {
		G_FreeEntity(ent);
		return;
	}
	ent->s.eType = ET_TEAM;
	if ( g_gametype.integer == GT_OBELISK ) {
		obelisk = SpawnObelisk( ent->s.origin, TEAM_BLUE, ent->spawnflags );
		obelisk->activator = ent;
		// initial obelisk health value
		ent->s.modelindex2 = 0xff;
		ent->s.frame = 0;
	}
	if ( g_gametype.integer == GT_HARVESTER ) {
		obelisk = SpawnObelisk( ent->s.origin, TEAM_BLUE, ent->spawnflags );
		obelisk->activator = ent;
	}
	ent->s.modelindex = TEAM_BLUE;
	trap_LinkEntity(ent);
}

/*QUAKED team_neutralobelisk (0 0 1) (-16 -16 0) (16 16 88)
*/
void SP_team_neutralobelisk( gentity_t *ent ) {
	if ( g_gametype.integer != GT_1FCTF && g_gametype.integer != GT_HARVESTER ) {
		G_FreeEntity(ent);
		return;
	}
	ent->s.eType = ET_TEAM;
	if ( g_gametype.integer == GT_HARVESTER) {
		neutralObelisk = SpawnObelisk( ent->s.origin, TEAM_FREE, ent->spawnflags);
		neutralObelisk->spawnflags = TEAM_FREE;
	}
	ent->s.modelindex = TEAM_FREE;
	trap_LinkEntity(ent);
}


/*
================
CheckObeliskAttack
================
*/
qboolean CheckObeliskAttack( gentity_t *obelisk, gentity_t *attacker ) {
	gentity_t	*te;

	// if this really is an obelisk
	if( obelisk->die != ObeliskDie ) {
		return qfalse;
	}

	// if the attacker is a client
	if( !attacker->client ) {
		return qfalse;
	}

	// if the obelisk is on the same team as the attacker then don't hurt it
	if( obelisk->spawnflags == attacker->client->sess.sessionTeam ) {
		return qtrue;
	}

	// obelisk may be hurt

	// if not played any sounds recently
	if ((obelisk->spawnflags == TEAM_RED &&
		teamgame.redObeliskAttackedTime < level.time - OVERLOAD_ATTACK_BASE_SOUND_TIME) ||
		(obelisk->spawnflags == TEAM_BLUE &&
		teamgame.blueObeliskAttackedTime < level.time - OVERLOAD_ATTACK_BASE_SOUND_TIME) ) {

		// tell which obelisk is under attack
		te = G_TempEntity( obelisk->s.pos.trBase, EV_GLOBAL_TEAM_SOUND );
		if( obelisk->spawnflags == TEAM_RED ) {
			te->s.eventParm = GTS_REDOBELISK_ATTACKED;
			teamgame.redObeliskAttackedTime = level.time;
		}
		else {
			te->s.eventParm = GTS_BLUEOBELISK_ATTACKED;
			teamgame.blueObeliskAttackedTime = level.time;
		}
		te->r.svFlags |= SVF_BROADCAST;
	}

	return qfalse;
}
#endif
