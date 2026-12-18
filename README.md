![Threewave banner](assets/toplogo-b.jpg)

# ThreewaveQ3A-reverse

Reverse engineering and source reconstruction of **ThreewaveQ3A v1.7** (Threewave CTF, CaptureStrike, Classic CTF, Portal, Arena, and UI Enhanced v1.0) for Quake III Arena, validated directly against the retail QVM binaries.

## Reconstruction Status

All three QVM modules (`qagame`, `cgame`, `ui`) build cleanly via `lcc` + `q3asm` and achieve 100% cvar table, `bg_itemlist`, and `cgame` console command parity against retail ThreewaveQ3A v1.7:

| Module | Retail QVM | Built QVM | Instructions (Built / Retail) | Cvars (Matched / Diffs) | Compiled `.lit` Strings |
| --- | ---: | ---: | --- | --- | --- |
| `qagame` | 717,404 B | 697,364 B | 212,695 / 217,747 (97.68%) | 173 / 173 (0 diffs) | 1,938 / 1,957 (99.03%) |
| `cgame` | 461,312 B | 449,728 B | 133,239 / 137,810 (96.68%) | 132 / 132 (0 diffs) | 1,837 / 1,839 (99.89%) |
| `ui` | 538,684 B | 528,972 B | 148,885 / 151,648 (98.18%) | 228 / 228 (0 diffs) | 2,443 / 2,447 (99.84%) |
| **Total** | **1,717,400 B** | **1,676,064 B** | **494,819 / 507,205 (97.56%)** | **533 / 533 (0 diffs)** | **6,218 / 6,243 (99.60%)** |

See [reverse_engineering/notes/reconstruction_manifest.md](reverse_engineering/notes/reconstruction_manifest.md) for the full parity breakdown and feature inventory.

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
