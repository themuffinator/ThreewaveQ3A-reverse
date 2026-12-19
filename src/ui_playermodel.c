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
#include "ui_local.h"

#define MODEL_BACK0				"menu/art/back_0"
#define MODEL_BACK1				"menu/art/back_1"
#define MODEL_SELECT			"menu/art/opponents_select"
#define MODEL_SELECTED			"menu/art/opponents_selected"
#define MODEL_FRAMEL			"menu/art/frame1_l"
#define MODEL_FRAMER			"menu/art/frame1_r"
#define MODEL_PORTS				"menu/uie_art/model_ports"
#define MODEL_SKINPORTS			"menu/uie_art/skins_ports"
#define MODEL_ARROWS			"menu/art/gs_arrows_0"
#define MODEL_ARROWSL			"menu/art/gs_arrows_l"
#define MODEL_ARROWSR			"menu/art/gs_arrows_r"
#define MODEL_ARROWS_VERT		"menu/art/arrows_vert_0"
#define MODEL_ARROWS_TOP		"menu/art/arrows_vert_top"
#define MODEL_ARROWS_BOT		"menu/art/arrows_vert_bot"
#define MODEL_ANIMATE0			"menu/uie_art/animate_0"
#define MODEL_ANIMATE1			"menu/uie_art/animate_1"
#define MODEL_SELECT0			"menu/uie_art/select_0"
#define MODEL_SELECT1			"menu/uie_art/select_1"
#define MODEL_UIE_NAME			"menu/uie_art/uie_name"

#define LOW_MEMORY				(5 * 1024 * 1024)

static char* playermodel_artlist[] = {
	MODEL_BACK0,
	MODEL_BACK1,
	MODEL_SELECT,
	MODEL_SELECTED,
	MODEL_FRAMEL,
	MODEL_FRAMER,
	MODEL_PORTS,
	MODEL_ARROWS,
	MODEL_ARROWSL,
	MODEL_ARROWSR,
	MODEL_ARROWS_VERT,
	MODEL_ARROWS_BOT,
	MODEL_ARROWS_TOP,
	MODEL_SKINPORTS,
	MODEL_ANIMATE0,
	MODEL_ANIMATE1,
	MODEL_SELECT0,
	MODEL_SELECT1,
	NULL
};

static const char *modeltype_short[] = {
	"DM",
	"Team",
	"Enemy",
	0
};

static const char *default_skins[3] = {
	"icon_default",
	"icon_blue",
	"icon_red"
};

static const char *bodypart_list[] = {
	"Choose Body",
	"Choose Head",
	0
};

static const char *modeltype_list[] = {
	"DM model",
	"Team model",
	"Enemy model",
	0
};

static const char *splitmodel_list[] = {
	"Split model",
	"Simple model",
	0
};

static const char *animsfx_list[] = {
	"Anim SFX off",
	"Anim SFX on",
	0
};

typedef struct {
	menutext_s	*item;
	int			anim;
	float		row;
	float		col;
	const char	*name;
} animControl_t;

static animControl_t animControls[] = {
	{ 0, ANIM_RUN,      0.0f, -0.70f, "RUN" },
	{ 0, ANIM_BACK,     0.0f,  0.70f, "BACK" },
	{ 0, ANIM_STEPLEFT, 1.0f, -0.70f, "STEP LEFT" },
	{ 0, ANIM_STEPRIGHT,1.0f,  0.70f, "STEP RIGHT" },
	{ 0, ANIM_JUMP,     2.0f, -0.70f, "JUMP" },
	{ 0, ANIM_CROUCH,   2.0f,  0.70f, "CROUCH" },
	{ 0, ANIM_WALK,     3.0f, -0.70f, "WALK" },
	{ 0, ANIM_SWIM,     3.0f,  0.70f, "SWIM" },
	{ 0, ANIM_IDLE,     4.0f,  0.00f, "STAND" },
	{ 0, ANIM_LOOKUP,   6.0f,  0.00f, "LOOK UP" },
	{ 0, ANIM_TURNLEFT, 7.0f, -0.75f, "LOOK LEFT" },
	{ 0, ANIM_TURNRIGHT,7.0f,  0.75f, "LOOK RIGHT" },
	{ 0, ANIM_LOOKDOWN, 8.0f,  0.00f, "LOOK DOWN" },
	{ 0, ANIM_ATTACK,  10.0f,  0.00f, "FIRE!" },
	{ 0, ANIM_WEAPON1, 11.0f, -1.30f, "GAUNTLET" },
	{ 0, ANIM_WEAPON2, 11.0f,  0.00f, "M-GUN" },
	{ 0, ANIM_WEAPON3, 11.0f,  1.30f, "SHOTGUN" },
	{ 0, ANIM_WEAPON4, 12.0f, -1.30f, "GRENADE" },
	{ 0, ANIM_WEAPON5, 12.0f,  0.00f, "ROCKET" },
	{ 0, ANIM_WEAPON6, 12.0f,  1.30f, "LIGHTNING" },
	{ 0, ANIM_WEAPON7, 13.0f, -1.30f, "RAILGUN" },
	{ 0, ANIM_WEAPON8, 13.0f,  0.00f, "PLASMA" },
	{ 0, ANIM_WEAPON9, 13.0f,  1.30f, "BFG" },
	{ 0, ANIM_GESTURE, 15.0f,  0.00f, "GESTURE" },
	{ 0, ANIM_DIE,     16.0f, -1.10f, "DEATH" },
	{ 0, ANIM_DIE2,    16.0f,  0.00f, "DEATH2" },
	{ 0, ANIM_DIE3,    16.0f,  1.10f, "DEATH3" },
	{ 0, ANIM_IDLE,    17.0f,  0.00f, "STAND" }
};

static int numAnimControls = sizeof( animControls ) / sizeof( animControls[0] );

#define PLAYERGRID_COLS			4
#define PLAYERGRID_ROWS			4
#define MAX_MODELSPERPAGE		(PLAYERGRID_ROWS * PLAYERGRID_COLS)
#define MAX_SKINSPERPAGE		5
#define MAX_PLAYERMODELS		256
#define MAX_PLAYERSKINS			64
#define MAX_ANIMCONTROLS		32

#define ID_PLAYERPIC0			0
#define ID_SKINPIC0				32
#define ID_ANIMCONTROL0			50
#define ID_PREVPAGE				100
#define ID_NEXTPAGE				101
#define ID_BACK					102
#define ID_PREVSKINPAGE			103
#define ID_NEXTSKINPAGE			104
#define ID_ANIMATE				105
#define ID_ANIMSFX				106
#define ID_BODYPART				107
#define ID_MODELTYPE			108
#define ID_SPLITMODEL			109

typedef struct {
	menuframework_s	menu;
	menubitmap_s	pics[MAX_MODELSPERPAGE];
	menubitmap_s	skinpics[MAX_SKINSPERPAGE];
	menubitmap_s	framel;
	menubitmap_s	framer;
	menubitmap_s	ports;
	menubitmap_s	skinports;
	menutext_s		banner;
	menubitmap_s	back;
	menubitmap_s	arrows;
	menubitmap_s	up;
	menubitmap_s	down;
	menubitmap_s	skinarrows;
	menubitmap_s	skinleft;
	menubitmap_s	skinright;
	menubitmap_s	animate;
	menulist_s		splitmodel;
	menulist_s		bodypart;
	menulist_s		modeltype;
	menulist_s		animsfx;
	menubitmap_s	uiename;
	menutext_s		animitems[MAX_ANIMCONTROLS];

	qboolean		animating;

	int				nummodels;
	char			modelnames[MAX_PLAYERMODELS][MAX_QPATH];

	int				numskins;
	char			skinicons[MAX_PLAYERSKINS][MAX_QPATH];

	char			savedModel[MAX_QPATH];
	char			savedOtherModel[MAX_QPATH];
	int				savedSimpleMode;

	int				skinpage;
	int				numskinpages;
	int				selectedskin;

	int				modelpage;
	int				numpages;
	int				selectedmodel;

	model_t			model;
} playermodel_t;

