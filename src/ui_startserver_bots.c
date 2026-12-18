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
// ui_startserver_bots.c -- UI Enhanced v1.0 Start Server Bots configuration page
//
#include "ui_startserver_q3.h"

#ifndef MTYPE_NULL
#define MTYPE_NULL				0
#endif

#define BOTS_SWAPARROWS0		"menu/uie_art/swaparrows_0"
#define BOTS_SWAPARROWS1		"menu/uie_art/swaparrows_1"
#define BOTS_DEL0				"menu/uie_art/del_0"
#define BOTS_DEL1				"menu/uie_art/del_1"
#define BOTS_SELECT				"menu/art/opponents_select"
#define BOTS_SWITCH_OFF			"menu/art/switch_off"
#define BOTS_SWITCH_ON			"menu/art/switch_on"
#define BOTS_ACTION0			"menu/uie_art/action0"
#define BOTS_ACTION1			"menu/uie_art/action1"

#define ID_BOTS_TYPE			100
#define ID_BOTS_NUMBER			101
#define ID_BOTS_CHANGE			102
#define ID_BOTS_OPEN			103
#define ID_BOTS_SKILLTYPE		104
#define ID_BOTS_SKILLBIAS		106
#define ID_BOTS_JOINAS			107
#define ID_BOTS_DEL				109
#define ID_BOTS_TEAMRIGHT		110
#define ID_BOTS_TEAMLEFT		111
#define ID_BOTS_GAMETYPE		112
#define ID_BOTS_SWAPTEAM		113
#define ID_BOTS_ACTION			114

typedef struct {
	menucommon_s	generic;
	botskill_t		*value;
} menuskill_s;

typedef struct {
	menuframework_s		menu;
	commoncontrols_t	common;

	menulist_s			gameType;
	menubitmap_s		gameTypeIcon;

	menulist_s			botTypeSelect;
	menufield_s			numberBots;
	menulist_s			changeBots;
	menufield_s			numberOpen;
	menulist_s			skillType;
	menuskill_s			globalSkill;
	menulist_s			skillBias;
	menuradiobutton_s	joinAs;

	menutext_s			teamRight;
	menutext_s			teamLeft;
	menubitmap_s		swapArrows;
	menubitmap_s		delBot;

	menulist_s			slotType[PLAYER_SLOTS];
	menutext_s			slotName[PLAYER_SLOTS];
	menuskill_s			slotSkill[PLAYER_SLOTS];
	menubitmap_s		slotSelect[PLAYER_SLOTS];

	menubitmap_s		_unused[2];
	menulist_s			actionSelect;
	menubitmap_s		doAction;

	int					selectedNode;
	int					iconFadeTime;
	int					statusbar_height;
	int					fadetime;
	char				statusbar_message[64];
	int					skill_mouseover;
	char				boticon[MAX_QPATH];
	char				playername[32];
} botpage_t;

static botpage_t s_botpage;

static const char *bot_skill_items[] = {
	"I Can Win!",
	"Bring it On",
	"Hurt Me Plenty",
	"Hardcore",
	"Nightmare!",
	NULL
};

static const char *botselection_items[] = {
	"Hand selected",
	"Random",
	"Random, list excluded",
	"Random, script size",
	"From arena script",
	NULL
};

static const char *botskill_items[] = {
	"Identical",
	"Ranged",
	"Custom, single",
	"Custom, range",
	NULL
};

static const char *slottype_items[] = {
	"----",
	"Human",
	"Bot",
	"Open",
	NULL
};

static const char *botskillbias_items[] = {
	"None",
	"Very low",
	"Low",
	"High",
	"Very high",
	NULL
};

static const char *botchange_items[] = {
	"Never",
	"Every map",
	"Every 2nd map",
	"Every 3rd map",
	"Every 4th map",
	NULL
};

static const char *botaction_items[] = {
	"Clear all bot and open slots",
	"Copy individual skill to selected bot",
	"Copy ranged skill to selected bot",
	"Copy individual skill to all bots",
	"Copy ranged skill to all bots",
	"Neaten list of bots",
	NULL
};

static vec4_t bot_fadecolor_white = { 1.0f, 1.0f, 1.0f, 0.0f };
static vec4_t bot_fadecolor_red = { 1.0f, 0.0f, 0.0f, 0.0f };

/*
=================
StartServer_BotPage_UpdateSlotButtons
=================
*/
static void StartServer_BotPage_UpdateSlotButtons( void ) {
	if ( s_scriptdata.gametype >= GT_TEAM ) {
		s_botpage.swapArrows.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_botpage.swapArrows.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	}

	if ( s_botpage.selectedNode != -1 ) {
		s_botpage.swapArrows.generic.flags &= ~QMF_GRAYED;
		s_botpage.delBot.generic.flags &= ~QMF_GRAYED;
	} else {
		s_botpage.swapArrows.generic.flags |= QMF_GRAYED;
		s_botpage.delBot.generic.flags |= QMF_GRAYED;
	}
}

/*
=================
StartServer_BotPage_SelectSlot
=================
*/
static void StartServer_BotPage_SelectSlot( int idx ) {
	if ( idx >= PLAYER_SLOTS ) {
		return;
	}

	if ( s_botpage.selectedNode >= 0 ) {
		s_botpage.slotSelect[s_botpage.selectedNode].generic.flags &= ~QMF_HIGHLIGHT;
		if ( s_botpage.selectedNode == idx ) {
			idx = -1;
		}
	}

	if ( idx != -1 ) {
		s_botpage.slotSelect[idx].generic.flags |= QMF_HIGHLIGHT;
	}

	s_botpage.selectedNode = idx;
}

/*
=================
StartServer_BotPage_UpdateSkillType
=================
*/
static void StartServer_BotPage_UpdateSkillType( void ) {
	StartServer_SetBotSkillRangeType( s_botpage.skillType.curvalue );
	s_botpage.skillType.curvalue = s_scriptdata.bot.skillType;
}

