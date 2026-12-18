# CGame Mapping Log

> **Note:** Archival initial disassembly-mapping log from early reconnaissance. See [`reconstruction_manifest.md`](reconstruction_manifest.md) for current build and parity status. Heavy raw JSON/TSV dumps mentioned below are excluded from git and can be regenerated with `reverse_engineering/tools/qvm_analyze.py`.

Scope: `ref/QVM/ThreewaveQ3/cgame.qvm` vs `ref/QVM/Quake3Arena/cgame.qvm`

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
- reverse_engineering/analysis/cgame_mapping_log.json
- reverse_engineering/analysis/cgame_mapping_log.tsv

Summary: 539 targets (465 functions, 74 syscalls); 296 functions have string or syscall evidence.

## TODO Caller Context
Caller strings for TODO targets (no direct strings/syscalls) are captured in:
- reverse_engineering/analysis/cgame_todo_caller_context.json
- reverse_engineering/analysis/cgame_todo_caller_context.txt

Summary: 169 TODO targets logged with caller context.

## Entries

- Entry batch: Top 10 call targets (from cgame_call_targets.json)
- Entry ID: CGAME-0001
  Status: HYPOTHESIS
  Disasm (Threewave): 136528 00063872 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 136528 (function) is called 182 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Info_ValueForKey: oversize infostring
  Source mapping (src/ path + line): src\q_shared.c:948
  Notes: target_entry=136528 00063872 OP_ENTER 32 (0x00000020)

- Entry ID: CGAME-0002
  Status: HYPOTHESIS
  Disasm (Threewave): 123064 00059E61 OP_ENTER 36 (0x00000024)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 123064 (function) is called 179 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: (null); HoldableItem not found; Couldn't find item for weapon %i; Couldn't find item for ammo %i; BG_CanItemBeGrabbed: index out of range
  Source mapping (src/ path + line): src\bg_lib.c:1154; src\bg_misc.c:961; src\bg_misc.c:982
  Notes: target_entry=123064 00059E61 OP_ENTER 36 (0x00000024)

- Entry ID: CGAME-0003
  Status: HYPOTHESIS
  Disasm (Threewave): 122646 00059953 OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 122646 (function) is called 164 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lted himself
  Source mapping (src/ path + line): src\bg_lib.c:1154; src\bg_misc.c:961
  Notes: target_entry=122646 00059953 OP_ENTER 12 (0x0000000C)

- Entry ID: CGAME-0004
  Status: HYPOTHESIS
  Disasm (Threewave): 028814 000158AB OP_ENTER 52 (0x00000034)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 28814 (function) is called 148 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lag;  ready up
  Source mapping (src/ path + line): src\be_ai_weap.h:33; src\be_ai_weap.h:36
  Notes: target_entry=028814 000158AB OP_ENTER 52 (0x00000034)

- Entry ID: CGAME-0005
  Status: HYPOTHESIS
  Disasm (Threewave): 000452 0000057C OP_ENTER 1048 (0x00000418)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 452 (function) is called 123 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: PrecacheItem: %s has bad precache string
  Source mapping (src/ path + line): src\ai_dmq3.c:4842; src\ai_dmq3.c:4847
  Notes: target_entry=000452 0000057C OP_ENTER 1048 (0x00000418)

- Entry ID: CGAME-0006
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -46 (trap_R_SetColor)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -46 (syscall) is called 107 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -46 -> trap_R_SetColor
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0007
  Status: HYPOTHESIS
  Disasm (Threewave): 000565 000006D8 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 565 (function) is called 95 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: PrecacheItem: %s has bad precache string; wav; sound/feedback/1_minute.wav; sound/feedback/5_minute.wav; sound/feedback/sudden_death.wav
  Source mapping (src/ path + line): src\ai_dmq3.c:4842; src\ai_dmq3.c:4847
  Notes: target_entry=000565 000006D8 OP_ENTER 20 (0x00000014)

