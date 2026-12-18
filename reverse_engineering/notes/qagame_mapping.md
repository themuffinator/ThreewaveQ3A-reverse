# QAGame Mapping Log

> **Note:** Archival initial disassembly-mapping log from early reconnaissance. See [`reconstruction_manifest.md`](reconstruction_manifest.md) for current build and parity status. Heavy raw JSON/TSV dumps mentioned below are excluded from git and can be regenerated with `reverse_engineering/tools/qvm_analyze.py`.

Scope: `ref/QVM/ThreewaveQ3/qagame.qvm` vs `ref/QVM/Quake3Arena/qagame.qvm`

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
- reverse_engineering/analysis/qagame_mapping_log.json
- reverse_engineering/analysis/qagame_mapping_log.tsv

Summary: 959 targets (802 functions, 157 syscalls); 598 functions have string or syscall evidence.

## TODO Caller Context
Caller strings for TODO targets (no direct strings/syscalls) are captured in:
- reverse_engineering/analysis/qagame_todo_caller_context.json
- reverse_engineering/analysis/qagame_todo_caller_context.txt

Summary: 204 TODO targets logged with caller context.

## Entries
- Entry ID: QAGAME-0001
  Status: HYPOTHESIS
  Disasm (Threewave): idx 000017 pc 0000003D OP_CONST 4872 (0x00001308)
  Disasm (Q3A):      idx 000017 pc 0000003D OP_CONST 552 (0x00000228)
  Diff hunk: @@ -15,7 +15,7 @@
  Observed delta: Constant differs at the start of the VM dispatch block before OP_ADD/OP_LOAD4/OP_JUMP.
  Hypothesis: Jump table base for the initial dispatch (likely vmMain switch) moved due to code size differences.
  Evidence (strings, syscalls, data refs): Disasm around idx 000013-000020 shows OP_LSH then OP_CONST then OP_ADD/OP_LOAD4/OP_JUMP.
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0002
  Status: HYPOTHESIS
  Disasm (Threewave): idx 000057 pc 000000B0 OP_CONST 131073 (0x00020001)
  Disasm (Q3A):      idx 000057 pc 000000B0 OP_CONST 80124 (0x000138FC)
  Diff hunk: @@ -55,7 +55,7 @@
  Observed delta: Call target immediate differs at a site that performs OP_CALL then OP_STORE4.
  Hypothesis: Same call site mapped to a different function (new/expanded Threewave logic).
  Evidence (strings, syscalls, data refs): strings near entry: Banned.; password; none; layers; Score_blue; Invalid password
  Source mapping (src/ path + line): src\g_main.c:47; src\g_main.c:133; src\ai_dmq3.h:107; src\be_aas.h:90
  Notes: target_entry=131073 000607EB OP_ENTER 1136 (0x00000470)

- Entry ID: QAGAME-0003
  Status: HYPOTHESIS
  Disasm (Threewave): idx 000126 pc 00000187 OP_CONST 193569 (0x0002F421)
  Disasm (Q3A):      idx 000126 pc 00000187 OP_CONST 103953 (0x00019611)
  Diff hunk: @@ -124,7 +124,7 @@
  Observed delta: Call target immediate differs at a site that returns a value.
  Hypothesis: Function address shifted due to additional code or reordered functions.
  Evidence (strings, syscalls, data refs): strings near entry: entitylist; layers; forceteam; game_memory; addbot; botlist
  Source mapping (src/ path + line): src\g_svcmds.c:451; src\bg_pmove.c:24; src\bg_pmove.c:59; src\g_svcmds.c:419
  Notes: target_entry=193569 0008E3C6 OP_ENTER 2136 (0x00000858)

