# Reconstruction Manifest

Scope: `src/` vs `ref/SourceCode/Quake-III-Arena/src` with ThreewaveQ3A v1.7 QVM ground truth (`ref/QVM/ThreewaveQ3/{qagame,cgame,ui}.qvm`).

## Build & Parity Status
All three QVM modules build cleanly via `lcc` + `q3asm` with zero warnings/errors and 100% cvar parity against retail ThreewaveQ3A v1.7:

| Module | Retail QVM Size | Built QVM Size | Instructions (Built / Retail) | Cvars (Retail / Built / Diffs) | Compiled `.lit` Strings (Matched / Retail) |
| --- | ---: | ---: | --- | --- | --- |
| `qagame` | 717,404 B | 697,100 B | 211,774 / 217,747 (97.26%) | 173 / 173 (0 diffs) | 1,942 / 1,957 (99.23%) |
| `cgame` | 461,312 B | 447,288 B | 132,794 / 137,810 (96.36%) | 132 / 132 (0 diffs) | 1,836 / 1,839 (99.84%) |
| `ui` | 538,684 B | 528,408 B | 148,709 / 151,648 (98.06%) | 228 / 228 (0 diffs) | 2,443 / 2,447 (99.84%) |
| **Total** | **1,717,400 B** | **1,672,796 B** | **493,277 / 507,205 (97.25%)** | **533 / 533 (0 diffs)** | **6,221 / 6,243 (99.65%)** |

*(Additional structural parity: `bg_itemlist` 49/49 exact field-for-field match and **0 extra `.lit` strings** across all 3 modules; `qagame` builds with 0 warnings/errors, full-module scrutiny resolved across all 1,033 retail functions (including 27/27 Q3 1.27g `BotRecordNodeSwitch`/`AIEnter_*`/`AINode_*` functions opcode-exact), `.data` within -416 B (`18,244` vs `18,660` B) including exact `acosTable[1025]`, `trap_SetConfigstring` 96/96 exact, `trap_AAS_AlternativeRouteGoals` 4/4 exact, 0 unused cvars, full unguarded `GT_1FCTF` + `GT_CTFS` + `GT_ARENA` Bot AI; `cgame` console `commands[]` 36/36 exact match, `.lit` within +4 B (`34,364` vs `34,360` B), BSS within -2,908 B (`6,741,480` vs `6,744,388` B), and full-module scrutiny resolved across all 597 retail functions; `ui` `.data` within -28 B (`24,492` vs `24,520` B), `.lit` within -64 B (`48,460` vs `48,524` B), BSS within -3,380 B (`1,568,748` vs `1,572,128` B), exact `playerInfo_t` (1,124 B) & `model_t` (2,108 B) layouts with 76/110 exact opcode/constant matches across the 3D player model menus, full-module UI scrutiny resolved across all 1,044 retail functions, and 0 missing runtime `.lit` strings. Remaining compiled `.lit` deltas are exclusively dead/unreachable retail code (`fn#14`, `fn#36..38` portal shader remap helpers, `fn#673`, `fn#704` in `qagame`, unreachable `scripts/%s.vc` and unindexed radio page 6 `'Drop'` label in `cgame`, unused `{"DM","Team","Enemy"}` table in `ui`) and Q3A 1.27g `bg_lib.c` (`\x01`).)*

## Reconstructed ThreewaveQ3A Modules & Features

### Shared (`bg_*`, `q_*`)
- `src/bg_public.h`, `src/bg_misc.c`, `src/bg_pmove.c`, `src/q_shared.h`, `src/q_shared.c`, `src/q_math.c`, `src/surfaceflags.h`:
  - Expanded gametype enum (`GT_PORTAL=8`, `GT_CTFS=9`, `GT_CCTF=10`, `GT_ARENA=11`), Threewave CTF/CTFS/CCTF/Portal configstring layout (`CS_PLAYERS=616`), `BG_ConfigStringName`, Threewave weapon/rune/flag item definitions, and shared pmove/weapon/animation parity.

### QAGAME (`src/g_*`, `src/ai_*`)
- Core gameplay, CCTF, CTFS, and Arena modes (`g_main.c`, `g_active.c`, `g_client.c`, `g_cmds.c`, `g_combat.c`, `g_items.c`, `g_missile.c`, `g_mover.c`, `g_session.c`, `g_spawn.c`, `g_svcmds.c`, `g_target.c`, `g_team.c`, `g_team.h`, `g_trigger.c`, `g_utils.c`, `g_weapon.c`, `g_local.h`, `ai_*.c/h`):
  - Full 173-cvar table, matchmode/ready/pause/timeout/overtime flows, keep-teams session persistence, drop weapon/flag/ammo/tech commands, CTF/CCTF grappling hook and runes, CaptureStrike round state machine, Arena/Clan Arena support, Portal lobby and voting/admin/captain/referee/highscore commands.

