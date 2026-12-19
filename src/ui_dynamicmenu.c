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
/*
=============================================================================

UIE DYNAMIC IN-GAME MENU ENGINE

=============================================================================
*/

#include "ui_local.h"

#define MAX_DYNAMIC_ITEMS	96
#define MAX_MENU_DEPTH		6
#define MAX_ITEM_TEXT		16
#define ICON_SIZE			20

typedef struct {
	const char	*name;
	const char	*shortname;
	const char	*classname;
	qboolean	present;
	const char	*icon;
	int			gametype;
} botItem_t;

static botItem_t botItemList[] = {
	{ "Red Armour",		"ra",		"item_armor_body",			qfalse,	"uie_icons/iconr_red",		0 },
	{ "Yel Armour",		"ya",		"item_armor_combat",		qfalse,	"uie_icons/iconr_yellow",	0 },
	{ "Mega",			"mh",		"item_health_mega",			qfalse,	"uie_icons/iconh_mega",		0 },
	{ "Shotgun",		"sg",		"weapon_shotgun",			qfalse,	"uie_icons/iconw_shotgun",	0 },
	{ "Grenade L",		"gl",		"weapon_grenadelauncher",	qfalse,	"uie_icons/iconw_grenade",	0 },
	{ "Rocket L",		"rl",		"weapon_rocketlauncher",	qfalse,	"uie_icons/iconw_rocket",	0 },
	{ "Plasma G",		"pg",		"weapon_plasmagun",			qfalse,	"uie_icons/iconw_plasma",	0 },
	{ "Lightning",		"lg",		"weapon_lightning",			qfalse,	"uie_icons/iconw_lightning",0 },
	{ "Railgun",		"rg",		"weapon_railgun",			qfalse,	"uie_icons/iconw_railgun",	0 },
	{ "BFG10k",			"bfg",		"weapon_bfg",				qfalse,	"uie_icons/iconw_bfg",		0 },
	{ "Quad",			"quad",		"item_quad",				qfalse,	"uie_icons/quad",			0 },
	{ "Regen",			"regen",	"item_regen",				qfalse,	"uie_icons/regen",			0 },
	{ "Invis",			"invis",	"item_invis",				qfalse,	"uie_icons/invis",			0 },
	{ "Btl Suit",		"bs",		"item_enviro",				qfalse,	"uie_icons/envirosuit",		0 },
	{ "Haste",			"haste",	"item_haste",				qfalse,	"uie_icons/haste",			0 }
};

static int numBotItems = sizeof( botItemList ) / sizeof( botItemList[0] );

typedef struct {
	char			text[MAX_ITEM_TEXT];
	int				index;
	int				id;
	qhandle_t		icon;
	createHandler	createSubMenu;
	eventHandler	runEvent;
} dynamicData_t;

typedef struct {
	menuframework_s	menu;

	menutext_s		item[MAX_DYNAMIC_ITEMS];
	dynamicData_t	data[MAX_DYNAMIC_ITEMS];

	qhandle_t		bg[MAX_MENU_DEPTH];
	dynamicData_t	unused_data[10];

	int				start[MAX_MENU_DEPTH];
	int				end[MAX_MENU_DEPTH];
	int				active[MAX_MENU_DEPTH];
	qboolean		icon[MAX_MENU_DEPTH];

	int				gametype;
	int				depth;
} dynamicmenu_t;

static dynamicmenu_t s_dynamicmenu;

/*
=================
DynamicMenu_ItemShortname
=================
*/
const char *DynamicMenu_ItemShortname( int id ) {
	return botItemList[id].shortname;
}

/*
=================
DynamicMenu_AddListOfItems
=================
*/
void DynamicMenu_AddListOfItems( int exclude, createHandler crh, eventHandler evh ) {
	int i;

	for ( i = 0; i < numBotItems; i++ ) {
		if ( !botItemList[i].present ) {
			continue;
		}
		if ( botItemList[i].gametype != 0 && botItemList[i].gametype != s_dynamicmenu.gametype ) {
			continue;
		}
		if ( !DynamicMenu_AddIconItem( botItemList[i].name, i, botItemList[i].icon, crh, evh ) ) {
			continue;
		}
		if ( i == exclude ) {
			s_dynamicmenu.item[s_dynamicmenu.end[s_dynamicmenu.depth - 1] - 1].generic.flags |= QMF_GRAYED;
		}
	}
}

/*
=================
DynamicMenu_ServerItemList
=================
*/
static void DynamicMenu_ServerItemList( void ) {
	int			i;
	int			j;
	int			type;
	char		items[MAX_ITEMS + 1];

	for ( i = 0; i < numBotItems; i++ ) {
		botItemList[i].present = qfalse;
	}

	trap_GetConfigString( CS_ITEMS, items, sizeof( items ) );

	for ( i = 1; i < bg_numItems; i++ ) {
		if ( items[i] != '1' ) {
			continue;
		}

		type = bg_itemlist[i].giType;
		for ( j = 0; j < numBotItems; j++ ) {
			if ( !Q_stricmp( bg_itemlist[i].classname, botItemList[j].classname ) ) {
				botItemList[j].present = qtrue;
				break;
			}
		}
	}
}

/*
=================
DynamicMenu_AddListOfPlayers
=================
*/
void DynamicMenu_AddListOfPlayers( int type, createHandler crh, eventHandler evh ) {
	uiClientState_t	cstate;
	int				numPlayers;
	int				skill;
	int				playerTeam;
	int				team;
	int				i;
	int				depth;
	char			info[MAX_INFO_STRING];
	char			name[64];
	char			icon[64];

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	numPlayers = atoi( Info_ValueForKey( info, "sv_maxclients" ) );

	trap_GetClientState( &cstate );
	trap_GetConfigString( CS_PLAYERS + cstate.clientNum, info, sizeof( info ) );
	team = atoi( Info_ValueForKey( info, "t" ) );

	depth = s_dynamicmenu.depth - 1;

	for ( i = 0; i < numPlayers; i++ ) {
		trap_GetConfigString( CS_PLAYERS + i, info, sizeof( info ) );

		if ( i == cstate.clientNum ) {
			continue;
		}

		skill = atoi( Info_ValueForKey( info, "skill" ) );
		if ( ( type & PT_BOTONLY ) && skill == 0 ) {
			continue;
		}
		if ( ( type & PT_HUMANONLY ) && skill != 0 ) {
			continue;
		}

		playerTeam = atoi( Info_ValueForKey( info, "t" ) );
		if ( ( type & PT_FRIENDLY ) && playerTeam != team ) {
			continue;
		}
		if ( ( type & PT_ENEMY ) && playerTeam == team ) {
			continue;
		}

		Q_strncpyz( name, Info_ValueForKey( info, "n" ), sizeof( name ) );
		Q_CleanStr( name );
		if ( !name[0] ) {
			continue;
		}

		if ( ( type & PT_EXCLUDEPARENT ) && depth >= 1 ) {
			if ( !Q_stricmp( name, s_dynamicmenu.data[s_dynamicmenu.active[depth - 1]].text ) ) {
				continue;
			}
		}

		if ( ( type & PT_EXCLUDEGRANDPARENT ) && depth >= 2 ) {
			if ( !Q_stricmp( name, s_dynamicmenu.data[s_dynamicmenu.active[depth - 2]].text ) ) {
				continue;
			}
		}

		UI_ServerPlayerIcon( Info_ValueForKey( info, "model" ), icon, 64 );
		DynamicMenu_AddIconItem( name, 0, icon, crh, evh );
	}
}

/*
=================
DynamicMenu_Depth
=================
*/
int DynamicMenu_Depth( void ) {
	return s_dynamicmenu.depth;
}

/*
=================
DynamicMenu_IdAtDepth
=================
*/
int DynamicMenu_IdAtDepth( int depth ) {
	return s_dynamicmenu.data[s_dynamicmenu.active[depth - 1]].id;
}

/*
=================
DynamicMenu_ActiveIndexAtDepth
=================
*/
int DynamicMenu_ActiveIndexAtDepth( int depth ) {
	return s_dynamicmenu.active[depth - 1];
}

/*
=================
DynamicMenu_IdAtIndex
=================
*/
int DynamicMenu_IdAtIndex( int index ) {
	return s_dynamicmenu.data[index].id;
}

/*
=================
DynamicMenu_StringAtIndex
=================
*/
const char *DynamicMenu_StringAtIndex( int index ) {
	return s_dynamicmenu.data[index].text;
}

/*
=================
DynamicMenu_SetFlags
=================
*/
void DynamicMenu_SetFlags( int depth, int id, int flags ) {
	int i;

	for ( i = s_dynamicmenu.start[depth - 1]; i < s_dynamicmenu.end[depth - 1]; i++ ) {
		if ( s_dynamicmenu.data[i].id == id ) {
			s_dynamicmenu.item[i].generic.flags |= flags;
			break;
		}
	}
}

/*
=================
DynamicMenu_SubMenuInit
=================
*/
qboolean DynamicMenu_SubMenuInit( void ) {
	int pos;

	if ( s_dynamicmenu.depth == MAX_MENU_DEPTH ) {
		return qfalse;
	}

	if ( s_dynamicmenu.depth == 0 ) {
		pos = 0;
	} else {
		pos = s_dynamicmenu.end[s_dynamicmenu.depth - 1];
	}

	if ( pos == MAX_DYNAMIC_ITEMS ) {
		return qfalse;
	}

	s_dynamicmenu.depth++;
	s_dynamicmenu.active[s_dynamicmenu.depth - 1] = -1;
	s_dynamicmenu.start[s_dynamicmenu.depth - 1] = pos;
	s_dynamicmenu.end[s_dynamicmenu.depth - 1] = pos;
	s_dynamicmenu.bg[s_dynamicmenu.depth - 1] = 0;

	return qtrue;
}

/*
=================
DynamicMenu_AddIconItem
=================
*/
qboolean DynamicMenu_AddIconItem( const char *string, int id, const char *icon, createHandler crh, eventHandler evh ) {
	int index;
	int depth;

	depth = s_dynamicmenu.depth - 1;
	index = s_dynamicmenu.end[depth];

	if ( index == MAX_DYNAMIC_ITEMS ) {
		return qfalse;
	}

	if ( crh != 0 && evh != 0 ) {
		return qfalse;
	}

	if ( !string || !string[0] ) {
		string = "[no text]";
	}

	s_dynamicmenu.data[index].index = index;
	s_dynamicmenu.data[index].id = id;
	s_dynamicmenu.data[index].createSubMenu = crh;
	s_dynamicmenu.data[index].runEvent = evh;
	Q_strncpyz( s_dynamicmenu.data[index].text, string, MAX_ITEM_TEXT );

	if ( icon ) {
		s_dynamicmenu.data[index].icon = trap_R_RegisterShaderNoMip( icon );
	} else {
		s_dynamicmenu.data[index].icon = 0;
	}

	s_dynamicmenu.end[depth]++;

	return qtrue;
}

/*
=================
DynamicMenu_AddItem
=================
*/
qboolean DynamicMenu_AddItem( const char *string, int id, createHandler crh, eventHandler evh ) {
	return DynamicMenu_AddIconItem( string, id, NULL, crh, evh );
}

/*
=================
DynamicMenu_AddBackground
=================
*/
void DynamicMenu_AddBackground( const char *shader ) {
	if ( !shader || !shader[0] ) {
		return;
	}
	s_dynamicmenu.bg[s_dynamicmenu.depth - 1] = trap_R_RegisterShaderNoMip( shader );
}

/*
=================
DynamicMenu_FinishSubMenuInit
=================
*/
void DynamicMenu_FinishSubMenuInit( void ) {
	int			depth;
	int			width;
	int			maxwidth;
	int			height;
	int			count;
	int			start;
	int			i;
	int			x;
	int			y;
	int			totalh;
	int			parent;
	qboolean	submenu;
	qboolean	hasIcon;
	float		scale;
	menutext_s	*ptr;

	depth = s_dynamicmenu.depth - 1;
	submenu = qfalse;
	hasIcon = qfalse;
	maxwidth = 0;

	start = s_dynamicmenu.start[depth];
	count = s_dynamicmenu.end[depth] - start;

	for ( i = 0; i < count; i++ ) {
		width = UI_ProportionalStringWidth( s_dynamicmenu.data[i + start].text );
		if ( width > maxwidth ) {
			maxwidth = width;
		}
		if ( s_dynamicmenu.data[i + start].createSubMenu ) {
			submenu = qtrue;
		}
		if ( s_dynamicmenu.data[i + start].icon ) {
			hasIcon = qtrue;
		}
	}

	scale = UI_ProportionalSizeScale( UI_SMALLFONT );
	if ( submenu ) {
		maxwidth += UI_ProportionalStringWidth( " \r" );
	}

	maxwidth = (int)( maxwidth * scale );
	if ( hasIcon ) {
		maxwidth += ICON_SIZE + 2;
	}

	s_dynamicmenu.icon[depth] = hasIcon;

	height = (int)( PROP_HEIGHT * scale + 2.0f );
	totalh = count * height;

	if ( depth == 0 ) {
		y = 240 - totalh / 2;
		x = 0;
	} else {
		parent = s_dynamicmenu.active[depth - 1];
		x = s_dynamicmenu.item[parent].generic.right;
		y = s_dynamicmenu.item[parent].generic.top;
		if ( y + totalh > 416 ) {
			y = 416 - totalh;
		}
	}

	for ( i = 0; i < count; i++ ) {
		ptr = &s_dynamicmenu.item[start + i];
		ptr->generic.x = x + 4;
		ptr->generic.y = y + i * height + 1;
		ptr->generic.left = x;
		ptr->generic.right = x + maxwidth + 8;
		ptr->generic.top = y + i * height;
		ptr->generic.bottom = y + ( i + 1 ) * height - 1;
		ptr->generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
	}
}

/*
=================
DynamicMenu_OnActiveList
=================
*/
static qboolean DynamicMenu_OnActiveList( int index ) {
	int depth;
	int i;

	depth = s_dynamicmenu.depth;
	for ( i = 0; i < depth; i++ ) {
		if ( s_dynamicmenu.active[i] == index ) {
			return qtrue;
		}
	}
	return qfalse;
}

/*
=================
DynamicMenu_DrawSubMenuBg
=================
*/
static void DynamicMenu_DrawSubMenuBg( int depth ) {
	int first;
	int x;
	int y;
	int w;
	int h;
	int last;

	if ( !s_dynamicmenu.bg[depth] ) {
		return;
	}

	first = s_dynamicmenu.start[depth];
	last = s_dynamicmenu.end[depth] - 1;

	x = s_dynamicmenu.item[first].generic.left;
	y = s_dynamicmenu.item[first].generic.top;
	w = s_dynamicmenu.item[first].generic.right - x;
	h = s_dynamicmenu.item[last].generic.bottom - y;

	UI_DrawHandlePic( (float)x, (float)y, (float)w, (float)h, s_dynamicmenu.bg[depth] );
}

/*
=================
DynamicMenu_DrawItem
=================
*/
static void DynamicMenu_DrawItem( void *self ) {
	menutext_s	*t;
	int			x;
	int			y;
	int			w;
	int			h;
	int			depth;
	int			style;
	float		*color;
	vec4_t		bg;

	t = (menutext_s *)self;
	depth = DynamicMenu_DepthOfIndex( t->generic.id ) - 1;

	if ( s_dynamicmenu.start[depth] == t->generic.id ) {
		DynamicMenu_DrawSubMenuBg( depth );
	}

	x = t->generic.left;
	y = t->generic.top;
	w = t->generic.right - x;
	h = t->generic.bottom - y;

	bg[0] = 1.0f;
	bg[1] = 1.0f;
	bg[2] = 1.0f;
	if ( DynamicMenu_OnActiveList( t->generic.id ) ) {
		bg[3] = 0.33f;
	} else {
		bg[3] = 0.10f;
	}

	UI_FillRect( (float)x, (float)y, (float)w, (float)h, bg );

	x = t->generic.x;
	y = t->generic.y;

	if ( s_dynamicmenu.data[t->generic.id].icon ) {
		bg[3] = 0.8f;
		if ( t->generic.flags & QMF_GRAYED ) {
			bg[3] = 0.5f;
		}
		trap_R_SetColor( bg );
		UI_DrawHandlePic( (float)x, (float)y, ICON_SIZE, ICON_SIZE, s_dynamicmenu.data[t->generic.id].icon );
		trap_R_SetColor( NULL );
	}

	if ( s_dynamicmenu.icon[depth] ) {
		x += ICON_SIZE + 2;
	}

	if ( t->generic.flags & QMF_GRAYED ) {
		color = text_color_disabled;
	} else {
		color = t->color;
	}

	style = t->style;
	if ( t->generic.flags & QMF_PULSEIFFOCUS ) {
		if ( Menu_ItemAtCursor( t->generic.parent ) == t ) {
			style |= UI_PULSE;
		} else {
			style |= UI_INVERSE;
		}
	}

	UI_DrawProportionalString( x, y, t->string, style, color );

	x = t->generic.left + w;
	if ( s_dynamicmenu.data[t->generic.id].createSubMenu ) {
		UI_DrawChar( x, y, 13, style | UI_RIGHT, color );
	}
}

/*
=================
DynamicMenu_Draw
=================
*/
static void DynamicMenu_Draw( void ) {
	Menu_Draw( &s_dynamicmenu.menu );
}