- Entry ID: CGAME-0008
  Status: HYPOTHESIS
  Disasm (Threewave): 122339 000595A6 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 122339 (function) is called 82 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lted himself
  Source mapping (src/ path + line): src\bg_lib.c:1154
  Notes: target_entry=122339 000595A6 OP_ENTER 20 (0x00000014)

- Entry ID: CGAME-0009
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -101 (memset)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -101 (syscall) is called 70 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -101 -> memset
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0010
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -29 (trap_S_StartSound)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -29 (syscall) is called 69 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -29 -> trap_S_StartSound
  Source mapping (src/ path + line):
  Notes:

- Entry batch: Syscall target mapping (all negative targets)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets aggregated from reverse_engineering/analysis/cgame_call_targets.json
  Disasm (Q3A): reverse_engineering/reference/cg_syscalls.asm
  Diff hunk: N/A (syscall mapping)
  Observed delta: syscall targets mapped via cg_syscalls.asm.
  Hypothesis: Syscall table aligns with cg_syscalls.asm for negative indices.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm
  Source mapping (src/ path + line):
  Notes: Full list in reverse_engineering/analysis/cgame_syscall_summary.txt

- Entry batch: Syscall diff summary (Threewave vs Q3A)
  Status: CONFIRMED
  Disasm (Threewave): syscall targets from reverse_engineering/analysis/cgame_call_targets.json
  Disasm (Q3A): syscall targets from reverse_engineering/analysis/cgame_call_targets_q3a.json
  Diff hunk: N/A (syscall diff)
  Observed delta: See only-in lists and call-count deltas for shared syscalls.
  Hypothesis: Threewave uses additional syscalls or paths not present in Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/cgame_syscall_diff_detailed.txt
  Source mapping (src/ path + line):
  Notes: See reverse_engineering/analysis/cgame_syscall_only_lists.txt for only-in lists.

- Entry batch: Function call target diff (Threewave vs Q3A)
  Status: HYPOTHESIS
  Disasm (Threewave): function targets from reverse_engineering/analysis/cgame_call_targets.json
  Disasm (Q3A): function targets from reverse_engineering/analysis/cgame_call_targets_q3a.json
  Diff hunk: N/A (function call diff)
  Observed delta: Function target sets differ and call frequencies shift; see top deltas.
  Hypothesis: Threewave adds or expands core helper functions relative to Q3A.
  Evidence (strings, syscalls, data refs): reverse_engineering/analysis/cgame_function_call_diff.txt
  Source mapping (src/ path + line):
  Notes: See reverse_engineering/analysis/cgame_function_call_diff.json for full data.

## Disassembly Diff Observations (first 15 hunks)
Initial disassembly diff observations from the first 10k instructions.

Hunk 1: @@ -6,16 +6,16 @@
 000005 00000011 OP_LOCAL 20 (0x00000014)
 000006 00000016 OP_LOAD4
 000007 00000017 OP_CONST 0 (0x00000000)
-000008 0000001C OP_LTI 84 (0x00000054)
+000008 0000001C OP_LTI 123 (0x0000007B)
 000009 00000021 OP_LOCAL 20 (0x00000014)
 000010 00000026 OP_LOAD4
-000011 00000027 OP_CONST 5 (0x00000005)
-000012 0000002C OP_GTI 84 (0x00000054)
+000011 00000027 OP_CONST 8 (0x00000008)

Hunk 2: @@ -25,9976 +25,9976 @@
 000024 0000004D OP_LOCAL 52 (0x00000034)
 000025 00000052 OP_LOAD4
 000026 00000053 OP_ARG 12 (0x0000000C)
-000027 00000055 OP_CONST 2512 (0x000009D0)
-000028 0000005A OP_CALL
-000029 0000005B OP_POP
-000030 0000005C OP_CONST 0 (0x00000000)
-000031 00000061 OP_LEAVE 36 (0x00000024)
-000032 00000066 OP_CONST 94 (0x0000005E)
-000033 0000006B OP_JUMP