/*
=================
StartServer_BotPage_UpdateInterface
=================
*/
static void StartServer_BotPage_UpdateInterface( void ) {
	qboolean hideTeams, hideSlotType, grayCounts, grayChange, grayGrid;
	int i, sk, st, last;

	StartServer_SetIconFromGameType( &s_botpage.gameTypeIcon, s_scriptdata.gametype, qfalse );

	hideTeams = ( s_scriptdata.gametype < GT_TEAM ) ? qtrue : qfalse;
	hideSlotType = qfalse;
	grayCounts = qtrue;
	grayChange = qfalse;
	grayGrid = qfalse;

	switch ( s_botpage.botTypeSelect.curvalue ) {
	case BOTTYPE_SELECT:
		grayGrid = qfalse;
		break;
	case BOTTYPE_RANDOM:
		grayCounts = qfalse;
		grayGrid = qtrue;
		break;
	case BOTTYPE_RANDOMEXCLUDE:
	case BOTTYPE_RANDOMARENASCRIPT:
		hideSlotType = qtrue;
		hideTeams = qtrue;
		grayCounts = qfalse;
		grayGrid = qfalse;
		break;
	case BOTTYPE_ARENASCRIPT:
		grayCounts = qfalse;
		grayGrid = qtrue;
		grayChange = qtrue;
		break;
	default:
		grayGrid = qfalse;
		break;
	}

	if ( grayCounts ) {
		s_botpage.numberBots.generic.flags |= QMF_GRAYED;
		s_botpage.changeBots.generic.flags |= QMF_GRAYED;
		s_botpage.numberOpen.generic.flags |= QMF_GRAYED;
	} else {
		s_botpage.numberBots.generic.flags &= ~QMF_GRAYED;
		s_botpage.changeBots.generic.flags &= ~QMF_GRAYED;
		s_botpage.numberOpen.generic.flags &= ~QMF_GRAYED;
	}

	if ( grayGrid ) {
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_botpage.slotType[i].generic.flags |= QMF_GRAYED;
			s_botpage.slotName[i].generic.flags |= QMF_GRAYED;
			s_botpage.slotSkill[i].generic.flags |= QMF_GRAYED;
			s_botpage.slotSelect[i].generic.flags |= QMF_GRAYED;
		}
		s_botpage.teamRight.generic.flags |= QMF_GRAYED;
		s_botpage.teamLeft.generic.flags |= QMF_GRAYED;
		s_botpage.actionSelect.generic.flags |= QMF_GRAYED;
		s_botpage.doAction.generic.flags |= QMF_GRAYED;
		StartServer_BotPage_SelectSlot( -1 );
	} else {
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_botpage.slotType[i].generic.flags &= ~QMF_GRAYED;
			s_botpage.slotName[i].generic.flags &= ~QMF_GRAYED;
			s_botpage.slotSkill[i].generic.flags &= ~QMF_GRAYED;
			s_botpage.slotSelect[i].generic.flags &= ~QMF_GRAYED;
		}
		s_botpage.teamRight.generic.flags &= ~QMF_GRAYED;
		s_botpage.teamLeft.generic.flags &= ~QMF_GRAYED;
		s_botpage.actionSelect.generic.flags &= ~QMF_GRAYED;
		s_botpage.doAction.generic.flags &= ~QMF_GRAYED;
	}

	if ( grayChange ) {
		s_botpage.changeBots.generic.flags |= QMF_GRAYED;
	} else {
		s_botpage.changeBots.generic.flags &= ~QMF_GRAYED;
	}

	StartServer_BotPage_UpdateSlotButtons();

	sk = s_botpage.skillType.curvalue;
	if ( sk == BOTSKILL_SAME || sk == BOTSKILL_CUSTOMSINGLE ) {
		s_botpage.skillBias.generic.flags |= QMF_GRAYED;
	} else {
		s_botpage.skillBias.generic.flags &= ~QMF_GRAYED;
	}

	if ( sk < BOTSKILL_CUSTOMSINGLE ) {
		s_botpage.globalSkill.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_botpage.globalSkill.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	}

	if ( hideTeams ) {
		s_botpage.teamRight.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		s_botpage.teamLeft.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_botpage.teamRight.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		s_botpage.teamLeft.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		st = s_scriptdata.bot.slotType[i];
		if ( sk >= BOTSKILL_CUSTOMSINGLE && st == SLOTTYPE_BOT && s_scriptdata.bot.name[i][0] ) {
			s_botpage.slotSkill[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		} else {
			s_botpage.slotSkill[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		}

		if ( st == SLOTTYPE_BOT || StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
			s_botpage.slotName[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
			StartServer_SetBotDrawName( i, qtrue );
		} else {
			s_botpage.slotName[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			StartServer_SetBotDrawName( i, qfalse );
		}

		if ( hideSlotType ) {
			s_botpage.slotType[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		} else {
			s_botpage.slotType[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		}

		s_botpage.slotSelect[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}

	StartServer_CheckFightReady( &s_botpage.common );

	if ( !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		last = hideTeams ? ( PLAYER_SLOTS - 1 ) : ( PLAYER_SLOTS_PERCOL - 1 );
		if ( s_botpage.joinAs.curvalue ) {
			s_botpage.slotType[last].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			s_botpage.slotName[last].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			s_botpage.slotSkill[last].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			s_botpage.slotSelect[last].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		} else {
			s_botpage.slotType[0].generic.flags &= ~QMF_HIDDEN;
			s_botpage.slotType[0].generic.flags |= QMF_INACTIVE;
			s_botpage.slotName[0].generic.flags &= ~QMF_HIDDEN;
			s_botpage.slotName[0].generic.flags |= QMF_INACTIVE;
			s_botpage.slotSkill[0].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			s_botpage.slotSelect[0].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		}
	}
}

/*
=================
StartServer_BotPage_SyncSlotTypes
=================
*/
static void StartServer_BotPage_SyncSlotTypes( void ) {
	int i;

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		s_botpage.slotType[i].curvalue = s_scriptdata.bot.slotType[i];
	}
}

/*
=================
StartServer_BotPage_SwapTeam
=================
*/
static void StartServer_BotPage_SwapTeam( void ) {
	StartServer_MoveBotToOtherTeam( s_botpage.selectedNode );
	StartServer_BotPage_SyncSlotTypes();
}

/*
=================
StartServer_BotPage_DeleteSlot
=================
*/
static void StartServer_BotPage_DeleteSlot( int slot ) {
	if ( StartServer_DeleteBotSlot( slot ) ) {
		StartServer_BotPage_SyncSlotTypes();
		if ( s_botpage.selectedNode > slot ) {
			StartServer_BotPage_SelectSlot( s_botpage.selectedNode - 1 );
		}
	}
}

/*
=================
StartServer_BotPage_InsertSlot
=================
*/
static void StartServer_BotPage_InsertSlot( int slot ) {
	if ( StartServer_InsertBotSlot( slot ) ) {
		StartServer_BotPage_SyncSlotTypes();
		if ( slot <= s_botpage.selectedNode ) {
			StartServer_BotPage_SelectSlot( s_botpage.selectedNode + 1 );
		}
	}
}

/*
=================
StartServer_BotPage_UpdateJoinAs
=================
*/
static void StartServer_BotPage_UpdateJoinAs( void ) {
	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		return;
	}

	if ( s_scriptdata.bot.joinAs ) {
		if ( s_scriptdata.bot.slotType[0] == SLOTTYPE_HUMAN ) {
			StartServer_BotPage_DeleteSlot( 0 );
			StartServer_BotPage_UpdateInterface();
		}
	} else {
		if ( s_scriptdata.bot.slotType[0] != SLOTTYPE_HUMAN ) {
			StartServer_BotPage_InsertSlot( 0 );
			s_scriptdata.bot.slotType[0] = SLOTTYPE_HUMAN;
			s_botpage.slotType[0].curvalue = SLOTTYPE_HUMAN;
			StartServer_BotPage_UpdateInterface();
		}
	}
}

/*
=================
StartServer_BotPage_ValidateCounts
=================
*/
static void StartServer_BotPage_ValidateCounts( void ) {
	StartServer_ValidateBotSlotCount( atoi( s_botpage.numberBots.field.buffer ), atoi( s_botpage.numberOpen.field.buffer ) );
	Q_strncpyz( s_botpage.numberBots.field.buffer, va( "%i", s_scriptdata.bot.numberBots ), 3 );
	Q_strncpyz( s_botpage.numberOpen.field.buffer, va( "%i", s_scriptdata.bot.numberOpen ), 3 );
}

/*
=================
StartServer_BotPage_DoAction
=================
*/
static void StartServer_BotPage_DoAction( void ) {
	StartServer_BotDoAction( s_botpage.actionSelect.curvalue, s_botpage.selectedNode );
	StartServer_BotPage_SyncSlotTypes();
	StartServer_BotPage_UpdateInterface();
}

/*
=================
StartServer_BotPage_Cache
=================
*/
void StartServer_BotPage_Cache( void ) {
	trap_R_RegisterShaderNoMip( BOTS_SWAPARROWS0 );
	trap_R_RegisterShaderNoMip( BOTS_SWAPARROWS1 );
	trap_R_RegisterShaderNoMip( BOTS_DEL0 );
	trap_R_RegisterShaderNoMip( BOTS_DEL1 );
	trap_R_RegisterShaderNoMip( BOTS_SELECT );
	trap_R_RegisterShaderNoMip( BOTS_SWITCH_OFF );
	trap_R_RegisterShaderNoMip( BOTS_SWITCH_ON );
	trap_R_RegisterShaderNoMip( BOTS_ACTION0 );
	trap_R_RegisterShaderNoMip( BOTS_ACTION1 );
}

/*
=================
StartServer_BotPage_SetTeamTitle
=================
*/
static void StartServer_BotPage_SetTeamTitle( int swapped ) {
	menutext_s *red;
	menutext_s *blue;
	float scale;
	int w, x;

	if ( swapped == -1 ) {
		swapped = s_scriptdata.bot.teamSwapped ? 0 : 1;
	}

	if ( swapped == 0 ) {
		red = &s_botpage.teamRight;
		blue = &s_botpage.teamLeft;
		s_scriptdata.bot.teamSwapped = qfalse;
	} else {
		blue = &s_botpage.teamRight;
		red = &s_botpage.teamLeft;
		s_scriptdata.bot.teamSwapped = qtrue;
	}

	red->string = "Team Red";
	red->color = color_red;
	blue->string = "Team Blue";
	blue->color = color_blue;

	scale = UI_ProportionalSizeScale( red->style );
	w = (int)( UI_ProportionalStringWidth( red->string ) * scale );
	x = red->generic.x - w / 2;
	red->generic.left = x - (int)( 3.0f * scale );
	red->generic.right = x + w + (int)( 3.0f * scale );

	scale = UI_ProportionalSizeScale( blue->style );
	w = (int)( UI_ProportionalStringWidth( blue->string ) * scale );
	x = blue->generic.x - w / 2;
	blue->generic.left = x - (int)( 3.0f * scale );
	blue->generic.right = x + w + (int)( 3.0f * scale );
}

/*
=================
StartServer_BotPage_InitControlsFromScript
=================
*/
static void StartServer_BotPage_InitControlsFromScript( void ) {
	s_botpage.botTypeSelect.curvalue = s_scriptdata.bot.typeSelect;
	Q_strncpyz( s_botpage.numberBots.field.buffer, va( "%i", s_scriptdata.bot.numberBots ), 3 );
	s_botpage.changeBots.curvalue = s_scriptdata.bot.changeBots;
	Q_strncpyz( s_botpage.numberOpen.field.buffer, va( "%i", s_scriptdata.bot.numberOpen ), 3 );
	s_botpage.skillType.curvalue = s_scriptdata.bot.skillType;
	s_botpage.skillBias.curvalue = s_scriptdata.bot.skillBias;
	s_botpage.joinAs.curvalue = s_scriptdata.bot.joinAs;

	StartServer_BotPage_SelectSlot( -1 );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		StartServer_BotPage_SetTeamTitle( s_scriptdata.bot.teamSwapped );
	}

	StartServer_BotPage_SyncSlotTypes();
}

/*
=================
StartServer_BotPage_InitSkill
=================
*/
static void StartServer_BotPage_InitSkill( menuskill_s *s ) {
	s->generic.left = s->generic.x;
	s->generic.top = s->generic.y;
	s->generic.right = s->generic.x + 56;
	s->generic.bottom = s->generic.y + 16;
}

/*
=================
StartServer_BotPage_LoadBotList
=================
*/
static void StartServer_BotPage_LoadBotList( int typeSelect ) {
	StartServer_LoadBotNameList( typeSelect );
	s_botpage.botTypeSelect.curvalue = s_scriptdata.bot.typeSelect;
	StartServer_BotPage_SyncSlotTypes();
}

/*
=================
StartServer_BotPage_Load
=================
*/
static void StartServer_BotPage_Load( void ) {
	s_botpage.gameType.curvalue = gametype_remap2[s_scriptdata.gametype];
	Q_strncpyz( s_botpage.playername, UI_Cvar_VariableString( "name" ), sizeof( s_botpage.playername ) );
	StartServer_BotPage_InitControlsFromScript();
	StartServer_BotPage_UpdateSkillType();
}

/*
=================
StartServer_BotPage_Save
=================
*/
static void StartServer_BotPage_Save( void ) {
	StartServer_SaveScriptData();
}

/*
=================
StartServer_BotPage_DrawStatusBarText
=================
*/
static void StartServer_BotPage_DrawStatusBarText( void ) {
	vec4_t col;

	if ( uis.realtime > s_botpage.fadetime || !s_botpage.statusbar_message[0] ) {
		return;
	}

	col[0] = 1.0f;
	col[1] = 1.0f;
	col[2] = 1.0f;
	col[3] = (float)( s_botpage.fadetime - uis.realtime ) / 1500.0f;

	UI_DrawString( 320, s_botpage.statusbar_height, s_botpage.statusbar_message, UI_CENTER | UI_SMALLFONT, col );
}

/*
=================
StartServer_BotPage_SetStatusBar
=================
*/
static void StartServer_BotPage_SetStatusBar( const char *s ) {
	s_botpage.fadetime = uis.realtime + 1500;
	if ( s ) {
		Q_strncpyz( s_botpage.statusbar_message, s, sizeof( s_botpage.statusbar_message ) );
	}
}

/*
=================
StartServer_BotPage_StatusBar
=================
*/
static void StartServer_BotPage_StatusBar( void *ptr ) {
	menucommon_s *m;

	m = (menucommon_s *)ptr;
	if ( m->id == ID_BOTS_TYPE ) {
		switch ( s_scriptdata.bot.typeSelect ) {
		case BOTTYPE_SELECT:
			StartServer_BotPage_SetStatusBar( "Same bots for all maps" );
			break;
		case BOTTYPE_RANDOM:
			StartServer_BotPage_SetStatusBar( "Randomly picked bots for all maps" );
			break;
		case BOTTYPE_RANDOMEXCLUDE:
			StartServer_BotPage_SetStatusBar( "Randomly picked bots, but exclude least favourite" );
			break;
		case BOTTYPE_RANDOMARENASCRIPT:
			StartServer_BotPage_SetStatusBar( "Replace map recommended bots with random ones" );
			break;
		case BOTTYPE_ARENASCRIPT:
			StartServer_BotPage_SetStatusBar( "Use map recommended bots" );
			break;
		}
	} else if ( m->id == ID_BOTS_NUMBER ) {
		if ( StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) {
			StartServer_BotPage_SetStatusBar( "Number of bots if arena script has none" );
		}
	}
}

/*
=================
StartServer_BotPage_SkillRightOffset
=================
*/
static int StartServer_BotPage_SkillRightOffset( qboolean range ) {
	return range ? 32 : 16;
}

/*
=================
StartServer_BotPage_SkillHitTest
=================
*/
static int StartServer_BotPage_SkillHitTest( menuskill_s *s ) {
	int x, y, h;

	x = s->generic.left;
	y = s->generic.top;
	h = s->generic.bottom - s->generic.top;

	if ( s->value->range && UI_CursorInRect( x, y, 24, h ) ) {
		return 1;
	}

	x += StartServer_BotPage_SkillRightOffset( s->value->range );
	if ( UI_CursorInRect( x, y, 24, h ) ) {
		return 2;
	}

	return 0;
}

/*
=================
StartServer_BotPage_SkillStatusBar
=================
*/
static void StartServer_BotPage_SkillStatusBar( void *ptr ) {
	menuskill_s *s;
	int hit, val;

	s = (menuskill_s *)ptr;
	hit = StartServer_BotPage_SkillHitTest( s );
	if ( !hit ) {
		return;
	}

	if ( s->value->range ) {
		val = ( hit == 1 ) ? s->value->low : s->value->high;
	} else {
		val = s->value->value;
	}

	StartServer_BotPage_SetStatusBar( bot_skill_items[val] );
}

/*
=================
StartServer_BotPage_DrawSkill
=================
*/
static void StartServer_BotPage_DrawSkill( void *ptr ) {
	menuskill_s *s;
	vec4_t barCol, hiCol;
	float *tcol;
	float pulse;
	int x, y, h, icon_y, hit, sk;
	qhandle_t sh;

	s = (menuskill_s *)ptr;
	x = s->generic.left;
	y = s->generic.top;
	h = s->generic.bottom - s->generic.top;
	icon_y = y + ( h - 16 ) / 2;

	pulse = (float)sin( (double)( uis.realtime / 75 ) );

	barCol[0] = listbar_color[0];
	barCol[1] = listbar_color[1];
	barCol[2] = listbar_color[2];
	barCol[3] = 0.3f + 0.3f * pulse;

	hiCol[0] = text_color_highlight[0];
	hiCol[1] = text_color_highlight[1];
	hiCol[2] = text_color_highlight[2];
	hiCol[3] = 0.7f + 0.3f * pulse;

	bot_fadecolor_white[3] = hiCol[3];

	hit = StartServer_BotPage_SkillHitTest( s );

	if ( s->value->range ) {
		sk = s->value->low + 1;
		sh = trap_R_RegisterShaderNoMip( va( "menu/art/skill%i", sk ) );
		if ( s->generic.flags & QMF_GRAYED ) {
			tcol = text_color_disabled;
			trap_R_SetColor( menu_dim_color );
			UI_DrawHandlePic( (float)x, (float)icon_y, 16.0f, 16.0f, sh );
			trap_R_SetColor( NULL );
		} else if ( hit == 1 ) {
			UI_FillRect( (float)x, (float)y, 25.0f, (float)( h + 1 ), barCol );
			tcol = hiCol;
			trap_R_SetColor( bot_fadecolor_white );
			UI_DrawHandlePic( (float)x, (float)icon_y, 16.0f, 16.0f, sh );
			trap_R_SetColor( NULL );
		} else {
			tcol = text_color_normal;
			UI_DrawHandlePic( (float)x, (float)icon_y, 16.0f, 16.0f, sh );
		}
		UI_DrawString( x + 16, y, va( "%i", sk ), UI_SMALLFONT, tcol );
		UI_DrawString( x + 24, y, "-", UI_SMALLFONT, text_color_normal );
		sk = s->value->high + 1;
	} else {
		sk = s->value->value + 1;
	}

	if ( hit && hit != s_botpage.skill_mouseover ) {
		trap_S_StartLocalSound( menu_move_sound, CHAN_LOCAL_SOUND );
		s_botpage.skill_mouseover = hit;
	}

	x += StartServer_BotPage_SkillRightOffset( s->value->range );
	sh = trap_R_RegisterShaderNoMip( va( "menu/art/skill%i", sk ) );
	if ( s->generic.flags & QMF_GRAYED ) {
		tcol = text_color_disabled;
		trap_R_SetColor( menu_dim_color );
		UI_DrawHandlePic( (float)x, (float)icon_y, 16.0f, 16.0f, sh );
		trap_R_SetColor( NULL );
	} else if ( hit == 2 ) {
		UI_FillRect( (float)x, (float)y, 25.0f, (float)( h + 1 ), barCol );
		tcol = hiCol;
		trap_R_SetColor( bot_fadecolor_white );
		UI_DrawHandlePic( (float)( x + 8 ), (float)icon_y, 16.0f, 16.0f, sh );
		trap_R_SetColor( NULL );
	} else {
		tcol = text_color_normal;
		UI_DrawHandlePic( (float)( x + 8 ), (float)icon_y, 16.0f, 16.0f, sh );
	}
	UI_DrawString( x, y, va( "%i", sk ), UI_SMALLFONT, tcol );
}

/*
=================
StartServer_BotPage_SkillEvent
=================
*/
static void StartServer_BotPage_SkillEvent( void *ptr, int event ) {
	menuskill_s *s;
	int hit;

	s = (menuskill_s *)ptr;

	if ( event == QM_GOTFOCUS ) {
		trap_S_StartLocalSound( menu_move_sound, CHAN_LOCAL_SOUND );
		s_botpage.skill_mouseover = 0;
		return;
	}

	if ( event != QM_ACTIVATED ) {
		return;
	}

	hit = StartServer_BotPage_SkillHitTest( s );
	if ( hit == 1 ) {
		s->value->low++;
		if ( s->value->low > s->value->high ) {
			s->value->low = 0;
		}
	} else if ( hit == 2 ) {
		if ( s->value->range ) {
			s->value->high++;
			if ( s->value->high == 5 ) {
				s->value->high = s->value->low;
			}
		} else {
			s->value->value++;
			if ( s->value->value == 5 ) {
				s->value->value = 0;
			}
		}
	}

	if ( hit ) {
		trap_S_StartLocalSound( menu_move_sound, CHAN_LOCAL_SOUND );
	}
}

/*
=================
StartServer_BotPage_CommonEvent
=================
*/
static void StartServer_BotPage_CommonEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	StartServer_BotPage_Save();

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVERCOMMON_BACK:
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_FIGHT:
		StartServer_CreateServer( NULL );
		break;
	case ID_SERVERCOMMON_SERVER:
		StartServer_ItemPage_MenuInit( qfalse );
		StartServer_ServerPage_MenuInit();
		break;
	case ID_SERVERCOMMON_ITEMS:
		StartServer_ItemPage_MenuInit( qfalse );
		break;
	case ID_SERVERCOMMON_BOTS:
		break;
	case ID_SERVERCOMMON_MAPS:
		UI_PopMenu();
		break;
	}
}

/*
=================
StartServer_BotPage_SelectEvent
=================
*/
static void StartServer_BotPage_SelectEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	StartServer_BotPage_SelectSlot( ( (menucommon_s *)ptr )->id );
	StartServer_BotPage_UpdateInterface();
}

