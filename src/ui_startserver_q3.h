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
// ui_startserver_q3.h -- UI Enhanced v1.0 Start Server shared definitions
//
#ifndef UI_STARTSERVER_Q3_H
#define UI_STARTSERVER_Q3_H

#include "ui_local.h"

// Common control IDs (StartServer_CommonControls_Init)
#define ID_SERVERCOMMON_BACK		10
#define ID_SERVERCOMMON_FIGHT		11
#define ID_SERVERCOMMON_SERVER		12
#define ID_SERVERCOMMON_ITEMS		13
#define ID_SERVERCOMMON_BOTS		14
#define ID_SERVERCOMMON_MAPS		15

// Active page enum for StartServer_CommonControls_Init
#define SERVERPAGE_BOTS				0
#define SERVERPAGE_MAPS				1
#define SERVERPAGE_SERVER			2
#define SERVERPAGE_ITEMS			3

// Shared layout constants
#define LINE_HEIGHT					18
#define GAMETYPECOLUMN_Y			73
#define GAMETYPEICON_X				160

// Map page / data limits
#define MAX_MAPS_LIST				32
#define MAPS_PER_PAGE				8
#define MAX_MAP_PAGES				4
#define MAX_MAPNAME_LENGTH			16
#define MAX_MAPLONGNAME_LENGTH		32
#define MAX_LIMIT_LENGTH			4

#define MAX_CUSTOM_MAPTYPES			32
#define MAX_CUSTOM_MAPS				2048

// Map source modes
#define MAP_MS_ORDER				0
#define MAP_MS_RANDOMLIST			1
#define MAP_MS_RANDOM				2
#define MAP_MS_RANDOMEXCLUDE		3

// Limit types
#define MAP_LT_DEFAULT				0
#define MAP_LT_NONE					1
#define MAP_LT_CUSTOM				2

// Bot slots & modes
#define PLAYER_SLOTS				16
#define PLAYER_SLOTS_PERCOL			8
#define MAX_BOTNAME_LENGTH			32

#define SLOTTYPE_EMPTY				0
#define SLOTTYPE_HUMAN				1
#define SLOTTYPE_BOT				2
#define SLOTTYPE_OPEN				3

#define SLOTTEAM_INVALID			0
#define SLOTTEAM_NORMAL				1
#define SLOTTEAM_ONE				2
#define SLOTTEAM_TWO				3

#define BOTTYPE_SELECT				0
#define BOTTYPE_RANDOM				1
#define BOTTYPE_RANDOMEXCLUDE		2
#define BOTTYPE_RANDOMARENASCRIPT	3
#define BOTTYPE_ARENASCRIPT			4

#define BOTSKILL_SAME				0
#define BOTSKILL_RANGE				1
#define BOTSKILL_CUSTOMSINGLE		2
#define BOTSKILL_CUSTOMRANGE		3

// Item groups & counts
#define ITEMGROUP_WEAPON			0
#define ITEMGROUP_AMMO				1
#define ITEMGROUP_HEALTH			2
#define ITEMGROUP_ARMOUR			3
#define ITEMGROUP_POWERUPS			4
#define ITEMGROUP_HOLDABLES			5
#define ITEMGROUP_COUNT				6

#define ITEM_COUNT					31

#define ALLGROUPS_ENABLED			0
#define ALLGROUPS_CUSTOM			1
#define ALLGROUPS_HIDDEN			2

// Common controls bar shared across all 4 Start Server pages
typedef struct {
	menubitmap_s	back;
	menubitmap_s	fight;
	menubitmap_s	server;
	menubitmap_s	items;
	menubitmap_s	maps;
	menubitmap_s	bots;

	menutext_s		inactiveserver;
	menutext_s		inactiveitems;
	menutext_s		inactivemaps;
	menutext_s		inactivebots;
} commoncontrols_t;

