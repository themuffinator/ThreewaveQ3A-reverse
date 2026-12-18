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
#ifndef __UI_LOCAL_H__
#define __UI_LOCAL_H__

#include "q_shared.h"
#include "tr_types.h"
//NOTE: include the ui_public.h from the new UI
#include "ui_public.h" // bk001205 - yes, do have to use this
//redefine to old API version
#undef UI_API_VERSION
#define UI_API_VERSION	4
#include "keycodes.h"
#include "bg_public.h"

typedef void (*voidfunc_f)(void);

extern vmCvar_t	ui_ffa_fraglimit;
extern vmCvar_t	ui_ffa_timelimit;

extern vmCvar_t	ui_tourney_fraglimit;
extern vmCvar_t	ui_tourney_timelimit;

extern vmCvar_t	ui_team_fraglimit;
extern vmCvar_t	ui_team_timelimit;
extern vmCvar_t	ui_team_friendly;

extern vmCvar_t	ui_ctf_capturelimit;
extern vmCvar_t	ui_ctf_timelimit;
extern vmCvar_t	ui_ctf_friendly;

extern vmCvar_t	ui_arenasFile;
extern vmCvar_t	ui_botsFile;
extern vmCvar_t	ui_spScores1;
extern vmCvar_t	ui_spScores2;
extern vmCvar_t	ui_spScores3;
extern vmCvar_t	ui_spScores4;
extern vmCvar_t	ui_spScores5;
extern vmCvar_t	ui_spAwards;
extern vmCvar_t	ui_spVideos;
extern vmCvar_t	ui_spSkill;

extern vmCvar_t	ui_spSelection;

extern vmCvar_t	ui_browserMaster;
extern vmCvar_t	ui_browserGameType;
extern vmCvar_t	ui_browserSortKey;
extern vmCvar_t	ui_browserShowFull;
extern vmCvar_t	ui_browserShowEmpty;

extern vmCvar_t	ui_brassTime;
extern vmCvar_t	ui_drawCrosshair;
extern vmCvar_t	ui_drawCrosshairNames;
extern vmCvar_t	ui_marks;

extern vmCvar_t	ui_server1;
extern vmCvar_t	ui_server2;
extern vmCvar_t	ui_server3;
extern vmCvar_t	ui_server4;
extern vmCvar_t	ui_server5;
extern vmCvar_t	ui_server6;
extern vmCvar_t	ui_server7;
extern vmCvar_t	ui_server8;
extern vmCvar_t	ui_server9;
extern vmCvar_t	ui_server10;
extern vmCvar_t	ui_server11;
extern vmCvar_t	ui_server12;
extern vmCvar_t	ui_server13;
extern vmCvar_t	ui_server14;
extern vmCvar_t	ui_server15;
extern vmCvar_t	ui_server16;

