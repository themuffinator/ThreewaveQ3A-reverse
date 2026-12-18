# Reverse Engineering Workspace

This directory holds the tooling, compact static QVM ground-truth analyses, and mapping notes for reverse engineering ThreewaveQ3A v1.7 against retail Quake III Arena QVMs (`ref/QVM/`).
Never modify anything under `ref/`.

## Layout

- `reverse_engineering/tools/`: Python scripts for building QVMs, verifying parity, and inspecting QVM bytecode:
  - `build_qvms.py` — compiles `src/` into `build/{qagame,cgame,ui}/{qagame,cgame,ui}.qvm` via `lcc` + `q3asm`.
  - `verify_parity.py` — verifies built QVMs against `ref/QVM/ThreewaveQ3/*.qvm` (sizes, instruction counts, cvar tables, `bg_itemlist`, `cgame` console commands, and compiled `.lit` strings).
  - `qvm_analyze.py` — summarizes, disassembles, and diffs QVM files.
  - `qvm_extract_cvar_table.py` — extracts contiguous `cvarTable` arrays from QVM `.data`/`.lit` sections.
  - `qvm_extract_cvar_cmds.py` — extracts `trap_Cvar_Register` and `trap_AddCommand` call sites.
- `reverse_engineering/analysis/`: compact static ground-truth summaries, syscall maps/diffs, call-target summaries, and extracted retail ThreewaveQ3A cvar tables (`{qagame,cgame,ui}_cvar_table_extracted.json`). Heavy generated disassemblies (`*_disasm*.txt`) are intentionally excluded from git and can be regenerated on demand via `qvm_analyze.py disasm`.
- `reverse_engineering/notes/`:
  - `reconstruction_manifest.md` — authoritative build & parity status and reconstructed feature inventory.
  - `{qagame,cgame,ui}_mapping.md` — archival initial disassembly-mapping logs.
- `reverse_engineering/qvm_format.md`: reference notes on the Quake III Arena QVM v1 binary format.
- `reverse_engineering/reference/quake3_source/` *(gitignored, optional local checkout)*: local clone of `id-Software/Quake-III-Arena` used when providing stock `lcc` / `q3asm` toolchain binaries.

## Workflow

1. Build all three QVMs from `src/`:
   ```bash
   python reverse_engineering/tools/build_qvms.py
   ```
2. Verify structural and behavioral parity against retail ThreewaveQ3A v1.7 QVMs:
   ```bash
   python reverse_engineering/tools/verify_parity.py
   # Optional: show missing/extra .lit strings or emit a JSON report
   python reverse_engineering/tools/verify_parity.py --verbose --json .agents/temp/parity_report.json
   ```
3. Inspect, diff, or disassemble individual retail/built QVMs on demand:
   ```bash
   python reverse_engineering/tools/qvm_analyze.py summary ref/QVM/ThreewaveQ3/qagame.qvm
   python reverse_engineering/tools/qvm_analyze.py diff ref/QVM/ThreewaveQ3/qagame.qvm build/qagame/qagame.qvm
   python reverse_engineering/tools/qvm_analyze.py disasm ref/QVM/ThreewaveQ3/qagame.qvm --out .agents/temp/qagame_disasm.txt
   ```