- Entry batch: Top function call-count deltas (Threewave vs Q3A)
- Entry ID: CGAME-0011
  Status: HYPOTHESIS
  Disasm (Threewave): 031687 000179A1 OP_ENTER 64 (0x00000040)
  Disasm (Q3A): 031687 000170D6 OP_ENTER 8 (0x00000008)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 31687 call delta 6 (tw 8, q3a 2).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: els/powerups/health/medium_cross.md3;  event:%3i 
  Source mapping (src/ path + line): src\bg_misc.c:139
  Notes: target_entry=031687 000179A1 OP_ENTER 64 (0x00000040)

- Entry ID: CGAME-0012
  Status: HYPOTHESIS
  Disasm (Threewave): 049449 000245A9 OP_ENTER 72 (0x00000048)
  Disasm (Q3A): 049449 00023F55 OP_ENTER 132 (0x00000084)
  Diff hunk: N/A (function call delta)
  Observed delta: Target 49449 call delta -1 (tw 1, q3a 2).
  Hypothesis: High divergence call frequency; likely impacted subsystem.
  Evidence (strings, syscalls, data refs): strings near entry: rcat: already overflowed; ize < 1; n: %s != %s
  Source mapping (src/ path + line): src\q_shared.c:819; src\q_shared.c:719; src\q_shared.c:720; src\q_shared.c:556
  Notes: target_entry=049449 000245A9 OP_ENTER 72 (0x00000048)

## Disassembly Diff Observations (top 10 hunks in first 50k)
Largest diff hunks by change count within the first 50k instructions.

Hunk 1 (changes 99942): @@ -25,49976 +25,49976 @@
 000024 0000004D OP_LOCAL 52 (0x00000034)
 000025 00000052 OP_LOAD4
 000026 00000053 OP_ARG 12 (0x0000000C)
-000027 00000055 OP_CONST 2512 (0x000009D0)
-000028 0000005A OP_CALL
-000029 0000005B OP_POP
-000030 0000005C OP_CONST 0 (0x00000000)
-000031 00000061 OP_LEAVE 36 (0x00000024)
-000032 00000066 OP_CONST 94 (0x0000005E)
-000033 0000006B OP_JUMP

Hunk 2 (changes 8): @@ -6,16 +6,16 @@
 000005 00000011 OP_LOCAL 20 (0x00000014)
 000006 00000016 OP_LOAD4
 000007 00000017 OP_CONST 0 (0x00000000)
-000008 0000001C OP_LTI 84 (0x00000054)
+000008 0000001C OP_LTI 123 (0x0000007B)
 000009 00000021 OP_LOCAL 20 (0x00000014)
 000010 00000026 OP_LOAD4
-000011 00000027 OP_CONST 5 (0x00000005)
-000012 0000002C OP_GTI 84 (0x00000054)
+000011 00000027 OP_CONST 8 (0x00000008)

- Entry batch: Call targets ranks 11-20 (from cgame_call_targets.json)
- Entry ID: CGAME-0013
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -35 (trap_S_RegisterSound)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -35 (syscall) is called 65 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -35 -> trap_S_RegisterSound
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0014
  Status: HYPOTHESIS
  Disasm (Threewave): 136413 0006370C OP_ENTER 32032 (0x00007D20)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 136413 (function) is called 65 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Com_sprintf: overflowed bigbuffer; Info_ValueForKey: oversize infostring
  Source mapping (src/ path + line): src\q_shared.c:879; src\q_shared.c:948
  Notes: target_entry=136413 0006370C OP_ENTER 32032 (0x00007D20)

- Entry ID: CGAME-0015
  Status: HYPOTHESIS
  Disasm (Threewave): 135826 00062FCB OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 135826 (function) is called 64 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Q_strncpyz: NULL src; Q_strncpyz: destsize < 1; Q_strcat: already overflowed
  Source mapping (src/ path + line): src\q_shared.c:717; src\q_shared.c:720; src\q_shared.c:819
  Notes: target_entry=135826 00062FCB OP_ENTER 20 (0x00000014)

- Entry ID: CGAME-0016
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -42 (trap_R_AddRefEntityToScene)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -42 (syscall) is called 64 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -42 -> trap_R_AddRefEntityToScene
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0017
  Status: HYPOTHESIS
  Disasm (Threewave): 122192 000593EF OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 122192 (function) is called 62 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lted himself
  Source mapping (src/ path + line): src\bg_lib.c:1154
  Notes: target_entry=122192 000593EF OP_ENTER 12 (0x0000000C)