- Entry ID: QAGAME-0004
  Status: HYPOTHESIS
  Disasm (Threewave): idx 000138 pc 000001AC OP_CONST 98257 (0x00017FD1)
  Disasm (Q3A):      idx 000138 pc 000001AC OP_CONST 56223 (0x0000DB9F)
  Diff hunk: @@ -136,7 +136,7 @@
  Observed delta: Call target immediate differs at a site that stores the return value.
  Hypothesis: Callee function expanded or replaced in Threewave.
  Evidence (strings, syscalls, data refs): strings near entry: memorydump; bot_memorydump; saveroutingcache; bot_saveroutingcache; bot_thinktime; 200
  Source mapping (src/ path + line): src\ai_main.c:74; src\ai_main.c:1394; src\ai_main.c:75; src\ai_main.c:1395
  Notes: target_entry=098257 0004816E OP_ENTER 172 (0x000000AC)

- Entry ID: QAGAME-0005
  Status: HYPOTHESIS
  Disasm (Threewave): idx 000200 pc 0000026E OP_ENTER 1048 (0x00000418)
  Disasm (Q3A):      idx 000200 pc 0000026E OP_ENTER 68 (0x00000044)
  Diff hunk: @@ -198,9803 +198,9803 @@
  Observed delta: Stack frame size differs and the subsequent function body diverges for ~9800 lines.
  Hypothesis: Major function (likely early in qagame code) is substantially different in Threewave.
  Evidence (strings, syscalls, data refs): strings near entry: GotoPortal; g_gametype; Nudge
  Source mapping (src/ path + line): src\ai_main.c:657; src\ai_main.c:1589
  Notes: target_entry=000200 0000026E OP_ENTER 1048 (0x00000418)

- Entry batch: Top 10 call targets (from qagame_call_targets.json)
- Entry ID: QAGAME-0006
  Status: HYPOTHESIS
  Disasm (Threewave): 045201 00021308 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 45201 (function) is called 303 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: wav; ebugMove; hot; Nudge; Info_ValueForKey: oversize infostring; eenshot
  Source mapping (src/ path + line): src\ai_dmq3.c:4842; src\ai_dmq3.c:4847; src\g_active.c:918; src\g_main.c:59
  Notes: target_entry=045201 00021308 OP_ENTER 32 (0x00000020)

- Entry batch: Syscall target mapping (all negative targets)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets aggregated from qagame_call_targets.json
  Disasm (Q3A): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm
  Diff hunk: N/A (syscall mapping)
  Observed delta: 157 syscall targets mapped; 0 unknowns.
  Hypothesis: Syscall table aligns with Q3A g_syscalls.asm for negative indices.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm
  Source mapping (src/ path + line): src/g_syscalls.c
  Notes: Full list in reverse_engineering/analysis/qagame_syscall_summary.txt

- Entry batch: Syscall diff summary (Threewave vs Q3A)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets from reverse_engineering/analysis/qagame_call_targets.json
  Disasm (Q3A): syscall targets from reverse_engineering/analysis/qagame_call_targets_q3a.json
  Diff hunk: N/A (syscall diff)
  Observed delta: Threewave has 157 syscall targets vs Q3A 141 (only in Q3A: 6, only in Threewave: 22).
  Hypothesis: Threewave uses additional syscalls or paths not present in Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/qagame_syscall_diff_detailed.txt
  Source mapping (src/ path + line):
  Notes: See reverse_engineering/analysis/qagame_syscall_diff_detailed.txt for names and call counts; only-in lists in reverse_engineering/analysis/qagame_syscall_only_lists.txt.

- Entry batch: Function call target diff (Threewave vs Q3A)
  Status: HYPOTHESIS
  Disasm (Threewave): function targets from reverse_engineering/analysis/qagame_call_targets.json
  Disasm (Q3A): function targets from reverse_engineering/analysis/qagame_call_targets_q3a.json
  Diff hunk: N/A (function call diff)
  Observed delta: Function target sets differ and call frequencies shift; see top deltas.
  Hypothesis: Threewave adds or expands core helper functions relative to Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/qagame_function_call_diff.txt
  Source mapping (src/ path + line):
  Notes: See reverse_engineering/analysis/qagame_function_call_diff.json for full data.