static playermodel_t s_playermodel;


/*
=================
PlayerModel_UpdateGrid
=================
*/
static void PlayerModel_UpdateGrid( void ) {
	int	i;
	int	j;

	j = s_playermodel.modelpage * MAX_MODELSPERPAGE;
	for ( i = 0; i < MAX_MODELSPERPAGE; i++, j++ ) {
		if ( j < s_playermodel.nummodels ) {
			s_playermodel.pics[i].generic.name = s_playermodel.modelnames[j];
			s_playermodel.pics[i].generic.flags &= ~QMF_INACTIVE;
		} else {
			s_playermodel.pics[i].generic.name = NULL;
			s_playermodel.pics[i].generic.flags |= QMF_INACTIVE;
		}
		s_playermodel.pics[i].generic.flags &= ~QMF_HIGHLIGHT;
		s_playermodel.pics[i].shader = 0;
		s_playermodel.pics[i].generic.flags |= QMF_PULSEIFFOCUS;
	}

	if ( s_playermodel.numpages > 1 ) {
		s_playermodel.arrows.generic.flags &= ~QMF_HIDDEN;
		s_playermodel.up.generic.flags &= ~QMF_HIDDEN;
		s_playermodel.down.generic.flags &= ~QMF_HIDDEN;
		if ( s_playermodel.modelpage > 0 )
			s_playermodel.up.generic.flags &= ~QMF_INACTIVE;
		else
			s_playermodel.up.generic.flags |= QMF_INACTIVE;
		if ( s_playermodel.modelpage < s_playermodel.numpages - 1 )
			s_playermodel.down.generic.flags &= ~QMF_INACTIVE;
		else
			s_playermodel.down.generic.flags |= QMF_INACTIVE;
	} else {
		s_playermodel.arrows.generic.flags |= QMF_HIDDEN;
		s_playermodel.up.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.down.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
	}

	if ( s_playermodel.selectedmodel == -1 ) {
		return;
	}

	if ( s_playermodel.selectedmodel / MAX_MODELSPERPAGE == s_playermodel.modelpage ) {
		i = s_playermodel.selectedmodel % MAX_MODELSPERPAGE;
		s_playermodel.pics[i].generic.flags |= QMF_HIGHLIGHT;
		s_playermodel.pics[i].generic.flags &= ~QMF_PULSEIFFOCUS;
	}
}


/*
=================
PlayerModel_UpdateSkinGrid
=================
*/
static void PlayerModel_UpdateSkinGrid( void ) {
	int i;
	int j;

	j = s_playermodel.skinpage * MAX_SKINSPERPAGE;
	for ( i = 0; i < MAX_SKINSPERPAGE; i++, j++ ) {
		if ( j < s_playermodel.numskins ) {
			s_playermodel.skinpics[i].generic.name = s_playermodel.skinicons[j];
			s_playermodel.skinpics[i].generic.flags &= ~QMF_INACTIVE;
		} else {
			s_playermodel.skinpics[i].generic.name = NULL;
			s_playermodel.skinpics[i].generic.flags |= QMF_INACTIVE;
		}
		s_playermodel.skinpics[i].generic.flags &= ~QMF_HIGHLIGHT;
		s_playermodel.skinpics[i].shader = 0;
		s_playermodel.skinpics[i].generic.flags |= QMF_PULSEIFFOCUS;
	}

	if ( s_playermodel.numskinpages > 1 ) {
		s_playermodel.skinarrows.generic.flags &= ~QMF_HIDDEN;
		s_playermodel.skinleft.generic.flags &= ~QMF_HIDDEN;
		s_playermodel.skinright.generic.flags &= ~QMF_HIDDEN;
		if ( s_playermodel.skinpage > 0 )
			s_playermodel.skinleft.generic.flags &= ~QMF_INACTIVE;
		else
			s_playermodel.skinleft.generic.flags |= QMF_INACTIVE;
		if ( s_playermodel.skinpage < s_playermodel.numskinpages - 1 )
			s_playermodel.skinright.generic.flags &= ~QMF_INACTIVE;
		else
			s_playermodel.skinright.generic.flags |= QMF_INACTIVE;
	} else {
		s_playermodel.skinarrows.generic.flags |= QMF_HIDDEN;
		s_playermodel.skinleft.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.skinright.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
	}

	if ( s_playermodel.selectedskin == -1 ) {
		return;
	}

	if ( s_playermodel.selectedskin / MAX_SKINSPERPAGE == s_playermodel.skinpage ) {
		i = s_playermodel.selectedskin % MAX_SKINSPERPAGE;
		s_playermodel.skinpics[i].generic.flags |= QMF_HIGHLIGHT;
		s_playermodel.skinpics[i].generic.flags &= ~QMF_PULSEIFFOCUS;
	}
}


/*
=================
PlayerModel_BuildList
=================
*/
static void PlayerModel_BuildList( void ) {
	int		numdirs;
	int		numfiles;
	char	dirlist[2048];
	char	filelist[2048];
	char	skinname[64];
	char	*dirptr;
	char	*fileptr;
	char	*selected;
	int		i, j;
	int		dirlen;
	int		filelen;
	qboolean precache;

	precache = trap_Cvar_VariableValue( "com_buildscript" );

	s_playermodel.modelpage = 0;
	s_playermodel.nummodels = 0;

	numdirs = trap_FS_GetFileList( "models/players", "/", dirlist, 2048 );
	dirptr = dirlist;
	for ( i = 0; i < numdirs && s_playermodel.nummodels < MAX_PLAYERMODELS; i++, dirptr += dirlen + 1 ) {
		dirlen = strlen( dirptr );
		if ( dirlen && dirptr[dirlen - 1] == '/' ) {
			dirptr[dirlen - 1] = '\0';
		}
		if ( !strcmp( dirptr, "." ) || !strcmp( dirptr, ".." ) ) {
			continue;
		}

		selected = NULL;
		numfiles = trap_FS_GetFileList( va( "models/players/%s", dirptr ), "tga", filelist, 2048 );
		fileptr = filelist;
		for ( j = 0; j < numfiles && s_playermodel.nummodels < MAX_PLAYERMODELS; j++, fileptr += filelen + 1 ) {
			filelen = strlen( fileptr );
			COM_StripExtension( fileptr, skinname );
			if ( Q_stricmpn( skinname, "icon_", 5 ) == 0 ) {
				if ( !selected ) {
					selected = fileptr;
				}
				if ( Q_stricmp( skinname, "icon_default" ) == 0 ) {
					selected = fileptr;
				}
			}
			if ( precache ) {
				trap_S_RegisterSound( va( "sound/player/announce/%s_wins.wav", skinname ), qfalse );
			}
		}

		if ( selected ) {
			COM_StripExtension( selected, skinname );
			Com_sprintf( s_playermodel.modelnames[s_playermodel.nummodels++],
				sizeof( s_playermodel.modelnames[0] ),
				"models/players/%s/%s", dirptr, skinname );
		}
	}

	s_playermodel.numpages = s_playermodel.nummodels / MAX_MODELSPERPAGE;
	if ( s_playermodel.nummodels % MAX_MODELSPERPAGE ) {
		s_playermodel.numpages++;
	}
}


