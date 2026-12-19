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
// ui_startserver_common.c -- UI Enhanced v1.0 Start Server common page controls & shared fade colors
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

vec4_t color_fade_white = { 1.0f, 1.0f, 1.0f, 0.0f };
vec4_t color_fade_red = { 1.0f, 0.0f, 0.0f, 0.0f };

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

	x = (float)b->generic.x;
	y = (float)b->generic.y;
	w = (float)b->width;
	h = (float)b->height;

	if ( b->generic.name && !b->shader ) {
		b->shader = trap_R_RegisterShaderNoMip( b->generic.name );
		if ( !b->shader && b->errorpic )
			b->shader = trap_R_RegisterShaderNoMip( b->errorpic );
	}

	if ( b->focuspic && !b->focusshader )
		b->focusshader = trap_R_RegisterShaderNoMip( b->focuspic );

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
	int y, scale;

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

	scale = (int)UI_ProportionalSizeScale( UI_GIANTFONT );
	y = ( 64 - PROP_HEIGHT * scale ) / 2;

	c->inactivemaps.generic.type	= MTYPE_PTEXT;
	c->inactivemaps.generic.x		= 64;
	c->inactivemaps.generic.y		= y;
	c->inactivemaps.generic.flags	= QMF_INACTIVE;
	c->inactivemaps.string			= "Maps";
	c->inactivemaps.color			= color_red;
	c->inactivemaps.style			= UI_CENTER | UI_GIANTFONT;

	c->inactivebots.generic.type	= MTYPE_PTEXT;
	c->inactivebots.generic.x		= 192;
	c->inactivebots.generic.y		= y;
	c->inactivebots.generic.flags	= QMF_INACTIVE;
	c->inactivebots.string			= "Bots";
	c->inactivebots.color			= color_red;
	c->inactivebots.style			= UI_CENTER | UI_GIANTFONT;

	c->inactiveitems.generic.type	= MTYPE_PTEXT;
	c->inactiveitems.generic.x		= 320;
	c->inactiveitems.generic.y		= y;
	c->inactiveitems.generic.flags	= QMF_INACTIVE;
	c->inactiveitems.string			= "Items";
	c->inactiveitems.color			= color_red;
	c->inactiveitems.style			= UI_CENTER | UI_GIANTFONT;

	c->inactiveserver.generic.type	= MTYPE_PTEXT;
	c->inactiveserver.generic.x		= 448;
	c->inactiveserver.generic.y		= y;
	c->inactiveserver.generic.flags	= QMF_INACTIVE;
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
