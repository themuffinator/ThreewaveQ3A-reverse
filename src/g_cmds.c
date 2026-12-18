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

#include "menudef.h"			// for the voice chats

/*
===========================================================================
Threewave Chat Macros (fn#653..fn#673)
===========================================================================
*/

typedef struct {
	char	key;
	int		teamOnly;
	char	desc[1024];
} macroEntry_t;

static char *macroBufEnd;
static macroEntry_t macroTable[24];

static void G_InitMacroTable( void ) {
	macroTable[0].key = 'H'; macroTable[0].teamOnly = 0; strcpy( macroTable[0].desc, "Current Health" );
	macroTable[1].key = 'A'; macroTable[1].teamOnly = 0; strcpy( macroTable[1].desc, "Current armor and class (in Classic CTF)" );
	macroTable[2].key = 'W'; macroTable[2].teamOnly = 0; strcpy( macroTable[2].desc, "Current weapon" );
	macroTable[3].key = 'N'; macroTable[3].teamOnly = 0; strcpy( macroTable[3].desc, "All the weapons you have" );
	macroTable[4].key = 'M'; macroTable[4].teamOnly = 0; strcpy( macroTable[4].desc, "List of ammo for the selected weapon" );
	macroTable[5].key = 'U'; macroTable[5].teamOnly = 0; strcpy( macroTable[5].desc, "Amount of ammo for all the weapons" );
	macroTable[6].key = 'B'; macroTable[6].teamOnly = 0; strcpy( macroTable[6].desc, "Current holdable (medkit/telporter)" );
	macroTable[7].key = 'L'; macroTable[7].teamOnly = 1; strcpy( macroTable[7].desc, "Current location as per team overlay" );
	macroTable[8].key = 'O'; macroTable[8].teamOnly = 1; strcpy( macroTable[8].desc, "Current location Quake 2 style" );
	macroTable[9].key = 'P'; macroTable[9].teamOnly = 0; strcpy( macroTable[9].desc, "Closest player that can be seen" );
	macroTable[10].key = 'F'; macroTable[10].teamOnly = 1; strcpy( macroTable[10].desc, "Closest friendly player that can be seen" );
	macroTable[11].key = 'Y'; macroTable[11].teamOnly = 1; strcpy( macroTable[11].desc, "Closest enemy player that can be seen" );
	macroTable[12].key = 'C'; macroTable[12].teamOnly = 0; strcpy( macroTable[12].desc, "Last enemy to attack you" );
	macroTable[13].key = 'K'; macroTable[13].teamOnly = 0; strcpy( macroTable[13].desc, "Last enemy to kill you" );
	macroTable[14].key = 'S'; macroTable[14].teamOnly = 1; strcpy( macroTable[14].desc, "Colour of your team" );
	macroTable[15].key = 'Q'; macroTable[15].teamOnly = 1; strcpy( macroTable[15].desc, "Colour of the enemy team" );
	macroTable[16].key = 'T'; macroTable[16].teamOnly = 1; strcpy( macroTable[16].desc, "Current tech (Classic CTF only) - same as below" );
	macroTable[17].key = 'R'; macroTable[17].teamOnly = 1; strcpy( macroTable[17].desc, "Current rune (Classic CTF only) - same as above" );
	macroTable[18].key = 'E'; macroTable[18].teamOnly = 1; strcpy( macroTable[18].desc, "Closest rune (Classic CTF only)" );
	macroTable[19].key = 'D'; macroTable[19].teamOnly = 0; strcpy( macroTable[19].desc, "Last enemy you damaged" );
	macroTable[20].key = 'G'; macroTable[20].teamOnly = 0; strcpy( macroTable[20].desc, "Last enemy you killed" );
	macroTable[21].key = 'I'; macroTable[21].teamOnly = 1; strcpy( macroTable[21].desc, "Closest item" );
	macroTable[22].key = '$'; macroTable[22].teamOnly = 0; strcpy( macroTable[22].desc, "Print a simple dollarsign" );
	macroTable[23].key = '\0'; macroTable[23].teamOnly = 0; strcpy( macroTable[23].desc, "This should never be printed" );
}

static void Cmd_ListMacros_f( gentity_t *ent ) {
	int		i;
	char	teamTag[1024];
	char	allTag[1024];
	char	*tag;

	strcpy( teamTag, va( "%s[team only]%s", "^3", "^7" ) );
	strcpy( allTag, va( "%s[all games]%s", "^3", "^7" ) );
	trap_SendServerCommand( ent - g_entities, va( "print \"Macro Gametype       Description\n\"" ) );

	for ( i = 0; macroTable[i].key != '\0'; i++ ) {
		G_Printf( "loop: %i\n", i );
		tag = macroTable[i].teamOnly ? teamTag : allTag;
		trap_SendServerCommand( ent - g_entities, va( "print \"$%c    %s    %s%s%s\n\"",
			tolower( macroTable[i].key ), tag, "^2", macroTable[i].desc, "^7" ) );
	}
}

static char *G_MacroAppend( const char *src, char *dst ) {
	while ( *src ) {
		if ( dst == macroBufEnd ) {
			return dst;
		}
		*dst = *src;
		src++;
		dst++;
	}
	return dst;
}

static char *G_MacroPrefixTeamColor( char *dst, gentity_t *itemEnt ) {
	char loc[64];

	if ( !strstr( itemEnt->item->pickup_name, "Red" ) && !strstr( itemEnt->item->pickup_name, "Blue" ) ) {
		Team_GetLocationMsg( itemEnt, loc, 62 );
		Q_strupr( loc );
		if ( strstr( loc, "BLUE" ) ) {
			dst = G_MacroAppend( va( "%sBlue%s ", "^4", "^5" ), dst );
		} else if ( strstr( loc, "RED" ) ) {
			dst = G_MacroAppend( va( "%sRed%s ", "^1", "^5" ), dst );
		}
	}
	return dst;
}

static char *G_MacroArmor( char *dst, gentity_t *ent ) {
	char armorType[128];

	if ( !ent->client->ps.stats[STAT_ARMOR] ) {
		return G_MacroAppend( "no armor", dst );
	}
	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		switch ( ent->client->ps.stats[STAT_ARMOR_TYPE] ) {
		case 2:
			strcpy( armorType, "red" );
			break;
		case 0:
			strcpy( armorType, "green" );
			break;
		case 1:
		default:
			strcpy( armorType, "yellow" );
			break;
		}
		return G_MacroAppend( va( "%d %s armor", ent->client->ps.stats[STAT_ARMOR], armorType ), dst );
	}
	return G_MacroAppend( va( "%d armor", ent->client->ps.stats[STAT_ARMOR] ), dst );
}

static char *G_MacroAllWeapons( char *dst, gentity_t *ent ) {
	int		i;
	int		count = 0;
	int		printed = 0;
	int		first = 1;
	gitem_t	*it;

	for ( i = 1; i < WP_NUM_WEAPONS; i++ ) {
		if ( ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) && i != WP_GAUNTLET && i != WP_GRAPPLING_HOOK ) {
			count++;
		}
	}

	for ( i = 1; i < WP_NUM_WEAPONS; i++ ) {
		if ( !( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) ) {
			continue;
		}
		if ( count == printed && count > 0 ) {
			dst = G_MacroAppend( " and ", dst );
		} else if ( !first ) {
			dst = G_MacroAppend( ", ", dst );
		}
		it = BG_FindItemForWeapon( (weapon_t)i );
		dst = G_MacroAppend( va( it->pickup_name ), dst );
		first = 0;
		printed++;
	}
	return dst;
}

static char *G_MacroWeaponAmmo( char *dst, gentity_t *ent, int weapon ) {
	gitem_t *it;

	if ( !weapon ) {
		return dst;
	}
	if ( weapon == WP_GAUNTLET || weapon == WP_GRAPPLING_HOOK ) {
		it = BG_FindItemForWeapon( (weapon_t)weapon );
	} else {
		it = BG_FindItemForAmmo( (weapon_t)weapon );
	}
	if ( !it ) {
		return dst;
	}
	if ( ent->client->ps.ammo[weapon] < 0 ) {
		return G_MacroAppend( va( "Endless %s", it->pickup_name ), dst );
	}
	return G_MacroAppend( va( "%d %s", ent->client->ps.ammo[weapon], it->pickup_name ), dst );
}

static char *G_MacroAllAmmo( char *dst, gentity_t *ent ) {
	int i;
	int count = 0;
	int printed = 0;
	int first = 1;

	for ( i = 1; i < WP_NUM_WEAPONS; i++ ) {
		if ( ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) && i != WP_GAUNTLET && i != WP_GRAPPLING_HOOK ) {
			count++;
		}
	}

	for ( i = 1; i < WP_NUM_WEAPONS; i++ ) {
		if ( i == WP_GAUNTLET || i == WP_GRAPPLING_HOOK ) {
			continue;
		}
		if ( !( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) ) {
			continue;
		}
		if ( count - 1 == printed && count > 1 ) {
			dst = G_MacroAppend( " and ", dst );
		} else if ( !first ) {
			dst = G_MacroAppend( ", ", dst );
		}
		dst = G_MacroWeaponAmmo( dst, ent, i );
		first = 0;
		printed++;
	}
	return dst;
}

static char *G_MacroCurrentRune( char *dst, gentity_t *ent, const char *noun ) {
	if ( g_gametype.integer != GT_CCTF && !level.isLithium ) {
		return dst;
	}
	if ( ent->client->ps.powerups[PW_STRENGTH] > 0 ) {
		return G_MacroAppend( va( "the Strength %s", noun ), dst );
	}
	if ( ent->client->ps.powerups[PW_HASTE_RUNE] > 0 ) {
		return G_MacroAppend( va( "the Haste %s", noun ), dst );
	}
	if ( ent->client->ps.powerups[PW_REGEN_RUNE] > 0 ) {
		return G_MacroAppend( va( "the Regeneration %s", noun ), dst );
	}
	if ( ent->client->ps.powerups[PW_RESISTANCE] > 0 ) {
		return G_MacroAppend( va( "the Resistance %s", noun ), dst );
	}
	if ( ent->client->ps.powerups[PW_VAMPIRE] > 0 ) {
		return G_MacroAppend( va( "the Vampire %s", noun ), dst );
	}
	if ( ent->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 ) {
		return G_MacroAppend( va( "the Grapple %s", noun ), dst );
	}
	return G_MacroAppend( va( "no %s", noun ), dst );
}

static char *G_MacroLocation( char *dst, gentity_t *ent ) {
	char loc[128];

	memset( loc, 0, sizeof( loc ) );
	if ( Team_GetLocationMsg( ent, loc, sizeof( loc ) ) ) {
		return G_MacroAppend( loc, dst );
	}
	return G_MacroAppend( "unknown", dst );
}

static char *G_MacroQ2Location( char *dst, gentity_t *ent ) {
	int			i;
	struct {
		float		dist;
		gentity_t	*ent;
	} best = { 1000000.0f, NULL };
	int			foundVis = 0;
	trace_t		tr;
	float		dist;

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->item || !e->inuse || ( e->flags & FL_DROPPED_ITEM ) ) {
			continue;
		}
		if ( Q_strncmp( e->classname, "weapon_", 7 ) != 0 &&
			 Q_strncmp( e->classname, "holdable_", 9 ) != 0 &&
			 strcmp( e->classname, "item_health_mega" ) != 0 &&
			 strcmp( e->classname, "item_armor_body" ) != 0 &&
			 strcmp( e->classname, "item_quad" ) != 0 &&
			 strcmp( e->classname, "item_invis" ) != 0 &&
			 strcmp( e->classname, "item_flight" ) != 0 &&
			 strcmp( e->classname, "item_rebreather" ) != 0 &&
			 strcmp( e->classname, "team_CTF_redflag" ) != 0 &&
			 strcmp( e->classname, "team_CTF_blueflag" ) != 0 ) {
			continue;
		}

		trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, e->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
		if ( tr.fraction != 1.0f && !foundVis ) {
			dist = Distance( ent->r.currentOrigin, e->r.currentOrigin );
			if ( dist < best.dist ) {
				best.dist = dist;
				best.ent = e;
			}
		} else if ( tr.fraction == 1.0f ) {
			if ( !foundVis ) {
				foundVis = 1;
				best.dist = 1000000.0f;
			}
			dist = Distance( ent->r.currentOrigin, e->r.currentOrigin );
			if ( dist < best.dist ) {
				best.dist = dist;
				best.ent = e;
			}
		}
	}

	if ( g_gametype.integer == GT_CTF || g_gametype.integer == GT_CTFS || g_gametype.integer == GT_CCTF ) {
		dst = G_MacroPrefixTeamColor( dst, best.ent );
	}
	return G_MacroAppend( best.ent->item->pickup_name, dst );
}

static char *G_MacroNearestRune( char *dst, gentity_t *ent ) {
	int			i;
	float		bestDist = 1000000.0f;
	gentity_t	*best = NULL;
	trace_t		tr;
	float		dist;

	if ( g_gametype.integer != GT_CCTF && !level.isLithium ) {
		return G_MacroAppend( "No rune", dst );
	}

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->item ) {
			continue;
		}
		if ( e->item->giTag != PW_STRENGTH &&
			 e->item->giTag != PW_HASTE_RUNE &&
			 e->item->giTag != PW_REGEN_RUNE &&
			 e->item->giTag != PW_RESISTANCE &&
			 e->item->giTag != PW_VAMPIRE &&
			 e->item->giTag != PW_GRAPPLE_RUNE ) {
			continue;
		}
		trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, e->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
		if ( tr.fraction != 1.0f ) {
			continue;
		}
		dist = Distance( ent->r.currentOrigin, e->r.currentOrigin );
		if ( dist < bestDist ) {
			bestDist = dist;
			best = e;
		}
	}

	if ( !best ) {
		return G_MacroAppend( "No rune", dst );
	}
	return G_MacroAppend( best->item->pickup_name, dst );
}

static char *G_MacroNearestItem( char *dst, gentity_t *ent ) {
	int			i;
	float		bestDist = 1000000.0f;
	gentity_t	*best = NULL;
	trace_t		tr;
	float		dist;

	if ( g_gametype.integer == GT_CTFS ) {
		return G_MacroAppend( "No item", dst );
	}

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->item ) {
			continue;
		}
		if ( !( ( e->item->giType == IT_ARMOR && e->item->quantity > 5 ) ||
				( e->item->giType == IT_HEALTH && e->item->quantity > 25 ) ||
				e->item->giType == IT_AMMO ||
				e->item->giType == IT_WEAPON ||
				e->item->giType == IT_HOLDABLE ||
				e->item->giType == IT_POWERUP ) ) {
			continue;
		}
		if ( e->s.eFlags & EF_NODRAW ) {
			continue;
		}
		trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, e->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
		if ( tr.fraction != 1.0f ) {
			continue;
		}
		dist = Distance( ent->r.currentOrigin, e->r.currentOrigin );
		if ( dist < bestDist ) {
			bestDist = dist;
			best = e;
		}
	}

	if ( !best ) {
		return G_MacroAppend( "No item", dst );
	}
	return G_MacroAppend( best->item->pickup_name, dst );
}

static char *G_MacroNearestPlayer( char *dst, gentity_t *ent, int filterTeam ) {
	int			i;
	float		bestDist = 1000000.0f;
	gentity_t	*best = NULL;
	trace_t		tr;
	float		dist;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->client ) {
			continue;
		}
		if ( e->client->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( e->client->ps.pm_type != PM_NORMAL ) {
			continue;
		}
		if ( e->client == ent->client ) {
			continue;
		}
		if ( filterTeam != 0 && e->client->sess.sessionTeam != filterTeam ) {
			continue;
		}
		trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, e->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
		if ( tr.fraction != 1.0f ) {
			continue;
		}
		dist = Distance( ent->r.currentOrigin, e->r.currentOrigin );
		if ( dist < bestDist ) {
			bestDist = dist;
			best = e;
		}
	}

	if ( !best ) {
		return G_MacroAppend( "nobody", dst );
	}
	return G_MacroAppend( best->client->pers.netname, dst );
}

static char *G_MacroLastAttacker( char *dst, gentity_t *ent ) {
	int num = ent->client->lasthurt_client;

	if ( num > MAX_CLIENTS ) {
		return G_MacroAppend( "nobody", dst );
	}
	if ( g_entities[num].client == ent->client ) {
		return G_MacroAppend( "nobody", dst );
	}
	dst = G_MacroAppend( g_entities[num].client->pers.netname, dst );
	return dst;
}

static char *G_MacroLastKiller( char *dst, gentity_t *ent ) {
	if ( !ent->enemy || !ent->enemy->client ) {
		return G_MacroAppend( "nobody", dst );
	}
	return G_MacroAppend( ent->enemy->client->pers.netname, dst );
}

static char *G_MacroLastDamaged( char *dst, gentity_t *ent ) {
	int num = ent->lastHurtTime;

	if ( num > MAX_CLIENTS || num < 0 ) {
		return G_MacroAppend( "nobody", dst );
	}
	if ( g_entities[num].client == ent->client ) {
		return G_MacroAppend( "nobody", dst );
	}
	dst = G_MacroAppend( g_entities[num].client->pers.netname, dst );
	return dst;
}

static char *G_MacroLastKilled( char *dst, gentity_t *ent ) {
	int num = ent->client->lastkilled_client;

	if ( num > MAX_CLIENTS || num < 0 ) {
		return G_MacroAppend( "nobody", dst );
	}
	if ( g_entities[num].client == ent->client ) {
		return G_MacroAppend( "nobody", dst );
	}
	dst = G_MacroAppend( g_entities[num].client->pers.netname, dst );
	return dst;
}

static char *G_MacroTeamColor( char *dst, gentity_t *ent, qboolean ownTeam ) {
	int team;

	if ( g_gametype.integer == GT_CTFS ) {
		team = ent->client->sess.realTeam;
	} else {
		team = ent->client->sess.sessionTeam;
	}

	if ( ownTeam ) {
		if ( team == TEAM_RED ) return G_MacroAppend( "red", dst );
		if ( team == TEAM_BLUE ) return G_MacroAppend( "blue", dst );
	} else {
		if ( team == TEAM_RED ) return G_MacroAppend( "blue", dst );
		if ( team == TEAM_BLUE ) return G_MacroAppend( "red", dst );
	}
	return G_MacroAppend( "none", dst );
}