/*
=================
PlayerModel_BuildSkinList
=================
*/
static void PlayerModel_BuildSkinList( int modelIdx ) {
	int		numfiles;
	char	filelist[2048];
	char	skinname[64];
	char	*fileptr;
	char	*model;
	int		j;
	int		k;
	int		filelen;
	int		special[3];
	int		dest;
	int		idx;

	s_playermodel.skinpage = 0;
	s_playermodel.numskins = 0;

	for ( j = 0; j < 3; j++ )
		special[j] = -1;

	model = s_playermodel.modelnames[modelIdx] + strlen( "models/players" ) + 1;
	numfiles = trap_FS_GetFileList( va( "models/players/%s", UIE_ModelName( model ) ), "tga", filelist, 2048 );
	fileptr = filelist;
	for ( j = 0; j < numfiles && s_playermodel.numskins < MAX_PLAYERSKINS; j++, fileptr += filelen + 1 ) {
		filelen = strlen( fileptr );
		COM_StripExtension( fileptr, skinname );
		if ( Q_stricmpn( skinname, "icon_", 5 ) == 0 ) {
			Com_sprintf( s_playermodel.skinicons[s_playermodel.numskins],
				sizeof( s_playermodel.skinicons[0] ),
				"models/players/%s/%s", UIE_ModelName( model ), skinname );

			for ( k = 0; k < 3; k++ )
				if ( !Q_stricmp( skinname, default_skins[k] ) )
					special[k] = s_playermodel.numskins;

			s_playermodel.numskins++;
		}
	}

	dest = 0;
	for ( j = 0; j < 3; j++ ) {
		idx = special[j];
		if ( idx < 0 ) {
			continue;
		}
		if ( idx != dest ) {
			memcpy( skinname, s_playermodel.skinicons[idx], MAX_QPATH );
			for ( k = idx - 1; k >= dest; k-- )
				memcpy( s_playermodel.skinicons[k + 1], s_playermodel.skinicons[k], MAX_QPATH );
			memcpy( s_playermodel.skinicons[dest], skinname, MAX_QPATH );

			for ( k = j + 1; k < 3; k++ ) {
				if ( special[k] == -1 )
					continue;
				if ( special[k] < idx )
					special[k]++;
			}
		}
		dest++;
	}

	s_playermodel.numskinpages = s_playermodel.numskins / MAX_SKINSPERPAGE;
	if ( s_playermodel.numskins % MAX_SKINSPERPAGE ) {
		s_playermodel.numskinpages++;
	}
}


/*
=================
PlayerModel_SaveChanges
=================
*/
static void PlayerModel_SaveChanges( void ) {
	char buf[MAX_QPATH];

	strcpy( buf, s_playermodel.model.team_modelskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "team_model", buf );

	strcpy( buf, s_playermodel.model.team_headskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "team_headmodel", buf );

	strcpy( buf, s_playermodel.model.enemy_modelskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "cg_enemymodel", buf );

	strcpy( buf, s_playermodel.model.enemy_headskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "cg_enemyheadmodel", buf );

	strcpy( buf, s_playermodel.model.modelskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "model", buf );

	strcpy( buf, s_playermodel.model.headskin );
	Q_strlwr( buf );
	trap_Cvar_Set( "headmodel", buf );
}


/*
=================
PlayerModel_SetActiveControls
=================
*/
static void PlayerModel_SetActiveControls( void ) {
	int i;

	if ( s_playermodel.animating ) {
		s_playermodel.framel.generic.flags     |= QMF_HIDDEN;
		s_playermodel.arrows.generic.flags     |= QMF_HIDDEN;
		s_playermodel.skinarrows.generic.flags |= QMF_HIDDEN;
		s_playermodel.ports.generic.flags      |= QMF_HIDDEN;
		s_playermodel.skinports.generic.flags  |= QMF_HIDDEN;
		s_playermodel.up.generic.flags         |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.down.generic.flags       |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.skinleft.generic.flags   |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.skinright.generic.flags  |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.bodypart.generic.flags   |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.splitmodel.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.animsfx.generic.flags    &= ~(QMF_HIDDEN|QMF_INACTIVE);

		s_playermodel.animate.generic.name = MODEL_SELECT0;
		s_playermodel.animate.focuspic     = MODEL_SELECT1;
		s_playermodel.animate.shader       = 0;
		s_playermodel.animate.focusshader  = 0;

		for ( i = 0; i < MAX_MODELSPERPAGE; i++ )
			s_playermodel.pics[i].generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		for ( i = 0; i < MAX_SKINSPERPAGE; i++ )
			s_playermodel.skinpics[i].generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		for ( i = 0; i < numAnimControls; i++ )
			s_playermodel.animitems[i].generic.flags &= ~(QMF_HIDDEN|QMF_INACTIVE);
	} else {
		s_playermodel.framel.generic.flags     &= ~QMF_HIDDEN;
		s_playermodel.arrows.generic.flags     &= ~QMF_HIDDEN;
		s_playermodel.skinarrows.generic.flags &= ~QMF_HIDDEN;
		s_playermodel.ports.generic.flags      &= ~QMF_HIDDEN;
		s_playermodel.skinports.generic.flags  &= ~QMF_HIDDEN;
		s_playermodel.animsfx.generic.flags    |= QMF_HIDDEN|QMF_INACTIVE;
		s_playermodel.bodypart.generic.flags   &= ~(QMF_HIDDEN|QMF_INACTIVE);
		s_playermodel.splitmodel.generic.flags &= ~(QMF_HIDDEN|QMF_INACTIVE);

		s_playermodel.animate.generic.name = MODEL_ANIMATE0;
		s_playermodel.animate.focuspic     = MODEL_ANIMATE1;
		s_playermodel.animate.shader       = 0;
		s_playermodel.animate.focusshader  = 0;

		for ( i = 0; i < MAX_MODELSPERPAGE; i++ )
			s_playermodel.pics[i].generic.flags &= ~QMF_HIDDEN;
		for ( i = 0; i < MAX_SKINSPERPAGE; i++ )
			s_playermodel.skinpics[i].generic.flags &= ~QMF_HIDDEN;

		PlayerModel_UpdateGrid();
		PlayerModel_UpdateSkinGrid();

		if ( s_playermodel.splitmodel.curvalue )
			s_playermodel.bodypart.generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
		else
			s_playermodel.bodypart.generic.flags &= ~(QMF_HIDDEN|QMF_INACTIVE);

		for ( i = 0; i < numAnimControls; i++ )
			s_playermodel.animitems[i].generic.flags |= QMF_HIDDEN|QMF_INACTIVE;
	}
}


/*
=================
PlayerModel_AnimEvent
=================
*/
static void PlayerModel_AnimEvent( void *ptr, int event ) {
	int idx;
	menucommon_s *m;

	if ( event != QM_ACTIVATED )
		return;

	m = (menucommon_s *)ptr;
	idx = m->id - ID_ANIMCONTROL0;
	UIE_PlayerInfo_ChangeTimedAnimation( &s_playermodel.model, animControls[idx].anim );
}


