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
===========================================================================
Threewave Chat Macros (fn#653..fn#673)
===========================================================================
*/

typedef struct {
	char	key;
	int		teamOnly;
	char	desc[1024];
} macroEntry_t;

static macroEntry_t macroTable[64];
static char *macroBufEnd;

void Cmd_ListMacros_f( gentity_t *ent ) {
	int		i = 0;
	char	teamTag[1024];
	char	allTag[1024];
	char	*tag;

	strcpy( teamTag, va( "%s[team only]%s", "^3", "^7" ) );
	strcpy( allTag, va( "%s[all games]%s", "^3", "^7" ) );
	trap_SendServerCommand( g_entities - ent, va( "print \"Macro Gametype       Description\n\"" ) );

	for ( ; macroTable[i].key != '\0'; i++ ) {
		G_Printf( "loop: %i\n", i );
		if ( macroTable[i].teamOnly ) {
			tag = teamTag;
		} else {
			tag = allTag;
		}
		trap_SendServerCommand( g_entities - ent, va( "print \"$%c    %s    %s%s%s\n\"",
			tolower( macroTable[i].key ), tag, "^2", macroTable[i].desc, "^7" ) );
	}
}

static char *G_MacroAppend( const char *src, char *dst ) {
	const char *p = src;

	while ( *p ) {
		if ( dst == macroBufEnd ) {
			return dst;
		}
		*dst = *p;
		p++, dst++;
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
	if ( !ent->client->ps.stats[STAT_ARMOR] )
		return G_MacroAppend( "no armor", dst );
	if ( g_gametype.integer == GT_CCTF || level.isLithium ) {
		char armorType[150];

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
	int		count;
	int		printed;
	int		first = 1;
	gitem_t	*it;

	for ( i = 1, count = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) && i != WP_GAUNTLET && i != WP_GRAPPLING_HOOK ) {
			count++;
		}
	}

	for ( i = 1, printed = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) {
			if ( count == printed && count > 0 )
				dst = G_MacroAppend( " and ", dst );
			else if ( !first )
				dst = G_MacroAppend( ", ", dst );
			it = BG_FindItemForWeapon( (weapon_t)i );
			dst = G_MacroAppend( va( it->pickup_name ), dst );
			first = 0;
			printed++;
		}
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
	if ( ent->client->ps.ammo[weapon] < 0 )
		return G_MacroAppend( va( "Endless %s", it->pickup_name ), dst );
	return G_MacroAppend( va( "%d %s", ent->client->ps.ammo[weapon], it->pickup_name ), dst );
}

static char *G_MacroAllAmmo( char *dst, gentity_t *ent ) {
	int i;
	int count;
	int printed;
	int first = 1;

	for ( i = 1, count = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( ( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) && i != WP_GAUNTLET && i != WP_GRAPPLING_HOOK ) {
			count++;
		}
	}

	for ( i = 1, printed = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( i == WP_GAUNTLET || i == WP_GRAPPLING_HOOK ) {
			continue;
		}
		if ( !( ent->client->ps.stats[STAT_WEAPONS] & ( 1 << i ) ) ) {
			continue;
		}
		if ( count - 1 == printed && count > 1 )
			dst = G_MacroAppend( " and ", dst );
		else if ( !first )
			dst = G_MacroAppend( ", ", dst );
		dst = G_MacroWeaponAmmo( dst, ent, i );
		first = 0;
		printed++;
	}
	return dst;
}

static char *G_MacroCurrentRune( char *dst, gentity_t *ent, const char *noun ) {
	if ( g_gametype.integer != GT_CCTF && !level.isLithium )
		return dst;
	if ( ent->client->ps.powerups[PW_STRENGTH] > 0 )
		return G_MacroAppend( va( "the Strength %s", noun ), dst );
	if ( ent->client->ps.powerups[PW_HASTE_RUNE] > 0 )
		return G_MacroAppend( va( "the Haste %s", noun ), dst );
	if ( ent->client->ps.powerups[PW_REGEN_RUNE] > 0 )
		return G_MacroAppend( va( "the Regeneration %s", noun ), dst );
	if ( ent->client->ps.powerups[PW_RESISTANCE] > 0 )
		return G_MacroAppend( va( "the Resistance %s", noun ), dst );
	if ( ent->client->ps.powerups[PW_VAMPIRE] > 0 )
		return G_MacroAppend( va( "the Vampire %s", noun ), dst );
	if ( ent->client->ps.powerups[PW_GRAPPLE_RUNE] > 0 )
		return G_MacroAppend( va( "the Grapple %s", noun ), dst );
	return G_MacroAppend( va( "no %s", noun ), dst );
}

static char *G_MacroLocation( char *dst, gentity_t *ent ) {
	char loc[128];

	memset( loc, 0, sizeof( loc ) );
	if ( Team_GetLocationMsg( ent, loc, sizeof( loc ) ) )
		return G_MacroAppend( loc, dst );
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
		if ( !g_entities[i].item )
			continue;
		if ( g_entities[i].inuse && !( g_entities[i].flags & FL_DROPPED_ITEM ) ) {
			if ( Q_strncmp( g_entities[i].classname, "weapon_", 7 ) == 0 ||
				 Q_strncmp( g_entities[i].classname, "holdable_", 9 ) == 0 ||
				 strcmp( g_entities[i].classname, "item_health_mega" ) == 0 ||
				 strcmp( g_entities[i].classname, "item_armor_body" ) == 0 ||
				 strcmp( g_entities[i].classname, "item_quad" ) == 0 ||
				 strcmp( g_entities[i].classname, "item_invis" ) == 0 ||
				 strcmp( g_entities[i].classname, "item_flight" ) == 0 ||
				 strcmp( g_entities[i].classname, "item_rebreather" ) == 0 ||
				 strcmp( g_entities[i].classname, "team_CTF_redflag" ) == 0 ||
				 strcmp( g_entities[i].classname, "team_CTF_blueflag" ) == 0 ) {
				trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, g_entities[i].r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
				if ( tr.fraction != 1.0f ) {
					if ( foundVis )
						continue;
				}
				if ( tr.fraction != 1.0f && !foundVis ) {
					dist = Distance( ent->r.currentOrigin, g_entities[i].r.currentOrigin );
				} else {
					if ( !foundVis ) {
						foundVis = 1;
						best.dist = 1000000.0f;
					}
					dist = Distance( ent->r.currentOrigin, g_entities[i].r.currentOrigin );
				}
				if ( best.dist > dist ) {
					best.dist = dist;
					best.ent = &g_entities[i];
				}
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
	int			runes[6] = { PW_STRENGTH, PW_RESISTANCE, PW_HASTE_RUNE, PW_REGEN_RUNE, PW_VAMPIRE, PW_GRAPPLE_RUNE };
	struct {
		float		dist;
		gentity_t	*ent;
	} best = { 1000000.0f, NULL };
	trace_t		tr;
	float		dist;

	if ( g_gametype.integer != GT_CCTF && !level.isLithium )
		return G_MacroAppend( "No rune", dst );

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		if ( !g_entities[i].item ) {
			continue;
		} else if ( g_entities[i].item->giTag == runes[0] ||
			 g_entities[i].item->giTag == runes[1] ||
			 g_entities[i].item->giTag == runes[2] ||
			 g_entities[i].item->giTag == runes[3] ||
			 g_entities[i].item->giTag == runes[4] ||
			 g_entities[i].item->giTag == runes[5] ) {
			trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, g_entities[i].r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
			if ( tr.fraction == 1.0f ) {
				dist = Distance( ent->r.currentOrigin, g_entities[i].r.currentOrigin );
				if ( dist < best.dist ) {
					best.dist = dist;
					best.ent = &g_entities[i];
				}
			}
		}
	}

	if ( !best.ent ) {
		return G_MacroAppend( "No rune", dst );
	}
	return G_MacroAppend( best.ent->item->pickup_name, dst );
}

static char *G_MacroNearestItem( char *dst, gentity_t *ent ) {
	int			i;
	int			types[6] = { IT_ARMOR, IT_HEALTH, IT_AMMO, IT_WEAPON, IT_HOLDABLE, IT_POWERUP };
	struct {
		float		dist;
		gentity_t	*ent;
	} best = { 1000000.0f, NULL };
	trace_t		tr;
	float		dist;

	if ( g_gametype.integer == GT_CTFS )
		return G_MacroAppend( "No item", dst );

	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		if ( !g_entities[i].item ) {
			continue;
		}
		if ( ( g_entities[i].item->giType == types[0] && g_entities[i].item->quantity > 5 ) ||
			 ( g_entities[i].item->giType == types[1] && g_entities[i].item->quantity > 25 ) ||
			 g_entities[i].item->giType == types[2] ||
			 g_entities[i].item->giType == types[3] ||
			 g_entities[i].item->giType == types[4] ||
			 g_entities[i].item->giType == types[5] ) {
			if ( !( g_entities[i].s.eFlags & EF_NODRAW ) ) {
				trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, g_entities[i].r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
				if ( tr.fraction == 1.0f ) {
					dist = Distance( ent->r.currentOrigin, g_entities[i].r.currentOrigin );
					if ( dist < best.dist ) {
						best.dist = dist;
						best.ent = &g_entities[i];
					}
				}
			}
		}
	}

	if ( !best.ent ) {
		return G_MacroAppend( "No item", dst );
	}
	return G_MacroAppend( best.ent->item->pickup_name, dst );
}

static char *G_MacroNearestPlayer( char *dst, gentity_t *ent, int filterTeam ) {
	int			i;
	struct {
		float		dist;
		gentity_t	*ent;
	} best = { 1000000.0f, NULL };
	trace_t		tr;
	float		dist;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		if ( !g_entities[i].client ) {
			continue;
		}
		if ( g_entities[i].client->pers.connected == CON_CONNECTED &&
			 g_entities[i].client->ps.pm_type == PM_NORMAL &&
			 ent->client != g_entities[i].client ) {
			if ( ( filterTeam && filterTeam == g_entities[i].client->sess.sessionTeam ) || !filterTeam ) {
				trap_Trace( &tr, ent->r.currentOrigin, NULL, NULL, g_entities[i].r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID );
				if ( tr.fraction == 1.0f ) {
					dist = Distance( ent->r.currentOrigin, g_entities[i].r.currentOrigin );
					if ( dist < best.dist ) {
						best.dist = dist;
						best.ent = &g_entities[i];
					}
				}
			}
		}
	}

	if ( !best.ent )
		return G_MacroAppend( "nobody", dst );
	return G_MacroAppend( best.ent->client->pers.netname, dst );
}

static char *G_MacroLastAttacker( char *dst, gentity_t *ent ) {
	gclient_t *cl;

	if ( ent->client->lasthurt_client > MAX_CLIENTS )
		return G_MacroAppend( "nobody", dst );

	cl = g_entities[ent->client->lasthurt_client].client;
	if ( cl == ent->client )
		return G_MacroAppend( "nobody", dst );

	return ( dst = G_MacroAppend( g_entities[ent->client->lasthurt_client].client->pers.netname, dst ) );
}

static char *G_MacroLastKiller( char *dst, gentity_t *ent ) {
	if ( !ent->enemy || !ent->enemy->client )
		return G_MacroAppend( "nobody", dst );
	return G_MacroAppend( ent->enemy->client->pers.netname, dst );
}

static char *G_MacroLastDamaged( char *dst, gentity_t *ent ) {
	gclient_t	*cl;

	if ( ent->lastHurtTime > MAX_CLIENTS || ent->lastHurtTime < 0 )
		return G_MacroAppend( "nobody", dst );

	cl = g_entities[ent->lastHurtTime].client;
	if ( cl == ent->client )
		return G_MacroAppend( "nobody", dst );

	return ( dst = G_MacroAppend( g_entities[ent->lastHurtTime].client->pers.netname, dst ) );
}

static char *G_MacroLastKilled( char *dst, gentity_t *ent ) {
	gclient_t	*cl;

	if ( ent->client->lastkilled_client > MAX_CLIENTS || ent->client->lastkilled_client < 0 )
		return G_MacroAppend( "nobody", dst );

	cl = g_entities[ent->client->lastkilled_client].client;
	if ( cl == ent->client )
		return G_MacroAppend( "nobody", dst );

	return ( dst = G_MacroAppend( g_entities[ent->client->lastkilled_client].client->pers.netname, dst ) );
}

static char *G_MacroTeamColor( char *dst, gentity_t *ent, qboolean ownTeam ) {
	char	red[4] = "red";
	char	blue[8] = "blue";
	int		team;

	if ( g_gametype.integer == GT_CTFS ) {
		team = ent->client->sess.realTeam;
	} else {
		team = ent->client->sess.sessionTeam;
	}

	if ( ownTeam ) {
		if ( team == TEAM_RED ) return G_MacroAppend( red, dst );
		if ( team == TEAM_BLUE ) return G_MacroAppend( blue, dst );
	} else {
		if ( team == TEAM_RED ) return G_MacroAppend( blue, dst );
		if ( team == TEAM_BLUE ) return G_MacroAppend( red, dst );
	}
	return G_MacroAppend( "none", dst );
}

static qboolean G_MacroIsValid( char key ) {
	int i = 0;
	int gt = g_gametype.integer;

	if ( gt == GT_PORTAL ) {
		gt = GT_FFA;
	}

	for ( ; macroTable[i].key != '\0'; i++ ) {
		if ( macroTable[i].key == key ) {
			if ( macroTable[i].teamOnly && gt >= GT_TEAM ) {
				return qtrue;
			}
			if ( !macroTable[i].teamOnly ) {
				return qtrue;
			}
		}
	}
	return qfalse;
}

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

void G_ExpandMacros( char *dst, int maxLen, const char *src, gentity_t *ent ) {
	char		*out = dst;
	const char	*in = src;

	if ( !strstr( src, "$" ) || ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		strcpy( dst, src );
		return;
	}

	G_InitMacroTable();
	macroBufEnd = ( maxLen - 1 ) + dst;

	while ( *in ) {
		int advance = 1;
		char key;
		gitem_t *it;

		if ( *in != '$' ) {
			*out = *in;
			if ( out != macroBufEnd ) {
				out++;
				in++;
				continue;
			}
			break;
		}

		in++;
		key = *in;
		key = toupper( key );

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
					break;
				}
				it = BG_FindItemForWeapon( (weapon_t)ent->client->ps.weapon );
				if ( !it )
					advance = 0;
				else
					out = G_MacroAppend( it->pickup_name, out );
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
				if ( !ent->client->ps.stats[STAT_HOLDABLE_ITEM] )
					out = G_MacroAppend( "No Holdable", out );
				else {
					it = &bg_itemlist[ent->client->ps.stats[STAT_HOLDABLE_ITEM]];
					out = G_MacroAppend( va( "%s", it->pickup_name ), out );
				}
				break;
			case 'L':
				out = G_MacroLocation( out, ent );
				break;
			case 'O':
				if ( g_gametype.integer == GT_CTFS || g_gametype.integer == GT_ARENA )
					out = G_MacroAppend( "nothing", out );
				else
					out = G_MacroQ2Location( out, ent );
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
				if ( ent->client->sess.sessionTeam == TEAM_RED )
					out = G_MacroNearestPlayer( out, ent, TEAM_BLUE );
				else if ( ent->client->sess.sessionTeam == TEAM_BLUE )
					out = G_MacroNearestPlayer( out, ent, TEAM_RED );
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