### CGAME (`src/cg_*`)
- Client HUD, radio, weapons, scoreboard, and events (`cg_main.c`, `cg_local.h`, `cg_consolecmds.c`, `cg_draw.c`, `cg_drawtools.c`, `cg_effects.c`, `cg_ents.c`, `cg_event.c`, `cg_info.c`, `cg_localents.c`, `cg_players.c`, `cg_playerstate.c`, `cg_predict.c`, `cg_scoreboard.c`, `cg_servercmds.c`, `cg_view.c`, `cg_weapons.c`):
  - Full 132-cvar table, Threewave scoreboard/ready/CTFS round HUD, radio audio/chat commands, enemy model/color overrides, vertex-light weapon models, extended MOTD, pause/timeout overlays, grappling hook rendering, and Threewave event/server-command handling.

### UI & UI Enhanced v1.0 (`src/ui_*`, `src/ui.q3asm`)
- Full 228-cvar table (`ui_main.c`, `ui_local.h`, `ui_atoms.c`, `ui_qmenu.c`, `ui_gameinfo.c`), `MAX_MENUITEMS = 96`, `UI_GetBotNumByName`, `UI_CvarRegistered`.
- Main & setup menus (`ui_menu.c`, `ui_connect.c`, `ui_controls2.c`, `ui_credits.c`, `ui_demo2.c`, `ui_mods.c`, `ui_setup.c`, `ui_sound.c`, `ui_preferences.c`): Threewave branding, loading screen overlay, extended controls/preferences, demo list filters, `.mod` support.
- Server browser & recent servers (`ui_servers2.c`, `ui_recentservers.c`): Threewave gametype filters (CTFS/CCTF/Portal), recent servers tracking.
- Player model, animations & single-player (`ui_playermodel.c`, `ui_players.c`, `ui_playersettings.c`, `ui_sparena.c`, `ui_splevel.c`, `ui_sppostgame.c`, `ui_addbots.c`, `ui_removebots.c`): split head/body and DM/Team/Enemy model preview + spin/animation controls, skin priority ordering, bot kick/vote menus.
- UIE Dynamic In-Game & Config menus (`ui_dynamicmenu.c`, `ui_ingame.c`, `ui_ingame_mapvote.c`, `ui_loadconfig.c`): nested dynamic menu engine, dynamic In-Game and Bot Command menus (`ui_teamOrders`), Threewave Portal vote submenu, map callvote browser (`UI_MapCallVote`), enhanced Load/Save Config menu (`UI_ConfigMenu`).
- UIE v1.0 Start Server Suite (`ui_startserver_q3.h`, `ui_startserver_data.c`, `ui_startserver_script.c`, `ui_startserver_bots.c`, `ui_startserver_botselect.c`, `ui_startserver_items.c`, `ui_startserver_map.c`, `ui_startserver_mapselect.c`, `ui_startserver_server.c`):
  - Full 4-tab Start Server UI (Maps, Bots, Items, Server), standalone In-Game Disable Items menu (`UI_DisableItemsMenu`), grid/list/multi-select Map Select and Bot Select menus, custom mapdata/usermaps/NoBots parser, per-gametype cvar serialization, and UIE v1.0 server script generator/loader.

## QVM Verification & Analysis Artifacts
- Reproducible build and parity verification tooling under `reverse_engineering/tools/`:
  - `reverse_engineering/tools/build_qvms.py` (builds `qagame.qvm`, `cgame.qvm`, and `ui.qvm` from `src/`)
  - `reverse_engineering/tools/verify_parity.py` (verifies sizes, instruction counts, cvar tables, `bg_itemlist`, `cgame` commands, and `.lit` strings against `ref/QVM/ThreewaveQ3/`)
  - `reverse_engineering/tools/qvm_analyze.py`, `qvm_extract_cvar_table.py`, `qvm_extract_cvar_cmds.py`
- Curated static QVM ground-truth summaries, syscall diffs, and extracted retail cvar tables under `reverse_engineering/analysis/`:
  - `reverse_engineering/analysis/qvm_summary_*.json` & `qvm_diff_*.json`
  - `reverse_engineering/analysis/{qagame,cgame,ui}_cvar_table_extracted.json`
  - `reverse_engineering/analysis/{qagame,cgame,ui}_syscall_*` & `*_function_call_diff.txt`
