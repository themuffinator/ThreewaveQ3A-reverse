# UI Mapping Log

> **Note:** Archival initial disassembly-mapping log from early reconnaissance. See [`reconstruction_manifest.md`](reconstruction_manifest.md) for current build and parity status. Heavy raw JSON/TSV dumps mentioned below are excluded from git and can be regenerated with `reverse_engineering/tools/qvm_analyze.py`.

Scope: `ref/QVM/ThreewaveQ3/ui.qvm` vs `ref/QVM/Quake3Arena/ui.qvm`

## Conventions
- Record instruction index and byte PC from disassembly lines.
- Reference diff hunks using the unified diff header (`@@ -a,b +c,d @@`).
- Map deltas back to `src/` only when confident.

## Status legend
- TODO: Not analyzed.
- HYPOTHESIS: Plausible mapping, needs evidence.
- CONFIRMED: Mapped to source with strong evidence.

## Entry template (copy/paste)
```
Entry ID:
Status: TODO | HYPOTHESIS | CONFIRMED
Disasm (Threewave): idx ###### pc ######## OP_... [operand]
Disasm (Q3A):      idx ###### pc ######## OP_... [operand]
Diff hunk: @@ -a,b +c,d @@
Observed delta:
Hypothesis:
Evidence (strings, syscalls, data refs):
Source mapping (src/ path + line):
Notes:
```

## Structured Mapping Log
Full target catalog with extracted strings, syscall usage, and Q3A entry lines:
- reverse_engineering/analysis/ui_mapping_log.json
- reverse_engineering/analysis/ui_mapping_log.tsv

Summary: 772 targets (711 functions, 61 syscalls); 439 functions have string or syscall evidence.

## TODO Caller Context
Caller strings for TODO targets (no direct strings/syscalls) are captured in:
- reverse_engineering/analysis/ui_todo_caller_context.json
- reverse_engineering/analysis/ui_todo_caller_context.txt

Summary: 272 TODO targets logged with caller context.

## Entries

## Disassembly Diff Observations (first 15 hunks)
Initial disassembly diff observations from the first 10k instructions.

Hunk 1: @@ -6,11 +6,11 @@
 000005 00000011 OP_LOCAL 16 (0x00000010)
 000006 00000016 OP_LOAD4
 000007 00000017 OP_CONST 0 (0x00000000)
-000008 0000001C OP_LTI 110 (0x0000006E)
+000008 0000001C OP_LTI 120 (0x00000078)
 000009 00000021 OP_LOCAL 16 (0x00000010)
 000010 00000026 OP_LOAD4
-000011 00000027 OP_CONST 9 (0x00000009)
-000012 0000002C OP_GTI 110 (0x0000006E)
+000011 00000027 OP_CONST 10 (0x0000000A)

Hunk 2: @@ -19,9982 +19,9982 @@
 000018 00000042 OP_ADD
 000019 00000043 OP_LOAD4
 000020 00000044 OP_JUMP
-000021 00000045 OP_CONST 3 (0x00000003)
+000021 00000045 OP_CONST 4 (0x00000004)
 000022 0000004A OP_LEAVE 28 (0x0000001C)
-000023 0000004F OP_CONST 112 (0x00000070)
+000023 0000004F OP_CONST 122 (0x0000007A)
 000024 00000054 OP_JUMP
-000025 00000055 OP_CONST 5005 (0x0000138D)

## Disassembly Diff Observations (top 10 hunks in first 50k)
Largest diff hunks by change count within the first 50k instructions.

Hunk 1 (changes 99924): @@ -19,49982 +19,49982 @@
 000018 00000042 OP_ADD
 000019 00000043 OP_LOAD4
 000020 00000044 OP_JUMP
-000021 00000045 OP_CONST 3 (0x00000003)
+000021 00000045 OP_CONST 4 (0x00000004)
 000022 0000004A OP_LEAVE 28 (0x0000001C)
-000023 0000004F OP_CONST 112 (0x00000070)
+000023 0000004F OP_CONST 122 (0x0000007A)
 000024 00000054 OP_JUMP
-000025 00000055 OP_CONST 5005 (0x0000138D)

