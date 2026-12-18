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

LOAD / SAVE CONFIG MENU (UIE ENHANCED)

=============================================================================
*/

#include "ui_local.h"

#define ART_BACK0			"menu/art/back_0"
#define ART_BACK1			"menu/art/back_1"
#define ART_LOAD0			"menu/art/load_0"
#define ART_LOAD1			"menu/art/load_1"
#define ART_SAVE0			"menu/art/save_0"
#define ART_SAVE1			"menu/art/save_1"
#define ART_FRAMEL			"menu/art/frame2_l"
#define ART_FRAMER			"menu/art/frame1_r"
#define ART_FRAME1L			"menu/art/frame1_l"
#define ART_ARROWS			"menu/art/arrows_horz_0"
#define ART_ARROWLEFT		"menu/art/arrows_horz_left"
#define ART_ARROWRIGHT		"menu/art/arrows_horz_right"

#define MAX_CONFIGS			256
#define NAMEBUFSIZE			( MAX_CONFIGS * 16 )

#define ID_BACK				10
#define ID_GO				11
#define ID_LIST				12
#define ID_LEFT				13
#define ID_RIGHT			14
#define ID_SHOWID			15
#define ID_FORCEEXEC		16

#define ARROWS_WIDTH		128
#define ARROWS_HEIGHT		48

static const char *id_configs[] = {
	"!slug",
	"ares",
	"atari",
	"bg_hunter",
	"bunchy",
	"capt",
	"cash",
	"cracky",
	"danh",
	"default",
	"diehard",
	"djweaponx",
	"elusive",
	"eric",
	"fido",
	"hammerhead",
	"hondopres",
	"jiggleypeff",
	"johnc",
	"keeper",
	"kornelia",
	"lurker",
	"mikes",
	"milehi",
	"nabeo",
	"patOFnbk",
	"paulj",
	"phils",
	"protofiend",
	"psteed",
	"q3atari",
	"q3atariteam",
	"redwood",
	"resdog",
	"scary",
	"scroft",
	"sliderpimp",
	"stryder",
	"thumperx",
	"tim",
	"toddh",
	"xian",
	"z",
	"zaphod",
	"zen",
	"zero_discipline",
	"zoid",
	"carla",
	"casey",
	"CC-Red-CTF",
	"digi",
	"essobie",
	"headcrash",
	"kauffee",
	"lfire",
	"mad-dog",
	"mansa",
	"mccow",
	"mertctf",
	"mutha",
	"orange",
	"phantom",
	"redctf",
	"tac",
	"tiktok3",
	"toxy",
	0
};

typedef struct {
	menuframework_s		menu;

	menutext_s			banner;
	menubitmap_s		framel;
	menubitmap_s		framer;

	menulist_s			list;
	menufield_s			savename;

	menubitmap_s		arrows;
	menubitmap_s		left;
	menubitmap_s		right;
	menubitmap_s		back;
	menubitmap_s		go;

	menuradiobutton_s	showid;
	menuradiobutton_s	forceexec;

	char				names[NAMEBUFSIZE];
	char				*configlist[MAX_CONFIGS];
	char				filename[64];

	qboolean			load;
	qboolean			bad_files;
	qboolean			no_files;
	void				(*callback)( const char *filename );

	int					statusTime;
	char				statusMsg[64];
} configs_t;

static char			s_configBanner[20];
static configs_t	s_configs;

/*
===============
LoadConfig_IsIdConfig
===============
*/
static qboolean LoadConfig_IsIdConfig( const char *name ) {
	int i;

	for ( i = 0; id_configs[i]; i++ ) {
		if ( !Q_stricmp( name, id_configs[i] ) ) {
			return qtrue;
		}
	}
	return qfalse;
}

/*
===============
LoadConfig_SortCompare
===============
*/
static int LoadConfig_SortCompare( const void *arg1, const void *arg2 ) {
	const char *s1;
	const char *s2;

	s1 = *(const char **)arg1;
	s2 = *(const char **)arg2;

	return Q_stricmp( s1, s2 );
}

/*
===============
LoadConfig_SetStatus
===============
*/
static void LoadConfig_SetStatus( const char *msg ) {
	if ( msg ) {
		Q_strncpyz( s_configs.statusMsg, msg, sizeof( s_configs.statusMsg ) );
		s_configs.statusTime = uis.realtime + 1500;
	} else {
		s_configs.statusMsg[0] = '\0';
		s_configs.statusTime = 0;
	}
}

/*
===============
LoadConfig_InitConfigList
===============
*/
static void LoadConfig_InitConfigList( void ) {
	int				i;
	int				len;
	int				numfiles;
	int				count;
	int				flen;
	qboolean		showid;
	char			*configname;
	char			*ptr;
	fileHandle_t	f;

	showid = s_configs.showid.curvalue;
	numfiles = trap_FS_GetFileList( "", ".cfg", s_configs.names, NAMEBUFSIZE );

	ptr = s_configs.names;
	count = 0;
	s_configs.bad_files = qfalse;

	for ( i = 0; i < numfiles; i++ ) {
		configname = ptr;
		len = strlen( configname );
		ptr = configname + len + 1;

		flen = trap_FS_FOpenFile( configname, &f, FS_READ );
		if ( flen <= 0 ) {
			s_configs.bad_files = qtrue;
			continue;
		}
		trap_FS_FCloseFile( f );

		if ( !Q_stricmp( configname + len - 4, ".cfg" ) ) {
			configname[len - 4] = '\0';
		}

		Q_strupr( configname );

		if ( !showid && LoadConfig_IsIdConfig( configname ) ) {
			continue;
		}

		s_configs.list.itemnames[count] = configname;
		count++;
		if ( count == MAX_CONFIGS ) {
			break;
		}
	}

	if ( count == 0 ) {
		strcpy( s_configs.names, "No Files Found." );
		s_configs.list.itemnames[0] = s_configs.names;
		count = 1;
		s_configs.no_files = qtrue;
		if ( s_configs.load ) {
			s_configs.go.generic.flags |= ( QMF_INACTIVE | QMF_HIDDEN );
		}
	}

	s_configs.list.numitems = count;
	qsort( s_configs.configlist, count, sizeof( char * ), LoadConfig_SortCompare );
}

/*
===============
LoadConfig_SaveConfirmAction
===============
*/
static void LoadConfig_SaveConfirmAction( qboolean result ) {
	if ( !result ) {
		return;
	}

	if ( s_configs.callback ) {
		s_configs.callback( s_configs.filename );
		return;
	}

	trap_Cmd_ExecuteText( EXEC_APPEND, va( "writeconfig %s\n", s_configs.filename ) );
	LoadConfig_SetStatus( va( "%s saved!", s_configs.filename ) );
}

/*
===============
LoadConfig_CheckOverwrite
===============
*/
static void LoadConfig_CheckOverwrite( const char *filename ) {
	int				len;
	fileHandle_t	f;

	len = trap_FS_FOpenFile( s_configs.filename, &f, FS_READ );
	if ( len < 0 ) {
		LoadConfig_SaveConfirmAction( qtrue );
		return;
	}

	trap_FS_FCloseFile( f );
	UI_ConfirmMenu( "Overwrite?", 0, LoadConfig_SaveConfirmAction );
}

/*
===============
LoadConfig_Execute
===============
*/
static void LoadConfig_Execute( void ) {
	if ( !s_configs.filename[0] ) {
		return;
	}

	if ( s_configs.load ) {
		if ( s_configs.callback && !s_configs.forceexec.curvalue ) {
			s_configs.callback( s_configs.filename );
			return;
		}
		trap_Cmd_ExecuteText( EXEC_APPEND, va( "exec %s\n", s_configs.filename ) );
		LoadConfig_SetStatus( va( "%s executed", s_configs.filename ) );
	} else {
		LoadConfig_CheckOverwrite( s_configs.filename );
	}
}

/*
===============
LoadConfig_MenuEvent
===============
*/
static void LoadConfig_MenuEvent( void *ptr, int event ) {
	const char *name;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_GO:
		if ( s_configs.load ) {
			COM_StripExtension( s_configs.configlist[s_configs.list.curvalue], s_configs.filename );
		} else {
			COM_StripExtension( s_configs.savename.field.buffer, s_configs.filename );
		}

		if ( s_configs.filename[0] ) {
			strcat( s_configs.filename, ".cfg" );
		}
		Q_strlwr( s_configs.filename );
		LoadConfig_Execute();
		break;

	case ID_BACK:
		UI_PopMenu();
		break;

	case ID_LEFT:
		ScrollList_Key( &s_configs.list, K_LEFTARROW );
		break;

	case ID_RIGHT:
		ScrollList_Key( &s_configs.list, K_RIGHTARROW );
		break;

	case ID_SHOWID:
		trap_Cvar_SetValue( "uie_config_showid", (float)s_configs.showid.curvalue );
		LoadConfig_InitConfigList();
		ScrollList_Init( &s_configs.list );
		break;

	case ID_LIST:
		if ( s_configs.load ) {
			LoadConfig_Execute();
		} else {
			name = s_configs.list.itemnames[s_configs.list.curvalue];
			strcpy( s_configs.savename.field.buffer, name );
			s_configs.savename.field.scroll = 0;
			s_configs.savename.field.cursor = strlen( name );
		}
		break;
	}
}

/*
===============
LoadConfig_SavenameDraw
===============
*/
static void LoadConfig_SavenameDraw( void *self ) {
	menufield_s	*f;
	int			style;
	float		*color;
	vec4_t		bg;

	f = (menufield_s *)self;

	if ( f == Menu_ItemAtCursor( &s_configs.menu ) ) {
		style = UI_LEFT | UI_PULSE | UI_SMALLFONT;
		color = text_color_highlight;
	} else {
		style = UI_LEFT | UI_SMALLFONT;
		color = colorRed;
	}

	bg[0] = 1.0f;
	bg[1] = 1.0f;
	bg[2] = 1.0f;
	bg[3] = 0.8f;

	trap_R_SetColor( bg );
	UI_DrawNamedPic( 200, 420, 80, 40, ART_FRAMEL );
	UI_DrawNamedPic( 360, 420, 80, 40, ART_FRAMER );
	trap_R_SetColor( NULL );

	UI_DrawProportionalString( 320, 396, "Enter filename:", UI_CENTER | UI_SMALLFONT, color_orange );
	UI_FillRect( (float)f->generic.x, (float)f->generic.y, (float)( f->field.widthInChars * SMALLCHAR_WIDTH ), (float)SMALLCHAR_HEIGHT, colorBlack );
	MField_Draw( &f->field, f->generic.x, f->generic.y, style, color );
}

/*
===============
LoadConfig_MenuDraw
===============
*/
static void LoadConfig_MenuDraw( void ) {
	float	alpha;
	vec4_t	color;

	if ( uis.realtime < s_configs.statusTime ) {
		alpha = (float)( s_configs.statusTime - uis.realtime ) / 1500.0f;
		color[0] = alpha;
		color[1] = alpha;
		color[2] = alpha;
		color[3] = 1.0f;
		UI_DrawString( 320, 64, s_configs.statusMsg, UI_CENTER | UI_SMALLFONT, color );
	}

	Menu_Draw( &s_configs.menu );
}

/*
===============
LoadConfig_MenuInit
===============
*/
static void LoadConfig_MenuInit( qboolean load, const char *title, void (*callback)( const char *filename ) ) {
	UI_LoadConfig_Cache();

	memset( &s_configs, 0, sizeof( configs_t ) );
	s_configs.menu.wrapAround = qtrue;
	s_configs.menu.fullscreen = qtrue;
	s_configs.menu.draw = LoadConfig_MenuDraw;

	s_configs.load = load;
	s_configs.callback = callback;

	LoadConfig_SetStatus( NULL );

	if ( !title ) {
		if ( load ) {
			title = "LOAD CONFIG";
		} else {
			title = "SAVE CONFIG";
		}
	}
	Q_strncpyz( s_configBanner, title, sizeof( s_configBanner ) );

	s_configs.banner.generic.type	= MTYPE_BTEXT;
	s_configs.banner.generic.x		= 320;
	s_configs.banner.generic.y		= 16;
	s_configs.banner.string			= s_configBanner;
	s_configs.banner.color			= color_white;
	s_configs.banner.style			= UI_CENTER;

	s_configs.framel.generic.type	= MTYPE_BITMAP;
	s_configs.framel.generic.name	= ART_FRAMEL;
	s_configs.framel.generic.flags	= QMF_INACTIVE;
	s_configs.framel.generic.x		= 0;
	s_configs.framel.generic.y		= 52;
	s_configs.framel.width			= 256;
	s_configs.framel.height			= 334;

	s_configs.framer.generic.type	= MTYPE_BITMAP;
	s_configs.framer.generic.name	= ART_FRAMER;
	s_configs.framer.generic.flags	= QMF_INACTIVE;
	s_configs.framer.generic.x		= 376;
	s_configs.framer.generic.y		= 52;
	s_configs.framer.width			= 256;
	s_configs.framer.height			= 334;

	s_configs.arrows.generic.type	= MTYPE_BITMAP;
	s_configs.arrows.generic.name	= ART_ARROWS;
	s_configs.arrows.generic.flags	= QMF_INACTIVE;
	s_configs.arrows.generic.x		= 320 - ARROWS_WIDTH / 2;
	s_configs.arrows.generic.y		= 352;
	s_configs.arrows.width			= ARROWS_WIDTH;
	s_configs.arrows.height			= ARROWS_HEIGHT;

	s_configs.left.generic.type		= MTYPE_BITMAP;
	s_configs.left.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS | QMF_MOUSEONLY;
	s_configs.left.generic.x		= 320 - ARROWS_WIDTH / 2;
	s_configs.left.generic.y		= 352;
	s_configs.left.generic.id		= ID_LEFT;
	s_configs.left.generic.callback	= LoadConfig_MenuEvent;
	s_configs.left.width			= ARROWS_WIDTH / 2;
	s_configs.left.height			= ARROWS_HEIGHT;
	s_configs.left.focuspic			= ART_ARROWLEFT;

	s_configs.right.generic.type		= MTYPE_BITMAP;
	s_configs.right.generic.flags		= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS | QMF_MOUSEONLY;
	s_configs.right.generic.x			= 320;
	s_configs.right.generic.y			= 352;
	s_configs.right.generic.id			= ID_RIGHT;
	s_configs.right.generic.callback	= LoadConfig_MenuEvent;
	s_configs.right.width				= ARROWS_WIDTH / 2;
	s_configs.right.height				= ARROWS_HEIGHT;
	s_configs.right.focuspic			= ART_ARROWRIGHT;

	s_configs.back.generic.type		= MTYPE_BITMAP;
	s_configs.back.generic.name		= ART_BACK0;
	s_configs.back.generic.flags	= QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_configs.back.generic.id		= ID_BACK;
	s_configs.back.generic.callback	= LoadConfig_MenuEvent;
	s_configs.back.generic.x		= 0;
	s_configs.back.generic.y		= 480 - 64;
	s_configs.back.width			= 128;
	s_configs.back.height			= 64;
	s_configs.back.focuspic			= ART_BACK1;

	s_configs.go.generic.type		= MTYPE_BITMAP;
	s_configs.go.generic.flags		= QMF_RIGHT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_configs.go.generic.id			= ID_GO;
	s_configs.go.generic.callback	= LoadConfig_MenuEvent;
	s_configs.go.generic.x			= 640;
	s_configs.go.generic.y			= 480 - 64;
	s_configs.go.width				= 128;
	s_configs.go.height				= 64;
	if ( load ) {
		s_configs.go.generic.name	= ART_LOAD0;
		s_configs.go.focuspic		= ART_LOAD1;
	} else {
		s_configs.go.generic.name	= ART_SAVE0;
		s_configs.go.focuspic		= ART_SAVE1;
	}

	s_configs.savename.generic.type			= MTYPE_FIELD;
	s_configs.savename.generic.flags		= QMF_NODEFAULTINIT | QMF_UPPERCASE;
	s_configs.savename.generic.ownerdraw	= LoadConfig_SavenameDraw;
	s_configs.savename.field.widthInChars	= 20;
	s_configs.savename.field.maxchars		= 20;
	s_configs.savename.generic.x			= 240;
	s_configs.savename.generic.y			= 432;
	s_configs.savename.generic.left			= 240;
	s_configs.savename.generic.top			= 432;
	s_configs.savename.generic.right		= 233 + 20 * SMALLCHAR_WIDTH;
	s_configs.savename.generic.bottom		= 432 + SMALLCHAR_HEIGHT + 2;

	s_configs.showid.generic.type		= MTYPE_RADIOBUTTON;
	s_configs.showid.generic.flags		= QMF_RIGHT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_configs.showid.generic.id			= ID_SHOWID;
	s_configs.showid.generic.name		= "Id configs:";
	s_configs.showid.generic.callback	= LoadConfig_MenuEvent;
	s_configs.showid.generic.x			= 576;
	s_configs.showid.generic.y			= 384;
	s_configs.showid.curvalue			= (int)trap_Cvar_VariableValue( "uie_config_showid" );

	s_configs.forceexec.generic.type		= MTYPE_RADIOBUTTON;
	s_configs.forceexec.generic.flags		= QMF_RIGHT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_configs.forceexec.generic.id			= ID_FORCEEXEC;
	s_configs.forceexec.generic.name		= "Force exec:";
	s_configs.forceexec.generic.callback	= LoadConfig_MenuEvent;
	s_configs.forceexec.generic.x			= 576;
	s_configs.forceexec.generic.y			= 402;
	s_configs.forceexec.curvalue			= 0;

	s_configs.list.generic.type		= MTYPE_SCROLLLIST;
	s_configs.list.generic.flags	= QMF_PULSEIFFOCUS;
	s_configs.list.generic.callback	= LoadConfig_MenuEvent;
	s_configs.list.generic.id		= ID_LIST;
	s_configs.list.generic.x		= 118;
	s_configs.list.generic.y		= 106;
	s_configs.list.width			= 16;
	s_configs.list.height			= 14;
	s_configs.list.itemnames		= (const char **)s_configs.configlist;
	s_configs.list.columns			= 3;

	LoadConfig_InitConfigList();
	if ( s_configs.bad_files ) {
		s_configs.showid.generic.flags |= ( QMF_GRAYED | QMF_INACTIVE );
	}

	Menu_AddItem( &s_configs.menu, &s_configs.banner );
	Menu_AddItem( &s_configs.menu, &s_configs.framel );
	Menu_AddItem( &s_configs.menu, &s_configs.framer );
	Menu_AddItem( &s_configs.menu, &s_configs.list );
	Menu_AddItem( &s_configs.menu, &s_configs.showid );
	Menu_AddItem( &s_configs.menu, &s_configs.arrows );
	Menu_AddItem( &s_configs.menu, &s_configs.left );
	Menu_AddItem( &s_configs.menu, &s_configs.right );
	Menu_AddItem( &s_configs.menu, &s_configs.back );
	Menu_AddItem( &s_configs.menu, &s_configs.go );

	if ( load && callback ) {
		Menu_AddItem( &s_configs.menu, &s_configs.forceexec );
	}
	if ( !load ) {
		Menu_AddItem( &s_configs.menu, &s_configs.savename );
	}
}

/*
=================
UI_LoadConfig_Cache
=================
*/
void UI_LoadConfig_Cache( void ) {
	trap_R_RegisterShaderNoMip( ART_BACK0 );
	trap_R_RegisterShaderNoMip( ART_BACK1 );
	trap_R_RegisterShaderNoMip( ART_LOAD0 );
	trap_R_RegisterShaderNoMip( ART_LOAD1 );
	trap_R_RegisterShaderNoMip( ART_FRAMEL );
	trap_R_RegisterShaderNoMip( ART_FRAMER );
	trap_R_RegisterShaderNoMip( ART_ARROWS );
	trap_R_RegisterShaderNoMip( ART_ARROWLEFT );
	trap_R_RegisterShaderNoMip( ART_ARROWRIGHT );
	trap_R_RegisterShaderNoMip( ART_SAVE0 );
	trap_R_RegisterShaderNoMip( ART_SAVE1 );
	trap_R_RegisterShaderNoMip( ART_FRAME1L );
}

/*
===============
UI_LoadConfigMenu
===============
*/
void UI_LoadConfigMenu( void ) {
	LoadConfig_MenuInit( qtrue, NULL, NULL );
	UI_PushMenu( &s_configs.menu );
}

/*
===============
UI_ConfigMenu
===============
*/
void UI_ConfigMenu( const char *title, qboolean load, void (*callback)( const char *filename ) ) {
	LoadConfig_MenuInit( load, title, callback );
	UI_PushMenu( &s_configs.menu );
}
