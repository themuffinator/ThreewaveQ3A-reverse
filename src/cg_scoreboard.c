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
// cg_scoreboard -- draw the scoreboard on top of the game screen
#include "cg_local.h"


#define	SCOREBOARD_X		(0)

#define SB_HEADER			86
#define SB_TOP				(SB_HEADER+32)

// Where the status bar starts, so we don't overwrite it
#define SB_STATUSBAR		420

#define SB_NORMAL_HEIGHT	40
#define SB_INTER_HEIGHT		16 // interleaved height

#define SB_MAXCLIENTS_NORMAL  ((SB_STATUSBAR - SB_TOP) / SB_NORMAL_HEIGHT)
#define SB_MAXCLIENTS_INTER   ((SB_STATUSBAR - SB_TOP) / SB_INTER_HEIGHT - 1)

// Used when interleaved
#define SB_LEFT_BOTICON_X	(SCOREBOARD_X+0)
#define SB_LEFT_HEAD_X		(SCOREBOARD_X+32)
#define SB_RIGHT_BOTICON_X	(SCOREBOARD_X+64)
#define SB_RIGHT_HEAD_X		(SCOREBOARD_X+96)
// Normal
#define SB_BOTICON_X		(SCOREBOARD_X+32)
#define SB_HEAD_X			(SCOREBOARD_X+64)

#define SB_SCORELINE_X		112

#define SB_RATING_WIDTH	    (6 * BIGCHAR_WIDTH) // width 6
#define SB_SCORE_X			(SB_SCORELINE_X + BIGCHAR_WIDTH) // width 6
#define SB_RATING_X			(SB_SCORELINE_X + 6 * BIGCHAR_WIDTH) // width 6
#define SB_PING_X			(SB_SCORELINE_X + 12 * BIGCHAR_WIDTH + 8) // width 5
#define SB_TIME_X			(SB_SCORELINE_X + 17 * BIGCHAR_WIDTH + 8) // width 5
#define SB_NAME_X			(SB_SCORELINE_X + 22 * BIGCHAR_WIDTH) // width 15

static qboolean localClient; // true if local client has been displayed

/*
=================
CG_DrawCornerFrames
=================
*/
static void CG_DrawCornerFrames( int x, int y, int w, int h ) {
	CG_DrawPic( (float)( x - 3 ), (float)( y - 3 ), 32.0f, 32.0f, cgs.media.motdShaders[0] );
	CG_DrawPic( (float)( x + w - 29 ), (float)( y - 3 ), 32.0f, 32.0f, cgs.media.motdShaders[1] );
	CG_DrawPic( (float)( x - 3 ), (float)( y + h - 29 ), 32.0f, 32.0f, cgs.media.motdShaders[2] );
	CG_DrawPic( (float)( x + w - 29 ), (float)( y + h - 29 ), 32.0f, 32.0f, cgs.media.motdShaders[3] );
}

/*
=================
CG_DrawClientScore (classic Q3A scoreboard, fn#274)
=================
*/
static void CG_DrawClientScore( int y, score_t *score, float *color, float fade, qboolean largeFormat ) {
	char	string[1024];
	vec3_t	headAngles;
	clientInfo_t	*ci;
	int iconx, headx;

	if ( cgs.gametype == GT_CTFS ) {
		largeFormat = qfalse;
	}

	if ( score->client < 0 || score->client >= cgs.maxclients ) {
		Com_Printf( "Bad score->client: %i\n", score->client );
		return;
	}

	ci = &cgs.clientinfo[score->client];

	iconx = SB_BOTICON_X + (SB_RATING_WIDTH / 2);
	headx = SB_HEAD_X + (SB_RATING_WIDTH / 2);

	// draw the handicap or bot skill marker (unless player has flag)
	if ( ci->powerups & ( 1 << PW_NEUTRALFLAG ) ) {
		if ( largeFormat ) {
			CG_DrawFlagModel( (float)iconx, (float)( y - ( 32 - BIGCHAR_HEIGHT ) / 2 ), 32.0f, 32.0f, TEAM_FREE, qfalse );
		} else {
			CG_DrawFlagModel( (float)iconx, (float)y, 16.0f, 16.0f, TEAM_FREE, qfalse );
		}
	} else if ( ci->powerups & ( 1 << PW_REDFLAG ) ) {
		if ( largeFormat ) {
			CG_DrawFlagModel( (float)iconx, (float)( y - ( 32 - BIGCHAR_HEIGHT ) / 2 ), 32.0f, 32.0f, TEAM_RED, qfalse );
		} else {
			CG_DrawFlagModel( (float)iconx, (float)y, 16.0f, 16.0f, TEAM_RED, qfalse );
		}
	} else if ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) {
		if ( largeFormat ) {
			CG_DrawFlagModel( (float)iconx, (float)( y - ( 32 - BIGCHAR_HEIGHT ) / 2 ), 32.0f, 32.0f, TEAM_BLUE, qfalse );
		} else {
			CG_DrawFlagModel( (float)iconx, (float)y, 16.0f, 16.0f, TEAM_BLUE, qfalse );
		}
	} else {
		if ( ci->botSkill > 0 && ci->botSkill <= 5 ) {
			if ( cg_drawIcons.integer ) {
				if ( largeFormat ) {
					CG_DrawPic( (float)iconx, (float)( y - ( 32 - BIGCHAR_HEIGHT ) / 2 ), 32.0f, 32.0f, cgs.media.botSkillShaders[ ci->botSkill - 1 ] );
				} else {
					CG_DrawPic( (float)iconx, (float)y, 16.0f, 16.0f, cgs.media.botSkillShaders[ ci->botSkill - 1 ] );
				}
			}
		} else if ( ci->handicap < 100 ) {
			Com_sprintf( string, sizeof( string ), "%i", ci->handicap );
			if ( cgs.gametype == GT_TOURNAMENT ) {
				CG_DrawSmallStringColor( iconx, y - SMALLCHAR_HEIGHT / 2, string, color );
			} else {
				CG_DrawSmallStringColor( iconx, y, string, color );
			}
		}

		// draw the wins / losses
		if ( cgs.gametype == GT_TOURNAMENT ) {
			Com_sprintf( string, sizeof( string ), "%i/%i", ci->wins, ci->losses );
			if ( ci->handicap < 100 && !ci->botSkill ) {
				CG_DrawSmallStringColor( iconx, y + SMALLCHAR_HEIGHT / 2, string, color );
			} else {
				CG_DrawSmallStringColor( iconx, y, string, color );
			}
		}
	}

	// draw the face
	VectorClear( headAngles );
	headAngles[YAW] = 180;
	if ( largeFormat ) {
		CG_DrawHead( (float)headx, (float)( y - ( ICON_SIZE - BIGCHAR_HEIGHT ) / 2 ), ICON_SIZE, ICON_SIZE,
			score->client, headAngles );
	} else {
		CG_DrawHead( (float)headx, (float)y, 16.0f, 16.0f, score->client, headAngles );
	}

	// draw the score line
	if ( score->ping == -1 ) {
		Com_sprintf( string, sizeof( string ),
			" connecting    %s", ci->name );
	} else if ( ci->team == TEAM_SPECTATOR ) {
		Com_sprintf( string, sizeof( string ),
			" SPECT %3i %4i %s", score->ping, score->time, ci->name );
	} else if ( cgs.gametype == GT_CTFS && ci->joinedMidRound && !cg.intermissionStarted ) {
		Com_sprintf( string, sizeof( string ),
			"^1*DEAD* ^7%3i %4i %s", score->ping, score->time, ci->name );
	} else {
		Com_sprintf( string, sizeof( string ),
			"%5i %4i %4i %s", score->score, score->ping, score->time, ci->name );
	}

	// highlight your position
	if ( score->client == cg.snap->ps.clientNum ) {
		float	hcolor[4];
		int		rank;

		localClient = qtrue;

		if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR
			|| cgs.gametype >= GT_TEAM ) {
			rank = -1;
		} else {
			rank = cg.snap->ps.persistant[PERS_RANK] & ~RANK_TIED_FLAG;
		}
		if ( rank == 0 ) {
			hcolor[0] = 0;
			hcolor[1] = 0;
			hcolor[2] = 0.7f;
		} else if ( rank == 1 ) {
			hcolor[0] = 0.7f;
			hcolor[1] = 0;
			hcolor[2] = 0;
		} else if ( rank == 2 ) {
			hcolor[0] = 0.7f;
			hcolor[1] = 0.7f;
			hcolor[2] = 0;
		} else {
			hcolor[0] = 0.7f;
			hcolor[1] = 0.7f;
			hcolor[2] = 0.7f;
		}

		hcolor[3] = fade * 0.7f;
		CG_FillRect( (float)( SB_SCORELINE_X + BIGCHAR_WIDTH + (SB_RATING_WIDTH / 2) ), (float)y,
			(float)( 640 - SB_SCORELINE_X - BIGCHAR_WIDTH ), (float)( BIGCHAR_HEIGHT + 1 ), hcolor );
	}

	CG_DrawBigString( SB_SCORELINE_X + (SB_RATING_WIDTH / 2), y, string, fade );

	// add the "ready" marker for intermission exiting
	if ( cg.snap->ps.stats[STAT_CLIENTS_READY] & ( 1 << score->client ) ) {
		CG_DrawBigStringColor( iconx, y, "READY", color );
	}
}