/*
=================
DynamicMenu_DepthOfIndex
=================
*/
int DynamicMenu_DepthOfIndex( int index ) {
	int depth;
	int result;
	int i;

	depth = s_dynamicmenu.depth;
	result = 0;
	for ( i = 0; i < depth; i++ ) {
		if ( index < s_dynamicmenu.end[i] ) {
			result = i + 1;
			break;
		}
	}
	return result;
}

/*
=================
DynamicMenu_SetFocus
=================
*/
static void DynamicMenu_SetFocus( int index ) {
	int prevDepth;
	int depth;
	int i;

	prevDepth = s_dynamicmenu.depth;
	depth = DynamicMenu_DepthOfIndex( index );

	if ( depth == 0 ) {
		Com_Printf( "SetFocus: index %i outside menu\n", index );
		return;
	}

	s_dynamicmenu.active[depth - 1] = index;
	s_dynamicmenu.depth = depth;

	if ( depth < prevDepth ) {
		for ( i = s_dynamicmenu.start[depth]; i < s_dynamicmenu.end[prevDepth - 1]; i++ ) {
			s_dynamicmenu.item[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
			s_dynamicmenu.item[i].generic.flags &= ~QMF_GRAYED;
		}
	}

	s_dynamicmenu.active[depth - 1] = index;

	if ( s_dynamicmenu.data[index].createSubMenu ) {
		s_dynamicmenu.data[index].createSubMenu();
	}
}

/*
=================
DynamicMenu_LostFocus
=================
*/
static void DynamicMenu_LostFocus( int index ) {
}

/*
=================
DynamicMenu_ActivateControl
=================
*/
static void DynamicMenu_ActivateControl( int index ) {
	int depth;

	depth = DynamicMenu_DepthOfIndex( index );
	if ( depth == 0 ) {
		Com_Printf( "ActivateControl: index %i outside menu\n", index );
		return;
	}

	if ( depth < s_dynamicmenu.depth ) {
		return;
	}

	if ( s_dynamicmenu.data[index].runEvent ) {
		s_dynamicmenu.data[index].runEvent( index );
	} else {
		Com_Printf( "ActivateControl: index %i has no event\n", index );
	}
}

/*
=================
DynamicMenu_Event
=================
*/
static void DynamicMenu_Event( void *ptr, int event ) {
	menucommon_s *m;

	m = (menucommon_s *)ptr;
	switch ( event ) {
	case QM_GOTFOCUS:
		DynamicMenu_SetFocus( m->id );
		break;
	case QM_LOSTFOCUS:
		DynamicMenu_LostFocus( m->id );
		break;
	case QM_ACTIVATED:
		DynamicMenu_ActivateControl( m->id );
		break;
	}
}

/*
=================
DynamicMenu_MenuInit
=================
*/
void DynamicMenu_MenuInit( qboolean fullscreen, qboolean wrapAround ) {
	int i;

	memset( &s_dynamicmenu, 0, sizeof( dynamicmenu_t ) );

	s_dynamicmenu.gametype = (int)trap_Cvar_VariableValue( "g_gametype" );

	s_dynamicmenu.menu.draw = DynamicMenu_Draw;
	s_dynamicmenu.menu.fullscreen = fullscreen;
	s_dynamicmenu.menu.wrapAround = wrapAround;

	s_dynamicmenu.depth = 0;

	trap_Key_SetCatcher( KEYCATCH_UI );
	uis.menusp = 0;
	uis.cursorx = 50;
	uis.cursory = 240;

	for ( i = 0; i < MAX_DYNAMIC_ITEMS; i++ ) {
		s_dynamicmenu.item[i].generic.type = MTYPE_PTEXT;
		s_dynamicmenu.item[i].generic.flags = QMF_PULSEIFFOCUS | QMF_HIDDEN | QMF_INACTIVE | QMF_NODEFAULTINIT;
		s_dynamicmenu.item[i].generic.ownerdraw = DynamicMenu_DrawItem;
		s_dynamicmenu.item[i].generic.callback = DynamicMenu_Event;
		s_dynamicmenu.item[i].generic.id = i;
		s_dynamicmenu.item[i].string = s_dynamicmenu.data[i].text;
		s_dynamicmenu.item[i].style = UI_LEFT | UI_SMALLFONT | UI_DROPSHADOW;
		s_dynamicmenu.item[i].color = color_red;

		Menu_AddItem( &s_dynamicmenu.menu, &s_dynamicmenu.item[i] );
	}

	DynamicMenu_ServerItemList();
	UI_PushMenu( &s_dynamicmenu.menu );
}