- Entry ID: QAGAME-0007
  Status: CONFIRMED
  Disasm (Threewave): syscall target -18
  Disasm (Q3A): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm: equ trap_SendServerCommand -18
  Diff hunk: N/A (hot call target)
  Observed delta: Target -18 (syscall) is called 264 times; maps to trap_SendServerCommand.
  Hypothesis: Common server messaging path (client/game commands).
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm lists trap_SendServerCommand as -18.
  Source mapping (src/ path + line): src/g_syscalls.c:121
  Notes: target_op=N/A

- Entry ID: QAGAME-0008
  Status: HYPOTHESIS
  Disasm (Threewave): 092446 00043E62 OP_ENTER 108 (0x0000006C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 92446 (function) is called 235 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: layers; rsion
  Source mapping (src/ path + line): src\ai_team.c:84; src\ai_team.c:91; src\ai_main.h:9; src\ai_main.h:10
  Notes: target_entry=092446 00043E62 OP_ENTER 108 (0x0000006C)

- Entry ID: QAGAME-0009
  Status: HYPOTHESIS
  Disasm (Threewave): 044744 00020D7D OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 44744 (function) is called 209 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: ady; precise; rtime; Nudge; Q_strcat: already overflowed; nly]%s
  Source mapping (src/ path + line): src\ai_main.c:1161; src\ai_main.c:1253; src\g_misc.c:118
  Notes: target_entry=044744 00020D7D OP_ENTER 32 (0x00000020)

- Entry ID: QAGAME-0010
  Status: HYPOTHESIS
  Disasm (Threewave): 025681 00013687 OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 25681 (function) is called 144 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: un/nailgun.md3; QuickRound; Temp; fixed; tal02; ients
  Source mapping (src/ path + line): src\bg_misc.c:870; src\g_active.c:730; src\g_mover.c:810
  Notes: target_entry=025681 00013687 OP_ENTER 12 (0x0000000C)

- Entry ID: QAGAME-0011
  Status: HYPOTHESIS
  Disasm (Threewave): 064306 0002F294 OP_ENTER 1052 (0x0000041C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 64306 (function) is called 140 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: [client out of range]; model; sv_maxclients; layers
  Source mapping (src/ path + line): src\ai_dmq3.c:1394; src\ai_dmq3.c:1413; src\ai_dmnet.c:461; src\be_aas.h:132
  Notes: target_entry=064306 0002F294 OP_ENTER 1052 (0x0000041C)

- Entry ID: QAGAME-0012
  Status: HYPOTHESIS
  Disasm (Threewave): 025227 00013123 OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 25227 (function) is called 135 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: inNudge; Teams; verData; e_red; lithium; rHighscores
  Source mapping (src/ path + line): src\g_main.c:265; src\g_main.c:274
  Notes: target_entry=025227 00013123 OP_ENTER 12 (0x0000000C)

- Entry ID: QAGAME-0013
  Status: HYPOTHESIS
  Disasm (Threewave): 025374 000132DA OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 25374 (function) is called 131 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: e_red; lithium; rHighscores; eForHighscores; cores; res
  Source mapping (src/ path + line):
  Notes: target_entry=025374 000132DA OP_ENTER 20 (0x00000014)

- Entry ID: QAGAME-0014
  Status: HYPOTHESIS
  Disasm (Threewave): 045086 000211A2 OP_ENTER 32032 (0x00007D20)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 45086 (function) is called 114 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: ebugMove; wav; Com_sprintf: overflowed bigbuffer; nly]%s; hot; Nudge
  Source mapping (src/ path + line): src\g_active.c:918; src\g_local.h:737; src\ai_dmq3.c:4842; src\ai_dmq3.c:4847
  Notes: target_entry=045086 000211A2 OP_ENTER 32032 (0x00007D20)

