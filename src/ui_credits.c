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
=======================================================================

CREDITS

=======================================================================
*/


#include "ui_local.h"


typedef struct {
	menuframework_s	menu;
} creditsmenu_t;

static creditsmenu_t	s_credits;
static int				s_credits_starttime;


/*
=================
UI_CreditMenu_Key
=================
*/
static sfxHandle_t UI_CreditMenu_Key( int key ) {
	if( key & K_CHAR_FLAG ) {
		return 0;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, "quit\n" );
	return 0;
}


/*
===============
UI_CreditMenu_Draw
===============
*/
static void UI_CreditMenu_Draw( void ) {
	int		y;
	int		scroll;

	scroll = ( uis.realtime - s_credits_starttime ) / 50;
	y = 480 - scroll;

	UI_DrawProportionalString( 320, y, "Threewave software inc.:", UI_CENTER|UI_SMALLFONT, color_orange );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Programming", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Mathieu \"derean\" Rouleau", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Michael \"SLUDGE\" Labbe", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Level Design", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Dan \"Scancode\" Gold", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Jason \"DD\" Johns", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Mike \"Casey\" Goodhead", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Art", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Jeremy \"Dekard\" Lindstrom", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Erik \"Whiplash\" Greb", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Chris \"B0mb\" George", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Sound", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Chuck \"Shrapnel\" Michael", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Installer", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Mick \"AphexTwin\" George", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "News", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Michael \"Kalo\" Karmel", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Testing team", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Etienne \"Rocketscience\" Bienemi", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Ian \"GibbaTheHut\" Brierley", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Brendan \"slain\" Davies", UI_CENTER|UI_TINYFONT, color_white );

	y += 1.42 * PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "Extra Special Thanks:", UI_CENTER|UI_SMALLFONT, color_orange );
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "ID Software inc.", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Dave \"Zoid\" Kirsch", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Ryan \"Ark\" Rubley", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Ian \"HypoThermia\" Jefferies", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Jason \"Rhea\" Keimig", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Kevin \"arQon\" Blenkinsopp", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Carla Louisa \"155&Rising\" Andrews", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Yves \"evil lair\" Allaire", UI_CENTER|UI_TINYFONT, color_white );
	y += PROP_HEIGHT * 0.6f;
	UI_DrawProportionalString( 320, y, "Nick \"darth\" Gotsinas", UI_CENTER|UI_TINYFONT, color_white );

	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	y += PROP_HEIGHT * PROP_SMALL_SIZE_SCALE;
	UI_DrawProportionalString( 320, y, "http://www.threewave.com", UI_CENTER|UI_SMALLFONT, color_yellow );
}


/*
===============
UI_CreditMenu
===============
*/
void UI_CreditMenu( void ) {
	memset( &s_credits, 0 ,sizeof(s_credits) );

	s_credits_starttime = uis.realtime;
	s_credits.menu.draw = UI_CreditMenu_Draw;
	s_credits.menu.key = UI_CreditMenu_Key;
	s_credits.menu.fullscreen = qtrue;
	UI_PushMenu ( &s_credits.menu );
}
