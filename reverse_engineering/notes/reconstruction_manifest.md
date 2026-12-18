# Reconstruction Manifest

Scope: `src/` vs `ref/SourceCode/Quake-III-Arena/src` with ThreewaveQ3A v1.7 QVM ground truth (`ref/QVM/ThreewaveQ3/{qagame,cgame,ui}.qvm`).

## Build & Parity Status
All three QVM modules build cleanly via `lcc` + `q3asm` with 0 errors and 100% cvar & item parity against retail ThreewaveQ3A v1.7:

| Module | Retail QVM Size | Built QVM Size | Instructions (Built / Retail) | Cvars (Retail / Built / Diffs) | Compiled `.lit` Strings (Matched / Retail) |
| --- | ---: | ---: | --- | --- | --- |
| `qagame` | 717,404 B | 717,404 B | 217,747 / 217,747 (100.00%) | 173 / 173 (0 diffs) | 1,957 / 1,957 (100.00%) |
| `cgame` | 461,312 B | 461,304 B | 137,810 / 137,810 (100.00%) | 132 / 132 (0 diffs) | 1,839 / 1,839 (100.00%) |
| `ui` | 538,684 B | 528,620 B | 148,776 / 151,648 (98.11%) | 228 / 228 (0 diffs) | 2,444 / 2,447 (99.88%) |
| **Total** | **1,717,400 B** | **1,707,328 B** | **504,333 / 507,205 (99.43%)** | **533 / 533 (0 diffs)** | **6,240 / 6,243 (99.95%)** |

*(Additional structural parity: `bg_itemlist` 49/49 exact field-for-field match and **0 extra `.lit` strings** across all 3 modules; **`qagame` achieves 100.00% byte-for-byte SHA256 parity** (`9751bad99a2d138f96a9b0436d2ea2d965b86214175dc33e4cea95e059419337`) against retail ThreewaveQ3A v1.7 across all 32 translation units (including `g_macros.c`): **1,033 / 1,033 (100.00%)** strict-exact functions, **217,747 / 217,747** instructions, **0 / 18,660** `.data` byte diffs, **0 / 44,108** `.lit` byte diffs, **1,619,496 / 1,619,496 B** `.bss`, exact core struct layouts (`gentity_t` = 876 B, `gclient_t` = 944 B, `clientStats_t` = 156 B, `level_locals_t` = 13,748 B), exact tables (`gameCvarTable` 173/173, `spawns[]` 49/49, `fields[]` 20/20, `modNames[]` 30/30, `acosTable[1024]`), `trap_SetConfigstring` 96/96 exact, `trap_AAS_AlternativeRouteGoals` 4/4 exact; `cgame` achieves 137,810/137,810 (100.00%) instructions, 1,839/1,839 (100.00%) `.lit` strings, and console `commands[]` 36/36 exact match; `ui` achieves exact `playerInfo_t` (1,124 B) & `model_t` (2,108 B) layouts, full-module UI scrutiny resolved across all 1,044 retail functions, and 0 missing runtime `.lit` strings (remaining 3 `.lit` strings are the unused `{"DM","Team","Enemy"}` table).)*

## Reconstructed ThreewaveQ3A Modules & Features

### Shared (`bg_*`, `q_*`)
- `src/bg_public.h`, `src/bg_misc.c`, `src/bg_pmove.c`, `src/q_shared.h`, `src/q_shared.c`, `src/q_math.c`, `src/surfaceflags.h`:
  - Expanded gametype enum (`GT_PORTAL=8`, `GT_CTFS=9`, `GT_CCTF=10`, `GT_ARENA=11`), Threewave CTF/CTFS/CCTF/Portal configstring layout (`CS_PLAYERS=616`), `BG_ConfigStringName`, Threewave weapon/rune/flag item definitions, and shared pmove/weapon/animation parity.

### QAGAME (`src/g_*`, `src/ai_*`)
- Core gameplay, CCTF, CTFS, and Arena modes (`g_main.c`, `g_active.c`, `g_bot.c`, `g_client.c`, `g_macros.c`, `g_cmds.c`, `g_combat.c`, `g_items.c`, `g_missile.c`, `g_mover.c`, `g_session.c`, `g_spawn.c`, `g_svcmds.c`, `g_target.c`, `g_team.c`, `g_team.h`, `g_trigger.c`, `g_utils.c`, `g_weapon.c`, `g_local.h`, `ai_*.c/h`, `game.q3asm`):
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