extern vmCvar_t	ui_cdkey;
extern vmCvar_t	ui_cdkeychecked;
extern vmCvar_t	ui_ffa_fraglimit;
extern vmCvar_t	ui_ffa_timelimit;
extern vmCvar_t	ui_tourney_fraglimit;
extern vmCvar_t	ui_tourney_timelimit;
extern vmCvar_t	ui_team_fraglimit;
extern vmCvar_t	ui_team_timelimit;
extern vmCvar_t	ui_team_friendly;
extern vmCvar_t	ui_ctf_capturelimit;
extern vmCvar_t	ui_ctf_timelimit;
extern vmCvar_t	ui_ctf_friendly;
extern vmCvar_t	ui_arenasFile;
extern vmCvar_t	ui_botsFile;
extern vmCvar_t	ui_spScores1;
extern vmCvar_t	ui_spScores2;
extern vmCvar_t	ui_spScores3;
extern vmCvar_t	ui_spScores4;
extern vmCvar_t	ui_spScores5;
extern vmCvar_t	ui_spAwards;
extern vmCvar_t	ui_spVideos;
extern vmCvar_t	ui_spSkill;
extern vmCvar_t	ui_spSelection;
extern vmCvar_t	ui_browserMaster;
extern vmCvar_t	ui_browserGameType;
extern vmCvar_t	ui_browserSortKey;
extern vmCvar_t	ui_browserShowFull;
extern vmCvar_t	ui_browserShowEmpty;
extern vmCvar_t	ui_brassTime;
extern vmCvar_t	ui_drawCrosshair;
extern vmCvar_t	ui_drawCrosshairNames;
extern vmCvar_t	ui_marks;
extern vmCvar_t	ui_server1;
extern vmCvar_t	ui_server2;
extern vmCvar_t	ui_server3;
extern vmCvar_t	ui_server4;
extern vmCvar_t	ui_server5;
extern vmCvar_t	ui_server6;
extern vmCvar_t	ui_server7;
extern vmCvar_t	ui_server8;
extern vmCvar_t	ui_server9;
extern vmCvar_t	ui_server10;
extern vmCvar_t	ui_server11;
extern vmCvar_t	ui_server12;
extern vmCvar_t	ui_server13;
extern vmCvar_t	ui_server14;
extern vmCvar_t	ui_server15;
extern vmCvar_t	ui_server16;
extern vmCvar_t	ui_cdkeychecked;
extern vmCvar_t	uie_gametype;
extern vmCvar_t	uie_pure;
extern vmCvar_t	uie_dedicated;
extern vmCvar_t	uie_inactivity;
extern vmCvar_t	uie_s_animsfx;
extern vmCvar_t	uie_mapicons;
extern vmCvar_t	uie_autoclosebotmenu;
extern vmCvar_t	uie_config_showid;
extern vmCvar_t	uie_pmove_fixed;
extern vmCvar_t	uie_pmove_msec;
extern vmCvar_t	uie_smoothclients;
extern vmCvar_t	uie_syncclients;
extern vmCvar_t	uie_allowmaxrate;
extern vmCvar_t	uie_maxrate;
extern vmCvar_t	uie_allowdownload;
extern vmCvar_t	uie_allowpass;
extern vmCvar_t	uie_password;
extern vmCvar_t	uie_allowvote;
extern vmCvar_t	uie_minPing;
extern vmCvar_t	uie_maxPing;
extern vmCvar_t	uie_allowMinPing;
extern vmCvar_t	uie_allowMaxPing;
extern vmCvar_t	uie_preventConfigBug;
extern vmCvar_t	uie_map_multisel;
extern vmCvar_t	uie_map_list;
extern vmCvar_t	uie_bot_multisel;
extern vmCvar_t	uie_bot_list;
extern vmCvar_t	uie_ingame_dynamicmenu;
extern vmCvar_t	uie_ffa_fragtype;
extern vmCvar_t	uie_ffa_timetype;
extern vmCvar_t	uie_ffa_customfraglimits;
extern vmCvar_t	uie_ffa_customtimelimits;
extern vmCvar_t	uie_ffa_maplist;
extern vmCvar_t	uie_ffa_maplistexclude;
extern vmCvar_t	uie_ffa_MapRepeat;
extern vmCvar_t	uie_ffa_MapSource;
extern vmCvar_t	uie_ffa_RandomMapCount;
extern vmCvar_t	uie_ffa_RandomMapType;
extern vmCvar_t	uie_ffa_slottype;
extern vmCvar_t	uie_ffa_botname;
extern vmCvar_t	uie_ffa_botexclude;
extern vmCvar_t	uie_ffa_botskill;
extern vmCvar_t	uie_ffa_BotSelection;
extern vmCvar_t	uie_ffa_BotCount;
extern vmCvar_t	uie_ffa_BotChange;
extern vmCvar_t	uie_ffa_OpenSlotCount;
extern vmCvar_t	uie_ffa_BotSkillType;
extern vmCvar_t	uie_ffa_BotSkillValue;
extern vmCvar_t	uie_ffa_BotSkillBias;
extern vmCvar_t	uie_ffa_PlayerJoinAs;
extern vmCvar_t	uie_ffa_hostname;
extern vmCvar_t	uie_ffa_ForceRespawn;
extern vmCvar_t	uie_ffa_itemGroups;
extern vmCvar_t	uie_ffa_itemsHidden;
extern vmCvar_t	uie_ffa_WarmUp;
extern vmCvar_t	uie_ffa_doWarmUp;
extern vmCvar_t	uie_tourney_fragtype;
extern vmCvar_t	uie_tourney_timetype;
extern vmCvar_t	uie_tourney_customfraglimits;
extern vmCvar_t	uie_tourney_customtimelimits;
extern vmCvar_t	uie_tourney_maplist;
extern vmCvar_t	uie_tourney_maplistexclude;
extern vmCvar_t	uie_tourney_MapRepeat;
extern vmCvar_t	uie_tourney_MapSource;
extern vmCvar_t	uie_tourney_RandomMapCount;
extern vmCvar_t	uie_tourney_RandomMapType;
extern vmCvar_t	uie_tourney_slottype;
extern vmCvar_t	uie_tourney_botname;
extern vmCvar_t	uie_tourney_botexclude;
extern vmCvar_t	uie_tourney_botskill;
extern vmCvar_t	uie_tourney_BotSelection;
extern vmCvar_t	uie_tourney_BotCount;
extern vmCvar_t	uie_tourney_BotChange;
extern vmCvar_t	uie_tourney_OpenSlotCount;
extern vmCvar_t	uie_tourney_BotSkillType;
extern vmCvar_t	uie_tourney_BotSkillValue;
extern vmCvar_t	uie_tourney_BotSkillBias;
extern vmCvar_t	uie_tourney_PlayerJoinAs;
extern vmCvar_t	uie_tourney_hostname;
extern vmCvar_t	uie_tourney_ForceRespawn;
extern vmCvar_t	uie_tourney_itemGroups;
extern vmCvar_t	uie_tourney_itemsHidden;
extern vmCvar_t	uie_tourney_WarmUp;
extern vmCvar_t	uie_tourney_doWarmUp;
extern vmCvar_t	uie_team_fragtype;
extern vmCvar_t	uie_team_timetype;
extern vmCvar_t	uie_team_customfraglimits;
extern vmCvar_t	uie_team_customtimelimits;
extern vmCvar_t	uie_team_maplist;
extern vmCvar_t	uie_team_maplistexclude;
extern vmCvar_t	uie_team_MapRepeat;
extern vmCvar_t	uie_team_MapSource;
extern vmCvar_t	uie_team_RandomMapCount;
extern vmCvar_t	uie_team_RandomMapType;
extern vmCvar_t	uie_team_slottype;
extern vmCvar_t	uie_team_botname;
extern vmCvar_t	uie_team_botexclude;
extern vmCvar_t	uie_team_botskill;
extern vmCvar_t	uie_team_BotSelection;
extern vmCvar_t	uie_team_BotCount;
extern vmCvar_t	uie_team_BotChange;
extern vmCvar_t	uie_team_OpenSlotCount;
extern vmCvar_t	uie_team_BotSkillType;
extern vmCvar_t	uie_team_BotSkillValue;
extern vmCvar_t	uie_team_BotSkillBias;
extern vmCvar_t	uie_team_PlayerJoinAs;
extern vmCvar_t	uie_team_TeamSwapped;
extern vmCvar_t	uie_team_hostname;
extern vmCvar_t	uie_team_ForceRespawn;
extern vmCvar_t	uie_team_AutoJoin;
extern vmCvar_t	uie_team_TeamBalance;
extern vmCvar_t	uie_team_itemGroups;
extern vmCvar_t	uie_team_itemsHidden;
extern vmCvar_t	uie_team_WarmUp;
extern vmCvar_t	uie_team_doWarmUp;
extern vmCvar_t	uie_ctf_capturetype;
extern vmCvar_t	uie_ctf_timetype;
extern vmCvar_t	uie_ctf_customcapturelimits;
extern vmCvar_t	uie_ctf_customtimelimits;
extern vmCvar_t	uie_ctf_maplist;
extern vmCvar_t	uie_ctf_maplistexclude;
extern vmCvar_t	uie_ctf_MapRepeat;
extern vmCvar_t	uie_ctf_MapSource;
extern vmCvar_t	uie_ctf_RandomMapCount;
extern vmCvar_t	uie_ctf_RandomMapType;
extern vmCvar_t	uie_ctf_slottype;
extern vmCvar_t	uie_ctf_botname;
extern vmCvar_t	uie_ctf_botskill;
extern vmCvar_t	uie_ctf_BotSelection;
extern vmCvar_t	uie_ctf_BotCount;
extern vmCvar_t	uie_ctf_BotChange;
extern vmCvar_t	uie_ctf_OpenSlotCount;
extern vmCvar_t	uie_ctf_BotSkillType;
extern vmCvar_t	uie_ctf_BotSkillValue;
extern vmCvar_t	uie_ctf_BotSkillBias;
extern vmCvar_t	uie_ctf_PlayerJoinAs;
extern vmCvar_t	uie_ctf_TeamSwapped;
extern vmCvar_t	uie_ctf_hostname;
extern vmCvar_t	uie_ctf_ForceRespawn;
extern vmCvar_t	uie_ctf_AutoJoin;
extern vmCvar_t	uie_ctf_TeamBalance;
extern vmCvar_t	uie_ctf_itemGroups;
extern vmCvar_t	uie_ctf_itemsHidden;
extern vmCvar_t	uie_ctf_WarmUp;
extern vmCvar_t	uie_ctf_doWarmUp;
extern vmCvar_t	uie_ctfs_capturetype;
extern vmCvar_t	uie_ctfs_timetype;
extern vmCvar_t	uie_ctfs_customcapturelimits;
extern vmCvar_t	uie_ctfs_customtimelimits;
extern vmCvar_t	uie_ctfs_maplist;
extern vmCvar_t	uie_ctfs_maplistexclude;
extern vmCvar_t	uie_ctfs_MapRepeat;
extern vmCvar_t	uie_ctfs_MapSource;
extern vmCvar_t	uie_ctfs_RandomMapCount;
extern vmCvar_t	uie_ctfs_RandomMapType;
extern vmCvar_t	uie_ctfs_slottype;
extern vmCvar_t	uie_ctfs_botname;
extern vmCvar_t	uie_ctfs_botskill;
extern vmCvar_t	uie_ctfs_BotSelection;
extern vmCvar_t	uie_ctfs_BotCount;
extern vmCvar_t	uie_ctfs_BotChange;
extern vmCvar_t	uie_ctfs_OpenSlotCount;
extern vmCvar_t	uie_ctfs_BotSkillType;
extern vmCvar_t	uie_ctfs_BotSkillValue;
extern vmCvar_t	uie_ctfs_BotSkillBias;
extern vmCvar_t	uie_ctfs_PlayerJoinAs;
extern vmCvar_t	uie_ctfs_TeamSwapped;
extern vmCvar_t	uie_ctfs_hostname;
extern vmCvar_t	uie_ctfs_ForceRespawn;
extern vmCvar_t	uie_ctfs_AutoJoin;
extern vmCvar_t	uie_ctfs_TeamBalance;
extern vmCvar_t	uie_ctfs_itemGroups;
extern vmCvar_t	uie_ctfs_itemsHidden;
extern vmCvar_t	uie_ctfs_WarmUp;
extern vmCvar_t	uie_ctfs_doWarmUp;
extern vmCvar_t	uie_ctfs_pointLimit;
extern vmCvar_t	ui_lastServer1;
extern vmCvar_t	ui_lastServer2;
extern vmCvar_t	ui_lastServer3;
extern vmCvar_t	ui_lastServer4;


//
// ui_qmenu.c
//

#define RCOLUMN_OFFSET			( BIGCHAR_WIDTH )
#define LCOLUMN_OFFSET			(-BIGCHAR_WIDTH )

#define SLIDER_RANGE			10
#define	MAX_EDIT_LINE			256

#define MAX_MENUDEPTH			8
#define MAX_MENUITEMS			96

#define MTYPE_NULL				0
#define MTYPE_SLIDER			1	
#define MTYPE_ACTION			2
#define MTYPE_SPINCONTROL		3
#define MTYPE_FIELD				4
#define MTYPE_RADIOBUTTON		5
#define MTYPE_BITMAP			6	
#define MTYPE_TEXT				7
#define MTYPE_SCROLLLIST		8
#define MTYPE_PTEXT				9
#define MTYPE_BTEXT				10

#define QMF_BLINK				0x00000001
#define QMF_SMALLFONT			0x00000002
#define QMF_LEFT_JUSTIFY		0x00000004
#define QMF_CENTER_JUSTIFY		0x00000008
#define QMF_RIGHT_JUSTIFY		0x00000010
#define QMF_NUMBERSONLY			0x00000020	// edit field is only numbers
#define QMF_HIGHLIGHT			0x00000040
#define QMF_HIGHLIGHT_IF_FOCUS	0x00000080	// steady focus
#define QMF_PULSEIFFOCUS		0x00000100	// pulse if focus
#define QMF_HASMOUSEFOCUS		0x00000200
#define QMF_NOONOFFTEXT			0x00000400
#define QMF_MOUSEONLY			0x00000800	// only mouse input allowed
#define QMF_HIDDEN				0x00001000	// skips drawing
#define QMF_GRAYED				0x00002000	// grays and disables
#define QMF_INACTIVE			0x00004000	// disables any input
#define QMF_NODEFAULTINIT		0x00008000	// skip default initialization
#define QMF_OWNERDRAW			0x00010000
#define QMF_PULSE				0x00020000
#define QMF_LOWERCASE			0x00040000	// edit field is all lower case
#define QMF_UPPERCASE			0x00080000	// edit field is all upper case
#define QMF_SILENT				0x00100000

// callback notifications
#define QM_GOTFOCUS				1
#define QM_LOSTFOCUS			2
#define QM_ACTIVATED			3

typedef struct _tag_menuframework
{
	int	cursor;
	int cursor_prev;

	int	nitems;
	void *items[MAX_MENUITEMS];

	void (*draw) (void);
	sfxHandle_t (*key) (int key);

	qboolean	wrapAround;
	qboolean	fullscreen;
	qboolean	showlogo;
} menuframework_s;

typedef struct
{
	int type;
	const char *name;
	int	id;
	int x, y;
	int left;
	int	top;
	int	right;
	int	bottom;
	menuframework_s *parent;
	int menuPosition;
	unsigned flags;

	void (*callback)( void *self, int event );
	void (*statusbar)( void *self );
	void (*ownerdraw)( void *self );
} menucommon_s;

typedef struct {
	int		cursor;
	int		scroll;
	int		widthInChars;
	char	buffer[MAX_EDIT_LINE];
	int		maxchars;
} mfield_t;

typedef struct
{
	menucommon_s	generic;
	mfield_t		field;
} menufield_s;

typedef struct 
{
	menucommon_s generic;

	float minvalue;
	float maxvalue;
	float curvalue;

	float range;
} menuslider_s;

typedef struct
{
	menucommon_s generic;

	int	oldvalue;
	int curvalue;
	int	numitems;
	int	top;
		
	const char **itemnames;

	int width;
	int height;
	int	columns;
	int	seperation;
} menulist_s;

typedef struct
{
	menucommon_s generic;
} menuaction_s;

typedef struct
{
	menucommon_s generic;
	int curvalue;
} menuradiobutton_s;

typedef struct
{
	menucommon_s	generic;
	char*			focuspic;	
	char*			errorpic;
	qhandle_t		shader;
	qhandle_t		focusshader;
	int				width;
	int				height;
	float*			focuscolor;
} menubitmap_s;

typedef struct
{
	menucommon_s	generic;
	char*			string;
	int				style;
	float*			color;
} menutext_s;

extern void			Menu_Cache( void );
extern void			Menu_Focus( menucommon_s *m );
extern void			Menu_AddItem( menuframework_s *menu, void *item );
extern void			Menu_AdjustCursor( menuframework_s *menu, int dir );
extern void			Menu_Draw( menuframework_s *menu );
extern void			*Menu_ItemAtCursor( menuframework_s *m );
extern sfxHandle_t	Menu_ActivateItem( menuframework_s *s, menucommon_s* item );
extern void			Menu_SetCursor( menuframework_s *s, int cursor );
extern void			Menu_SetCursorToItem( menuframework_s *m, void* ptr );
extern sfxHandle_t	Menu_DefaultKey( menuframework_s *s, int key );
extern void			PText_Init( menutext_s *b );
extern void			Bitmap_Init( menubitmap_s *b );
extern void			Bitmap_Draw( menubitmap_s *b );
extern void			ScrollList_Init( menulist_s *l );
extern void			ScrollList_Draw( menulist_s *l );
extern sfxHandle_t	ScrollList_Key( menulist_s *l, int key );
extern sfxHandle_t	menu_in_sound;
extern sfxHandle_t	menu_move_sound;
extern sfxHandle_t	menu_out_sound;
extern sfxHandle_t	menu_buzz_sound;
extern sfxHandle_t	menu_null_sound;
extern sfxHandle_t	weaponChangeSound;
extern vec4_t		menu_text_color;
extern vec4_t		menu_grayed_color;
extern vec4_t		menu_dark_color;
extern vec4_t		menu_highlight_color;
extern vec4_t		menu_red_color;
extern vec4_t		menu_black_color;
extern vec4_t		menu_dim_color;
extern vec4_t		color_black;
extern vec4_t		color_white;
extern vec4_t		color_yellow;
extern vec4_t		color_blue;
extern vec4_t		color_orange;
extern vec4_t		color_red;
extern vec4_t		color_dim;
extern vec4_t		name_color;
extern vec4_t		list_color;
extern vec4_t		listbar_color;
extern vec4_t		text_color_disabled; 
extern vec4_t		text_color_normal;
extern vec4_t		text_color_highlight;

extern char	*ui_medalNames[];
extern char	*ui_medalPicNames[];
extern char	*ui_medalSounds[];

//
// ui_mfield.c
//
extern void			MField_Clear( mfield_t *edit );
extern void			MField_KeyDownEvent( mfield_t *edit, int key );
extern void			MField_CharEvent( mfield_t *edit, int ch );
extern void			MField_Draw( mfield_t *edit, int x, int y, int style, vec4_t color );
extern void			MenuField_Init( menufield_s* m );
extern void			MenuField_Draw( menufield_s *f );
extern sfxHandle_t	MenuField_Key( menufield_s* m, int* key );

//
// ui_menu.c
//
extern void MainMenu_Cache( void );
extern void UI_MainMenu(void);
extern void UI_RegisterCvars( void );
extern void UI_UpdateCvars( void );
extern qboolean UI_CvarRegistered( const char *name );

//
// ui_credits.c
//
extern void UI_CreditMenu( void );

//
// ui_ingame.c
//
extern void InGame_Cache( void );
extern void UI_InGameMenu( void );
extern void UI_BotCommandMenu_f( void );
extern int UI_CurrentPlayerTeam( void );

//
// ui_dynamicmenu.c
//
#define PT_FRIENDLY				1
#define PT_ENEMY				2
#define PT_BOTONLY				4
#define PT_HUMANONLY			8
#define PT_EXCLUDEPARENT		16
#define PT_EXCLUDEGRANDPARENT	32

typedef void (*createHandler)( void );
typedef void (*eventHandler)( int index );

extern void DynamicMenu_MenuInit( qboolean fullscreen, qboolean wrapAround );
extern qboolean DynamicMenu_SubMenuInit( void );
extern void DynamicMenu_FinishSubMenuInit( void );
extern qboolean DynamicMenu_AddItem( const char *string, int id, createHandler crh, eventHandler evh );
extern qboolean DynamicMenu_AddIconItem( const char *string, int id, const char *icon, createHandler crh, eventHandler evh );
extern void DynamicMenu_AddBackground( const char *shader );
extern void DynamicMenu_AddListOfPlayers( int type, createHandler crh, eventHandler evh );
extern void DynamicMenu_AddListOfItems( int exclude, createHandler crh, eventHandler evh );
extern const char *DynamicMenu_ItemShortname( int id );
extern void DynamicMenu_SetFlags( int depth, int id, int flags );
extern int DynamicMenu_Depth( void );
extern int DynamicMenu_DepthOfIndex( int index );
extern int DynamicMenu_IdAtDepth( int depth );
extern int DynamicMenu_ActiveIndexAtDepth( int depth );
extern int DynamicMenu_IdAtIndex( int index );
extern const char *DynamicMenu_StringAtIndex( int index );

//
// ui_ingame_mapvote.c
//
typedef qboolean (*callbackMapList)( const char *info );

extern int UIE_GametypeBits( char *string );
extern int UI_BuildMapListByType( int *list, int listmax, int gametype, callbackMapList callback );
extern void UI_MapCallVote_Cache( void );
extern void UI_MapCallVote( void );

//
// ui_confirm.c
//
extern void ConfirmMenu_Cache( void );
extern void UI_ConfirmMenu( const char *question, void (*draw)( void ), void (*action)( qboolean result ) );
extern void UI_ConfirmMenu_Style( const char *question, int style, void (*draw)( void ), void (*action)( qboolean result ) );
extern void UI_Message( const char **lines );

//
// ui_setup.c
//
extern void UI_SetupMenu_Cache( void );
extern void UI_SetupMenu(void);

//
// ui_team.c
//
extern void UI_TeamMainMenu( void );
extern void TeamMain_Cache( void );

//
// ui_connect.c
//
extern void UI_DrawConnectScreen( qboolean overlay );

//
// ui_controls2.c
//
extern void UI_ControlsMenu( void );
extern void Controls_Cache( void );

//
// ui_demo2.c
//
extern void UI_DemosMenu( void );
extern void Demos_Cache( void );

//
// ui_cinematics.c
//
extern void UI_CinematicsMenu( void );
extern void UI_CinematicsMenu_f( void );
extern void UI_CinematicsMenu_Cache( void );

//
// ui_mods.c
//
extern void UI_ModsMenu( void );
extern void UI_ModsMenu_Cache( void );

//
// ui_cdkey.c
//
extern void UI_CDKeyMenu( void );
extern void UI_CDKeyMenu_Cache( void );
extern void UI_CDKeyMenu_f( void );

//
// ui_playermodel.c
//
extern void UI_PlayerModelMenu( void );
extern void PlayerModel_Cache( void );

//
// ui_playersettings.c
//
extern void UI_PlayerSettingsMenu( void );
extern void PlayerSettings_Cache( void );

//
// ui_preferences.c
//
extern void UI_PreferencesMenu( void );
extern void Preferences_Cache( void );

//
// ui_specifyleague.c
//
extern void UI_SpecifyLeagueMenu( void );
extern void SpecifyLeague_Cache( void );

//
// ui_specifyserver.c
//
extern void UI_SpecifyServerMenu( void );
extern void SpecifyServer_Cache( void );

//
// ui_servers2.c
//
#define MAX_FAVORITESERVERS 16

extern void UI_ArenaServersMenu( void );
extern void UI_RecentServersMenu( void );
extern void UI_AddToRecentServers( const char *address );
extern void ArenaServers_Cache( void );

//
// ui_startserver.c
//
extern void UI_StartServerMenu( qboolean multiplayer );
extern void StartServer_Cache( void );
extern void ServerOptions_Cache( void );
extern void UI_BotSelectMenu( char *bot );
extern void UI_BotSelectMenu_Cache( void );
extern void UI_ServerPlayerIcon( const char *modelAndSkin, char *iconName, int iconNameMaxSize );
extern const char *StartServer_GetGameTypeIcon( int gametype );
extern void UI_DisableItemsMenu( void );

//
// ui_serverinfo.c
//
extern void UI_ServerInfoMenu( void );
extern void ServerInfo_Cache( void );

//
// ui_video.c
//
extern void UI_GraphicsOptionsMenu( void );
extern void GraphicsOptions_Cache( void );
extern void DriverInfo_Cache( void );

//
// ui_players.c
//

#define ANIM_NOCHANGE	0
#define ANIM_IDLE		1
#define ANIM_RUN		2
#define ANIM_WALK		3
#define ANIM_BACK		4
#define ANIM_JUMP		5
#define ANIM_CROUCH		6
#define ANIM_STEPLEFT	7
#define ANIM_STEPRIGHT	8
#define ANIM_TURNLEFT	9
#define ANIM_TURNRIGHT	10
#define ANIM_LOOKUP		11
#define ANIM_LOOKDOWN	12
#define ANIM_WEAPON1	13
#define ANIM_WEAPON2	14
#define ANIM_WEAPON3	15
#define ANIM_WEAPON4	16
#define ANIM_WEAPON5	17
#define ANIM_WEAPON6	18
#define ANIM_WEAPON7	19
#define ANIM_WEAPON8	20
#define ANIM_WEAPON9	21
#define ANIM_WEAPON10	22
#define ANIM_DIE2		26
#define ANIM_DIE3		27
#define ANIM_SWIM		28
#define ANIM_WEAPON11	29
#define ANIM_ATTACK		30
#define ANIM_GESTURE	31
#define ANIM_DIE		32
#define ANIM_CHAT		33

