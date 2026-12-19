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
// ui_startserver_botselect.c -- UI Enhanced v1.0 Bot Select grid / list / multi-select menu
//
#include "ui_startserver_q3.h"

#define BOTSELECT_BACK0				"menu/art/back_0"
#define BOTSELECT_BACK1				"menu/art/back_1"
#define BOTSELECT_ACCEPT0			"menu/art/accept_0"
#define BOTSELECT_ACCEPT1			"menu/art/accept_1"
#define BOTSELECT_SELECT			"menu/art/opponents_select"
#define BOTSELECT_SELECTED			"menu/art/opponents_selected"
#define BOTSELECT_ARROWS			"menu/art/gs_arrows_0"
#define BOTSELECT_ARROWSL			"menu/art/gs_arrows_l"
#define BOTSELECT_ARROWSR			"menu/art/gs_arrows_r"
#define BOTSELECT_SMALLSELECTED		"menu/uie_art/opponents_smallselected"

#define BOTS_PER_GRID				16
#define BOTS_PER_LIST				36
#define MAX_BOTSELECT_MULTI			15
#define MAX_BOTSELECT_BOTS			1024

#define ID_BOTSEL_VIEWLIST			1
#define ID_BOTSEL_LEFT				2
#define ID_BOTSEL_RIGHT				3
#define ID_BOTSEL_BACK				4
#define ID_BOTSEL_GO				5
#define ID_BOTSEL_MULTISEL			6

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		pics[BOTS_PER_GRID];
	menubitmap_s		arrows;
	menubitmap_s		left;
	menubitmap_s		right;
	menubitmap_s		go;
	menubitmap_s		back;
	menulist_s			list;
	menuradiobutton_s	viewlist;
	menuradiobutton_s	multisel;

	int					botsPerPage;
	int					slot;
	int					numBots;
	int					page;
	int					numpages;
	int					selectedmodel;
	int					sortedBotNums[MAX_BOTSELECT_BOTS];
	char				boticons[BOTS_PER_LIST][MAX_QPATH];
	char				botnames[BOTS_PER_LIST][16];
	int					numMultiSel;
	int					multiSel[MAX_BOTSELECT_MULTI];
	float				*botcolor[BOTS_PER_LIST];
	const char			*botname_ptrs[BOTS_PER_LIST];
} botSelectInfo_t;

static botSelectInfo_t s_botselect;
static vec4_t botsel_listIconColor = { 1.0f, 1.0f, 1.0f, 0.7f };

/*
=================
UI_BotSelectMenu_SortCompare
=================
*/
static int QDECL UI_BotSelectMenu_SortCompare( const void *arg1, const void *arg2 ) {
	int num1, num2;
	const char *info1;
	const char *info2;
	const char *name1;
	const char *name2;

	num1 = *(const int *)arg1;
	num2 = *(const int *)arg2;

	info1 = UI_GetBotInfoByNumber( num1 );
	info2 = UI_GetBotInfoByNumber( num2 );

	name1 = Info_ValueForKey( info1, "name" );
	name2 = Info_ValueForKey( info2, "name" );

	return Q_stricmp( name1, name2 );
}

/*
=================
BotSelect_IsSelectedOnPage
=================
*/
static qboolean BotSelect_IsSelectedOnPage( void ) {
	int start;

	if ( s_botselect.selectedmodel == -1 ) {
		return qfalse;
	}

	start = s_botselect.page * s_botselect.botsPerPage;
	if ( s_botselect.selectedmodel < start ) {
		return qfalse;
	}
	if ( s_botselect.selectedmodel >= start + s_botselect.botsPerPage ) {
		return qfalse;
	}

	return qtrue;
}

/*
=================
BotSelect_Accept
=================
*/
static void BotSelect_Accept( void ) {
	int slot, team, i;
	const char *info;
	char *name;

	if ( s_botselect.multisel.curvalue ) {
		slot = s_botselect.slot;
		team = StartServer_SlotTeam( slot );
		if ( !team ) {
			return;
		}
		for ( i = 0; i < s_botselect.numMultiSel; i++, slot++ ) {
			if ( StartServer_SlotTeam( slot ) != team ) {
				return;
			}
			info = UI_GetBotInfoByNumber( s_botselect.sortedBotNums[s_botselect.multiSel[i]] );
			name = Info_ValueForKey( info, "name" );
			if ( i == 0 ) {
				StartServer_SetNamedBot( slot, name );
			} else {
				StartServer_InsertNamedBot( slot, name );
			}
		}
	} else {
		if ( s_botselect.selectedmodel == -1 ) {
			return;
		}
		info = UI_GetBotInfoByNumber( s_botselect.sortedBotNums[s_botselect.selectedmodel] );
		name = Info_ValueForKey( info, "name" );
		StartServer_SetNamedBot( s_botselect.slot, name );
	}
}