static qboolean G_MacroIsValid( char key ) {
	int i;
	int gt = g_gametype.integer;

	if ( gt == GT_PORTAL ) {
		gt = GT_FFA;
	}

	for ( i = 0; macroTable[i].key != '\0'; i++ ) {
		if ( macroTable[i].key == key ) {
			if ( macroTable[i].teamOnly ) {
				if ( gt >= GT_TEAM ) {
					return qtrue;
				}
			} else {
				return qtrue;
			}
		}
	}
	return qfalse;
}

static void G_ExpandMacros( char *dst, int maxLen, const char *src, gentity_t *ent ) {
	char		*out = dst;
	const char	*in = src;

	if ( !strstr( src, "$" ) || ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		strcpy( dst, src );
		return;
	}

	G_InitMacroTable();
	macroBufEnd = dst + maxLen - 1;

	while ( *in ) {
		int advance = 1;
		char key;
		gitem_t *it;

		if ( *in != '$' ) {
			*out = *in;
			if ( out == macroBufEnd ) {
				break;
			}
			out++;
			in++;
			continue;
		}

		in++;
		key = toupper( *in );

		if ( G_MacroIsValid( key ) ) {
			switch ( key ) {
			case 'H':
				out = G_MacroAppend( va( "%d health", ent->client->ps.stats[STAT_HEALTH] ), out );
				break;
			case 'A':
				out = G_MacroArmor( out, ent );
				break;
			case 'W':
				if ( !ent->client->ps.weapon ) {
					out = G_MacroAppend( "No weapon", out );
				} else {
					it = BG_FindItemForWeapon( (weapon_t)ent->client->ps.weapon );
					if ( !it ) {
						advance = 0;
					} else {
						out = G_MacroAppend( it->pickup_name, out );
					}
				}
				break;
			case 'N':
				out = G_MacroAllWeapons( out, ent );
				break;
			case 'M':
				out = G_MacroWeaponAmmo( out, ent, ent->client->ps.weapon );
				break;
			case 'U':
				out = G_MacroAllAmmo( out, ent );
				break;
			case 'T':
				out = G_MacroCurrentRune( out, ent, "tech" );
				break;
			case 'R':
				out = G_MacroCurrentRune( out, ent, "rune" );
				break;
			case 'B':
				if ( !ent->client->ps.stats[STAT_HOLDABLE_ITEM] ) {
					out = G_MacroAppend( "No Holdable", out );
				} else {
					it = &bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]];
					out = G_MacroAppend( va( "%s", it->pickup_name ), out );
				}
				break;
			case 'L':
				out = G_MacroLocation( out, ent );
				break;
			case 'O':
				if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
					out = G_MacroAppend( "nothing", out );
				} else {
					out = G_MacroQ2Location( out, ent );
				}
				break;
			case 'E':
				out = G_MacroNearestRune( out, ent );
				break;
			case 'P':
				out = G_MacroNearestPlayer( out, ent, 0 );
				break;
			case 'F':
				out = G_MacroNearestPlayer( out, ent, ent->client->sess.sessionTeam );
				break;
			case 'Y':
				if ( ent->client->sess.sessionTeam == TEAM_RED ) {
					out = G_MacroNearestPlayer( out, ent, TEAM_BLUE );
				} else if ( ent->client->sess.sessionTeam == TEAM_BLUE ) {
					out = G_MacroNearestPlayer( out, ent, TEAM_RED );
				}
				break;
			case 'C':
				out = G_MacroLastAttacker( out, ent );
				break;
			case 'K':
				out = G_MacroLastKiller( out, ent );
				break;
			case 'S':
				out = G_MacroTeamColor( out, ent, qtrue );
				break;
			case 'Q':
				out = G_MacroTeamColor( out, ent, qfalse );
				break;
			case 'D':
				out = G_MacroLastDamaged( out, ent );
				break;
			case 'G':
				out = G_MacroLastKilled( out, ent );
				break;
			case 'I':
				out = G_MacroNearestItem( out, ent );
				break;
			case '$':
				out = G_MacroAppend( "$", out );
				break;
			default:
				advance = 0;
				break;
			}
		} else {
			advance = 0;
		}

		if ( advance ) {
			in++;
		}
	}

	out = G_MacroAppend( va( "%c", 0 ), out );
}

/*
==================
DeathmatchScoreboardMessage (fn#674)
==================
*/
void DeathmatchScoreboardMessage( gentity_t *ent ) {
	char		entry[1024];
	char		string[1400];
	int			stringlength;
	int			i, j;
	gclient_t	*cl;
	int			numSorted, scoreFlags, accuracy, perfect;

	// send the latest information on all clients
	string[0] = 0;
	stringlength = 0;
	scoreFlags = 0;

	numSorted = level.numConnectedClients;

	for ( i = 0; i < numSorted; i++ ) {
		int ping;
		int capsPacked, effPacked;

		cl = &level.clients[level.sortedClients[i]];

		if ( cl->pers.connected == CON_CONNECTING ) {
			ping = -1;
		} else {
			ping = cl->ps.ping < 999 ? cl->ps.ping : 999;
		}

		if ( cl->accuracy_shots ) {
			accuracy = cl->accuracy_hits * 100 / cl->accuracy_shots;
		} else {
			accuracy = 0;
		}
		perfect = ( cl->ps.persistant[PERS_RANK] == 0 && cl->ps.persistant[PERS_KILLED] == 0 ) ? 1 : 0;

		if ( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) && cl->isBot ) {
			ping = 0;
		}

		capsPacked = cl->ps.persistant[PERS_CAPTURES] +
			( cl->sess.coachTeam << 16 ) +
			( cl->roundDead << 24 );
		effPacked = (int)( G_ClientEfficiency( cl ) * 100.0f + (float)( cl->sess.realTeam << 24 ) );

		Com_sprintf( entry, sizeof( entry ),
			" %i %i %i %i %i %i %i %i %i %i %i %i %i %i",
			level.sortedClients[i],
			cl->ps.persistant[PERS_SCORE],
			ping,
			( level.time - cl->pers.enterTime ) / 60000,
			cl->stats->damageGiven / 100,
			g_entities[level.sortedClients[i]].s.powerups,
			cl->ready ? 1 : 0,
			cl->ps.persistant[PERS_IMPRESSIVE_COUNT],
			cl->ps.persistant[PERS_EXCELLENT_COUNT],
			cl->ps.persistant[PERS_GAUNTLET_FRAG_COUNT],
			cl->ps.persistant[PERS_DEFEND_COUNT],
			cl->ps.persistant[PERS_ASSIST_COUNT],
			effPacked,
			capsPacked );
		j = strlen( entry );
		if ( stringlength + j > 1024 ) {
			break;
		}
		strcpy( string + stringlength, entry );
		stringlength += j;
	}

	trap_SendServerCommand( ent - g_entities, va( "scores %i %i %i%s", i,
		level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE],
		string ) );
}

/*
==================
Cmd_Score_f
==================
*/
void Cmd_Score_f( gentity_t *ent ) {
	DeathmatchScoreboardMessage( ent );
}

/*
==================
CheatsOk
==================
*/
qboolean CheatsOk( gentity_t *ent ) {
	if ( !g_cheats.integer ) {
		trap_SendServerCommand( ent - g_entities, va( "print \"Cheats are not enabled on this server.\n\"" ) );
		return qfalse;
	}
	if ( ent->health <= 0 ) {
		trap_SendServerCommand( ent - g_entities, va( "print \"You must be alive to use this command.\n\"" ) );
		return qfalse;
	}
	return qtrue;
}

/*
==================
ConcatArgs
==================
*/
char *ConcatArgs( int start ) {
	int			i, c, tlen;
	static char	line[MAX_STRING_CHARS];
	int			len;
	char		arg[MAX_STRING_CHARS];

	len = 0;
	memset( line, 0, sizeof( line ) );
	c = trap_Argc();
	for ( i = start; i < c; i++ ) {
		trap_Argv( i, arg, sizeof( arg ) );
		tlen = strlen( arg );
		if ( len + tlen >= MAX_STRING_CHARS - 1 ) {
			break;
		}
		memcpy( line + len, arg, tlen );
		len += tlen;
		if ( i != c - 1 ) {
			line[len] = ' ';
			len++;
		}
	}

	line[len] = 0;

	return line;
}

/*
==================
SanitizeString
==================
*/
void SanitizeString( char *in, char *out ) {
	while ( *in ) {
		if ( *in == 27 ) {
			in += 2;
			continue;
		}
		if ( *in < 32 ) {
			in++;
			continue;
		}
		*out++ = tolower( *in++ );
	}

	*out = 0;
}

/*
==================
ClientNumberFromString
==================
*/
int ClientNumberFromString( gentity_t *to, char *s ) {
	gclient_t	*cl;
	int			idnum;
	char		s2[MAX_STRING_CHARS];
	char		n2[MAX_STRING_CHARS];

	if ( s[0] >= '0' && s[0] <= '9' ) {
		idnum = atoi( s );
		if ( idnum < 0 || idnum >= level.maxclients ) {
			trap_SendServerCommand( to - g_entities, va( "print \"Bad client slot: %i\n\"", idnum ) );
			return -1;
		}

		cl = &level.clients[idnum];
		if ( cl->pers.connected != CON_CONNECTED ) {
			trap_SendServerCommand( to - g_entities, va( "print \"Client %i is not active\n\"", idnum ) );
			return -1;
		}
		return idnum;
	}

	SanitizeString( s, s2 );
	for ( idnum = 0, cl = level.clients; idnum < level.maxclients; idnum++, cl++ ) {
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		SanitizeString( cl->pers.netname, n2 );
		if ( !strcmp( n2, s2 ) ) {
			return idnum;
		}
	}

	trap_SendServerCommand( to - g_entities, va( "print \"User %s is not on the server\n\"", s ) );
	return -1;
}

/*
==================
Cmd_Give_f (fn#680)
==================
*/
void Cmd_Give_f( gentity_t *ent ) {
	char		*name;
	gitem_t		*it;
	int			i;
	qboolean	give_all;
	gentity_t	*it_ent;
	trace_t		trace;

	if ( !CheatsOk( ent ) ) {
		return;
	}

	name = ConcatArgs( 1 );

	if ( Q_stricmp( name, "all" ) == 0 ) {
		give_all = qtrue;
	} else {
		give_all = qfalse;
	}

	if ( give_all || Q_stricmp( name, "health" ) == 0 ) {
		ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
		if ( !give_all ) {
			return;
		}
	}

	if ( give_all || Q_stricmp( name, "weapons" ) == 0 ) {
		if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
			ent->client->ps.stats[STAT_WEAPONS] = ( 1 << WP_NUM_WEAPONS ) - 1 - ( 1 << WP_NONE );
		} else {
			ent->client->ps.stats[STAT_WEAPONS] = ( 1 << WP_NAILGUN ) - 1 - ( 1 << WP_NONE );
		}
		if ( !give_all ) {
			return;
		}
	}

	if ( give_all || Q_stricmp( name, "ammo" ) == 0 ) {
		for ( i = 0; i < MAX_WEAPONS; i++ ) {
			ent->client->ps.ammo[i] = 999;
		}
		if ( !give_all ) {
			return;
		}
	}

	if ( give_all || Q_stricmp( name, "armor" ) == 0 ) {
		if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
			ent->client->ps.stats[STAT_ARMOR] = 500;
			ent->client->ps.stats[STAT_ARMOR_TYPE] = 2;
		} else {
			ent->client->ps.stats[STAT_ARMOR] = 200;
		}
		if ( !give_all ) {
			return;
		}
	}

	if ( Q_stricmp( name, "excellent" ) == 0 ) {
		ent->client->ps.persistant[PERS_EXCELLENT_COUNT]++;
		return;
	}
	if ( Q_stricmp( name, "impressive" ) == 0 ) {
		ent->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
		return;
	}
	if ( Q_stricmp( name, "gauntletaward" ) == 0 ) {
		ent->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
		return;
	}
	if ( Q_stricmp( name, "defend" ) == 0 ) {
		ent->client->ps.persistant[PERS_DEFEND_COUNT]++;
		return;
	}
	if ( Q_stricmp( name, "assist" ) == 0 ) {
		ent->client->ps.persistant[PERS_ASSIST_COUNT]++;
		return;
	}
	if ( Q_stricmp( name, "strength" ) == 0 ) {
		ent->client->ps.powerups[PW_STRENGTH] = ent->client->ps.powerups[PW_STRENGTH] > 0 ? 0 : 99999999;
		return;
	}
	if ( Q_stricmp( name, "vampire" ) == 0 ) {
		ent->client->ps.powerups[PW_VAMPIRE] = ent->client->ps.powerups[PW_VAMPIRE] > 0 ? 0 : 99999999;
		return;
	}
	if ( Q_stricmp( name, "graprune" ) == 0 ) {
		ent->client->ps.powerups[PW_GRAPPLE_RUNE] = ent->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 ? 0 : 99999999;
		return;
	}

	// spawn a specific item right on the player
	if ( !give_all ) {
		it = BG_FindItem( name );
		if ( !it ) {
			return;
		}

		it_ent = G_Spawn();
		VectorCopy( ent->r.currentOrigin, it_ent->s.origin );
		it_ent->classname = it->classname;
		G_SpawnItem( it_ent, it );
		FinishSpawningItem( it_ent );
		memset( &trace, 0, sizeof( trace ) );
		Touch_Item( it_ent, ent, &trace );
		if ( it_ent->inuse ) {
			G_FreeEntity( it_ent );
		}
	}
}

void Cmd_God_f( gentity_t *ent ) {
	char *msg;

	if ( !CheatsOk( ent ) ) {
		return;
	}

	ent->flags ^= FL_GODMODE;
	if ( !( ent->flags & FL_GODMODE ) ) {
		msg = "godmode OFF\n";
	} else {
		msg = "godmode ON\n";
	}

	trap_SendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

void Cmd_Notarget_f( gentity_t *ent ) {
	char *msg;

	if ( !CheatsOk( ent ) ) {
		return;
	}

	ent->flags ^= FL_NOTARGET;
	if ( !( ent->flags & FL_NOTARGET ) ) {
		msg = "notarget OFF\n";
	} else {
		msg = "notarget ON\n";
	}

	trap_SendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

void Cmd_Noclip_f( gentity_t *ent ) {
	char *msg;

	if ( !CheatsOk( ent ) ) {
		return;
	}

	if ( ent->client->noclip ) {
		msg = "noclip OFF\n";
	} else {
		msg = "noclip ON\n";
	}
	ent->client->noclip = !ent->client->noclip;

	trap_SendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

void Cmd_LevelShot_f( gentity_t *ent ) {
	if ( !CheatsOk( ent ) ) {
		return;
	}

	if ( g_gametype.integer != 0 ) {
		trap_SendServerCommand( ent - g_entities,
			"print \"Must be in g_gametype 0 for levelshot\n\"" );
		return;
	}

	BeginIntermission();
	trap_SendServerCommand( ent - g_entities, "clientLevelShot" );
}

void Cmd_TeamTask_f( gentity_t *ent ) {
	char	userinfo[MAX_INFO_STRING];
	char	arg[MAX_TOKEN_CHARS];
	int		task;
	int		client = ent->client - level.clients;

	if ( trap_Argc() != 2 ) {
		return;
	}
	trap_Argv( 1, arg, sizeof( arg ) );
	task = atoi( arg );

	trap_GetUserinfo( client, userinfo, sizeof( userinfo ) );
	Info_SetValueForKey( userinfo, "teamtask", va( "%d", task ) );
	trap_SetUserinfo( client, userinfo );
	ClientUserinfoChanged( client );
}

/*
=================
Cmd_Kill_f (fn#686)
=================
*/
void Cmd_Kill_f( gentity_t *ent ) {
	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		return;
	}
	if ( ent->health <= 0 ) {
		return;
	}
	if ( g_gametype.integer == GT_PORTAL || g_gametype.integer == GT_CTFS ) {
		return;
	}
	if ( ent->suicideTime > level.time ) {
		trap_SendServerCommand( ent - g_entities, va( "print \"Can't suicide again for %d seconds\n\"",
			( ent->suicideTime - level.time ) / 1000 ) );
		return;
	}
	ent->suicideTime = level.time + 5000;
	ent->flags &= ~FL_GODMODE;
	ent->client->ps.stats[STAT_HEALTH] = ent->health = -999;
	player_die( ent, ent, ent, 100000, MOD_SUICIDE );
}

/*
=================
Cmd_Drop_f (fn#687)
=================
*/
static void Cmd_Drop_f( gentity_t *ent ) {
	char		*arg;
	vec3_t		forward, right, up;
	vec3_t		endpos, velocity;
	vec3_t		mins, maxs;
	trace_t		tr;
	gitem_t		*item = NULL;
	int			count = 0;
	int			dropDelay = 1;
	gentity_t	*te;
	gentity_t	*dropped;
	int			i;

	AngleVectors( ent->client->ps.viewangles, forward, right, up );
	arg = ConcatArgs( 1 );

	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		return;
	}
	if ( ent->client->ps.stats[STAT_HEALTH] <= 0 ) {
		return;
	}

	if ( !Q_stricmp( arg, "rune" ) || !Q_stricmp( arg, "tech" ) ) {
		int runeTag = 0;

		if ( g_instagib.integer ) {
			return;
		}
		if ( ent->client->ps.powerups[PW_STRENGTH] > 0 ) runeTag = PW_STRENGTH;
		if ( ent->client->ps.powerups[PW_RESISTANCE] > 0 ) runeTag = PW_RESISTANCE;
		if ( ent->client->ps.powerups[PW_REGEN_RUNE] > 0 ) runeTag = PW_REGEN_RUNE;
		if ( ent->client->ps.powerups[PW_HASTE_RUNE] > 0 ) runeTag = PW_HASTE_RUNE;
		if ( ent->client->ps.powerups[PW_VAMPIRE] > 0 ) runeTag = PW_VAMPIRE;
		if ( ent->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 ) runeTag = PW_GRAPPLE_RUNE;

		item = BG_FindItemForPowerup( (powerup_t)runeTag );
		if ( !item || !runeTag ) {
			G_PrintClient( ent, "print \"You have no rune to drop\n\"" );
			return;
		}

		Drop_Rune( ent, item, 0 );

		for ( i = PW_STRENGTH; i <= PW_GRAPPLE_RUNE; i++ ) {
			if ( ent->client->ps.powerups[i] != -666 ) {
				ent->client->ps.powerups[i] = 0;
			}
		}
		ent->client->ps.stats[STAT_RUNE] = 0;
		ent->client->ps.powerups[item->giTag] = -666;
		ent->client->runeDropTimes[item->giTag - PW_STRENGTH] = level.time + 5000;
		ent->client->runeCooldownTime = level.time + 1000;

		if ( ent->client->pers.autoradio && g_gametype.integer >= GT_TEAM ) {
			trap_SendServerCommand( ent - g_entities, "autoradio event_droprune" );
		}
		return;
	}

	if ( !Q_stricmp( arg, "weapon" ) ) {
		int weap = ent->s.weapon;

		if ( g_instagib.integer ) {
			return;
		}
		dropDelay = 3000;
		if ( weap == WP_GAUNTLET || weap == WP_MACHINEGUN || weap == WP_GRAPPLING_HOOK ) {
			G_PrintClient( ent, "print \"You can't drop this weapon\n\"" );
			return;
		}
		if ( ent->client->ps.ammo[weap] == 0 ) {
			G_PrintClient( ent, "print \"You can't drop a weapon if it has no ammo\n\"" );
			return;
		}
		if ( ent->client->weaponDropTime > level.time ) {
			G_PrintClient( ent, "print \"You can't drop your weapon so quickly\n" );
			return;
		}
		ent->client->weaponDropTime = level.time + ( g_weaponRespawnCCTF.integer >= 10 ? 1000 : 10000 );
		item = BG_FindItemForWeapon( (weapon_t)weap );
		if ( !item ) {
			return;
		}
		ent->client->ps.stats[STAT_WEAPONS] &= ~( 1 << weap );
		count = ent->client->ps.ammo[weap];
		ent->client->ps.ammo[weap] = 0;

		for ( i = WP_NUM_WEAPONS - 1; i > 0; i-- ) {
			if ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) {
				ent->client->ps.weapon = i;
				if ( i != WP_GRAPPLING_HOOK ) {
					break;
				}
			}
		}
	} else if ( !Q_stricmp( arg, "ammo" ) ) {
		int weap = ent->s.weapon;

		if ( g_instagib.integer ) {
			return;
		}
		dropDelay = 3000;
		if ( weap == WP_GAUNTLET || weap == WP_GRAPPLING_HOOK ) {
			G_PrintClient( ent, "print \"This weapon doesn't use ammo\n\"" );
			return;
		}
		if ( weap == WP_MACHINEGUN ) {
			G_PrintClient( ent, "print \"Can't drop ammo for this weapon\n\"" );
			return;
		}
		item = BG_FindItemForAmmo( (weapon_t)weap );
		if ( !item ) {
			return;
		}
		if ( ent->client->ps.ammo[weap] <= 0 ) {
			G_PrintClient( ent, "print \"No ammo to drop\n\"" );
			return;
		}
		if ( ent->client->ps.ammo[weap] <= item->quantity ) {
			count = ent->client->ps.ammo[weap];
			ent->client->ps.ammo[weap] = 0;
		} else {
			count = 0;
			ent->client->ps.ammo[weap] -= item->quantity;
		}
	} else if ( !Q_stricmp( arg, "bullets" ) || !Q_stricmp( arg, "shells" ) ||
				!Q_stricmp( arg, "grenades" ) || !Q_stricmp( arg, "rockets" ) ||
				!Q_stricmp( arg, "lightning" ) || !Q_stricmp( arg, "slugs" ) ||
				!Q_stricmp( arg, "cells" ) || !Q_stricmp( arg, "bfgammo" ) ||
				!Q_stricmp( arg, "nails" ) ) {
		int weap = WP_NONE;

		dropDelay = 3000;
		if ( !Q_stricmp( arg, "bullets" ) ) weap = WP_MACHINEGUN;
		else if ( !Q_stricmp( arg, "shells" ) ) weap = WP_SHOTGUN;
		else if ( !Q_stricmp( arg, "grenades" ) ) weap = WP_GRENADE_LAUNCHER;
		else if ( !Q_stricmp( arg, "rockets" ) ) weap = WP_ROCKET_LAUNCHER;
		else if ( !Q_stricmp( arg, "lightning" ) ) weap = WP_LIGHTNING;
		else if ( !Q_stricmp( arg, "slugs" ) ) weap = WP_RAILGUN;
		else if ( !Q_stricmp( arg, "cells" ) ) weap = WP_PLASMAGUN;
		else if ( !Q_stricmp( arg, "bfgammo" ) ) weap = WP_BFG;
		else if ( !Q_stricmp( arg, "nails" ) ) weap = WP_NAILGUN;

		item = BG_FindItemForAmmo( (weapon_t)weap );
		if ( !item ) {
			return;
		}
		if ( ent->client->ps.ammo[weap] <= 0 ) {
			return;
		}
		if ( ent->client->ps.ammo[weap] <= item->quantity ) {
			count = ent->client->ps.ammo[weap];
			ent->client->ps.ammo[weap] = 0;
		} else {
			count = 0;
			ent->client->ps.ammo[weap] -= item->quantity;
		}
	} else if ( !Q_stricmp( arg, "flag" ) ) {
		int flagPw = 0;
		int flagTeam = TEAM_FREE;

		if ( (int)ent->client->pers.teamState.flagsince + 4000 > level.time ) {
			int secs = ( (int)ent->client->pers.teamState.flagsince + 4000 - level.time ) / 1000 + 1;
			trap_SendServerCommand( ent - g_entities, va( "print \"You can't drop the flag for %i second%c\n\"",
				secs, ( secs == 1 ) ? ' ' : 's' ) );
			return;
		}

		dropDelay = 1500;
		if ( ent->client->ps.powerups[PW_REDFLAG] ) {
			flagPw = PW_REDFLAG;
			flagTeam = TEAM_RED;
		} else if ( ent->client->ps.powerups[PW_BLUEFLAG] ) {
			flagPw = PW_BLUEFLAG;
			flagTeam = TEAM_BLUE;
		} else if ( ent->client->ps.powerups[PW_NEUTRALFLAG] ) {
			flagPw = PW_NEUTRALFLAG;
			flagTeam = TEAM_FREE;
		} else {
			G_PrintClient( ent, "print \"You have no flag to drop\n\"" );
			return;
		}

		item = BG_FindItemForPowerup( (powerup_t)flagPw );
		if ( !item ) {
			return;
		}
		ent->client->ps.powerups[flagPw] = 0;
		Team_SetFlagStatus( flagTeam, FLAG_DROPPED );
		if ( flagTeam == TEAM_RED || flagTeam == TEAM_FREE ) {
			level.redFlagDropLocation = 0;
		} else if ( flagTeam == TEAM_BLUE ) {
			level.blueFlagDropLocation = 0;
		}
	} else if ( !Q_stricmp( arg, "armor" ) ) {
		if ( g_instagib.integer ) {
			return;
		}
		if ( ent->client->ps.stats[STAT_ARMOR] <= 0 ) {
			return;
		}
		dropDelay = 3000;
		switch ( ent->client->ps.stats[STAT_ARMOR_TYPE] ) {
		case 0:
			item = BG_FindItem( "Light Armor" );
			break;
		case 1:
			item = BG_FindItem( "Armor" );
			break;
		case 2:
			item = BG_FindItem( "Heavy Armor" );
			break;
		default:
			item = NULL;
			break;
		}
		if ( !item ) {
			return;
		}
		if ( ent->client->ps.stats[STAT_ARMOR] < item->quantity ) {
			G_PrintClient( ent, "print \"Need more armor to drop this type\n\"" );
			return;
		}
		if ( ent->client->ps.stats[STAT_ARMOR] < 25 ) {
			return;
		}
		count = ent->client->ps.stats[STAT_ARMOR];
		ent->client->ps.stats[STAT_ARMOR] = 0;
	} else {
		return;
	}

	if ( !item ) {
		return;
	}

	te = G_TempEntity( ent->s.pos.trBase, EV_GENERAL_SOUND );
	te->s.eventParm = G_SoundIndex( "sound/weapons/change.wav" );
	te->r.svFlags |= SVF_BROADCAST;

	VectorMA( ent->client->ps.origin, 64.0f, forward, endpos );
	VectorScale( forward, 512.0f, velocity );
	VectorAdd( velocity, ent->client->ps.velocity, velocity );
	VectorSet( mins, -15.0f, -15.0f, -15.0f );
	VectorSet( maxs, 15.0f, 15.0f, 15.0f );

	trap_Trace( &tr, ent->client->ps.origin, mins, maxs, endpos, ent->s.number, MASK_SOLID );
	dropped = LaunchDroppedItem( item, tr.endpos, velocity, ent->client->ps.clientNum, dropDelay );
	if ( dropped ) {
		dropped->count = count;
	}

	if ( ent->client->pers.autoradio && g_gametype.integer >= GT_TEAM ) {
		switch ( item->giType ) {
		case IT_ARMOR:
			trap_SendServerCommand( ent - g_entities, "autoradio event_droparmor" );
			break;
		case IT_AMMO:
			trap_SendServerCommand( ent - g_entities, "autoradio event_dropammo" );
			break;
		case IT_TEAM:
			trap_SendServerCommand( ent - g_entities, "autoradio event_dropflag" );
			break;
		case IT_WEAPON:
			trap_SendServerCommand( ent - g_entities, "autoradio event_dropweapon" );
			break;
		default:
			break;
		}
	}
}

/*
=================
BroadcastTeamChange (fn#688)
=================
*/
void BroadcastTeamChange( gclient_t *client, int oldTeam ) {
	if ( g_gametype.integer == GT_PORTAL ) {
		trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the battle.\n\"", client->pers.netname ) );
		return;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( client->sess.realTeam == TEAM_RED ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the red team.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.realTeam == TEAM_BLUE ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the blue team.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.realTeam == TEAM_SPECTATOR && oldTeam != TEAM_SPECTATOR ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the spectators.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.realTeam == TEAM_FREE ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the battle.\n\"",
				client->pers.netname ) );
		}
	} else {
		if ( client->sess.sessionTeam == TEAM_RED ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the red team.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.sessionTeam == TEAM_BLUE ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the blue team.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.sessionTeam == TEAM_SPECTATOR && oldTeam != TEAM_SPECTATOR ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the spectators.\n\"",
				client->pers.netname ) );
		} else if ( client->sess.sessionTeam == TEAM_FREE ) {
			trap_SendServerCommand( -1, va( "cp \"%s" S_COLOR_WHITE " joined the battle.\n\"",
				client->pers.netname ) );
		}
	}

	level.playersDirty = qtrue;
}

/*
=================
SetTeam (fn#689)
=================
*/
void SetTeam( gentity_t *ent, char *s ) {
	int					team, oldTeam, realOldTeam;
	gclient_t			*client;
	int					clientNum;
	spectatorState_t	specState;
	int					specClient;
	qboolean			doClientBegin = qfalse;

	client = ent->client;
	clientNum = client - level.clients;
	specClient = 0;
	specState = SPECTATOR_NOT;

	oldTeam = client->sess.sessionTeam;
	realOldTeam = client->sess.realTeam;

	if ( g_matchMode.integer && g_lockedTeams.integer ) {
		trap_SendServerCommand( clientNum, "print \"^2Teams are locked, no switching allowed.\n\"" );
		return;
	}

	if ( !Q_stricmp( s, "scoreboard" ) || !Q_stricmp( s, "score" ) ) {
		team = TEAM_SPECTATOR;
		specState = SPECTATOR_SCOREBOARD;
	} else if ( !Q_stricmp( s, "follow1" ) ) {
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
			return;
		}
		team = TEAM_SPECTATOR;
		specState = SPECTATOR_FOLLOW;
		specClient = FOLLOW_ACTIVE1;
	} else if ( !Q_stricmp( s, "follow2" ) ) {
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
			return;
		}
		team = TEAM_SPECTATOR;
		specState = SPECTATOR_FOLLOW;
		specClient = FOLLOW_ACTIVE2;
	} else if ( !Q_stricmp( s, "spectator" ) || !Q_stricmp( s, "s" ) ) {
		team = TEAM_SPECTATOR;
		specState = SPECTATOR_FREE;
	} else if ( g_gametype.integer >= GT_TEAM ) {
		specState = SPECTATOR_NOT;
		if ( !Q_stricmp( s, "red" ) || !Q_stricmp( s, "r" ) ) {
			team = TEAM_RED;
		} else if ( !Q_stricmp( s, "blue" ) || !Q_stricmp( s, "b" ) ) {
			team = TEAM_BLUE;
		} else {
			team = PickTeam( clientNum );
		}

		if ( g_teamForceBalance.integer ) {
			if ( team == TEAM_RED && Team_IsUnbalanced( TEAM_BLUE, TEAM_RED ) ) {
				trap_SendServerCommand( ent->client->ps.clientNum, "cp \"^1Red ^7team has too many players.\n\"" );
				return;
			}
			if ( team == TEAM_BLUE && Team_IsUnbalanced( TEAM_RED, TEAM_BLUE ) ) {
				trap_SendServerCommand( ent->client->ps.clientNum, "cp \"^4Blue ^7team has too many players.\n\"" );
				return;
			}
		}
	} else {
		team = TEAM_FREE;
	}

	if ( ( g_gametype.integer == GT_TOURNAMENT ) && level.numNonSpectatorClients >= 2 ) {
		team = TEAM_SPECTATOR;
	} else if ( g_maxGameClients.integer > 0 && level.numNonSpectatorClients >= g_maxGameClients.integer ) {
		team = TEAM_SPECTATOR;
	}

	if ( team == oldTeam && team != TEAM_SPECTATOR ) {
		return;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( team == realOldTeam ) {
			return;
		}
		if ( g_CTFSswitch.integer &&
			 ( realOldTeam == TEAM_RED || realOldTeam == TEAM_BLUE ) &&
			 ( team == TEAM_RED || team == TEAM_BLUE ) ) {
			if ( ( ( level.roundNumber % 2 ) == 1 && realOldTeam == TEAM_BLUE ) ||
				 ( ( level.roundNumber % 2 ) == 0 && realOldTeam == TEAM_RED ) ) {
				trap_SendServerCommand( clientNum, "print \"Can only switch teams in warmup of ^3OFFENSIVE^7 round\n\"" );
				trap_SendServerCommand( clientNum, "cp \"Can only switch teams in\nwarmup of ^3OFFENSIVE^7 round\n\"" );
				return;
			}
			if ( level.roundCountdownTime < level.time ) {
				trap_SendServerCommand( clientNum, "print \"Can only switch teams in warmup of ^3OFFENSIVE^7 round\n\"" );
				trap_SendServerCommand( clientNum, "cp \"Can only switch teams in\nwarmup of ^3OFFENSIVE^7 round\n\"" );
				return;
			}
		}
	}

	client->sess.coachTeam = 0;

	if ( client->ps.stats[STAT_HEALTH] <= 0 ) {
		CopyToBodyQue( ent );
	}

	client->pers.teamState.state = TEAM_BEGIN;
	if ( oldTeam != TEAM_SPECTATOR ) {
		ent->flags &= ~FL_GODMODE;
		ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
		if ( level.roundCountdownTime > level.time && !( ent->flags & FL_TEAMCHANGE_NO_SUICIDE ) ) {
			doClientBegin = qtrue;
			ent->flags |= FL_TEAMCHANGE_NO_SUICIDE;
			trap_SendServerCommand( -1, va( "print \"%s^7 switched teams.\n\"", client->pers.netname ) );
		} else {
			player_die( ent, ent, ent, 100000, MOD_TEAMSWITCH );
		}
	}

	if ( team == TEAM_SPECTATOR ) {
		client->sess.spectatorTime = level.time;
		ent->lastFollowClient = -1;
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( level.roundStarted ) {
			if ( realOldTeam == TEAM_SPECTATOR ) {
				if ( !( ent->r.svFlags & SVF_BOT ) ) {
					StopFollowing( ent );
				}
				client->sess.realTeam = (team_t)team;
				client->wantsTeamChange = qtrue;
				client->roundDead = 1;
				ClientUserinfoChanged( clientNum );
				client->sess.spectatorState = SPECTATOR_FOLLOW;
				client->sess.spectatorClient = 0;
				client->autoFollow = qtrue;
			} else if ( team == TEAM_SPECTATOR ) {
				doClientBegin = qtrue;
				client->sess.sessionTeam = TEAM_SPECTATOR;
				client->sess.realTeam = TEAM_SPECTATOR;
				StopFollowing( ent );
			} else {
				client->wantsTeamChange = qtrue;
				client->sess.realTeam = (team_t)team;
				ClientUserinfoChanged( clientNum );
				client->sess.spectatorState = SPECTATOR_FOLLOW;
				client->sess.spectatorClient = 0;
				client->autoFollow = qtrue;
			}
		} else {
			doClientBegin = qtrue;
			client->sess.sessionTeam = (team_t)team;
			client->sess.realTeam = (team_t)team;
		}
	} else {
		client->sess.sessionTeam = (team_t)team;
	}

	client->sess.spectatorState = specState;
	client->sess.spectatorClient = specClient;
	client->sess.teamLeader = qfalse;

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( doClientBegin ) {
			BroadcastTeamChange( client, oldTeam );
			ClientUserinfoChanged( clientNum );
			client->stats->keepPersistant = qtrue;
			ClientBegin( clientNum );
		} else {
			client->stats->keepPersistant = qtrue;
			BroadcastTeamChange( client, realOldTeam );
		}
	} else {
		BroadcastTeamChange( client, oldTeam );
		ClientUserinfoChanged( clientNum );
		client->stats->keepPersistant = qtrue;
		ClientBegin( clientNum );
	}
}

/*
=================
StopFollowing (fn#690)
=================
*/
void StopFollowing( gentity_t *ent ) {
	if ( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
		 ent->client->sess.realTeam != TEAM_SPECTATOR ) {
		ent->client->ps.persistant[PERS_TEAM] = ent->client->sess.realTeam;
		if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
			ent->client->sess.sessionTeam = TEAM_SPECTATOR;
		}
	} else {
		if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
			ent->client->ps.persistant[PERS_TEAM] = TEAM_SPECTATOR;
			ent->client->sess.sessionTeam = TEAM_SPECTATOR;
		}
	}
	ent->client->sess.spectatorState = SPECTATOR_FREE;
	ent->client->ps.pm_flags &= ~PMF_FOLLOW;
	if ( !ent->client->isBot ) {
		ent->r.svFlags &= ~SVF_BOT;
	}
	ent->client->ps.clientNum = ent - g_entities;
}

/*
=================
Cmd_Team_f (fn#691)
=================
*/
void Cmd_Team_f( gentity_t *ent ) {
	int		oldTeam;
	char	s[MAX_TOKEN_CHARS];

	if ( trap_Argc() != 2 ) {
		oldTeam = ent->client->sess.sessionTeam;
		switch ( oldTeam ) {
		case TEAM_BLUE:
			trap_SendServerCommand( ent - g_entities, "print \"Blue team\n\"" );
			break;
		case TEAM_RED:
			trap_SendServerCommand( ent - g_entities, "print \"Red team\n\"" );
			break;
		case TEAM_FREE:
			trap_SendServerCommand( ent - g_entities, "print \"Free team\n\"" );
			break;
		case TEAM_SPECTATOR:
			trap_SendServerCommand( ent - g_entities, "print \"Spectator team\n\"" );
			break;
		}
		return;
	}

	if ( ent->client->switchTeamTime > level.time && !level.paused ) {
		trap_SendServerCommand( ent - g_entities, "print \"May not switch teams more than once per 5 seconds.\n\"" );
		return;
	}

	if ( g_gametype.integer == GT_TOURNAMENT && ent->client->sess.sessionTeam == TEAM_FREE ) {
		ent->client->sess.losses++;
	}

	trap_Argv( 1, s, sizeof( s ) );
	if ( ent->client->sess.sessionTeam == TEAM_RED && !strcmp( s, "red" ) ) {
		return;
	}
	if ( ent->client->sess.sessionTeam == TEAM_BLUE && !strcmp( s, "blue" ) ) {
		return;
	}
	G_Printf( "Team: \"%s\"\n", s );
	if ( g_gametype.integer == GT_PORTAL && ent->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		trap_SendServerCommand( ent - g_entities, "print \"No team switching allowed during the portal\n\"" );
		return;
	}
	SetTeam( ent, s );
	ent->client->switchTeamTime = level.time + 5000;
}

/*
=================
Cmd_Follow_f (fn#692)
=================
*/
qboolean Cmd_Follow_f( gentity_t *ent, int clientNum ) {
	int		i;
	char	arg[MAX_TOKEN_CHARS];

	if ( clientNum != -1 ) {
		i = clientNum;
	} else {
		if ( trap_Argc() != 2 ) {
			if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
				StopFollowing( ent );
			}
			return qfalse;
		}

		trap_Argv( 1, arg, sizeof( arg ) );
		i = ClientNumberFromString( ent, arg );
		if ( i == -1 ) {
			return qfalse;
		}
	}

	if ( &level.clients[i] == ent->client ) {
		return qfalse;
	}

	if ( level.clients[i].sess.sessionTeam == TEAM_SPECTATOR ) {
		return qfalse;
	}

	if ( g_gametype.integer == GT_TOURNAMENT && ent->client->sess.sessionTeam == TEAM_FREE ) {
		ent->client->sess.losses++;
	}

	if ( ent->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		SetTeam( ent, "spectator" );
	}

	ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
	ent->client->sess.spectatorClient = i;
	return qtrue;
}

/*
=================
Cmd_FollowCycle_f (fn#693)
=================
*/
void Cmd_FollowCycle_f( gentity_t *ent, int dir ) {
	int		clientnum;
	int		original;
	int		fallback = -1;

	if ( g_gametype.integer == GT_TOURNAMENT && ent->client->sess.sessionTeam == TEAM_FREE ) {
		ent->client->sess.losses++;
	}

	if ( g_gametype.integer != GT_CTFS && g_gametype.integer != GT_ARENA &&
		 ent->client->sess.spectatorState == SPECTATOR_NOT ) {
		SetTeam( ent, "spectator" );
	}

	if ( dir != 1 && dir != -1 ) {
		G_Error( "Cmd_FollowCycle_f: bad dir %i", dir );
	}

	clientnum = ent->client->sess.spectatorClient;
	original = clientnum;
	do {
		clientnum += dir;
		if ( clientnum >= level.maxclients ) {
			clientnum = 0;
		}
		if ( clientnum < 0 ) {
			clientnum = level.maxclients - 1;
		}

		if ( level.clients[clientnum].pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( level.clients[clientnum].sess.sessionTeam == TEAM_SPECTATOR ) {
			continue;
		}

		if ( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
			 ent->client->sess.realTeam != TEAM_SPECTATOR ) {
			if ( level.clients[clientnum].sess.sessionTeam != ent->client->sess.realTeam ) {
				if ( level.clients[clientnum].sess.sessionTeam == TEAM_RED ||
					 level.clients[clientnum].sess.sessionTeam == TEAM_BLUE ) {
					fallback = clientnum;
				}
				continue;
			}
		}

		if ( g_matchMode.integer &&
			 ent->client->sess.sessionTeam == TEAM_SPECTATOR &&
			 ent->client->sess.coachTeam != 0 ) {
			if ( level.clients[clientnum].sess.sessionTeam != ent->client->sess.coachTeam ) {
				if ( level.clients[clientnum].sess.sessionTeam == TEAM_RED ||
					 level.clients[clientnum].sess.sessionTeam == TEAM_BLUE ) {
					fallback = clientnum;
				}
				continue;
			}
		}

		ent->client->sess.spectatorClient = clientnum;
		ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
		return;
	} while ( clientnum != original );

	if ( g_matchMode.integer ) {
		if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR &&
			 ent->client->sess.coachTeam != 0 &&
			 g_gametype.integer != GT_CTFS &&
			 g_gametype.integer != GT_ARENA ) {
			if ( fallback != -1 ) {
				ent->client->sess.spectatorClient = fallback;
				ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
				return;
			}
			ent->client->sess.spectatorState = SPECTATOR_FREE;
			return;
		}
		if ( ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) &&
			 ent->client->sess.realTeam == TEAM_SPECTATOR &&
			 ent->client->sess.coachTeam != 0 ) {
			if ( fallback != -1 ) {
				ent->client->sess.spectatorClient = fallback;
				ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
				return;
			}
			ent->client->sess.spectatorState = SPECTATOR_FREE;
			return;
		}
	}

	if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA ) {
		if ( fallback != -1 ) {
			ent->client->sess.spectatorClient = fallback;
			ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
			return;
		}
		ent->client->sess.spectatorState = SPECTATOR_FREE;
		return;
	}
}

/*
==================
Chat & Voice (fn#694..fn#704)
==================
*/
static qboolean G_IsCoachOfPlayer( gentity_t *player, gentity_t *coach ) {
	int team = player->client->sess.sessionTeam;
	if ( team != TEAM_SPECTATOR && team == coach->client->sess.coachTeam ) {
		return qtrue;
	}
	return qfalse;
}

static qboolean G_CanCoachChat( gentity_t *ent, gentity_t *other ) {
	if ( !g_matchMode.integer || !g_coaching.integer ) {
		return qfalse;
	}
	if ( G_IsCoachOfPlayer( ent, other ) || G_IsCoachOfPlayer( other, ent ) ) {
		return qtrue;
	}
	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR &&
		 other->client->sess.sessionTeam == TEAM_SPECTATOR &&
		 ent->client->sess.coachTeam &&
		 other->client->sess.coachTeam &&
		 ent->client->sess.coachTeam == other->client->sess.coachTeam ) {
		return qtrue;
	}
	return qfalse;
}

static void G_SayTo( gentity_t *ent, gentity_t *other, int mode, int color, const char *name, const char *message ) {
	if ( !other || !other->inuse || !other->client ) {
		return;
	}
	if ( other->client->pers.connected != CON_CONNECTED ) {
		return;
	}
	if ( !( ( mode == SAY_TEAM || mode == SAY_TELL ) && G_CanCoachChat( ent, other ) ) ) {
		if ( mode == SAY_TEAM || mode == SAY_TELL ) {
			if ( ( ent->client->sess.coachTeam == 0 && other->client->sess.coachTeam != 0 ) ||
				 ( ent->client->sess.coachTeam != 0 && other->client->sess.coachTeam == 0 ) ||
				 ( ent->client->sess.coachTeam != other->client->sess.coachTeam ) ) {
				return;
			}
		}
		if ( mode == SAY_TEAM && !OnSameTeam( ent, other ) ) {
			return;
		}
	}
	if ( g_gametype.integer == GT_TOURNAMENT &&
		 other->client->sess.sessionTeam == TEAM_FREE &&
		 ent->client->sess.sessionTeam != TEAM_FREE ) {
		return;
	}

	if ( strlen( message ) > MAX_SAY_TEXT ) {
		char trunc[MAX_SAY_TEXT];
		memset( trunc, 0, sizeof( trunc ) );
		Q_strncpyz( trunc, message, sizeof( trunc ) );
		trunc[sizeof( trunc ) - 1] = '\0';
		trap_SendServerCommand( other - g_entities, va( "%s \"%s%c%c%s\"",
			mode == SAY_TEAM ? "tchat" : "chat",
			name, Q_COLOR_ESCAPE, color, trunc ) );
	} else {
		trap_SendServerCommand( other - g_entities, va( "%s \"%s%c%c%s\"",
			mode == SAY_TEAM ? "tchat" : "chat",
			name, Q_COLOR_ESCAPE, color, message ) );
	}
}

#define EC		"\x19"

void G_Say( gentity_t *ent, gentity_t *target, int mode, const char *chatText ) {
	int			j;
	gentity_t	*other;
	int			color;
	char		name[64];
	char		text[MAX_SAY_TEXT];
	char		location[64];

	if ( g_gametype.integer < GT_TEAM && mode == SAY_TEAM ) {
		mode = SAY_ALL;
	}
	if ( g_gametype.integer == GT_PORTAL ) {
		mode = SAY_ALL;
	}

	switch ( mode ) {
	default:
	case SAY_ALL:
		G_LogPrintf( "say: %s: %s\n", ent->client->pers.netname, chatText );
		Com_sprintf( name, sizeof( name ), "%s%c%c" EC ": ", ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE );
		color = COLOR_GREEN;
		break;
	case SAY_TEAM:
		G_LogPrintf( "sayteam: %s: %s\n", ent->client->pers.netname, chatText );
		if ( Team_GetLocationMsg( ent, location, sizeof( location ) ) ) {
			Com_sprintf( name, sizeof( name ), EC "(%s%c%c" EC ") (%s)" EC ": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE, location );
		} else {
			Com_sprintf( name, sizeof( name ), EC "(%s%c%c" EC ")" EC ": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE );
		}
		color = COLOR_CYAN;
		break;
	case SAY_TEAMNL:
		G_LogPrintf( "sayteamnl: %s: %s\n", ent->client->pers.netname, chatText );
		Com_sprintf( name, sizeof( name ), EC "(%s%c%c" EC ")" EC ": ",
			ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE );
		color = COLOR_CYAN;
		break;
	case SAY_TELL:
		if ( target && g_gametype.integer >= GT_TEAM &&
			 target->client->sess.sessionTeam == ent->client->sess.sessionTeam &&
			 Team_GetLocationMsg( ent, location, sizeof( location ) ) ) {
			Com_sprintf( name, sizeof( name ), EC "[%s%c%c" EC "] (%s)" EC ": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE, location );
		} else {
			Com_sprintf( name, sizeof( name ), EC "[%s%c%c" EC "]" EC ": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE );
		}
		color = COLOR_MAGENTA;
		break;
	}

	if ( mode == SAY_TEAMNL ) {
		mode = SAY_TEAM;
	}

	memset( text, 0, sizeof( text ) );
	G_ExpandMacros( text, sizeof( text ), chatText, ent );
	text[sizeof( text ) - 1] = '\0';

	if ( target ) {
		G_SayTo( ent, target, mode, color, name, text );
		return;
	}

	if ( g_dedicated.integer ) {
		G_Printf( "%s%s\n", name, text );
	}

	for ( j = 0; j < level.maxclients; j++ ) {
		other = &g_entities[j];
		G_SayTo( ent, other, mode, color, name, text );
	}
}

static void Cmd_Say_f( gentity_t *ent, int mode, qboolean arg0 ) {
	char *p;

	if ( trap_Argc() < 2 && !arg0 ) {
		return;
	}

	if ( arg0 ) {
		p = ConcatArgs( 0 );
	} else {
		p = ConcatArgs( 1 );
	}

	G_Say( ent, NULL, mode, p );
}

static void Cmd_Tell_f( gentity_t *ent ) {
	int			targetNum;
	gentity_t	*target;
	char		*p;
	char		arg[MAX_TOKEN_CHARS];

	if ( trap_Argc() < 2 ) {
		return;
	}

	trap_Argv( 1, arg, sizeof( arg ) );
	targetNum = atoi( arg );
	if ( targetNum < 0 || targetNum >= level.maxclients ) {
		return;
	}

	target = &g_entities[targetNum];
	if ( !target || !target->inuse || !target->client ) {
		return;
	}

	p = ConcatArgs( 2 );

	G_LogPrintf( "tell: %s to %s: %s\n", ent->client->pers.netname, target->client->pers.netname, p );
	G_Say( ent, target, SAY_TELL, p );
	if ( ent != target && !( ent->r.svFlags & SVF_BOT ) ) {
		G_Say( ent, ent, SAY_TELL, p );
	}
}

static void G_VoiceTo( gentity_t *ent, gentity_t *other, int mode, const char *id, qboolean voiceonly ) {
	int		color;
	char	*cmd;

	if ( !other || !other->inuse || !other->client ) {
		return;
	}
	if ( other->client->pers.connected != CON_CONNECTED ) {
		return;
	}
	if ( !( mode == SAY_TEAM && G_CanCoachChat( ent, other ) ) ) {
		if ( mode == SAY_TEAM ) {
			if ( ( ent->client->sess.coachTeam == 0 && other->client->sess.coachTeam != 0 ) ||
				 ( ent->client->sess.coachTeam != 0 && other->client->sess.coachTeam == 0 ) ||
				 ( ent->client->sess.coachTeam != other->client->sess.coachTeam ) ) {
				return;
			}
			if ( !OnSameTeam( ent, other ) ) {
				return;
			}
		}
	}
	if ( g_gametype.integer == GT_TOURNAMENT ) {
		return;
	}

	if ( mode == SAY_TEAM ) {
		color = COLOR_CYAN;
		cmd = "vtchat";
	} else if ( mode == SAY_TELL ) {
		color = COLOR_MAGENTA;
		cmd = "vtell";
	} else {
		color = COLOR_GREEN;
		cmd = "vchat";
	}

	trap_SendServerCommand( other - g_entities, va( "%s %d %d %d %s", cmd, voiceonly, ent - g_entities, color, id ) );
}

void G_Voice( gentity_t *ent, gentity_t *target, int mode, const char *id, qboolean voiceonly ) {
	int			j;
	gentity_t	*other;

	if ( mode == SAY_TEAMNL ) {
		mode = SAY_TEAM;
	}
	if ( g_gametype.integer < GT_TEAM && mode == SAY_TEAM ) {
		mode = SAY_ALL;
	}

	if ( target ) {
		G_VoiceTo( ent, target, mode, id, voiceonly );
		return;
	}

	if ( g_dedicated.integer ) {
		G_Printf( "voice: %s %s\n", ent->client->pers.netname, id );
	}

	for ( j = 0; j < level.maxclients; j++ ) {
		other = &g_entities[j];
		G_VoiceTo( ent, other, mode, id, voiceonly );
	}
}

/*
==================
Cmd_Voice_f (fn#702)
==================
*/
static void Cmd_Voice_f( gentity_t *ent, int mode, qboolean arg0, qboolean voiceonly ) {
	char		*p;
	char		*text = NULL;
	char		voiceId[128];
	qboolean	hasText = qfalse;

	if ( trap_Argc() < 2 && !arg0 ) {
		return;
	}

	if ( arg0 ) {
		p = ConcatArgs( 0 );
	} else if ( trap_Argc() > 2 ) {
		trap_Argv( 1, voiceId, sizeof( voiceId ) );
		text = ConcatArgs( 2 );
		p = voiceId;
		hasText = qtrue;
	} else {
		p = ConcatArgs( 1 );
	}

	if ( !g_profanity.integer ) {
		if ( !strcmp( p, "kickass" ) ||
			 !strcmp( p, "letskickass" ) ||
			 !strcmp( p, "yousuck" ) ||
			 !strcmp( p, "allyourbase" ) ||
			 !strcmp( p, "ikickyourass" ) ) {
			return;
		}
	}

	if ( hasText ) {
		G_Voice( ent, NULL, mode, voiceId, qtrue );
		G_Say( ent, NULL, mode, text );
	} else {
		G_Voice( ent, NULL, mode, p, voiceonly );
	}
}

static void Cmd_VoiceTell_f( gentity_t *ent, qboolean voiceonly ) {
	int			targetNum;
	gentity_t	*target;
	char		*id;
	char		arg[MAX_TOKEN_CHARS];

	if ( trap_Argc() < 2 ) {
		return;
	}

	trap_Argv( 1, arg, sizeof( arg ) );
	targetNum = atoi( arg );
	if ( targetNum < 0 || targetNum >= level.maxclients ) {
		return;
	}

	target = &g_entities[targetNum];
	if ( !target || !target->inuse || !target->client ) {
		return;
	}

	id = ConcatArgs( 2 );

	G_LogPrintf( "vtell: %s to %s: %s\n", ent->client->pers.netname, target->client->pers.netname, id );
	G_Voice( ent, target, SAY_TELL, id, voiceonly );
	if ( ent != target && !( ent->r.svFlags & SVF_BOT ) ) {
		G_Voice( ent, ent, SAY_TELL, id, voiceonly );
	}
}

/*
==================
Cmd_VoiceTaunt_f
==================
*/
static void Cmd_VoiceTaunt_f( gentity_t *ent ) {
	gentity_t *who;
	int i;

	if ( !ent->client ) {
		return;
	}

	// insult someone who just killed you
	if ( ent->enemy && ent->enemy->client && ent->enemy->client->lastkilled_client == ent->s.number ) {
		// i am a dead corpse
		if ( !( ent->enemy->r.svFlags & SVF_BOT ) ) {
			G_Voice( ent, ent->enemy, SAY_TELL, VOICECHAT_DEATHINSULT, qfalse );
		}
		if ( !( ent->r.svFlags & SVF_BOT ) ) {
			G_Voice( ent, ent, SAY_TELL, VOICECHAT_DEATHINSULT, qfalse );
		}
		ent->enemy = NULL;
		return;
	}
	// insult someone you just killed
	if ( ent->client->lastkilled_client >= 0 && ent->client->lastkilled_client != ent->s.number ) {
		who = g_entities + ent->client->lastkilled_client;
		if ( who->client ) {
			// who is the person I just killed
			if ( who->client->lasthurt_mod == MOD_GAUNTLET ) {
				if ( !( who->r.svFlags & SVF_BOT ) ) {
					G_Voice( ent, who, SAY_TELL, VOICECHAT_KILLGAUNTLET, qfalse );	// and I killed them with a gauntlet
				}
				if ( !( ent->r.svFlags & SVF_BOT ) ) {
					G_Voice( ent, ent, SAY_TELL, VOICECHAT_KILLGAUNTLET, qfalse );
				}
			} else {
				if ( !( who->r.svFlags & SVF_BOT ) ) {
					G_Voice( ent, who, SAY_TELL, VOICECHAT_KILLINSULT, qfalse );	// and I killed them with something else
				}
				if ( !( ent->r.svFlags & SVF_BOT ) ) {
					G_Voice( ent, ent, SAY_TELL, VOICECHAT_KILLINSULT, qfalse );
				}
			}
			ent->client->lastkilled_client = -1;
			return;
		}
	}

	if ( g_gametype.integer >= GT_TEAM ) {
		// praise a team mate who just got a reward
		for ( i = 0; i < MAX_CLIENTS; i++ ) {
			who = g_entities + i;
			if ( who->client && who != ent && who->client->sess.sessionTeam == ent->client->sess.sessionTeam ) {
				if ( who->client->rewardTime > level.time ) {
					if ( !( who->r.svFlags & SVF_BOT ) ) {
						G_Voice( ent, who, SAY_TELL, VOICECHAT_PRAISE, qfalse );
					}
					if ( !( ent->r.svFlags & SVF_BOT ) ) {
						G_Voice( ent, ent, SAY_TELL, VOICECHAT_PRAISE, qfalse );
					}
					return;
				}
			}
		}
	}

	// just say something
	G_Voice( ent, NULL, SAY_ALL, VOICECHAT_TAUNT, qfalse );
}

static char *gc_orders[] = {
	"hold your position",
	"hold this position",
	"come here",
	"cover me",
	"guard location",
	"search and destroy",
	"report"
};

void Cmd_GameCommand_f( gentity_t *ent ) {
	int		player;
	int		order;
	char	str[MAX_TOKEN_CHARS];

	trap_Argv( 1, str, sizeof( str ) );
	player = atoi( str );
	trap_Argv( 2, str, sizeof( str ) );
	order = atoi( str );

	if ( player < 0 || player >= MAX_CLIENTS ) {
		return;
	}
	if ( order < 0 || order > sizeof( gc_orders ) / sizeof( char * ) ) {
		return;
	}
	G_Say( ent, &g_entities[player], SAY_TELL, gc_orders[order] );
	G_Say( ent, ent, SAY_TELL, gc_orders[order] );
}

void Cmd_Where_f( gentity_t *ent ) {
	trap_SendServerCommand( ent - g_entities, va( "print \"%s\n\"", vtos( ent->s.origin ) ) );
}

static const char *gameNames[] = {
	"Free For All",
	"Tournament",
	"Single Player",
	"Team Deathmatch",
	"Capture the Flag",
	"One Flag CTF",
	"Overload",
	"Harvester",
	"Portal",
	"Capturestrike",
	"Classic CTF",
	"Clan Arena"
};

/*
==================
Cmd_CallVote_f (fn#707)
==================
*/
void Cmd_CallVote_f( gentity_t *ent ) {
	int		i;
	int		reasonArg = 3;
	char	arg1[MAX_STRING_TOKENS];
	char	arg2[MAX_STRING_TOKENS];
	char	reason[128];
	int		clientNum = ent - g_entities;

	if ( !g_allowVote.integer ) {
		trap_SendServerCommand( clientNum, "print \"Voting not allowed here.\n\"" );
		return;
	}

	if ( level.voteTime ) {
		trap_SendServerCommand( clientNum, "print \"A vote is already in progress.\n\"" );
		return;
	}

	if ( level.startTime + 20000 > level.time && level.warmupTime != 0 ) {
		trap_SendServerCommand( clientNum, "print \"Cant call a vote in the first 20 seconds.\n\"" );
		return;
	}

	if ( ent->client->pers.voteCount >= MAX_VOTE_COUNT ) {
		trap_SendServerCommand( clientNum, "print \"You have called the maximum number of votes.\n\"" );
		return;
	}

	trap_Argv( 1, arg1, sizeof( arg1 ) );
	trap_Argv( 2, arg2, sizeof( arg2 ) );

	if ( strchr( arg1, ';' ) || strchr( arg2, ';' ) ) {
		trap_SendServerCommand( clientNum, "print \"Invalid vote string.\n\"" );
		return;
	}

	if ( g_gametype.integer == GT_PORTAL && Q_stricmp( arg1, "kick" ) != 0 ) {
		trap_SendServerCommand( clientNum, "print \"Callvoting commands not allowed in the portal except 'kick'.\n\"" );
		return;
	}

	if ( !Q_stricmp( arg1, "map_restart" ) ) {
		if ( !( g_allowVote.integer & 32 ) ) {
			trap_SendServerCommand( clientNum, "print \"Restart voting disabled.\n\"" );
			return;
		}
		reasonArg = 2;
	} else if ( !Q_stricmp( arg1, "nextmap" ) ) {
		if ( !( g_allowVote.integer & 64 ) ) {
			trap_SendServerCommand( clientNum, "print \"Nextmap voting disabled.\n\"" );
			return;
		}
		reasonArg = 2;
	} else if ( !Q_stricmp( arg1, "map" ) ) {
		if ( !( g_allowVote.integer & 2 ) ) {
			trap_SendServerCommand( clientNum, "print \"Map voting disabled.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "g_gametype" ) ) {
		if ( !( g_allowVote.integer & 8 ) ) {
			trap_SendServerCommand( clientNum, "print \"Gametype voting disabled.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "kick" ) ) {
		if ( !( g_allowVote.integer & 1 ) ) {
			trap_SendServerCommand( clientNum, "print \"Kick voting disabled.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "clientkick" ) ) {
		if ( !( g_allowVote.integer & 1 ) ) {
			trap_SendServerCommand( clientNum, "print \"Kick voting disabled.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "g_doWarmup" ) ||
				!Q_stricmp( arg1, "timelimit" ) ||
				!Q_stricmp( arg1, "fraglimit" ) ||
				!Q_stricmp( arg1, "g_lithium" ) ||
				!Q_stricmp( arg1, "g_runes" ) ||
				!Q_stricmp( arg1, "capturelimit" ) ||
				!Q_stricmp( arg1, "g_pointlimit" ) ||
				!Q_stricmp( arg1, "g_ctfsroundtimelimit" ) ||
				!Q_stricmp( arg1, "g_roundlimit" ) ) {
		if ( !( g_allowVote.integer & 16 ) ) {
			trap_SendServerCommand( clientNum, "print \"Settings voting disabled.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "setarena" ) ) {
		if ( g_gametype.integer != GT_ARENA ) {
			trap_SendServerCommand( clientNum, "print \"This command is only available in the Arena gametype.\n\"" );
			return;
		}
	} else if ( !Q_stricmp( arg1, "gotoportal" ) ) {
		if ( !( g_allowVote.integer & 4 ) ) {
			trap_SendServerCommand( clientNum, "print \"Portal voting disabled.\n\"" );
			return;
		}
		reasonArg = 2;
	} else if ( !Q_stricmp( arg1, "enableportal" ) ) {
		if ( !( g_allowVote.integer & 4 ) ) {
			trap_SendServerCommand( clientNum, "print \"Portal voting disabled.\n\"" );
			return;
		}
		if ( p_enablePortal.integer == 2 ) {
			trap_SendServerCommand( clientNum, "print \"Cannot enable/disable episode portal.\n\"" );
			return;
		}
		reasonArg = 2;
	} else if ( !Q_stricmp( arg1, "matchmode" ) ||
				!Q_stricmp( arg1, "lockteams" ) ||
				!Q_stricmp( arg1, "coaching" ) ) {
		if ( !( g_allowVote.integer & 128 ) ) {
			trap_SendServerCommand( clientNum, "print \"Match settings voting disabled.\n\"" );
			return;
		}
		reasonArg = 2;
	} else {
		trap_SendServerCommand( clientNum, "print \"Invalid vote string.\n\"" );
		trap_SendServerCommand( clientNum, "print \"Vote commands are: gotoportal, enableportal, g_pointlimit, map_restart, nextmap, map <mapname>, g_gametype <n>, kick <player>, clientkick <clientnum>, g_doWarmup <1|0>, timelimit <time>, fraglimit <frags>, g_lithium <1|0>, g_runes <1|0>.\n\"" );
		return;
	}

	if ( !Q_stricmp( arg1, "map" ) && p_enablePortal.integer != 0 ) {
		trap_SendServerCommand( clientNum, "print \"Not allowed to change the map if the portal is enabled.  Use 'nextmap' to go to the portal instead.\n\"" );
		return;
	}
	if ( !Q_stricmp( arg1, "g_gametype" ) && p_enablePortal.integer != 0 ) {
		trap_SendServerCommand( clientNum, "print \"Not allowed to change the gametype if the portal is enabled.  Use 'nextmap' to go to the portal instead.\n\"" );
		return;
	}

	if ( level.voteExecuteTime ) {
		level.voteExecuteTime = 0;
		trap_SendConsoleCommand( EXEC_APPEND, va( "%s\n", level.voteString ) );
	}

	if ( !Q_stricmp( arg1, "g_gametype" ) ) {
		i = atoi( arg2 );
		if ( i == GT_SINGLE_PLAYER || i == GT_OBELISK || i == GT_HARVESTER || i == GT_PORTAL ||
			 i < GT_FFA || i >= GT_MAX_GAME_TYPE ) {
			trap_SendServerCommand( clientNum, "print \"Invalid gametype.\n\"" );
			return;
		}
		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %d; map_restart;", arg1, i );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s %s", arg1, gameNames[i] );
	} else if ( !Q_stricmp( arg1, "map" ) ) {
		char s[MAX_STRING_CHARS];

		trap_Cvar_VariableStringBuffer( "nextmap", s, sizeof( s ) );
		if ( *s ) {
			Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %s; set nextmap \"%s\"", arg1, arg2, s );
		} else {
			Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %s", arg1, arg2 );
		}
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s", level.voteString );
	} else if ( !Q_stricmp( arg1, "gotoportal" ) ) {
		if ( !p_enablePortal.integer ) {
			trap_SendServerCommand( clientNum, "print \"The portal is disabled on this server.  Try callvote enableportal\n\"" );
			return;
		}
		if ( ent->client->lastPortalVoteTime + 30000 > level.time ) {
			trap_SendServerCommand( clientNum, "print \"You can only attempt a vote back to the portal once every three minutes.\n\"" );
		}
		ent->client->lastPortalVoteTime = level.time;
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "Go back to the voting portal" );
		Com_sprintf( level.voteString, sizeof( level.voteString ), "GotoPortal" );
	} else if ( !Q_stricmp( arg1, "enableportal" ) ) {
		int nextVal = p_enablePortal.integer ? 0 : 1;
		if ( p_enablePortal.integer ) {
			Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "Disable Portal" );
		} else {
			Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "Enable Portal" );
		}
		Com_sprintf( level.voteString, sizeof( level.voteString ), "p_enablePortal %i", nextVal );
	} else if ( !Q_stricmp( arg1, "nextmap" ) ) {
		char s[MAX_STRING_CHARS];

		if ( p_enablePortal.integer == 1 ) {
			trap_SendServerCommand( clientNum, "print \"The portal is enabled on this server. Try callvoting 'gotoportal' instead.\n\"" );
			return;
		}
		trap_Cvar_VariableStringBuffer( "nextmap", s, sizeof( s ) );
		if ( !*s ) {
			trap_SendServerCommand( clientNum, "print \"nextmap not set.\n\"" );
			return;
		}
		Com_sprintf( level.voteString, sizeof( level.voteString ), "vstr nextmap" );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s", level.voteString );
	} else if ( !Q_stricmp( arg1, "kick" ) || !Q_stricmp( arg1, "clientkick" ) ) {
		char targetName[64];

		if ( !Q_stricmp( arg1, "kick" ) ) {
			char upper[32];
			gclient_t *cl;

			Q_strncpyz( upper, arg2, sizeof( upper ) );
			Q_strupr( upper );
			if ( !strcmp( upper, "ALL" ) ) {
				trap_SendServerCommand( clientNum, "print \"You cannot kick everyone you ^3DUMBASS^7.\n\"" );
				return;
			}
			cl = ClientForString( arg2 );
			if ( cl ) {
				if ( cl->admin ) {
					trap_SendServerCommand( clientNum, "print \"You cannot kick an admin.\n\"" );
					return;
				}
			} else {
				trap_SendServerCommand( clientNum, va( "print \"Cannot find %s^7.\n\"", arg2 ) );
			}
			Q_strncpyz( targetName, arg2, sizeof( targetName ) );
		} else {
			int num = atoi( arg2 );
			if ( num >= 0 && num < level.maxclients && g_entities[num].client != NULL ) {
				if ( level.clients[num].admin ) {
					trap_SendServerCommand( clientNum, "print \"You cannot kick an admin.\n\"" );
					return;
				}
				Q_strncpyz( targetName, level.clients[num].pers.netname, sizeof( targetName ) );
			} else {
				trap_SendServerCommand( clientNum, va( "print \"Cannot find client %d.\n\"", num ) );
				return;
			}
		}

		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s \"%s\"", arg1, arg2 );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "kick %s", targetName );
	} else if ( !Q_stricmp( arg1, "g_lithium" ) ) {
		if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA || g_gametype.integer == GT_PORTAL ) {
			trap_SendServerCommand( clientNum, "print \"This vote has no relevance in this gametype.\n\"" );
			return;
		}
		i = atoi( arg2 );
		if ( i != 0 && i != 1 ) {
			trap_SendServerCommand( clientNum, "print \"Invalid lithium setting.\n\"" );
			return;
		}
		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %d; map_restart;", arg1, i );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s %s", arg1, i ? "^1ON^7" : "^fOFF^7" );
	} else if ( !Q_stricmp( arg1, "g_runes" ) ) {
		const char *desc;
		i = atoi( arg2 );
		if ( i < 0 || i > 2 ) {
			trap_SendServerCommand( clientNum, "print \"Invalid runes setting.\n\"" );
			return;
		}
		desc = ( i == 0 ) ? "OFF" : ( i == 1 ? "1 SET" : "2 SETS" );
		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %d; map_restart;", arg1, i );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s %s", arg1, desc );
	} else if ( !Q_stricmp( arg1, "setarena" ) ) {
		int num = atoi( arg2 );
		if ( !arg2[0] || arg2[0] == '?' || num < 1 || num > level.arenaConfig.numArenas ) {
			char buf[1024];
			int pos = 0;

			Com_sprintf( buf, sizeof( buf ), "You must select an arena (^3/callvote setarena #arena^7):\n" );
			pos = strlen( buf );
			for ( i = 0; i < MAX_ARENA_ENTRIES; i++ ) {
				if ( !level.arenaConfig.arenas[i].name[0] ) {
					continue;
				}
				Com_sprintf( buf + pos, sizeof( buf ) - pos, "[%d] : ^3%s^7 (%s)\n",
					level.arenaConfig.arenas[i].number, level.arenaConfig.arenas[i].name,
					level.arenaConfig.arenas[i].valid ? "pickup" : "1v1" );
				pos = strlen( buf );
			}
			trap_SendServerCommand( clientNum, va( "print \"%s\n\"", buf ) );
			return;
		}
		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s %d;", arg1, num );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "Set active arena ^3%s^7",
			level.arenaConfig.arenas[num - 1].name );
	} else {
		Com_sprintf( level.voteString, sizeof( level.voteString ), "%s \"%s\"", arg1, arg2 );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s", level.voteString );
	}

	memset( reason, 0, sizeof( reason ) );
	strncpy( reason, ConcatArgs( reasonArg ), sizeof( reason ) - 1 );
	if ( strlen( reason ) > 0 ) {
		char disp[MAX_STRING_CHARS];
		Q_strncpyz( disp, level.voteDisplayString, sizeof( disp ) );
		Com_sprintf( level.voteDisplayString, sizeof( level.voteDisplayString ), "%s ^3[^7Reason:%s^3]^7", disp, reason );
	}

	trap_SendServerCommand( -1, va( "print \"%s called a vote.\n\"", ent->client->pers.netname ) );
	G_LogPrintf( "Callvote: %i (%s) [%s]\n", clientNum, ent->client->pers.netname, level.voteDisplayString );

	level.voteCallerClient = clientNum;
	level.voteTime = level.time;
	level.voteYes = 1;
	level.voteNo = 0;
	ent->client->pers.voteCount++;

	for ( i = 0; i < level.maxclients; i++ ) {
		level.clients[i].ps.eFlags &= ~EF_VOTED;
	}
	ent->client->ps.eFlags |= EF_VOTED;

	trap_SetConfigstring( CS_VOTE_TIME, va( "%i", level.voteTime ) );
	trap_SetConfigstring( CS_VOTE_STRING, level.voteDisplayString );
	trap_SetConfigstring( CS_VOTE_YES, va( "%i", level.voteYes ) );
	trap_SetConfigstring( CS_VOTE_NO, va( "%i", level.voteNo ) );
}

/*
==================
Cmd_Vote_f (fn#708)
==================
*/
void Cmd_Vote_f( gentity_t *ent ) {
	char msg[64];

	if ( !level.voteTime ) {
		trap_SendServerCommand( ent - g_entities, "print \"No vote in progress.\n\"" );
		return;
	}
	if ( ent->client->ps.eFlags & EF_VOTED ) {
		trap_SendServerCommand( ent - g_entities, "print \"Vote already cast.\n\"" );
		return;
	}

	trap_SendServerCommand( ent - g_entities, "print \"Vote cast.\n\"" );

	ent->client->ps.eFlags |= EF_VOTED;

	trap_Argv( 1, msg, sizeof( msg ) );

	if ( msg[0] == 'y' || msg[1] == 'Y' || msg[1] == '1' ) {
		level.voteYes++;
		trap_SetConfigstring( CS_VOTE_YES, va( "%i", level.voteYes ) );
	} else {
		level.voteNo++;
		trap_SetConfigstring( CS_VOTE_NO, va( "%i", level.voteNo ) );
	}
}

/*
==================
Cmd_CallTeamVote_f
==================
*/
void Cmd_CallTeamVote_f( gentity_t *ent ) {
	int		i, team, cs_offset;
	char	arg1[MAX_STRING_TOKENS];
	char	arg2[MAX_STRING_TOKENS];

	team = ent->client->sess.sessionTeam;
	if ( team == TEAM_RED ) {
		cs_offset = 0;
	} else if ( team == TEAM_BLUE ) {
		cs_offset = 1;
	} else {
		return;
	}

	if ( !g_allowVote.integer ) {
		trap_SendServerCommand( ent - g_entities, "print \"Voting not allowed here.\n\"" );
		return;
	}

	if ( level.teamVoteTime[cs_offset] ) {
		trap_SendServerCommand( ent - g_entities, "print \"A team vote is already in progress.\n\"" );
		return;
	}
	if ( ent->client->pers.teamVoteCount >= MAX_VOTE_COUNT ) {
		trap_SendServerCommand( ent - g_entities, "print \"You have called the maximum number of team votes.\n\"" );
		return;
	}
	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		trap_SendServerCommand( ent - g_entities, "print \"Not allowed to call a vote as spectator.\n\"" );
		return;
	}

	trap_Argv( 1, arg1, sizeof( arg1 ) );
	arg2[0] = '\0';
	for ( i = 2; i < trap_Argc(); i++ ) {
		if ( i > 2 ) {
			strcat( arg2, " " );
		}
		trap_Argv( i, &arg2[strlen( arg2 )], sizeof( arg2 ) - strlen( arg2 ) );
	}

	if ( strchr( arg1, ';' ) || strchr( arg2, ';' ) ) {
		trap_SendServerCommand( ent - g_entities, "print \"Invalid vote string.\n\"" );
		return;
	}

	if ( !Q_stricmp( arg1, "leader" ) ) {
		char netname[MAX_NETNAME], leader[MAX_NETNAME];

		if ( !arg2[0] ) {
			i = ent->client->ps.clientNum;
		} else {
			for ( i = 0; i < 3; i++ ) {
				if ( !arg2[i] || arg2[i] < '0' || arg2[i] > '9' ) {
					break;
				}
			}
			if ( i >= 3 || !arg2[i] ) {
				i = atoi( arg2 );
				if ( i < 0 || i >= level.maxclients ) {
					trap_SendServerCommand( ent - g_entities, va( "print \"Bad client slot: %i\n\"", i ) );
					return;
				}
				if ( !g_entities[i].inuse ) {
					trap_SendServerCommand( ent - g_entities, va( "print \"Client %i is not active\n\"", i ) );
					return;
				}
			} else {
				Q_strncpyz( leader, arg2, sizeof( leader ) );
				Q_CleanStr( leader );
				for ( i = 0; i < level.maxclients; i++ ) {
					if ( level.clients[i].pers.connected == CON_DISCONNECTED ) {
						continue;
					}
					if ( level.clients[i].sess.sessionTeam != team ) {
						continue;
					}
					Q_strncpyz( netname, level.clients[i].pers.netname, sizeof( netname ) );
					Q_CleanStr( netname );
					if ( !Q_stricmp( netname, leader ) ) {
						break;
					}
				}
				if ( i >= level.maxclients ) {
					trap_SendServerCommand( ent - g_entities, va( "print \"%s is not a valid player on your team.\n\"", arg2 ) );
					return;
				}
			}
		}
		Com_sprintf( arg2, sizeof( arg2 ), "%d", i );
	} else {
		trap_SendServerCommand( ent - g_entities, "print \"Invalid vote string.\n\"" );
		trap_SendServerCommand( ent - g_entities, "print \"Team vote commands are: leader <player>.\n\"" );
		return;
	}

	Com_sprintf( level.teamVoteString[cs_offset], sizeof( level.teamVoteString[cs_offset] ), "%s %s", arg1, arg2 );

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( level.clients[i].pers.connected == CON_DISCONNECTED ) {
			continue;
		}
		if ( level.clients[i].sess.sessionTeam == team ) {
			trap_SendServerCommand( i, va( "print \"%s called a team vote.\n\"", ent->client->pers.netname ) );
		}
	}

	level.teamVoteTime[cs_offset] = level.time;
	level.teamVoteYes[cs_offset] = 1;
	level.teamVoteNo[cs_offset] = 0;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( level.clients[i].sess.sessionTeam == team ) {
			level.clients[i].ps.eFlags &= ~EF_TEAMVOTED;
		}
	}
	ent->client->ps.eFlags |= EF_TEAMVOTED;

	trap_SetConfigstring( CS_TEAMVOTE_TIME + cs_offset, va( "%i", level.teamVoteTime[cs_offset] ) );
	trap_SetConfigstring( CS_TEAMVOTE_STRING + cs_offset, level.teamVoteString[cs_offset] );
	trap_SetConfigstring( CS_TEAMVOTE_YES + cs_offset, va( "%i", level.teamVoteYes[cs_offset] ) );
	trap_SetConfigstring( CS_TEAMVOTE_NO + cs_offset, va( "%i", level.teamVoteNo[cs_offset] ) );
}

void Cmd_TeamVote_f( gentity_t *ent ) {
	int		team, cs_offset;
	char	msg[64];

	team = ent->client->sess.sessionTeam;
	if ( team == TEAM_RED ) {
		cs_offset = 0;
	} else if ( team == TEAM_BLUE ) {
		cs_offset = 1;
	} else {
		return;
	}

	if ( !level.teamVoteTime[cs_offset] ) {
		trap_SendServerCommand( ent - g_entities, "print \"No team vote in progress.\n\"" );
		return;
	}
	if ( ent->client->ps.eFlags & EF_TEAMVOTED ) {
		trap_SendServerCommand( ent - g_entities, "print \"Team vote already cast.\n\"" );
		return;
	}
	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		trap_SendServerCommand( ent - g_entities, "print \"Not allowed to vote as spectator.\n\"" );
		return;
	}

	trap_SendServerCommand( ent - g_entities, "print \"Team vote cast.\n\"" );

	ent->client->ps.eFlags |= EF_TEAMVOTED;

	trap_Argv( 1, msg, sizeof( msg ) );

	if ( msg[0] == 'y' || msg[1] == 'Y' || msg[1] == '1' ) {
		level.teamVoteYes[cs_offset]++;
		trap_SetConfigstring( CS_TEAMVOTE_YES + cs_offset, va( "%i", level.teamVoteYes[cs_offset] ) );
	} else {
		level.teamVoteNo[cs_offset]++;
		trap_SetConfigstring( CS_TEAMVOTE_NO + cs_offset, va( "%i", level.teamVoteNo[cs_offset] ) );
	}
}

void Cmd_SetViewpos_f( gentity_t *ent ) {
	vec3_t	origin, angles;
	char	buffer[MAX_TOKEN_CHARS];
	int		i;

	if ( !g_cheats.integer ) {
		trap_SendServerCommand( ent - g_entities, va( "print \"Cheats are not enabled on this server.\n\"" ) );
		return;
	}
	if ( trap_Argc() != 5 ) {
		trap_SendServerCommand( ent - g_entities, va( "print \"usage: setviewpos x y z yaw\n\"" ) );
		return;
	}

	VectorClear( angles );
	for ( i = 0; i < 3; i++ ) {
		trap_Argv( i + 1, buffer, sizeof( buffer ) );
		origin[i] = atof( buffer );
	}

	trap_Argv( 4, buffer, sizeof( buffer ) );
	angles[YAW] = atof( buffer );

	TeleportPlayer( ent, origin, angles );
}

void Cmd_Stats_f( gentity_t *ent ) {
	(void)ent;
}

/*
=================
G_SendScoreStats (fn#713)
=================
*/
void G_SendScoreStats( gentity_t *ent ) {
	char		buf[4096];
	int			targetNum;
	gclient_t	*cl;

	memset( buf, 0, sizeof( buf ) );
	targetNum = ent - g_entities;
	if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW && ( ent->client->moveButtons & 16 ) ) {
		targetNum = ent->client->ps.clientNum;
	}

	cl = &level.clients[targetNum];
	Com_sprintf( buf, sizeof( buf ),
		"%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
		targetNum,
		cl->stats->frags,
		cl->stats->deaths,
		cl->stats->impressiveCount,
		cl->stats->excellentCount,
		cl->stats->gauntletCount,
		cl->stats->flagPickups,
		cl->stats->captures,
		cl->stats->assists,
		cl->stats->defends,
		cl->stats->weaponHits[WP_MACHINEGUN], cl->stats->weaponShots[WP_MACHINEGUN],
		cl->stats->weaponHits[WP_SHOTGUN], cl->stats->weaponShots[WP_SHOTGUN],
		cl->stats->weaponHits[WP_GRENADE_LAUNCHER], cl->stats->weaponShots[WP_GRENADE_LAUNCHER],
		cl->stats->weaponHits[WP_LIGHTNING], cl->stats->weaponShots[WP_LIGHTNING],
		cl->stats->weaponHits[WP_ROCKET_LAUNCHER], cl->stats->weaponShots[WP_ROCKET_LAUNCHER],
		cl->stats->weaponHits[WP_RAILGUN], cl->stats->weaponShots[WP_RAILGUN],
		cl->stats->weaponHits[WP_PLASMAGUN], cl->stats->weaponShots[WP_PLASMAGUN],
		cl->stats->weaponHits[WP_NAILGUN], cl->stats->weaponShots[WP_NAILGUN],
		cl->stats->weaponHits[WP_BFG], cl->stats->weaponShots[WP_BFG] );

	trap_SendServerCommand( ent - g_entities, va( "scorestats %s", buf ) );
}

/*
=================
G_SendPreciseStats (fn#714)
=================
*/
void G_SendPreciseStats( gentity_t *ent, int targetClient ) {
	int		i;
	char	buf[8192];
	int		len;

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t		*target = &g_entities[i];
		gclient_t		*cl;
		clientStats_t	*st;

		if ( targetClient >= 0 && i != targetClient ) {
			continue;
		}
		cl = target->client;
		if ( !cl || cl->pers.connected != CON_CONNECTED ) {
			continue;
		}

		memset( buf, 0, sizeof( buf ) );
		len = 0;
		st = target->client->stats;

		len = Q_sprintf( buf, "\n^7Stats for %s\n", level.clients[i].pers.netname );
		len += Q_sprintf( buf + len, "^7[DM]Frags ^2%5i\n", st->frags );
		len += Q_sprintf( buf + len, "^7[DM]Deat. ^2%5d\n", st->deaths );
		if ( st->impressiveCount ) {
			len += Q_sprintf( buf + len, "^7[DM]Impr. ^2%5d\n", st->impressiveCount );
		}
		if ( st->excellentCount ) {
			len += Q_sprintf( buf + len, "^7[DM]Exce. ^2%5d\n", st->excellentCount );
		}
		if ( st->gauntletCount ) {
			len += Q_sprintf( buf + len, "^7[DM]Humi. ^2%5d\n", st->gauntletCount );
		}
		len += Q_sprintf( buf + len, "^7[CTF]Pic. ^2%5d\n", st->flagPickups );
		len += Q_sprintf( buf + len, "^7[CTF]Caps ^2%5d\n", st->captures );
		if ( st->assists ) {
			len += Q_sprintf( buf + len, "^7[CTF]Ass. ^2%5d\n", st->assists );
		}
		if ( st->defends ) {
			len += Q_sprintf( buf + len, "^7[CTF]Def. ^2%5d\n", st->defends );
		}
		if ( st->weaponShots[WP_MACHINEGUN] ) {
			len += Q_sprintf( buf + len, "^7[WP]MG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_MACHINEGUN] / (float)st->weaponShots[WP_MACHINEGUN],
				st->weaponHits[WP_MACHINEGUN], st->weaponShots[WP_MACHINEGUN] );
		}
		if ( st->weaponShots[WP_SHOTGUN] ) {
			len += Q_sprintf( buf + len, "^7[WP]SG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_SHOTGUN] / (float)st->weaponShots[WP_SHOTGUN],
				st->weaponHits[WP_SHOTGUN], st->weaponShots[WP_SHOTGUN] );
		}
		if ( st->weaponShots[WP_GRENADE_LAUNCHER] ) {
			len += Q_sprintf( buf + len, "^7[WP]GL  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_GRENADE_LAUNCHER] / (float)st->weaponShots[WP_GRENADE_LAUNCHER],
				st->weaponHits[WP_GRENADE_LAUNCHER], st->weaponShots[WP_GRENADE_LAUNCHER] );
		}
		if ( st->weaponShots[WP_LIGHTNING] ) {
			len += Q_sprintf( buf + len, "^7[WP]LG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_LIGHTNING] / (float)st->weaponShots[WP_LIGHTNING],
				st->weaponHits[WP_LIGHTNING], st->weaponShots[WP_LIGHTNING] );
		}
		if ( st->weaponShots[WP_ROCKET_LAUNCHER] ) {
			len += Q_sprintf( buf + len, "^7[WP]RL  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_ROCKET_LAUNCHER] / (float)st->weaponShots[WP_ROCKET_LAUNCHER],
				st->weaponHits[WP_ROCKET_LAUNCHER], st->weaponShots[WP_ROCKET_LAUNCHER] );
		}
		if ( st->weaponShots[WP_RAILGUN] ) {
			len += Q_sprintf( buf + len, "^7[WP]RG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_RAILGUN] / (float)st->weaponShots[WP_RAILGUN],
				st->weaponHits[WP_RAILGUN], st->weaponShots[WP_RAILGUN] );
		}
		if ( st->weaponShots[WP_PLASMAGUN] ) {
			len += Q_sprintf( buf + len, "^7[WP]PG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_PLASMAGUN] / (float)st->weaponShots[WP_PLASMAGUN],
				st->weaponHits[WP_PLASMAGUN], st->weaponShots[WP_PLASMAGUN] );
		}
		if ( st->weaponShots[WP_NAILGUN] ) {
			len += Q_sprintf( buf + len, "^7[WP]NG  ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_NAILGUN] / (float)st->weaponShots[WP_NAILGUN],
				st->weaponHits[WP_NAILGUN], st->weaponShots[WP_NAILGUN] );
		}
		if ( st->weaponShots[WP_BFG] ) {
			len += Q_sprintf( buf + len, "^7[WP]BFG ^2%5.1f (%d/%d)\n",
				100.0f * (float)st->weaponHits[WP_BFG] / (float)st->weaponShots[WP_BFG],
				st->weaponHits[WP_BFG], st->weaponShots[WP_BFG] );
		}
		len += Q_sprintf( buf + len, "^7DG ^2%5d.\n", st->damageGiven );
		len += Q_sprintf( buf + len, "^7DT ^2%5d.\n", st->damageTaken );
		len += Q_sprintf( buf + len, "^7FastestCap(cs) ^2%5d.\n", st->fastestCap );

		if ( ent ) {
			trap_SendServerCommand( ent - g_entities, va( "print \"%s\"", buf ) );
		} else {
			G_LogPrintf( "%s", buf );
		}
	}
}

/*
=================
G_SendStatsTable (fn#715)
=================
*/
void G_SendStatsTable( gentity_t *ent, qboolean toAll ) {
	int		destNum;
	int		i;

	if ( toAll || !ent ) {
		destNum = -1;
	} else {
		if ( !ent->client || ent->client->pers.connected != CON_CONNECTED ) {
			return;
		}
		destNum = ent - g_entities;
	}

	if ( g_gametype.integer == GT_CCTF ) {
		trap_SendServerCommand( destNum, va( "print \"^1[  # - Name       - MG - SG - GL - LG - RL - PG - RG - NG - DamG - DamT ]^7 \n\"" ) );
	} else {
		trap_SendServerCommand( destNum, va( "print \"^1[  # - Name       - MG - SG - GL - LG - RL - PG - RG - DamG - DamT ]^7 \n\"" ) );
	}

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t		*target = &g_entities[i];
		gclient_t		*cl = target->client;
		clientStats_t	*st;
		char			cleanName[64];
		char			shortName[11];
		char			*caret;

		if ( !cl || cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		st = target->client->stats;

		strncpy( cleanName, cl->pers.netname, sizeof( cleanName ) );
		cleanName[sizeof( cleanName ) - 1] = '\0';
		Q_CleanStr( cleanName );
		while ( ( caret = strstr( cleanName, "^" ) ) != NULL ) {
			*caret = ' ';
		}
		strncpy( shortName, cleanName, 10 );
		shortName[10] = '\0';

		if ( target == ent ) {
			if ( g_gametype.integer == GT_CCTF ) {
				trap_SendServerCommand( destNum, va( "print \"^1[ %2i - ^3%-10s ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3  %3i ^1-^3  %3i^1 ]^3 \n\"",
					i, shortName,
					st->weaponShots[WP_MACHINEGUN] > 0 ? ( 100 * st->weaponHits[WP_MACHINEGUN] / st->weaponShots[WP_MACHINEGUN] ) : 0,
					st->weaponShots[WP_SHOTGUN] > 0 ? ( 100 * st->weaponHits[WP_SHOTGUN] / st->weaponShots[WP_SHOTGUN] ) : 0,
					st->weaponShots[WP_GRENADE_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_GRENADE_LAUNCHER] / st->weaponShots[WP_GRENADE_LAUNCHER] ) : 0,
					st->weaponShots[WP_LIGHTNING] > 0 ? ( 100 * st->weaponHits[WP_LIGHTNING] / st->weaponShots[WP_LIGHTNING] ) : 0,
					st->weaponShots[WP_ROCKET_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_ROCKET_LAUNCHER] / st->weaponShots[WP_ROCKET_LAUNCHER] ) : 0,
					st->weaponShots[WP_PLASMAGUN] > 0 ? ( 100 * st->weaponHits[WP_PLASMAGUN] / st->weaponShots[WP_PLASMAGUN] ) : 0,
					st->weaponShots[WP_RAILGUN] > 0 ? ( 100 * st->weaponHits[WP_RAILGUN] / st->weaponShots[WP_RAILGUN] ) : 0,
					st->weaponShots[WP_NAILGUN] > 0 ? ( 100 * st->weaponHits[WP_NAILGUN] / st->weaponShots[WP_NAILGUN] ) : 0,
					st->damageGiven / 100, st->damageTaken / 100 ) );
			} else {
				trap_SendServerCommand( destNum, va( "print \"^1[ %2i - ^3%-10s ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3%3i ^1-^3  %3i ^1-^3  %3i^1 ]^3 \n\"",
					i, shortName,
					st->weaponShots[WP_MACHINEGUN] > 0 ? ( 100 * st->weaponHits[WP_MACHINEGUN] / st->weaponShots[WP_MACHINEGUN] ) : 0,
					st->weaponShots[WP_SHOTGUN] > 0 ? ( 100 * st->weaponHits[WP_SHOTGUN] / st->weaponShots[WP_SHOTGUN] ) : 0,
					st->weaponShots[WP_GRENADE_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_GRENADE_LAUNCHER] / st->weaponShots[WP_GRENADE_LAUNCHER] ) : 0,
					st->weaponShots[WP_LIGHTNING] > 0 ? ( 100 * st->weaponHits[WP_LIGHTNING] / st->weaponShots[WP_LIGHTNING] ) : 0,
					st->weaponShots[WP_ROCKET_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_ROCKET_LAUNCHER] / st->weaponShots[WP_ROCKET_LAUNCHER] ) : 0,
					st->weaponShots[WP_PLASMAGUN] > 0 ? ( 100 * st->weaponHits[WP_PLASMAGUN] / st->weaponShots[WP_PLASMAGUN] ) : 0,
					st->weaponShots[WP_RAILGUN] > 0 ? ( 100 * st->weaponHits[WP_RAILGUN] / st->weaponShots[WP_RAILGUN] ) : 0,
					st->damageGiven / 100, st->damageTaken / 100 ) );
			}
		} else {
			if ( g_gametype.integer == GT_CCTF ) {
				trap_SendServerCommand( destNum, va( "print \"^1[ %2i - ^7%-10s ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7  %3i ^1-^7  %3i^1 ]^7 \n\"",
					i, shortName,
					st->weaponShots[WP_MACHINEGUN] > 0 ? ( 100 * st->weaponHits[WP_MACHINEGUN] / st->weaponShots[WP_MACHINEGUN] ) : 0,
					st->weaponShots[WP_SHOTGUN] > 0 ? ( 100 * st->weaponHits[WP_SHOTGUN] / st->weaponShots[WP_SHOTGUN] ) : 0,
					st->weaponShots[WP_GRENADE_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_GRENADE_LAUNCHER] / st->weaponShots[WP_GRENADE_LAUNCHER] ) : 0,
					st->weaponShots[WP_LIGHTNING] > 0 ? ( 100 * st->weaponHits[WP_LIGHTNING] / st->weaponShots[WP_LIGHTNING] ) : 0,
					st->weaponShots[WP_ROCKET_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_ROCKET_LAUNCHER] / st->weaponShots[WP_ROCKET_LAUNCHER] ) : 0,
					st->weaponShots[WP_PLASMAGUN] > 0 ? ( 100 * st->weaponHits[WP_PLASMAGUN] / st->weaponShots[WP_PLASMAGUN] ) : 0,
					st->weaponShots[WP_RAILGUN] > 0 ? ( 100 * st->weaponHits[WP_RAILGUN] / st->weaponShots[WP_RAILGUN] ) : 0,
					st->weaponShots[WP_NAILGUN] > 0 ? ( 100 * st->weaponHits[WP_NAILGUN] / st->weaponShots[WP_NAILGUN] ) : 0,
					st->damageGiven / 100, st->damageTaken / 100 ) );
			} else {
				trap_SendServerCommand( destNum, va( "print \"^1[ %2i - ^7%-10s ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7%3i ^1-^7  %3i ^1-^7  %3i^1 ]^7 \n\"",
					i, shortName,
					st->weaponShots[WP_MACHINEGUN] > 0 ? ( 100 * st->weaponHits[WP_MACHINEGUN] / st->weaponShots[WP_MACHINEGUN] ) : 0,
					st->weaponShots[WP_SHOTGUN] > 0 ? ( 100 * st->weaponHits[WP_SHOTGUN] / st->weaponShots[WP_SHOTGUN] ) : 0,
					st->weaponShots[WP_GRENADE_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_GRENADE_LAUNCHER] / st->weaponShots[WP_GRENADE_LAUNCHER] ) : 0,
					st->weaponShots[WP_LIGHTNING] > 0 ? ( 100 * st->weaponHits[WP_LIGHTNING] / st->weaponShots[WP_LIGHTNING] ) : 0,
					st->weaponShots[WP_ROCKET_LAUNCHER] > 0 ? ( 100 * st->weaponHits[WP_ROCKET_LAUNCHER] / st->weaponShots[WP_ROCKET_LAUNCHER] ) : 0,
					st->weaponShots[WP_PLASMAGUN] > 0 ? ( 100 * st->weaponHits[WP_PLASMAGUN] / st->weaponShots[WP_PLASMAGUN] ) : 0,
					st->weaponShots[WP_RAILGUN] > 0 ? ( 100 * st->weaponHits[WP_RAILGUN] / st->weaponShots[WP_RAILGUN] ) : 0,
					st->damageGiven / 100, st->damageTaken / 100 ) );
			}
		}
	}
}

/*
=================
Cmd_Motd_f (fn#716)
=================
*/
static void Cmd_Motd_f( gentity_t *ent ) {
	trap_SendServerCommand( ent - g_entities, va( "motd" ) );
}

/*
=================
Cmd_Players_f (fn#717)
=================
*/
static void Cmd_Players_f( gentity_t *ent ) {
	char	buf[4096];
	int		i;

	memset( buf, 0, sizeof( buf ) );
	trap_SendServerCommand( ent - g_entities, va( "print \"^2[  # - Name            - Nudge -  Rate - Maxpackets - Snaps ]^7\n\"" ) );

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t	*target = &g_entities[i];
		gclient_t	*cl = target->client;
		char		cleanName[64];
		char		shortName[16];
		char		*caret;

		if ( !cl || cl->pers.connected != CON_CONNECTED ) {
			continue;
		}

		strncpy( cleanName, cl->pers.netname, sizeof( cleanName ) );
		cleanName[sizeof( cleanName ) - 1] = '\0';
		Q_CleanStr( cleanName );
		while ( ( caret = strstr( cleanName, "^" ) ) != NULL ) {
			*caret = ' ';
		}
		strncpy( shortName, cleanName, 15 );
		shortName[15] = '\0';

		if ( target == ent ) {
			trap_SendServerCommand( ent - g_entities, va( "print \"^2[ ^3%2d ^2- ^3%-15s ^2- ^3%5d ^2- ^3%5d ^2-      ^3%5d ^2- ^3%5d ^2]^3\n\"",
				i, shortName, cl->pers.echoNudge, cl->pers.echoRate, cl->pers.echoPackets, cl->pers.echoSnaps ) );
		} else if ( cl->admin ) {
			trap_SendServerCommand( ent - g_entities, va( "print \"^2[ ^5%2d ^2- ^5%-15s ^2- ^5%5d ^2- ^5%5d ^2-      ^5%5d ^2- ^5%5d ^2]^5\n\"",
				i, shortName, cl->pers.echoNudge, cl->pers.echoRate, cl->pers.echoPackets, cl->pers.echoSnaps ) );
		} else {
			trap_SendServerCommand( ent - g_entities, va( "print \"^2[ ^7%2d ^2- ^7%-15s ^2- ^7%5d ^2- ^7%5d ^2-      ^7%5d ^2- ^7%5d ^2]^7\n\"",
				i, shortName, cl->pers.echoNudge, cl->pers.echoRate, cl->pers.echoPackets, cl->pers.echoSnaps ) );
		}
	}

	trap_SendServerCommand( ent - g_entities, va( "print \"^2[ ^5Admin(cyan)^7, ^3You(yellow)^7, Peons(white) ^2]^7\n\"" ) );
}

/*
=================
Cmd_AdminClients_f (fn#718)
=================
*/
static void Cmd_AdminClients_f( int clientNum ) {
	char	buf[1024];
	int		len;
	int		i;

	memset( buf, 0, sizeof( buf ) );
	len = Q_sprintf( buf, "^7Clients status:\n" );

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t	*target = &g_entities[i];
		char		ipBuf[32];

		if ( !target->inuse || !target->client ) {
			continue;
		}
		trap_Cvar_VariableStringBuffer( va( "ip%i", i ), ipBuf, sizeof( ipBuf ) );
		len += Q_sprintf( buf + len, "^7Num=^2%2d^7 : Ip=^2%15s^7 : ^7%s\n",
			i, ipBuf, target->client->pers.netname );

		if ( (int)strlen( buf ) > 900 ) {
			trap_SendServerCommand( clientNum, va( "print \"%s\"", buf ) );
			len = 0;
			memset( buf, 0, sizeof( buf ) );
		}
	}

	if ( len ) {
		trap_SendServerCommand( clientNum, va( "print \"%s\"", buf ) );
	}
}

/*
=================
G_ToggleMatchMode (fn#719)
=================
*/
void G_ToggleMatchMode( void ) {
	if ( g_matchMode.integer ) {
		trap_SendConsoleCommand( EXEC_APPEND, "set g_matchMode 0\n" );
		trap_SetConfigstring( CS_MATCHMODE, "0" );
		trap_SendConsoleCommand( EXEC_APPEND, "set g_lockedTeams 0\n" );
		trap_SetConfigstring( CS_LOCKEDTEAMS, "0" );
		trap_SendConsoleCommand( EXEC_APPEND, "set g_coaching 0\n" );
		trap_SetConfigstring( CS_COACHING, "0" );
		trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
		level.restarted = qtrue;
		trap_SendServerCommand( -1, "print \"^2Admin: Matchmode is now ^1OFF^2.\n\"" );
	} else {
		if ( g_gametype.integer == GT_PORTAL ) {
			return;
		}
		Team_SetAllSpectator();
		trap_SendConsoleCommand( EXEC_APPEND, "set g_matchMode 1\n" );
		trap_SetConfigstring( CS_MATCHMODE, "1" );
		if ( g_warmup.integer < 30 ) {
			trap_SendConsoleCommand( EXEC_APPEND, "set g_warmup 30\n" );
		}
		level.warmupTime = -1;
		trap_SetConfigstring( CS_WARMUP, va( "%i", level.warmupTime ) );
		trap_SendServerCommand( -1, "print \"^2Admin: Matchmode is now ^3ON^2.\n\"" );
		level.lastMatchScoreboardTime = 0;
		level.matchReadyDone = qfalse;
		trap_Cvar_Set( "g_lockedTeams", "0" );
		trap_Cvar_Set( "g_coaching", "0" );
		trap_SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
	}
}

/*
=================
G_ToggleLockTeams (fn#720)
=================
*/
void G_ToggleLockTeams( void ) {
	if ( g_lockedTeams.integer ) {
		trap_Cvar_Set( "g_lockedTeams", "0" );
		trap_SendServerCommand( -1, "print \"^2Admin: Teams are ^3UNLOCKED^2.\n\"" );
		trap_SetConfigstring( CS_LOCKEDTEAMS, "0" );
	} else {
		trap_Cvar_Set( "g_lockedTeams", "1" );
		trap_SendServerCommand( -1, "print \"^2Admin: Teams are ^1LOCKED^2.\n\"" );
		trap_SetConfigstring( CS_LOCKEDTEAMS, "1" );
	}
}

/*
=================
G_ToggleCoaching (fn#721)
=================
*/
void G_ToggleCoaching( void ) {
	if ( !g_coaching.integer ) {
		trap_Cvar_Set( "g_coaching", "1" );
		trap_SetConfigstring( CS_COACHING, "1" );
		trap_SendServerCommand( -1, "print \"^2Admin: Coaching is ^3ALLOWED^2.\n\"" );
	} else {
		trap_Cvar_Set( "g_coaching", "0" );
		trap_SetConfigstring( CS_COACHING, "0" );
		trap_SendServerCommand( -1, "print \"^2Admin: Coaching is ^1NOT ALLOWED^2.\n\"" );
	}
}

/*
=================
Cmd_Admin_f (fn#722)
=================
*/
static void Cmd_Admin_f( gentity_t *ent, int clientNum, char *cmd ) {
	char		arg[512];
	int			val;

	memset( arg, 0, sizeof( arg ) );

	if ( !Q_stricmp( cmd, "adm_matchmode" ) ) {
		G_ToggleMatchMode();
	} else if ( !Q_stricmp( cmd, "adm_lockteams" ) ) {
		if ( !g_matchMode.integer ) {
			trap_SendServerCommand( -1, "print \"^2Admin: Option only available in match mode.\n\"" );
		}
		G_ToggleLockTeams();
	} else if ( !Q_stricmp( cmd, "adm_coaching" ) ) {
		if ( !g_matchMode.integer ) {
			trap_SendServerCommand( -1, "print \"^2Admin: Option only available in match mode.\n\"" );
		}
		G_ToggleCoaching();
	} else if ( !Q_stricmp( cmd, "adm_pause" ) ) {
		if ( !level.paused ) {
			trap_SendServerCommand( -1, "print \"^2Admin: Game is ^3PAUSED^2.\n\"" );
			level.paused = qtrue;
			level.pauseStartTime = level.time;
			trap_SetConfigstring( CS_PAUSED, "1" );
		} else {
			trap_SendServerCommand( -1, "print \"^2Admin: Game is ^3RESUMED^2.\n\"" );
			level.pauseResumeTime = level.time + level.pauseElapsed + 5000;
			trap_SetConfigstring( CS_PAUSED, "2" );
		}
	} else if ( !Q_stricmp( cmd, "adm_capturelimit" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		val = atoi( arg );
		if ( arg[0] ) {
			if ( val >= 0 && val <= 999 ) {
				trap_Cvar_Set( "capturelimit", va( "%d", val ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Capturelimit is %d.\n\"", g_capturelimit.integer ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_timelimit" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		val = atoi( arg );
		if ( arg[0] ) {
			if ( val >= 0 && val <= 999 ) {
				trap_Cvar_Set( "timelimit", va( "%d", val ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Timelimit is %d.\n\"", g_timelimit.integer ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_pointlimit" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		val = atoi( arg );
		if ( arg[0] ) {
			if ( val >= 0 && val <= 999 ) {
				trap_Cvar_Set( "g_pointlimit", va( "%d", val ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Pointlimit is %d.\n\"", g_pointlimit.integer ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_roundlimit" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		val = atoi( arg );
		if ( arg[0] ) {
			if ( val >= 0 && val <= 999 ) {
				trap_Cvar_Set( "g_roundlimit", va( "%d", val ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Roundlimit is %d.\n\"", g_pointlimit.integer ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_fraglimit" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		val = atoi( arg );
		if ( arg[0] ) {
			if ( val >= 0 && val <= 999 ) {
				trap_Cvar_Set( "fraglimit", va( "%d", val ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Fraglimit is %d.\n\"", g_fraglimit.integer ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_status" ) ) {
		Cmd_AdminClients_f( clientNum );
	} else if ( !Q_stricmp( cmd, "adm_kick" ) ) {
		gclient_t *cl;

		trap_Argv( 1, arg, sizeof( arg ) );
		cl = ClientForString( arg );
		if ( cl ) {
			trap_SendConsoleCommand( EXEC_APPEND, va( "kick %s\n", cl->pers.netname ) );
		} else {
			trap_SendConsoleCommand( EXEC_APPEND, va( "kick %s\n", arg ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_clientkick" ) ) {
		int num;

		trap_Argv( 1, arg, sizeof( arg ) );
		num = atoi( arg );
		if ( arg[0] ) {
			if ( num >= 0 && num < level.maxclients ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "clientkick %d\n", num ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Bad value.\n\"" );
			}
		} else {
			Cmd_AdminClients_f( clientNum );
		}
	} else if ( !Q_stricmp( cmd, "adm_ban" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		if ( arg[0] ) {
			gclient_t	*iter, *cl;
			int			i;
			char		ipBuf[32];

			memset( ipBuf, 0, sizeof( ipBuf ) );
			cl = ClientForString( arg );
			if ( cl ) {
				for ( i = 0; i < level.maxclients; i++ ) {
					iter = &level.clients[i];
					if ( iter == cl ) {
						break;
					}
				}
				trap_Cvar_VariableStringBuffer( va( "ip%i", i ), ipBuf, sizeof( ipBuf ) );
				if ( G_IsDigit( ipBuf[0] ) ) {
					trap_SendConsoleCommand( EXEC_APPEND, va( "addip %s\n", ipBuf ) );
					Com_Printf( "%s has been banned.\n", arg );
					trap_SendConsoleCommand( EXEC_APPEND, va( "kick %s\n", cl->pers.netname ) );
				} else {
					trap_SendServerCommand( clientNum, "print \"^2Admin: Client doesnt have valid IP.\n\"" );
				}
			} else {
				trap_SendServerCommand( clientNum, va( "print \"^2Admin: Cant find client %s.\n\"", arg ) );
			}
		} else {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage: adm_ban <client_name>.\n\"" );
		}
	} else if ( !Q_stricmp( cmd, "adm_clientban" ) ) {
		int num;

		trap_Argv( 1, arg, sizeof( arg ) );
		num = atoi( arg );
		if ( arg[0] && num >= 0 && num < level.maxclients ) {
			gclient_t	*iter, *cl;
			int			i;
			char		ipBuf[32];

			memset( ipBuf, 0, sizeof( ipBuf ) );
			cl = &level.clients[num];
			if ( cl ) {
				for ( i = 0; i < level.maxclients; i++ ) {
					iter = &level.clients[i];
					if ( iter == cl ) {
						break;
					}
				}
				trap_Cvar_VariableStringBuffer( va( "ip%i", i ), ipBuf, sizeof( ipBuf ) );
				if ( G_IsDigit( ipBuf[0] ) ) {
					trap_SendConsoleCommand( EXEC_APPEND, va( "addip %s\n", ipBuf ) );
					Com_Printf( "%s has been banned.\n", arg );
					trap_SendConsoleCommand( EXEC_APPEND, va( "clientkick %d\n", num ) );
				} else {
					trap_SendServerCommand( clientNum, "print \"^2Admin: Client doesnt have valid IP.\n\"" );
				}
			} else {
				trap_SendServerCommand( clientNum, va( "print \"^2Admin: Cant find client #%s.\n\"", arg ) );
			}
		} else {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage: adm_clientban <client_num>.\n\"" );
			Cmd_AdminClients_f( clientNum );
		}
	} else if ( !Q_stricmp( cmd, "adm_banip" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		if ( arg[0] ) {
			if ( G_IsDigit( arg[0] ) ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "addip %s\n", arg ) );
				trap_SendServerCommand( clientNum, va( "print \"%s has been banned.\n\"", arg ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Invalid IP.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage: adm_banip <ip>.\n\"" );
		}
	} else if ( !Q_stricmp( cmd, "adm_unbanip" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		if ( arg[0] ) {
			if ( G_IsDigit( arg[0] ) ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "removeip %s\n", arg ) );
				trap_SendServerCommand( clientNum, va( "print \"%s has been unbanned.\n\"", arg ) );
			} else {
				trap_SendServerCommand( clientNum, "print \"^2Admin: Invalid IP.\n\"" );
			}
		} else {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage: adm_unbanip <ip>.\n\"" );
		}
	} else if ( !Q_stricmp( cmd, "adm_banlist" ) ) {
		G_PrintBanList( clientNum );
	} else if ( !Q_stricmp( cmd, "adm_changemap" ) ) {
		trap_Argv( 1, arg, sizeof( arg ) );
		if ( arg[0] ) {
			char nextBuf[MAX_STRING_CHARS];
			if ( g_gametype.integer == GT_PORTAL && p_defaultGametype.integer >= 0 ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "g_gametype %i\n", p_defaultGametype.integer ) );
			}
			trap_Cvar_VariableStringBuffer( "nextmap", nextBuf, sizeof( nextBuf ) );
			if ( nextBuf[0] ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "map %s; set nextmap \"%s\"\n", arg, nextBuf ) );
			} else if ( g_gametype.integer == GT_PORTAL && p_enablePortal.integer == 2 ) {
				trap_SendConsoleCommand( EXEC_APPEND, va( "map %s; set nextmap vstr gotoportal\n", arg ) );
			} else {
				trap_SendConsoleCommand( EXEC_APPEND, va( "map %s\n", arg ) );
			}
		} else {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage: adm_changemap <mapname>.\n\"" );
		}
	} else if ( !Q_stricmp( cmd, "adm_restart" ) ) {
		trap_SendConsoleCommand( EXEC_APPEND, va( "map_restart 0\n", arg ) );
		level.restarted = qtrue;
	} else if ( !Q_stricmp( cmd, "adm_ready" ) ) {
		int i;
		for ( i = 0; i < level.maxclients; i++ ) {
			if ( g_entities[i].client != NULL ) {
				g_entities[i].client->ready = qtrue;
			}
		}
	} else if ( !Q_stricmp( cmd, "adm_forceteam" ) ) {
		int		num;
		char	teamArg[8];

		if ( trap_Argc() != 3 ) {
			trap_SendServerCommand( clientNum, "print \"^2Admin: Usage:adm_forceteam <clientnum> <team>\n\"" );
			return;
		}
		trap_Argv( 1, teamArg, sizeof( teamArg ) );
		num = atoi( teamArg );
		if ( num >= 0 && num < MAX_CLIENTS && g_entities[num].client != NULL ) {
			trap_Argv( 2, teamArg, sizeof( teamArg ) );
			SetTeam( &g_entities[num], teamArg );
		} else {
			trap_SendServerCommand( clientNum, va( "print \"^2Admin: Cant find client %d\n\"", num ) );
		}
	} else if ( !Q_stricmp( cmd, "adm_screenshot" ) ) {
		trap_SendServerCommand( -1, "screenshot \"1\"" );
	} else {
		if ( !Q_stricmp( cmd, "adm_gotoportal" ) ) {
			if ( !p_enablePortal.integer ) {
				trap_SendServerCommand( clientNum, "print \"^2Admin: The portal is not enabled on this server.\n\"" );
				return;
			}
			trap_SendConsoleCommand( EXEC_APPEND, "vstr gotoportal;\n" );
		}
		if ( !Q_stricmp( cmd, "adm_gametype" ) ) {
			trap_Argv( 1, arg, sizeof( arg ) );
			val = atoi( arg );
			if ( arg[0] ) {
				if ( val >= GT_FFA && val != GT_SINGLE_PLAYER && val < GT_MAX_GAME_TYPE ) {
					trap_SendConsoleCommand( EXEC_APPEND, va( "g_gametype %d;map_restart 0;\n", val ) );
				} else {
					trap_SendServerCommand( clientNum, "print \"^2Admin: Bad gametype.\n\"" );
				}
			} else {
				trap_SendServerCommand( clientNum, va( "print \"^2Admin: g_gametype is %d.\n\"", g_gametype.integer ) );
			}
		} else {
			trap_SendServerCommand( clientNum, va( "print \"unknown admin cmd %s\n\"", cmd ) );
		}
	}
}

/*
=================
Cmd_Ready_f (fn#723)
=================
*/
static void Cmd_Ready_f( gentity_t *ent, int state ) {
	if ( state == 1 ) {
		ent->client->ready = qtrue;
	}
	if ( state == 0 ) {
		ent->client->ready = qfalse;
	}
	if ( state == -1 ) {
	}
}

/*
=================
G_SetupCoach (fn#724)
=================
*/
void G_SetupCoach( gentity_t *ent, int team ) {
	int clientNum = ent - g_entities;

	if ( !g_matchMode.integer ) {
		trap_SendServerCommand( clientNum, "print \"You can only spectate a team while in matchmode\n\"" );
		return;
	}
	if ( g_lockedTeams.integer ) {
		trap_SendServerCommand( clientNum, "print \"You can only switch spec mode while teams are unlocked\n\"" );
		return;
	}
	if ( ent->client->sess.sessionTeam != TEAM_SPECTATOR ) {
		trap_SendServerCommand( clientNum, "print \"You can only spectate a team if you're a spectator\n\"" );
		return;
	}
	if ( team < 0 || team > 2 ) {
		return;
	}

	ent->client->sess.coachTeam = team;
	ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
	ent->client->sess.spectatorClient = 0;
	ent->lastFollowClient = -1;
	Cmd_FollowCycle_f( ent, 1 );

	if ( team == TEAM_RED || team == TEAM_BLUE ) {
		trap_SendServerCommand( -1, va( "print \"%s ^7is now spectating the %s team\n\"",
			ent->client->pers.netname, ( team == TEAM_RED ) ? "^1RED^7" : "^4BLUE^7" ) );
	} else {
		trap_SendServerCommand( -1, va( "print \"%s ^7is not spectating a team anymore\n\"",
			ent->client->pers.netname ) );
	}
}

/*
=================
G_CheckFlood (fn#725)
=================
*/
static qboolean G_CheckFlood( gentity_t *ent, int type ) {
	floodProtect_t	*fp;
	int				interval;
	int				maxCount;

	if ( !g_safeFloodProtect.integer ) {
		return qfalse;
	}

	switch ( type ) {
	case 0:
		fp = &ent->cmdFlood;
		interval = 500;
		maxCount = 3;
		break;
	case 1:
		fp = &ent->sayFlood;
		interval = 500;
		maxCount = 3;
		break;
	case 2:
		fp = &ent->cmdFlood;
		interval = 5000;
		maxCount = 1;
		break;
	default:
		return qfalse;
	}

	if ( level.paused ) {
		return qfalse;
	}

	if ( fp->time > level.time ) {
		fp->time += 100;
		return qtrue;
	}

	if ( level.time - fp->time < interval ) {
		if ( fp->count > maxCount ) {
			fp->time = level.time + 2000;
			fp->count = 0;
			fp->warnings++;
			return qtrue;
		}
		fp->time = level.time;
		fp->count++;
		return qfalse;
	}

	fp->time = level.time;
	fp->count = 1;
	return qfalse;
}

/*
=================
ClientCommand (fn#726)
=================
*/
void ClientCommand( int clientNum ) {
	gentity_t	*ent;
	char		cmd[MAX_TOKEN_CHARS];

	ent = g_entities + clientNum;
	if ( !ent->client || ent->client->pers.connected != CON_CONNECTED ) {
		return;
	}

	trap_Argv( 0, cmd, sizeof( cmd ) );

	if ( !Q_strncmp( cmd, "adm_", 4 ) ) {
		if ( G_CheckFlood( ent, 0 ) ) {
			return;
		}
		if ( !ent->client->admin ) {
			trap_SendServerCommand( clientNum, va( "print \"^3Wrong admin password.\n\"", cmd ) );
			return;
		}
		Cmd_Admin_f( ent, clientNum, cmd );
		return;
	}

	if ( Q_stricmp( cmd, "say" ) == 0 ) {
		if ( G_CheckFlood( ent, 1 ) ) {
			return;
		}
		Cmd_Say_f( ent, SAY_ALL, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "say_team" ) == 0 ) {
		if ( G_CheckFlood( ent, 1 ) ) {
			return;
		}
		Cmd_Say_f( ent, SAY_TEAM, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "say_teamnl" ) == 0 ) {
		if ( G_CheckFlood( ent, 1 ) ) {
			return;
		}
		Cmd_Say_f( ent, SAY_TEAMNL, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "tell" ) == 0 ) {
		if ( G_CheckFlood( ent, 1 ) ) {
			return;
		}
		Cmd_Tell_f( ent );
		return;
	}
	if ( Q_stricmp( cmd, "vsay" ) == 0 ) {
		if ( G_CheckFlood( ent, 2 ) ) {
			return;
		}
		Cmd_Voice_f( ent, SAY_ALL, qfalse, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "vsay_team" ) == 0 ) {
		if ( G_CheckFlood( ent, 2 ) ) {
			return;
		}
		Cmd_Voice_f( ent, SAY_TEAM, qfalse, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "vsay_teamnl" ) == 0 ) {
		if ( G_CheckFlood( ent, 2 ) ) {
			return;
		}
		Cmd_Voice_f( ent, SAY_TEAMNL, qfalse, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "vtell" ) == 0 ) {
		if ( G_CheckFlood( ent, 2 ) ) {
			return;
		}
		Cmd_VoiceTell_f( ent, qfalse );
		return;
	}
	if ( Q_stricmp( cmd, "score" ) == 0 ) {
		Cmd_Score_f( ent );
		G_SendScoreStats( ent );
		return;
	}
	if ( Q_stricmp( cmd, "stats" ) == 0 ) {
		char arg[16];

		memset( arg, 0, sizeof( arg ) );
		if ( G_CheckFlood( ent, 0 ) ) {
			return;
		}
		trap_Argv( 1, arg, sizeof( arg ) );
		if ( !strcmp( arg, "-precise" ) ) {
			if ( trap_Argc() > 2 ) {
				trap_Argv( 2, arg, sizeof( arg ) );
				G_SendPreciseStats( ent, atoi( arg ) );
			} else {
				trap_SendServerCommand( ent - g_entities, "print \"You need to specify a clientnumber after -precise\n\"" );
			}
		} else {
			G_SendStatsTable( ent, qfalse );
		}
		return;
	}
	if ( Q_stricmp( cmd, "players" ) == 0 ) {
		Cmd_Players_f( ent );
	}

	// ignore all other commands when at intermission
	if ( level.intermissiontime ) {
		return;
	}

	if ( level.paused ) {
		if ( Q_stricmp( cmd, "team" ) != 0 &&
			 Q_stricmp( cmd, "specred" ) != 0 &&
			 Q_stricmp( cmd, "specblue" ) != 0 &&
			 Q_stricmp( cmd, "specnone" ) != 0 ) {
			return;
		}
	}

	if ( G_CheckFlood( ent, 0 ) ) {
		return;
	}

	if ( Q_stricmp( cmd, "give" ) == 0 ) {
		Cmd_Give_f( ent );
	} else if ( Q_stricmp( cmd, "god" ) == 0 ) {
		Cmd_God_f( ent );
	} else if ( Q_stricmp( cmd, "notarget" ) == 0 ) {
		Cmd_Notarget_f( ent );
	} else if ( Q_stricmp( cmd, "noclip" ) == 0 ) {
		Cmd_Noclip_f( ent );
	} else if ( Q_stricmp( cmd, "kill" ) == 0 ) {
		Cmd_Kill_f( ent );
	} else if ( Q_stricmp( cmd, "teamtask" ) == 0 ) {
		Cmd_TeamTask_f( ent );
	} else if ( Q_stricmp( cmd, "levelshot" ) == 0 ) {
		Cmd_LevelShot_f( ent );
	} else if ( Q_stricmp( cmd, "follow" ) == 0 ) {
		if ( g_gametype.integer != GT_CTFS && g_gametype.integer != GT_ARENA &&
			!( g_matchMode.integer && ent->client->sess.coachTeam ) ) {
			Cmd_Follow_f( ent, -1 );
		}
	} else if ( Q_stricmp( cmd, "follownext" ) == 0 ) {
		Cmd_FollowCycle_f( ent, 1 );
	} else if ( Q_stricmp( cmd, "followprev" ) == 0 ) {
		Cmd_FollowCycle_f( ent, -1 );
	} else if ( Q_stricmp( cmd, "team" ) == 0 ) {
		Cmd_Team_f( ent );
	} else if ( Q_stricmp( cmd, "where" ) == 0 ) {
		Cmd_Where_f( ent );
	} else if ( Q_stricmp( cmd, "callvote" ) == 0 ) {
		Cmd_CallVote_f( ent );
	} else if ( Q_stricmp( cmd, "vote" ) == 0 ) {
		Cmd_Vote_f( ent );
	} else if ( Q_stricmp( cmd, "callteamvote" ) == 0 ) {
		Cmd_CallTeamVote_f( ent );
	} else if ( Q_stricmp( cmd, "teamvote" ) == 0 ) {
		Cmd_TeamVote_f( ent );
	} else if ( Q_stricmp( cmd, "gc" ) == 0 ) {
		Cmd_GameCommand_f( ent );
	} else if ( Q_stricmp( cmd, "setviewpos" ) == 0 ) {
		Cmd_SetViewpos_f( ent );
	} else if ( Q_stricmp( cmd, "stats" ) == 0 ) {
		Cmd_Stats_f( ent );
	} else if ( Q_stricmp( cmd, "drop" ) == 0 && ( g_gametype.integer == GT_CCTF || level.isLithium ) ) {
		Cmd_Drop_f( ent );
	} else if ( Q_stricmp( cmd, "motd" ) == 0 ) {
		Cmd_Motd_f( ent );
	} else if ( Q_stricmp( cmd, "listmacros" ) == 0 ) {
		Cmd_ListMacros_f( ent );
	} else if ( Q_stricmp( cmd, "stopfollowing" ) == 0 ) {
		if ( !( g_matchMode.integer && ent->client->sess.coachTeam ) &&
			( ( g_gametype.integer != GT_CTFS && g_gametype.integer != GT_ARENA ) ||
			  ent->client->sess.realTeam == TEAM_SPECTATOR ) ) {
			StopFollowing( ent );
			ent->lastFollowClient = -1;
		}
	} else if ( Q_stricmp( cmd, "ready" ) == 0 ) {
		Cmd_Ready_f( ent, 1 );
	} else if ( Q_stricmp( cmd, "notready" ) == 0 ) {
		Cmd_Ready_f( ent, 0 );
	} else if ( Q_stricmp( cmd, "teamready" ) == 0 ) {
		Cmd_Ready_f( ent, -1 );
	} else if ( Q_stricmp( cmd, "specred" ) == 0 ) {
		G_SetupCoach( ent, TEAM_RED );
	} else if ( Q_stricmp( cmd, "specblue" ) == 0 ) {
		G_SetupCoach( ent, TEAM_BLUE );
	} else if ( Q_stricmp( cmd, "specnone" ) == 0 ) {
		G_SetupCoach( ent, 0 );
	} else {
		trap_SendServerCommand( clientNum, va( "print \"unknown cmd %s\n\"", cmd ) );
	}
}
