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
// ui_startserver_items.c -- UI Enhanced v1.0 Start Server Items / In-Game Disable Items page
//
#include "ui_startserver_q3.h"

#define ITEMS_BACK0				"menu/art/back_0"
#define ITEMS_BACK1				"menu/art/back_1"
#define ITEMS_ACCEPT0			"menu/art/accept_0"
#define ITEMS_ACCEPT1			"menu/art/accept_1"
#define ITEMS_RESET0			"menu/art/reset_0"
#define ITEMS_RESET1			"menu/art/reset_1"

#define ID_ITEM_GAMETYPE		401
#define ID_ITEM_RESET			402
#define ID_ITEM_CLEAR			403
#define ID_ITEMINGAME_CANCEL	430
#define ID_ITEMINGAME_ACCEPT	431

typedef struct {
	const char			*name;
	int					ident;
	int					unused;
	menuradiobutton_s	*control;
} itemnode_t;

typedef struct {
	int			group;
	itemnode_t	*list;
	int			size;
} itemgroup_t;

typedef struct {
	itemgroup_t	*group;
	int			column;
	const char	*title;
	int			titlex;
	int			titley;
	int			sync;
} groupposition_t;

typedef struct {
	int			group;
	const char	*name;
	menulist_s	*control;
} groupcontrol_t;

typedef struct {
	menuradiobutton_s	control;
	itemnode_t			*item;
	int					bg_index;
} itemradionode_t;

typedef struct {
	menuframework_s		menu;
	commoncontrols_t	common;

	menutext_s			banner;
	menubitmap_s		back;
	menubitmap_s		accept;
	menutext_s			info;

	menulist_s			gameType;
	menubitmap_s		gameTypeIcon;

	menulist_s			grouptype[ITEMGROUP_COUNT];
	itemradionode_t		itemCtrl[ITEM_COUNT];
	menubitmap_s		reset;

	qboolean			ingame;
	int					num_groupcontrols;
	int					num_itemcontrols;
	int					unused_pad;
	qboolean			*enabled;
	int					*groupstate;
} itemcontrols_t;

static itemcontrols_t s_itemcontrols;
static qboolean s_ingame_enabled[ITEM_COUNT];
static int s_ingame_groupstate[ITEMGROUP_COUNT];

static itemnode_t weapon_items[8] = {
	{ "M/gun:",		0, 0, NULL },
	{ "Shotgun:",	1, 0, NULL },
	{ "Grenade:",	2, 0, NULL },
	{ "Rocket:",	3, 0, NULL },
	{ "Plasma:",	4, 0, NULL },
	{ "Lightning:",	5, 0, NULL },
	{ "Railgun:",	6, 0, NULL },
	{ "BFG10k:",	7, 0, NULL }
};

static itemnode_t ammo_items[8] = {
	{ "bullets:",		8,  0, NULL },
	{ "shells:",		9,  0, NULL },
	{ "pineapples:",	10, 0, NULL },
	{ "rockets:",		11, 0, NULL },
	{ "cells:",			12, 0, NULL },
	{ "charge:",		13, 0, NULL },
	{ "slugs:",			14, 0, NULL },
	{ "bfg plasma:",	15, 0, NULL }
};

static itemgroup_t group_weapon = { ITEMGROUP_WEAPON, weapon_items, 8 };
static itemgroup_t group_ammo = { ITEMGROUP_AMMO, ammo_items, 8 };

static itemnode_t health1_items[2] = {
	{ "Mega:",		16, 0, NULL },
	{ "Green +5:",	17, 0, NULL }
};

static itemnode_t health2_items[2] = {
	{ "Yellow +25:",	18, 0, NULL },
	{ "Gold +50:",		19, 0, NULL }
};

static itemgroup_t group_health1 = { ITEMGROUP_HEALTH, health1_items, 2 };
static itemgroup_t group_health2 = { ITEMGROUP_HEALTH, health2_items, 2 };

static itemnode_t armour1_items[2] = {
	{ "Red +100:",		20, 0, NULL },
	{ "Yellow +50:",	21, 0, NULL }
};