/*
=================
BotSelect_ToggleSelect
=================
*/
static void BotSelect_ToggleSelect( int idx ) {
	int i, j;

	if ( !s_botselect.multisel.curvalue ) {
		if ( s_botselect.selectedmodel == idx ) {
			s_botselect.selectedmodel = -1;
		} else {
			s_botselect.selectedmodel = idx;
		}
		return;
	}

	for ( i = 0; i < s_botselect.numMultiSel; i++ ) {
		if ( s_botselect.multiSel[i] == idx ) {
			for ( j = i; j < s_botselect.numMultiSel - 1; j++ )
				s_botselect.multiSel[j] = s_botselect.multiSel[j + 1];
			s_botselect.numMultiSel--;
			return;
		}
	}

	if ( s_botselect.numMultiSel == MAX_BOTSELECT_MULTI ) {
		return;
	}

	s_botselect.multiSel[s_botselect.numMultiSel] = idx;
	s_botselect.numMultiSel++;
	s_botselect.selectedmodel = idx;
}

/*
=================
BotSelect_UpdateMultiSel
=================
*/
static void BotSelect_UpdateMultiSel( void ) {
	trap_Cvar_SetValue( "uie_bot_multisel", s_botselect.multisel.curvalue );

	if ( !s_botselect.multisel.curvalue ) {
		if ( s_botselect.numMultiSel ) {
			s_botselect.selectedmodel = s_botselect.multiSel[0];
		} else {
			s_botselect.selectedmodel = -1;
		}
	} else {
		if ( s_botselect.selectedmodel == -1 ) {
			s_botselect.numMultiSel = 0;
		} else if ( s_botselect.numMultiSel == 0 ) {
			BotSelect_ToggleSelect( s_botselect.selectedmodel );
		} else if ( s_botselect.selectedmodel != s_botselect.multiSel[0] ) {
			s_botselect.multiSel[0] = s_botselect.selectedmodel;
			s_botselect.numMultiSel = 1;
		}
	}
}

/*
=================
BotSelect_UpdateViewList
=================
*/
static void BotSelect_UpdateViewList( void ) {
	if ( s_botselect.viewlist.curvalue ) {
		s_botselect.botsPerPage = BOTS_PER_LIST;
	} else {
		s_botselect.botsPerPage = BOTS_PER_GRID;
	}
	s_botselect.numpages = s_botselect.numBots / s_botselect.botsPerPage;
	if ( s_botselect.numBots % s_botselect.botsPerPage ) {
		s_botselect.numpages++;
	}
	trap_Cvar_SetValue( "uie_bot_list", s_botselect.viewlist.curvalue );
}

/*
=================
UI_BotSelectMenu_BuildList
=================
*/
static void UI_BotSelectMenu_BuildList( void ) {
	int n;

	s_botselect.numBots = UI_GetNumBots();
	for ( n = 0; n < s_botselect.numBots; n++ ) {
		s_botselect.sortedBotNums[n] = n;
	}
	qsort( s_botselect.sortedBotNums, s_botselect.numBots, sizeof( s_botselect.sortedBotNums[0] ), UI_BotSelectMenu_SortCompare );
}

/*
=================
UI_ServerPlayerIcon
=================
*/
void UI_ServerPlayerIcon( const char *modelAndSkin, char *iconName, int iconNameMaxSize ) {
	char *skin;
	char model[MAX_QPATH];

	Q_strncpyz( model, modelAndSkin, sizeof( model ) );
	skin = Q_strrchr( model, '/' );
	if ( skin ) {
		*skin++ = '\0';
	} else {
		skin = "default";
	}

	Com_sprintf( iconName, iconNameMaxSize, "models/players/%s/icon_%s.tga", model, skin );

	if ( !trap_R_RegisterShaderNoMip( iconName ) && Q_stricmp( skin, "default" ) != 0 ) {
		Com_sprintf( iconName, iconNameMaxSize, "models/players/%s/icon_default.tga", model );
	}
}

