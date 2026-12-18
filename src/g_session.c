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


/*
=======================================================================

  SESSION DATA

Session data is the only data that stays persistant across level loads
and tournament restarts.
=======================================================================
*/

/*
================
G_WriteClientSessionData

Called on game shutdown
================
*/
void G_WriteClientSessionData( gclient_t *client ) {
	const char	*s;
	const char	*var;
	int			team;

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		team = client->sess.realTeam;
	} else {
		team = client->sess.sessionTeam;
	}

	s = va("%i %i %i %i %i %i %i %i %i",
		team,
		team,
		client->sess.spectatorTime,
		client->sess.spectatorState,
		client->sess.spectatorClient,
		client->sess.wins,
		client->sess.losses,
		client->sess.coachTeam,
		client->sess.teamLeader
		);

	var = va( "session%i", client - level.clients );

	trap_Cvar_Set( var, s );
}

/*
================
G_ReadSessionData

Called on a reconnect
================
*/
void G_ReadSessionData( gclient_t *client ) {
	char	s[MAX_STRING_CHARS];
	const char	*var;
	char	unused[MAX_STRING_CHARS];

	int teamLeader;
	int spectatorState;
	int sessionTeam;
	int realTeam;

	var = va( "session%i", client - level.clients );
	trap_Cvar_VariableStringBuffer( var, s, sizeof(s) );

	sessionTeam = TEAM_SPECTATOR;
	realTeam = TEAM_SPECTATOR;
	spectatorState = SPECTATOR_FREE;
	teamLeader = 0;
	client->sess.coachTeam = 0;

	sscanf( s, "%i %i %i %i %i %i %i %i %i %s",
		&sessionTeam,
		&realTeam,
		&client->sess.spectatorTime,
		&spectatorState,
		&client->sess.spectatorClient,
		&client->sess.wins,
		&client->sess.losses,
		&client->sess.coachTeam,
		&teamLeader,
		unused
		);

	client->sess.sessionTeam = (team_t)sessionTeam;
	client->sess.realTeam = (team_t)realTeam;
	client->sess.spectatorState = (spectatorState_t)spectatorState;
	client->sess.teamLeader = (qboolean)teamLeader;
}


/*
================
G_InitSessionData

Called on a first-time connect
================
*/
void G_InitSessionData( gclient_t *client, char *userinfo ) {
	clientSession_t	*sess;
	const char		*value;
	int				autoJoin;

	sess = &client->sess;
	autoJoin = g_teamAutoJoin.integer;

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		autoJoin = 0;
	}
	if ( g_gametype.integer == GT_CTF || g_gametype.integer == GT_1FCTF || g_gametype.integer == GT_TEAM ) {
		autoJoin = 0;
	}
	if ( g_gametype.integer == GT_CCTF ) {
		autoJoin = 0;
	}
	if ( g_gametype.integer == GT_PORTAL ) {
		autoJoin = 1;
	}

	// initial team determination
	if ( g_gametype.integer >= GT_TEAM ) {
		if ( autoJoin ) {
			sess->sessionTeam = PickTeam( -1 );
		} else {
			// always spawn as spectator in team games
			sess->sessionTeam = TEAM_SPECTATOR;
			if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
				sess->realTeam = TEAM_SPECTATOR;
			}
		}
	} else {
		value = Info_ValueForKey( userinfo, "team" );
		if ( value[0] == 's' ) {
			// a willing spectator, not a waiting-in-line
			sess->sessionTeam = TEAM_SPECTATOR;
		} else {
			switch ( g_gametype.integer ) {
			default:
			case GT_FFA:
			case GT_SINGLE_PLAYER:
				if ( g_maxGameClients.integer > 0 && 
					level.numNonSpectatorClients >= g_maxGameClients.integer ) {
					sess->sessionTeam = TEAM_SPECTATOR;
				} else {
					sess->sessionTeam = TEAM_FREE;
				}
				break;
			case GT_TOURNAMENT:
				// if the game is full, go into a waiting mode
				if ( level.numNonSpectatorClients >= 2 ) {
					sess->sessionTeam = TEAM_SPECTATOR;
				} else {
					sess->sessionTeam = TEAM_FREE;
				}
				break;
			}
		}
	}

	sess->spectatorState = SPECTATOR_FREE;
	sess->spectatorTime = level.time;

	G_WriteClientSessionData( client );
}


/*
==================
G_InitWorldSession

==================
*/
void G_InitWorldSession( void ) {
	char	s[MAX_STRING_CHARS];
	int		gt = 0;

	trap_Cvar_VariableStringBuffer( "session", s, sizeof(s) );
	sscanf( s, "%i %i", &gt, &level.portalTourneyRound );

	// if switching between team and non-team gametypes, clear client sessions
	if ( ( g_gametype.integer >= GT_TEAM && gt < GT_TEAM ) ||
		( g_gametype.integer < GT_TEAM && gt >= GT_TEAM ) ) {
		level.newSession = qtrue;
	}
}

/*
==================
G_WriteSessionData

==================
*/
void G_WriteSessionData( void ) {
	int		i;

	trap_Cvar_Set( "session", va("%i %i", g_gametype.integer, level.portalTourneyRound) );

	for ( i = 0 ; i < level.maxclients ; i++ ) {
		if ( level.clients[i].pers.connected == CON_CONNECTED ) {
			G_WriteClientSessionData( &level.clients[i] );
		}
	}
}