static itemnode_t armour2_items[1] = {
	{ "Shard +5:",		22, 0, NULL }
};

static itemgroup_t group_armour1 = { ITEMGROUP_ARMOUR, armour1_items, 2 };
static itemgroup_t group_armour2 = { ITEMGROUP_ARMOUR, armour2_items, 1 };

static itemnode_t powerup1_items[3] = {
	{ "Quad:",		23, 0, NULL },
	{ "Regen:",		24, 0, NULL },
	{ "Haste:",		25, 0, NULL }
};

static itemnode_t powerup2_items[3] = {
	{ "Battlesuit:",	26, 0, NULL },
	{ "Invisible:",		27, 0, NULL },
	{ "Flight:",		28, 0, NULL }
};

static itemgroup_t group_powerup1 = { ITEMGROUP_POWERUPS, powerup1_items, 3 };
static itemgroup_t group_powerup2 = { ITEMGROUP_POWERUPS, powerup2_items, 3 };

static itemnode_t holdable1_items[1] = {
	{ "Medkit:",		29, 0, NULL }
};

static itemnode_t holdable2_items[1] = {
	{ "Teleporter:",	30, 0, NULL }
};

static itemgroup_t group_holdable1 = { ITEMGROUP_HOLDABLES, holdable1_items, 1 };
static itemgroup_t group_holdable2 = { ITEMGROUP_HOLDABLES, holdable2_items, 1 };

static groupposition_t item_layout[10] = {
	{ &group_weapon,	0, "Weapons",	0, 0, 1 },
	{ &group_ammo,		1, NULL,		0, 0, 0 },
	{ &group_health1,	0, "Health",	0, 0, 1 },
	{ &group_health2,	1, NULL,		0, 0, 0 },
	{ &group_armour1,	2, "Armour",	0, 0, 2 },
	{ &group_armour2,	3, NULL,		0, 0, 0 },
	{ &group_powerup1,	2, "Powerups",	0, 0, 2 },
	{ &group_powerup2,	3, NULL,		0, 0, 0 },
	{ &group_holdable1,	2, "Holdables",	0, 0, 2 },
	{ &group_holdable2,	3, NULL,		0, 0, 0 }
};

static int item_layout_count = 10;

static groupcontrol_t itemgroup_list[ITEMGROUP_COUNT] = {
	{ ITEMGROUP_WEAPON,		"Weapon:",		NULL },
	{ ITEMGROUP_AMMO,		"Ammo:",		NULL },
	{ ITEMGROUP_HEALTH,		"Health:",		NULL },
	{ ITEMGROUP_ARMOUR,		"Armour:",		NULL },
	{ ITEMGROUP_POWERUPS,	"Powerups:",	NULL },
	{ ITEMGROUP_HOLDABLES,	"Holdables:",	NULL }
};

static int itemgroup_list_count = ITEMGROUP_COUNT;

static const char *itemgroup_names[] = {
	"All",
	"Custom",
	"Hidden",
	NULL
};

/*
=================
StartServer_ItemPage_SetControlState
=================
*/
static void StartServer_ItemPage_SetControlState( void ) {
	int i, j, gs, val;
	itemgroup_t *g;

	for ( i = 0; i < itemgroup_list_count; i++ ) {
		itemgroup_list[i].control->curvalue = s_itemcontrols.groupstate[ itemgroup_list[i].group ];
	}

	for ( i = 0; i < item_layout_count; i++ ) {
		g = item_layout[i].group;
		if ( !g ) {
			continue;
		}
		val = 1;
		gs = s_itemcontrols.groupstate[g->group];
		if ( gs == ALLGROUPS_HIDDEN ) {
			val = 0;
		}
		for ( j = 0; j < g->size; j++ ) {
			if ( gs == ALLGROUPS_CUSTOM ) {
				val = s_itemcontrols.enabled[ g->list[j].ident ];
			}
			g->list[j].control->curvalue = val;
		}
	}
}

/*
=================
StartServer_ItemPage_GroupStatus
=================
*/
static int StartServer_ItemPage_GroupStatus( itemnode_t *list, int size ) {
	qboolean first;
	int state, i;

	if ( size == 0 ) {
		return ALLGROUPS_ENABLED;
	}

	state = ALLGROUPS_ENABLED;
	first = s_itemcontrols.enabled[ list[0].ident ];
	if ( !first ) {
		state = ALLGROUPS_HIDDEN;
	}

	for ( i = 0; i < size; i++ ) {
		if ( first != s_itemcontrols.enabled[ list[i].ident ] ) {
			return ALLGROUPS_CUSTOM;
		}
	}

	return state;
}

/*
=================
StartServer_ItemPage_InGameLoad
=================
*/
static void StartServer_ItemPage_InGameLoad( void ) {
	int i, j, val, status;
	int groupval;
	qboolean first;
	itemgroup_t *g;

	s_itemcontrols.enabled = s_ingame_enabled;
	s_itemcontrols.groupstate = s_ingame_groupstate;

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		val = (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( va( "disable_%s", serveritemlist[i].mapitem ) ) );
		if ( val ) {
			s_itemcontrols.enabled[i] = qfalse;
		} else {
			s_itemcontrols.enabled[i] = qtrue;
		}
	}

	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		s_itemcontrols.groupstate[i] = ALLGROUPS_CUSTOM;
	}

	for ( i = 0; i < itemgroup_list_count; i++ ) {
		if ( !itemgroup_list[i].control ) {
			continue;
		}
		first = qfalse;
		for ( j = 0; j < item_layout_count; j++ ) {
			g = item_layout[j].group;
			if ( g->group != itemgroup_list[i].group ) {
				continue;
			}
			status = StartServer_ItemPage_GroupStatus( g->list, g->size );
			if ( first ) {
				groupval = status;
				first = qfalse;
			} else if ( status != groupval ) {
				groupval = ALLGROUPS_CUSTOM;
			}
		}
		s_itemcontrols.groupstate[ itemgroup_list[i].group ] = groupval;
	}

	StartServer_ItemPage_SetControlState();
}

/*
=================
StartServer_ItemPage_InGameSave
=================
*/
static void StartServer_ItemPage_InGameSave( void ) {
	int i, j, gs, disable, ident;
	itemgroup_t *g;

	for ( i = 0; i < item_layout_count; i++ ) {
		g = item_layout[i].group;
		if ( !g ) {
			continue;
		}
		disable = 0;
		gs = s_itemcontrols.groupstate[g->group];
		if ( gs == ALLGROUPS_HIDDEN ) {
			disable = 1;
		}
		for ( j = 0; j < g->size; j++ ) {
			ident = g->list[j].ident;
			if ( gs == ALLGROUPS_CUSTOM ) {
				disable = 1;
				if ( s_itemcontrols.enabled[ident] ) {
					disable = 0;
				}
			}
			trap_Cvar_Set( va( "disable_%s", serveritemlist[ident].mapitem ), va( "%i", disable ) );
		}
	}
}

/*
=================
StartServer_ItemPage_InGameEvent
=================
*/
static void StartServer_ItemPage_InGameEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_ITEMINGAME_CANCEL:
		UI_PopMenu();
		break;
	case ID_ITEMINGAME_ACCEPT:
		StartServer_ItemPage_InGameSave();
		UI_PopMenu();
		break;
	}
}

/*
=================
StartServer_ItemPage_Cache
=================
*/
void StartServer_ItemPage_Cache( void ) {
	if ( s_itemcontrols.ingame ) {
		trap_R_RegisterShaderNoMip( ITEMS_BACK0 );
		trap_R_RegisterShaderNoMip( ITEMS_BACK1 );
		trap_R_RegisterShaderNoMip( ITEMS_ACCEPT0 );
		trap_R_RegisterShaderNoMip( ITEMS_ACCEPT1 );
	}
	trap_R_RegisterShaderNoMip( ITEMS_RESET0 );
	trap_R_RegisterShaderNoMip( ITEMS_RESET1 );
}