- Entry ID: QAGAME-0015
  Status: HYPOTHESIS
  Disasm (Threewave): 045246 00021390 OP_ENTER 8236 (0x0000202C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 45246 (function) is called 111 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: hot; Nudge; Info_ValueForKey: oversize infostring; eenshot; layers; nshot
  Source mapping (src/ path + line): src\ai_main.h:298; src\ai_main.c:196; src\q_shared.c:948
  Notes: target_entry=045246 00021390 OP_ENTER 8236 (0x0000202C)

- Entry batch: Call targets ranks 21-40 (from qagame_call_targets.json)
- Entry ID: QAGAME-0018
  Status: HYPOTHESIS
  Disasm (Threewave): 009539 0000737D OP_ENTER 1076 (0x00000434)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 9539 (function) is called 57 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: %3i:%i%i ; ebugMove; Nudge; syscalls within function: -13 (trap_FS_Write)
  Source mapping (src/ path + line):
  Notes: target_entry=009539 0000737D OP_ENTER 1076 (0x00000434)

- Entry ID: QAGAME-0019
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -15 (trap_SendConsoleCommand)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -15 (syscall) is called 56 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -15 -> trap_SendConsoleCommand
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0020
  Status: TODO
  Disasm (Threewave): 134617 00063195 OP_ENTER 16 (0x00000010)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 134617 (function) is called 54 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=134617 00063195 OP_ENTER 16 (0x00000010)

- Entry ID: QAGAME-0021
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -520 (trap_BotMatchVariable)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -520 (syscall) is called 53 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -520 -> trap_BotMatchVariable
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0022
  Status: HYPOTHESIS
  Disasm (Threewave): 040705 0001DFAB OP_ENTER 52 (0x00000034)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 40705 (function) is called 51 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -107 (sqrt)
  Source mapping (src/ path + line):
  Notes: target_entry=040705 0001DFAB OP_ENTER 52 (0x00000034)

- Entry ID: QAGAME-0023
  Status: HYPOTHESIS
  Disasm (Threewave): 044499 00020A61 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 44499 (function) is called 50 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Q_strncpyz: NULL src; Q_strncpyz: destsize < 1; syscalls within function: -103 (strncpy)
  Source mapping (src/ path + line):
  Notes: target_entry=044499 00020A61 OP_ENTER 20 (0x00000014)

- Entry ID: QAGAME-0024
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -504 (trap_Characteristic_BFloat)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -504 (syscall) is called 48 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -504 -> trap_Characteristic_BFloat
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0025
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -31 (trap_LinkEntity)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -31 (syscall) is called 48 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -31 -> trap_LinkEntity
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0026
  Status: HYPOTHESIS
  Disasm (Threewave): 092079 000439F6 OP_ENTER 2076 (0x0000081C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 92079 (function) is called 48 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: ebugMove; ^3Warning: %s; ^1Error: %s; ^1Fatal: %s; ^1Exit: %s
  Source mapping (src/ path + line):
  Notes: target_entry=092079 000439F6 OP_ENTER 2076 (0x0000081C)

- Entry ID: QAGAME-0027
  Status: HYPOTHESIS
  Disasm (Threewave): 064736 0002F7D5 OP_ENTER 224 (0x000000E0)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 64736 (function) is called 47 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: rsion; g_keepTeams; Nudge; ents; syscalls within function: -103 (strncpy)
  Source mapping (src/ path + line):
  Notes: target_entry=064736 0002F7D5 OP_ENTER 224 (0x000000E0)

- Entry ID: QAGAME-0028
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -10 (trap_Argv)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -10 (syscall) is called 46 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -10 -> trap_Argv
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0029
  Status: HYPOTHESIS
  Disasm (Threewave): 211210 0009B2E9 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 211210 (function) is called 44 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: freed; syscalls within function: -32 (trap_UnlinkEntity), -101 (memset)
  Source mapping (src/ path + line):
  Notes: target_entry=211210 0009B2E9 OP_ENTER 20 (0x00000014)

- Entry ID: QAGAME-0030
  Status: TODO
  Disasm (Threewave): 211566 0009B6DB OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 211566 (function) is called 40 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=211566 0009B6DB OP_ENTER 20 (0x00000014)

- Entry ID: QAGAME-0031
  Status: TODO
  Disasm (Threewave): 158204 00074B7B OP_ENTER 40 (0x00000028)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 158204 (function) is called 39 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=158204 00074B7B OP_ENTER 40 (0x00000028)

- Entry ID: QAGAME-0032
  Status: HYPOTHESIS
  Disasm (Threewave): 038199 0001C515 OP_ENTER 56 (0x00000038)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 38199 (function) is called 38 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry:  %f %f %f %f %f; syscalls within function: -106 (atan2), -107 (sqrt)
  Source mapping (src/ path + line):
  Notes: target_entry=038199 0001C515 OP_ENTER 56 (0x00000038)

- Entry ID: QAGAME-0033
  Status: HYPOTHESIS
  Disasm (Threewave): 094450 00045678 OP_ENTER 16 (0x00000010)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 94450 (function) is called 38 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -304 (trap_AAS_EntityInfo)
  Source mapping (src/ path + line):
  Notes: target_entry=094450 00045678 OP_ENTER 16 (0x00000010)

- Entry ID: QAGAME-0034
  Status: HYPOTHESIS
  Disasm (Threewave): 211257 0009B374 OP_ENTER 36 (0x00000024)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 211257 (function) is called 38 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: tempEntity; syscalls within function: -31 (trap_LinkEntity)
  Source mapping (src/ path + line):
  Notes: target_entry=211257 0009B374 OP_ENTER 36 (0x00000024)

- Entry ID: QAGAME-0035
  Status: TODO
  Disasm (Threewave): 060707 0002C850 OP_ENTER 8 (0x00000008)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 60707 (function) is called 37 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=060707 0002C850 OP_ENTER 8 (0x00000008)

- Entry ID: QAGAME-0036
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -8 (trap_Cvar_VariableStringBuffer)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -8 (syscall) is called 35 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): ref/SourceCode/Quake-III-Arena/src/g_syscalls.asm maps -8 -> trap_Cvar_VariableStringBuffer
  Source mapping (src/ path + line):
  Notes:

- Entry ID: QAGAME-0037
  Status: HYPOTHESIS
  Disasm (Threewave): 060309 0002C2FD OP_ENTER 1064 (0x00000428)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 60309 (function) is called 35 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -20 (trap_GetConfigstring)
  Source mapping (src/ path + line):
  Notes: target_entry=060309 0002C2FD OP_ENTER 1064 (0x00000428)

- Entry batch: Top function call-count deltas (Threewave vs Q3A)
- Entry ID: QAGAME-0016
  Status: HYPOTHESIS
  Disasm (Threewave): 000150 000001D4 OP_ENTER 1048 (0x00000418)
  Disasm (Q3A): 000150 000001D4 OP_ENTER 1048 (0x00000418)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 150 call delta 32 (tw 98, q3a 66).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: ebugMove; GotoPortal; g_gametype; Nudge
  Source mapping (src/ path + line): src\g_active.c:918; src\g_local.h:737; src\ai_dmq3.c:5224; src\ai_dmq3.c:5393
  Notes: target_entry=000150 000001D4 OP_ENTER 1048 (0x00000418)

- Entry ID: QAGAME-0017
  Status: HYPOTHESIS
  Disasm (Threewave): 000200 0000026E OP_ENTER 1048 (0x00000418)
  Disasm (Q3A): 000200 0000026E OP_ENTER 68 (0x00000044)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 200 call delta 5 (tw 6, q3a 1).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: GotoPortal; g_gametype; Nudge
  Source mapping (src/ path + line): src\ai_main.c:657; src\ai_main.c:1589
  Notes: target_entry=000200 0000026E OP_ENTER 1048 (0x00000418)