/*
=================
PlayerModel_SelectCurrent
=================
*/
static qboolean PlayerModel_SelectCurrent( qboolean keepModel ) {
	const char *target;
	const char *ptr;
	int len;
	char modelName[MAX_QPATH];
	char skinName[MAX_QPATH];
	char prefix[MAX_QPATH];
	qboolean isBody;
	qboolean found;
	int type;
	int oldpage;
	int i;

	type = UIE_PlayerInfo_GetTeamModel();
	isBody = qfalse;
	if ( s_playermodel.splitmodel.curvalue != 0 || s_playermodel.bodypart.curvalue == 0 )
		isBody = qtrue;

	if ( isBody ) {
		switch ( type ) {
		case MODELTYPE_DM:
			target = s_playermodel.model.modelskin;
			break;
		case MODELTYPE_TEAM:
			target = s_playermodel.model.team_modelskin;
			break;
		case MODELTYPE_ENEMY:
			target = s_playermodel.model.enemy_modelskin;
			break;
		}
	} else {
		switch ( type ) {
		case MODELTYPE_DM:
			target = s_playermodel.model.headskin;
			break;
		case MODELTYPE_TEAM:
			target = s_playermodel.model.team_headskin;
			break;
		case MODELTYPE_ENEMY:
			target = s_playermodel.model.enemy_headskin;
			break;
		}
	}

	ptr = strchr( target, '/' );
	if ( ptr ) {
		Q_strncpyz( modelName, target, (int)( ptr - target ) + 1 );
		strcpy( skinName, ptr + 1 );
	} else {
		strcpy( modelName, target );
		strcpy( skinName, "default" );
	}

	oldpage = s_playermodel.modelpage;
	s_playermodel.selectedskin = -1;
	s_playermodel.selectedmodel = -1;
	s_playermodel.modelpage = 0;
	s_playermodel.skinpage = 0;

	if ( isBody && s_playermodel.model.bUnknownModel ) {
		return qfalse;
	}
	if ( !isBody && s_playermodel.model.bUnknownHead ) {
		return qfalse;
	}

	found = qfalse;
	strcpy( prefix, va( "models/players/%s/", modelName ) );
	len = strlen( prefix );
	for ( i = 0; i < s_playermodel.nummodels; i++ ) {
		if ( Q_stricmpn( s_playermodel.modelnames[i], prefix, len ) == 0 ) {
			found = qtrue;
			break;
		}
	}
	if ( !found ) {
		return qfalse;
	}

	s_playermodel.selectedmodel = i;
	s_playermodel.modelpage = i / MAX_MODELSPERPAGE;

	PlayerModel_BuildSkinList( s_playermodel.selectedmodel );
	found = qfalse;
	for ( i = 0; i < s_playermodel.numskins; i++ ) {
		ptr = strstr( s_playermodel.skinicons[i], "icon_" );
		if ( ptr && Q_stricmp( ptr + 5, skinName ) == 0 ) {
			found = qtrue;
			break;
		}
	}
	if ( !found ) {
		return qfalse;
	}

	if ( keepModel && oldpage != s_playermodel.modelpage ) {
		s_playermodel.modelpage = oldpage;
	}
	s_playermodel.selectedskin = i;
	s_playermodel.skinpage = i / MAX_SKINSPERPAGE;
	return qtrue;
}


/*
=================
PlayerModel_SyncSplitMode
=================
*/
static void PlayerModel_SyncSplitMode( qboolean switchType ) {
	char *head;
	char tmp[MAX_QPATH];

	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		head = s_playermodel.model.headskin;
		break;
	case MODELTYPE_TEAM:
		head = s_playermodel.model.team_headskin;
		break;
	case MODELTYPE_ENEMY:
		head = s_playermodel.model.enemy_headskin;
		break;
	}

	if ( switchType ) {
		Q_strncpyz( tmp, s_playermodel.savedModel, sizeof( tmp ) );
		Q_strncpyz( s_playermodel.savedModel, s_playermodel.savedOtherModel, sizeof( s_playermodel.savedModel ) );
		Q_strncpyz( s_playermodel.savedOtherModel, tmp, sizeof( s_playermodel.savedOtherModel ) );
	} else {
		Q_strncpyz( tmp, head, sizeof( tmp ) );
		Q_strncpyz( head, s_playermodel.savedModel, MAX_QPATH );
		Q_strncpyz( s_playermodel.savedModel, tmp, sizeof( s_playermodel.savedModel ) );
	}
}


/*
=================
PlayerModel_MenuEvent
=================
*/
static void PlayerModel_MenuEvent( void *ptr, int event ) {
	static int tmp;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	switch ( ((menucommon_s *)ptr)->id ) {
	case ID_PREVPAGE:
		if ( s_playermodel.modelpage > 0 ) {
			s_playermodel.modelpage--;
			PlayerModel_UpdateGrid();
		}
		break;

	case ID_NEXTPAGE:
		if ( s_playermodel.modelpage < s_playermodel.numpages - 1 ) {
			s_playermodel.modelpage++;
			PlayerModel_UpdateGrid();
		}
		break;

	case ID_PREVSKINPAGE:
		if ( s_playermodel.skinpage > 0 ) {
			s_playermodel.skinpage--;
			PlayerModel_UpdateSkinGrid();
		}
		break;

	case ID_NEXTSKINPAGE:
		if ( s_playermodel.skinpage < s_playermodel.numskinpages - 1 ) {
			s_playermodel.skinpage++;
			PlayerModel_UpdateSkinGrid();
		}
		break;

	case ID_ANIMATE:
		if ( s_playermodel.animating ) {
			UIE_PlayerInfo_ChangeAnimation( &s_playermodel.model, ANIM_IDLE );
			s_playermodel.animating = qfalse;
		} else {
			s_playermodel.animating = qtrue;
		}
		PlayerModel_SetActiveControls();
		break;

	case ID_ANIMSFX:
		trap_Cvar_SetValue( "uie_s_animsfx", s_playermodel.animsfx.curvalue );
		break;

	case ID_MODELTYPE:
		PlayerModel_SyncSplitMode( qtrue );
		tmp = s_playermodel.savedSimpleMode;
		s_playermodel.savedSimpleMode = s_playermodel.splitmodel.curvalue;
		s_playermodel.splitmodel.curvalue = tmp;
		UIE_PlayerInfo_DrawTeamModel( &s_playermodel.model, s_playermodel.modeltype.curvalue );
		if ( !s_playermodel.animating ) {
			PlayerModel_SelectCurrent( qfalse );
			PlayerModel_UpdateGrid();
			PlayerModel_UpdateSkinGrid();
		}
		PlayerModel_SetActiveControls();
		break;

	case ID_BODYPART:
		PlayerModel_SelectCurrent( qtrue );
		PlayerModel_UpdateGrid();
		PlayerModel_UpdateSkinGrid();
		break;

	case ID_SPLITMODEL:
		PlayerModel_SyncSplitMode( qfalse );
		s_playermodel.model.bForceUpdate = qtrue;
		PlayerModel_SelectCurrent( qtrue );
		PlayerModel_UpdateGrid();
		PlayerModel_UpdateSkinGrid();
		PlayerModel_SetActiveControls();
		break;

	case ID_BACK:
		PlayerModel_SaveChanges();
		UI_PopMenu();
		break;
	}
}


/*
=================
PlayerModel_MenuKey
=================
*/
static sfxHandle_t PlayerModel_MenuKey( int key ) {
	menucommon_s	*m;
	int				picnum;

	switch ( key ) {
	case K_KP_LEFTARROW:
	case K_LEFTARROW:
		m = Menu_ItemAtCursor( &s_playermodel.menu );
		picnum = m->id - ID_PLAYERPIC0;
		if ( picnum >= 0 && picnum <= 15 ) {
			if ( picnum > 0 ) {
				Menu_SetCursor( &s_playermodel.menu, s_playermodel.menu.cursor - 1 );
				return menu_move_sound;
			} else if ( s_playermodel.modelpage > 0 ) {
				s_playermodel.modelpage--;
				Menu_SetCursor( &s_playermodel.menu, s_playermodel.menu.cursor + 15 );
				PlayerModel_UpdateGrid();
				return menu_move_sound;
			} else {
				return menu_buzz_sound;
			}
		}
		break;

	case K_KP_RIGHTARROW:
	case K_RIGHTARROW:
		m = Menu_ItemAtCursor( &s_playermodel.menu );
		picnum = m->id - ID_PLAYERPIC0;
		if ( picnum >= 0 && picnum <= 15 ) {
			if ( ( picnum < 15 ) && ( s_playermodel.modelpage * MAX_MODELSPERPAGE + picnum + 1 < s_playermodel.nummodels ) ) {
				Menu_SetCursor( &s_playermodel.menu, s_playermodel.menu.cursor + 1 );
				return menu_move_sound;
			} else if ( ( picnum == 15 ) && ( s_playermodel.modelpage < s_playermodel.numpages - 1 ) ) {
				s_playermodel.modelpage++;
				Menu_SetCursor( &s_playermodel.menu, s_playermodel.menu.cursor - 15 );
				PlayerModel_UpdateGrid();
				return menu_move_sound;
			} else {
				return menu_buzz_sound;
			}
		}
		break;

	case K_MOUSE2:
	case K_ESCAPE:
		PlayerModel_SaveChanges();
		break;
	}

	return Menu_DefaultKey( &s_playermodel.menu, key );
}


/*
=================
PlayerModel_PicInit
=================
*/
static void PlayerModel_PicInit( menubitmap_s *b ) {
	int x;
	int y;
	int w;
	int h;

	x = b->generic.x;
	y = b->generic.y;
	w = b->width;
	h = b->height;
	if ( w < 0 ) {
		w = -w;
	}
	if ( h < 0 ) {
		h = -h;
	}

	if ( b->generic.flags & QMF_RIGHT_JUSTIFY ) {
		x = x - w;
	} else if ( b->generic.flags & QMF_CENTER_JUSTIFY ) {
		x = x - w / 2;
	}

	b->generic.left   = x - 4;
	b->generic.right  = b->generic.left + w + 8;
	b->generic.top    = y - 4;
	b->generic.bottom = b->generic.top + h + 8;

	b->shader      = 0;
	b->focusshader = 0;
}


/*
=================
PlayerModel_PicDraw
=================
*/
static void PlayerModel_PicDraw( void *self ) {
	menubitmap_s	*b;
	float			x;
	float			y;
	float			w;
	float			h;
	float			fx;
	float			fy;
	vec4_t			tempcolor;
	float			*color;
	qhandle_t		sel;

	b = (menubitmap_s *)self;
	x = (float)b->generic.x;
	y = (float)b->generic.y;
	w = (float)b->width;
	h = (float)b->height;

	fx = x - 16.0f + 1.0f;
	fy = y - 16.0f;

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

		if ( ( b->generic.flags & QMF_PULSE ) ||
			 ( ( b->generic.flags & QMF_PULSEIFFOCUS ) && ( Menu_ItemAtCursor( b->generic.parent ) == b ) ) ) {
			if ( b->focuscolor ) {
				tempcolor[0] = b->focuscolor[0];
				tempcolor[1] = b->focuscolor[1];
				tempcolor[2] = b->focuscolor[2];
				color = tempcolor;
			} else
				color = pulse_color;
			color[3] = 0.5f + 0.5f * sin( uis.realtime / PULSE_DIVISOR );

			trap_R_SetColor( color );
			UI_DrawHandlePic( fx, fy, 128.0f, 128.0f, b->focusshader );
			trap_R_SetColor( NULL );
		} else if ( ( b->generic.flags & QMF_HIGHLIGHT ) ||
					( ( b->generic.flags & QMF_HIGHLIGHT_IF_FOCUS ) && ( Menu_ItemAtCursor( b->generic.parent ) == b ) ) ) {
			sel = trap_R_RegisterShaderNoMip( MODEL_SELECTED );
			if ( !sel )
				sel = b->focusshader;
			if ( b->focuscolor ) {
				trap_R_SetColor( b->focuscolor );
				UI_DrawHandlePic( x, y, w, h, sel );
				trap_R_SetColor( NULL );
			} else
				UI_DrawHandlePic( x, y, w, h, sel );
		}
	}
}


/*
=================
PlayerModel_SetModelFromSelection
=================
*/
static qboolean PlayerModel_SetModelFromSelection( const char *iconpath ) {
	const char	*start;
	const char	*ptr;
	char		*body;
	char		*head;

	start = iconpath + strlen( "models/players" ) + 1;
	ptr = strstr( start, "icon_" );
	if ( ptr ) {
		switch ( UIE_PlayerInfo_GetTeamModel() ) {
		case MODELTYPE_DM:
			body = s_playermodel.model.modelskin;
			head = s_playermodel.model.headskin;
			break;
		case MODELTYPE_TEAM:
			body = s_playermodel.model.team_modelskin;
			head = s_playermodel.model.team_headskin;
			break;
		case MODELTYPE_ENEMY:
			body = s_playermodel.model.enemy_modelskin;
			head = s_playermodel.model.enemy_headskin;
			break;
		}
		if ( s_playermodel.splitmodel.curvalue != 0 || s_playermodel.bodypart.curvalue == 1 ) {
			Q_strncpyz( head, start, ptr - start + 1 );
			strcat( head, ptr + 5 );
		}
		if ( s_playermodel.splitmodel.curvalue != 0 || s_playermodel.bodypart.curvalue == 0 ) {
			Q_strncpyz( body, start, ptr - start + 1 );
			strcat( body, ptr + 5 );
		}
		if ( s_playermodel.splitmodel.curvalue == 0 && s_playermodel.bodypart.curvalue == 0 ) {
			Q_strncpyz( s_playermodel.savedModel, body, sizeof( s_playermodel.savedModel ) );
		}

		if ( trap_MemoryRemaining() > LOW_MEMORY ) {
			s_playermodel.model.bForceUpdate = qtrue;
		}
		return qtrue;
	}
	return qfalse;
}


/*
=================
PlayerModel_RotateEvent
=================
*/
static void PlayerModel_RotateEvent( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}
	UIE_ModelRotate_Event( &s_playermodel.model.spin, ((menucommon_s *)ptr)->id );
}


/*
=================
PlayerModel_PicEvent
=================
*/
static void PlayerModel_PicEvent( void *ptr, int event ) {
	int modelnum;
	int i;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	for ( i = 0; i < MAX_MODELSPERPAGE; i++ ) {
		s_playermodel.pics[i].generic.flags &= ~QMF_HIGHLIGHT;
		s_playermodel.pics[i].generic.flags |= QMF_PULSEIFFOCUS;
	}

	i = ((menucommon_s *)ptr)->id - ID_PLAYERPIC0;
	s_playermodel.pics[i].generic.flags |= QMF_HIGHLIGHT;
	s_playermodel.pics[i].generic.flags &= ~QMF_PULSEIFFOCUS;

	modelnum = s_playermodel.modelpage * MAX_MODELSPERPAGE + i;
	if ( PlayerModel_SetModelFromSelection( s_playermodel.modelnames[modelnum] ) ) {
		s_playermodel.selectedmodel = modelnum;
		PlayerModel_BuildSkinList( modelnum );
		for ( i = 0; i < s_playermodel.numskins; i++ ) {
			if ( !Q_stricmp( s_playermodel.modelnames[modelnum], s_playermodel.skinicons[i] ) ) {
				s_playermodel.selectedskin = i;
				s_playermodel.skinpage = i / MAX_SKINSPERPAGE;
				break;
			}
		}
		PlayerModel_UpdateSkinGrid();
	}
}


/*
=================
PlayerModel_SkinEvent
=================
*/
static void PlayerModel_SkinEvent( void *ptr, int event ) {
	int skinnum;
	int i;

	if ( event != QM_ACTIVATED ) {
		return;
	}

	for ( i = 0; i < MAX_SKINSPERPAGE; i++ ) {
		s_playermodel.skinpics[i].generic.flags &= ~QMF_HIGHLIGHT;
		s_playermodel.skinpics[i].generic.flags |= QMF_PULSEIFFOCUS;
	}

	i = ((menucommon_s *)ptr)->id - ID_SKINPIC0;
	s_playermodel.skinpics[i].generic.flags |= QMF_HIGHLIGHT;
	s_playermodel.skinpics[i].generic.flags &= ~QMF_PULSEIFFOCUS;

	skinnum = s_playermodel.skinpage * MAX_SKINSPERPAGE + i;
	if ( PlayerModel_SetModelFromSelection( s_playermodel.skinicons[skinnum] ) ) {
		s_playermodel.selectedskin = skinnum;
	}
}


/*
=================
PlayerModel_DrawModelNames
=================
*/
static void PlayerModel_DrawModelNames( int highlightFlags ) {
	model_t *m;
	char *body;
	char *head;
	float scale;
	int style;
	int dy;

	m = &s_playermodel.model;
	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		head = m->headskin;
		body = m->modelskin;
		break;
	case MODELTYPE_TEAM:
		head = m->team_headskin;
		body = m->team_modelskin;
		break;
	case MODELTYPE_ENEMY:
		head = m->enemy_headskin;
		body = m->enemy_modelskin;
		break;
	}

	if ( Q_stricmp( head, body ) == 0 ) {
		UI_DrawProportionalString( 497, 64, UIE_ModelName( body ), UI_CENTER, text_color_normal );
		UI_DrawProportionalString( 497, 378, UIE_ModelSkin( body ), UI_CENTER, text_color_normal );
	} else {
		scale = UI_ProportionalSizeScale( UI_SMALLFONT );

		style = UI_CENTER;
		if ( highlightFlags & 1 ) {
			dy = (int)( 27.0f * scale / 2.0f );
			style |= UI_SMALLFONT | UI_INVERSE;
		} else {
			dy = 13;
		}
		UI_DrawProportionalString( 497, 64 - dy, UIE_ModelName( head ), style, text_color_normal );
		UI_DrawProportionalString( 497, 64 + dy, UIE_ModelSkin( head ), style, text_color_normal );

		style = UI_CENTER;
		if ( highlightFlags & 2 ) {
			dy = (int)( 27.0f * scale / 2.0f );
			style |= UI_SMALLFONT | UI_INVERSE;
		} else {
			dy = 13;
		}
		UI_DrawProportionalString( 497, 378 - dy, UIE_ModelName( body ), style, text_color_normal );
		UI_DrawProportionalString( 497, 378 + dy, UIE_ModelSkin( body ), style, text_color_normal );
	}
}


/*
=================
PlayerModel_DrawPlayer
=================
*/
static void PlayerModel_DrawPlayer( void *self ) {
	if ( !s_playermodel.animating ) {
		int flags = 0;
		if ( s_playermodel.splitmodel.curvalue == 0 ) {
			if ( s_playermodel.bodypart.curvalue == 1 ) {
				flags |= 2;
			} else {
				flags |= 1;
			}
		}
		PlayerModel_DrawModelNames( flags );
	}
	UIE_PlayerInfo_DrawModel( &s_playermodel.model );
}


/*
=================
PlayerModel_SetMenuItems
=================
*/
static void PlayerModel_SetMenuItems( void ) {
	model_t *m;
	char *body;
	char *head;
	char *otherBody;
	char *otherHead;

	s_playermodel.animsfx.curvalue = (int)trap_Cvar_VariableValue( "uie_s_animsfx" );

	m = &s_playermodel.model;
	switch ( UIE_PlayerInfo_GetTeamModel() ) {
	case MODELTYPE_DM:
		s_playermodel.modeltype.curvalue = MODELTYPE_DM;
		body = m->modelskin;
		head = m->headskin;
		otherBody = m->enemy_modelskin;
		otherHead = m->enemy_headskin;
		break;
	case MODELTYPE_TEAM:
		s_playermodel.modeltype.curvalue = MODELTYPE_TEAM;
		body = m->team_modelskin;
		head = m->team_headskin;
		otherBody = m->modelskin;
		otherHead = m->headskin;
		break;
	case MODELTYPE_ENEMY:
		s_playermodel.modeltype.curvalue = MODELTYPE_ENEMY;
		body = m->enemy_modelskin;
		head = m->enemy_headskin;
		otherBody = m->team_modelskin;
		otherHead = m->team_headskin;
		break;
	}

	if ( Q_stricmp( body, head ) == 0 )
		s_playermodel.splitmodel.curvalue = 1;
	else
		s_playermodel.splitmodel.curvalue = 0;

	if ( Q_stricmp( otherBody, otherHead ) == 0 )
		s_playermodel.savedSimpleMode = 1;
	else
		s_playermodel.savedSimpleMode = 0;

	strncpy( s_playermodel.savedModel, body, sizeof( s_playermodel.savedModel ) );
	strncpy( s_playermodel.savedOtherModel, otherBody, sizeof( s_playermodel.savedOtherModel ) );

	PlayerModel_SelectCurrent( qfalse );
}


/*
=================
PlayerModel_SpinControlInit
=================
*/
static void PlayerModel_SpinControlInit( menulist_s *s ) {
	float scale;
	int x, y;
	int maxw;
	int w;
	int h;
	const char *str;

	scale = UI_ProportionalSizeScale( UI_SMALLFONT );
	x = s->generic.x;
	y = s->generic.y;
	maxw = 0;
	h = (int)( 27.0f * scale );

	s->numitems = 0;
	while ( ( str = s->itemnames[s->numitems] ) != NULL ) {
		w = (int)( UI_ProportionalStringWidth( str ) * scale );
		if ( w > maxw ) {
			maxw = w;
		}
		s->numitems++;
	}

	if ( s->generic.flags & QMF_RIGHT_JUSTIFY ) {
		x -= maxw;
	} else if ( s->generic.flags & QMF_CENTER_JUSTIFY ) {
		x -= maxw / 2;
	}

	s->generic.left   = (int)( x - 3.0f * scale );
	s->generic.right  = (int)( x + maxw + 3.0f * scale );
	s->generic.top    = y;
	s->generic.bottom = y + h;
}


/*
=================
PlayerModel_SpinControlDraw
=================
*/
static void PlayerModel_SpinControlDraw( void *self ) {
	menulist_s *s;
	int style;
	float *color;

	s = (menulist_s *)self;
	style = UI_SMALLFONT;

	if ( s->generic.flags & QMF_RIGHT_JUSTIFY ) {
		style |= UI_RIGHT;
	} else if ( s->generic.flags & QMF_CENTER_JUSTIFY ) {
		style |= UI_CENTER;
	}

	if ( s->generic.flags & QMF_GRAYED ) {
		color = text_color_disabled;
	} else {
		color = text_color_normal;
		if ( s->generic.flags & QMF_PULSEIFFOCUS ) {
			if ( Menu_ItemAtCursor( s->generic.parent ) == s ) {
				style |= UI_PULSE;
			} else {
				style |= UI_INVERSE;
			}
		}
	}

	UI_DrawProportionalString( s->generic.x, s->generic.y, s->itemnames[s->curvalue], style, color );
}


/*
=================
PlayerModel_MenuDraw
=================
*/
static void PlayerModel_MenuDraw( void ) {
	Menu_Draw( &s_playermodel.menu );

	if ( !s_playermodel.animating ) {
		const char *p;
		char ch[2];
		int y;

		ch[1] = '\0';
		p = "MODELS";
		y = 56;
		while ( *p ) {
			ch[0] = *p++;
			UI_DrawProportionalString( 24, y, ch, UI_CENTER|UI_SMALLFONT, color_red );
			y += 19;
		}
		UI_DrawProportionalString( 288, 412, "SKINS", UI_LEFT|UI_SMALLFONT, color_red );
	}
}


/*
=================
PlayerModel_MenuInit
=================
*/
static void PlayerModel_MenuInit( void ) {
	int	i, j, k;
	int	x, y;
	menutext_s *t;

	memset( &s_playermodel, 0, sizeof( playermodel_t ) );

	s_playermodel.menu.draw       = PlayerModel_MenuDraw;
	PlayerModel_Cache();

	s_playermodel.menu.key        = PlayerModel_MenuKey;
	s_playermodel.menu.wrapAround = qtrue;
	s_playermodel.menu.fullscreen = qtrue;

	s_playermodel.banner.generic.type  = MTYPE_BTEXT;
	s_playermodel.banner.generic.x     = 320;
	s_playermodel.banner.generic.y     = 16;
	s_playermodel.banner.string        = "PLAYER MODEL";
	s_playermodel.banner.color         = color_white;
	s_playermodel.banner.style         = UI_CENTER;

	s_playermodel.framel.generic.type  = MTYPE_BITMAP;
	s_playermodel.framel.generic.name  = MODEL_FRAMEL;
	s_playermodel.framel.generic.flags = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	s_playermodel.framel.generic.x     = 0;
	s_playermodel.framel.generic.y     = 78;
	s_playermodel.framel.width         = 256;
	s_playermodel.framel.height        = 329;

	s_playermodel.framer.generic.type  = MTYPE_BITMAP;
	s_playermodel.framer.generic.name  = MODEL_FRAMER;
	s_playermodel.framer.generic.flags = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	s_playermodel.framer.generic.x     = 376;
	s_playermodel.framer.generic.y     = 76;
	s_playermodel.framer.width         = 256;
	s_playermodel.framer.height        = 334;

	s_playermodel.ports.generic.type  = MTYPE_BITMAP;
	s_playermodel.ports.generic.name  = MODEL_PORTS;
	s_playermodel.ports.generic.flags = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	s_playermodel.ports.generic.x     = 40;
	s_playermodel.ports.generic.y     = 56;
	s_playermodel.ports.width         = 280;
	s_playermodel.ports.height        = 280;

	y = 56;
	for ( i = 0, k = 0; i < PLAYERGRID_ROWS; i++ ) {
		x = 40;
		for ( j = 0; j < PLAYERGRID_COLS; j++, k++ ) {
			s_playermodel.pics[k].generic.type      = MTYPE_BITMAP;
			s_playermodel.pics[k].generic.flags     = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
			s_playermodel.pics[k].generic.id        = ID_PLAYERPIC0 + k;
			s_playermodel.pics[k].generic.ownerdraw = PlayerModel_PicDraw;
			s_playermodel.pics[k].generic.callback  = PlayerModel_PicEvent;
			s_playermodel.pics[k].generic.x         = x;
			s_playermodel.pics[k].generic.y         = y;
			s_playermodel.pics[k].width             = 64;
			s_playermodel.pics[k].height            = 64;
			s_playermodel.pics[k].focuspic          = MODEL_SELECT;
			s_playermodel.pics[k].focuscolor        = colorRed;
			PlayerModel_PicInit( &s_playermodel.pics[k] );
			x += 64 + 8;
		}
		y += 64 + 8;
	}

	y = 344;
	x = 4;
	s_playermodel.skinports.generic.type  = MTYPE_BITMAP;
	s_playermodel.skinports.generic.name  = MODEL_SKINPORTS;
	s_playermodel.skinports.generic.flags = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
	s_playermodel.skinports.generic.x     = x;
	s_playermodel.skinports.generic.y     = y;
	s_playermodel.skinports.width         = 352;
	s_playermodel.skinports.height        = 64;

	for ( i = 0; i < MAX_SKINSPERPAGE; i++ ) {
		s_playermodel.skinpics[i].generic.type      = MTYPE_BITMAP;
		s_playermodel.skinpics[i].generic.flags     = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
		s_playermodel.skinpics[i].generic.id        = ID_SKINPIC0 + i;
		s_playermodel.skinpics[i].generic.ownerdraw = PlayerModel_PicDraw;
		s_playermodel.skinpics[i].generic.callback  = PlayerModel_SkinEvent;
		s_playermodel.skinpics[i].generic.x         = x;
		s_playermodel.skinpics[i].generic.y         = y;
		s_playermodel.skinpics[i].width             = 64;
		s_playermodel.skinpics[i].height            = 64;
		s_playermodel.skinpics[i].focuspic          = MODEL_SELECT;
		s_playermodel.skinpics[i].focuscolor        = colorRed;
		PlayerModel_PicInit( &s_playermodel.skinpics[i] );
		x += 64 + 8;
	}

	y += 64 + 8;
	s_playermodel.skinarrows.generic.type  = MTYPE_BITMAP;
	s_playermodel.skinarrows.generic.name  = MODEL_ARROWS;
	s_playermodel.skinarrows.generic.flags = QMF_INACTIVE|QMF_HIDDEN;
	s_playermodel.skinarrows.generic.x     = 160;
	s_playermodel.skinarrows.generic.y     = y;
	s_playermodel.skinarrows.width         = 128;
	s_playermodel.skinarrows.height        = 32;

	s_playermodel.skinleft.generic.type     = MTYPE_BITMAP;
	s_playermodel.skinleft.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_HIDDEN;
	s_playermodel.skinleft.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.skinleft.generic.id       = ID_PREVSKINPAGE;
	s_playermodel.skinleft.generic.x        = 160;
	s_playermodel.skinleft.generic.y        = y;
	s_playermodel.skinleft.width            = 64;
	s_playermodel.skinleft.height           = 32;
	s_playermodel.skinleft.focuspic         = MODEL_ARROWSL;

	s_playermodel.skinright.generic.type     = MTYPE_BITMAP;
	s_playermodel.skinright.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_HIDDEN;
	s_playermodel.skinright.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.skinright.generic.id       = ID_NEXTSKINPAGE;
	s_playermodel.skinright.generic.x        = 221;
	s_playermodel.skinright.generic.y        = y;
	s_playermodel.skinright.width            = 64;
	s_playermodel.skinright.height           = 32;
	s_playermodel.skinright.focuspic         = MODEL_ARROWSR;

	s_playermodel.model.bitmap.generic.type      = MTYPE_BITMAP;
	s_playermodel.model.bitmap.generic.flags     = QMF_INACTIVE;
	s_playermodel.model.bitmap.generic.ownerdraw = PlayerModel_DrawPlayer;
	s_playermodel.model.bitmap.generic.x         = 360;
	s_playermodel.model.bitmap.generic.y         = -40;
	s_playermodel.model.bitmap.width             = 32*10;
	s_playermodel.model.bitmap.height            = 56*10;

	s_playermodel.arrows.generic.type  = MTYPE_BITMAP;
	s_playermodel.arrows.generic.name  = MODEL_ARROWS_VERT;
	s_playermodel.arrows.generic.flags = QMF_INACTIVE;
	s_playermodel.arrows.generic.x     = 4;
	s_playermodel.arrows.generic.y     = 176;
	s_playermodel.arrows.width         = 48;
	s_playermodel.arrows.height        = 128;

	s_playermodel.up.generic.type     = MTYPE_BITMAP;
	s_playermodel.up.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_playermodel.up.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.up.generic.id       = ID_PREVPAGE;
	s_playermodel.up.generic.x        = 4;
	s_playermodel.up.generic.y        = 176;
	s_playermodel.up.width            = 48;
	s_playermodel.up.height           = 64;
	s_playermodel.up.focuspic         = MODEL_ARROWS_TOP;

	s_playermodel.down.generic.type     = MTYPE_BITMAP;
	s_playermodel.down.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_playermodel.down.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.down.generic.id       = ID_NEXTPAGE;
	s_playermodel.down.generic.x        = 4;
	s_playermodel.down.generic.y        = 237;
	s_playermodel.down.width            = 48;
	s_playermodel.down.height           = 64;
	s_playermodel.down.focuspic         = MODEL_ARROWS_BOT;

	s_playermodel.back.generic.type     = MTYPE_BITMAP;
	s_playermodel.back.generic.name     = MODEL_BACK0;
	s_playermodel.back.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_playermodel.back.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.back.generic.id       = ID_BACK;
	s_playermodel.back.generic.x        = 0;
	s_playermodel.back.generic.y        = 480-64;
	s_playermodel.back.width            = 128;
	s_playermodel.back.height           = 64;
	s_playermodel.back.focuspic         = MODEL_BACK1;

	s_playermodel.animate.generic.type     = MTYPE_BITMAP;
	s_playermodel.animate.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
	s_playermodel.animate.generic.callback = PlayerModel_MenuEvent;
	s_playermodel.animate.generic.id       = ID_ANIMATE;
	s_playermodel.animate.generic.x        = 502;
	s_playermodel.animate.generic.y        = 480-64;
	s_playermodel.animate.width            = 128;
	s_playermodel.animate.height           = 64;

	s_playermodel.animsfx.generic.type      = MTYPE_SPINCONTROL;
	s_playermodel.animsfx.generic.name      = "";
	s_playermodel.animsfx.generic.flags     = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
	s_playermodel.animsfx.generic.callback  = PlayerModel_MenuEvent;
	s_playermodel.animsfx.generic.ownerdraw = PlayerModel_SpinControlDraw;
	s_playermodel.animsfx.generic.id        = ID_ANIMSFX;
	s_playermodel.animsfx.generic.x         = 192;
	s_playermodel.animsfx.generic.y         = 432;
	s_playermodel.animsfx.itemnames         = animsfx_list;
	PlayerModel_SpinControlInit( &s_playermodel.animsfx );

	s_playermodel.modeltype.generic.type      = MTYPE_SPINCONTROL;
	s_playermodel.modeltype.generic.name      = "";
	s_playermodel.modeltype.generic.flags     = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
	s_playermodel.modeltype.generic.callback  = PlayerModel_MenuEvent;
	s_playermodel.modeltype.generic.ownerdraw = PlayerModel_SpinControlDraw;
	s_playermodel.modeltype.generic.id        = ID_MODELTYPE;
	s_playermodel.modeltype.generic.x         = 192;
	s_playermodel.modeltype.generic.y         = 450;
	s_playermodel.modeltype.itemnames         = modeltype_list;
	PlayerModel_SpinControlInit( &s_playermodel.modeltype );

	s_playermodel.splitmodel.generic.type      = MTYPE_SPINCONTROL;
	s_playermodel.splitmodel.generic.name      = "";
	s_playermodel.splitmodel.generic.flags     = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
	s_playermodel.splitmodel.generic.callback  = PlayerModel_MenuEvent;
	s_playermodel.splitmodel.generic.ownerdraw = PlayerModel_SpinControlDraw;
	s_playermodel.splitmodel.generic.id        = ID_SPLITMODEL;
	s_playermodel.splitmodel.generic.x         = 360;
	s_playermodel.splitmodel.generic.y         = 450;
	s_playermodel.splitmodel.itemnames         = splitmodel_list;
	PlayerModel_SpinControlInit( &s_playermodel.splitmodel );

	s_playermodel.bodypart.generic.type      = MTYPE_SPINCONTROL;
	s_playermodel.bodypart.generic.name      = "";
	s_playermodel.bodypart.generic.flags     = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS|QMF_NODEFAULTINIT;
	s_playermodel.bodypart.generic.callback  = PlayerModel_MenuEvent;
	s_playermodel.bodypart.generic.ownerdraw = PlayerModel_SpinControlDraw;
	s_playermodel.bodypart.generic.id        = ID_BODYPART;
	s_playermodel.bodypart.generic.x         = 360;
	s_playermodel.bodypart.generic.y         = 432;
	s_playermodel.bodypart.itemnames         = bodypart_list;
	PlayerModel_SpinControlInit( &s_playermodel.bodypart );

	s_playermodel.uiename.generic.type  = MTYPE_BITMAP;
	s_playermodel.uiename.generic.flags = QMF_INACTIVE|QMF_HIGHLIGHT;
	s_playermodel.uiename.generic.x     = 570;
	s_playermodel.uiename.generic.y     = 400;
	s_playermodel.uiename.width         = 64;
	s_playermodel.uiename.height        = 16;
	s_playermodel.uiename.focuspic      = MODEL_UIE_NAME;
	s_playermodel.uiename.focuscolor    = uie_name_color;

	if ( MAX_ANIMCONTROLS < numAnimControls ) {
		trap_Print( "Animation menu: not enough controls\n" );
		numAnimControls = MAX_ANIMCONTROLS;
	}

	for ( i = 0; i < numAnimControls; i++ ) {
		t = &s_playermodel.animitems[i];
		animControls[i].item = t;
		t->generic.type     = MTYPE_PTEXT;
		t->generic.flags    = QMF_CENTER_JUSTIFY|QMF_PULSEIFFOCUS|QMF_SMALLFONT;
		t->generic.x        = (int)( 200.0f + 100.0f * animControls[i].col );
		t->generic.y        = (int)( 56.0f + 19.0f * ( animControls[i].row + 0.5f ) );
		t->generic.id       = ID_ANIMCONTROL0 + i;
		t->generic.callback = PlayerModel_AnimEvent;
		t->string           = (char *)animControls[i].name;
		t->style            = UI_CENTER|UI_SMALLFONT|UI_DROPSHADOW;
		t->color            = color_red;
	}

	UIE_ModelRotate_Init( &s_playermodel.menu, &s_playermodel.model.spin, PlayerModel_RotateEvent, 448, 416 );

	Menu_AddItem( &s_playermodel.menu, &s_playermodel.banner );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.framel );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.framer );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.ports );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.skinports );

	for ( i = 0; i < MAX_MODELSPERPAGE; i++ ) {
		Menu_AddItem( &s_playermodel.menu, &s_playermodel.pics[i] );
	}
	for ( i = 0; i < MAX_SKINSPERPAGE; i++ ) {
		Menu_AddItem( &s_playermodel.menu, &s_playermodel.skinpics[i] );
	}

	Menu_AddItem( &s_playermodel.menu, &s_playermodel.model.bitmap );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.arrows );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.up );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.down );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.skinarrows );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.skinleft );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.skinright );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.back );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.animate );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.animsfx );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.splitmodel );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.bodypart );
	Menu_AddItem( &s_playermodel.menu, &s_playermodel.modeltype );

	for ( i = 0; i < numAnimControls; i++ ) {
		Menu_AddItem( &s_playermodel.menu, &s_playermodel.animitems[i] );
	}

	if ( random() < 0.1f ) {
		Menu_AddItem( &s_playermodel.menu, &s_playermodel.uiename );
	}

	UIE_PlayerInfo_InitModel( &s_playermodel.model );
	s_playermodel.model.bNoIdleAnim = qtrue;
	s_playermodel.model.bNoAutoUpdate = qtrue;
	s_playermodel.model.bAllowShot = qtrue;

	PlayerModel_SetMenuItems();
	PlayerModel_SetActiveControls();
}


/*
=================
PlayerModel_Cache
=================
*/
void PlayerModel_Cache( void ) {
	int	i;

	for ( i = 0; playermodel_artlist[i]; i++ ) {
		trap_R_RegisterShaderNoMip( playermodel_artlist[i] );
	}

	PlayerModel_BuildList();
	for ( i = 0; i < s_playermodel.nummodels; i++ ) {
		trap_R_RegisterShaderNoMip( s_playermodel.modelnames[i] );
	}
}


/*
=================
UI_PlayerModelMenu
=================
*/
void UI_PlayerModelMenu( void ) {
	PlayerModel_MenuInit();
	UI_PushMenu( &s_playermodel.menu );
	if ( s_playermodel.selectedmodel != -1 ) {
		Menu_SetCursorToItem( &s_playermodel.menu, &s_playermodel.pics[s_playermodel.selectedmodel % MAX_MODELSPERPAGE] );
	}
}
