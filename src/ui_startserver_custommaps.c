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
// ui_startserver_custommaps.c -- UI Enhanced v1.0 custom map types & levelshot picture rendering
//
#include "ui_startserver_q3.h"

#define MAPDATA_BUFFER_SIZE	65000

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
static char mapdata_buffer[MAPDATA_BUFFER_SIZE];

static qboolean customMapDataLoaded = qfalse;
static vec4_t iconColor = { 1.0f, 1.0f, 1.0f, 1.0f };
static vec4_t shadowColor = { 0.0f, 0.0f, 0.0f, 1.0f };

static const char *gametype_icons[6] = {
	"menu/medals/medal_frags",
	"menu/medals/medal_gauntlet",
	"menu/medals/medal_victory",
	"uie_icons/iconf_red",
	"uie_icons/iconf_red",
	"uie_icons/iconf_red"
};

/*
=================
StartServer_GetGameTypeIcon
=================
*/
const char *StartServer_GetGameTypeIcon( int gametype ) {
	if ( gametype == GT_CCTF )
		return gametype_icons[ gametype_remap2[gametype] ];
	if ( gametype == GT_CTFS )
		return gametype_icons[ gametype_remap2[gametype] ];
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
	qboolean dup;

	bracketed = va( "[%s]", name );
	dup = qfalse;

	for ( i = 0; i < s_mapdata.num_maptypes; i++ ) {
		if ( !Q_stricmp( bracketed, s_mapdata.type_name[i] ) ) {
			dup = qtrue;
			break;
		}
	}

	if ( dup || !Q_stricmp( bracketed, "[Index]" ) ) {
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
	char *prev;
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
		prev = ptr;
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
		}

		if ( inIndex ) {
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
		} else {
			if ( !inGroup ) {
				continue;
			}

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
	int i, index, start, end;

	index = s_mapdata.nobots_index;
	if ( index < 0 ) {
		return qtrue;
	}

	start = s_mapdata.range[index][0];
	end = s_mapdata.range[index][1];
	for ( i = start; i < end; i++ ) {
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
			if ( i >= s_mapdata.range[j][0] && i < s_mapdata.range[j][1] ) {
				StartServer_AddMapPicType( m, j );
				break;
			}
			if ( i >= s_mapdata.range[j][2] && i < s_mapdata.range[j][3] ) {
				StartServer_AddMapPicType( m, j );
				break;
			}
		}
	}

	for ( i = 0; i < m->num_types - 1; i++ ) {
		for ( j = i + 1; j < m->num_types; j++ ) {
			if ( m->type[j] < m->type[i] ) {
				tmp = m->type[j];
				m->type[j] = m->type[i];
				m->type[i] = tmp;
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
		if ( !info ) {
			continue;
		}
		if ( Q_stricmp( Info_ValueForKey( info, "map" ), mapname ) ) {
			continue;
		}
		StartServer_InitMapPictureFromIndex( m, i );
		return;
	}
}

/*
=================
StartServer_DrawMapPicture
=================
*/
void StartServer_DrawMapPicture( int x, int y, int w, int h, mappic_t *m, vec4_t color ) {
	qhandle_t shader;
	int dx, dy, i, bit, mapicons;

	shader = trap_R_RegisterShaderNoMip( va( "levelshots/%s.tga", m->mapname ) );
	if ( !shader )
		shader = trap_R_RegisterShaderNoMip( "menu/art/unknownmap" );

	if ( color ) {
		trap_R_SetColor( color );
	}
	UI_DrawHandlePic( (float)x, (float)y, (float)w, (float)h, shader );

	if ( color ) {
		iconColor[0] = color[0];
		iconColor[1] = color[1];
		iconColor[2] = color[2];
		iconColor[3] = 0.75f * color[3];
	} else {
		iconColor[0] = 1.0f;
		iconColor[1] = 1.0f;
		iconColor[2] = 1.0f;
		iconColor[3] = 0.75f;
	}
	shadowColor[3] = iconColor[3];

	dx = 0;
	dy = 0;
	mapicons = uie_mapicons.integer;

	if ( mapicons == 0 ) {
		for ( i = 0; i < 6; i++ ) {
			bit = 1 << gametype_remap[i];
			if ( gametype_remap[i] == 0 ) {
				bit |= ( 1 << GT_SINGLE_PLAYER );
			}
			if ( !( bit & m->gamebits ) ) {
				continue;
			}
			shader = trap_R_RegisterShaderNoMip( gametype_icons[i] );
			if ( !shader ) {
				continue;
			}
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

	if ( mapicons != 2 ) {
		for ( i = 0; i < m->num_types; i++ ) {
			shader = trap_R_RegisterShaderNoMip( s_mapdata.type_icon[m->type[i]] );
			if ( !shader ) {
				continue;
			}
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
		Q_strncpyz( mapname, Info_ValueForKey( info, "map" ), MAX_MAPNAME_LENGTH );
		len = trap_FS_FOpenFile( va( "maps/%s.aas", mapname ), &f, FS_READ );
		if ( len >= 0 ) {
			trap_FS_FCloseFile( f );
		} else {
			strcpy( s_mapdata.mapname[s_mapdata.num_maps], mapname );
			s_mapdata.num_maps++;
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
	s_mapdata.num_maptypes = 0;
	s_mapdata.num_maps = 0;
	s_mapdata.nobots_index = -1;

	StartServer_LoadNoBotsMaps();
	StartServer_LoadCustomMapFile( "mapdata.txt", qfalse );
	StartServer_LoadCustomMapFile( "usermaps.txt", qtrue );

	for ( i = 0; i < s_mapdata.num_maptypes; i++ ) {
		mapfilter_items[3 + i] = s_mapdata.type_name[i];
		randommaptype_items[5 + i] = s_mapdata.type_name[i];
	}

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
		if ( index >= s_mapdata.num_maptypes || index < 0 ) {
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
	int i, end;

	if ( !customMapDataLoaded ) {
		StartServer_LoadCustomMapData();
	}

	if ( typeIndex >= s_mapdata.num_maptypes || typeIndex < 0 ) {
		return qfalse;
	}

	end = s_mapdata.range[typeIndex][1];
	for ( i = s_mapdata.range[typeIndex][0]; i < end; i++ )
		if ( !Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			return qtrue;
		}

	end = s_mapdata.range[typeIndex][3];
	for ( i = s_mapdata.range[typeIndex][2]; i < end; i++ )
		if ( !Q_stricmp( mapname, s_mapdata.mapname[i] ) ) {
			return qtrue;
		}

	return qfalse;
}