// Map picture metadata (levelshot + gametype/custom badges)
typedef struct {
	char	mapname[MAX_MAPNAME_LENGTH];
	int		gamebits;
	int		type[MAX_CUSTOM_MAPTYPES];
	int		num_types;
} mappic_t;

// Map rotation slot entry
typedef struct {
	char	shortName[MAX_MAPNAME_LENGTH];
	char	longName[MAX_MAPLONGNAME_LENGTH];
	char	fragLimit[MAX_LIMIT_LENGTH];
	char	timeLimit[MAX_LIMIT_LENGTH];
} mapinfo_t;

typedef struct {
	int			num_maps;
	mapinfo_t	data[MAX_MAPS_LIST];

	int			listSource;
	int			fragLimit;
	int			timeLimit;
	int			fragLimitType;
	int			timeLimitType;
	int			Repeat;
	int			SourceCount;
	int			SourceType;

	int			type_count[11][2];
} mapdata_t;

typedef struct {
	int			low;
	int			high;
	int			value;
	qboolean	range;
} botskill_t;

typedef struct {
	char		name[PLAYER_SLOTS][MAX_BOTNAME_LENGTH];
	botskill_t	skill[PLAYER_SLOTS];
	int			drawName[PLAYER_SLOTS];
	int			slotType[PLAYER_SLOTS];

	int			typeSelect;
	int			numberOpen;
	int			joinAs;
	int			numberBots;
	int			changeBots;
	int			skillType;
	int			skillBias;
	botskill_t	globalSkill;
	qboolean	teamSwapped;
} botdata_t;

typedef struct {
	int			groupstate[ITEMGROUP_COUNT];
	qboolean	enabled[ITEM_COUNT];
} itemdata_t;

typedef struct {
	char		hostname[64];
	int			pmove_fixed;
	int			pmove_msec;
	int			smoothclients;
	int			allowmaxrate;
	int			maxrate;
	int			allowdownload;
	int			allowvote;
	int			allowpass;
	char		password[24];
	int			forceRespawn;
	int			allowWarmup;
	int			warmupTime;
	int			friendlyFire;
	int			teamBalance;
	int			autoJoin;
	int			syncClients;
	int			allowMinPing;
	int			minPing;
	int			allowMaxPing;
	int			maxPing;
	int			pure;
	int			preventConfigBug;
	int			dedicatedServer;
	int			inactivityTime;
} serverdata_t;

typedef struct {
	int				gametype;
	qboolean		multiplayer;

	mapdata_t		map;
	botdata_t		bot;
	itemdata_t		item;
	serverdata_t	server;
} scriptdata_t;

typedef struct {
	int			group;
	int			index;
	const char	*mapitem;
	const char	*shortitem;
} iteminfo_t;

// Shared globals defined in ui_startserver_data.c / ui_startserver_mapselect.c
extern scriptdata_t		s_scriptdata;

extern int				gametype_remap[6];
extern int				gametype_remap2[11];
extern const char		*gametype_cvar_base[6];
extern const char		*gametype_items[7];
extern iteminfo_t		serveritemlist[ITEM_COUNT];
extern const char		*randommaptype_items[MAX_CUSTOM_MAPTYPES + 6];
extern const char		*mapfilter_items[MAX_CUSTOM_MAPTYPES + 4];

// ui_startserver_common.c
extern void			StartServer_CheckFightReady( commoncontrols_t *c );
extern void			StartServer_BackgroundDraw( qboolean excluded );
extern void			StartServer_SelectionDraw( void *self );
extern void			StartServer_CommonControls_Cache( void );
extern void			StartServer_CommonControls_Init( menuframework_s *menu, commoncontrols_t *c, void (*callback)( void *ptr, int event ), int page );

// ui_startserver_custommaps.c
extern void			StartServer_SetIconFromGameType( menubitmap_s *b, int type, qboolean custom );

extern qboolean		StartServer_MapSupportsBots( const char *mapname );
extern void			StartServer_InitMapPictureFromIndex( mappic_t *m, int arenaNum );
extern void			StartServer_InitMapPicture( mappic_t *m, const char *mapname );
extern void			StartServer_DrawMapPicture( int x, int y, int w, int h, mappic_t *m, vec4_t color );
extern void			StartServer_LoadCustomMapData( void );
extern int			StartServer_NumCustomMapTypes( void );
extern const char	*StartServer_GetIconByIndex( int index, qboolean custom );
extern qboolean		StartServer_IsCustomMapType( const char *mapname, int typeIndex );

// ui_startserver_data.c
extern void			StartServer_InitDisableItems( qboolean registerCvars );
extern qboolean		StartServer_CanFight( void );
extern qboolean		StartServer_IsIdMap( const char *mapname );
extern qboolean		StartServer_IsRandomMapList( int type );
extern int			StartServer_MapPageCount( void );
extern int			StartServer_RangeClipMapIndex( int index );
extern void			StartServer_LoadMapList( void );
extern qboolean		StartServer_SwapMaps( int a, int b );
extern void			StartServer_StoreMap( int index, int arenaNum );
extern void			StartServer_InsertMap( int index, int arenaNum );
extern void			StartServer_DeleteMap( int index );
extern void			StartServer_RefreshMapNames( void );
extern void			StartServer_MapDoAction( int action, int target, int page, int selected );
extern void			StartServer_CountMapsByType( void );
extern void			StartServer_SaveMapList( void );

extern qboolean		StartServer_IsBotArenaScript( int type );
extern qboolean		StartServer_IsRandomBotExclude( int type );
extern qboolean		StartServer_IsRandomBotList( int type );
extern void			StartServer_SetBotSkillRangeType( int skillType );
extern qboolean		StartServer_BotOnSelectionList( const char *name );
extern qboolean		StartServer_DeleteBotSlot( int index );
extern qboolean		StartServer_InsertBotSlot( int index );
extern void			StartServer_SetNamedBot( int index, const char *name );
extern void			StartServer_InsertNamedBot( int index, const char *name );
extern int			StartServer_SlotTeam( int index );
extern void			StartServer_MoveBotToOtherTeam( int index );
extern void			StartServer_SetBotDrawName( int index, qboolean draw );
extern void			StartServer_BotDoAction( int action, int selected );
extern void			StartServer_ValidateBotSlotCount( int bots, int open );
extern void			StartServer_LoadBotNameList( int typeSelect );
extern void			StartServer_SaveBotNameList( void );

extern void			StartServer_LoadScriptDataFromType( int gametype );
extern void			StartServer_InitScriptData( qboolean multiplayer );
extern void			StartServer_SaveScriptData( void );

extern vec4_t		color_fade_white;
extern vec4_t		color_fade_red;

// ui_startserver_bots.c
extern void			StartServer_BotPage_Cache( void );
extern void			StartServer_BotPage_MenuInit( void );

// ui_startserver_botselect.c
extern void			StartServer_BotSelect( const char *bot, int slot );

// ui_startserver_items.c
extern void			StartServer_ItemPage_Cache( void );
extern void			StartServer_ItemPage_MenuInit( qboolean ingame );

// ui_startserver_map.c
extern void			StartServer_MapPage_Cache( void );
extern void			StartServer_MapPage_MenuInit( void );

// ui_startserver_mapselect.c
extern void			StartServer_MapSelect_Cache( void );
extern void			StartServer_MapSelect( int gametype, int targetIndex, const char *mapname );

// ui_startserver_script.c
extern const char	*StartServer_GetLastScriptError( void );
extern qboolean		StartServer_LoadFromConfig( const char *filename );
extern qboolean		StartServer_CreateServer( const char *scriptFile );

// ui_startserver_server.c
extern void			StartServer_ServerPage_Cache( void );
extern void			StartServer_ServerPage_MenuInit( void );

#endif