/*
=================
StartServer_ItemPage_ResetAll
=================
*/
static void StartServer_ItemPage_ResetAll( qboolean enabled ) {
	int i;

	for ( i = 0; i < ITEM_COUNT; i++ ) {
		s_itemcontrols.enabled[i] = enabled;
	}
	for ( i = 0; i < ITEMGROUP_COUNT; i++ ) {
		s_itemcontrols.groupstate[i] = ALLGROUPS_CUSTOM;
	}
	StartServer_ItemPage_SetControlState();
}

/*
=================
StartServer_ItemPage_UnusedStub
=================
*/
static void StartServer_ItemPage_UnusedStub( void ) {
}

/*
=================
StartServer_ItemPage_UpdateInterface
=================
*/
static void StartServer_ItemPage_UpdateInterface( void ) {
	int i, j, count, gs;
	itemgroup_t *g;
	itemnode_t *item;
	menuradiobutton_s *rb;

	if ( !s_itemcontrols.ingame ) {
		StartServer_SetIconFromGameType( &s_itemcontrols.gameTypeIcon, s_scriptdata.gametype, qfalse );
	}

	for ( i = 0; i < itemgroup_list_count; i++ ) {
		gs = itemgroup_list[i].control->curvalue;
		for ( j = 0; j < item_layout_count; j++ ) {
			g = item_layout[j].group;
			if ( !g || g->group != itemgroup_list[i].group ) {
				continue;
			}
			item = g->list;
			count = g->size;
			while ( count > 0 ) {
				rb = item->control;
				switch ( gs ) {
				case ALLGROUPS_ENABLED:
					rb->generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
					rb->curvalue = 1;
					break;
				case ALLGROUPS_HIDDEN:
					rb->generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
					rb->curvalue = 0;
					break;
				case ALLGROUPS_CUSTOM:
					rb->generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
					rb->curvalue = s_itemcontrols.enabled[item->ident];
					break;
				}
				item++;
				count--;
			}
		}
	}

	StartServer_CheckFightReady( &s_itemcontrols.common );
}

/*
=================
StartServer_ItemPage_Save
=================
*/
static void StartServer_ItemPage_Save( void ) {
	StartServer_SaveScriptData();
}

/*
=================
StartServer_ItemPage_Load
=================
*/
static void StartServer_ItemPage_Load( void ) {
	s_itemcontrols.enabled = s_scriptdata.item.enabled;
	s_itemcontrols.groupstate = s_scriptdata.item.groupstate;
	s_itemcontrols.gameType.curvalue = gametype_remap2[s_scriptdata.gametype];
	StartServer_ItemPage_SetControlState();
}

/*
=================
StartServer_ItemPage_CommonEvent
=================
*/
static void StartServer_ItemPage_CommonEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	StartServer_ItemPage_Save();

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_SERVERCOMMON_SERVER:
		StartServer_ServerPage_MenuInit();
		break;
	case ID_SERVERCOMMON_ITEMS:
		break;
	case ID_SERVERCOMMON_BOTS:
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_MAPS:
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_BACK:
		UI_PopMenu();
		UI_PopMenu();
		UI_PopMenu();
		break;
	case ID_SERVERCOMMON_FIGHT:
		StartServer_CreateServer( NULL );
		break;
	}
}

/*
=================
StartServer_ItemPage_DrawItem
=================
*/
static void StartServer_ItemPage_DrawItem( void *self ) {
	menuradiobutton_s *rb;
	int x, y, style;
	qboolean focus;
	vec4_t iconcolor;
	float *color;
	const char *iconname;
	qhandle_t icon;

	rb = (menuradiobutton_s *)self;
	x = rb->generic.x;
	y = rb->generic.y;

	iconcolor[0] = 1.0f;
	iconcolor[1] = 1.0f;
	iconcolor[2] = 1.0f;
	iconcolor[3] = 1.0f;

	iconname = bg_itemlist[ s_itemcontrols.itemCtrl[rb->generic.id].bg_index ].icon;
	icon = trap_R_RegisterShaderNoMip( va( "uie_%s", iconname ) );
	if ( !icon )
		icon = trap_R_RegisterShaderNoMip( iconname );

	focus = ( rb->generic.parent->cursor == rb->generic.menuPosition ) ? qtrue : qfalse;

	if ( rb->generic.flags & QMF_GRAYED ) {
		iconcolor[3] = 0.3f;
		color = text_color_disabled;
		style = UI_LEFT | UI_SMALLFONT;
	} else if ( focus ) {
		color = text_color_highlight;
		style = UI_LEFT | UI_SMALLFONT | UI_PULSE;
	} else {
		color = text_color_normal;
		style = UI_LEFT | UI_SMALLFONT;
	}

	if ( rb->generic.name ) {
		UI_DrawString( x - 8, y, rb->generic.name, UI_RIGHT | UI_SMALLFONT, color );
	}

	if ( !rb->curvalue ) {
		iconcolor[3] = 0.3f;
		UI_DrawString( x + 16, y, "off", style, color );
	} else {
		UI_DrawString( x + 16, y, "on", style, color );
	}

	trap_R_SetColor( iconcolor );
	UI_DrawHandlePic( (float)( x - 5 ), (float)y, 16.0f, 16.0f, icon );
	trap_R_SetColor( NULL );
}

/*
=================
StartServer_ItemPage_MenuDraw
=================
*/
static void StartServer_ItemPage_MenuDraw( void ) {
	int i, style;

	if ( uis.firstdraw ) {
		if ( s_itemcontrols.ingame ) {
			StartServer_ItemPage_InGameLoad();
		} else {
			StartServer_ItemPage_Load();
		}
		StartServer_ItemPage_UpdateInterface();
	}

	StartServer_BackgroundDraw( qfalse );

	style = UI_LEFT | UI_SMALLFONT | UI_DROPSHADOW | UI_INVERSE;
	for ( i = 0; i < item_layout_count; i++ ) {
		if ( !item_layout[i].title ) {
			continue;
		}
		UI_DrawProportionalString( item_layout[i].titlex, item_layout[i].titley, item_layout[i].title, style, color_red );
	}

	Menu_Draw( &s_itemcontrols.menu );
}

/*
=================
StartServer_ItemPage_SpinEvent
=================
*/
static void StartServer_ItemPage_SpinEvent( void *ptr, int event ) {
	menulist_s *l;
	itemnode_t *node;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	l = (menulist_s *)ptr;
	node = s_itemcontrols.itemCtrl[l->generic.id].item;
	if ( node ) {
		s_itemcontrols.groupstate[node->ident] = l->curvalue;
	}
	StartServer_ItemPage_UpdateInterface();
}

/*
=================
StartServer_ItemPage_RadioEvent
=================
*/
static void StartServer_ItemPage_RadioEvent( void *ptr, int event ) {
	menuradiobutton_s *rb;
	itemnode_t *node;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	rb = (menuradiobutton_s *)ptr;
	node = s_itemcontrols.itemCtrl[rb->generic.id].item;
	if ( node ) {
		s_itemcontrols.enabled[node->ident] = rb->curvalue;
	}
}

/*
=================
StartServer_ItemPage_ResetEvent
=================
*/
static void StartServer_ItemPage_ResetEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_ITEM_RESET:
		StartServer_ItemPage_ResetAll( qtrue );
		StartServer_ItemPage_UpdateInterface();
		break;
	case ID_ITEM_CLEAR:
		StartServer_ItemPage_ResetAll( qfalse );
		StartServer_ItemPage_UpdateInterface();
		break;
	}
}

/*
=================
StartServer_ItemPage_Event
=================
*/
static void StartServer_ItemPage_Event( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_ITEM_GAMETYPE:
		StartServer_SaveScriptData();
		StartServer_LoadScriptDataFromType( gametype_remap[s_itemcontrols.gameType.curvalue] );
		StartServer_ItemPage_SetControlState();
		StartServer_ItemPage_UpdateInterface();
		break;
	}
}

/*
=================
StartServer_ItemPage_MenuKey
=================
*/
static sfxHandle_t StartServer_ItemPage_MenuKey( int key ) {
	switch ( key ) {
	case K_MOUSE2:
	case K_ESCAPE:
		if ( !s_itemcontrols.ingame ) {
			StartServer_ItemPage_Save();
			UI_PopMenu();
			UI_PopMenu();
		}
		break;
	}
	return Menu_DefaultKey( &s_itemcontrols.menu, key );
}

/*
=================
StartServer_ItemPage_FindBGItemIndex
=================
*/
static int StartServer_ItemPage_FindBGItemIndex( const char *classname ) {
	int i;

	for ( i = 0; i < bg_numItems; i++ ) {
		if ( !Q_stricmp( classname, bg_itemlist[i].classname ) ) {
			return i;
		}
	}

	Com_Printf( "bg_itemlist, unknown type: %s\n", classname );
	return 0;
}

/*
=================
StartServer_ItemPage_InitGroupControls
=================
*/
static void StartServer_ItemPage_InitGroupControls( int y ) {
	int i, x, dy;

	s_itemcontrols.num_groupcontrols = 0;
	for ( i = 0; i < itemgroup_list_count; i++ ) {
		x = ( i / 2 ) * SMALLCHAR_WIDTH * 22 - 176 + 320;
		dy = ( i % 2 ) * LINE_HEIGHT;

		s_itemcontrols.grouptype[i].generic.type		= MTYPE_SPINCONTROL;
		s_itemcontrols.grouptype[i].generic.id			= i;
		s_itemcontrols.grouptype[i].generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_itemcontrols.grouptype[i].generic.callback	= StartServer_ItemPage_SpinEvent;
		s_itemcontrols.grouptype[i].generic.x			= x;
		s_itemcontrols.grouptype[i].generic.y			= y + dy;
		s_itemcontrols.grouptype[i].generic.name		= itemgroup_list[i].name;
		s_itemcontrols.grouptype[i].itemnames			= itemgroup_names;

		itemgroup_list[i].control = &s_itemcontrols.grouptype[i];
		s_itemcontrols.num_groupcontrols++;
	}
}

/*
=================
StartServer_ItemPage_InitGroup
=================
*/
static int StartServer_ItemPage_InitGroup( groupposition_t *pos, int y ) {
	itemgroup_t *g;
	int x, dy, i, ident, idx;
	iteminfo_t *sitem;

	g = pos->group;
	if ( !g ) {
		return 0;
	}

	x = pos->column * 160;
	if ( pos->title ) {
		pos->titlex = x + 8;
		pos->titley = (int)( y - PROP_HEIGHT * UI_ProportionalSizeScale( UI_SMALLFONT ) );
	}

	dy = 0;
	for ( i = 0; i < g->size; i++, dy += LINE_HEIGHT ) {
		ident = g->list[i].ident;
		sitem = &serveritemlist[ident];
		if ( sitem->group != g->group ) {
			Com_Printf( "Item in wrong group: %s expected %i, got %i\n", sitem->mapitem, g->group, sitem->group );
		}

		idx = s_itemcontrols.num_itemcontrols;
		s_itemcontrols.itemCtrl[idx].control.generic.type		= MTYPE_RADIOBUTTON;
		s_itemcontrols.itemCtrl[idx].control.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_itemcontrols.itemCtrl[idx].control.generic.name		= g->list[i].name;
		s_itemcontrols.itemCtrl[idx].control.generic.callback	= StartServer_ItemPage_RadioEvent;
		s_itemcontrols.itemCtrl[idx].control.generic.ownerdraw	= StartServer_ItemPage_DrawItem;
		s_itemcontrols.itemCtrl[idx].control.generic.id			= idx;
		s_itemcontrols.itemCtrl[idx].control.generic.x			= x + 104;
		s_itemcontrols.itemCtrl[idx].control.generic.y			= y + dy;

		s_itemcontrols.itemCtrl[idx].item = &g->list[i];
		s_itemcontrols.itemCtrl[idx].bg_index = StartServer_ItemPage_FindBGItemIndex( serveritemlist[ident].mapitem );
		g->list[i].control = &s_itemcontrols.itemCtrl[idx].control;

		s_itemcontrols.num_itemcontrols++;
	}

	dy += 3 * LINE_HEIGHT;
	return dy;
}

/*
=================
StartServer_ItemPage_InitItemControls
=================
*/
static int StartServer_ItemPage_InitItemControls( int y ) {
	int col_y[4];
	int i, maxy, col;

	for ( i = 0; i < 4; i++ ) {
		col_y[i] = y;
	}

	for ( i = 0; i < item_layout_count; i++ ) {
		switch ( item_layout[i].sync ) {
		case 0:
			break;
		case 1:
			if ( col_y[0] > col_y[1] ) {
				col_y[1] = col_y[0];
			} else if ( col_y[1] > col_y[0] ) {
				col_y[0] = col_y[1];
			}
			break;
		case 2:
			if ( col_y[3] > col_y[2] ) {
				col_y[2] = col_y[3];
			} else if ( col_y[2] > col_y[3] ) {
				col_y[3] = col_y[2];
			}
			break;
		}

		col = item_layout[i].column;
		col_y[col] += StartServer_ItemPage_InitGroup( &item_layout[i], col_y[col] );
	}

	maxy = 0;
	for ( i = 0; i < 4; i++ ) {
		if ( col_y[i] > maxy ) {
			maxy = col_y[i];
		}
	}
	return maxy;
}

/*
=================
StartServer_ItemPage_MenuInit
=================
*/
void StartServer_ItemPage_MenuInit( qboolean ingame ) {
	menuframework_s *menu;
	int y, i;

	memset( &s_itemcontrols, 0, sizeof( itemcontrols_t ) );

	StartServer_MapPage_Cache();

	menu = &s_itemcontrols.menu;
	menu->key = StartServer_ItemPage_MenuKey;
	menu->wrapAround = qtrue;
	menu->fullscreen = qtrue;
	menu->draw = StartServer_ItemPage_MenuDraw;

	y = GAMETYPECOLUMN_Y;
	s_itemcontrols.ingame = ingame;

	if ( ingame ) {
		s_itemcontrols.banner.generic.type	= MTYPE_BTEXT;
		s_itemcontrols.banner.generic.x		= 320;
		s_itemcontrols.banner.generic.y		= 4;
		s_itemcontrols.banner.string		= "DISABLE ITEMS";
		s_itemcontrols.banner.color			= color_red;
		s_itemcontrols.banner.style			= UI_CENTER;

		s_itemcontrols.back.generic.type		= MTYPE_BITMAP;
		s_itemcontrols.back.generic.name		= ITEMS_BACK0;
		s_itemcontrols.back.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
		s_itemcontrols.back.generic.callback	= StartServer_ItemPage_InGameEvent;
		s_itemcontrols.back.generic.id			= ID_ITEMINGAME_CANCEL;
		s_itemcontrols.back.generic.x			= 0;
		s_itemcontrols.back.generic.y			= 416;
		s_itemcontrols.back.width				= 128;
		s_itemcontrols.back.height				= 64;
		s_itemcontrols.back.focuspic			= ITEMS_BACK1;

		s_itemcontrols.accept.generic.type		= MTYPE_BITMAP;
		s_itemcontrols.accept.generic.name		= ITEMS_ACCEPT0;
		s_itemcontrols.accept.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
		s_itemcontrols.accept.generic.callback	= StartServer_ItemPage_InGameEvent;
		s_itemcontrols.accept.generic.id		= ID_ITEMINGAME_ACCEPT;
		s_itemcontrols.accept.generic.x			= 512;
		s_itemcontrols.accept.generic.y			= 416;
		s_itemcontrols.accept.width				= 128;
		s_itemcontrols.accept.height			= 64;
		s_itemcontrols.accept.focuspic			= ITEMS_ACCEPT1;

		s_itemcontrols.info.generic.type	= MTYPE_PTEXT;
		s_itemcontrols.info.generic.flags	= QMF_INACTIVE;
		s_itemcontrols.info.generic.x		= 320;
		s_itemcontrols.info.generic.y		= 380;
		s_itemcontrols.info.string			= "Requires RESTART or NEXT MAP";
		s_itemcontrols.info.color			= color_red;
		s_itemcontrols.info.style			= UI_CENTER | UI_SMALLFONT;

		Menu_AddItem( menu, &s_itemcontrols.banner );
		Menu_AddItem( menu, &s_itemcontrols.back );
		Menu_AddItem( menu, &s_itemcontrols.accept );
		Menu_AddItem( menu, &s_itemcontrols.info );

		y -= LINE_HEIGHT;
	} else {
		StartServer_CommonControls_Init( menu, &s_itemcontrols.common, StartServer_ItemPage_CommonEvent, SERVERPAGE_ITEMS );

		s_itemcontrols.gameType.generic.type		= MTYPE_SPINCONTROL;
		s_itemcontrols.gameType.generic.id			= ID_ITEM_GAMETYPE;
		s_itemcontrols.gameType.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
		s_itemcontrols.gameType.generic.callback	= StartServer_ItemPage_Event;
		s_itemcontrols.gameType.generic.x			= 320;
		s_itemcontrols.gameType.generic.y			= y;
		s_itemcontrols.gameType.generic.name		= "Game Type:";
		s_itemcontrols.gameType.itemnames			= gametype_items;

		s_itemcontrols.gameTypeIcon.generic.type	= MTYPE_BITMAP;
		s_itemcontrols.gameTypeIcon.generic.flags	= QMF_INACTIVE;
		s_itemcontrols.gameTypeIcon.generic.x		= GAMETYPEICON_X;
		s_itemcontrols.gameTypeIcon.generic.y		= y;
		s_itemcontrols.gameTypeIcon.width			= 32;
		s_itemcontrols.gameTypeIcon.height			= 32;

		Menu_AddItem( menu, &s_itemcontrols.gameType );
		Menu_AddItem( menu, &s_itemcontrols.gameTypeIcon );

		y += 2 * LINE_HEIGHT;
	}

	s_itemcontrols.reset.generic.type		= MTYPE_BITMAP;
	s_itemcontrols.reset.generic.name		= ITEMS_RESET0;
	s_itemcontrols.reset.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_itemcontrols.reset.generic.callback	= StartServer_ItemPage_ResetEvent;
	s_itemcontrols.reset.generic.id			= ID_ITEM_RESET;
	s_itemcontrols.reset.generic.x			= 256;
	s_itemcontrols.reset.generic.y			= 416;
	s_itemcontrols.reset.width				= 128;
	s_itemcontrols.reset.height				= 64;
	s_itemcontrols.reset.focuspic			= ITEMS_RESET1;

	s_itemcontrols.num_itemcontrols = 0;
	s_itemcontrols.num_groupcontrols = 0;

	StartServer_ItemPage_InitGroupControls( y );
	y += 4 * LINE_HEIGHT;
	y = StartServer_ItemPage_InitItemControls( y );

	Menu_AddItem( menu, &s_itemcontrols.reset );

	for ( i = 0; i < s_itemcontrols.num_groupcontrols; i++ ) {
		Menu_AddItem( menu, &s_itemcontrols.grouptype[i] );
	}
	for ( i = 0; i < s_itemcontrols.num_itemcontrols; i++ ) {
		Menu_AddItem( menu, &s_itemcontrols.itemCtrl[i].control );
	}

	UI_PushMenu( &s_itemcontrols.menu );
}

/*
=================
UI_DisableItemsMenu
=================
*/
void UI_DisableItemsMenu( void ) {
	StartServer_ItemPage_MenuInit( qtrue );
}