- Entry ID: CGAME-0018
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -16 (trap_AddCommand)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -16 (syscall) is called 59 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -16 -> trap_AddCommand
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0019
  Status: HYPOTHESIS
  Disasm (Threewave): 136573 000638FA OP_ENTER 8236 (0x0000202C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 136573 (function) is called 59 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: Info_ValueForKey: oversize infostring; Info_RemoveKey: oversize infostring
  Source mapping (src/ path + line): src\q_shared.c:948; src\q_shared.c:1039
  Notes: target_entry=136573 000638FA OP_ENTER 8236 (0x0000202C)

- Entry ID: CGAME-0020
  Status: HYPOTHESIS
  Disasm (Threewave): 028512 00015562 OP_ENTER 48 (0x00000030)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 28512 (function) is called 56 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lag
  Source mapping (src/ path + line): src\ai_cmd.c:86; src\ai_cmd.c:96
  Notes: target_entry=028512 00015562 OP_ENTER 48 (0x00000030)

- Entry ID: CGAME-0021
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -6 (trap_Cvar_Set)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -6 (syscall) is called 53 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -6 -> trap_Cvar_Set
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0022
  Status: HYPOTHESIS
  Disasm (Threewave): 029693 00016316 OP_ENTER 16 (0x00000010)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 29693 (function) is called 53 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: FIGHT!; PTURE!
  Source mapping (src/ path + line):
  Notes: target_entry=029693 00016316 OP_ENTER 16 (0x00000010)

- Entry ID: CGAME-0023
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -30 (trap_S_StartLocalSound)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -30 (syscall) is called 53 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -30 -> trap_S_StartLocalSound
  Source mapping (src/ path + line):
  Notes:

- Entry batch: Call targets ranks 21-40 (from cgame_call_targets.json; rank 21 already listed above)
- Entry ID: CGAME-0024
  Status: HYPOTHESIS
  Disasm (Threewave): 030939 0001716E OP_ENTER 76 (0x0000004C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 30939 (function) is called 50 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: msec = %i; Snap == NULL; whiteBg; syscalls within function: -104 (sin)
  Source mapping (src/ path + line):
  Notes: target_entry=030939 0001716E OP_ENTER 76 (0x0000004C)

- Entry ID: CGAME-0025
  Status: HYPOTHESIS
  Disasm (Threewave): 005094 00003BF5 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 5094 (function) is called 46 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: CG_ConfigString: bad index: %i
  Source mapping (src/ path + line):
  Notes: target_entry=005094 00003BF5 OP_ENTER 20 (0x00000014)

- Entry ID: CGAME-0026
  Status: HYPOTHESIS
  Disasm (Threewave): 029403 00015FC1 OP_ENTER 72 (0x00000048)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 29403 (function) is called 41 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: eady up
  Source mapping (src/ path + line):
  Notes: target_entry=029403 00015FC1 OP_ENTER 72 (0x00000048)

- Entry ID: CGAME-0027
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -38 (trap_R_RegisterModel)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -38 (syscall) is called 39 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -38 -> trap_R_RegisterModel
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0028
  Status: TODO
  Disasm (Threewave): 091345 00043215 OP_ENTER 12 (0x0000000C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 91345 (function) is called 39 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=091345 00043215 OP_ENTER 12 (0x0000000C)

- Entry ID: CGAME-0029
  Status: TODO
  Disasm (Threewave): 129714 0005ECB4 OP_ENTER 40 (0x00000028)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 129714 (function) is called 37 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=129714 0005ECB4 OP_ENTER 40 (0x00000028)

- Entry ID: CGAME-0030
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -7 (trap_Cvar_VariableStringBuffer)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -7 (syscall) is called 32 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -7 -> trap_Cvar_VariableStringBuffer
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0031
  Status: TODO
  Disasm (Threewave): 000538 00000684 OP_ENTER 1048 (0x00000418)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 538 (function) is called 32 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=000538 00000684 OP_ENTER 1048 (0x00000418)

- Entry ID: CGAME-0032
  Status: TODO
  Disasm (Threewave): 136071 000632E7 OP_ENTER 32 (0x00000020)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 136071 (function) is called 32 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=136071 000632E7 OP_ENTER 32 (0x00000020)

- Entry ID: CGAME-0033
  Status: HYPOTHESIS
  Disasm (Threewave): 000486 000005E3 OP_ENTER 1048 (0x00000418)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 486 (function) is called 31 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -2 (trap_Error)
  Source mapping (src/ path + line):
  Notes: target_entry=000486 000005E3 OP_ENTER 1048 (0x00000418)

- Entry ID: CGAME-0034
  Status: HYPOTHESIS
  Disasm (Threewave): 029097 00015C31 OP_ENTER 76 (0x0000004C)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 29097 (function) is called 31 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: lted himself; ^7][ ^1NO:%2i ^7]; Starts in: ^2%i; o choose a team; syscalls within function: -46 (trap_R_SetColor), -102 (memcpy)
  Source mapping (src/ path + line):
  Notes: target_entry=029097 00015C31 OP_ENTER 76 (0x0000004C)

- Entry ID: CGAME-0035
  Status: TODO
  Disasm (Threewave): 064296 0002F2F4 OP_ENTER 68 (0x00000044)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 64296 (function) is called 31 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=064296 0002F2F4 OP_ENTER 68 (0x00000044)

- Entry ID: CGAME-0036
  Status: HYPOTHESIS
  Disasm (Threewave): 132032 00060515 OP_ENTER 52 (0x00000034)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 132032 (function) is called 31 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): syscalls within function: -107 (sqrt)
  Source mapping (src/ path + line):
  Notes: target_entry=132032 00060515 OP_ENTER 52 (0x00000034)

- Entry ID: CGAME-0037
  Status: HYPOTHESIS
  Disasm (Threewave): 029625 00016250 OP_ENTER 48 (0x00000030)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 29625 (function) is called 28 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: eady up
  Source mapping (src/ path + line):
  Notes: target_entry=029625 00016250 OP_ENTER 48 (0x00000030)

- Entry ID: CGAME-0038
  Status: HYPOTHESIS
  Disasm (Threewave): 126252 0005C5EB OP_ENTER 104 (0x00000068)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 126252 (function) is called 27 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): strings near entry: BG_EvaluateTrajectory: unknown trType: %i; syscalls within function: -104 (sin)
  Source mapping (src/ path + line):
  Notes: target_entry=126252 0005C5EB OP_ENTER 104 (0x00000068)