Hunk 2 (changes 6): @@ -6,11 +6,11 @@
 000005 00000011 OP_LOCAL 16 (0x00000010)
 000006 00000016 OP_LOAD4
 000007 00000017 OP_CONST 0 (0x00000000)
-000008 0000001C OP_LTI 110 (0x0000006E)
+000008 0000001C OP_LTI 120 (0x00000078)
 000009 00000021 OP_LOCAL 16 (0x00000010)
 000010 00000026 OP_LOAD4
-000011 00000027 OP_CONST 9 (0x00000009)
-000012 0000002C OP_GTI 110 (0x0000006E)
+000011 00000027 OP_CONST 10 (0x0000000A)

- Entry batch: Top 10 call targets (from ui_call_targets.json)
- Entry ID: UI-0001
  Status: HYPOTHESIS
  Disasm (Threewave): 060932 0002E071 OP_ENTER 56 (0x00000038)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 60932 (function) is called 590 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Menu_AddItem: excessive items; eft; els/weapons2/grenadel/grenadel.md3; t/back_1; /weapons2/gauntlet/gauntlet.md3; alth/small_sphere.md3
  Source mapping (src/ path + line): src\ai_cmd.c:1142; src\ai_dmnet.c:1178; src\bg_misc.c:243
  Notes: target_entry=060932 0002E071 OP_ENTER 56 (0x00000038)

- Entry ID: UI-0002
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -21 (trap_R_RegisterShaderNoMip)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -21 (syscall) is called 329 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -21 -> trap_R_RegisterShaderNoMip
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0003
  Status: HYPOTHESIS
  Disasm (Threewave): 098818 0004A390 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 98818 (function) is called 309 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Info_ValueForKey: oversize infostring
  Source mapping (src/ path + line): src\q_shared.c:948
  Notes: target_entry=098818 0004A390 OP_ENTER 32 (0x00000020)

