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
// ui_startserver_data.c -- UI Enhanced v1.0 Start Server shared data, custom mapdata, & cvar serialization
//
#include "ui_startserver_q3.h"

#define COMMON_BACK0		"menu/art/back_0"
#define COMMON_BACK1		"menu/art/back_1"
#define COMMON_FIGHT0		"menu/art/fight_0"
#define COMMON_FIGHT1		"menu/art/fight_1"
#define COMMON_SERVER0		"menu/uie_art/server_0"
#define COMMON_SERVER1		"menu/uie_art/server_1"
#define COMMON_ITEMS0		"menu/uie_art/items_0"
#define COMMON_ITEMS1		"menu/uie_art/items_1"
#define COMMON_MAPS0		"menu/uie_art/maps_0"
#define COMMON_MAPS1		"menu/uie_art/maps_1"
#define COMMON_BOTS0		"menu/uie_art/bots_0"
#define COMMON_BOTS1		"menu/uie_art/bots_1"
#define COMMON_FRAME_L		"menu/art/frame2_l"
#define COMMON_FRAME_R		"menu/art/frame1_r"
#define COMMON_EXCLUDED		"menu/uie_art/excluded"

#define MAPDATA_BUFFER_SIZE	65000

scriptdata_t s_scriptdata;

static char mapdata_buffer[MAPDATA_BUFFER_SIZE];
static qboolean customMapDataLoaded = qfalse;

typedef struct {
	int		num_maptypes;
	int		num_maps;
	int		nobots_index;
	int		range[MAX_CUSTOM_MAPTYPES][4];
	char	type_name[MAX_CUSTOM_MAPTYPES][18];
	char	type_icon[MAX_CUSTOM_MAPTYPES][64];
	char	mapname[MAX_CUSTOM_MAPS][MAX_MAPNAME_LENGTH];
} custommapdata_t;

static custommapdata_t s_mapdata;

static const char *gametype_icons[6] = {
	"menu/medals/medal_frags",
	"menu/medals/medal_gauntlet",
	"menu/medals/medal_victory",
	"uie_icons/iconf_red",
	"uie_icons/iconf_red",
	"uie_icons/iconf_red"
};

int gametype_remap[6] = { 0, 1, 3, 4, 5, 6 };

int gametype_remap2[11] = { 0, 1, 0, 2, 3, 4, 3, 0, 0, 0, 0 };

const char *gametype_cvar_base[6] = {
	"uie_ffa_%s",
	"uie_tourney_%s",
	"uie_team_%s",
	"uie_ctf_%s",
	"uie_ctfs_%s",
	NULL
};

static const char *idmap_list[] = {
	"q3dm0", "q3dm1", "q3dm2", "q3dm3", "q3dm4",
	"q3dm5", "q3dm6", "q3dm7", "q3dm8", "q3dm9",
	"q3dm10", "q3dm11", "q3dm12", "q3dm13", "q3dm14",
	"q3dm15", "q3dm16", "q3dm17", "q3dm18", "q3dm19",
	"q3tourney1", "q3tourney2", "q3tourney3", "q3tourney4", "q3tourney5", "q3tourney6",
	"q3ctf1", "q3ctf2", "q3ctf3", "q3ctf4",
	"q3tourney6_ctf",
	"q3wctf1", "q3wctf2", "q3wctf3",
	NULL
};

const char *gametype_items[7] = {
	"Free For All",
	"Tournament",
	"Team Deathmatch",
	"Capture the Flag",
	"CaptureStrike",
	"Classic CTF",
	NULL
};

iteminfo_t serveritemlist[ITEM_COUNT] = {
	{ ITEMGROUP_WEAPON,		0,	"weapon_machinegun",		"mg" },
	{ ITEMGROUP_WEAPON,		1,	"weapon_shotgun",			"sg" },
	{ ITEMGROUP_WEAPON,		2,	"weapon_grenadelauncher",	"gl" },
	{ ITEMGROUP_WEAPON,		3,	"weapon_rocketlauncher",	"rl" },
	{ ITEMGROUP_WEAPON,		4,	"weapon_plasmagun",			"pg" },
	{ ITEMGROUP_WEAPON,		5,	"weapon_lightning",			"lg" },
	{ ITEMGROUP_WEAPON,		6,	"weapon_railgun",			"rg" },
	{ ITEMGROUP_WEAPON,		7,	"weapon_bfg",				"bfg" },

	{ ITEMGROUP_AMMO,		8,	"ammo_bullets",				"amg" },
	{ ITEMGROUP_AMMO,		9,	"ammo_shells",				"asg" },
	{ ITEMGROUP_AMMO,		10,	"ammo_grenades",			"agl" },
	{ ITEMGROUP_AMMO,		11,	"ammo_rockets",				"arl" },
	{ ITEMGROUP_AMMO,		12,	"ammo_cells",				"apg" },
	{ ITEMGROUP_AMMO,		13,	"ammo_lightning",			"alg" },
	{ ITEMGROUP_AMMO,		14,	"ammo_slugs",				"arg" },
	{ ITEMGROUP_AMMO,		15,	"ammo_bfg",					"abfg" },

	{ ITEMGROUP_HEALTH,		16,	"item_health_mega",			"mega" },
	{ ITEMGROUP_HEALTH,		17,	"item_health_small",		"hs" },
	{ ITEMGROUP_HEALTH,		18,	"item_health",				"hm" },
	{ ITEMGROUP_HEALTH,		19,	"item_health_large",		"hl" },

	{ ITEMGROUP_ARMOUR,		20,	"item_armor_body",			"ar" },
	{ ITEMGROUP_ARMOUR,		21,	"item_armor_combat",		"ay" },
	{ ITEMGROUP_ARMOUR,		22,	"item_armor_shard",			"as" },

	{ ITEMGROUP_POWERUPS,	23,	"item_quad",				"quad" },
	{ ITEMGROUP_POWERUPS,	24,	"item_regen",				"reg" },
	{ ITEMGROUP_POWERUPS,	25,	"item_haste",				"hst" },
	{ ITEMGROUP_POWERUPS,	26,	"item_enviro",				"bs" },
	{ ITEMGROUP_POWERUPS,	27,	"item_invis",				"inv" },
	{ ITEMGROUP_POWERUPS,	28,	"item_flight",				"flt" },

	{ ITEMGROUP_HOLDABLES,	29,	"holdable_medkit",			"mk" },
	{ ITEMGROUP_HOLDABLES,	30,	"holdable_teleporter",		"tel" }
};

const char *randommaptype_items[MAX_CUSTOM_MAPTYPES + 6] = {
	"(Any)",
	"(Id only)",
	"(NonId only)",
	"(Bias Id)",
	"(Bias NonId)",
	NULL
};

static char ss_arenaFragBuf[16];
static char ss_botTmpBuf[PLAYER_SLOTS][4];

/*
=================
StartServer_CheckFightReady
=================
*/
void StartServer_CheckFightReady( commoncontrols_t *c ) {
	if ( StartServer_CanFight() ) {
		c->fight.generic.flags &= ~QMF_GRAYED;
	} else {
		c->fight.generic.flags |= QMF_GRAYED;
	}
}

/*
=================
StartServer_BackgroundDraw
=================
*/
void StartServer_BackgroundDraw( qboolean excluded ) {
	static vec4_t color = { 1.0f, 1.0f, 1.0f, 0.5f };
	int top, width, height;

	top = 82;
	width = 172;
	height = 480 - ( top << 1 );

	trap_R_SetColor( color );
	UI_DrawNamedPic( 32, top, width, height, COMMON_FRAME_L );
	UI_DrawNamedPic( 608 - width, top, width, height, COMMON_FRAME_R );

	if ( excluded ) {
		color[3] = 0.25f;
		UI_DrawNamedPic( 64, 144, 512, 256, COMMON_EXCLUDED );
	}

	trap_R_SetColor( NULL );
}

/*
=================
StartServer_SelectionDraw
=================
*/
void StartServer_SelectionDraw( void *self ) {
	menubitmap_s *b;
	float x, y, w, h;
	qhandle_t tex;
	float pulse;

	b = (menubitmap_s *)self;

	if ( b->generic.name && !b->shader ) {
		b->shader = trap_R_RegisterShaderNoMip( b->generic.name );
		if ( !b->shader && b->errorpic ) {
			b->shader = trap_R_RegisterShaderNoMip( b->errorpic );
		}
	}

	if ( b->focuspic && !b->focusshader ) {
		b->focusshader = trap_R_RegisterShaderNoMip( b->focuspic );
	}

	x = (float)b->generic.x;
	y = (float)b->generic.y;
	w = (float)b->width;
	h = (float)b->height;

	if ( b->generic.flags & QMF_HIGHLIGHT ) {
		tex = b->focusshader;
	} else {
		tex = b->shader;
	}

	if ( b->generic.flags & QMF_GRAYED ) {
		if ( tex ) {
			trap_R_SetColor( colorMdGrey );
			UI_DrawHandlePic( x, y, w, h, tex );
			trap_R_SetColor( NULL );
		}
		return;
	}

	if ( ( b->generic.flags & QMF_PULSE ) ||
		( ( b->generic.flags & QMF_PULSEIFFOCUS ) && UI_CursorInRect( (int)x, (int)y, (int)w, (int)h ) ) ) {
		pulse = 3.0f * (float)sin( (double)( uis.realtime / 75 ) );
		UI_DrawHandlePic( x - pulse, y - pulse, w + 2.0f * pulse, h + 2.0f * pulse, tex );
	} else {
		UI_DrawHandlePic( x, y, w, h, tex );
	}
}

