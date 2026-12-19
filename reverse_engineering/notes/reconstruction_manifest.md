# Reconstruction Manifest

Scope: `src/` vs `ref/SourceCode/Quake-III-Arena/src` with ThreewaveQ3A v1.7 QVM ground truth (`ref/QVM/ThreewaveQ3/{qagame,cgame,ui}.qvm`).

## Build & Parity Status

All three QVM modules build cleanly via `lcc` + `q3asm` with 0 errors and pass all structural parity checks (`verify_parity.py`) against retail ThreewaveQ3A v1.7 (`bg_itemlist` 49/49 field-for-field exact and 0 extra `.lit` strings across all three modules):

| Module | Retail QVM Size | Built QVM Size | Instructions (Built / Retail) | Cvars (Retail / Built / Diffs) | Compiled `.lit` Strings (Matched / Retail) |
| --- | ---: | ---: | --- | --- | --- |
| `qagame` | 717,404 B | 717,404 B | 217,747 / 217,747 (100.00%) | 173 / 173 (0 diffs) | 1,957 / 1,957 (100.00%) |
| `cgame` | 461,312 B | 461,304 B | 137,810 / 137,810 (100.00%) | 132 / 132 (0 diffs) | 1,839 / 1,839 (100.00%) |
| `ui` | 538,684 B | 538,684 B | 151,648 / 151,648 (100.00%) | 228 / 228 (0 diffs) | 2,447 / 2,447 (100.00%) |
| **Total** | **1,717,400 B** | **1,717,392 B** | **507,205 / 507,205 (100.00%)** | **533 / 533 (0 diffs)** | **6,243 / 6,243 (100.00%)** |

### QVM Section & Binary Parity

| Module | `codeLength` (Built / Retail) | `dataLength` (Built / Retail) | `litLength` (Built / Retail) | `bssLength` (Built / Retail) | Functions | Binary Match |
| --- | --- | --- | --- | --- | --- | --- |
| `qagame` | 654,604 / 654,604 B (0) | 18,660 / 18,660 B (0) | 44,108 / 44,108 B (0) | 1,619,496 / 1,619,496 B (0) | 1,033 / 1,033 | **100% byte-for-byte (SHA256 exact)** |
| `cgame` | 411,608 / 411,608 B (0) | 15,304 / 15,312 B (−8 B) | 34,360 / 34,360 B (0) | 6,744,328 / 6,744,388 B (−60 B) | 597 / 597 | 597/597 opcode-exact (595 in order) |
| `ui` | 465,608 / 465,608 B (0) | 24,520 / 24,520 B (0) | 48,524 / 48,524 B (0) | 1,572,128 / 1,572,128 B (0) | 1,044 / 1,044 | **100% byte-for-byte (SHA256 exact)** |

### Module Parity Breakdown

- **`qagame.qvm` — 100.00% Byte-for-Byte SHA256 Parity**:
  - Exact SHA256 match (`9751bad99a2d138f96a9b0436d2ea2d965b86214175dc33e4cea95e059419337`) against retail ThreewaveQ3A v1.7 across all 34 C translation units (`game.q3asm`, including `g_macros.c`) + `g_syscalls.asm`.
  - **1,033 / 1,033 (100.00%)** strict-exact functions, **217,747 / 217,747** instructions, **0 / 654,604** `.code` byte diffs, **0 / 18,660** `.data` byte diffs, **0 / 44,108** `.lit` byte diffs, and **1,619,496 / 1,619,496 B** `.bss`.
  - Exact core struct layouts (`gentity_t` = 876 B, `gclient_t` = 944 B, `clientStats_t` = 156 B, `level_locals_t` = 13,748 B), exact static tables (`gameCvarTable` 173/173, `bg_itemlist` 49/49, `spawns[]` 49/49, `fields[]` 20/20, `modNames[]` 30/30, `acosTable[1024]`), `trap_SetConfigstring` 96/96 exact, and `trap_AAS_AlternativeRouteGoals` 4/4 exact.
- **`cgame.qvm` — 100.00% Instruction, Code-Length & `.lit` Parity**:
  - 24 C translation units (`cgame.q3asm`) + `cg_syscalls.asm`, matching exact `instructionCount` (**137,810 / 137,810**), exact `codeLength` (**411,608 / 411,608 B**), exact `litLength` (**34,360 / 34,360 B**), and exact compiled `.lit` strings (**1,839 / 1,839**, 0 extra).
  - **597 / 597** functions aligned with **597 / 597** opcode-exact sequences (595 / 597 in retail link order; `CG_FlagTrail` and `CG_Bleed` in `cg_effects.c` are transposed), console `commands[]` 36/36 exact, `cvarTable` 132/132 exact, and `bg_itemlist` 49/49 exact.
  - Remaining section deltas: `−8 B` in `.data` (15,304 / 15,312 B) and `−60 B` in `.bss` (6,744,328 / 6,744,388 B).
- **`ui.qvm` — 100.00% Byte-for-Byte SHA256 Parity**:
  - Exact SHA256 match (`259fa9a610659b0a3b1c59b0d83100dd234cfe0fa0ae8fb3a891aca3e0c722a7`) against retail ThreewaveQ3A v1.7 across all 55 C translation units (`ui.q3asm`, including `ui_startserver_common.c` and `ui_startserver_custommaps.c`) + `ui_syscalls.asm`.
  - **1,044 / 1,044 (100.00%)** strict-exact functions, **151,648 / 151,648** instructions, **0 / 465,608** `.code` byte diffs, **0 / 24,520** `.data` byte diffs, **0 / 48,524** `.lit` byte diffs, and **1,572,128 / 1,572,128 B** `.bss`.
  - Exact `cvarTable` (228/228, 0 diffs), exact `bg_itemlist` (49/49, 0 diffs), exact compiled `.lit` strings (2,447/2,447, 0 missing / 0 extra), and exact `playerInfo_t` (1,124 B), `model_t` (2,108 B), `mainmenu_t` (3,440 B), `ingamemenu_t` (1,468 B), `arenaservers_t` (13,796 B), `recentservers_t` (13,028 B), and `dynamicmenu_t` (11,272 B) layouts.