/*
=================
BotSelect_UpdatePicFlags
=================
*/
static void BotSelect_UpdatePicFlags( void ) {
	int i, idx, botIdx, page;

	botIdx = s_botselect.page * s_botselect.botsPerPage;
	for ( i = 0; i < BOTS_PER_GRID; i++, botIdx++ ) {
		s_botselect.pics[i].generic.flags &= ~QMF_HIDDEN;
		if ( botIdx < s_botselect.numBots ) {
			s_botselect.pics[i].generic.flags &= ~QMF_INACTIVE;
			s_botselect.pics[i].generic.flags |= QMF_PULSEIFFOCUS;
		} else {
			s_botselect.pics[i].generic.flags |= QMF_INACTIVE;
		}
		s_botselect.pics[i].generic.flags &= ~QMF_HIGHLIGHT;
	}

	if ( s_botselect.multisel.curvalue ) {
		for ( i = 0; i < s_botselect.numMultiSel; i++ ) {
			idx = s_botselect.multiSel[i];
			page = idx / s_botselect.botsPerPage;
			if ( s_botselect.page != page ) {
				continue;
			}
			idx %= s_botselect.botsPerPage;
			s_botselect.pics[idx].generic.flags |= QMF_HIGHLIGHT;
			s_botselect.pics[idx].generic.flags &= ~QMF_PULSEIFFOCUS;
		}
	} else {
		if ( s_botselect.selectedmodel == -1 ) {
			return;
		}
		page = s_botselect.selectedmodel / s_botselect.botsPerPage;
		if ( s_botselect.page == page ) {
			i = s_botselect.selectedmodel % s_botselect.botsPerPage;
			s_botselect.pics[i].generic.flags |= QMF_HIGHLIGHT;
			s_botselect.pics[i].generic.flags &= ~QMF_PULSEIFFOCUS;
		}
	}
}

/*
=================
BotSelect_UpdateGoButton
=================
*/
static void BotSelect_UpdateGoButton( void ) {
	qboolean enabled;

	enabled = qfalse;
	if ( s_botselect.multisel.curvalue ) {
		if ( s_botselect.numMultiSel > 0 ) {
			enabled = qtrue;
		}
	} else {
		if ( s_botselect.selectedmodel != -1 ) {
			enabled = qtrue;
		}
	}

	if ( enabled ) {
		s_botselect.go.generic.flags &= ~( QMF_GRAYED | QMF_INACTIVE );
	} else {
		s_botselect.go.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
	}
}

/*
=================
BotSelect_UpdateGrid
=================
*/
static void BotSelect_UpdateGrid( void ) {
	int i, botIdx, count;
	const char *info;

	botIdx = s_botselect.page * s_botselect.botsPerPage;
	for ( i = 0; i < s_botselect.botsPerPage; i++, botIdx++ ) {
		if ( botIdx < s_botselect.numBots ) {
			info = UI_GetBotInfoByNumber( s_botselect.sortedBotNums[botIdx] );
			UI_ServerPlayerIcon( Info_ValueForKey( info, "model" ), s_botselect.boticons[i], MAX_QPATH );
			Q_strncpyz( s_botselect.botnames[i], Info_ValueForKey( info, "name" ), sizeof( s_botselect.botnames[i] ) );
			Q_CleanStr( s_botselect.botnames[i] );
			if ( s_botselect.slot != -1 && StartServer_BotOnSelectionList( s_botselect.botnames[i] ) ) {
				s_botselect.botcolor[i] = color_red;
			} else {
				s_botselect.botcolor[i] = color_orange;
			}
		} else {
			s_botselect.botnames[i][0] = '\0';
		}
	}

	count = s_botselect.numBots - s_botselect.page * s_botselect.botsPerPage;
	if ( count > s_botselect.botsPerPage ) {
		count = s_botselect.botsPerPage;
	}

	if ( !s_botselect.viewlist.curvalue ) {
		BotSelect_UpdatePicFlags();
		s_botselect.list.generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
	} else {
		for ( i = 0; i < BOTS_PER_GRID; i++ ) {
			s_botselect.pics[i].generic.flags |= ( QMF_HIDDEN | QMF_INACTIVE );
		}
		s_botselect.list.generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		if ( BotSelect_IsSelectedOnPage() ) {
			s_botselect.list.curvalue = s_botselect.selectedmodel % s_botselect.botsPerPage;
		} else {
			s_botselect.list.curvalue = -1;
		}
		s_botselect.list.numitems = count;
	}

	if ( s_botselect.numpages > 1 ) {
		if ( s_botselect.page > 0 ) {
			s_botselect.left.generic.flags &= ~QMF_INACTIVE;
		} else {
			s_botselect.left.generic.flags |= QMF_INACTIVE;
		}

		if ( s_botselect.page < s_botselect.numpages - 1 ) {
			s_botselect.right.generic.flags &= ~QMF_INACTIVE;
		} else {
			s_botselect.right.generic.flags |= QMF_INACTIVE;
		}
	} else {
		s_botselect.left.generic.flags |= QMF_INACTIVE;
		s_botselect.right.generic.flags |= QMF_INACTIVE;
	}
}

/*
=================
BotSelect_SetPageFromSelected
=================
*/
static void BotSelect_SetPageFromSelected( void ) {
	if ( s_botselect.selectedmodel == -1 ) {
		s_botselect.page = 0;
	} else {
		s_botselect.page = s_botselect.selectedmodel / s_botselect.botsPerPage;
	}
}

/*
=================
BotSelect_SetInitialBot
=================
*/
static void BotSelect_SetInitialBot( const char *bot ) {
	int i, j;
	const char *info;
	char *name;

	s_botselect.selectedmodel = -1;
	s_botselect.page = 0;
	s_botselect.numMultiSel = 0;

	for ( i = 0; i < s_botselect.numBots; i++ ) {
		info = UI_GetBotInfoByNumber( i );
		name = Info_ValueForKey( info, "name" );
		if ( !Q_stricmp( bot, name ) ) {
			break;
		}
	}
	if ( i == s_botselect.numBots ) {
		return;
	}

	for ( j = 0; j < s_botselect.numBots; j++ ) {
		if ( s_botselect.sortedBotNums[j] == i ) {
			break;
		}
	}
	if ( j == s_botselect.numBots ) {
		return;
	}

	BotSelect_ToggleSelect( j );
	BotSelect_SetPageFromSelected();
}

/*
=================
BotSelect_BotEvent
=================
*/
static void BotSelect_BotEvent( void *ptr, int event ) {
	int id;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	id = ( (menucommon_s *)ptr )->id;
	id += s_botselect.page * s_botselect.botsPerPage;
	BotSelect_ToggleSelect( id );
	BotSelect_UpdateGoButton();
	BotSelect_UpdatePicFlags();
}

/*
=================
BotSelect_Event
=================
*/
static void BotSelect_Event( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_BOTSEL_VIEWLIST:
		BotSelect_UpdateViewList();
		BotSelect_SetPageFromSelected();
		BotSelect_UpdateGrid();
		break;
	case ID_BOTSEL_MULTISEL:
		BotSelect_UpdateMultiSel();
		BotSelect_UpdateGrid();
		break;
	case ID_BOTSEL_LEFT:
		if ( s_botselect.page > 0 ) {
			s_botselect.page--;
			BotSelect_UpdateGrid();
		}
		break;
	case ID_BOTSEL_RIGHT:
		if ( s_botselect.page < s_botselect.numpages - 1 ) {
			s_botselect.page++;
			BotSelect_UpdateGrid();
		}
		break;
	case ID_BOTSEL_GO:
		UI_PopMenu();
		if ( s_botselect.slot != -1 ) {
			BotSelect_Accept();
		}
		break;
	case ID_BOTSEL_BACK:
		UI_PopMenu();
		break;
	}
}

/*
=================
UI_BotSelectMenu_Cache
=================
*/
void UI_BotSelectMenu_Cache( void ) {
	trap_R_RegisterShaderNoMip( BOTSELECT_BACK0 );
	trap_R_RegisterShaderNoMip( BOTSELECT_BACK1 );
	trap_R_RegisterShaderNoMip( BOTSELECT_ACCEPT0 );
	trap_R_RegisterShaderNoMip( BOTSELECT_ACCEPT1 );
	trap_R_RegisterShaderNoMip( BOTSELECT_SELECT );
	trap_R_RegisterShaderNoMip( BOTSELECT_SELECTED );
	trap_R_RegisterShaderNoMip( BOTSELECT_ARROWS );
	trap_R_RegisterShaderNoMip( BOTSELECT_ARROWSL );
	trap_R_RegisterShaderNoMip( BOTSELECT_ARROWSR );
	trap_R_RegisterShaderNoMip( BOTSELECT_SMALLSELECTED );
}

/*
=================
BotSelect_ListMetrics
=================
*/
static void BotSelect_ListMetrics( int *textH, int *charW, int *rowH ) {
	float scale;

	scale = UI_ProportionalSizeScale( UI_SMALLFONT );
	*charW = (int)( scale * UI_ProportionalStringWidth( "X" ) );
	*textH = (int)( PROP_HEIGHT * scale );
	if ( *textH > 28 ) {
		*rowH = *textH + 2;
	} else {
		*rowH = 30;
	}
}

/*
=================
BotSelect_ListKey
=================
*/
static qboolean BotSelect_ListKey( int key, sfxHandle_t *sound ) {
	menulist_s *l;
	int textH, charW, rowH;
	int x, y, w, xoff, row, col, rel, botIdx;

	BotSelect_ListMetrics( &textH, &charW, &rowH );
	l = &s_botselect.list;

	switch ( key ) {
	case K_MOUSE1:
		if ( l->generic.flags & QMF_HASMOUSEFOCUS ) {
			x = l->generic.x;
			y = l->generic.y;
			w = ( ( l->width + l->seperation ) * l->columns - l->seperation ) * charW;
			if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
				x -= w / 2;
			}
			if ( UI_CursorInRect( x, y, w, l->height * rowH ) ) {
				xoff = ( uis.cursorx - x ) / charW;
				col = xoff / ( l->width + l->seperation );
				row = ( uis.cursory - y ) / rowH;
				rel = col * l->height + row;
				if ( l->top + rel < l->numitems ) {
					l->oldvalue = l->curvalue;
					l->curvalue = l->top + rel;
					if ( l->oldvalue != l->curvalue ) {
						if ( l->generic.callback ) {
							l->generic.callback( l, QM_GOTFOCUS );
						}
					}
					botIdx = s_botselect.page * s_botselect.botsPerPage;
					botIdx += l->curvalue;
					BotSelect_ToggleSelect( botIdx );
					BotSelect_UpdateGoButton();
					*sound = menu_move_sound;
				}
			} else {
				*sound = menu_null_sound;
			}
		}
		return qtrue;

	case K_ESCAPE:
		*sound = Menu_DefaultKey( &s_botselect.menu, key );
		return qtrue;
	}

	return qfalse;
}

/*
=================
BotSelect_MenuKey
=================
*/
static sfxHandle_t BotSelect_MenuKey( int key ) {
	menucommon_s *item;
	sfxHandle_t sound;

	item = Menu_ItemAtCursor( &s_botselect.menu );
	sound = menu_null_sound;
	if ( item == (menucommon_s *)&s_botselect.list ) {
		if ( !BotSelect_ListKey( key, &sound ) ) {
			return menu_buzz_sound;
		}
	} else {
		sound = Menu_DefaultKey( &s_botselect.menu, key );
	}

	return sound;
}

/*
=================
BotSelect_ListInit
=================
*/
static void BotSelect_ListInit( menulist_s *l ) {
	int textH, charW, rowH, w;

	l->oldvalue = 0;
	l->curvalue = 0;
	l->top = 0;

	BotSelect_ListMetrics( &textH, &charW, &rowH );

	if ( !l->columns ) {
		l->columns = 1;
		l->seperation = 0;
	} else if ( !l->seperation ) {
		l->seperation = 3;
	}

	w = ( ( l->width + l->seperation ) * l->columns - l->seperation ) * charW;

	l->generic.left = l->generic.x;
	l->generic.top = l->generic.y;
	l->generic.right = l->generic.x + w;
	l->generic.bottom = l->generic.y + l->height * rowH;

	if ( l->generic.flags & QMF_CENTER_JUSTIFY ) {
		l->generic.left -= w / 2;
		l->generic.right -= w / 2;
	}
}

/*
=================
BotSelect_ListDraw
=================
*/
static void BotSelect_ListDraw( void *ptr ) {
	menulist_s *l;
	int textH, charW, rowH;
	qboolean hasfocus, selected;
	int col, x, y, i, k, base, absIdx, order, style;
	float *colr;

	BotSelect_ListMetrics( &textH, &charW, &rowH );
	l = (menulist_s *)ptr;
	hasfocus = ( l->generic.parent->cursor == l->generic.menuPosition ) ? qtrue : qfalse;

	x = l->generic.x;
	for ( col = 0; col < l->columns; col++ ) {
		y = l->generic.y;
		base = l->top + col * l->height;
		for ( i = base; i < base + l->height; i++ ) {
			if ( i >= l->numitems ) {
				break;
			}

			style = UI_SMALLFONT;
			colr = s_botselect.botcolor[i];
			if ( i == l->curvalue ) {
				UI_FillRect( (float)x, (float)( y + ( rowH - 28 ) / 2 ), (float)( l->width * charW ), 28.0f, listbar_color );
				if ( colr != color_red ) {
					colr = text_color_highlight;
				}
				if ( hasfocus ) {
					style |= UI_PULSE;
				} else {
					style |= UI_LEFT;
				}
			} else {
				style |= UI_INVERSE;
			}

			order = -1;
			selected = qfalse;
			absIdx = i + s_botselect.page * s_botselect.botsPerPage;
			if ( s_botselect.multisel.curvalue ) {
				for ( k = 0; k < s_botselect.numMultiSel; k++ ) {
					if ( s_botselect.multiSel[k] == absIdx ) {
						order = k + 1;
						selected = qtrue;
						break;
					}
				}
			} else if ( s_botselect.selectedmodel == absIdx ) {
				selected = qtrue;
			}

			trap_R_SetColor( botsel_listIconColor );
			UI_DrawNamedPic( (float)x, (float)( y + ( rowH - 28 ) / 2 ), 28.0f, 28.0f, s_botselect.boticons[i] );
			trap_R_SetColor( NULL );

			if ( selected ) {
				trap_R_SetColor( colorRed );
				UI_DrawNamedPic( (float)x, (float)( y + ( rowH - 28 ) / 2 ), 28.0f, 28.0f, BOTSELECT_SMALLSELECTED );
				trap_R_SetColor( NULL );
			}

			if ( order != -1 ) {
				UI_DrawString( x + 14, y + ( rowH - 16 ) / 2, va( "%i", order ), UI_CENTER | UI_DROPSHADOW, color_white );
			}

			UI_DrawProportionalString( x + 28 + 2, y + ( rowH - textH ) / 2, l->itemnames[i], style, colr );
			y += rowH;
		}
		x += ( l->width + l->seperation ) * charW;
	}
}

/*
=================
BotSelect_PicDraw
=================
*/
static void BotSelect_PicDraw( void *ptr ) {
	menubitmap_s *b;
	int id, k, absIdx;
	float x, y, w, h;
	vec4_t tempcolor;
	float *color;

	b = (menubitmap_s *)ptr;
	id = b->generic.id;
	x = (float)b->generic.left;
	y = (float)b->generic.top;
	w = (float)b->generic.right - x;
	h = (float)b->generic.bottom - y;

	if ( s_botselect.botnames[id][0] ) {
		UI_DrawNamedPic( x, y, w, h, s_botselect.boticons[id] );
		if ( b->generic.flags & QMF_HIGHLIGHT ) {
			trap_R_SetColor( color_red );
			UI_DrawNamedPic( x, y, w, h, BOTSELECT_SELECTED );
			trap_R_SetColor( NULL );
		}
	}

	if ( s_botselect.multisel.curvalue ) {
		absIdx = id + s_botselect.page * s_botselect.botsPerPage;
		for ( k = 0; k < s_botselect.numMultiSel; k++ ) {
			if ( s_botselect.multiSel[k] != absIdx ) {
				continue;
			}
			UI_DrawString( (int)( x + w / 2.0f ), (int)( y + ( h - 48.0f ) / 2.0f ), va( "%i", k + 1 ), UI_CENTER | UI_GIANTFONT | UI_DROPSHADOW, color_white );
			break;
		}
	}

	if ( s_botselect.botnames[id][0] )
		UI_DrawString( (int)( x + 32.0f ), (int)( y + 64.0f ), s_botselect.botnames[id], UI_CENTER | UI_SMALLFONT, s_botselect.botcolor[id] );

	if ( b->generic.flags & QMF_HIGHLIGHT ) {
		return;
	}

	x = b->generic.x;
	y = b->generic.y;
	w = b->width;
	h = b->height;

	if ( b->generic.flags & QMF_RIGHT_JUSTIFY ) {
		x = x - w;
	} else if ( b->generic.flags & QMF_CENTER_JUSTIFY ) {
		x = x - w / 2;
	}

	if ( b->generic.name && !b->shader ) {
		b->shader = trap_R_RegisterShaderNoMip( b->generic.name );
		if ( !b->shader && b->errorpic )
			b->shader = trap_R_RegisterShaderNoMip( b->errorpic );
	}

	if ( b->focuspic && !b->focusshader )
		b->focusshader = trap_R_RegisterShaderNoMip( b->focuspic );

	if ( b->generic.flags & QMF_GRAYED ) {
		if ( b->shader ) {
			trap_R_SetColor( colorMdGrey );
			UI_DrawHandlePic( x, y, w, h, b->shader );
			trap_R_SetColor( NULL );
		}
	} else {
		if ( b->shader )
			UI_DrawHandlePic( x, y, w, h, b->shader );

		if ( ( b->generic.flags & QMF_PULSE )
			|| ( ( b->generic.flags & QMF_PULSEIFFOCUS )
				 && ( Menu_ItemAtCursor( b->generic.parent ) == b ) ) ) {
			if ( b->focuscolor ) {
				tempcolor[0] = b->focuscolor[0];
				tempcolor[1] = b->focuscolor[1];
				tempcolor[2] = b->focuscolor[2];
				color = tempcolor;
			} else
				color = pulse_color;
			color[3] = 0.5 + 0.5 * sin( uis.realtime / PULSE_DIVISOR );

			trap_R_SetColor( color );
			UI_DrawHandlePic( x, y, w, h, b->focusshader );
			trap_R_SetColor( NULL );
		} else if ( ( b->generic.flags & QMF_HIGHLIGHT ) || ( ( b->generic.flags & QMF_HIGHLIGHT_IF_FOCUS ) && ( Menu_ItemAtCursor( b->generic.parent ) == b ) ) ) {
			if ( b->focuscolor ) {
				trap_R_SetColor( b->focuscolor );
				UI_DrawHandlePic( x, y, w, h, b->focusshader );
				trap_R_SetColor( NULL );
			} else
				UI_DrawHandlePic( x, y, w, h, b->focusshader );
		}
	}
}

/*
=================
BotSelect_MenuDraw
=================
*/
static void BotSelect_MenuDraw( void ) {
	Menu_Draw( &s_botselect.menu );
}

/*
=================
StartServer_BotSelect_MenuInit
=================
*/
static void StartServer_BotSelect_MenuInit( const char *bot, int slot ) {
	int i, j, k, x, y;

	memset( &s_botselect, 0, sizeof( botSelectInfo_t ) );

	s_botselect.menu.key = BotSelect_MenuKey;
	s_botselect.menu.wrapAround = qtrue;
	s_botselect.menu.fullscreen = qtrue;
	s_botselect.menu.draw = BotSelect_MenuDraw;

	UI_BotSelectMenu_Cache();

	s_botselect.slot = slot;
	s_botselect.numMultiSel = 0;

	s_botselect.banner.generic.type		= MTYPE_BTEXT;
	s_botselect.banner.generic.x		= 320;
	s_botselect.banner.generic.y		= 16;
	s_botselect.banner.string			= "SELECT BOT";
	s_botselect.banner.color			= color_white;
	s_botselect.banner.style			= UI_CENTER;

	s_botselect.viewlist.generic.type		= MTYPE_RADIOBUTTON;
	s_botselect.viewlist.generic.name		= "View list:";
	s_botselect.viewlist.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botselect.viewlist.generic.id			= ID_BOTSEL_VIEWLIST;
	s_botselect.viewlist.generic.callback	= BotSelect_Event;
	s_botselect.viewlist.generic.x			= 216;
	s_botselect.viewlist.generic.y			= 444;

	s_botselect.multisel.generic.type		= MTYPE_RADIOBUTTON;
	s_botselect.multisel.generic.name		= "Multi-sel:";
	s_botselect.multisel.generic.flags		= QMF_PULSEIFFOCUS | QMF_SMALLFONT;
	s_botselect.multisel.generic.id			= ID_BOTSEL_MULTISEL;
	s_botselect.multisel.generic.callback	= BotSelect_Event;
	s_botselect.multisel.generic.x			= 216;
	s_botselect.multisel.generic.y			= 426;

	s_botselect.viewlist.curvalue			= (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_bot_list" ) );
	s_botselect.multisel.curvalue			= (int)Com_Clamp( 0, 1, trap_Cvar_VariableValue( "uie_bot_multisel" ) );

	for ( i = 0; i < BOTS_PER_LIST; i++ )
		s_botselect.botname_ptrs[i] = s_botselect.botnames[i];

	s_botselect.list.generic.type		= MTYPE_SCROLLLIST;
	s_botselect.list.generic.flags		= QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS;
	s_botselect.list.generic.x			= 21;
	s_botselect.list.generic.y			= 60;
	s_botselect.list.generic.ownerdraw	= BotSelect_ListDraw;
	s_botselect.list.columns			= 3;
	s_botselect.list.seperation			= 2;
	s_botselect.list.height				= 12;
	s_botselect.list.width				= 14;
	s_botselect.list.itemnames			= s_botselect.botname_ptrs;
	BotSelect_ListInit( &s_botselect.list );

	y = 80;
	for ( i = 0, k = 0; i < 4; i++ ) {
		x = 180;
		for ( j = 0; j < 4; j++, k++ ) {
			s_botselect.pics[k].generic.type		= MTYPE_BITMAP;
			s_botselect.pics[k].generic.flags		= QMF_NODEFAULTINIT | QMF_PULSEIFFOCUS | QMF_LEFT_JUSTIFY;
			s_botselect.pics[k].generic.callback	= BotSelect_BotEvent;
			s_botselect.pics[k].generic.ownerdraw	= BotSelect_PicDraw;
			s_botselect.pics[k].generic.id			= k;
			s_botselect.pics[k].generic.x			= x - 16;
			s_botselect.pics[k].generic.y			= y - 16;
			s_botselect.pics[k].generic.left		= x;
			s_botselect.pics[k].generic.top			= y;
			s_botselect.pics[k].generic.right		= x + 64;
			s_botselect.pics[k].generic.bottom		= y + 64;
			s_botselect.pics[k].width				= 128;
			s_botselect.pics[k].height				= 128;
			s_botselect.pics[k].focuspic			= BOTSELECT_SELECT;
			s_botselect.pics[k].focuscolor			= colorRed;
			x += 70;
		}
		y += 86;
	}

	s_botselect.arrows.generic.type		= MTYPE_BITMAP;
	s_botselect.arrows.generic.name		= BOTSELECT_ARROWS;
	s_botselect.arrows.generic.flags	= QMF_INACTIVE;
	s_botselect.arrows.generic.x		= 260;
	s_botselect.arrows.generic.y		= 440;
	s_botselect.arrows.width			= 128;
	s_botselect.arrows.height			= 32;

	s_botselect.left.generic.type		= MTYPE_BITMAP;
	s_botselect.left.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_botselect.left.generic.callback	= BotSelect_Event;
	s_botselect.left.generic.id			= ID_BOTSEL_LEFT;
	s_botselect.left.generic.x			= 260;
	s_botselect.left.generic.y			= 440;
	s_botselect.left.width				= 64;
	s_botselect.left.height				= 32;
	s_botselect.left.focuspic			= BOTSELECT_ARROWSL;

	s_botselect.right.generic.type		= MTYPE_BITMAP;
	s_botselect.right.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_botselect.right.generic.callback	= BotSelect_Event;
	s_botselect.right.generic.id		= ID_BOTSEL_RIGHT;
	s_botselect.right.generic.x			= 321;
	s_botselect.right.generic.y			= 440;
	s_botselect.right.width				= 64;
	s_botselect.right.height			= 32;
	s_botselect.right.focuspic			= BOTSELECT_ARROWSR;

	s_botselect.back.generic.type		= MTYPE_BITMAP;
	s_botselect.back.generic.name		= BOTSELECT_BACK0;
	s_botselect.back.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_botselect.back.generic.callback	= BotSelect_Event;
	s_botselect.back.generic.id			= ID_BOTSEL_BACK;
	s_botselect.back.generic.x			= 0;
	s_botselect.back.generic.y			= 416;
	s_botselect.back.width				= 128;
	s_botselect.back.height				= 64;
	s_botselect.back.focuspic			= BOTSELECT_BACK1;

	s_botselect.go.generic.type			= MTYPE_BITMAP;
	s_botselect.go.generic.name			= BOTSELECT_ACCEPT0;
	s_botselect.go.generic.flags		= QMF_RIGHT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_botselect.go.generic.callback		= BotSelect_Event;
	s_botselect.go.generic.id			= ID_BOTSEL_GO;
	s_botselect.go.generic.x			= 640;
	s_botselect.go.generic.y			= 416;
	s_botselect.go.width				= 128;
	s_botselect.go.height				= 64;
	s_botselect.go.focuspic				= BOTSELECT_ACCEPT1;

	Menu_AddItem( &s_botselect.menu, &s_botselect.banner );
	for ( i = 0; i < BOTS_PER_GRID; i++ ) {
		Menu_AddItem( &s_botselect.menu, &s_botselect.pics[i] );
	}
	Menu_AddItem( &s_botselect.menu, &s_botselect.arrows );
	Menu_AddItem( &s_botselect.menu, &s_botselect.left );
	Menu_AddItem( &s_botselect.menu, &s_botselect.right );
	Menu_AddItem( &s_botselect.menu, &s_botselect.back );
	Menu_AddItem( &s_botselect.menu, &s_botselect.go );
	Menu_AddItem( &s_botselect.menu, &s_botselect.viewlist );
	Menu_AddItem( &s_botselect.menu, &s_botselect.multisel );
	Menu_AddItem( &s_botselect.menu, &s_botselect.list );

	UI_BotSelectMenu_BuildList();
	BotSelect_UpdateViewList();
	BotSelect_SetInitialBot( bot );
	BotSelect_UpdateGrid();
	BotSelect_UpdateGoButton();
}

/*
=================
StartServer_BotSelect
=================
*/
void StartServer_BotSelect( const char *bot, int slot ) {
	StartServer_BotSelect_MenuInit( bot, slot );
	UI_PushMenu( &s_botselect.menu );
}

/*
=================
UI_BotSelectMenu
=================
*/
void UI_BotSelectMenu( char *bot ) {
	StartServer_BotSelect_MenuInit( bot, -1 );
	UI_PushMenu( &s_botselect.menu );
}