/*
=================
StartServer_CommonControls_Cache
=================
*/
void StartServer_CommonControls_Cache( void ) {
	trap_R_RegisterShaderNoMip( COMMON_BACK0 );
	trap_R_RegisterShaderNoMip( COMMON_BACK1 );
	trap_R_RegisterShaderNoMip( COMMON_FIGHT0 );
	trap_R_RegisterShaderNoMip( COMMON_FIGHT1 );
	trap_R_RegisterShaderNoMip( COMMON_SERVER0 );
	trap_R_RegisterShaderNoMip( COMMON_SERVER1 );
	trap_R_RegisterShaderNoMip( COMMON_MAPS0 );
	trap_R_RegisterShaderNoMip( COMMON_MAPS1 );
	trap_R_RegisterShaderNoMip( COMMON_BOTS0 );
	trap_R_RegisterShaderNoMip( COMMON_BOTS1 );
	trap_R_RegisterShaderNoMip( COMMON_FRAME_L );
	trap_R_RegisterShaderNoMip( COMMON_FRAME_R );
	trap_R_RegisterShaderNoMip( COMMON_EXCLUDED );
}

/*
=================
StartServer_CommonControls_Init
=================
*/
void StartServer_CommonControls_Init( menuframework_s *menu, commoncontrols_t *c, void (*callback)( void *ptr, int event ), int page ) {
	int y;

	StartServer_CommonControls_Cache();

	c->back.generic.type		= MTYPE_BITMAP;
	c->back.generic.name		= COMMON_BACK0;
	c->back.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->back.generic.callback	= callback;
	c->back.generic.id			= ID_SERVERCOMMON_BACK;
	c->back.generic.x			= 0;
	c->back.generic.y			= 416;
	c->back.width				= 128;
	c->back.height				= 64;
	c->back.focuspic			= COMMON_BACK1;

	c->fight.generic.type		= MTYPE_BITMAP;
	c->fight.generic.name		= COMMON_FIGHT0;
	c->fight.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->fight.generic.callback	= callback;
	c->fight.generic.id			= ID_SERVERCOMMON_FIGHT;
	c->fight.generic.x			= 512;
	c->fight.generic.y			= 416;
	c->fight.width				= 128;
	c->fight.height				= 64;
	c->fight.focuspic			= COMMON_FIGHT1;

	c->maps.generic.type		= MTYPE_BITMAP;
	c->maps.generic.name		= COMMON_MAPS0;
	c->maps.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->maps.generic.callback	= callback;
	c->maps.generic.id			= ID_SERVERCOMMON_MAPS;
	c->maps.generic.x			= 0;
	c->maps.generic.y			= 0;
	c->maps.width				= 128;
	c->maps.height				= 64;
	c->maps.focuspic			= COMMON_MAPS1;

	c->bots.generic.type		= MTYPE_BITMAP;
	c->bots.generic.name		= COMMON_BOTS0;
	c->bots.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->bots.generic.callback	= callback;
	c->bots.generic.id			= ID_SERVERCOMMON_BOTS;
	c->bots.generic.x			= 128;
	c->bots.generic.y			= 0;
	c->bots.width				= 128;
	c->bots.height				= 64;
	c->bots.focuspic			= COMMON_BOTS1;

	c->items.generic.type		= MTYPE_BITMAP;
	c->items.generic.name		= COMMON_ITEMS0;
	c->items.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->items.generic.callback	= callback;
	c->items.generic.id			= ID_SERVERCOMMON_ITEMS;
	c->items.generic.x			= 256;
	c->items.generic.y			= 0;
	c->items.width				= 128;
	c->items.height				= 64;
	c->items.focuspic			= COMMON_ITEMS1;

	c->server.generic.type		= MTYPE_BITMAP;
	c->server.generic.name		= COMMON_SERVER0;
	c->server.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	c->server.generic.callback	= callback;
	c->server.generic.id		= ID_SERVERCOMMON_SERVER;
	c->server.generic.x			= 384;
	c->server.generic.y			= 0;
	c->server.width				= 128;
	c->server.height			= 64;
	c->server.focuspic			= COMMON_SERVER1;

	y = ( 64 - PROP_HEIGHT * (int)UI_ProportionalSizeScale( UI_GIANTFONT ) ) / 2;

	c->inactivemaps.generic.type	= MTYPE_PTEXT;
	c->inactivemaps.generic.flags	= QMF_INACTIVE;
	c->inactivemaps.generic.x		= 64;
	c->inactivemaps.generic.y		= y;
	c->inactivemaps.string			= "Maps";
	c->inactivemaps.color			= color_red;
	c->inactivemaps.style			= UI_CENTER | UI_GIANTFONT;

	c->inactivebots.generic.type	= MTYPE_PTEXT;
	c->inactivebots.generic.flags	= QMF_INACTIVE;
	c->inactivebots.generic.x		= 192;
	c->inactivebots.generic.y		= y;
	c->inactivebots.string			= "Bots";
	c->inactivebots.color			= color_red;
	c->inactivebots.style			= UI_CENTER | UI_GIANTFONT;

	c->inactiveitems.generic.type	= MTYPE_PTEXT;
	c->inactiveitems.generic.flags	= QMF_INACTIVE;
	c->inactiveitems.generic.x		= 320;
	c->inactiveitems.generic.y		= y;
	c->inactiveitems.string			= "Items";
	c->inactiveitems.color			= color_red;
	c->inactiveitems.style			= UI_CENTER | UI_GIANTFONT;

	c->inactiveserver.generic.type	= MTYPE_PTEXT;
	c->inactiveserver.generic.flags	= QMF_INACTIVE;
	c->inactiveserver.generic.x		= 448;
	c->inactiveserver.generic.y		= y;
	c->inactiveserver.string		= "Server";
	c->inactiveserver.color			= color_red;
	c->inactiveserver.style			= UI_CENTER | UI_GIANTFONT;

	Menu_AddItem( menu, &c->back );
	Menu_AddItem( menu, &c->fight );

	switch ( page ) {
	case SERVERPAGE_BOTS:
		Menu_AddItem( menu, &c->server );
		Menu_AddItem( menu, &c->maps );
		Menu_AddItem( menu, &c->items );
		Menu_AddItem( menu, &c->inactivebots );
		break;
	case SERVERPAGE_MAPS:
		Menu_AddItem( menu, &c->server );
		Menu_AddItem( menu, &c->bots );
		Menu_AddItem( menu, &c->items );
		Menu_AddItem( menu, &c->inactivemaps );
		break;
	case SERVERPAGE_SERVER:
		Menu_AddItem( menu, &c->bots );
		Menu_AddItem( menu, &c->maps );
		Menu_AddItem( menu, &c->items );
		Menu_AddItem( menu, &c->inactiveserver );
		break;
	case SERVERPAGE_ITEMS:
		Menu_AddItem( menu, &c->bots );
		Menu_AddItem( menu, &c->maps );
		Menu_AddItem( menu, &c->server );
		Menu_AddItem( menu, &c->inactiveitems );
		break;
	}
}

/*
=================
StartServer_Cache
=================
*/
void StartServer_Cache( void ) {
	StartServer_CommonControls_Cache();
	StartServer_ServerPage_Cache();
	StartServer_MapPage_Cache();
	StartServer_BotPage_Cache();
}

/*
=================
ServerOptions_Cache
=================
*/
void ServerOptions_Cache( void ) {
}

/*
=================
StartServer_GetGameTypeIcon
=================
*/
const char *StartServer_GetGameTypeIcon( int gametype ) {
	if ( gametype == GT_CCTF ) {
		return gametype_icons[ gametype_remap2[gametype] ];
	}
	if ( gametype == GT_CTFS ) {
		return gametype_icons[ gametype_remap2[gametype] ];
	}
	if ( gametype < 0 || gametype > 6 ) {
		trap_Print( va( S_COLOR_RED "Unknown gametype icon: %i\n", gametype ) );
		return NULL;
	}
	return gametype_icons[ gametype_remap2[gametype] ];
}

/*
=================
StartServer_SetIconFromGameType
=================
*/
void StartServer_SetIconFromGameType( menubitmap_s *b, int type, qboolean custom ) {
	const char *icon;

	if ( !b ) {
		return;
	}

	if ( type < 0 ) {
		b->generic.name = NULL;
		b->shader = 0;
		return;
	}

	icon = StartServer_GetIconByIndex( type, custom );
	if ( icon != b->generic.name ) {
		b->generic.name = icon;
		b->shader = 0;
	}
}

/*
=================
StartServer_AddCustomMapType
=================
*/
static qboolean StartServer_AddCustomMapType( const char *name, const char *icon ) {
	char *bracketed;
	int i;

	bracketed = va( "[%s]", name );

	for ( i = 0; i < s_mapdata.num_maptypes; i++ ) {
		if ( !Q_stricmp( bracketed, s_mapdata.type_name[i] ) ) {
			return qfalse;
		}
	}

	if ( !Q_stricmp( bracketed, "[Index]" ) ) {
		return qfalse;
	}

	strcpy( s_mapdata.type_name[s_mapdata.num_maptypes], bracketed );
	strcpy( s_mapdata.type_icon[s_mapdata.num_maptypes], icon );
	s_mapdata.num_maptypes++;
	return qtrue;
}

/*
=================
StartServer_LoadCustomMapFile
=================
*/
static void StartServer_LoadCustomMapFile( const char *filename, qboolean usermaps ) {
	int groupLoaded[MAX_CUSTOM_MAPTYPES];
	int i;
	int start_idx, end_idx;
	fileHandle_t f;
	int len;
	qboolean inGroup, inIndex, indexDone;
	int curGroup;
	char *ptr;
	char *tok;
	char *end;
	char key[64];

	for ( i = 0; i < MAX_CUSTOM_MAPTYPES; i++ ) {
		groupLoaded[i] = 0;
	}

	if ( usermaps ) {
		start_idx = 2;
		end_idx = 3;
	} else {
		start_idx = 0;
		end_idx = 1;
	}

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		return;
	}

	if ( (unsigned)len >= MAPDATA_BUFFER_SIZE - 1 ) {
		Com_Printf( "UI_LoadCustomMapData: %s larger than buffer\n", filename );
		return;
	}

	trap_FS_Read( mapdata_buffer, len, f );
	trap_FS_FCloseFile( f );
	mapdata_buffer[len] = '\0';

	inGroup = qfalse;
	inIndex = qfalse;
	indexDone = qfalse;
	curGroup = -1;
	ptr = mapdata_buffer;

	while ( 1 ) {
		tok = COM_Parse( &ptr );
		if ( !ptr ) {
			break;
		}

		if ( tok[0] == '[' ) {
			if ( inGroup ) {
				s_mapdata.range[curGroup][end_idx] = s_mapdata.num_maps;
				groupLoaded[curGroup] = 1;
				inGroup = qfalse;
			}

			end = strchr( tok, ']' );
			if ( strchr( tok + 1, '[' ) || !end || end[1] != '\0' ) {
				Com_Printf( "(%s): has malformed group (%s)\n", filename, tok );
				break;
			}

			if ( inIndex ) {
				inIndex = qfalse;
				indexDone = qtrue;
			}

			if ( !inIndex && !indexDone ) {
				if ( Q_stricmp( tok, "[Index]" ) != 0 ) {
					Com_Printf( "(%s): must have %s group first\n", filename, "[Index]" );
					break;
				}
				inIndex = qtrue;
				continue;
			}

			curGroup = -1;
			for ( i = 0; i < MAX_CUSTOM_MAPTYPES; i++ ) {
				if ( !Q_stricmp( tok, s_mapdata.type_name[i] ) ) {
					curGroup = i;
					break;
				}
			}

			if ( curGroup == -1 || groupLoaded[curGroup] || !Q_stricmp( tok, "[Index]" ) ) {
				Com_Printf( "(%s): %s ignored\n", filename, tok );
				continue;
			}

			inGroup = qtrue;
			s_mapdata.range[curGroup][start_idx] = s_mapdata.num_maps;
			continue;
		} else if ( inIndex ) {
			end = strchr( tok, '=' );
			key[0] = '\0';
			if ( end ) {
				Q_strncpyz( key, tok, (int)( end - tok ) + 1 );
				if ( end[1] == '\0' ) {
					tok = COM_Parse( &ptr );
					if ( !ptr ) {
						break;
					}
				} else {
					tok = end + 1;
				}
			} else {
				Q_strncpyz( key, tok, sizeof( key ) );
				tok = COM_Parse( &ptr );
				if ( !ptr ) {
					break;
				}
				if ( tok[0] != '=' ) {
					Com_Printf( "(%s): (%s) requires = separator\n", filename, key );
					break;
				}
				if ( tok[1] == '\0' ) {
					tok = COM_Parse( &ptr );
					if ( !ptr ) {
						break;
					}
				} else {
					tok = tok + 1;
				}
			}

			if ( !StartServer_AddCustomMapType( key, tok ) ) {
				Com_Printf( "(%s): (%s) duplicated, ignored\n", filename, key );
			}
			continue;
		} else if ( inGroup ) {
			if ( (int)strlen( tok ) >= MAX_MAPNAME_LENGTH - 1 ) {
				Com_Printf( "(%s): mapname too long (%s)\n", filename, tok );
				break;
			}
			strcpy( s_mapdata.mapname[s_mapdata.num_maps++], tok );
		}
	}

	if ( curGroup != -1 ) {
		s_mapdata.range[curGroup][end_idx] = s_mapdata.num_maps;
	}
}

/*
=================
StartServer_MapSupportsBots
=================
*/
qboolean StartServer_MapSupportsBots( const char *mapname ) {
	int i;

	if ( s_mapdata.nobots_index < 0 ) {
		return qtrue;
	}

	for ( i = s_mapdata.range[s_mapdata.nobots_index][0]; i < s_mapdata.range[s_mapdata.nobots_index][1]; i++ ) {
		if ( !Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			return qfalse;
		}
	}

	return qtrue;
}

/*
=================
StartServer_AddMapPicType
=================
*/
static void StartServer_AddMapPicType( mappic_t *m, int typeIdx ) {
	int i;

	if ( m->num_types == MAX_CUSTOM_MAPTYPES ) {
		return;
	}

	for ( i = 0; i < m->num_types; i++ ) {
		if ( m->type[i] == typeIdx ) {
			return;
		}
	}

	m->type[m->num_types++] = typeIdx;
}

/*
=================
StartServer_InitMapPictureFromIndex
=================
*/
void StartServer_InitMapPictureFromIndex( mappic_t *m, int arenaNum ) {
	const char *info;
	char mapname[MAX_MAPNAME_LENGTH];
	int i, j, tmp;

	memset( m, 0, sizeof( mappic_t ) );

	if ( !customMapDataLoaded ) {
		StartServer_LoadCustomMapData();
	}

	info = UI_GetArenaInfoByNumber( arenaNum );
	m->gamebits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );
	Q_strncpyz( mapname, Info_ValueForKey( info, "map" ), sizeof( mapname ) );

	for ( i = 0; i < s_mapdata.num_maps; i++ ) {
		if ( Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			continue;
		}
		for ( j = 0; j < s_mapdata.num_maptypes; j++ ) {
			if ( ( i >= s_mapdata.range[j][0] && i < s_mapdata.range[j][1] ) ||
				( i >= s_mapdata.range[j][2] && i < s_mapdata.range[j][3] ) ) {
				StartServer_AddMapPicType( m, j );
				break;
			}
		}
	}

	for ( i = 0; i < m->num_types - 1; i++ ) {
		for ( j = i + 1; j < m->num_types; j++ ) {
			if ( m->type[j] < m->type[i] ) {
				tmp = m->type[i];
				m->type[i] = m->type[j];
				m->type[j] = tmp;
			}
		}
	}

	strcpy( m->mapname, mapname );
	trap_R_RegisterShaderNoMip( va( "levelshots/%s.tga", mapname ) );
}

/*
=================
StartServer_InitMapPicture
=================
*/
void StartServer_InitMapPicture( mappic_t *m, const char *mapname ) {
	int i, count;
	const char *info;

	if ( !mapname || !mapname[0] ) {
		return;
	}

	count = UI_GetNumArenas();
	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !Q_stricmp( Info_ValueForKey( info, "map" ), mapname ) ) {
			StartServer_InitMapPictureFromIndex( m, i );
			return;
		}
	}
}

/*
=================
StartServer_DrawMapPicture
=================
*/
void StartServer_DrawMapPicture( int x, int y, int w, int h, mappic_t *m, vec4_t color ) {
	qhandle_t shader;
	vec4_t iconColor = { 1.0f, 1.0f, 1.0f, 0.75f };
	vec4_t shadowColor = { 0.0f, 0.0f, 0.0f, 0.75f };
	int dx, dy, i, bit, mapicons;

	shader = trap_R_RegisterShaderNoMip( va( "levelshots/%s.tga", m->mapname ) );
	if ( !shader ) {
		shader = trap_R_RegisterShaderNoMip( "menu/art/unknownmap" );
	}

	if ( color ) {
		trap_R_SetColor( color );
	}
	UI_DrawHandlePic( (float)x, (float)y, (float)w, (float)h, shader );

	if ( color ) {
		iconColor[0] = color[0];
		iconColor[1] = color[1];
		iconColor[2] = color[2];
		iconColor[3] = 0.75f * color[3];
		shadowColor[3] = iconColor[3];
	}

	dx = 0;
	dy = 0;
	mapicons = uie_mapicons.integer;

	if ( mapicons == 0 ) {
		for ( i = 0; i < 6; i++ ) {
			bit = 1 << gametype_remap[i];
			if ( gametype_remap[i] == 0 ) {
				bit |= ( 1 << GT_SINGLE_PLAYER );
			}
			if ( m->gamebits & bit ) {
				shader = trap_R_RegisterShaderNoMip( gametype_icons[i] );
				if ( shader ) {
					dx += 20;
					if ( dx > w ) {
						dx = 20;
						dy += 20;
					}
					trap_R_SetColor( shadowColor );
					UI_DrawHandlePic( (float)( x + w - dx + 1 ), (float)( y + dy + 1 ), 20.0f, 20.0f, shader );
					trap_R_SetColor( iconColor );
					UI_DrawHandlePic( (float)( x + w - dx ), (float)( y + dy ), 20.0f, 20.0f, shader );
				}
			}
		}
	}

	if ( mapicons != 2 ) {
		for ( i = 0; i < m->num_types; i++ ) {
			shader = trap_R_RegisterShaderNoMip( s_mapdata.type_icon[m->type[i]] );
			if ( shader ) {
				dx += 20;
				if ( dx > w ) {
					dx = 20;
					dy += 20;
				}
				trap_R_SetColor( shadowColor );
				UI_DrawHandlePic( (float)( x + w - dx + 1 ), (float)( y + dy + 1 ), 20.0f, 20.0f, shader );
				trap_R_SetColor( iconColor );
				UI_DrawHandlePic( (float)( x + w - dx ), (float)( y + dy ), 20.0f, 20.0f, shader );
			}
		}
	}

	trap_R_SetColor( NULL );
}

/*
=================
StartServer_LoadNoBotsMaps
=================
*/
static void StartServer_LoadNoBotsMaps( void ) {
	int idx, i, count, len;
	const char *info;
	char mapname[MAX_MAPNAME_LENGTH];
	fileHandle_t f;

	StartServer_AddCustomMapType( "NoBots", "uie_icons/noammo" );
	idx = s_mapdata.num_maptypes - 1;
	s_mapdata.nobots_index = idx;
	s_mapdata.range[idx][0] = s_mapdata.num_maps;

	count = UI_GetNumArenas();
	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !info ) {
			continue;
		}
		Q_strncpyz( mapname, Info_ValueForKey( info, "map" ), sizeof( mapname ) );
		len = trap_FS_FOpenFile( va( "maps/%s.aas", mapname ), &f, FS_READ );
		if ( len >= 0 ) {
			trap_FS_FCloseFile( f );
		} else {
			strcpy( s_mapdata.mapname[s_mapdata.num_maps++], mapname );
		}
	}

	s_mapdata.range[idx][1] = s_mapdata.num_maps;
}

/*
=================
StartServer_LoadCustomMapData
=================
*/
void StartServer_LoadCustomMapData( void ) {
	int i;

	if ( customMapDataLoaded ) {
		return;
	}

	memset( &s_mapdata, 0, sizeof( s_mapdata ) );
	s_mapdata.nobots_index = -1;

	StartServer_LoadNoBotsMaps();
	StartServer_LoadCustomMapFile( "mapdata.txt", qfalse );
	StartServer_LoadCustomMapFile( "usermaps.txt", qtrue );

	for ( i = 0; i < s_mapdata.num_maptypes; i++ ) {
		mapfilter_items[3 + i] = s_mapdata.type_name[i];
		randommaptype_items[5 + i] = s_mapdata.type_name[i];
	}
	mapfilter_items[3 + i] = NULL;
	randommaptype_items[5 + i] = NULL;

	customMapDataLoaded = qtrue;
}

/*
=================
StartServer_NumCustomMapTypes
=================
*/
int StartServer_NumCustomMapTypes( void ) {
	if ( !customMapDataLoaded ) {
		StartServer_LoadCustomMapData();
	}
	return s_mapdata.num_maptypes;
}

/*
=================
StartServer_GetIconByIndex
=================
*/
const char *StartServer_GetIconByIndex( int index, qboolean custom ) {
	if ( !customMapDataLoaded ) {
		StartServer_LoadCustomMapData();
	}

	if ( custom ) {
		if ( index < 0 || index >= s_mapdata.num_maptypes ) {
			return NULL;
		}
		return s_mapdata.type_icon[index];
	}

	return StartServer_GetGameTypeIcon( index );
}

/*
=================
StartServer_IsCustomMapType
=================
*/
qboolean StartServer_IsCustomMapType( const char *mapname, int typeIndex ) {
	int i;

	if ( !customMapDataLoaded ) {
		StartServer_LoadCustomMapData();
	}

	if ( typeIndex < 0 || typeIndex >= s_mapdata.num_maptypes ) {
		return qfalse;
	}

	for ( i = s_mapdata.range[typeIndex][0]; i < s_mapdata.range[typeIndex][1]; i++ ) {
		if ( !Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			return qtrue;
		}
	}

	for ( i = s_mapdata.range[typeIndex][2]; i < s_mapdata.range[typeIndex][3]; i++ ) {
		if ( !Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
StartServer_InitDisableItems
=================
*/
void StartServer_InitDisableItems( qboolean registerCvars ) {
	int i;
	char *name;

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		name = va( "disable_%s", serveritemlist[i].mapitem );
		if ( registerCvars ) {
			trap_Cvar_Register( NULL, name, "0", 0 );
		} else {
			trap_Cvar_Set( name, "0" );
		}
	}
}

/*
=================
StartServer_CanFight
=================
*/
qboolean StartServer_CanFight( void ) {
	if ( StartServer_IsRandomMapList( s_scriptdata.map.listSource ) ) {
		return ( s_scriptdata.map.SourceCount != 0 ) ? qtrue : qfalse;
	}
	return ( s_scriptdata.map.num_maps != 0 ) ? qtrue : qfalse;
}

/*
=================
StartServer_SaveListToCvar
=================
*/
static void StartServer_SaveListToCvar( const char *cvar, char *(*get)( int ), int count, int step, char delim ) {
	char buf[MAX_STRING_CHARS];
	int i, pos;
	char *s;

	if ( step * count >= MAX_STRING_CHARS ) {
		trap_Error( "size*step >= MAX_STRING_CHARS" );
	}

	pos = 0;
	for ( i = 0; i < count; i++ ) {
		s = get( i );
		Q_strncpyz( buf + pos, s, step );
		pos += strlen( s );
		buf[pos++] = delim;
	}
	buf[pos] = '\0';

	trap_Cvar_Set( cvar, buf );
}

/*
=================
StartServer_LoadListFromCvar
=================
*/
static void StartServer_LoadListFromCvar( const char *cvar, char *(*get)( int ), int count, int step, char delim ) {
	char buf[MAX_STRING_CHARS];
	int pos, len, i;

	Q_strncpyz( buf, UI_Cvar_VariableString( cvar ), sizeof( buf ) );

	len = strlen( buf );
	for ( pos = 0; pos < len; pos++ ) {
		if ( buf[pos] == delim ) {
			buf[pos] = '\0';
		}
	}

	pos = 0;
	i = 0;
	while ( pos < len && i < count ) {
		Q_strncpyz( get( i ), &buf[pos], step );
		pos += strlen( &buf[pos] ) + 1;
		i++;
	}

	while ( i < count ) {
		memset( get( i ), 0, step );
		i++;
	}
}

/*
=================
StartServer_IsIdMap
=================
*/
qboolean StartServer_IsIdMap( const char *mapname ) {
	int i;

	for ( i = 0; idmap_list[i]; i++ ) {
		if ( !Q_stricmp( mapname, idmap_list[i] ) ) {
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
StartServer_IsRandomMapList
=================
*/
qboolean StartServer_IsRandomMapList( int type ) {
	return ( type == MAP_MS_RANDOM || type == MAP_MS_RANDOMEXCLUDE ) ? qtrue : qfalse;
}

/*
=================
StartServer_MapPageCount
=================
*/
int StartServer_MapPageCount( void ) {
	int p;

	p = s_scriptdata.map.num_maps / MAPS_PER_PAGE + 1;
	if ( p > MAX_MAP_PAGES ) {
		p = MAX_MAP_PAGES;
	}
	return p;
}

/*
=================
StartServer_RangeClipMapIndex
=================
*/
int StartServer_RangeClipMapIndex( int index ) {
	if ( index < 0 ) {
		return 0;
	}
	if ( index > s_scriptdata.map.num_maps ) {
		index = s_scriptdata.map.num_maps;
	}
	if ( index == MAX_MAPS_LIST ) {
		return MAX_MAPS_LIST - 1;
	}
	return index;
}

static char *StartServer_GetMapShortName( int index ) {
	return s_scriptdata.map.data[index].shortName;
}

static char *StartServer_GetMapFragLimit( int index ) {
	return s_scriptdata.map.data[index].fragLimit;
}

static char *StartServer_GetMapTimeLimit( int index ) {
	return s_scriptdata.map.data[index].timeLimit;
}

/*
=================
StartServer_LoadMapList
=================
*/
void StartServer_LoadMapList( void ) {
	const char *suffix;
	const char *base;

	suffix = ( s_scriptdata.map.listSource == MAP_MS_RANDOMEXCLUDE ) ? "maplistexclude" : "maplist";
	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	StartServer_LoadListFromCvar( va( (char *)base, suffix ), StartServer_GetMapShortName, MAX_MAPS_LIST, MAX_MAPNAME_LENGTH, ';' );
}

/*
=================
StartServer_SwapMaps
=================
*/
qboolean StartServer_SwapMaps( int a, int b ) {
	static mapinfo_t tmp;

	if ( a < 0 || b < 0 || a == b || a >= s_scriptdata.map.num_maps || b >= s_scriptdata.map.num_maps ) {
		return qfalse;
	}

	memcpy( &tmp, &s_scriptdata.map.data[a], sizeof( mapinfo_t ) );
	memcpy( &s_scriptdata.map.data[a], &s_scriptdata.map.data[b], sizeof( mapinfo_t ) );
	memcpy( &s_scriptdata.map.data[b], &tmp, sizeof( mapinfo_t ) );
	return qtrue;
}

/*
=================
StartServer_StoreMap
=================
*/
void StartServer_StoreMap( int index, int arenaNum ) {
	const char *info;
	char *val;

	index = StartServer_RangeClipMapIndex( index );
	info = UI_GetArenaInfoByNumber( arenaNum );

	val = Info_ValueForKey( info, "map" );
	Q_strncpyz( s_scriptdata.map.data[index].shortName, val, strlen( val ) + 1 );

	val = Info_ValueForKey( info, "longname" );
	if ( !val[0] ) {
		val = s_scriptdata.map.data[index].shortName;
	}
	Q_strncpyz( s_scriptdata.map.data[index].longName, val, strlen( val ) + 1 );

	if ( index == s_scriptdata.map.num_maps ) {
		s_scriptdata.map.num_maps++;
		Q_strncpyz( s_scriptdata.map.data[index].fragLimit, va( "%i", s_scriptdata.map.fragLimit ), MAX_LIMIT_LENGTH );
		Q_strncpyz( s_scriptdata.map.data[index].timeLimit, va( "%i", s_scriptdata.map.timeLimit ), MAX_LIMIT_LENGTH );
	}
}

/*
=================
StartServer_InsertMap
=================
*/
void StartServer_InsertMap( int index, int arenaNum ) {
	int last, i;

	if ( index > MAX_MAPS_LIST - 1 ) {
		return;
	}

	index = StartServer_RangeClipMapIndex( index );
	last = s_scriptdata.map.num_maps - 1;
	if ( last == MAX_MAPS_LIST - 1 ) {
		last--;
	} else {
		s_scriptdata.map.num_maps++;
	}

	for ( i = last; i >= index; i-- ) {
		memcpy( &s_scriptdata.map.data[i + 1], &s_scriptdata.map.data[i], sizeof( mapinfo_t ) );
	}

	StartServer_StoreMap( index, arenaNum );
	Q_strncpyz( s_scriptdata.map.data[index].fragLimit, va( "%i", s_scriptdata.map.fragLimit ), MAX_LIMIT_LENGTH );
	Q_strncpyz( s_scriptdata.map.data[index].timeLimit, va( "%i", s_scriptdata.map.timeLimit ), MAX_LIMIT_LENGTH );
}

/*
=================
StartServer_DeleteMap
=================
*/
void StartServer_DeleteMap( int index ) {
	int i;

	if ( index < 0 || index >= MAX_MAPS_LIST ) {
		return;
	}

	for ( i = index; i < MAX_MAPS_LIST - 1; i++ ) {
		memcpy( &s_scriptdata.map.data[i], &s_scriptdata.map.data[i + 1], sizeof( mapinfo_t ) );
	}
	memset( &s_scriptdata.map.data[MAX_MAPS_LIST - 1], 0, sizeof( mapinfo_t ) );

	if ( index < s_scriptdata.map.num_maps ) {
		s_scriptdata.map.num_maps--;
	}
}

/*
=================
StartServer_RefreshMapNames
=================
*/
void StartServer_RefreshMapNames( void ) {
	int i;
	const char *info;

	i = 0;
	while ( i < MAX_MAPS_LIST && s_scriptdata.map.data[i].shortName[0] ) {
		info = UI_GetArenaInfoByMap( s_scriptdata.map.data[i].shortName );
		if ( !info ) {
			StartServer_DeleteMap( i );
			continue;
		}
		Q_strncpyz( s_scriptdata.map.data[i].longName, Info_ValueForKey( info, "longname" ), MAX_MAPLONGNAME_LENGTH );
		i++;
	}
	s_scriptdata.map.num_maps = i;
}

/*
=================
StartServer_GetArenaFragLimit
=================
*/
static const char *StartServer_GetArenaFragLimit( int index ) {
	const char *info;
	char *val;

	info = UI_GetArenaInfoByMap( s_scriptdata.map.data[index].shortName );
	if ( info ) {
		val = Info_ValueForKey( info, "fraglimit" );
		if ( val[0] ) {
			Q_strncpyz( ss_arenaFragBuf, val, sizeof( ss_arenaFragBuf ) );
			return ss_arenaFragBuf;
		}
	}

	Q_strncpyz( ss_arenaFragBuf, va( "%i", s_scriptdata.map.fragLimit ), sizeof( ss_arenaFragBuf ) );
	return ss_arenaFragBuf;
}

/*
=================
StartServer_MapDoAction
=================
*/
void StartServer_MapDoAction( int action, int target, int page, int selected ) {
	int pageStart;
	int start, end, i;
	char *fragStr;
	char *timeStr;

	pageStart = page * MAPS_PER_PAGE;

	if ( action == 4 ) {
		while ( s_scriptdata.map.num_maps > 0 ) {
			StartServer_DeleteMap( 0 );
		}
		return;
	}

	if ( action == 5 ) {
		for ( i = 0; i < MAPS_PER_PAGE; i++ ) {
			StartServer_DeleteMap( pageStart );
		}
		return;
	}

	if ( target == 0 ) {
		if ( selected < 0 ) {
			return;
		}
		start = pageStart + selected;
		end = start + 1;
	} else if ( target == 1 ) {
		start = pageStart;
		end = pageStart + MAPS_PER_PAGE;
	} else if ( target == 2 ) {
		start = 0;
		end = s_scriptdata.map.num_maps;
	} else {
		return;
	}

	if ( action == 0 ) {
		for ( i = start; i < end; i++ ) {
			Q_strncpyz( s_scriptdata.map.data[i].fragLimit, StartServer_GetArenaFragLimit( i ), MAX_LIMIT_LENGTH );
		}
		return;
	}

	fragStr = va( "%i", s_scriptdata.map.fragLimit );
	timeStr = va( "%i", s_scriptdata.map.timeLimit );

	for ( i = start; i < end; i++ ) {
		if ( action != 2 ) {
			Q_strncpyz( s_scriptdata.map.data[i].timeLimit, timeStr, MAX_LIMIT_LENGTH );
		}
		if ( action != 1 ) {
			Q_strncpyz( s_scriptdata.map.data[i].fragLimit, fragStr, MAX_LIMIT_LENGTH );
		}
	}
}

/*
=================
StartServer_CountMapsByType
=================
*/
void StartServer_CountMapsByType( void ) {
	int i, j, count, gt, bit, bits;
	const char *info;
	char *mapname;
	qboolean isId;

	memset( s_scriptdata.map.type_count, 0, sizeof( s_scriptdata.map.type_count ) );

	count = UI_GetNumArenas();
	for ( i = 0; i < count; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		mapname = Info_ValueForKey( info, "map" );
		if ( !mapname[0] ) {
			continue;
		}

		isId = StartServer_IsIdMap( mapname );
		bits = UIE_GametypeBits( Info_ValueForKey( info, "type" ) );

		for ( j = 0; j < 6; j++ ) {
			gt = gametype_remap[j];
			bit = ( 1 << gt );
			if ( gt == 0 ) {
				bit |= ( 1 << GT_SINGLE_PLAYER );
			}
			if ( bits & bit ) {
				s_scriptdata.map.type_count[ gametype_remap2[gt] ][ isId ? 0 : 1 ]++;
			}
		}
	}
}

/*
=================
StartServer_SaveMapList
=================
*/
void StartServer_SaveMapList( void ) {
	const char *suffix;
	const char *base;

	suffix = ( s_scriptdata.map.listSource == MAP_MS_RANDOMEXCLUDE ) ? "maplistexclude" : "maplist";
	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	StartServer_SaveListToCvar( va( (char *)base, suffix ), StartServer_GetMapShortName, MAX_MAPS_LIST, MAX_MAPNAME_LENGTH, ';' );
}

/*
=================
StartServer_LoadMapData
=================
*/
static void StartServer_LoadMapData( void ) {
	const char *base;
	const char *fragCvar;
	const char *fragTypeCvar;
	char buf[64];
	int i, numCustom;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	fragCvar = "customfraglimits";
	fragTypeCvar = "fragtype";

	switch ( s_scriptdata.gametype ) {
	case GT_TOURNAMENT:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_tourney_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_tourney_timelimit" ) );
		break;
	case GT_TEAM:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_team_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_team_timelimit" ) );
		break;
	case GT_CTF:
	case GT_CCTF:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 100, trap_Cvar_VariableValue( "ui_ctf_capturelimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ctf_timelimit" ) );
		fragCvar = "customcapturelimits";
		fragTypeCvar = "capturetype";
		break;
	case GT_CTFS:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 100, trap_Cvar_VariableValue( "ui_ctfs_pointlimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ctfs_timelimit" ) );
		break;
	case GT_FFA:
	default:
		s_scriptdata.map.fragLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ffa_fraglimit" ) );
		s_scriptdata.map.timeLimit = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "ui_ffa_timelimit" ) );
		break;
	}

	StartServer_LoadListFromCvar( va( (char *)base, fragCvar ), StartServer_GetMapFragLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );
	StartServer_LoadListFromCvar( va( (char *)base, "customtimelimits" ), StartServer_GetMapTimeLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );

	s_scriptdata.map.fragLimitType = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( va( (char *)base, fragTypeCvar ) ) );
	s_scriptdata.map.timeLimitType = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( va( (char *)base, "timetype" ) ) );
	s_scriptdata.map.Repeat = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "MapRepeat" ) ) );
	s_scriptdata.map.listSource = (int)Com_Clamp( 0, 3, trap_Cvar_VariableValue( va( (char *)base, "MapSource" ) ) );

	StartServer_LoadMapList();

	s_scriptdata.map.Repeat = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "MapRepeat" ) ) );
	s_scriptdata.map.SourceCount = (int)Com_Clamp( 2, 99, trap_Cvar_VariableValue( va( (char *)base, "RandomMapCount" ) ) );

	Q_strncpyz( buf, UI_Cvar_VariableString( va( (char *)base, "RandomMapType" ) ), sizeof( buf ) );
	s_scriptdata.map.SourceType = (int)Com_Clamp( 0, 4, (float)atoi( buf ) );
	numCustom = StartServer_NumCustomMapTypes();
	for ( i = 0; i < numCustom; i++ ) {
		if ( !Q_stricmp( buf, randommaptype_items[5 + i] ) ) {
			s_scriptdata.map.SourceType = 5 + i;
			break;
		}
	}

	StartServer_RefreshMapNames();
}

/*
=================
StartServer_SaveMapData
=================
*/
static void StartServer_SaveMapData( void ) {
	const char *base;
	const char *fragCvar;
	const char *fragTypeCvar;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	fragCvar = "customfraglimits";
	fragTypeCvar = "fragtype";

	switch ( s_scriptdata.gametype ) {
	case GT_TOURNAMENT:
		trap_Cvar_SetValue( "ui_tourney_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_tourney_timelimit", s_scriptdata.map.timeLimit );
		break;
	case GT_TEAM:
		trap_Cvar_SetValue( "ui_team_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_team_timelimit", s_scriptdata.map.timeLimit );
		break;
	case GT_CTF:
		trap_Cvar_SetValue( "ui_ctf_capturelimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_ctf_timelimit", s_scriptdata.map.timeLimit );
		fragCvar = "customcapturelimits";
		fragTypeCvar = "capturetype";
		break;
	case GT_FFA:
	default:
		trap_Cvar_SetValue( "ui_ffa_fraglimit", s_scriptdata.map.fragLimit );
		trap_Cvar_SetValue( "ui_ffa_timelimit", s_scriptdata.map.timeLimit );
		break;
	}

	StartServer_SaveListToCvar( va( (char *)base, fragCvar ), StartServer_GetMapFragLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );
	StartServer_SaveListToCvar( va( (char *)base, "customtimelimits" ), StartServer_GetMapTimeLimit, MAX_MAPS_LIST, MAX_LIMIT_LENGTH, ';' );

	trap_Cvar_SetValue( va( (char *)base, fragTypeCvar ), s_scriptdata.map.fragLimitType );
	trap_Cvar_SetValue( va( (char *)base, "timetype" ), s_scriptdata.map.timeLimitType );
	trap_Cvar_SetValue( va( (char *)base, "MapRepeat" ), s_scriptdata.map.Repeat );
	trap_Cvar_SetValue( va( (char *)base, "MapSource" ), s_scriptdata.map.listSource );

	StartServer_SaveMapList();

	trap_Cvar_SetValue( va( (char *)base, "RandomMapCount" ), s_scriptdata.map.SourceCount );
	if ( s_scriptdata.map.SourceType < 5 ) {
		trap_Cvar_SetValue( va( (char *)base, "RandomMapType" ), s_scriptdata.map.SourceType );
	} else {
		trap_Cvar_Set( va( (char *)base, "RandomMapType" ), randommaptype_items[s_scriptdata.map.SourceType] );
	}
}

/*
=================
StartServer_IsBotArenaScript
=================
*/
qboolean StartServer_IsBotArenaScript( int type ) {
	return ( type == BOTTYPE_RANDOMARENASCRIPT || type == BOTTYPE_ARENASCRIPT ) ? qtrue : qfalse;
}

/*
=================
StartServer_IsRandomBotExclude
=================
*/
qboolean StartServer_IsRandomBotExclude( int type ) {
	return ( type == BOTTYPE_RANDOMEXCLUDE || type == BOTTYPE_RANDOMARENASCRIPT ) ? qtrue : qfalse;
}

/*
=================
StartServer_IsRandomBotList
=================
*/
qboolean StartServer_IsRandomBotList( int type ) {
	return ( type == BOTTYPE_RANDOM || type == BOTTYPE_RANDOMEXCLUDE || type == BOTTYPE_RANDOMARENASCRIPT ) ? qtrue : qfalse;
}

/*
=================
StartServer_DecodeBotSkill
=================
*/
static void StartServer_DecodeBotSkill( botskill_t *s, int val ) {
	val = (int)Com_Clamp( 0, 999, (float)val );
	s->value = (int)Com_Clamp( 0, 4, (float)( ( val / 100 ) % 10 ) );
	s->low = (int)Com_Clamp( 0, 4, (float)( ( val / 10 ) % 10 ) );
	s->high = (int)Com_Clamp( 0, 4, (float)( val % 10 ) );
}

/*
=================
StartServer_SetBotSkillRangeType
=================
*/
void StartServer_SetBotSkillRangeType( int skillType ) {
	qboolean isRange;
	int i;

	if ( ( StartServer_IsRandomBotList( s_scriptdata.bot.typeSelect ) ||
		StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) && skillType >= BOTSKILL_CUSTOMSINGLE ) {
		skillType = BOTSKILL_SAME;
	}

	s_scriptdata.bot.skillType = skillType;
	isRange = ( skillType == BOTSKILL_SAME || skillType == BOTSKILL_CUSTOMSINGLE ) ? qfalse : qtrue;

	s_scriptdata.bot.globalSkill.range = isRange;
	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		s_scriptdata.bot.skill[i].range = isRange;
	}
}

static char *StartServer_GetBotName( int index ) {
	return s_scriptdata.bot.name[index];
}

static char *StartServer_GetBotTmp( int index ) {
	return ss_botTmpBuf[index];
}

/*
=================
StartServer_BotOnSelectionList
=================
*/
qboolean StartServer_BotOnSelectionList( const char *name ) {
	int i;

	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_BOT && !Q_stricmp( name, s_scriptdata.bot.name[i] ) ) {
			return qtrue;
		}
	}
	return qfalse;
}

/*
=================
StartServer_DeleteBotSlot
=================
*/
qboolean StartServer_DeleteBotSlot( int index ) {
	int count, i;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return qfalse;
	}

	count = ( PLAYER_SLOTS - 1 ) - index;
	if ( s_scriptdata.gametype >= GT_TEAM && !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) && index < PLAYER_SLOTS_PERCOL ) {
		count -= PLAYER_SLOTS_PERCOL;
	}

	for ( i = index; i < index + count; i++ ) {
		memcpy( s_scriptdata.bot.name[i], s_scriptdata.bot.name[i + 1], MAX_BOTNAME_LENGTH );
		memcpy( &s_scriptdata.bot.skill[i], &s_scriptdata.bot.skill[i + 1], sizeof( botskill_t ) );
		s_scriptdata.bot.slotType[i] = s_scriptdata.bot.slotType[i + 1];
	}

	memset( s_scriptdata.bot.name[index + count], 0, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.skill[index + count].value = 0;
	s_scriptdata.bot.skill[index + count].low = 0;
	s_scriptdata.bot.skill[index + count].high = 0;
	s_scriptdata.bot.slotType[index + count] = SLOTTYPE_EMPTY;

	return qtrue;
}

/*
=================
StartServer_InsertBotSlot
=================
*/
qboolean StartServer_InsertBotSlot( int index ) {
	int count, i;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return qfalse;
	}

	count = ( PLAYER_SLOTS - 1 ) - index;
	if ( s_scriptdata.gametype >= GT_TEAM && index < PLAYER_SLOTS_PERCOL ) {
		count -= PLAYER_SLOTS_PERCOL;
	}

	for ( i = index + count; i > index; i-- ) {
		memcpy( s_scriptdata.bot.name[i], s_scriptdata.bot.name[i - 1], MAX_BOTNAME_LENGTH );
		memcpy( &s_scriptdata.bot.skill[i], &s_scriptdata.bot.skill[i - 1], sizeof( botskill_t ) );
		s_scriptdata.bot.slotType[i] = s_scriptdata.bot.slotType[i - 1];
	}

	memset( s_scriptdata.bot.name[index], 0, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.skill[index].value = 0;
	s_scriptdata.bot.skill[index].low = 0;
	s_scriptdata.bot.skill[index].high = 0;
	s_scriptdata.bot.slotType[index] = SLOTTYPE_EMPTY;

	return qtrue;
}

/*
=================
StartServer_SetNamedBot
=================
*/
void StartServer_SetNamedBot( int index, const char *name ) {
	if ( index < 0 || index >= PLAYER_SLOTS || !name ) {
		return;
	}

	if ( s_scriptdata.bot.name[index][0] == '\0' ) {
		memcpy( &s_scriptdata.bot.skill[index], &s_scriptdata.bot.globalSkill, sizeof( botskill_t ) );
	}

	Q_strncpyz( s_scriptdata.bot.name[index], name, MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.slotType[index] = SLOTTYPE_BOT;
}

/*
=================
StartServer_InsertNamedBot
=================
*/
void StartServer_InsertNamedBot( int index, const char *name ) {
	if ( index < 0 || index >= PLAYER_SLOTS || !name ) {
		return;
	}

	StartServer_InsertBotSlot( index );
	StartServer_SetNamedBot( index, name );
}

/*
=================
StartServer_SlotTeam
=================
*/
int StartServer_SlotTeam( int index ) {
	if ( index < 0 ) {
		return SLOTTEAM_INVALID;
	}

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		if ( index < PLAYER_SLOTS_PERCOL ) {
			return SLOTTEAM_ONE;
		}
		if ( index < PLAYER_SLOTS ) {
			return SLOTTEAM_TWO;
		}
		return SLOTTEAM_INVALID;
	}

	if ( index < PLAYER_SLOTS ) {
		return SLOTTEAM_NORMAL;
	}
	return SLOTTEAM_INVALID;
}

/*
=================
StartServer_MoveBotToOtherTeam
=================
*/
void StartServer_MoveBotToOtherTeam( int index ) {
	int start, end, i, target;

	if ( index < 0 || index >= PLAYER_SLOTS ) {
		return;
	}
	if ( s_scriptdata.bot.slotType[index] != SLOTTYPE_BOT ) {
		return;
	}

	if ( index < PLAYER_SLOTS_PERCOL ) {
		start = PLAYER_SLOTS_PERCOL;
		end = PLAYER_SLOTS;
	} else {
		start = 0;
		end = PLAYER_SLOTS_PERCOL;
	}

	target = -1;
	for ( i = start; i < end; i++ ) {
		if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_EMPTY ) {
			target = i;
			break;
		}
	}

	if ( target == -1 ) {
		for ( i = start; i < end; i++ ) {
			if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_OPEN ) {
				target = i;
				break;
			}
		}
	}

	if ( target == -1 ) {
		return;
	}

	Q_strncpyz( s_scriptdata.bot.name[target], s_scriptdata.bot.name[index], MAX_BOTNAME_LENGTH );
	s_scriptdata.bot.slotType[target] = s_scriptdata.bot.slotType[index];
	s_scriptdata.bot.skill[target].value = s_scriptdata.bot.skill[index].value;
	s_scriptdata.bot.skill[target].high = s_scriptdata.bot.skill[index].high;
	s_scriptdata.bot.skill[target].low = s_scriptdata.bot.skill[index].low;

	StartServer_DeleteBotSlot( index );
}

/*
=================
StartServer_SetBotDrawName
=================
*/
void StartServer_SetBotDrawName( int index, qboolean draw ) {
	s_scriptdata.bot.drawName[index] = draw;
}

/*
=================
StartServer_BotDoAction
=================
*/
void StartServer_BotDoAction( int action, int selected ) {
	int i, pass, passes, start, len, openCount, kept;

	switch ( action ) {
	case 0:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_BOT || s_scriptdata.bot.slotType[i] == SLOTTYPE_OPEN ) {
				s_scriptdata.bot.slotType[i] = SLOTTYPE_EMPTY;
				s_scriptdata.bot.drawName[i] = qfalse;
				memset( s_scriptdata.bot.name[i], 0, MAX_BOTNAME_LENGTH );
			}
		}
		break;
	case 1:
		if ( selected >= 0 ) {
			s_scriptdata.bot.skill[selected].value = s_scriptdata.bot.globalSkill.value;
		}
		break;
	case 2:
		if ( selected >= 0 ) {
			s_scriptdata.bot.skill[selected].low = s_scriptdata.bot.globalSkill.low;
			s_scriptdata.bot.skill[selected].high = s_scriptdata.bot.globalSkill.high;
		}
		break;
	case 3:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.skill[i].value = s_scriptdata.bot.globalSkill.value;
		}
		break;
	case 4:
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.skill[i].low = s_scriptdata.bot.globalSkill.low;
			s_scriptdata.bot.skill[i].high = s_scriptdata.bot.globalSkill.high;
		}
		break;
	case 5:
		if ( s_scriptdata.gametype >= GT_TEAM && !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
			passes = 2;
			len = PLAYER_SLOTS_PERCOL;
		} else {
			passes = 1;
			len = PLAYER_SLOTS;
		}

		for ( pass = 0; pass < passes; pass++ ) {
			start = pass * len;
			openCount = 0;
			kept = 0;
			for ( i = 0; i < len; i++ ) {
				int idx = start + kept;
				if ( s_scriptdata.bot.slotType[idx] == SLOTTYPE_HUMAN || s_scriptdata.bot.slotType[idx] == SLOTTYPE_BOT ) {
					kept++;
				} else {
					if ( s_scriptdata.bot.slotType[idx] == SLOTTYPE_OPEN ) {
						openCount++;
					}
					StartServer_DeleteBotSlot( idx );
				}
			}
			for ( i = 0; i < openCount && kept + i < len; i++ ) {
				s_scriptdata.bot.slotType[start + kept + i] = SLOTTYPE_OPEN;
			}
		}
		break;
	}
}

/*
=================
StartServer_ValidateBotSlotCount
=================
*/
void StartServer_ValidateBotSlotCount( int bots, int open ) {
	bots = (int)Com_Clamp( 0, 63, (float)bots );
	open = (int)Com_Clamp( 0, 63, (float)open );
	if ( bots + open > 63 ) {
		open = 63 - bots;
	}
	s_scriptdata.bot.numberBots = bots;
	s_scriptdata.bot.numberOpen = open;
}

/*
=================
StartServer_CheckBotSelectionType
=================
*/
static void StartServer_CheckBotSelectionType( void ) {
	if ( s_scriptdata.gametype >= GT_TEAM && StartServer_IsBotArenaScript( s_scriptdata.bot.typeSelect ) ) {
		s_scriptdata.bot.typeSelect = BOTTYPE_SELECT;
	}
}

/*
=================
StartServer_LoadBotNameList
=================
*/
void StartServer_LoadBotNameList( int typeSelect ) {
	const char *base;
	int i;

	s_scriptdata.bot.typeSelect = typeSelect;
	memset( s_scriptdata.bot.name, 0, sizeof( s_scriptdata.bot.name ) );
	for ( i = 0; i < PLAYER_SLOTS; i++ ) {
		s_scriptdata.bot.slotType[i] = SLOTTYPE_EMPTY;
		StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], 0 );
	}

	StartServer_CheckBotSelectionType();

	if ( s_scriptdata.bot.typeSelect == BOTTYPE_ARENASCRIPT ) {
		return;
	}

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	if ( StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		StartServer_LoadListFromCvar( va( (char *)base, "botexclude" ), StartServer_GetBotName, PLAYER_SLOTS, MAX_BOTNAME_LENGTH, ';' );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.slotType[i] = s_scriptdata.bot.name[i][0] ? SLOTTYPE_BOT : SLOTTYPE_EMPTY;
			StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], 0 );
		}
	} else {
		StartServer_LoadListFromCvar( va( (char *)base, "botname" ), StartServer_GetBotName, PLAYER_SLOTS, MAX_BOTNAME_LENGTH, ';' );

		StartServer_LoadListFromCvar( va( (char *)base, "slottype" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			s_scriptdata.bot.slotType[i] = (int)Com_Clamp( 0, 4, (float)atoi( ss_botTmpBuf[i] ) );
		}

		StartServer_LoadListFromCvar( va( (char *)base, "botskill" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			StartServer_DecodeBotSkill( &s_scriptdata.bot.skill[i], atoi( ss_botTmpBuf[i] ) );
		}

		if ( s_scriptdata.bot.joinAs == 0 ) {
			s_scriptdata.bot.slotType[0] = SLOTTYPE_HUMAN;
		}
		for ( i = 1; i < PLAYER_SLOTS; i++ ) {
			if ( s_scriptdata.bot.slotType[i] == SLOTTYPE_HUMAN ) {
				s_scriptdata.bot.slotType[i] = SLOTTYPE_OPEN;
			}
		}
	}
}

/*
=================
StartServer_SaveBotNameList
=================
*/
void StartServer_SaveBotNameList( void ) {
	const char *base;
	const char *suffix;
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];
	suffix = StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ? "botexclude" : "botname";

	StartServer_SaveListToCvar( va( (char *)base, suffix ), StartServer_GetBotName, PLAYER_SLOTS, MAX_BOTNAME_LENGTH, ';' );

	if ( !StartServer_IsRandomBotExclude( s_scriptdata.bot.typeSelect ) ) {
		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			Q_strncpyz( ss_botTmpBuf[i], va( "%i", s_scriptdata.bot.slotType[i] ), 4 );
		}
		StartServer_SaveListToCvar( va( (char *)base, "slottype" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );

		for ( i = 0; i < PLAYER_SLOTS; i++ ) {
			Q_strncpyz( ss_botTmpBuf[i], va( "%i%i%i", s_scriptdata.bot.skill[i].value, s_scriptdata.bot.skill[i].low, s_scriptdata.bot.skill[i].high ), 4 );
		}
		StartServer_SaveListToCvar( va( (char *)base, "botskill" ), StartServer_GetBotTmp, PLAYER_SLOTS, 4, ';' );
	}
}

/*
=================
StartServer_LoadBotData
=================
*/
static void StartServer_LoadBotData( void ) {
	const char *base;
	int val;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	s_scriptdata.bot.joinAs = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "PlayerJoinAs" ) ) );
	val = (int)Com_Clamp( 0, 4, trap_Cvar_VariableValue( va( (char *)base, "BotSkillType" ) ) );
	StartServer_SetBotSkillRangeType( val );

	s_scriptdata.bot.numberBots = (int)Com_Clamp( 0, 99, trap_Cvar_VariableValue( va( (char *)base, "BotCount" ) ) );
	s_scriptdata.bot.changeBots = (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotChange" ) ) );
	s_scriptdata.bot.numberOpen = (int)Com_Clamp( 0, 99, trap_Cvar_VariableValue( va( (char *)base, "OpenSlotCount" ) ) );

	val = (int)trap_Cvar_VariableValue( va( (char *)base, "BotSkillValue" ) );
	StartServer_DecodeBotSkill( &s_scriptdata.bot.globalSkill, val );

	s_scriptdata.bot.skillBias = (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotSkillBias" ) ) );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		s_scriptdata.bot.teamSwapped = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "TeamSwapped" ) ) );
	}

	val = (int)Com_Clamp( 0, 5, trap_Cvar_VariableValue( va( (char *)base, "BotSelection" ) ) );
	StartServer_LoadBotNameList( val );
}

/*
=================
StartServer_SaveBotData
=================
*/
static void StartServer_SaveBotData( void ) {
	const char *base;
	int val;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	trap_Cvar_SetValue( va( (char *)base, "BotSelection" ), s_scriptdata.bot.typeSelect );
	trap_Cvar_SetValue( va( (char *)base, "PlayerJoinAs" ), s_scriptdata.bot.joinAs );
	trap_Cvar_SetValue( va( (char *)base, "BotSkillType" ), s_scriptdata.bot.skillType );
	trap_Cvar_SetValue( va( (char *)base, "BotCount" ), s_scriptdata.bot.numberBots );
	trap_Cvar_SetValue( va( (char *)base, "BotChange" ), s_scriptdata.bot.changeBots );
	trap_Cvar_SetValue( va( (char *)base, "OpenSlotCount" ), s_scriptdata.bot.numberOpen );

	val = s_scriptdata.bot.globalSkill.value * 100 + s_scriptdata.bot.globalSkill.low * 10 + s_scriptdata.bot.globalSkill.high;
	trap_Cvar_SetValue( va( (char *)base, "BotSkillValue" ), val );
	trap_Cvar_SetValue( va( (char *)base, "BotSkillBias" ), s_scriptdata.bot.skillBias );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		trap_Cvar_SetValue( va( (char *)base, "TeamSwapped" ), s_scriptdata.bot.teamSwapped );
	}

	StartServer_SaveBotNameList();
}