/*
=================
CG_TeamScoreboard (classic, fn#275)
=================
*/
static int CG_TeamScoreboard( int y, team_t team, float fade, int maxClients, int lineHeight ) {
	int		i;
	score_t	*score;
	float	color[4];
	int		count;
	clientInfo_t	*ci;

	color[0] = color[1] = color[2] = 1.0f;
	color[3] = fade;

	count = 0;
	for ( i = 0; i < cg.numScores && count < maxClients; i++ ) {
		score = &cg.scores[i];
		ci = &cgs.clientinfo[score->client];

		if ( cgs.gametype == GT_PORTAL ) {
			if ( team == TEAM_FREE ) {
				continue;
			}
		} else if ( team != ci->team ) {
			continue;
		}

		CG_DrawClientScore( y + lineHeight * count, score, color, fade, lineHeight == SB_NORMAL_HEIGHT );

		count++;
	}

	return count;
}

/*
=================
CG_DrawOldScoreboard (fn#276)

Draw the classic Q3A scoreboard
=================
*/
qboolean CG_DrawOldScoreboard( void ) {
	int		x, y, w, i, n1, n2;
	float	fade;
	float	*fadeColor;
	char	*s;
	int		maxClients;
	int		lineHeight;
	int		topBorderSize, bottomBorderSize;
	int		gt;

	gt = cgs.gametype;
	if ( gt == GT_PORTAL ) {
		gt = GT_FFA;
	}

	// don't draw anything if the menu or console is up
	if ( cg_paused.integer ) {
		cg.deferredPlayerLoading = 0;
		return qfalse;
	}

	if ( gt == GT_SINGLE_PLAYER && cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		cg.deferredPlayerLoading = 0;
		return qfalse;
	}

	// don't draw scoreboard during death while warming up
	if ( cg.warmup && !cg.showScores ) {
		return qfalse;
	}

	if ( cg.showScores || cg.predictedPlayerState.pm_type == PM_DEAD ||
		 cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		fade = 1.0f;
		fadeColor = colorWhite;
	} else {
		fadeColor = CG_FadeColor( cg.scoreFadeTime, FADE_TIME );

		if ( !fadeColor ) {
			// next time scoreboard comes up, don't print killer
			cg.deferredPlayerLoading = 0;
			cg.killerName[0] = 0;
			return qfalse;
		}
		fade = *fadeColor;
	}

	// fragged by ... line
	if ( cg.killerName[0] ) {
		s = va( "Fragged by %s", cg.killerName );
		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		x = ( SCREEN_WIDTH - w ) / 2;
		y = 40;
		CG_DrawBigString( x, y, s, fade );
	}

	// current rank
	if ( gt < GT_TEAM ) {
		if ( cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
			if ( cgs.gametype == GT_PORTAL ) {
				s = va( "You have %i frags", cg.snap->ps.persistant[PERS_SCORE] );
			} else {
				s = va( "%s place with %i",
					CG_PlaceString( cg.snap->ps.persistant[PERS_RANK] + 1 ),
					cg.snap->ps.persistant[PERS_SCORE] );
			}
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
			x = ( SCREEN_WIDTH - w ) / 2;
			y = 60;
			CG_DrawBigString( x, y, s, fade );
		}
	} else {
		if ( cg.teamScores[0] == cg.teamScores[1] ) {
			s = va( "Teams are tied at %i", cg.teamScores[0] );
		} else if ( cg.teamScores[0] >= cg.teamScores[1] ) {
			s = va( "Red leads %i to %i", cg.teamScores[0], cg.teamScores[1] );
		} else {
			s = va( "Blue leads %i to %i", cg.teamScores[1], cg.teamScores[0] );
		}

		w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
		x = ( SCREEN_WIDTH - w ) / 2;
		y = 60;
		CG_DrawBigString( x, y, s, fade );
	}

	// scoreboard
	y = SB_HEADER;

	CG_DrawPic( (float)( SB_SCORE_X + (SB_RATING_WIDTH / 2) ), (float)y, 64.0f, 32.0f, cgs.media.scoreboardScore );
	CG_DrawPic( (float)( SB_PING_X - (SB_RATING_WIDTH / 2) ), (float)y, 64.0f, 32.0f, cgs.media.scoreboardPing );
	CG_DrawPic( (float)( SB_TIME_X - (SB_RATING_WIDTH / 2) ), (float)y, 64.0f, 32.0f, cgs.media.scoreboardTime );
	CG_DrawPic( (float)( SB_NAME_X - (SB_RATING_WIDTH / 2) ), (float)y, 64.0f, 32.0f, cgs.media.scoreboardName );

	y = SB_TOP;

	if ( cgs.gametype == GT_CTFS ) {
		maxClients = SB_MAXCLIENTS_INTER;
		lineHeight = SB_INTER_HEIGHT;
		topBorderSize = 8;
		bottomBorderSize = 16;
	} else {
		maxClients = SB_MAXCLIENTS_NORMAL;
		lineHeight = SB_NORMAL_HEIGHT;
		topBorderSize = 16;
		bottomBorderSize = 16;
	}

	localClient = qfalse;

	if ( gt >= GT_TEAM ) {
		y += lineHeight / 2;

		if ( cg.teamScores[0] >= cg.teamScores[1] ) {
			n1 = CG_TeamScoreboard( y, TEAM_RED, fade, maxClients, lineHeight );
			CG_DrawTeamBackground( 0, y - topBorderSize, 640, n1 * lineHeight + bottomBorderSize, 0.33f, TEAM_RED );
			y += ( n1 * lineHeight ) + BIGCHAR_HEIGHT;
			maxClients -= n1;
			n2 = CG_TeamScoreboard( y, TEAM_BLUE, fade, maxClients, lineHeight );
			CG_DrawTeamBackground( 0, y - topBorderSize, 640, n2 * lineHeight + bottomBorderSize, 0.33f, TEAM_BLUE );
			y += ( n2 * lineHeight ) + BIGCHAR_HEIGHT;
			maxClients -= n2;
		} else {
			n1 = CG_TeamScoreboard( y, TEAM_BLUE, fade, maxClients, lineHeight );
			CG_DrawTeamBackground( 0, y - topBorderSize, 640, n1 * lineHeight + bottomBorderSize, 0.33f, TEAM_BLUE );
			y += ( n1 * lineHeight ) + BIGCHAR_HEIGHT;
			maxClients -= n1;
			n2 = CG_TeamScoreboard( y, TEAM_RED, fade, maxClients, lineHeight );
			CG_DrawTeamBackground( 0, y - topBorderSize, 640, n2 * lineHeight + bottomBorderSize, 0.33f, TEAM_RED );
			y += ( n2 * lineHeight ) + BIGCHAR_HEIGHT;
			maxClients -= n2;
		}
		n1 = CG_TeamScoreboard( y, TEAM_SPECTATOR, fade, maxClients, lineHeight );
		y += ( n1 * lineHeight ) + BIGCHAR_HEIGHT;
	} else {
		n1 = CG_TeamScoreboard( y, TEAM_FREE, fade, maxClients, lineHeight );
		y += ( n1 * lineHeight ) + BIGCHAR_HEIGHT;
		n2 = CG_TeamScoreboard( y, TEAM_SPECTATOR, fade, maxClients - n1, lineHeight );
		y += ( n2 * lineHeight ) + BIGCHAR_HEIGHT;
	}

	if ( !localClient ) {
		// draw local client at the bottom
		for ( i = 0; i < cg.numScores; i++ ) {
			if ( cg.scores[i].client == cg.snap->ps.clientNum ) {
				CG_DrawClientScore( y, &cg.scores[i], fadeColor, fade, lineHeight == SB_NORMAL_HEIGHT );
				break;
			}
		}
	}

	// load any models that have been deferred
	if ( ++cg.deferredPlayerLoading > 10 ) {
		CG_LoadDeferredPlayers();
	}

	return qtrue;
}