## Reconstructed ThreewaveQ3A Modules & Features

### Shared (`bg_*`, `q_*`)
- `src/bg_public.h`, `src/bg_local.h`, `src/bg_misc.c`, `src/bg_pmove.c`, `src/bg_slidemove.c`, `src/bg_lib.c`, `src/bg_lib.h`, `src/q_shared.h`, `src/q_shared.c`, `src/q_math.c`, `src/surfaceflags.h`:
  - Expanded gametype enum (`GT_PORTAL=8`, `GT_CTFS=9`, `GT_CCTF=10`, `GT_ARENA=11`), Threewave CTF/CTFS/CCTF/Portal configstring layout (`CS_PLAYERS=616`), `BG_ConfigStringName`, Threewave weapon/rune/flag item definitions, and shared pmove/weapon/animation parity.

### QAGAME (`src/g_*`, `src/ai_*`, `src/game.q3asm`)
- Core gameplay, CCTF, CTFS, and Arena modes (`g_main.c`, `g_active.c`, `g_arenas.c`, `g_bot.c`, `g_client.c`, `g_macros.c`, `g_cmds.c`, `g_combat.c`, `g_items.c`, `g_mem.c`, `g_misc.c`, `g_missile.c`, `g_mover.c`, `g_session.c`, `g_spawn.c`, `g_svcmds.c`, `g_target.c`, `g_team.c`, `g_team.h`, `g_trigger.c`, `g_utils.c`, `g_weapon.c`, `g_local.h`, `g_public.h`, `g_syscalls.asm`, `ai_*.c/h`, `inv.h`, `game.q3asm`):
  - Full 173-cvar table, matchmode/ready/pause/timeout/overtime flows, keep-teams session persistence, drop weapon/flag/ammo/tech commands, Threewave chat macros (`g_macros.c`), CTF/CCTF grappling hook and runes, CaptureStrike round state machine, Arena/Clan Arena support, Portal lobby, bot CTFS/CTF AI orders, and voting/admin/captain/referee/highscore commands.

### CGAME (`src/cg_*`, `src/cgame.q3asm`)
- Client HUD, radio, weapons, scoreboard, and events (`cg_main.c`, `cg_local.h`, `cg_public.h`, `cg_syscalls.asm`, `cg_consolecmds.c`, `cg_draw.c`, `cg_drawtools.c`, `cg_effects.c`, `cg_ents.c`, `cg_event.c`, `cg_info.c`, `cg_localents.c`, `cg_marks.c`, `cg_players.c`, `cg_playerstate.c`, `cg_predict.c`, `cg_scoreboard.c`, `cg_servercmds.c`, `cg_snapshot.c`, `cg_view.c`, `cg_weapons.c`, `cgame.q3asm`):
  - Full 132-cvar table and 36-command console table, Threewave scoreboard/stats/highscores/ready/CTFS round HUD, radio menu & audio/chat commands, enemy model/color overrides, vertex-light weapon models, extended MOTD, pause/timeout overlays, grappling hook rendering, and Threewave event/server-command handling.

### UI & UI Enhanced v1.0 (`src/ui_*`, `src/ui.q3asm`)
- Full 228-cvar table (`ui_main.c`, `ui_local.h`, `ui_atoms.c`, `ui_qmenu.c`, `ui_gameinfo.c`), `MAX_MENUITEMS = 96`, `UI_GetBotNumByName`, `UI_CvarRegistered`.
- Main & setup menus (`ui_menu.c`, `ui_connect.c`, `ui_controls2.c`, `ui_credits.c`, `ui_demo2.c`, `ui_mods.c`, `ui_setup.c`, `ui_sound.c`, `ui_preferences.c`): Threewave branding, loading screen overlay, extended controls/preferences, demo list filters, `.mod` support.
- Server browser & recent servers (`ui_servers2.c`, `ui_recentservers.c`): Threewave gametype filters (CTFS/CCTF/Portal), recent servers tracking.
- Player model, animations & single-player (`ui_playermodel.c`, `ui_players.c`, `ui_playersettings.c`, `ui_sparena.c`, `ui_splevel.c`, `ui_sppostgame.c`, `ui_addbots.c`, `ui_removebots.c`): split head/body and DM/Team/Enemy model preview + spin/animation controls, skin priority ordering, bot kick/vote menus.
- UIE Dynamic In-Game & Config menus (`ui_dynamicmenu.c`, `ui_ingame.c`, `ui_ingame_mapvote.c`, `ui_loadconfig.c`): nested dynamic menu engine, dynamic In-Game and Bot Command menus (`ui_teamOrders`), Threewave Portal vote submenu, map callvote browser (`UI_MapCallVote`), enhanced Load/Save Config menu (`UI_ConfigMenu`).
- UIE v1.0 Start Server Suite (`ui_startserver_q3.h`, `ui_startserver_common.c`, `ui_startserver_custommaps.c`, `ui_startserver_data.c`, `ui_startserver_script.c`, `ui_startserver_bots.c`, `ui_startserver_botselect.c`, `ui_startserver_items.c`, `ui_startserver_map.c`, `ui_startserver_mapselect.c`, `ui_startserver_server.c`):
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