/*
=================
StartServer_BotPage_DrawBotName
=================
*/
static void StartServer_BotPage_DrawBotName( void *ptr ) {
	menutext_s *t;
	qboolean focus;
	int x, y, style, id;
	vec4_t pulseCol;
	float *col;
	const char *str;
	char buf[32];

	t = (menutext_s *)ptr;
	x = t->generic.x;
	y = t->generic.y;
	id = t->generic.id;
	style = UI_SMALLFONT;
	focus = ( ( t->generic.flags & QMF_PULSE ) || ( Menu_ItemAtCursor( t->generic.parent ) == t ) ) ? qtrue : qfalse;

	if ( t->generic.flags & QMF_GRAYED ) {
		col = text_color_disabled;
	} else if ( focus ) {
		pulseCol[0] = text_color_highlight[0];
		pulseCol[1] = text_color_highlight[1];
		pulseCol[2] = text_color_highlight[2];
		pulseCol[3] = 0.7f + 0.3f * (float)sin( (double)( uis.realtime / 75 ) );
		col = pulseCol;
		style |= UI_PULSE;
		UI_FillRect( (float)x, (float)y, (float)( t->generic.right - x + 1 ), (float)( t->generic.bottom - y + 1 ), listbar_color );
		UI_DrawChar( x, y, 13, UI_CENTER | UI_BLINK | UI_SMALLFONT, col );
	} else {
		col = text_color_normal;
	}

	str = NULL;
	if ( s_botpage.slotType[id].curvalue == SLOTTYPE_HUMAN ) {
		if ( t->generic.flags & QMF_GRAYED ) {
			Q_strncpyz( buf, s_botpage.playername, sizeof( buf ) );
			Q_CleanStr( buf );
			str = buf;
		} else {
			str = s_botpage.playername;
		}
	} else if ( s_scriptdata.bot.drawName[id] ) {
		str = t->string[0] ? t->string : "----";
	}

	if ( str ) {
		UI_DrawString( x, y, str, style, col );
	}
}

/*
=================
StartServer_BotPage_BotNameEvent
=================
*/
static void StartServer_BotPage_BotNameEvent( void *ptr, int event ) {
	int slot, i, count;
	const char *info;
	char buf[32];

	slot = ( (menucommon_s *)ptr )->id;

	if ( event == QM_ACTIVATED ) {
		StartServer_BotSelect( s_scriptdata.bot.name[slot], slot );
	} else if ( event == QM_GOTFOCUS ) {
		s_botpage.boticon[0] = '\0';
		count = UI_GetNumBots();
		for ( i = 0; i < count; i++ ) {
			info = UI_GetBotInfoByNumber( i );
			Q_strncpyz( buf, Info_ValueForKey( info, "name" ), sizeof( buf ) );
			Q_CleanStr( buf );
			if ( !Q_stricmp( buf, s_scriptdata.bot.name[slot] ) ) {
				UI_ServerPlayerIcon( Info_ValueForKey( info, "model" ), s_botpage.boticon, sizeof( s_botpage.boticon ) );
				break;
			}
		}
	}
}

/*
=================
StartServer_BotPage_SlotTypeEvent
=================
*/
static void StartServer_BotPage_SlotTypeEvent( void *ptr, int event ) {
	menulist_s *s;
	int id;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	s = (menulist_s *)ptr;
	id = s->generic.id;

	if ( s->curvalue == SLOTTYPE_HUMAN ) {
		s->curvalue++;
		if ( s->curvalue == s->numitems ) {
			s->curvalue = 0;
		}
	}

	s_scriptdata.bot.slotType[id] = s->curvalue;
	if ( s->curvalue == SLOTTYPE_BOT ) {
		s_botpage.slotName[id].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		s_botpage.slotName[id].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	}
}

/*
=================
StartServer_BotPage_MenuKey
=================
*/
static sfxHandle_t StartServer_BotPage_MenuKey( int key ) {
	if ( key == K_ESCAPE || key == K_MOUSE2 ) {
		StartServer_BotPage_Save();
		UI_PopMenu();
	}
	return Menu_DefaultKey( &s_botpage.menu, key );
}

/*
=================
StartServer_BotPage_Event
=================
*/
static void StartServer_BotPage_Event( void *ptr, int event ) {
	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_BOTS_TYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_SaveBotNameList();
		StartServer_BotPage_LoadBotList( s_botpage.botTypeSelect.curvalue );
		StartServer_BotPage_SelectSlot( -1 );
		StartServer_BotPage_UpdateSkillType();
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_NUMBER:
	case ID_BOTS_OPEN:
		if ( event != QM_LOSTFOCUS ) {
			break;
		}
		StartServer_BotPage_ValidateCounts();
		break;

	case ID_BOTS_CHANGE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		s_scriptdata.bot.changeBots = s_botpage.changeBots.curvalue;
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_SKILLTYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		s_scriptdata.bot.skillType = s_botpage.skillType.curvalue;
		StartServer_BotPage_UpdateSkillType();
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_SKILLBIAS:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		s_scriptdata.bot.skillBias = s_botpage.skillBias.curvalue;
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_JOINAS:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		s_scriptdata.bot.joinAs = s_botpage.joinAs.curvalue;
		StartServer_BotPage_UpdateJoinAs();
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_DEL:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_BotPage_DeleteSlot( s_botpage.selectedNode );
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_TEAMRIGHT:
	case ID_BOTS_TEAMLEFT:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_BotPage_SetTeamTitle( -1 );
		break;

	case ID_BOTS_GAMETYPE:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_SaveScriptData();
		StartServer_BotPage_SelectSlot( -1 );
		StartServer_LoadScriptDataFromType( gametype_remap[s_botpage.gameType.curvalue] );
		StartServer_BotPage_InitControlsFromScript();
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_SWAPTEAM:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_BotPage_SwapTeam();
		StartServer_BotPage_UpdateInterface();
		break;

	case ID_BOTS_ACTION:
		if ( event != QM_ACTIVATED ) {
			break;
		}
		StartServer_BotPage_DoAction();
		break;
	}
}