/*
=================
StartServer_LoadItemDataInternal
=================
*/
static void StartServer_LoadItemDataInternal( void ) {
	const char *base;
	char buf[256];
	char *p;
	char *tok;
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	Q_strncpyz( buf, UI_Cvar_VariableString( va( (char *)base, "itemGroups" ) ), sizeof( buf ) );
	p = buf;
	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		if ( *p ) {
			s_scriptdata.item.groupstate[i] = (int)Com_Clamp( 0, 2, (float)( *p - '0' ) );
			p++;
		} else {
			s_scriptdata.item.groupstate[i] = ALLGROUPS_ENABLED;
		}
	}

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		s_scriptdata.item.enabled[i] = qtrue;
	}

	Q_strncpyz( buf, UI_Cvar_VariableString( va( (char *)base, "itemsHidden" ) ), sizeof( buf ) );
	p = buf;
	tok = buf;
	while ( *p ) {
		if ( *p == '\\' ) {
			*p = '\0';
			for ( i = 0; i < ITEM_COUNT; i++ ) {
				if ( !Q_stricmp( tok, serveritemlist[i].shortitem ) ) {
					s_scriptdata.item.enabled[i] = qfalse;
					break;
				}
			}
			tok = p + 1;
		}
		p++;
	}
}

/*
=================
StartServer_LoadItemData
=================
*/
static void StartServer_LoadItemData( void ) {
	StartServer_LoadItemDataInternal();
}

/*
=================
StartServer_SaveItemData
=================
*/
static void StartServer_SaveItemData( void ) {
	const char *base;
	char buf[256];
	int i;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		buf[i] = (char)( '0' + s_scriptdata.item.groupstate[i] );
	}
	buf[ITEMGROUP_COUNT] = '\0';
	trap_Cvar_Set( va( (char *)base, "itemGroups" ), buf );

	buf[0] = '\0';
	for ( i = 0; i < ITEM_COUNT; i++ ) {
		if ( !s_scriptdata.item.enabled[i] ) {
			strcat( buf, va( "%s\\", serveritemlist[i].shortitem ) );
		}
	}
	trap_Cvar_Set( va( (char *)base, "itemsHidden" ), buf );
}

/*
=================
StartServer_LoadServerData
=================
*/
static void StartServer_LoadServerData( void ) {
	const char *base;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	s_scriptdata.server.pure = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_pure" ) );
	s_scriptdata.server.pmove_fixed = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_pmove_fixed" ) );
	s_scriptdata.server.pmove_msec = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_pmove_msec" ) );
	s_scriptdata.server.smoothclients = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_smoothclients" ) );
	s_scriptdata.server.syncClients = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_syncclients" ) );
	s_scriptdata.server.minPing = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_minping" ) );
	s_scriptdata.server.maxPing = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_maxping" ) );
	s_scriptdata.server.allowMinPing = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowMinPing" ) );
	s_scriptdata.server.allowMaxPing = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowMaxPing" ) );
	s_scriptdata.server.allowmaxrate = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowmaxrate" ) );
	s_scriptdata.server.maxrate = (int)Com_Clamp( 0, 99999, trap_Cvar_VariableValue( "uie_maxrate" ) );
	s_scriptdata.server.allowdownload = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowdownload" ) );
	s_scriptdata.server.allowvote = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowvote" ) );
	s_scriptdata.server.allowpass = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_allowpass" ) );
	Q_strncpyz( s_scriptdata.server.password, UI_Cvar_VariableString( "uie_password" ), sizeof( s_scriptdata.server.password ) );
	s_scriptdata.server.preventConfigBug = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_preventConfigBug" ) );

	if ( s_scriptdata.multiplayer ) {
		s_scriptdata.server.dedicatedServer = (int)Com_Clamp( 0, 2, trap_Cvar_VariableValue( "uie_dedicated" ) );
		s_scriptdata.server.inactivityTime = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( "uie_inactivity" ) );
	} else {
		s_scriptdata.server.dedicatedServer = 0;
		s_scriptdata.server.inactivityTime = 0;
	}

	Q_strncpyz( s_scriptdata.server.hostname, UI_Cvar_VariableString( va( (char *)base, "hostname" ) ), sizeof( s_scriptdata.server.hostname ) );
	s_scriptdata.server.forceRespawn = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( va( (char *)base, "ForceRespawn" ) ) );
	s_scriptdata.server.allowWarmup = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "doWarmUp" ) ) );
	s_scriptdata.server.warmupTime = (int)Com_Clamp( 0, 999, trap_Cvar_VariableValue( va( (char *)base, "WarmUp" ) ) );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		if ( s_scriptdata.gametype == GT_TEAM ) {
			s_scriptdata.server.friendlyFire = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "ui_team_friendly" ) );
		} else if ( s_scriptdata.gametype == GT_CTF ) {
			s_scriptdata.server.friendlyFire = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "ui_ctf_friendly" ) );
		}
		s_scriptdata.server.autoJoin = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "AutoJoin" ) ) );
		s_scriptdata.server.teamBalance = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( (char *)base, "TeamBalance" ) ) );
	} else {
		s_scriptdata.server.autoJoin = 0;
		s_scriptdata.server.teamBalance = 0;
		s_scriptdata.server.friendlyFire = 0;
	}
}

/*
=================
StartServer_SaveServerData
=================
*/
static void StartServer_SaveServerData( void ) {
	const char *base;

	base = gametype_cvar_base[ gametype_remap2[s_scriptdata.gametype] ];

	trap_Cvar_SetValue( "uie_pure", s_scriptdata.server.pure );
	trap_Cvar_SetValue( "uie_pmove_fixed", s_scriptdata.server.pmove_fixed );
	trap_Cvar_SetValue( "uie_pmove_msec", s_scriptdata.server.pmove_msec );
	trap_Cvar_SetValue( "uie_smoothclients", s_scriptdata.server.smoothclients );
	trap_Cvar_SetValue( "uie_syncclients", s_scriptdata.server.syncClients );
	trap_Cvar_SetValue( "uie_minping", s_scriptdata.server.minPing );
	trap_Cvar_SetValue( "uie_maxping", s_scriptdata.server.maxPing );
	trap_Cvar_SetValue( "uie_allowMinPing", s_scriptdata.server.allowMinPing );
	trap_Cvar_SetValue( "uie_allowMaxPing", s_scriptdata.server.allowMaxPing );
	trap_Cvar_SetValue( "uie_allowmaxrate", s_scriptdata.server.allowmaxrate );
	trap_Cvar_SetValue( "uie_maxrate", s_scriptdata.server.maxrate );
	trap_Cvar_SetValue( "uie_allowdownload", s_scriptdata.server.allowdownload );
	trap_Cvar_SetValue( "uie_allowvote", s_scriptdata.server.allowvote );
	trap_Cvar_SetValue( "uie_allowpass", s_scriptdata.server.allowpass );
	trap_Cvar_Set( "uie_password", s_scriptdata.server.password );
	trap_Cvar_SetValue( "uie_preventConfigBug", s_scriptdata.server.preventConfigBug );

	if ( s_scriptdata.multiplayer ) {
		trap_Cvar_SetValue( "uie_dedicated", s_scriptdata.server.dedicatedServer );
		trap_Cvar_SetValue( "uie_inactivity", s_scriptdata.server.inactivityTime );
	}

	trap_Cvar_Set( va( (char *)base, "hostname" ), s_scriptdata.server.hostname );
	trap_Cvar_SetValue( va( (char *)base, "ForceRespawn" ), s_scriptdata.server.forceRespawn );
	trap_Cvar_SetValue( va( (char *)base, "doWarmup" ), s_scriptdata.server.allowWarmup );
	trap_Cvar_SetValue( va( (char *)base, "WarmUp" ), s_scriptdata.server.warmupTime );

	if ( s_scriptdata.gametype >= GT_TEAM ) {
		if ( s_scriptdata.gametype == GT_TEAM ) {
			trap_Cvar_SetValue( "ui_team_friendly", s_scriptdata.server.friendlyFire );
		} else if ( s_scriptdata.gametype == GT_CTF ) {
			trap_Cvar_SetValue( "ui_ctf_friendly", s_scriptdata.server.friendlyFire );
		}
		trap_Cvar_SetValue( va( (char *)base, "AutoJoin" ), s_scriptdata.server.autoJoin );
		trap_Cvar_SetValue( va( (char *)base, "TeamBalance" ), s_scriptdata.server.teamBalance );
	}
}

/*
=================
StartServer_LoadScriptDataFromType
=================
*/
void StartServer_LoadScriptDataFromType( int gametype ) {
	s_scriptdata.gametype = gametype;
	StartServer_LoadMapData();
	StartServer_LoadBotData();
	StartServer_LoadItemData();
	StartServer_LoadServerData();
}

/*
=================
StartServer_InitScriptData
=================
*/
void StartServer_InitScriptData( qboolean multiplayer ) {
	int gt;

	memset( &s_scriptdata, 0, sizeof( scriptdata_t ) );
	s_scriptdata.multiplayer = multiplayer;
	gt = (int)Com_Clamp( 0, 11, trap_Cvar_VariableValue( "uie_gametype" ) );
	StartServer_LoadScriptDataFromType( gt );
	StartServer_CountMapsByType();
}

/*
=================
StartServer_SaveScriptData
=================
*/
void StartServer_SaveScriptData( void ) {
	trap_Cvar_SetValue( "uie_gametype", s_scriptdata.gametype );
	StartServer_SaveMapData();
	StartServer_SaveBotData();
	StartServer_SaveItemData();
	StartServer_SaveServerData();
}