#define MODELTYPE_DM	0
#define MODELTYPE_TEAM	1
#define MODELTYPE_ENEMY	2

#define MODELSPIN_STOP	1
#define MODELSPIN_LEFT	2
#define MODELSPIN_RIGHT	3
#define MODELSPIN_PAUSE	4

#define MAX_MODELSPIN_BUTTONS	4

//FIXME ripped from cg_local.h
typedef struct {
	int			oldFrame;
	int			oldFrameTime;		// time when ->oldFrame was exactly on

	int			frame;
	int			frameTime;			// time when ->frame will be exactly on

	float		backlerp;

	float		yawAngle;
	qboolean	yawing;
	float		pitchAngle;
	qboolean	pitching;

	int			animationNumber;	// may include ANIM_TOGGLEBIT
	animation_t	*animation;
	int			animationTime;		// time when the first frame of the animation will be exact
} lerpFrame_t;

typedef struct {
	// model info
	qhandle_t		legsModel;
	qhandle_t		legsSkin;
	lerpFrame_t		legs;

	qhandle_t		torsoModel;
	qhandle_t		torsoSkin;
	lerpFrame_t		torso;

	qhandle_t		headModel;
	qhandle_t		headSkin;

	animation_t		animations[MAX_ANIMATIONS];

	qhandle_t		weaponModel;
	qhandle_t		barrelModel;
	qhandle_t		flashModel;
	vec3_t			flashDlightColor;
	int				muzzleFlashTime;

	// currently in use drawing parms
	vec3_t			viewAngles;
	vec3_t			moveAngles;
	weapon_t		currentWeapon;
	int				legsAnim;
	int				torsoAnim;

	// animation vars
	weapon_t		weapon;
	weapon_t		lastWeapon;
	weapon_t		pendingWeapon;
	int				weaponTimer;
	int				pendingLegsAnim;
	int				torsoAnimationTimer;

	int				pendingTorsoAnim;
	int				legsAnimationTimer;

	qboolean		chat;
	qboolean		newModel;

	qboolean		barrelSpinning;
	float			barrelAngle;
	int				barrelTime;

	int				realWeapon;
	qboolean		fixedlegs;
	qboolean		fixedtorso;
	vec3_t			headOffset;
	int				gender;
	qhandle_t		legsShader;
	qhandle_t		torsoShader;
	qhandle_t		headShader;
	int				humTimer;
	int				footstepTimer;
} playerInfo_t;

typedef struct {
	menubitmap_s	stop;
	menubitmap_s	pause;
	menubitmap_s	left;
	menubitmap_s	right;
	float			angle;
	int				speed;
	qboolean		paused;
	qboolean		active;
} modelRotate_t;

typedef struct {
	playerInfo_t	playerinfo;

	char			modelskin[MAX_QPATH];
	char			headskin[MAX_QPATH];
	char			team_modelskin[MAX_QPATH];
	char			team_headskin[MAX_QPATH];
	char			enemy_modelskin[MAX_QPATH];
	char			enemy_headskin[MAX_QPATH];

	menubitmap_s	bitmap;
	modelRotate_t	spin;

	int				anim;
	int				playerLegs;
	int				playerTorso;
	int				playerWeapon;
	qboolean		playerChat;
	vec3_t			viewangles;
	vec3_t			moveangles;

	int				cursorx;
	int				cursory;
	int				nextIdleTime;
	qboolean		bIdleAnim;
	int				idleAnimCount[10];
	int				shotsRemaining;
	int				nextShotTime;
	qboolean		bUnknownModel;
	qboolean		bUnknownHead;
	qboolean		bNoIdleAnim;
	qboolean		bNoAutoUpdate;
	qboolean		bForceUpdate;
	qboolean		bAllowShot;
	qboolean		bPromode;
} model_t;

void UI_DrawPlayer( float x, float y, float w, float h, playerInfo_t *pi, int time );
void UI_PlayerInfo_SetModel( playerInfo_t *pi, const char *model );
void UI_PlayerInfo_SetInfo( playerInfo_t *pi, int legsAnim, int torsoAnim, vec3_t viewAngles, vec3_t moveAngles, weapon_t weaponNum, qboolean chat );
qboolean UI_RegisterClientModelname( playerInfo_t *pi, const char *modelSkinName );

void UIE_PlayerInfo_InitModel( model_t *m );
void UIE_PlayerInfo_DrawModel( model_t *m );
void UIE_PlayerInfo_ChangeAnimation( model_t *m, int anim );
void UIE_PlayerInfo_ChangeTimedAnimation( model_t *m, int anim );
void UIE_PlayerInfo_DrawTeamModel( model_t *m, int team );
int UIE_PlayerInfo_GetTeamModel( void );
void UIE_ModelRotate_Init( menuframework_s *menu, modelRotate_t *spin, void (*callback)(void *ptr, int event), int x, int y );
void UIE_ModelRotate_Event( modelRotate_t *spin, int id );
void UIE_PlayerInfo_Cache( void );
const char *UIE_ModelName( const char *modelname );
const char *UIE_ModelSkin( const char *modelname );

//
// ui_splevel.c awards helper
//
#define ID_AWARD_START	1000

typedef struct {
	menubitmap_s	item_awards[6];
	int				awardLevels[6];
	sfxHandle_t		awardSounds[6];
	qboolean		center;
	int				xoffset;
	int				yoffset;
	int				spacing;
} award_t;

void UIE_Awards_Cache( award_t *a );
void UIE_Awards_Init( menuframework_s *menu, award_t *a, void (*callback)(void *ptr, int event) );
void UIE_Awards_Event( award_t *a, void *ptr );
void UIE_Awards_Draw( award_t *a );

//
// ui_sppostgame.c
//
void UI_SPPostgameMenu_KickDupe_f( void );

//
// ui_atoms.c
//
typedef struct {
	float				savedTeamOverlay;
	int					frametime;
	int					realtime;
	int					cursorx;
	int					cursory;
	int					menusp;
	menuframework_s*	activemenu;
	menuframework_s*	stack[MAX_MENUDEPTH];
	glconfig_t			glconfig;
	qboolean			debug;
	qhandle_t			whiteShader;
	qhandle_t			menuBackShader;
	qhandle_t			menuBackNoLogoShader;
	qhandle_t			charset;
	qhandle_t			charsetProp;
	qhandle_t			charsetPropGlow;
	qhandle_t			charsetPropB;
	qhandle_t			cursor;
	qhandle_t			rb_on;
	qhandle_t			rb_off;
	float				scale;
	float				bias;
	qboolean			demoversion;
	qboolean			firstdraw;
	float				xscale;
	float				yscale;
	qhandle_t			loadingBg;
	qhandle_t			loadingSpin;
	qhandle_t			loadingLogo;
	qboolean			inMainMenu;
} uiStatic_t;

extern void			UI_Init( void );
extern void			UI_Shutdown( void );
extern void			UI_KeyEvent( int key, int down );
extern void			UI_MouseEvent( int dx, int dy );
extern void			UI_Refresh( int realtime );
extern qboolean		UI_ConsoleCommand( int realTime );
extern float		UI_ClampCvar( float min, float max, float value );
extern void			UI_DrawNamedPic( float x, float y, float width, float height, const char *picname );
extern void			UI_DrawHandlePic( float x, float y, float w, float h, qhandle_t hShader ); 
extern void			UI_FillRect( float x, float y, float width, float height, const float *color );
extern void			UI_DrawRect( float x, float y, float width, float height, const float *color );
extern void			UI_UpdateScreen( void );
extern void			UI_SetColor( const float *rgba );
extern void			UI_LerpColor(vec4_t a, vec4_t b, vec4_t c, float t);
extern void			UI_DrawBannerString( int x, int y, const char* str, int style, vec4_t color );
extern float		UI_ProportionalSizeScale( int style );
extern void			UI_DrawProportionalString( int x, int y, const char* str, int style, vec4_t color );
extern void			UI_DrawProportionalString_AutoWrapped( int x, int ystart, int xmax, int ystep, const char* str, int style, vec4_t color );
extern int			UI_ProportionalStringWidth( const char* str );
extern void			UI_DrawString( int x, int y, const char* str, int style, vec4_t color );
extern void			UI_DrawChar( int x, int y, int ch, int style, vec4_t color );
extern qboolean 	UI_CursorInRect (int x, int y, int width, int height);
extern void			UI_AdjustFrom640( float *x, float *y, float *w, float *h );
extern void			UI_DrawTextBox (int x, int y, int width, int lines);
extern qboolean		UI_IsFullscreen( void );
extern void			UI_SetActiveMenu( uiMenuCommand_t menu );
extern void			UI_PushMenu ( menuframework_s *menu );
extern void			UI_PopMenu (void);
extern void			UI_ForceMenuOff (void);
extern char			*UI_Argv( int arg );
extern char			*UI_Cvar_VariableString( const char *var_name );
extern void			UI_Refresh( int time );
extern void			UI_StartDemoLoop( void );
extern qboolean		m_entersound;
extern uiStatic_t	uis;

//
// ui_spLevel.c
//
void UI_SPLevelMenu_Cache( void );
void UI_SPLevelMenu( void );
void UI_SPLevelMenu_f( void );
void UI_SPLevelMenu_ReInit( void );

//
// ui_spArena.c
//
void UI_SPArena_Start( const char *arenaInfo );

//
// ui_spPostgame.c
//
void UI_SPPostgameMenu_Cache( void );
void UI_SPPostgameMenu_f( void );

//
// ui_spSkill.c
//
void UI_SPSkillMenu( const char *arenaInfo );
void UI_SPSkillMenu_Cache( void );

//
// ui_syscalls.c
//
void			trap_Print( const char *string );
void			trap_Error( const char *string );
int				trap_Milliseconds( void );
void			trap_Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void			trap_Cvar_Update( vmCvar_t *vmCvar );
void			trap_Cvar_Set( const char *var_name, const char *value );
float			trap_Cvar_VariableValue( const char *var_name );
void			trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void			trap_Cvar_SetValue( const char *var_name, float value );
void			trap_Cvar_Reset( const char *name );
void			trap_Cvar_Create( const char *var_name, const char *var_value, int flags );
void			trap_Cvar_InfoStringBuffer( int bit, char *buffer, int bufsize );
int				trap_Argc( void );
void			trap_Argv( int n, char *buffer, int bufferLength );
void			trap_Cmd_ExecuteText( int exec_when, const char *text );	// don't use EXEC_NOW!
int				trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void			trap_FS_Read( void *buffer, int len, fileHandle_t f );
void			trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void			trap_FS_FCloseFile( fileHandle_t f );
int				trap_FS_GetFileList(  const char *path, const char *extension, char *listbuf, int bufsize );
int				trap_FS_Seek( fileHandle_t f, long offset, int origin ); // fsOrigin_t
qhandle_t		trap_R_RegisterModel( const char *name );
qhandle_t		trap_R_RegisterSkin( const char *name );
qhandle_t		trap_R_RegisterShaderNoMip( const char *name );
void			trap_R_ClearScene( void );
void			trap_R_AddRefEntityToScene( const refEntity_t *re );
void			trap_R_AddPolyToScene( qhandle_t hShader , int numVerts, const polyVert_t *verts );
void			trap_R_AddLightToScene( const vec3_t org, float intensity, float r, float g, float b );
void			trap_R_RenderScene( const refdef_t *fd );
void			trap_R_SetColor( const float *rgba );
void			trap_R_DrawStretchPic( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t hShader );
void			trap_UpdateScreen( void );
int				trap_CM_LerpTag( orientation_t *tag, clipHandle_t mod, int startFrame, int endFrame, float frac, const char *tagName );
void			trap_S_StartLocalSound( sfxHandle_t sfx, int channelNum );
sfxHandle_t		trap_S_RegisterSound( const char *sample, qboolean compressed );
void			trap_S_StartBackgroundTrack( const char *intro, const char *loop );
void			trap_S_StopBackgroundTrack( void );
void			trap_Key_KeynumToStringBuf( int keynum, char *buf, int buflen );
void			trap_Key_GetBindingBuf( int keynum, char *buf, int buflen );
void			trap_Key_SetBinding( int keynum, const char *binding );
qboolean		trap_Key_IsDown( int keynum );
qboolean		trap_Key_GetOverstrikeMode( void );
void			trap_Key_SetOverstrikeMode( qboolean state );
void			trap_Key_ClearStates( void );
int				trap_Key_GetCatcher( void );
void			trap_Key_SetCatcher( int catcher );
void			trap_GetClipboardData( char *buf, int bufsize );
void			trap_GetClientState( uiClientState_t *state );
void			trap_GetGlconfig( glconfig_t *glconfig );
int				trap_GetConfigString( int index, char* buff, int buffsize );
int				trap_LAN_GetServerCount( int source );
void			trap_LAN_GetServerAddressString( int source, int n, char *buf, int buflen );
void			trap_LAN_GetServerInfo( int source, int n, char *buf, int buflen );
int				trap_LAN_GetPingQueueCount( void );
int				trap_LAN_ServerStatus( const char *serverAddress, char *serverStatus, int maxLen );
void			trap_LAN_ClearPing( int n );
void			trap_LAN_GetPing( int n, char *buf, int buflen, int *pingtime );
void			trap_LAN_GetPingInfo( int n, char *buf, int buflen );
int				trap_MemoryRemaining( void );
void			trap_GetCDKey( char *buf, int buflen );
void			trap_SetCDKey( char *buf );

qboolean               trap_VerifyCDKey( const char *key, const char *chksum); // bk001208 - RC4

void			trap_SetPbClStatus( int status );

//
// ui_addbots.c
//
void UI_AddBots_Cache( void );
void UI_AddBotsMenu( void );

//
// ui_removebots.c
//
#define RBM_KICKBOT			0
#define RBM_CALLVOTEKICK	1
#define RBM_CALLVOTELEADER	2

void UI_RemoveBots_Cache( void );
void UI_RemoveBotsMenu( int type );

//
// ui_teamorders.c
//
extern void UI_TeamOrdersMenu( void );
extern void UI_TeamOrdersMenu_f( void );
extern void UI_TeamOrdersMenu_Cache( void );

//
// ui_loadconfig.c
//
void UI_LoadConfig_Cache( void );
void UI_LoadConfigMenu( void );
void UI_ConfigMenu( const char *title, qboolean load, void (*callback)( const char *filename ) );

//
// ui_saveconfig.c
//
void UI_SaveConfigMenu_Cache( void );
void UI_SaveConfigMenu( void );

//
// ui_display.c
//
void UI_DisplayOptionsMenu_Cache( void );
void UI_DisplayOptionsMenu( void );

//
// ui_sound.c
//
void UI_SoundOptionsMenu_Cache( void );
void UI_SoundOptionsMenu( void );

//
// ui_network.c
//
void UI_NetworkOptionsMenu_Cache( void );
void UI_NetworkOptionsMenu( void );

//
// ui_gameinfo.c
//
typedef enum {
	AWARD_ACCURACY,
	AWARD_IMPRESSIVE,
	AWARD_EXCELLENT,
	AWARD_GAUNTLET,
	AWARD_FRAGS,
	AWARD_PERFECT
} awardType_t;

const char *UI_GetArenaInfoByNumber( int num );
const char *UI_GetArenaInfoByMap( const char *map );
const char *UI_GetSpecialArenaInfo( const char *tag );
int UI_GetNumArenas( void );
int UI_GetNumSPArenas( void );
int UI_GetNumSPTiers( void );

char *UI_GetBotInfoByNumber( int num );
char *UI_GetBotInfoByName( const char *name );
int UI_GetBotNumByName( const char *name );
int UI_GetNumBots( void );

void UI_GetBestScore( int level, int *score, int *skill );
void UI_SetBestScore( int level, int score );
int UI_TierCompleted( int levelWon );
qboolean UI_ShowTierVideo( int tier );
qboolean UI_CanShowTierVideo( int tier );
int  UI_GetCurrentGame( void );
void UI_NewGame( void );
void UI_LogAwardData( int award, int data );
int UI_GetAwardLevel( int award );

void UI_SPUnlock_f( void );
void UI_SPUnlockMedals_f( void );

void UI_InitGameinfo( void );

//GRank

//
// ui_rankings.c
//
void Rankings_DrawText( void* self );
void Rankings_DrawName( void* self );
void Rankings_DrawPassword( void* self );
void Rankings_Cache( void );
void UI_RankingsMenu( void );

//
// ui_login.c
//
void Login_Cache( void );
void UI_LoginMenu( void );

//
// ui_signup.c
//
void Signup_Cache( void );
void UI_SignupMenu( void );

//
// ui_rankstatus.c
//
void RankStatus_Cache( void );
void UI_RankStatusMenu( void );

#endif