- Entry ID: UI-0004
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -7 (trap_Cvar_SetValue)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -7 (syscall) is called 177 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -7 -> trap_Cvar_SetValue
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0005
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -5 (trap_Cvar_VariableValue)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -5 (syscall) is called 173 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -5 -> trap_Cvar_VariableValue
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0006
  Status: HYPOTHESIS
  Disasm (Threewave): 098863 0004A418 OP_ENTER 8236 (0x0000202C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 98863 (function) is called 164 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Info_ValueForKey: oversize infostring
  Source mapping (src/ path + line): src\q_shared.c:948
  Notes: target_entry=098863 0004A418 OP_ENTER 8236 (0x0000202C)

- Entry ID: UI-0007
  Status: HYPOTHESIS
  Disasm (Threewave): 098116 00049AE9 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 98116 (function) is called 141 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Q_strncpyz: NULL src; Q_strncpyz: destsize < 1
  Source mapping (src/ path + line): src\q_shared.c:717; src\q_shared.c:720
  Notes: target_entry=098116 00049AE9 OP_ENTER 20 (0x00000014)

- Entry ID: UI-0008
  Status: HYPOTHESIS
  Disasm (Threewave): 004999 00003C07 OP_ENTER 76 (0x0000004C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 4999 (function) is called 120 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -104 (sin)
  Source mapping (src/ path + line):
  Notes: target_entry=004999 00003C07 OP_ENTER 76 (0x0000004C); no string literals observed

- Entry ID: UI-0009
  Status: HYPOTHESIS
  Disasm (Threewave): 004119 00003209 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 4119 (function) is called 117 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: UI_PopMenu: menu stack underflow; cl_paused; teamOverlay
  Source mapping (src/ path + line):
  Notes: target_entry=004119 00003209 OP_ENTER 20 (0x00000014)

- Entry ID: UI-0010
  Status: HYPOTHESIS
  Disasm (Threewave): 098361 00049E05 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 98361 (function) is called 109 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Q_strcat: already overflowed
  Source mapping (src/ path + line): src\q_shared.c:819
  Notes: target_entry=098361 00049E05 OP_ENTER 32 (0x00000020)

- Entry batch: Syscall target mapping (all negative targets)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets aggregated from reverse_engineering/analysis/ui_call_targets.json
  Disasm (Q3A): reverse_engineering/reference/ui_syscalls.asm
  Diff hunk: N/A (syscall mapping)
  Observed delta: syscall targets mapped via ui_syscalls.asm.
  Hypothesis: Syscall table aligns with ui_syscalls.asm for negative indices.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm
  Source mapping (src/ path + line): src\q_shared.c:819; src\q_shared.c:879
  Notes: Full list in reverse_engineering/analysis/ui_syscall_summary.txt

- Entry batch: Syscall diff summary (Threewave vs Q3A)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets from reverse_engineering/analysis/ui_call_targets.json
  Disasm (Q3A): syscall targets from reverse_engineering/analysis/ui_call_targets_q3a.json
  Diff hunk: N/A (syscall diff)
  Observed delta: See only-in lists and call-count deltas for shared syscalls.
  Hypothesis: Threewave uses additional syscalls or paths not present in Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/ui_syscall_diff_detailed.txt
  Source mapping (src/ path + line): src\q_shared.c:819; src\q_shared.c:879
  Notes: See reverse_engineering/analysis/ui_syscall_only_lists.txt for only-in lists.

- Entry batch: Function call target diff (Threewave vs Q3A)
  Status: HYPOTHESIS
  Disasm (Threewave): function targets from reverse_engineering/analysis/ui_call_targets.json
  Disasm (Q3A): function targets from reverse_engineering/analysis/ui_call_targets_q3a.json
  Diff hunk: N/A (function call diff)
  Observed delta: Function target sets differ and call frequencies shift; see top deltas.
  Hypothesis: Threewave adds or expands core helper functions relative to Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/ui_function_call_diff.txt
  Source mapping (src/ path + line): src\q_shared.c:819; src\q_shared.c:879
  Notes: See reverse_engineering/analysis/ui_function_call_diff.json for full data.

- Entry batch: Call targets ranks 11-20 (from ui_call_targets.json)
- Entry ID: UI-0011
  Status: TODO
  Disasm (Threewave): 089246 00043750 OP_ENTER 36 (0x00000024)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 89246 (function) is called 96 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=089246 00043750 OP_ENTER 36 (0x00000024)

- Entry ID: UI-0012
  Status: TODO
  Disasm (Threewave): 101041 0004BE6B OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 101041 (function) is called 90 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=101041 0004BE6B OP_ENTER 32 (0x00000020)

- Entry ID: UI-0013
  Status: HYPOTHESIS
  Disasm (Threewave): 136950 000667FC OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 136950 (function) is called 90 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: ^1StartServer: %s; g_arenasFile
  Source mapping (src/ path + line): src\g_bot.c:164
  Notes: target_entry=136950 000667FC OP_ENTER 20 (0x00000014)

- Entry ID: UI-0014
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -101 (memset)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -101 (syscall) is called 88 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -101 -> memset
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0015
  Status: HYPOTHESIS
  Disasm (Threewave): 088374 00042CDE OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 88374 (function) is called 83 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: fixed; left
  Source mapping (src/ path + line): src\ai_dmnet.c:2434; src\ai_dmnet.c:2580; src\ai_cmd.c:1142; src\ai_dmnet.c:1178
  Notes: target_entry=088374 00042CDE OP_ENTER 12 (0x0000000C)

- Entry ID: UI-0016
  Status: HYPOTHESIS
  Disasm (Threewave): 096312 000484B2 OP_ENTER 8 (0x00000008)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 96312 (function) is called 83 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: %s%s
  Source mapping (src/ path + line): src\ai_main.c:311; src\ai_main.c:317
  Notes: target_entry=096312 000484B2 OP_ENTER 8 (0x00000008)

- Entry ID: UI-0017
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -13 (trap_Cmd_ExecuteText)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -13 (syscall) is called 79 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -13 -> trap_Cmd_ExecuteText
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0018
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -27 (trap_R_SetColor)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -27 (syscall) is called 78 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -27 -> trap_R_SetColor
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0019
  Status: HYPOTHESIS
  Disasm (Threewave): 088468 00042DF8 OP_ENTER 24 (0x00000018)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 88468 (function) is called 72 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: fixed; left
  Source mapping (src/ path + line): src\ai_dmnet.c:2434; src\ai_dmnet.c:2580; src\ai_cmd.c:1142; src\ai_dmnet.c:1178
  Notes: target_entry=088468 00042DF8 OP_ENTER 24 (0x00000018)

- Entry ID: UI-0020
  Status: HYPOTHESIS
  Disasm (Threewave): 005573 00004262 OP_ENTER 116 (0x00000074)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 5573 (function) is called 72 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: eft; Frags; BotCount; Insert the CD; uie_ctfs_MapSource; Bad CD Key
  Source mapping (src/ path + line): src\ai_cmd.c:1142; src\ai_dmnet.c:1178
  Notes: target_entry=005573 00004262 OP_ENTER 116 (0x00000074)

- Entry batch: Top function call-count deltas (Threewave vs Q3A)
- Entry ID: UI-0021
  Status: HYPOTHESIS
  Disasm (Threewave): 002080 000018CE OP_ENTER 40 (0x00000028)
  Disasm (Q3A): 002080 0000199B OP_ENTER 8 (0x00000008)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 2080 call delta 16 (tw 21, q3a 5).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: num; map; special; ^1file too large: %s is %i, max allowed is %i
  Source mapping (src/ path + line): src\ai_cmd.c:286; src\ai_cmd.c:293; src\ai_chat.c:264; src\ai_chat.c:268
  Notes: target_entry=002080 000018CE OP_ENTER 40 (0x00000028)

- Entry ID: UI-0022
  Status: HYPOTHESIS
  Disasm (Threewave): 002238 00001AC2 OP_ENTER 28 (0x0000001C)
  Disasm (Q3A): 002238 00001B8C OP_ENTER 16 (0x00000010)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 2238 call delta 8 (tw 9, q3a 1).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: special; ^1file too large: %s is %i, max allowed is %i; g_botsFile; scripts/bots.txt; scripts; .bot
  Source mapping (src/ path + line): src\ai_dmq3.c:1155; src\ai_team.c:906; src\g_bot.c:902
  Notes: target_entry=002238 00001AC2 OP_ENTER 28 (0x0000001C)

- Entry ID: UI-0023
  Status: HYPOTHESIS
  Disasm (Threewave): 074345 000382AB OP_ENTER 20 (0x00000014)
  Disasm (Q3A): 074345 000379F0 OP_ENTER 2092 (0x0000082C)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 74345 call delta 1 (tw 2, q3a 1).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: %im; %ik; g_spSkill
  Source mapping (src/ path + line): src\ai_dmq3.c:84; src\ai_dmq3.c:1666
  Notes: target_entry=074345 000382AB OP_ENTER 20 (0x00000014)

- Entry batch: Call targets ranks 21-40 (from ui_call_targets.json)
- Entry ID: UI-0024
  Status: HYPOTHESIS
  Disasm (Threewave): 003887 00002F35 OP_ENTER 1052 (0x0000041C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 3887 (function) is called 67 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -2 (trap_Print)
  Source mapping (src/ path + line):
  Notes: target_entry=003887 00002F35 OP_ENTER 1052 (0x0000041C)

- Entry ID: UI-0025
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -4 (trap_Cvar_Set)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -4 (syscall) is called 64 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -4 -> trap_Cvar_Set
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0026
  Status: HYPOTHESIS
  Disasm (Threewave): 006897 000051FF OP_ENTER 60 (0x0000003C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 6897 (function) is called 61 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -28 (trap_R_DrawStretchPic)
  Source mapping (src/ path + line):
  Notes: target_entry=006897 000051FF OP_ENTER 60 (0x0000003C)

- Entry ID: UI-0027
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -6 (trap_Cvar_VariableStringBuffer)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -6 (syscall) is called 57 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -6 -> trap_Cvar_VariableStringBuffer
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0028
  Status: HYPOTHESIS
  Disasm (Threewave): 098703 0004A22A OP_ENTER 32032 (0x00007D20)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 98703 (function) is called 54 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Com_sprintf: overflowed bigbuffer
  Source mapping (src/ path + line): src\q_shared.c:879
  Notes: target_entry=098703 0004A22A OP_ENTER 32032 (0x00007D20)

- Entry ID: UI-0029
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -32 (trap_S_RegisterSound)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -32 (syscall) is called 50 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -32 -> trap_S_RegisterSound
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0030
  Status: HYPOTHESIS
  Disasm (Threewave): 003957 00003017 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 3957 (function) is called 46 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: UI_PushMenu: menu stack overflow; ie_tourney_WarmUp; ems_1; syscalls within function: -1 (trap_Error), -42 (trap_Key_SetCatcher)
  Source mapping (src/ path + line):
  Notes: target_entry=003957 00003017 OP_ENTER 32 (0x00000020)

- Entry ID: UI-0031
  Status: TODO
  Disasm (Threewave): 088521 00042E95 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 88521 (function) is called 35 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=088521 00042E95 OP_ENTER 20 (0x00000014)

- Entry ID: UI-0032
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -46 (trap_GetConfigString)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -46 (syscall) is called 33 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -46 -> trap_GetConfigString
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0033
  Status: HYPOTHESIS
  Disasm (Threewave): 006987 0000531A OP_ENTER 48 (0x00000030)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 6987 (function) is called 31 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -27 (trap_R_SetColor), -28 (trap_R_DrawStretchPic)
  Source mapping (src/ path + line):
  Notes: target_entry=006987 0000531A OP_ENTER 48 (0x00000030)

- Entry ID: UI-0034
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -102 (memcpy)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -102 (syscall) is called 28 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -102 -> memcpy
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0035
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -2 (trap_Print)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -2 (syscall) is called 27 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -2 -> trap_Print
  Source mapping (src/ path + line):
  Notes:

- Entry ID: UI-0036
  Status: HYPOTHESIS
  Disasm (Threewave): 061966 0002EBDE OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 61966 (function) is called 27 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: onf_red
  Source mapping (src/ path + line):
  Notes: target_entry=061966 0002EBDE OP_ENTER 20 (0x00000014)

- Entry ID: UI-0037
  Status: TODO
  Disasm (Threewave): 088578 00042F3A OP_ENTER 8 (0x00000008)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 88578 (function) is called 26 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=088578 00042F3A OP_ENTER 8 (0x00000008)

- Entry ID: UI-0038
  Status: TODO
  Disasm (Threewave): 088609 00042F9D OP_ENTER 16 (0x00000010)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 88609 (function) is called 26 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=088609 00042F9D OP_ENTER 16 (0x00000010)

- Entry ID: UI-0039
  Status: HYPOTHESIS
  Disasm (Threewave): 061638 0002E850 OP_ENTER 60 (0x0000003C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 61638 (function) is called 23 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: th/large_sphere.md3; green; hToken: %s != %s; s/weapons2/machinegun/machinegun.md3; ightning; th map; els/powerups/ammo/shotgunam.md3; m.md3; syscalls within function: -1 (trap_Error)
  Source mapping (src/ path + line):
  Notes: target_entry=061638 0002E850 OP_ENTER 60 (0x0000003C)

- Entry ID: UI-0040
  Status: TODO
  Disasm (Threewave): 100798 0004BB70 OP_ENTER 16 (0x00000010)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 100798 (function) is called 23 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=100798 0004BB70 OP_ENTER 16 (0x00000010)

- Entry ID: UI-0041
  Status: TODO
  Disasm (Threewave): 101100 0004BF20 OP_ENTER 84 (0x00000054)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 101100 (function) is called 23 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=101100 0004BF20 OP_ENTER 84 (0x00000054)

- Entry ID: UI-0042
  Status: HYPOTHESIS
  Disasm (Threewave): 004171 000032A8 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 4171 (function) is called 22 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: cl_paused; teamOverlay; syscalls within function: -41 (trap_Key_GetCatcher), -42 (trap_Key_SetCatcher), -40 (trap_Key_ClearStates), -4 (trap_Cvar_Set), -7 (trap_Cvar_SetValue)
  Source mapping (src/ path + line):
  Notes: target_entry=004171 000032A8 OP_ENTER 20 (0x00000014)

- Entry ID: UI-0043
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -104 (sin)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -104 (syscall) is called 21 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/ui_syscalls.asm maps -104 -> sin
  Source mapping (src/ path + line):
  Notes:

