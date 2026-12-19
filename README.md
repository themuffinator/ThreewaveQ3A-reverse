![Threewave banner](assets/toplogo-b.jpg)

# ThreewaveQ3A-reverse

Reverse engineering and source reconstruction of **ThreewaveQ3A v1.7** (Threewave CTF, CaptureStrike, Classic CTF, Portal, Arena, and UI Enhanced v1.0) for Quake III Arena, validated directly against the retail QVM binaries.

## Reconstruction Status

All three QVM modules (`qagame`, `cgame`, `ui`) build cleanly via `lcc` + `q3asm` with **100% cvar table, `bg_itemlist`, and `cgame` console command parity** against retail ThreewaveQ3A v1.7:

- **`qagame.qvm`** has achieved **100% byte-for-byte SHA256 parity** (`9751bad99a2d138f96a9b0436d2ea2d965b86214175dc33e4cea95e059419337`) with the retail ThreewaveQ3A v1.7 binary across all 34 C translation units and 1,033 functions.
- **`cgame.qvm`** has achieved **100% instruction, code-length, function-count, and `.lit` string parity** (within 8 bytes of `.data` and 60 bytes of `.bss`).
- **`ui.qvm`** has achieved **100% byte-for-byte SHA256 parity** (`259fa9a610659b0a3b1c59b0d83100dd234cfe0fa0ae8fb3a891aca3e0c722a7`) with the retail ThreewaveQ3A v1.7 binary across all 55 C translation units and 1,044 functions.

| Module | Retail QVM | Built QVM | Instructions (Built / Retail) | Cvars (Matched / Diffs) | Compiled `.lit` Strings | Parity Status |
| --- | ---: | ---: | --- | --- | --- | --- |
| `qagame` | 717,404 B | 717,404 B | 217,747 / 217,747 (100.00%) | 173 / 173 (0 diffs) | 1,957 / 1,957 (100.00%) | **100% byte-for-byte (SHA256 exact)** |
| `cgame` | 461,312 B | 461,304 B | 137,810 / 137,810 (100.00%) | 132 / 132 (0 diffs) | 1,839 / 1,839 (100.00%) | 100% insns & `.lit` (−8 B `.data`, −60 B `.bss`) |
| `ui` | 538,684 B | 538,684 B | 151,648 / 151,648 (100.00%) | 228 / 228 (0 diffs) | 2,447 / 2,447 (100.00%) | **100% byte-for-byte (SHA256 exact)** |
| **Total** | **1,717,400 B** | **1,717,392 B** | **507,205 / 507,205 (100.00%)** | **533 / 533 (0 diffs)** | **6,243 / 6,243 (100.00%)** | **All structural checks pass** |

See [reverse_engineering/notes/reconstruction_manifest.md](reverse_engineering/notes/reconstruction_manifest.md) for the full section-by-section parity breakdown and feature inventory.

## Repository Layout

- `src/` — Reconstructed ThreewaveQ3A C source, headers, syscall stubs, and `.q3asm` link manifests for `qagame`, `cgame`, and `ui`.
- `ref/` — Read-only reference ground truth: retail Quake III Arena and ThreewaveQ3A v1.7 QVMs (`ref/QVM/`), stock Quake III Arena game source (`ref/SourceCode/`), and ThreewaveQ3A assets/installation files (`ref/Assets/`, `ref/Installation/`).
- `reverse_engineering/` — QVM build, parity verification, and bytecode analysis tools (`tools/`), curated static QVM ground-truth summaries (`analysis/`), QVM v1 format notes (`qvm_format.md`), and mapping notes (`notes/`).
- `assets/` — Repository presentation assets.

## Building QVMs

### Prerequisites
- Python 3.9+
- Quake III Arena QVM toolchain (`lcc` / `q3lcc` and `q3asm`), either on `PATH`, specified via `--lcc` / `--q3asm` (or `Q3_LCC` / `Q3_ASM`), or checked out locally from `id-Software/Quake-III-Arena` under `reverse_engineering/reference/quake3_source/`.

### Build
```bash
# Build all three QVMs into build/{qagame,cgame,ui}/
python reverse_engineering/tools/build_qvms.py

# Build a single module
python reverse_engineering/tools/build_qvms.py qagame
```

### Verify Parity
```bash
# Verify built QVMs against retail ThreewaveQ3A v1.7 QVMs
python reverse_engineering/tools/verify_parity.py
```

## License

This project is licensed under the GNU General Public License v2.0 — see [LICENSE](LICENSE) for details.