- Entry ID: CGAME-0039
  Status: TODO
  Disasm (Threewave): 112844 00052AE5 OP_ENTER 20 (0x00000014)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 112844 (function) is called 26 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=112844 00052AE5 OP_ENTER 20 (0x00000014)

- Entry ID: CGAME-0040
  Status: TODO
  Disasm (Threewave): 122396 0005964B OP_ENTER 8 (0x00000008)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target 122396 (function) is called 26 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): no string literals or syscalls observed in function scan
  Source mapping (src/ path + line):
  Notes: target_entry=122396 0005964B OP_ENTER 8 (0x00000008)

- Entry ID: CGAME-0041
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -40 (trap_R_RegisterShader)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -40 (syscall) is called 24 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -40 -> trap_R_RegisterShader
  Source mapping (src/ path + line):
  Notes:

- Entry ID: CGAME-0042
  Status: HYPOTHESIS
  Disasm (Threewave): syscall target -15 (trap_SendConsoleCommand)
  Disasm (Q3A):
  Diff hunk: N/A (hot call target)
  Observed delta: Target -15 (syscall) is called 24 times.
  Hypothesis: Core helper or frequently used subsystem; prioritize mapping.
  Evidence (strings, syscalls, data refs): reverse_engineering/reference/cg_syscalls.asm maps -15 -> trap_SendConsoleCommand
  Source mapping (src/ path + line):
  Notes:

