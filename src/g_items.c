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
#include "g_local.h"

/*

  Items are any object that a player can touch to gain some effect.

  Pickup will return the number of seconds until they should respawn.

  all items should pop when dropped in lava or slime

  Respawnable items don't actually go away when picked up, they are
  just made invisible and untouchable.  This allows them to ride
  movers and respawn apropriately.
*/


#define	RESPAWN_ARMOR		25
#define	RESPAWN_HEALTH		35
#define	RESPAWN_AMMO		40
#define	RESPAWN_HOLDABLE	60
#define	RESPAWN_MEGAHEALTH	35
#define	RESPAWN_POWERUP		120

static int numSillyQuads = 0;
static int totalSillyQuads = 0;
static gentity_t *lastSillyQuad = NULL;

//======================================================================

/*
===============
G_BonusQuadWarningThink
===============
*/
void G_BonusQuadWarningThink( gentity_t *ent ) {
	int sound;

	switch ( ent->item->giTag ) {
	case PW_QUAD:
		sound = G_SoundIndex( "sound/items/quadin10.wav" );
		if ( level.bonusQuadRed == ent ) {
			trap_SendServerCommand( -1, "cp \"Bonus quad to losing ^1RED^7 team\nin ^310 seconds^7!\n\"" );
			trap_SendServerCommand( -1, "print \"Bonus quad to losing ^1RED^7 team in ^310 seconds^7!\n\"" );
		} else if ( level.bonusQuadBlue == ent ) {
			trap_SendServerCommand( -1, "cp \"Bonus quad to losing ^4BLUE^7 team\nin ^310 seconds^7!\n\"" );
			trap_SendServerCommand( -1, "print \"Bonus quad to losing ^4BLUE^7 team in ^310 seconds^7!\n\"" );
		}
		break;
	default:
		sound = G_SoundIndex( "sound/world/buzzer.wav" );
		break;
	}

	G_GlobalSound( ent, CHAN_ITEM, sound );
	ent->nextthink = level.time + 10000;
	ent->think = RespawnItem;
}

//======================================================================

int Pickup_Powerup( gentity_t *ent, gentity_t *other ) {
	int			quantity;
	int			i;
	gclient_t	*client;
	int			runeTag;
	gentity_t	*clEnt;

	runeTag = PW_STRENGTH;

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		if ( !strcmp( ent->classname, "item_str_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_STRENGTH;
			other->client->ps.powerups[PW_STRENGTH] += 1000000000;
			runeTag = PW_STRENGTH;
		}
		if ( !strcmp( ent->classname, "item_hst_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_HASTE_RUNE;
			other->client->ps.powerups[PW_HASTE_RUNE] += 1000000000;
			runeTag = PW_HASTE_RUNE;
		}
		if ( !strcmp( ent->classname, "item_res_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_RESISTANCE;
			other->client->ps.powerups[PW_RESISTANCE] += 1000000000;
			runeTag = PW_RESISTANCE;
		}
		if ( !strcmp( ent->classname, "item_reg_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_REGEN_RUNE;
			other->client->ps.powerups[PW_REGEN_RUNE] += 1000000000;
			runeTag = PW_REGEN_RUNE;
		}
		if ( !strcmp( ent->classname, "item_vmp_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_VAMPIRE;
			other->client->ps.powerups[PW_VAMPIRE] += 1000000000;
			runeTag = PW_VAMPIRE;
		}
		if ( !strcmp( ent->classname, "item_grp_cctf" ) ) {
			other->client->ps.stats[STAT_RUNE] = PW_GRAPPLE_RUNE;
			other->client->ps.powerups[PW_GRAPPLE_RUNE] += 1000000000;
			runeTag = PW_GRAPPLE_RUNE;
		}

		if ( !strcmp( ent->classname, "item_str_cctf" ) ||
			 !strcmp( ent->classname, "item_hst_cctf" ) ||
			 !strcmp( ent->classname, "item_res_cctf" ) ||
			 !strcmp( ent->classname, "item_reg_cctf" ) ||
			 !strcmp( ent->classname, "item_vmp_cctf" ) ||
			 !strcmp( ent->classname, "item_grp_cctf" ) ) {
			for ( i = 0; i < level.maxclients; i++ ) {
				clEnt = &g_entities[i];
				if ( clEnt->client ) {
					if ( clEnt->client->ps.powerups[runeTag] == -666 ) {
						clEnt->client->ps.powerups[runeTag] = 0;
					}
				}
			}
			return -1;
		}
	}

	if ( g_gametype.integer == GT_PORTAL && ent->item->giTag == PW_SILLYQUAD ) {
		numSillyQuads--;
		ent->think = RespawnItem;
		ent->nextthink = level.time + 3000;

		if ( p_miniGame.integer == 1 && other->inMinigame == 1 ) {
			other->client->ps.persistant[PERS_SCORE] += 2;
			CalculateRanks();
			trap_SendServerCommand( -1, va( "print \"%s grabbed a silly quad!\n\"", other->client->pers.netname ) );
			ent->health = other->client->ps.stats[STAT_HEALTH] =
				other->client->ps.stats[STAT_MAX_HEALTH] + 25;
			other->client->ps.stats[STAT_ARMOR] = 125;
		}
	}

	if ( g_gametype.integer != GT_PORTAL ) {
		if ( ent->item->giTag == PW_QUAD ) {
			if ( other->client->pers.autoradio && g_gametype.integer >= GT_TEAM ) {
				trap_SendServerCommand( other - g_entities, "autoradio event_gotquad" );
			}
		}
	}

	if ( !other->client->ps.powerups[ent->item->giTag] ) {
		// round timing to seconds to make multiple powerup timers
		// count in sync
		other->client->ps.powerups[ent->item->giTag] =
			level.time - ( level.time % 1000 );
	}

	if ( ent->count ) {
		quantity = ent->count;
	} else {
		quantity = ent->item->quantity;
	}

	other->client->ps.powerups[ent->item->giTag] += quantity * 1000;

	// give any nearby players a "denied" anti-reward
	for ( i = 0 ; i < level.maxclients ; i++ ) {
		vec3_t		delta;
		float		len;
		vec3_t		forward;
		trace_t		tr;

		client = &level.clients[i];
		if ( client == other->client ) {
			continue;
		}
		if ( client->pers.connected == CON_DISCONNECTED ) {
			continue;
		}
		if ( client->ps.stats[STAT_HEALTH] <= 0 ) {
			continue;
		}

		// if same team in team game, no sound
		if ( g_gametype.integer != GT_PORTAL && p_miniGame.integer ) {
			if ( g_gametype.integer >= GT_TEAM &&
				 other->client->sess.sessionTeam == client->sess.sessionTeam ) {
				continue;
			}
		}

		// if too far away, no sound
		VectorSubtract( ent->s.pos.trBase, client->ps.origin, delta );
		len = VectorNormalize( delta );
		if ( len > 192 ) {
			continue;
		}

		// if not facing, no sound
		AngleVectors( client->ps.viewangles, forward, NULL, NULL );
		if ( DotProduct( delta, forward ) < 0.4 ) {
			continue;
		}

		// if not line of sight, no sound
		trap_Trace( &tr, client->ps.origin, NULL, NULL, ent->s.pos.trBase, ENTITYNUM_NONE, CONTENTS_SOLID );
		if ( tr.fraction != 1.0 ) {
			continue;
		}

		// anti-reward
		client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_DENIEDREWARD;
	}
	return RESPAWN_POWERUP;
}

//======================================================================

#ifdef MISSIONPACK
int Pickup_PersistantPowerup( gentity_t *ent, gentity_t *other ) {
	int		clientNum;
	char	userinfo[MAX_INFO_STRING];
	float	handicap;
	int		max;

	other->client->ps.stats[STAT_PERSISTANT_POWERUP] = ent->item - bg_itemlist;
	other->client->persistantPowerup = ent;

	switch( ent->item->giTag ) {
	case PW_GUARD:
		clientNum = other->client->ps.clientNum;
		trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );
		handicap = atof( Info_ValueForKey( userinfo, "handicap" ) );
		if( handicap<=0.0f || handicap>100.0f) {
			handicap = 100.0f;
		}
		max = (int)(2 *  handicap);

		other->health = max;
		other->client->ps.stats[STAT_HEALTH] = max;
		other->client->ps.stats[STAT_MAX_HEALTH] = max;
		other->client->ps.stats[STAT_ARMOR] = max;
		other->client->pers.maxHealth = max;
		break;

	case PW_SCOUT:
		clientNum = other->client->ps.clientNum;
		trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );
		handicap = atof( Info_ValueForKey( userinfo, "handicap" ) );
		if( handicap<=0.0f || handicap>100.0f) {
			handicap = 100.0f;
		}
		other->client->pers.maxHealth = handicap;
		other->client->ps.stats[STAT_ARMOR] = 0;
		break;

	case PW_DOUBLER:
		clientNum = other->client->ps.clientNum;
		trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );
		handicap = atof( Info_ValueForKey( userinfo, "handicap" ) );
		if( handicap<=0.0f || handicap>100.0f) {
			handicap = 100.0f;
		}
		other->client->pers.maxHealth = handicap;
		break;
	case PW_AMMOREGEN:
		clientNum = other->client->ps.clientNum;
		trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );
		handicap = atof( Info_ValueForKey( userinfo, "handicap" ) );
		if( handicap<=0.0f || handicap>100.0f) {
			handicap = 100.0f;
		}
		other->client->pers.maxHealth = handicap;
		memset(other->client->ammoTimes, 0, sizeof(other->client->ammoTimes));
		break;
	default:
		clientNum = other->client->ps.clientNum;
		trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );
		handicap = atof( Info_ValueForKey( userinfo, "handicap" ) );
		if( handicap<=0.0f || handicap>100.0f) {
			handicap = 100.0f;
		}
		other->client->pers.maxHealth = handicap;
		break;
	}

	return -1;
}
#endif

//======================================================================

int Pickup_Holdable( gentity_t *ent, gentity_t *other ) {
	other->client->ps.stats[STAT_HOLDABLE_ITEM] = ent->item - bg_itemlist;

	if( ent->item->giTag == HI_KAMIKAZE ) {
		other->client->ps.eFlags |= EF_KAMIKAZE;
	}

	return RESPAWN_HOLDABLE;
}

//======================================================================

int Pickup_Coin( gentity_t *ent, gentity_t *other ) {
	other->client->ps.stats[STAT_COINS] += ent->item->quantity;
	ScorePlum( other, other->r.currentOrigin, ent->item->quantity );
	other->client->ps.persistant[PERS_SCORE] += ent->item->quantity;
	CalculateRanks();

	if ( ent->item->giTag == 0 ) {
		return 5;
	}
	if ( ent->item->giTag == 1 ) {
		return 10;
	}
	if ( ent->item->giTag == 2 ) {
		return 15;
	}
	return 0;
}

//======================================================================

static void Add_Ammo_CCTF( playerState_t *ps, int count, int weapon ) {
	ps->ammo[weapon] += count;

	switch ( weapon ) {
	case WP_MACHINEGUN:
		if ( ps->ammo[weapon] > 200 ) {
			ps->ammo[weapon] = 200;
		}
		break;
	case WP_SHOTGUN:
		if ( ps->ammo[weapon] > 50 ) {
			ps->ammo[weapon] = 50;
		}
		break;
	case WP_GRENADE_LAUNCHER:
		if ( ps->ammo[weapon] > 50 ) {
			ps->ammo[weapon] = 50;
		}
		break;
	case WP_LIGHTNING:
		if ( ps->ammo[weapon] > 160 ) {
			ps->ammo[weapon] = 160;
		}
		break;
	case WP_ROCKET_LAUNCHER:
		if ( ps->ammo[weapon] > 50 ) {
			ps->ammo[weapon] = 50;
		}
		break;
	case WP_RAILGUN:
		if ( ps->ammo[weapon] > 50 ) {
			ps->ammo[weapon] = 50;
		}
		break;
	case WP_PLASMAGUN:
		if ( ps->ammo[weapon] > 110 ) {
			ps->ammo[weapon] = 110;
		}
		break;
	case WP_BFG:
		if ( ps->ammo[weapon] > 20 ) {
			ps->ammo[weapon] = 20;
		}
		break;
	case WP_NAILGUN:
		if ( ps->ammo[weapon] > 100 ) {
			ps->ammo[weapon] = 100;
		}
		break;
	default:
		if ( ps->ammo[weapon] > 200 ) {
			ps->ammo[weapon] = 200;
		}
		break;
	}
}

void Add_Ammo (gentity_t *ent, int weapon, int count) {
	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		Add_Ammo_CCTF( &ent->client->ps, count, weapon );
		return;
	}

	ent->client->ps.ammo[weapon] += count;
	if ( ent->client->ps.ammo[weapon] > 200 ) {
		ent->client->ps.ammo[weapon] = 200;
	}
}

int Pickup_Ammo (gentity_t *ent, gentity_t *other) {
	int		quantity;

	if ( ent->count ) {
		quantity = ent->count;
	} else {
		quantity = ent->item->quantity;
	}

	Add_Ammo (other, ent->item->giTag, quantity);

	return RESPAWN_AMMO;
}

//======================================================================

int Pickup_Weapon (gentity_t *ent, gentity_t *other) {
	int		quantity;

	if ( g_gametype.integer == GT_CCTF || ( level.isLithium && g_gametype.integer != GT_TEAM ) ) {
		if ( !( ent->flags & FL_DROPPED_ITEM ) &&
			 ( other->client->ps.stats[STAT_WEAPONS] & ( 1 << ent->item->giTag ) ) &&
			 !g_weaponRespawnCCTF.integer ) {
			return 0;
		}
	}

	if ( ent->count < 0 ) {
		quantity = 0; // None for you, sir!
	} else {
		if ( ent->count ) {
			quantity = ent->count;
		} else {
			quantity = ent->item->quantity;
		}

		if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) &&
			 ent->item->giTag == WP_LIGHTNING && quantity == 100 ) {
			quantity = 80;
		}

		// dropped items and teamplay weapons always have full ammo
		if ( !( ent->flags & FL_DROPPED_ITEM ) && g_gametype.integer != GT_TEAM ) {
			if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) && !g_weaponRespawnCCTF.integer ) {
			} else {
				// respawning rules
				// drop the quantity if they already have over the minimum
				if ( other->client->ps.ammo[ ent->item->giTag ] < quantity ) {
					quantity = quantity - other->client->ps.ammo[ ent->item->giTag ];
				} else {
					quantity = 1;		// only add a single shot
				}
			}
		}
	}

	// add the weapon
	other->client->ps.stats[STAT_WEAPONS] |= ( 1 << ent->item->giTag );

	Add_Ammo( other, ent->item->giTag, quantity );

	if ( ent->item->giTag == WP_GRAPPLING_HOOK ) {
		other->client->ps.ammo[ent->item->giTag] = -1; // unlimited ammo
	}

	// team deathmatch has slow weapon respawns
	if ( g_gametype.integer == GT_TEAM ) {
		return g_weaponTeamRespawn.integer;
	}

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		if ( ent->flags & FL_DROPPED_ITEM ) {
			return -1;
		}
		return g_weaponRespawnCCTF.integer;
	}

	return g_weaponRespawn.integer;
}

//======================================================================

int Pickup_Health (gentity_t *ent, gentity_t *other) {
	int			max;
	int			quantity;

	// small and mega healths will go over the max
	if ( ent->item->quantity != 5 && ent->item->quantity != 100 ) {
		max = other->client->ps.stats[STAT_MAX_HEALTH];
	} else {
		max = other->client->ps.stats[STAT_MAX_HEALTH] * 2;
		if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
			if ( other->client->ps.powerups[PW_REGEN_RUNE] > 0 ) {
				max = 225;
			}
			if ( ent->item->quantity == 5 ) {
				if ( other->client->hadMegaHealth ) {
					other->client->hadMegaHealth = qtrue;
				}
			} else {
				other->client->hadMegaHealth = qtrue;
			}
		}
	}

	if ( ent->count ) {
		quantity = ent->count;
	} else {
		quantity = ent->item->quantity;
	}

	other->health += quantity;

	if ( other->health > max ) {
		other->health = max;
	}
	other->client->ps.stats[STAT_HEALTH] = other->health;

	if ( ent->item->quantity == 100 ) {
		return RESPAWN_MEGAHEALTH;
	}

	return RESPAWN_HEALTH;
}

//======================================================================

int Pickup_Armor( gentity_t *ent, gentity_t *other ) {
	int *stats;
	int qty;
	int add;
	int maxArmor;

	stats = other->client->ps.stats;
	qty = ent->item->quantity;

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		if ( stats[STAT_ARMOR] <= 0 ) {
			stats[STAT_ARMOR_TYPE] = 0;
		}

		// Upgrade armor class from Green -> Yellow
		if ( qty == 50 && stats[STAT_ARMOR_TYPE] < 1 ) {
			stats[STAT_ARMOR] = (int)( 0.5f * stats[STAT_ARMOR] );
			stats[STAT_ARMOR_TYPE] = 1;
			if ( stats[STAT_ARMOR] > 1.0f * stats[STAT_MAX_HEALTH] ) {
				return RESPAWN_ARMOR;
			}
		}

		// Upgrade armor class to Red
		if ( qty == 100 && stats[STAT_ARMOR_TYPE] < 2 ) {
			if ( stats[STAT_ARMOR_TYPE] == 0 )
				stats[STAT_ARMOR] = (int)( 0.375f * stats[STAT_ARMOR] );
			else
				stats[STAT_ARMOR] = (int)( 0.75f * stats[STAT_ARMOR] );
			stats[STAT_ARMOR_TYPE] = 2;
			if ( stats[STAT_ARMOR] > 2.0f * stats[STAT_MAX_HEALTH] ) {
				return RESPAWN_ARMOR;
			}
		}

		add = ( ent->count > 0 ) ? ent->count : qty;

		if ( qty <= 5 ) {
			maxArmor = stats[STAT_MAX_HEALTH] * 2;
		} else {
			switch ( stats[STAT_ARMOR_TYPE] ) {
			case 0:
			default:
				maxArmor = (int)( 0.5f * stats[STAT_MAX_HEALTH] );
				break;
			case 1:
				if ( qty == 25 ) {
					add = (int)( 0.5f * add );
				}
				maxArmor = (int)( 1.0f * stats[STAT_MAX_HEALTH] );
				break;
			case 2:
				if ( qty == 25 ) {
					add = (int)( 0.375f * add );
				} else if ( qty == 50 ) {
					add = (int)( 0.75f * add );
				}
				maxArmor = (int)( 2.0f * stats[STAT_MAX_HEALTH] );
				break;
			}
		}

		stats[STAT_ARMOR] += add;
		if ( stats[STAT_ARMOR] > maxArmor ) {
			stats[STAT_ARMOR] = maxArmor;
		}
		return RESPAWN_ARMOR;
	} else {
		other->client->ps.stats[STAT_ARMOR] += ent->item->quantity;
		if ( other->client->ps.stats[STAT_ARMOR] > other->client->ps.stats[STAT_MAX_HEALTH] * 2 ) {
			other->client->ps.stats[STAT_ARMOR] = other->client->ps.stats[STAT_MAX_HEALTH] * 2;
		}

		return RESPAWN_ARMOR;
	}

	return RESPAWN_ARMOR;
}

//======================================================================

void RespawnRune( gentity_t *ent ) {
	ent->r.contents = CONTENTS_TRIGGER;
	ent->s.eFlags &= ~EF_NODRAW;
	ent->r.svFlags &= ~SVF_NOCLIENT;
	trap_LinkEntity( ent );
	ent->nextthink = level.time + 60000;
	ent->think = FinishSpawningRune;
}

//======================================================================

/*
===============
RespawnItem
===============
*/
void RespawnItem( gentity_t *ent ) {
	// Portal silly quad respawn logic
	if ( ent->item->giTag == PW_SILLYQUAD && g_gametype.integer == GT_PORTAL ) {
		ent->nextthink = level.time + 3000;
		if ( lastSillyQuad == ent ) {
			return;
		}
		if ( numSillyQuads >= 1 ) {
			return;
		}
		{
			int r;
			r = (int)( random() * 10.0f ) % 2;
			if ( r == 0 ) {
				return;
			}
		}
		lastSillyQuad = ent;
		numSillyQuads++;
		ent->r.contents = CONTENTS_TRIGGER;
		ent->s.eFlags &= ~EF_NODRAW;
		ent->r.svFlags &= ~SVF_NOCLIENT;
		trap_LinkEntity( ent );
		ent->nextthink = 0;
		return;
	}

	// randomly select from teamed entities
	if ( ent->team ) {
		gentity_t	*master;
		int	count;
		int choice;

		if ( !ent->teammaster ) {
			G_Error( "RespawnItem: bad teammaster");
		}
		master = ent->teammaster;

		for ( count = 0, ent = master; ent; ent = ent->teamchain, count++ )
			;

		choice = rand() % count;

		for ( count = 0, ent = master; count < choice; ent = ent->teamchain, count++ )
			;
	}

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		ent->s.clientNum = -1;
	}

	ent->r.contents = CONTENTS_TRIGGER;
	ent->s.eFlags &= ~EF_NODRAW;
	ent->r.svFlags &= ~SVF_NOCLIENT;
	trap_LinkEntity (ent);

	if ( ent->item->giType == IT_POWERUP ) {
		// play powerup spawn sound to all clients
		gentity_t	*te;

		// if the powerup respawn sound should Not be global
		if ( ent->speed ) {
			te = G_TempEntity( ent->s.pos.trBase, EV_GENERAL_SOUND );
		} else {
			te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_SOUND );
		}
		te->s.eventParm = G_SoundIndex( "sound/items/poweruprespawn.wav" );
		te->r.svFlags |= SVF_BROADCAST;
	}

	if ( ent->item->giType == IT_HOLDABLE && ent->item->giTag == HI_KAMIKAZE ) {
		gentity_t	*te;

		if ( ent->speed ) {
			te = G_TempEntity( ent->s.pos.trBase, EV_GENERAL_SOUND );
		} else {
			te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_SOUND );
		}
		te->s.eventParm = G_SoundIndex( "sound/items/kamikazerespawn.wav" );
		te->r.svFlags |= SVF_BROADCAST;
	}

	// play the normal respawn sound only to nearby clients
	if ( g_gametype.integer != GT_PORTAL ) {
		G_AddEvent( ent, EV_ITEM_RESPAWN, 0 );
	}

	ent->nextthink = 0;
}


static void DroppedItem_EnableOwnerTouch( gentity_t *ent ) {
	ent->s.clientNum = -1;
	if ( ent->item->giType != IT_WEAPON ) {
		ent->s.modelindex2 = 1;
	} else {
		ent->s.modelindex2 = 0;
	}

	if ( ent->item->giType == IT_TEAM ) {
		ent->think = Team_DroppedFlagThink;
		ent->nextthink = level.time + 60000;
		Team_CheckDroppedItem( ent );
	} else {
		ent->think = G_FreeEntity;
		ent->nextthink = level.time + 30000;
	}
}

gentity_t *LaunchDroppedItem( gitem_t *item, vec3_t origin, vec3_t velocity, int clientNum, int pickupDelay ) {
	gentity_t	*dropped;

	dropped = G_Spawn();

	dropped->s.eType = ET_ITEM;
	dropped->s.modelindex = item - bg_itemlist;
	dropped->s.modelindex2 = 2;
	dropped->s.clientNum = clientNum;

	dropped->classname = item->classname;
	dropped->item = item;
	VectorSet( dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );
	VectorSet( dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );
	dropped->r.contents = CONTENTS_TRIGGER;

	dropped->touch = Touch_Item;

	G_SetOrigin( dropped, origin );
	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;
	VectorCopy( velocity, dropped->s.pos.trDelta );

	dropped->think = DroppedItem_EnableOwnerTouch;
	dropped->nextthink = level.time + pickupDelay;

	dropped->flags = FL_DROPPED_ITEM;

	trap_LinkEntity( dropped );

	return dropped;
}


/*
===============
Touch_Item
===============
*/
void Touch_Item (gentity_t *ent, gentity_t *other, trace_t *trace) {
	int			respawn;
	qboolean	predict;
	static int	lastUnbalancedMsgTime = 0;

	if ( !other->client )
		return;
	if ( other->health < 1 )
		return;		// dead people can't pickup

	// Unbalanced teams flag lock
	if ( ent->item->giType == IT_TEAM ) {
		if ( Team_IsUnbalanced( OtherTeam( other->client->sess.sessionTeam ), -1 ) ) {
			if ( level.time - lastUnbalancedMsgTime > 2000 ) {
				lastUnbalancedMsgTime = level.time;
				trap_SendServerCommand( -1, va(
					"cp \"^3Teams are unbalanced!\n^7%s team can't touch flags\nMax difference of ^3%d^7 allowed\"",
					( other->client->sess.sessionTeam == TEAM_RED ) ? "^1RED^7" : "^4BLUE^7",
					g_teamForceBalance.integer ) );
			}
			return;
		}
	}

	// the same pickup rules are used for client side and server side
	if ( !BG_CanItemBeGrabbed( g_gametype.integer, &ent->s, &other->client->ps, level.isLithium ) ) {
		if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) && ent->item->giType == IT_POWERUP ) {
			if ( !( other->client->ps.powerups[PW_STRENGTH] > 0 ||
					other->client->ps.powerups[PW_HASTE_RUNE] > 0 ||
					other->client->ps.powerups[PW_REGEN_RUNE] > 0 ||
					other->client->ps.powerups[PW_RESISTANCE] > 0 ||
					other->client->ps.powerups[PW_VAMPIRE] > 0 ||
					other->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 ) &&
				 other->client->runeCooldownTime < level.time ) {
				if ( g_runerepick.integer )
					G_PrintClient( other, va( "print \"You can't pick up a rune you dropped for %d seconds.\n\"", 5 ) );
				else
					G_PrintClient( other, va( "print \"You can't pick up a rune you dropped.\n\"" ) );
				return;
			}
			if ( other->client->runeCooldownTime < level.time ) {
				G_PrintClient( other, "print \"You already have a rune.\n\"" );
			}
		}
		return;
	}

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		if ( !BG_CanItemBeGrabbed( g_gametype.integer, &ent->s, &other->client->ps, level.isLithium ) &&
			( ent->item->giType != IT_WEAPON || !g_weaponRespawnCCTF.integer ) ) {
			return;
		}
	}

	// Bonus quad team restrictions
	if ( level.bonusQuadRed && ent == level.bonusQuadRed &&
		 other && other->client && other->client->sess.sessionTeam == TEAM_BLUE ) {
		G_PrintClient( other, "print \"You can't pickup the ^1RED^7 team's bonus quad.\n\"" );
		return;
	}
	if ( level.bonusQuadBlue && ent == level.bonusQuadBlue &&
		 other && other->client && other->client->sess.sessionTeam == TEAM_RED ) {
		G_PrintClient( other, "print \"You can't pickup the ^4BLUE^7 team's bonus quad.\n\"" );
		return;
	}

	G_LogPrintf( "Item: %i %s\n", other->s.number, ent->item->classname );

	predict = other->client->pers.predictItemPickup;

	// call the item-specific pickup function
	switch( ent->item->giType ) {
	case IT_WEAPON:
		respawn = Pickup_Weapon(ent, other);
		break;
	case IT_AMMO:
		respawn = Pickup_Ammo(ent, other);
		break;
	case IT_ARMOR:
		respawn = Pickup_Armor(ent, other);
		break;
	case IT_HEALTH:
		respawn = Pickup_Health(ent, other);
		break;
	case IT_POWERUP:
		respawn = Pickup_Powerup(ent, other);
		predict = qfalse;
		break;
#ifdef MISSIONPACK
	case IT_PERSISTANT_POWERUP:
		respawn = Pickup_PersistantPowerup(ent, other);
		break;
#endif
	case IT_TEAM:
		respawn = Pickup_Team(ent, other);
		break;
	case IT_HOLDABLE:
		respawn = Pickup_Holdable(ent, other);
		break;
	case IT_COIN:
		respawn = Pickup_Coin(ent, other);
		break;
	default:
		return;
	}

	if ( !ent->item ) {
		return;
	}

	// play the normal pickup sound
	predict = qfalse;
	if ( predict ) {
		G_AddPredictableEvent( other, EV_ITEM_PICKUP, ent->s.modelindex );
	} else {
		G_AddEvent( other, EV_ITEM_PICKUP, ent->s.modelindex );
	}

	// powerup pickups are global broadcasts (except CCTF runes)
	if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) &&
		 ent->item->giType == IT_POWERUP &&
		 ( ent->item->giTag == PW_STRENGTH || ent->item->giTag == PW_HASTE_RUNE ||
		   ent->item->giTag == PW_RESISTANCE || ent->item->giTag == PW_REGEN_RUNE ||
		   ent->item->giTag == PW_VAMPIRE || ent->item->giTag == PW_GRAPPLE_RUNE ) ) {
	} else if ( ent->item->giType == IT_POWERUP || ent->item->giType == IT_TEAM ) {
		gentity_t	*te;

		if ( !ent->speed ) {
			te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_ITEM_PICKUP );
			te->s.eventParm = ent->s.modelindex;
			te->r.svFlags |= SVF_BROADCAST;
		} else {
			te = G_TempEntity( ent->s.pos.trBase, EV_GLOBAL_ITEM_PICKUP );
			te->s.eventParm = ent->s.modelindex;
			te->r.svFlags |= SVF_SINGLECLIENT;
			te->r.singleClient = other->s.number;
		}
	}

	// fire item targets
	G_UseTargets (ent, other);

	if ( !respawn ) {
		return;
	}

	if ( respawn == -1 ) {
		ent->r.svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->unlinkAfterEvent = qtrue;
		if ( ent->flags & FL_DROPPED_ITEM ) {
			ent->freeAfterEvent = qtrue;
		}
		return;
	}

	// wait of -1 will not respawn
	if ( ent->wait == -1 ) {
		ent->r.svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->unlinkAfterEvent = qtrue;
		return;
	}

	// non zero wait overrides respawn time
	if ( ent->wait ) {
		respawn = ent->wait;
	}

	// random can be used to vary the respawn time
	if ( ent->random ) {
		respawn += crandom() * ent->random;
		if ( respawn < 1 ) {
			respawn = 1;
		}
	}

	// dropped items will not respawn
	if ( ent->flags & FL_DROPPED_ITEM ) {
		ent->freeAfterEvent = qtrue;
	}

	// picked up items still stay around, they just don't draw anything
	ent->r.svFlags |= SVF_NOCLIENT;
	ent->s.eFlags |= EF_NODRAW;
	ent->r.contents = 0;

	if ( respawn <= 0 ) {
		ent->nextthink = 0;
		ent->think = 0;
	} else if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) &&
				ent->item->giType == IT_POWERUP && ent->item->giTag == PW_QUAD ) {
		if ( ent->s.generic1 == 666 ) {
			ent->nextthink = level.time + g_cctfBonusQuadTime.integer * 1000 - 10000;
		} else {
			ent->nextthink = level.time + 90000 - 10000;
		}
		ent->think = G_BonusQuadWarningThink;
		trap_LinkEntity( ent );
		return;
	} else {
		if ( ent->item->giTag == PW_SILLYQUAD && ent->item->giType == IT_POWERUP &&
			 g_gametype.integer == GT_PORTAL ) {
			ent->nextthink = level.time + 3000;
		} else {
			ent->nextthink = level.time + respawn * 1000;
		}
		ent->think = RespawnItem;
	}
	trap_LinkEntity( ent );
}


//======================================================================

/*
================
LaunchItem

Spawns an item and tosses it forward
================
*/
gentity_t *LaunchItem( gitem_t *item, vec3_t origin, vec3_t velocity ) {
	gentity_t	*dropped;

	dropped = G_Spawn();

	dropped->s.eType = ET_ITEM;
	dropped->s.modelindex = item - bg_itemlist;	// store item number in modelindex
	dropped->s.modelindex2 = 1; // This is non-zero if it's a dropped item

	dropped->classname = item->classname;
	dropped->item = item;
	VectorSet (dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS);
	VectorSet (dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
	dropped->r.contents = CONTENTS_TRIGGER;

	dropped->touch = Touch_Item;

	G_SetOrigin( dropped, origin );
	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;
	VectorCopy( velocity, dropped->s.pos.trDelta );

	if ( BG_IsFlagGametype( g_gametype.integer ) && item->giType == IT_TEAM ) {
		dropped->think = Team_DroppedFlagThink;
		if ( g_gametype.integer == GT_CTFS ) {
			dropped->nextthink = level.time + g_ctfsRoundTimeLimit.integer * 1000;
		} else if ( g_gametype.integer == GT_CCTF ) {
			dropped->nextthink = level.time + 60000;
		} else {
			dropped->nextthink = level.time + 30000;
		}
		Team_CheckDroppedItem( dropped );
	} else { // auto-remove after 30 seconds
		dropped->think = G_FreeEntity;
		dropped->nextthink = level.time + 30000;
	}

	dropped->flags = FL_DROPPED_ITEM;

	trap_LinkEntity (dropped);

	return dropped;
}

/*
================
Drop_Item

Spawns an item and tosses it forward
================
*/
gentity_t *Drop_Item( gentity_t *ent, gitem_t *item, float angle ) {
	vec3_t	velocity;
	vec3_t	angles;

	VectorCopy( ent->s.apos.trBase, angles );
	angles[YAW] += angle;
	angles[PITCH] = 0;	// always forward

	AngleVectors( angles, velocity, NULL, NULL );
	VectorScale( velocity, 150, velocity );
	velocity[2] += 200 + crandom() * 50;

	return LaunchItem( item, ent->s.pos.trBase, velocity );
}

/*
================
Coin_EnablePickup / Drop_Coins (Portal coin minigame)
================
*/
static void Coin_EnablePickup( gentity_t *ent ) {
	ent->nextthink = level.time + 5000;
	ent->think = G_FreeEntity;
	ent->s.modelindex2 = -1;
}

void Drop_Coins( gentity_t *ent, int damage ) {
	int drop;
	int count;
	int yawStep;
	float pct;
	gitem_t *coinItem;
	vec3_t angles, velocity, origin;
	gentity_t *dropped;

	count = 0;
	yawStep = 0;
	if ( damage > 100 ) {
		damage = 100;
	}

	pct = (float)damage / 100.0f;
	drop = (int)( pct * ent->client->ps.stats[STAT_COINS] );
	drop /= 2;
	ent->client->ps.stats[STAT_COINS] -= drop;
	ScorePlum( ent, ent->r.currentOrigin, -drop );
	ent->client->ps.persistant[PERS_SCORE] += -drop;
	CalculateRanks();

	while ( drop > 0 && count < 10 ) {
		count++;
		if ( drop >= 50 ) {
			drop -= 50;
			coinItem = &bg_itemlist[49];
		} else if ( drop >= 10 ) {
			drop -= 10;
			coinItem = &bg_itemlist[48];
		} else if ( drop >= 1 ) {
			drop -= 1;
			coinItem = &bg_itemlist[47];
		} else {
			drop -= 1;
			coinItem = &bg_itemlist[47];
		}

		VectorCopy( ent->s.apos.trBase, angles );
		angles[YAW] = (float)( yawStep % 360 );
		angles[PITCH] = (float)( 225 + ( rand() % 20 ) );
		yawStep += 54;

		AngleVectors( angles, velocity, NULL, NULL );
		VectorScale( velocity, 300.0f, velocity );
		velocity[2] += (float)( 50 + ( rand() % 50 ) );

		VectorCopy( ent->client->ps.origin, origin );
		origin[2] += 30.0f;

		dropped = LaunchItem( coinItem, origin, velocity );
		dropped->nextthink = level.time + 1000;
		dropped->think = Coin_EnablePickup;
		dropped->s.modelindex2 = ent->client->ps.clientNum + 1;
		dropped->s.eFlags = EF_BOUNCE_HALF;
	}
}

/*
================
Use_Item

Respawn the item
================
*/
void Use_Item( gentity_t *ent, gentity_t *other, gentity_t *activator ) {
	RespawnItem( ent );
}

/*
================
SpawnNewRune / LaunchRune / Drop_Rune / FinishSpawningRune
================
*/
void SpawnNewRune( gentity_t *unused, gitem_t *item ) {
	gentity_t *ent;

	(void)unused;
	ent = G_Spawn();
	ent->s.eType = ET_ITEM;
	ent->s.modelindex = item - bg_itemlist;
	ent->s.modelindex2 = 1;
	ent->classname = item->classname;
	ent->item = item;
	VectorSet( ent->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );
	VectorSet( ent->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );
	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = Touch_Item;
	ent->use = Use_Item;
	ent->flags = FL_DROPPED_ITEM;
	FinishSpawningRune( ent );
}

static gentity_t *LaunchRune( gentity_t *owner, gitem_t *item, vec3_t origin, vec3_t velocity ) {
	gentity_t *dropped;

	(void)owner;
	dropped = G_Spawn();
	dropped->s.eType = ET_ITEM;
	dropped->s.modelindex = item - bg_itemlist;
	dropped->s.modelindex2 = 1;
	dropped->classname = item->classname;
	dropped->item = item;
	VectorSet( dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );
	VectorSet( dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );
	dropped->r.contents = CONTENTS_TRIGGER;
	dropped->touch = Touch_Item;

	G_SetOrigin( dropped, origin );
	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;
	VectorCopy( velocity, dropped->s.pos.trDelta );

	dropped->nextthink = level.time + 60000;
	dropped->think = FinishSpawningRune;
	dropped->flags = FL_DROPPED_ITEM;

	trap_LinkEntity( dropped );
	return dropped;
}

gentity_t *Drop_Rune( gentity_t *ent, gitem_t *item, float angle ) {
	vec3_t		velocity;
	vec3_t		angles;
	vec3_t		forward, right, up;
	int			speed;
	gentity_t	*te;

	speed = ( angle == 0.0f ) ? 100 : 150;
	VectorCopy( ent->s.apos.trBase, angles );
	angles[YAW] += angle;
	angles[PITCH] = 0;

	if ( angle == 0.0f ) {
		AngleVectors( ent->client->ps.viewangles, forward, right, up );
		VectorScale( forward, 512.0f, velocity );
		VectorAdd( velocity, ent->client->ps.velocity, velocity );
	} else {
		AngleVectors( angles, velocity, NULL, NULL );
		VectorScale( velocity, (float)speed, velocity );
		if ( angle != 0.0f ) {
			velocity[2] += 200.0f + crandom() * 50.0f;
		} else {
			velocity[0] *= 5.0f;
			velocity[1] *= 5.0f;
			velocity[2] *= 0.0f;
		}
	}

	te = G_TempEntity( ent->client->ps.origin, EV_GENERAL_SOUND );
	te->s.eventParm = G_SoundIndex( "sound/weapons/change.wav" );
	te->r.svFlags |= SVF_BROADCAST;

	return LaunchRune( ent, item, ent->client->ps.origin, velocity );
}

void FinishSpawningRune( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		dest;
	vec3_t		spawnOrigin, spawnAngles;
	vec3_t		velocity;
	int			rnd;
	int			team;
	int			state;
	gentity_t	*spot;
	int			i, dupCount;
	gentity_t	*clEnt;
	gentity_t	*other;

	rnd = rand() % 2;

	VectorSet( ent->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );
	VectorSet( ent->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );

	ent->s.eType = ET_ITEM;
	ent->s.modelindex = ent->item - bg_itemlist;
	ent->s.modelindex2 = 0;

	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = Touch_Item;
	ent->use = Use_Item;

	if ( !strcmp( ent->classname, "item_str_cctf" ) ||
		 !strcmp( ent->classname, "item_res_cctf" ) ||
		 !strcmp( ent->classname, "item_hst_cctf" ) ||
		 !strcmp( ent->classname, "item_reg_cctf" ) ||
		 !strcmp( ent->classname, "item_vmp_cctf" ) ||
		 !strcmp( ent->classname, "item_grp_cctf" ) ) {
		if ( rnd == 0 ) {
			team = TEAM_RED;
		} else {
			team = TEAM_BLUE;
		}
		state = TEAM_ACTIVE;
		spot = SelectCTFSpawnPoint( (team_t)team, (playerTeamStateState_t)state, spawnOrigin, spawnAngles, NULL );
		(void)spot;
		ent->s.origin[0] = spawnOrigin[0];
		ent->s.origin[1] = spawnOrigin[1];
		ent->s.origin[2] = spawnOrigin[2];
	}

	if ( ent->spawnflags & 1 ) {
		G_SetOrigin( ent, ent->s.origin );
	} else {
		VectorSet( dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096 );
		trap_Trace( &tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID );
		if ( tr.startsolid ) {
			G_Printf( "FinishSpawningItem: %s startsolid at %s\n", ent->classname, vtos( ent->s.origin ) );
			G_FreeEntity( ent );
			return;
		}
		ent->s.groundEntityNum = tr.entityNum;
		G_SetOrigin( ent, tr.endpos );
	}

	ent->nextthink = level.time + 60000;
	ent->think = FinishSpawningRune;

	G_SetOrigin( ent, spawnOrigin );
	ent->s.pos.trType = TR_GRAVITY;
	ent->s.pos.trTime = level.time;
	velocity[0] = (float)( ( rand() % 100 ) + 50 );
	velocity[1] = (float)( ( rand() % 100 ) + 50 );
	velocity[2] = (float)( ( rand() % 200 ) + 100 );
	VectorCopy( velocity, ent->s.pos.trDelta );
	ent->flags = FL_DROPPED_ITEM;

	for ( i = 0; i < level.maxclients; i++ ) {
		clEnt = &g_entities[i];
		if ( clEnt->client && ent->item ) {
			if ( clEnt->client->ps.powerups[ent->item->giTag] == -666 ) {
				clEnt->client->ps.powerups[ent->item->giTag] = 0;
			}
		}
	}

	dupCount = 0;
	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		other = &g_entities[i];
		if ( other->item ) {
			if ( !strcmp( other->classname, ent->classname ) && other->s.number != ent->s.number ) {
				dupCount++;
			}
		}
	}

	if ( dupCount <= 1 ) {
		trap_LinkEntity( ent );
	} else {
		G_Printf( "FinishSpawningItem: found duped rune %s %d times\n", ent->classname, dupCount );
		G_FreeEntity( ent );
	}
}

static qboolean FinishSpawningRuneInitial( gentity_t *ent, vec3_t spawnOrigin ) {
	vec3_t		angles, velocity;
	static int	runeSpawnDir = 0;

	if ( ent->item->giTag == PW_STRENGTH || ent->item->giTag == PW_HASTE_RUNE ||
		 ent->item->giTag == PW_RESISTANCE || ent->item->giTag == PW_REGEN_RUNE ||
		 ent->item->giTag == PW_VAMPIRE || ent->item->giTag == PW_GRAPPLE_RUNE ) {
		ent->nextthink = level.time + 60000;
		ent->think = FinishSpawningRune;

		G_SetOrigin( ent, spawnOrigin );
		ent->s.pos.trType = TR_GRAVITY;
		ent->s.pos.trTime = level.time;

		angles[0] = (float)( rand() + ( ( runeSpawnDir * 90 ) % 360 ) );
		angles[1] = (float)( rand() + ( ( runeSpawnDir * 90 ) % 360 ) );
		angles[2] = (float)( rand() + ( ( runeSpawnDir * 90 ) % 360 ) );
		AngleVectors( angles, velocity, NULL, NULL );

		velocity[0] = (float)( ( rand() % 100 ) + 25 );
		velocity[1] = (float)( ( rand() % 100 ) + 25 );
		velocity[2] = (float)( ( rand() % 100 ) + 100 );
		if ( runeSpawnDir > 1 ) {
			velocity[0] *= -1.0f;
			velocity[1] *= -1.0f;
		}
		runeSpawnDir++;

		VectorCopy( velocity, ent->s.pos.trDelta );
		ent->flags = FL_DROPPED_ITEM;
		trap_LinkEntity( ent );
		return qtrue;
	}
	return qfalse;
}

static qboolean FinishSpawningPowerupCCTF( gentity_t *ent ) {
	if ( ent->item->giType == IT_POWERUP && ent->s.generic1 == 666 ) {
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->nextthink = 0;
		ent->think = 0;
		return qtrue;
	}
	if ( ent->item->giType == IT_POWERUP ) {
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->nextthink = level.time + 90000;
		ent->think = RespawnItem;
		return qtrue;
	}
	return qfalse;
}

static qboolean FinishSpawningPowerupPortal( gentity_t *ent ) {
	if ( p_miniGame.integer == 0 && ent->item->giTag == PW_QUAD ) {
		ent->nextthink = level.time + 1;
		ent->think = RespawnItem;
		return qtrue;
	}
	if ( p_miniGame.integer == 1 && ent->item->giTag == PW_SILLYQUAD ) {
		ent->nextthink = level.time + 1;
		ent->think = RespawnItem;
		return qtrue;
	}
	return qfalse;
}

//======================================================================

/*
================
FinishSpawningItem

Traces down to find where an item should rest, instead of letting them
free fall from their spawn points
================
*/
void FinishSpawningItem( gentity_t *ent ) {
	trace_t		tr;
	vec3_t		dest;
	vec3_t		spawnOrigin, spawnAngles;
	team_t		runeTeam;
	int			rndTeam;
	gentity_t	*spot;
	const char	*flagClass;
	gentity_t	*ent2;
	gentity_t	*flagEnt;
	int			state;

	rndTeam = rand() % 2;
	runeTeam = TEAM_RED;

	VectorSet( ent->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );
	VectorSet( ent->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );

	ent->s.eType = ET_ITEM;
	ent->s.modelindex = ent->item - bg_itemlist;		// store item number in modelindex
	ent->s.modelindex2 = 0; // zero indicates this isn't a dropped item

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		ent->s.otherEntityNum2 = g_weaponRespawnCCTF.integer;
	}

	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = Touch_Item;
	ent->use = Use_Item;

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		ent->s.clientNum = -1;
	}

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		if ( !strcmp( ent->classname, "item_hst_cctf" ) ||
			 !strcmp( ent->classname, "item_str_cctf" ) ||
			 !strcmp( ent->classname, "item_reg_cctf" ) ||
			 !strcmp( ent->classname, "item_res_cctf" ) ||
			 !strcmp( ent->classname, "item_grp_cctf" ) ||
			 !strcmp( ent->classname, "item_vmp_cctf" ) ) {
			if ( g_fixedRunes.integer && ( !g_runes.integer ) == 2 ) {
				if ( !strcmp( ent->classname, "item_hst_cctf" ) ) {
					runeTeam = TEAM_RED;
				}
				if ( !strcmp( ent->classname, "item_reg_cctf" ) ) {
					runeTeam = TEAM_RED;
				}
				if ( !strcmp( ent->classname, "item_grp_cctf" ) ) {
					runeTeam = TEAM_RED;
				}
				if ( !strcmp( ent->classname, "item_str_cctf" ) ) {
					runeTeam = TEAM_BLUE;
				}
				if ( !strcmp( ent->classname, "item_res_cctf" ) ) {
					runeTeam = TEAM_BLUE;
				}
				if ( !strcmp( ent->classname, "item_vmp_cctf" ) ) {
					runeTeam = TEAM_RED;
				}
			} else {
				if ( level.lastRuneTeam == -1 ) {
					if ( rndTeam == 0 ) {
						level.lastRuneTeam = TEAM_BLUE;
					} else {
						level.lastRuneTeam = TEAM_RED;
					}
				}
				if ( level.lastRuneTeam == TEAM_RED ) {
					runeTeam = TEAM_BLUE;
					level.lastRuneTeam = TEAM_BLUE;
				} else {
					runeTeam = TEAM_RED;
					level.lastRuneTeam = TEAM_RED;
				}
			}

			state = TEAM_BEGIN;
			spot = SelectCTFSpawnPoint( runeTeam, (playerTeamStateState_t)state, spawnOrigin, spawnAngles, NULL );
			switch ( runeTeam ) {
			case TEAM_RED:
				flagClass = "team_CTF_redflag";
				break;
			case TEAM_BLUE:
				flagClass = "team_CTF_blueflag";
				break;
			default:
				G_Printf( "runeteam defaulted!\n" );
				flagClass = "team_CTF_redflag";
				break;
			}

			ent2 = NULL;
			flagEnt = NULL;
			if ( ( ent2 = G_Find( ent2, FOFS(classname), flagClass ) ) != NULL ) {
				flagEnt = ent2;
				VectorCopy( flagEnt->s.origin, spawnOrigin );
			} else {
				VectorCopy( spot->s.origin, spawnOrigin );
			}
			VectorCopy( spawnOrigin, ent->s.origin );
		}
	}

	if ( ent->spawnflags & 1 ) {
		// suspended
		G_SetOrigin( ent, ent->s.origin );
	} else {
		// drop to floor
		VectorSet( dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096 );
		trap_Trace( &tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID );
		if ( tr.startsolid ) {
			G_Printf ("FinishSpawningItem: %s startsolid at %s\n", ent->classname, vtos(ent->s.origin));
			G_FreeEntity( ent );
			return;
		}

		// allow to ride movers
		ent->s.groundEntityNum = tr.entityNum;

		G_SetOrigin( ent, tr.endpos );
	}

	// team slaves and targeted items aren't present at start
	if ( ( ent->flags & FL_TEAMSLAVE ) || ent->targetname ) {
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		return;
	}

	// powerups don't spawn in for a while
	if ( ent->item->giType == IT_POWERUP ) {
		float	respawn;

		if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) &&
			 FinishSpawningRuneInitial( ent, spawnOrigin ) ) {
			return;
		}
		if ( ( g_gametype.integer == GT_CCTF || level.isLithium ) &&
			 FinishSpawningPowerupCCTF( ent ) ) {
			return;
		}

		if ( g_gametype.integer == GT_PORTAL &&
			 FinishSpawningPowerupPortal( ent ) ) {
			return;
		}

		respawn = 45 + crandom() * 15;
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->nextthink = level.time + respawn * 1000;
		ent->think = RespawnItem;
		return;
	}

	if ( g_gametype.integer == GT_PORTAL && ent->item->giTag == PW_SILLYQUAD ) {
		if ( numSillyQuads > 1 ) {
			numSillyQuads--;
			ent->r.svFlags |= SVF_NOCLIENT;
			ent->s.eFlags |= EF_NODRAW;
			ent->r.contents = 0;
		}
		ent->nextthink = level.time + 3000;
		ent->think = RespawnItem;
	}

	trap_LinkEntity (ent);
}


qboolean	itemRegistered[MAX_ITEMS];

/*
==================
G_CheckTeamItems
==================
*/
void G_CheckTeamItems( void ) {
	if ( g_gametype.integer == GT_PORTAL ) {
		return;
	}

	// Set up team stuff
	Team_InitGame();

	if ( g_gametype.integer == GT_CTF || g_gametype.integer == GT_CTFS || g_gametype.integer == GT_CCTF ) {
		gitem_t	*item;

		// check for the two flags
		item = BG_FindItem( "Red Flag" );
		if ( !item || !itemRegistered[ item - bg_itemlist ] ) {
			G_Printf( S_COLOR_YELLOW "WARNING: No team_CTF_redflag in map" );
		}
		item = BG_FindItem( "Blue Flag" );
		if ( !item || !itemRegistered[ item - bg_itemlist ] ) {
			G_Printf( S_COLOR_YELLOW "WARNING: No team_CTF_blueflag in map" );
		}
	}

	if ( g_gametype.integer == GT_1FCTF ) {
		gitem_t	*item;

		// check for all three flags
		item = BG_FindItem( "Red Flag" );
		if ( !item || !itemRegistered[ item - bg_itemlist ] ) {
			G_Printf( S_COLOR_YELLOW "WARNING: No team_CTF_redflag in map" );
		}
		item = BG_FindItem( "Blue Flag" );
		if ( !item || !itemRegistered[ item - bg_itemlist ] ) {
			G_Printf( S_COLOR_YELLOW "WARNING: No team_CTF_blueflag in map" );
		}
		item = BG_FindItem( "Neutral Flag" );
		if ( !item || !itemRegistered[ item - bg_itemlist ] ) {
			G_Printf( S_COLOR_YELLOW "WARNING: No team_CTF_neutralflag in map" );
		}
	}
}

/*
==============
ClearRegisteredItems
==============
*/
void ClearRegisteredItems( void ) {
	memset( itemRegistered, 0, sizeof( itemRegistered ) );

	// players always start with the base weapon
	RegisterItem( BG_FindItemForWeapon( WP_MACHINEGUN ) );
	RegisterItem( BG_FindItemForWeapon( WP_GAUNTLET ) );

	if ( g_gametype.integer == GT_PORTAL && p_enablePortal.integer == 2 ) {
		RegisterItem( BG_FindItemForWeapon( WP_SHOTGUN ) );
		RegisterItem( BG_FindItemForWeapon( WP_ROCKET_LAUNCHER ) );
		RegisterItem( BG_FindItemForWeapon( WP_RAILGUN ) );
		RegisterItem( BG_FindItemForPowerup( PW_REGEN ) );
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		RegisterItem( BG_FindItemForWeapon( WP_SHOTGUN ) );
		RegisterItem( BG_FindItemForWeapon( WP_GRENADE_LAUNCHER ) );
		RegisterItem( BG_FindItemForWeapon( WP_LIGHTNING ) );
		RegisterItem( BG_FindItemForWeapon( WP_ROCKET_LAUNCHER ) );
		RegisterItem( BG_FindItemForWeapon( WP_PLASMAGUN ) );
		RegisterItem( BG_FindItemForWeapon( WP_RAILGUN ) );

		if ( g_gametype.integer != GT_ARENA ) {
			RegisterItem( BG_FindItemForWeapon( WP_GRAPPLING_HOOK ) );
			RegisterItem( BG_FindItem( "Red Flag" ) );
			RegisterItem( BG_FindItem( "Blue Flag" ) );
			RegisterItem( BG_FindItem( "White Flag" ) );
		}
	}

	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		RegisterItem( BG_FindItemForPowerup( PW_QUAD ) );
		RegisterItem( BG_FindItemForWeapon( WP_GRAPPLING_HOOK ) );
		if ( g_instagib.integer )
			RegisterItem( BG_FindItemForWeapon( WP_RAILGUN ) );
		RegisterItem( BG_FindItem( "Light Armor" ) );
		RegisterItem( BG_FindItemForAmmo( WP_MACHINEGUN ) );
		RegisterItem( BG_FindItemForAmmo( WP_SHOTGUN ) );
		RegisterItem( BG_FindItemForAmmo( WP_GRENADE_LAUNCHER ) );
		RegisterItem( BG_FindItemForAmmo( WP_LIGHTNING ) );
		RegisterItem( BG_FindItemForAmmo( WP_ROCKET_LAUNCHER ) );
		RegisterItem( BG_FindItemForAmmo( WP_PLASMAGUN ) );
		RegisterItem( BG_FindItemForAmmo( WP_RAILGUN ) );
		RegisterItem( BG_FindItemForAmmo( WP_NAILGUN ) );
		RegisterItem( BG_FindItemForAmmo( WP_BFG ) );
	}
}

/*
===============
RegisterItem

The item will be added to the precache list
===============
*/
void RegisterItem( gitem_t *item ) {
	if ( !item ) {
		G_Error( "RegisterItem: NULL" );
	}
	itemRegistered[ item - bg_itemlist ] = qtrue;
}


/*
===============
SaveRegisteredItems

Write the needed items to a config string
so the client will know which ones to precache
===============
*/
void SaveRegisteredItems( void ) {
	char	string[MAX_ITEMS+1];
	int		i;
	int		count;

	count = 0;
	for ( i = 0 ; i < bg_numItems ; i++ ) {
		if ( itemRegistered[i] ) {
			count++;
			string[i] = '1';
		} else {
			string[i] = '0';
		}
	}
	string[ bg_numItems ] = 0;

	G_Printf( "%i items registered\n", count );
	trap_SetConfigstring(CS_ITEMS, string);
}

/*
============
G_ItemDisabled
============
*/
int G_ItemDisabled( gitem_t *item ) {
	char name[128];

	if ( g_gametype.integer == GT_PORTAL || g_gametype.integer == GT_CCTF ) {
		return 0;
	}

	Com_sprintf(name, sizeof(name), "disable_%s", item->classname);
	return trap_Cvar_VariableIntegerValue( name );
}

/*
============
G_SpawnItem

Sets the clipping size and plants the object on the floor.

Items can't be immediately dropped to floor, because they might
be on an entity that hasn't spawned yet.
============
*/
void G_SpawnItem (gentity_t *ent, gitem_t *item) {
	G_SpawnFloat( "random", "0", &ent->random );
	G_SpawnFloat( "wait", "0", &ent->wait );

	RegisterItem( item );
	if ( G_ItemDisabled(item) )
		return;

	if ( g_gametype.integer == GT_PORTAL && item->giTag == PW_SILLYQUAD ) {
		totalSillyQuads++;
	}

	if ( g_gametype.integer == GT_CTFS ) {
		if ( ( level.roundNumber % 2 ) == 0 && item->giTag == PW_BLUEFLAG ) {
		}
		if ( ( level.roundNumber % 2 ) == 1 && item->giTag == PW_REDFLAG ) {
		}
	}

	ent->item = item;
	// some movers spawn on the second frame, so delay item
	// spawns until the third frame so they can ride trains
	ent->nextthink = level.time + FRAMETIME * 2;
	ent->think = FinishSpawningItem;

	ent->physicsBounce = 0.50;		// items are bouncy

	if ( item->giType == IT_POWERUP && item->giType != IT_TEAM && g_gametype.integer != GT_PORTAL ) {
		G_SoundIndex( "sound/items/poweruprespawn.wav" );
		G_SpawnFloat( "noglobalsound", "0", &ent->speed);
	}

#ifdef MISSIONPACK
	if ( item->giType == IT_PERSISTANT_POWERUP ) {
		ent->s.generic1 = ent->spawnflags;
	}
#endif
}


/*
================
G_BounceItem

================
*/
void G_BounceItem( gentity_t *ent, trace_t *trace ) {
	vec3_t	velocity;
	float	dot;
	int		hitTime;

	// reflect the velocity on the trace plane
	hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction;
	BG_EvaluateTrajectoryDelta( &ent->s.pos, hitTime, velocity );
	dot = DotProduct( velocity, trace->plane.normal );
	VectorMA( velocity, -2*dot, trace->plane.normal, ent->s.pos.trDelta );

	// cut the velocity to keep from bouncing forever
	if ( ent->s.eFlags & EF_BOUNCE ) {
		// no damping
	} else if ( ent->s.eFlags & EF_BOUNCE_HALF ) {
		VectorScale( ent->s.pos.trDelta, 0.65f, ent->s.pos.trDelta );
		if ( trace->plane.normal[2] > 0.2f && VectorLength( ent->s.pos.trDelta ) < 40.0f ) {
			G_SetOrigin( ent, trace->endpos );
			return;
		}
	} else {
		VectorScale( ent->s.pos.trDelta, ent->physicsBounce, ent->s.pos.trDelta );
		// check for stop
		if ( trace->plane.normal[2] > 0 && ent->s.pos.trDelta[2] < 40 ) {
			trace->endpos[2] += 1.0;	// make sure it is off ground
			SnapVector( trace->endpos );
			G_SetOrigin( ent, trace->endpos );
			ent->s.groundEntityNum = trace->entityNum;
			return;
		}
	}

	if ( !Q_strncmp( ent->classname, "item_coin", 9 ) ) {
		G_AddEvent( ent, EV_COIN_BOUNCE, 0 );
	}

	VectorAdd( ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin );
	VectorCopy( ent->r.currentOrigin, ent->s.pos.trBase );
	ent->s.pos.trTime = level.time;
}


/*
================
G_RunItem

================
*/
void G_RunItem( gentity_t *ent ) {
	vec3_t		origin;
	trace_t		tr;
	int			contents;
	int			mask;

	// if groundentity has been set to -1, it may have been pushed off an edge
	if ( ent->s.groundEntityNum == -1 ) {
		if ( ent->s.pos.trType != TR_GRAVITY ) {
			ent->s.pos.trType = TR_GRAVITY;
			ent->s.pos.trTime = level.time;
		}
	}

	if ( ent->s.pos.trType == TR_STATIONARY ) {
		// check think function
		G_RunThink( ent );
		return;
	}

	// get current position
	BG_EvaluateTrajectory( &ent->s.pos, level.time, origin );

	// trace a line from the previous position to the current position
	if ( ent->clipmask ) {
		mask = ent->clipmask;
	} else {
		mask = MASK_PLAYERSOLID & ~CONTENTS_BODY;
	}
	trap_Trace( &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin,
		ent->r.ownerNum, mask );

	VectorCopy( tr.endpos, ent->r.currentOrigin );

	if ( tr.startsolid ) {
		tr.fraction = 0;
	}

	trap_LinkEntity( ent );

	// check think function
	G_RunThink( ent );

	if ( tr.fraction == 1 ) {
		return;
	}

	// if it is in a nodrop volume, remove it
	contents = trap_PointContents( ent->r.currentOrigin, -1 );
	if ( contents & CONTENTS_NODROP ) {
		if ( !strcmp( ent->classname, "item_str_cctf" ) ||
			 !strcmp( ent->classname, "item_res_cctf" ) ||
			 !strcmp( ent->classname, "item_hst_cctf" ) ||
			 !strcmp( ent->classname, "item_reg_cctf" ) ||
			 !strcmp( ent->classname, "item_vmp_cctf" ) ||
			 !strcmp( ent->classname, "item_grp_cctf" ) ) {
			FinishSpawningRune( ent );
			return;
		}
		if ( ent->item && ent->item->giType == IT_TEAM ) {
			Team_FreeEntity( ent );
		} else {
			G_FreeEntity( ent );
		}
		return;
	}

	G_BounceItem( ent, &tr );
}