//================================================================================

/*
================
CG_CenterGiantLine (fn#277)
================
*/
static void CG_CenterGiantLine( float y, const char *string ) {
	float		x;
	vec4_t		color;

	color[0] = 1;
	color[1] = 1;
	color[2] = 1;
	color[3] = 1;

	x = 0.5f * ( 640 - GIANT_WIDTH * CG_DrawStrlen( string ) );

	CG_DrawStringExt( (int)x, (int)y, string, color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
}

/*
=================
CG_DrawOldTourneyScoreboard (fn#278)

Draw the oversize scoreboard for tournaments
=================
*/
void CG_DrawOldTourneyScoreboard( void ) {
	const char		*s;
	vec4_t			color;
	int				min, tens, ones;
	clientInfo_t	*ci;
	int				y;
	int				i;

	// request more scores regularly
	if ( cg.scoresRequestTime + 2000 < cg.time ) {
		cg.scoresRequestTime = cg.time;
		trap_SendClientCommand( "score" );
	}

	color[0] = 1;
	color[1] = 1;
	color[2] = 1;
	color[3] = 1;

	// draw the dialog background
	color[0] = color[1] = color[2] = 0;
	color[3] = 1;
	CG_FillRect( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, color );

	// print the message of the day
	s = CG_ConfigString( CS_MOTD );
	if ( !s[0] ) {
		s = "Scoreboard";
	}

	// print optional title
	CG_CenterGiantLine( 8, s );

	// print server time
	ones = cg.time / 1000;
	min = ones / 60;
	ones %= 60;
	tens = ones / 10;
	ones %= 10;
	s = va( "%i:%i%i", min, tens, ones );

	CG_CenterGiantLine( 64, s );

	// print the two scores
	y = 160;
	if ( cgs.gametype >= GT_TEAM ) {
		CG_DrawStringExt( 8, y, "Red Team", color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
		s = va( "%i", cg.teamScores[0] );
		CG_DrawStringExt( 632 - GIANT_WIDTH * strlen( s ), y, s, color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );

		y += 64;

		CG_DrawStringExt( 8, y, "Blue Team", color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
		s = va( "%i", cg.teamScores[1] );
		CG_DrawStringExt( 632 - GIANT_WIDTH * strlen( s ), y, s, color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
	} else {
		for ( i = 0; i < MAX_CLIENTS; i++ ) {
			ci = &cgs.clientinfo[i];
			if ( !ci->infoValid ) {
				continue;
			}
			if ( ci->team != TEAM_FREE ) {
				continue;
			}

			CG_DrawStringExt( 8, y, ci->name, color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
			s = va( "%i", ci->score );
			CG_DrawStringExt( 632 - GIANT_WIDTH * strlen( s ), y, s, color, qtrue, qtrue, GIANT_WIDTH, GIANT_HEIGHT, 0 );
			y += 64;
		}
	}
}

//================================================================================
// Threewave Scoreboard, Stats Table, Highscores, and MOTD
//================================================================================

/*
=================
CG_ColorForPing (fn#279)
=================
*/
static float *CG_ColorForPing( int ping ) {
	if ( ping < 75 && ping >= 0 ) {
		return colorGreen;
	}
	if ( ping < 150 ) {
		return colorYellow;
	}
	if ( ping < 250 ) {
		return colorOrange;
	}
	return colorRed;
}

/*
=================
CG_DrawClientScoreNew (fn#280)
=================
*/
static void CG_DrawClientScoreNew( team_t team, int row, int scoreIndex, qboolean coachInSpec ) {
	char			nameBuf[40];
	int				trimIdx;
	score_t			*score;
	int				x, y;
	clientInfo_t	*ci;
	qboolean		isLagging;
	float			*pingColor;
	vec3_t			headAngles;

	isLagging = qfalse;
	score = &cg.scores[scoreIndex];

	if ( score->client < 0 || score->client >= cgs.maxclients ) {
		Com_Printf( "Bad score->client: %i\n", score->client );
		return;
	}

	ci = &cgs.clientinfo[score->client];

	if ( team == TEAM_RED || ( team == TEAM_SPECTATOR && score->coachTeam == TEAM_RED && !coachInSpec ) ) {
		x = 5;
		y = 87 + row * 18;
	} else if ( team == TEAM_BLUE || ( team == TEAM_SPECTATOR && score->coachTeam == TEAM_BLUE && !coachInSpec ) ) {
		x = 325;
		y = 87 + row * 18;
	} else if ( team == TEAM_FREE ) {
		x = 165;
		y = 87 + row * 18;
	} else if ( team == TEAM_SPECTATOR ) {
		x = 5 + ( row % 3 ) * 210;
		y = 315 + ( row / 3 ) * 18;
	} else {
		return;
	}

	pingColor = CG_ColorForPing( score->ping );
	if ( score->ping >= 999 || score->ping < 0 ) {
		isLagging = qtrue;
	}

	// Highlight local client
	if ( score->client == cg.snap->ps.clientNum ) {
		vec4_t hcolor;

		if ( team == TEAM_RED ) {
			hcolor[0] = 0.7f; hcolor[1] = 0.0f; hcolor[2] = 0.0f;
		} else if ( team == TEAM_BLUE ) {
			hcolor[0] = 0.0f; hcolor[1] = 0.0f; hcolor[2] = 0.7f;
		} else if ( team == TEAM_FREE ) {
			hcolor[0] = 0.0f; hcolor[1] = 0.7f; hcolor[2] = 0.0f;
		} else {
			hcolor[0] = 0.3f; hcolor[1] = 0.3f; hcolor[2] = 0.3f;
		}
		hcolor[3] = 0.5f;

		if ( team != TEAM_SPECTATOR ) {
			CG_FillRect( (float)x, (float)y, 310.0f, 16.0f, hcolor );
		} else {
			CG_FillRect( (float)x, (float)y, 210.0f, 16.0f, hcolor );
		}
	}

	// Draw left status / head icon
	if ( team != TEAM_SPECTATOR ) {
		if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) && ci->joinedMidRound && !cg.intermissionStarted ) {
			vec4_t deadBg = { 0.05f, 0.05f, 0.05f, 0.5f };
			CG_FillRect( (float)x, (float)y, 310.0f, 16.0f, deadBg );
		}

		if ( isLagging && ( ( cg.time / 1000 ) % 2 == 0 ) ) {
			CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.connectionShader );
		} else if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) && ci->joinedMidRound && !cg.intermissionStarted ) {
			CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.scoreboardSkull );
		} else if ( ( cg.snap->ps.stats[STAT_CLIENTS_READY] & ( 1 << score->client ) ) || score->ready ) {
			CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.scoreboardReady );
		} else if ( ci->powerups & ( 1 << PW_REDFLAG ) ) {
			CG_DrawFlagModel( (float)x, (float)y, 16.0f, 16.0f, TEAM_RED, qfalse );
		} else if ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) {
			CG_DrawFlagModel( (float)x, (float)y, 16.0f, 16.0f, TEAM_BLUE, qfalse );
		} else if ( ci->powerups & ( 1 << PW_NEUTRALFLAG ) ) {
			CG_DrawFlagModel( (float)x, (float)y, 16.0f, 16.0f, TEAM_FREE, qfalse );
		} else if ( ci->botSkill > 0 && ci->botSkill <= 5 ) {
			if ( cg_drawIcons.integer ) {
				CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.botSkillShaders[ci->botSkill - 1] );
			}
		} else if ( ci->handicap < 100 && ( ( cg.time / 1000 ) % 2 == 1 ) ) {
			CG_DrawSizedString( x, y, va( "%i", ci->handicap ), 14, colorWhite );
		} else {
			VectorClear( headAngles );
			headAngles[YAW] = 180;
			CG_DrawHead( (float)x, (float)y, 16.0f, 16.0f, score->client, headAngles );
		}
	} else {
		if ( score->coachTeam == 0 ) {
			if ( score->ping == -1 ) {
				CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.connectionShader );
			} else {
				CG_DrawTinyString( x, y, va( "%3i", score->ping ), pingColor );
				CG_DrawTinyString( x, y + 7, va( "%3i", score->client ), colorWhite );
			}
		} else {
			if ( score->ping == -1 ) {
				CG_DrawPic( (float)x, (float)y, 16.0f, 16.0f, cgs.media.connectionShader );
			} else {
				VectorClear( headAngles );
				headAngles[YAW] = 180;
				CG_DrawCoachHead( (float)x, (float)y, 16.0f, 16.0f, scoreIndex, headAngles );
			}
		}
	}

	// Copy and trim player name
	memcpy( nameBuf, ci->name, sizeof( nameBuf ) );
	nameBuf[39] = '\0';
	trimIdx = 38;
	if ( team != TEAM_SPECTATOR || ( score->coachTeam != 0 && !coachInSpec ) ) {
		while ( CG_DrawStrlen( nameBuf ) > 16 && trimIdx >= 0 ) {
			nameBuf[trimIdx--] = '\0';
		}
	} else {
		while ( CG_DrawStrlen( nameBuf ) > 15 && trimIdx >= 0 ) {
			nameBuf[trimIdx--] = '\0';
		}
	}

	// Spectators (and overflowed coaches) only display their name after the icon/ping
	if ( ( team == TEAM_SPECTATOR && score->coachTeam == 0 ) || coachInSpec ) {
		CG_DrawSizedString( x + 25, y, nameBuf, 14, colorWhite );
		return;
	}

	// Tourney wins/losses on the left margin
	if ( cgs.gametype == GT_TOURNAMENT ) {
		char wl[16];
		Com_sprintf( wl, sizeof( wl ), "^3%2i^7/^1%i", ci->wins, ci->losses );
		CG_DrawSizedString( x - 40, y + 2, wl, 10, colorWhite );
	}

	if ( score->ping != -1 ) {
		vec4_t idBg = { 0.1f, 0.1f, 0.1f, 0.5f };

		if ( team != TEAM_SPECTATOR ) {
			CG_DrawSizedString( x + 25, y, va( "%3i", score->score ), 14, colorWhite );
		}

		// Client number overlay in bottom-right of head icon
		if ( score->client != cg.snap->ps.clientNum ) {
			int boxX, boxW;
			if ( score->client > 9 ) {
				boxW = 17;
				boxX = x + 9;
			} else {
				boxW = 10;
				boxX = x + 16;
			}
			CG_FillRect( (float)boxX, (float)( y + 9 ), (float)boxW, 9.0f, idBg );
		}
		CG_DrawTinyString( x + 9, y + 10, va( "%2i", score->client ), colorWhite );

		// Ping and efficiency
		CG_DrawTinyString( x + 64, y, va( "%3i", score->ping ), pingColor );
		if ( score->efficiency > 0.0f ) {
			CG_DrawTinyString( x + 64, y + 7, va( "%3.0f", score->efficiency ), colorMdGrey );
		} else {
			CG_DrawTinyString( x + 64, y + 7, "---", colorMdGrey );
		}

		// Damage given (x100) and time
		if ( team != TEAM_SPECTATOR ) {
			CG_DrawTinyString( x + 93, y, va( "%3i", score->damageGiven ), colorYellow );
			CG_DrawTinyString( x + 93, y + 7, va( "%3i", score->time ), colorYellow );
		}
	} else {
		CG_DrawTinyString( x + 30, y + 3, "Connecting", colorGreen );
	}

	CG_DrawSizedString( x + 125, y, nameBuf, 14, colorWhite );

	if ( ( cgs.gametype == GT_CTFS || cgs.gametype == GT_ARENA ) && ci->joinedMidRound && !cg.intermissionStarted ) {
		vec4_t deadDim = { 0.05f, 0.05f, 0.05f, 0.2f };
		CG_FillRect( (float)x, (float)y, 310.0f, 16.0f, deadDim );
	}
}