/*
=================
StartServer_BotPage_MenuDraw
=================
*/
static void StartServer_BotPage_MenuDraw( void ) {
	int i;
	float fade;
	qhandle_t sh;

	if ( uis.firstdraw ) {
		StartServer_BotPage_Load();
		StartServer_BotPage_UpdateInterface();
	}

	StartServer_BackgroundDraw( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) );

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		if ( s_botpage.slotType[i].curvalue == SLOTTYPE_BOT &&
			!( s_botpage.slotName[i].generic.flags & ( QMF_HIDDEN | QMF_GRAYED | QMF_INACTIVE ) ) &&
			UI_CursorInRect( s_botpage.slotName[i].generic.left, s_botpage.slotName[i].generic.top,
				s_botpage.slotName[i].generic.right - s_botpage.slotName[i].generic.left,
				s_botpage.slotName[i].generic.bottom - s_botpage.slotName[i].generic.top ) ) {
			s_botpage.iconFadeTime = uis.realtime + 1000;
			break;
		}
	}

	if ( uis.realtime < s_botpage.iconFadeTime ) {
		fade = (float)( s_botpage.iconFadeTime - uis.realtime ) / 1000.0f;
		bot_fadecolor_white[3] = fade;
		bot_fadecolor_red[3] = fade;

		sh = trap_R_RegisterShaderNoMip( s_botpage.boticon );
		if ( sh ) {
			trap_R_SetColor( bot_fadecolor_white );
			UI_DrawHandlePic( 512.0f, 48.0f, 64.0f, 64.0f, sh );
			trap_R_SetColor( bot_fadecolor_red );
			UI_DrawNamedPic( 497.0f, 32.0f, 128.0f, 128.0f, BOTS_SELECT );
			trap_R_SetColor( NULL );
		}
	}

	Menu_Draw( &s_botpage.menu );
	StartServer_BotPage_DrawStatusBarText();
}

/*
=================
StartServer_BotPage_MenuInit
=================
*/
void StartServer_BotPage_MenuInit( void ) {
	int y, i, x, selx, ry;

	memset( &s_botpage, 0, sizeof( botpage_t ) );

	StartServer_BotPage_Cache();

	s_botpage.menu.key = StartServer_BotPage_MenuKey;
	s_botpage.menu.wrapAround = qtrue;
	s_botpage.menu.fullscreen = qtrue;
	s_botpage.menu.draw = StartServer_BotPage_MenuDraw;

	StartServer_CommonControls_Init( &s_botpage.menu, &s_botpage.common, StartServer_BotPage_CommonEvent, SERVERPAGE_BOTS );

	y = GAMETYPECOLUMN_Y;

	s_botpage.gameType.generic.type			= MTYPE_SPINCONTROL;
	s_botpage.gameType.generic.id			= ID_BOTS_GAMETYPE;
	s_botpage.gameType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.gameType.generic.callback		= StartServer_BotPage_Event;
	s_botpage.gameType.generic.x			= 320;
	s_botpage.gameType.generic.y			= y;
	s_botpage.gameType.generic.name			= "Game Type:";
	s_botpage.gameType.itemnames			= gametype_items;

	s_botpage.gameTypeIcon.generic.type		= MTYPE_BITMAP;
	s_botpage.gameTypeIcon.generic.flags	= QMF_INACTIVE;
	s_botpage.gameTypeIcon.generic.x		= GAMETYPEICON_X;
	s_botpage.gameTypeIcon.generic.y		= y;
	s_botpage.gameTypeIcon.width			= 32;
	s_botpage.gameTypeIcon.height			= 32;

	y += LINE_HEIGHT;
	s_botpage.botTypeSelect.generic.type		= MTYPE_SPINCONTROL;
	s_botpage.botTypeSelect.generic.id			= ID_BOTS_TYPE;
	s_botpage.botTypeSelect.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.botTypeSelect.generic.callback	= StartServer_BotPage_Event;
	s_botpage.botTypeSelect.generic.statusbar	= StartServer_BotPage_StatusBar;
	s_botpage.botTypeSelect.generic.x			= 320;
	s_botpage.botTypeSelect.generic.y			= y;
	s_botpage.botTypeSelect.generic.name		= "Bot selection:";
	s_botpage.botTypeSelect.itemnames			= botselection_items;

	y += 2 * LINE_HEIGHT;
	s_botpage.numberBots.generic.type		= MTYPE_FIELD;
	s_botpage.numberBots.generic.id			= ID_BOTS_NUMBER;
	s_botpage.numberBots.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.numberBots.generic.callback	= StartServer_BotPage_Event;
	s_botpage.numberBots.generic.statusbar	= StartServer_BotPage_StatusBar;
	s_botpage.numberBots.generic.x			= 480;
	s_botpage.numberBots.generic.y			= y;
	s_botpage.numberBots.generic.name		= "Number of bots:";
	s_botpage.numberBots.field.widthInChars	= 2;
	s_botpage.numberBots.field.maxchars		= 2;

	s_botpage.skillType.generic.type		= MTYPE_SPINCONTROL;
	s_botpage.skillType.generic.id			= ID_BOTS_SKILLTYPE;
	s_botpage.skillType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.skillType.generic.callback	= StartServer_BotPage_Event;
	s_botpage.skillType.generic.x			= 144;
	s_botpage.skillType.generic.y			= y;
	s_botpage.skillType.generic.name		= "Skill:";
	s_botpage.skillType.itemnames			= botskill_items;

	s_botpage.globalSkill.generic.type		= MTYPE_NULL;
	s_botpage.globalSkill.generic.id		= 0;
	s_botpage.globalSkill.generic.flags		= QMF_SILENT | QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.globalSkill.generic.ownerdraw	= StartServer_BotPage_DrawSkill;
	s_botpage.globalSkill.generic.statusbar	= StartServer_BotPage_SkillStatusBar;
	s_botpage.globalSkill.generic.callback	= StartServer_BotPage_SkillEvent;
	s_botpage.globalSkill.generic.x			= 264;
	s_botpage.globalSkill.generic.y			= y;
	s_botpage.globalSkill.value				= &s_scriptdata.bot.globalSkill;
	StartServer_BotPage_InitSkill( &s_botpage.globalSkill );

	y += LINE_HEIGHT;
	s_botpage.changeBots.generic.type		= MTYPE_SPINCONTROL;
	s_botpage.changeBots.generic.id			= ID_BOTS_CHANGE;
	s_botpage.changeBots.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.changeBots.generic.callback	= StartServer_BotPage_Event;
	s_botpage.changeBots.generic.x			= 480;
	s_botpage.changeBots.generic.y			= y;
	s_botpage.changeBots.generic.name		= "Change bots:";
	s_botpage.changeBots.itemnames			= botchange_items;

	s_botpage.skillBias.generic.type		= MTYPE_SPINCONTROL;
	s_botpage.skillBias.generic.id			= ID_BOTS_SKILLBIAS;
	s_botpage.skillBias.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.skillBias.generic.callback	= StartServer_BotPage_Event;
	s_botpage.skillBias.generic.x			= 144;
	s_botpage.skillBias.generic.y			= y;
	s_botpage.skillBias.generic.name		= "Skill bias:";
	s_botpage.skillBias.itemnames			= botskillbias_items;

	y += LINE_HEIGHT;
	s_botpage.numberOpen.generic.type		= MTYPE_FIELD;
	s_botpage.numberOpen.generic.id			= ID_BOTS_OPEN;
	s_botpage.numberOpen.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.numberOpen.generic.callback	= StartServer_BotPage_Event;
	s_botpage.numberOpen.generic.x			= 480;
	s_botpage.numberOpen.generic.y			= y;
	s_botpage.numberOpen.generic.name		= "Open slots:";
	s_botpage.numberOpen.field.widthInChars	= 2;
	s_botpage.numberOpen.field.maxchars		= 2;

	s_botpage.joinAs.generic.type		= MTYPE_RADIOBUTTON;
	s_botpage.joinAs.generic.id			= ID_BOTS_JOINAS;
	s_botpage.joinAs.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.joinAs.generic.callback	= StartServer_BotPage_Event;
	s_botpage.joinAs.generic.x			= 144;
	s_botpage.joinAs.generic.y			= y;
	s_botpage.joinAs.generic.name		= "Spectator:";

	y += 27;
	s_botpage.teamRight.generic.type		= MTYPE_PTEXT;
	s_botpage.teamRight.generic.id			= ID_BOTS_TEAMRIGHT;
	s_botpage.teamRight.generic.flags		= QMF_PULSEIFFOCUS | QMF_CENTER_JUSTIFY | QMF_SMALLFONT;
	s_botpage.teamRight.generic.callback	= StartServer_BotPage_Event;
	s_botpage.teamRight.generic.x			= 480;
	s_botpage.teamRight.generic.y			= y;
	s_botpage.teamRight.string				= "";
	s_botpage.teamRight.style				= UI_CENTER;
	s_botpage.teamRight.color				= NULL;

	s_botpage.teamLeft.generic.type			= MTYPE_PTEXT;
	s_botpage.teamLeft.generic.id			= ID_BOTS_TEAMLEFT;
	s_botpage.teamLeft.generic.flags		= QMF_PULSEIFFOCUS | QMF_CENTER_JUSTIFY | QMF_SMALLFONT;
	s_botpage.teamLeft.generic.callback		= StartServer_BotPage_Event;
	s_botpage.teamLeft.generic.x			= 144;
	s_botpage.teamLeft.generic.y			= y;
	s_botpage.teamLeft.string				= "";
	s_botpage.teamLeft.style				= UI_CENTER;
	s_botpage.teamLeft.color				= NULL;

	y += (int)( PROP_HEIGHT * UI_ProportionalSizeScale( s_botpage.teamRight.style ) + 2 );

	s_botpage.swapArrows.generic.type		= MTYPE_BITMAP;
	s_botpage.swapArrows.generic.id			= ID_BOTS_SWAPTEAM;
	s_botpage.swapArrows.generic.name		= BOTS_SWAPARROWS0;
	s_botpage.swapArrows.generic.flags		= QMF_PULSEIFFOCUS;
	s_botpage.swapArrows.generic.callback	= StartServer_BotPage_Event;
	s_botpage.swapArrows.generic.x			= 302;
	s_botpage.swapArrows.generic.y			= y;
	s_botpage.swapArrows.width				= 36;
	s_botpage.swapArrows.height				= 36;
	s_botpage.swapArrows.focuspic			= BOTS_SWAPARROWS1;

	s_botpage.delBot.generic.type			= MTYPE_BITMAP;
	s_botpage.delBot.generic.id				= ID_BOTS_DEL;
	s_botpage.delBot.generic.name			= BOTS_DEL0;
	s_botpage.delBot.generic.flags			= QMF_PULSEIFFOCUS;
	s_botpage.delBot.generic.callback		= StartServer_BotPage_Event;
	s_botpage.delBot.generic.x				= 302;
	s_botpage.delBot.generic.y				= y + 48;
	s_botpage.delBot.width					= 36;
	s_botpage.delBot.height					= 72;
	s_botpage.delBot.focuspic				= BOTS_DEL1;

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		if ( i < PLAYER_SLOTS_PERCOL ) {
			x = 16;
			selx = 280;
		} else {
			x = 368;
			selx = 344;
		}
		ry = y + 22 * ( i % PLAYER_SLOTS_PERCOL );

		s_botpage.slotType[i].generic.type		= MTYPE_SPINCONTROL;
		s_botpage.slotType[i].generic.id		= i;
		s_botpage.slotType[i].generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_botpage.slotType[i].generic.callback	= StartServer_BotPage_SlotTypeEvent;
		s_botpage.slotType[i].generic.x			= x;
		s_botpage.slotType[i].generic.y			= ry;
		s_botpage.slotType[i].generic.name		= NULL;
		s_botpage.slotType[i].itemnames			= slottype_items;

		s_botpage.slotName[i].generic.type		= MTYPE_TEXT;
		s_botpage.slotName[i].generic.id		= i;
		s_botpage.slotName[i].generic.flags		= QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_botpage.slotName[i].generic.callback	= StartServer_BotPage_BotNameEvent;
		s_botpage.slotName[i].generic.ownerdraw	= StartServer_BotPage_DrawBotName;
		s_botpage.slotName[i].generic.x			= x + 64;
		s_botpage.slotName[i].generic.y			= ry;
		s_botpage.slotName[i].generic.left		= x + 64;
		s_botpage.slotName[i].generic.top		= ry;
		s_botpage.slotName[i].generic.right		= x + 192;
		s_botpage.slotName[i].generic.bottom	= ry + 16;
		s_botpage.slotName[i].string			= s_scriptdata.bot.name[i];

		s_botpage.slotSelect[i].generic.type		= MTYPE_BITMAP;
		s_botpage.slotSelect[i].generic.id			= i;
		s_botpage.slotSelect[i].generic.name		= BOTS_SWITCH_OFF;
		s_botpage.slotSelect[i].generic.flags		= QMF_PULSEIFFOCUS;
		s_botpage.slotSelect[i].generic.callback	= StartServer_BotPage_SelectEvent;
		s_botpage.slotSelect[i].generic.ownerdraw	= StartServer_SelectionDraw;
		s_botpage.slotSelect[i].generic.x			= selx;
		s_botpage.slotSelect[i].generic.y			= ry;
		s_botpage.slotSelect[i].width				= 16;
		s_botpage.slotSelect[i].height				= 16;
		s_botpage.slotSelect[i].focuspic			= BOTS_SWITCH_ON;

		s_botpage.slotSkill[i].generic.type			= MTYPE_NULL;
		s_botpage.slotSkill[i].generic.id			= i;
		s_botpage.slotSkill[i].generic.flags		= QMF_SILENT | QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_botpage.slotSkill[i].generic.ownerdraw	= StartServer_BotPage_DrawSkill;
		s_botpage.slotSkill[i].generic.statusbar	= StartServer_BotPage_SkillStatusBar;
		s_botpage.slotSkill[i].generic.callback		= StartServer_BotPage_SkillEvent;
		s_botpage.slotSkill[i].generic.x			= x + 200;
		s_botpage.slotSkill[i].generic.y			= ry;
		s_botpage.slotSkill[i].value				= &s_scriptdata.bot.skill[i];
		StartServer_BotPage_InitSkill( &s_botpage.slotSkill[i] );
	}

	y += 194;
	s_botpage.actionSelect.generic.type		= MTYPE_SPINCONTROL;
	s_botpage.actionSelect.generic.id		= 0;
	s_botpage.actionSelect.generic.flags	= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botpage.actionSelect.generic.x		= 240;
	s_botpage.actionSelect.generic.y		= y;
	s_botpage.actionSelect.itemnames		= botaction_items;

	s_botpage.doAction.generic.type			= MTYPE_BITMAP;
	s_botpage.doAction.generic.id			= ID_BOTS_ACTION;
	s_botpage.doAction.generic.name			= BOTS_ACTION0;
	s_botpage.doAction.generic.flags		= QMF_PULSEIFFOCUS | QMF_LEFT_JUSTIFY;
	s_botpage.doAction.generic.callback		= StartServer_BotPage_Event;
	s_botpage.doAction.generic.x			= 168;
	s_botpage.doAction.generic.y			= y - 8;
	s_botpage.doAction.width				= 64;
	s_botpage.doAction.height				= 32;
	s_botpage.doAction.focuspic				= BOTS_ACTION1;

	s_botpage.statusbar_height = y + 16 + LINE_HEIGHT;

	Menu_AddItem( &s_botpage.menu, &s_botpage.gameType );
	Menu_AddItem( &s_botpage.menu, &s_botpage.gameTypeIcon );
	Menu_AddItem( &s_botpage.menu, &s_botpage.botTypeSelect );
	Menu_AddItem( &s_botpage.menu, &s_botpage.numberBots );
	Menu_AddItem( &s_botpage.menu, &s_botpage.changeBots );
	Menu_AddItem( &s_botpage.menu, &s_botpage.numberOpen );
	Menu_AddItem( &s_botpage.menu, &s_botpage.skillType );
	Menu_AddItem( &s_botpage.menu, &s_botpage.globalSkill );
	Menu_AddItem( &s_botpage.menu, &s_botpage.skillBias );
	Menu_AddItem( &s_botpage.menu, &s_botpage.joinAs );
	Menu_AddItem( &s_botpage.menu, &s_botpage.teamRight );
	Menu_AddItem( &s_botpage.menu, &s_botpage.teamLeft );
	Menu_AddItem( &s_botpage.menu, &s_botpage.swapArrows );
	Menu_AddItem( &s_botpage.menu, &s_botpage.delBot );

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		Menu_AddItem( &s_botpage.menu, &s_botpage.slotName[i] );
		Menu_AddItem( &s_botpage.menu, &s_botpage.slotSelect[i] );
		Menu_AddItem( &s_botpage.menu, &s_botpage.slotType[i] );
		Menu_AddItem( &s_botpage.menu, &s_botpage.slotSkill[i] );
	}

	Menu_AddItem( &s_botpage.menu, &s_botpage.actionSelect );
	Menu_AddItem( &s_botpage.menu, &s_botpage.doAction );

	UI_PushMenu( &s_botpage.menu );
}