/*
=================
CG_TeamScoreboardNew (fn#281)
=================
*/
static void CG_TeamScoreboardNew( void ) {
	int		i;
	score_t	*score;
	score_t	*localScore;
	int		localIdx;
	int		redLimit, blueLimit;
	qboolean localDrawn;
	int		redCount, blueCount, specCount;

	localScore = NULL;
	localIdx = 0;
	redLimit = 12;
	blueLimit = 12;
	localDrawn = qfalse;
	redCount = 0;
	blueCount = 0;
	specCount = 0;

	for ( i = 0; i < cg.numScores && i < MAX_CLIENTS; i++ ) {
		score = &cg.scores[i];
		if ( score->client < 0 || score->client > MAX_CLIENTS ) {
			continue;
		}
		if ( score->client == cg.snap->ps.clientNum ) {
			localIdx = i;
			localScore = score;
			break;
		}
	}

	if ( !localScore ) {
		return;
	}

	if ( localScore->team == TEAM_RED ) {
		redLimit = 11;
	}
	if ( localScore->team == TEAM_BLUE ) {
		blueLimit = 11;
	}
	if ( localScore->team == TEAM_SPECTATOR ) {
		localDrawn = qtrue;
	}

	for ( i = 0; i < cg.numScores && i < MAX_CLIENTS; i++ ) {
		score = &cg.scores[i];
		if ( score->client < 0 || score->client > MAX_CLIENTS ) {
			continue;
		}

		if ( score == localScore ) {
			if ( score->team == TEAM_RED && redCount < redLimit ) {
				redLimit = 12;
				localDrawn = qtrue;
			}
			if ( score->team == TEAM_BLUE && blueCount < blueLimit ) {
				blueLimit = 12;
				localDrawn = qtrue;
			}
		}

		if ( score->team == TEAM_RED || ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_RED ) ) {
			if ( redCount < redLimit ) {
				if ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_RED ) {
					if ( redCount + 1 < 12 ) {
						CG_DrawClientScoreNew( score->team, redCount + 1, i, qfalse );
					} else {
						CG_DrawClientScoreNew( score->team, specCount, i, qtrue );
						specCount++;
					}
				} else {
					CG_DrawClientScoreNew( score->team, redCount, i, qfalse );
				}
			} else if ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_RED ) {
				CG_DrawClientScoreNew( score->team, specCount, i, qtrue );
				specCount++;
			}
			redCount++;
		} else if ( score->team == TEAM_BLUE || ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_BLUE ) ) {
			if ( blueCount < blueLimit ) {
				if ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_BLUE ) {
					if ( blueCount + 1 < 12 ) {
						CG_DrawClientScoreNew( score->team, blueCount + 1, i, qfalse );
					} else {
						CG_DrawClientScoreNew( score->team, specCount, i, qtrue );
						specCount++;
					}
				} else {
					CG_DrawClientScoreNew( score->team, blueCount, i, qfalse );
				}
			} else if ( score->team == TEAM_SPECTATOR && score->coachTeam == TEAM_BLUE ) {
				CG_DrawClientScoreNew( score->team, specCount, i, qtrue );
				specCount++;
			}
			blueCount++;
		} else if ( score->team == TEAM_SPECTATOR ) {
			CG_DrawClientScoreNew( score->team, specCount, i, qfalse );
			specCount++;
		}
	}

	if ( !localDrawn ) {
		CG_DrawClientScoreNew( localScore->team, 11, localIdx, qfalse );
	}
}

/*
=================
CG_FFAScoreboardNew (fn#282)
=================
*/
static void CG_FFAScoreboardNew( void ) {
	int		i;
	score_t	*score;
	score_t	*localScore;
	int		localIdx;
	int		freeLimit;
	qboolean localDrawn;
	int		freeCount, specCount;

	localScore = NULL;
	localIdx = 0;
	freeLimit = 12;
	localDrawn = qfalse;
	freeCount = 0;
	specCount = 0;

	for ( i = 0; i < cg.numScores && i < MAX_CLIENTS; i++ ) {
		score = &cg.scores[i];
		if ( score->client < 0 || score->client > MAX_CLIENTS ) {
			continue;
		}
		if ( score->client == cg.snap->ps.clientNum ) {
			localIdx = i;
			localScore = score;
			break;
		}
	}

	if ( !localScore || localScore->client < 0 || localScore->client > MAX_CLIENTS ) {
		return;
	}

	if ( localScore->team == TEAM_FREE || localScore->team == TEAM_RED || localScore->team == TEAM_BLUE ) {
		freeLimit = 11;
	}
	if ( localScore->team == TEAM_SPECTATOR ) {
		localDrawn = qtrue;
	}

	for ( i = 0; i < cg.numScores && i < MAX_CLIENTS; i++ ) {
		score = &cg.scores[i];
		if ( !score || score->client < 0 || score->client > MAX_CLIENTS ) {
			continue;
		}

		if ( score == localScore ) {
			if ( ( score->team == TEAM_FREE || score->team == TEAM_RED || score->team == TEAM_BLUE ) && freeCount < freeLimit ) {
				freeLimit = 12;
				localDrawn = qtrue;
			}
		}

		if ( score->team == TEAM_FREE || score->team == TEAM_RED || score->team == TEAM_BLUE ) {
			if ( freeCount < freeLimit ) {
				CG_DrawClientScoreNew( TEAM_FREE, freeCount, i, qfalse );
			}
			freeCount++;
		} else if ( score->team == TEAM_SPECTATOR ) {
			CG_DrawClientScoreNew( TEAM_SPECTATOR, specCount, i, qfalse );
			specCount++;
		}
	}

	if ( !localDrawn ) {
		CG_DrawClientScoreNew( TEAM_FREE, 11, localIdx, qfalse );
	}
}

/*
=================
CG_DrawScoreboard (fn#283)

Draw the Threewave scoreboard
=================
*/
qboolean CG_DrawScoreboard( void ) {
	int		gt;
	float	fade;
	float	*fadeColor;
	char	*s;
	int		x, y, w, h;

	gt = cgs.gametype;

	// don't draw anything if the menu or console is up
	if ( cg_paused.integer ) {
		cg.deferredPlayerLoading = 0;
		return qfalse;
	}

	if ( gt == GT_SINGLE_PLAYER && cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		cg.deferredPlayerLoading = 0;
		return qfalse;
	}

	// don't draw scoreboard during death while warming up
	if ( cg.warmup && !cg.showScores ) {
		return qfalse;
	}

	if ( cg.showScores || cg.predictedPlayerState.pm_type == PM_DEAD ||
		 cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		fade = 1.0f;
		fadeColor = colorWhite;
	} else {
		fadeColor = CG_FadeColor( cg.scoreFadeTime, FADE_TIME );

		if ( !fadeColor ) {
			cg.deferredPlayerLoading = 0;
			cg.killerName[0] = 0;
			return qfalse;
		}
		fade = *fadeColor;
	}

	// Non-team header: killer + current rank
	if ( gt < GT_TEAM || gt == GT_PORTAL ) {
		if ( cg.killerName[0] ) {
			s = va( "Fragged by %s", cg.killerName );
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
			x = ( SCREEN_WIDTH - w ) / 2;
			y = 40;
			CG_DrawBigString( x, y, s, fade );
		}

		if ( cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
			if ( cgs.gametype == GT_PORTAL ) {
				s = va( "You have %i frags", cg.snap->ps.persistant[PERS_SCORE] );
			} else {
				s = va( "%s place with %i",
					CG_PlaceString( cg.snap->ps.persistant[PERS_RANK] + 1 ),
					cg.snap->ps.persistant[PERS_SCORE] );
			}
			w = CG_DrawStrlen( s ) * BIGCHAR_WIDTH;
			x = ( SCREEN_WIDTH - w ) / 2;
			y = 30;
			CG_DrawBigString( x, y, s, fade );
		}
	}

	localClient = qfalse;

	if ( gt >= GT_TEAM && gt != GT_PORTAL ) {
		// Red team panel
		x = 5;
		y = 60;
		w = 310;
		h = 250;

		CG_DrawPic( (float)x, (float)y, (float)w, (float)h, cgs.media.scoreboardRedBg );
		CG_DrawPic( (float)( x + 5 ), (float)y, 120.0f, 22.0f, cgs.media.scoreboardRedTop );
		CG_FillRect( (float)( x + 3 ), (float)( y + 23 ), (float)( w - 7 ), 1.0f, colorWhite );
		trap_R_SetColor( colorWhite );
		CG_DrawFieldSize( 230, y + 2, 3, cg.teamScores[0], 18, 18 );
		trap_R_SetColor( NULL );

		// Blue team panel
		x = 325;
		CG_DrawPic( (float)x, (float)y, (float)w, (float)h, cgs.media.scoreboardBlueBg );
		CG_DrawPic( (float)( x + 5 ), (float)y, 120.0f, 22.0f, cgs.media.scoreboardBlueTop );
		CG_FillRect( (float)( x + 3 ), (float)( y + 23 ), (float)( w - 7 ), 1.0f, colorWhite );
		trap_R_SetColor( colorWhite );
		CG_DrawFieldSize( 550, y + 2, 3, cg.teamScores[1], 18, 18 );
		trap_R_SetColor( NULL );

		CG_TeamScoreboardNew();

		// Corner frames for Red and Blue panels
		CG_DrawCornerFrames( 5, y, w, h );
		CG_DrawCornerFrames( 325, y, w, h );

		if ( cgs.matchMode != 1 && cgs.matchMode != 2 ) {
			CG_DrawStatsTable();
		}

		if ( cgs.matchMode != 0 ) {
			CG_DrawPic( 6.0f, 400.0f, 24.0f, 24.0f,
				cgs.lockedTeams ? cgs.media.lockedShader : cgs.media.unlockedShader );
			CG_DrawPic( 6.0f, 430.0f, 24.0f, 24.0f,
				cgs.coaching ? cgs.media.coachingShader : cgs.media.noCoachingShader );
		}
	} else {
		// FFA / Tourney / Portal panel
		x = 165;
		y = 60;
		w = 310;
		h = 250;

		CG_DrawPic( (float)x, (float)y, (float)w, (float)h, cgs.media.scoreboardWhiteBg );
		CG_DrawPic( (float)( x + 5 ), (float)y, 120.0f, 22.0f, cgs.media.scoreboardWhiteTop );
		CG_FillRect( (float)( x + 3 ), (float)( y + 23 ), (float)( w - 7 ), 1.0f, colorWhite );

		CG_FFAScoreboardNew();

		CG_DrawCornerFrames( x, y, w, h );
		CG_DrawStatsTable();
	}

	if ( ++cg.deferredPlayerLoading > 10 ) {
		CG_LoadDeferredPlayers();
	}

	return qtrue;
}

/*
=================
CG_DrawHighscores (fn#284)
=================
*/
qboolean CG_DrawHighscores( void ) {
	int		i, j;
	int		x, nameX, dateX, y, topY, stepY, w, h;
	vec4_t	bgColor;
	const char *prefix;

	x = nameX = dateX = y = topY = stepY = w = h = 0;

	for ( i = 0; i < 3; i++ ) {
		if ( i == 2 && ( cgs.gametype <= GT_TEAM || cgs.gametype == GT_PORTAL || cgs.gametype == GT_ARENA ) ) {
			continue;
		}

		if ( i == 0 ) {
			bgColor[0] = 0.4f; bgColor[1] = 0.0f; bgColor[2] = 0.0f; bgColor[3] = 0.25f;
			y = 105;
			topY = 100;
			stepY = 15;
			x = 10;
			nameX = x + 75;
			dateX = x + 230;
			w = 300;
			h = 12 * stepY;
		} else if ( i == 1 ) {
			bgColor[0] = 0.1f; bgColor[1] = 0.4f; bgColor[2] = 0.05f; bgColor[3] = 0.25f;
			y = 105;
			topY = 100;
			stepY = 15;
			x = 330;
			nameX = x + 75;
			dateX = x + 230;
			w = 300;
			h = 12 * stepY;
		} else {
			bgColor[0] = 0.0f; bgColor[1] = 0.1f; bgColor[2] = 0.4f; bgColor[3] = 0.25f;
			y = 325;
			topY = 320;
			stepY = 15;
			x = 170;
			nameX = x + 75;
			dateX = x + 230;
			w = 300;
			h = 7 * stepY;
		}

		CG_FillRect( (float)x, (float)topY, (float)w, (float)h, bgColor );

		if ( i == 0 ) {
			CG_DrawSizedString( x + 10, y + 3, " Score", 9, colorRed );
			CG_DrawSizedString( nameX, y + 3, "Name", 9, colorRed );
			CG_DrawSizedString( dateX, y + 3, "Date", 9, colorRed );
		} else if ( i == 1 ) {
			CG_DrawSizedString( x + 10, y + 3, "Skill", 9, colorGreen );
			CG_DrawSizedString( nameX, y + 3, "Name", 9, colorGreen );
			CG_DrawSizedString( dateX, y + 3, "Date", 9, colorGreen );
		} else {
			CG_DrawSizedString( x + 10, y + 3, "Fast.Cap", 9, colorBlue );
			CG_DrawSizedString( nameX, y + 3, "Name", 9, colorBlue );
			CG_DrawSizedString( dateX, y + 3, "Date", 9, colorBlue );
		}

		y += 19;

		for ( j = 0; j < MAX_HIGHSCORES; j++ ) {
			highscoreEntry_t *e = &cgs.highscores[i][j];

			if ( j > 4 && i == 2 ) {
				continue;
			}

			prefix = e->isNew ? "^3" : "^7";

			if ( e->fscore != 0.0f ) {
				if ( i == 0 ) {
					CG_DrawString( x + 7, y, va( "%s%6i", prefix, (int)e->fscore ), 6, 10, colorWhite );
				} else if ( i == 1 ) {
					CG_DrawString( x + 7, y, va( "%s%3.2f", prefix, e->fscore / 100.0f ), 6, 10, colorWhite );
				} else if ( i == 2 ) {
					CG_DrawString( x + 7, y, va( "%s%4.2fs", prefix, e->fscore / 100.0f ), 6, 10, colorWhite );
				}
			}

			CG_DrawString( nameX, y, va( "%s%s", prefix, e->name ), 6, 10, colorWhite );

			if ( strcmp( e->date, "YYYY/MM/DD" ) != 0 ) {
				CG_DrawString( dateX, y, va( "%s%s", prefix, e->date ), 6, 10, colorWhite );
			}

			y += stepY;
		}

		CG_DrawCornerFrames( x, topY, w, h );
	}

	return qtrue;
}

/*
=================
CG_DrawMotd (fn#285)
=================
*/
void CG_DrawMotd( void ) {
	const char	*motd;
	const char	*p;
	int			i;
	int			visLen, rawLen, maxVisLen, maxRawLen, numLines;
	int			maxLines, pad;
	int			boxX, boxY, boxW, boxH;
	int			curY, lineIdx;
	vec4_t		bgColor;
	char		lineBuf[1024];

	maxVisLen = 0;
	numLines = 0;
	maxRawLen = 50;
	maxLines = 15;
	pad = 15;

	motd = CG_ConfigString( CS_MOTD_EXT );
	if ( !motd[0] ) {
		cg.motdStartTime = 0;
		return;
	}

	visLen = 0;
	rawLen = 0;
	for ( i = 0; i < (int)strlen( motd ); i++ ) {
		if ( motd[i] == '\n' || visLen > 75 ) {
			numLines++;
			if ( visLen > maxVisLen ) {
				maxVisLen = visLen;
				maxRawLen = rawLen;
			}
			visLen = 0;
			rawLen = 0;
		} else {
			if ( motd[i] == '^' ) {
				visLen--;
			} else {
				visLen++;
			}
			rawLen++;
		}
	}
	numLines++;
	if ( numLines == 1 ) {
		maxVisLen = visLen;
		maxRawLen = rawLen;
	}
	if ( maxVisLen > 75 ) {
		maxVisLen = 75;
	}
	if ( numLines > 15 ) {
		numLines = 15;
	}

	boxH = numLines * 12 + pad * 2;
	boxW = maxVisLen * 7 + pad * 2;
	boxX = 320 - boxW / 2;
	boxY = 240 - boxH / 2;

	bgColor[0] = 0.15f;
	bgColor[1] = 1.0f / 1.5f;
	bgColor[2] = 0.15f;
	bgColor[3] = 0.5f;

	CG_FillRect( (float)boxX, (float)boxY, (float)boxW, (float)boxH, bgColor );

	curY = boxY;
	lineIdx = 0;
	p = motd;
	while ( lineIdx < maxLines ) {
		int c;
		for ( c = 0; c < maxRawLen; c++ ) {
			if ( p[c] == '\0' || p[c] == '\n' ) {
				break;
			}
			if ( p[c] == '\r' ) {
				lineBuf[c] = ' ';
			} else {
				lineBuf[c] = p[c];
			}
		}
		lineBuf[c] = '\0';

		CG_DrawString( boxX + pad, curY + pad, lineBuf, 7, 10, colorWhite );
		curY += 12;

		if ( !*p ) {
			break;
		}
		while ( *p && *p != '\n' ) {
			p++;
		}
		if ( !*p ) {
			break;
		}
		p++;
		lineIdx++;
	}

	CG_DrawCornerFrames( boxX, boxY, boxW, boxH );

	if ( cg.time > cg.motdStartTime ) {
		const char *hint = "View the scoreboard to remove this message";
		int hintX = 320 - ( (int)strlen( hint ) * 7 ) / 2;
		CG_DrawString( hintX, 400, hint, 7, 10, colorWhite );
	}

	if ( ( cg.snap->ps.eFlags & EF_FIRING ) && cg.time > cg.motdStartTime ) {
		cg.motdStartTime = 0;
	}
}

/*
=================
CG_DrawStatsTable (fn#286)
=================
*/
void CG_DrawStatsTable( void ) {
	scoreStats_t	*st;
	clientInfo_t	*ci;
	int				boxX, boxY, boxW, boxH;
	int				x, y;
	int				textW;
	int				i, col;
	vec4_t			bgColor;
	float			ratio, pct;
	char			*str;

	col = 0;
	st = &cg.scoreStats;
	if ( st->clientNum < 0 || st->clientNum >= MAX_CLIENTS ) {
		return;
	}
	ci = &cgs.clientinfo[st->clientNum];

	boxX = 130;
	boxY = 370;
	boxW = ( 320 - boxX ) * 2;
	boxH = 470 - boxY;

	bgColor[0] = colorLtGrey[0];
	bgColor[1] = colorLtGrey[1];
	bgColor[2] = colorLtGrey[2];
	bgColor[3] = 0.25f;

	CG_FillRect( (float)boxX, (float)boxY, (float)boxW, (float)boxH, bgColor );

	x = boxX + 10;
	y = boxY + 5;
	CG_DrawString( x, y, ci->name, 9, 11, colorWhite );

	if ( cg.snap->ps.pm_flags & PMF_FOLLOW ) {
		CG_DrawString( 192, 360, "Press ^3JUMP^7 to view followed player", 7, 9, colorWhite );
	}

	// Column 1: Frags/Deaths ratio, Impressive, Excellent, Gauntlet
	y += 15;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalFrags );
	ratio = ( st->deaths == 0 ) ? ( 2.0f * (float)st->kills ) : ( (float)st->kills / (float)st->deaths );
	str = va( "%.1f", ratio );
	textW = strlen( str ) * 8;
	CG_DrawString( x + 44 - textW / 2, y, str, 8, 10, colorWhite );
	str = va( "(%i/%i)", st->kills, st->deaths );
	textW = strlen( str ) * 7;
	CG_DrawString( x + 44 - textW / 2, y + 11, str, 7, 8, colorMdGrey );

	y += 18;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalImpressive );
	str = va( "%i", st->impressive );
	textW = strlen( str ) * 10;
	CG_DrawString( x + 44 - textW / 2, y + 4, str, 10, 12, colorWhite );

	y += 18;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalExcellent );
	str = va( "%i", st->excellent );
	textW = strlen( str ) * 10;
	CG_DrawString( x + 44 - textW / 2, y + 4, str, 10, 12, colorWhite );

	y += 18;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalGauntlet );
	str = va( "%i", st->gauntlet );
	textW = strlen( str ) * 10;
	CG_DrawString( x + 44 - textW / 2, y + 4, str, 10, 12, colorWhite );

	// Column 2: Captures/Pickups %, Defends, Assists
	x += 80;
	y = boxY + 5 + 15;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalCapture );
	pct = ( st->flagPickups == 0 ) ? 0.0f : ( 100.0f * (float)st->captures / (float)st->flagPickups );
	str = va( "%.1f%%", pct );
	textW = strlen( str ) * 8 - 8;
	CG_DrawString( x + 44 - textW / 2, y, str, 8, 10, colorWhite );
	str = va( "(%i/%i)", st->captures, st->flagPickups );
	textW = strlen( str ) * 7;
	CG_DrawString( x + 44 - textW / 2, y + 11, str, 7, 8, colorMdGrey );

	y += 18;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalDefend );
	str = va( "%i", st->defends );
	textW = strlen( str ) * 10;
	CG_DrawString( x + 44 - textW / 2, y + 4, str, 10, 12, colorWhite );

	y += 18;
	CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, cgs.media.medalAssist );
	str = va( "%i", st->assists );
	textW = strlen( str ) * 10;
	CG_DrawString( x + 44 - textW / 2, y + 4, str, 10, 12, colorWhite );

	// Columns 3 & 4: Per-weapon accuracy (2 columns of 4-5 rows)
	x += 100;
	y = boxY + 5;
	for ( i = 0; i < 12; i++ ) {
		if ( st->shots[i] > 0 ) {
			int hits = st->hits[i];
			int shots = st->shots[i];
			qhandle_t icon = cg_weapons[i].weaponIcon;

			CG_DrawPic( (float)x, (float)( y + 1 ), 16.0f, 16.0f, icon );
			pct = 100.0f * (float)hits / (float)shots;
			str = va( "%.1f%%", pct );
			textW = strlen( str ) * 8 - 8;
			CG_DrawString( x + 44 - textW / 2, y, str, 8, 9, colorWhite );
			str = va( "(%i/%i)", hits, shots );
			textW = strlen( str ) * 7;
			CG_DrawString( x + 44 - textW / 2, y + 10, str, 7, 8, colorMdGrey );

			if ( col == 1 ) {
				col = 0;
				y += 18;
				x -= 80;
			} else {
				col++;
				x += 80;
			}
		}
	}

	CG_DrawCornerFrames( boxX, boxY, boxW, boxH );
}
