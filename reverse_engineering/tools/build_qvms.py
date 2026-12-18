#!/usr/bin/env python3
"""Build qagame.qvm, cgame.qvm, and ui.qvm from src/ using Q3A lcc + q3asm.

Usage:
  python reverse_engineering/tools/build_qvms.py [qagame] [cgame] [ui]
  python reverse_engineering/tools/build_qvms.py --out-dir build --lcc /path/to/lcc --q3asm /path/to/q3asm
"""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
from typing import Dict, List, Optional, Tuple

REPO_ROOT = Path(__file__).resolve().parents[2]
SRC_DIR = REPO_ROOT / "src"
DEFAULT_OUT_DIR = REPO_ROOT / "build"

MODULES: Dict[str, Tuple[str, List[str], str]] = {
    "qagame": ("game.q3asm", [], "qagame"),
    "cgame": ("cgame.q3asm", ["-DCGAME"], "cgame"),
    "ui": ("ui.q3asm", ["-DUI"], "ui"),
}


def find_tool(
    explicit: Optional[Path],
    env_var: str,
    path_names: List[str],
    fallbacks: List[Path],
) -> Optional[Path]:
    if explicit is not None:
        return explicit if explicit.is_file() else None

    env_val = os.environ.get(env_var)
    if env_val:
        p = Path(env_val)
        if p.is_file():
            return p

    for name in path_names:
        found = shutil.which(name)
        if found:
            return Path(found)

    for candidate in fallbacks:
        if candidate.is_file():
            return candidate

    return None


def resolve_toolchain(
    lcc_arg: Optional[Path], q3asm_arg: Optional[Path]
) -> Tuple[Path, Path]:
    exe = ".exe" if os.name == "nt" else ""
    q3_ref = REPO_ROOT / "reverse_engineering/reference/quake3_source"

    lcc = find_tool(
        lcc_arg,
        "Q3_LCC",
        ["lcc", "q3lcc"],
        [
            q3_ref / f"lcc/bin/lcc{exe}",
            q3_ref / f"lcc/build-win32-x86/lcc{exe}",
            REPO_ROOT / f".agents/temp/tools/lcc{exe}",
        ],
    )
    q3asm = find_tool(
        q3asm_arg,
        "Q3_ASM",
        ["q3asm"],
        [
            REPO_ROOT / f".agents/temp/tools/q3asm{exe}",
            q3_ref / f"q3asm/q3asm{exe}",
            q3_ref / f"lcc/bin/q3asm{exe}",
        ],
    )

    missing = []
    if lcc is None:
        missing.append(
            "lcc (set --lcc / Q3_LCC, add lcc/q3lcc to PATH, or clone id-Software/Quake-III-Arena into reverse_engineering/reference/quake3_source/)"
        )
    if q3asm is None:
        missing.append(
            "q3asm (set --q3asm / Q3_ASM, add q3asm to PATH, or build q3asm from Quake-III-Arena/q3asm)"
        )
    if missing:
        for msg in missing:
            print(f"ERROR: Missing required QVM tool: {msg}", file=sys.stderr)
        raise SystemExit(2)

    return lcc, q3asm


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build_module(
    name: str,
    q3asm_file: str,
    extra_defines: List[str],
    out_name: str,
    lcc: Path,
    q3asm: Path,
    out_root: Path,
    jobs: int,
) -> bool:
    out_dir = out_root / name
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    manifest = SRC_DIR / q3asm_file
    if not manifest.is_file():
        print(f"[{name}] ERROR: missing manifest {manifest}", file=sys.stderr)
        return False

    asm_entries: List[str] = []
    c_files: List[str] = []
    for raw in manifest.read_text(encoding="ascii").splitlines():
        line = raw.strip()
        if not line or line.startswith("-o"):
            continue
        if line.startswith(".."):
            base = line.replace("..\\", "").replace("../", "")
            asm_src = SRC_DIR / f"{base}.asm"
            if not asm_src.is_file():
                print(f"[{name}] ERROR: missing syscall asm {asm_src}", file=sys.stderr)
                return False
            shutil.copy2(asm_src, out_dir / f"{base}.asm")
            asm_entries.append(base)
        else:
            c_files.append(line)
            asm_entries.append(line)

    env = os.environ.copy()
    env["PATH"] = str(lcc.parent) + os.pathsep + env.get("PATH", "")

    def compile_one(stem: str) -> Tuple[str, int, str, str]:
        c_path = SRC_DIR / f"{stem}.c"
        cmd = [
            str(lcc),
            "-DQ3_VM",
            "-S",
            "-Wf-target=bytecode",
            "-Wf-g",
            f"-I{SRC_DIR}",
        ] + extra_defines + [str(c_path)]
        res = subprocess.run(cmd, cwd=out_dir, env=env, capture_output=True, text=True)
        return stem, res.returncode, res.stdout, res.stderr

    errors = []
    warnings = []
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        for stem, rc, out, err in pool.map(compile_one, c_files):
            combined = (out + "\n" + err).strip()
            if rc != 0:
                errors.append((stem, rc, combined))
            elif combined:
                warnings.append((stem, combined))

    if warnings:
        print(f"[{name}] WARNINGS ({len(warnings)} files):")
        for stem, text in warnings:
            print(f"  --- {stem}.c ---")
            for line in text.splitlines()[:10]:
                print(f"    {line}")

    if errors:
        print(f"[{name}] COMPILE FAILED ({len(errors)} files):", file=sys.stderr)
        for stem, rc, text in errors[:10]:
            print(f"  --- {stem}.c (rc={rc}) ---", file=sys.stderr)
            for line in text.splitlines()[:15]:
                if line.strip():
                    print(f"    {line}", file=sys.stderr)
        return False

    q3asm_cfg = out_dir / f"{name}.q3asm"
    q3asm_cfg.write_text(
        f'-o "{out_name}"\n' + "\n".join(asm_entries) + "\n",
        encoding="ascii",
        newline="\n",
    )

    res = subprocess.run([str(q3asm), "-f", name], cwd=out_dir, capture_output=True, text=True)
    qvm_path = out_dir / f"{out_name}.qvm"
    if res.returncode != 0 or not qvm_path.is_file():
        print(f"[{name}] Q3ASM FAILED (rc={res.returncode}):", file=sys.stderr)
        if res.stdout:
            print(res.stdout[-2000:], file=sys.stderr)
        if res.stderr:
            print(res.stderr[-2000:], file=sys.stderr)
        return False

    size = qvm_path.stat().st_size
    digest = sha256_file(qvm_path)
    print(f"[{name}] SUCCESS -> {qvm_path} ({size:,} B, sha256={digest[:16]}...)")
    return True


def parse_args(argv: Optional[List[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Build ThreewaveQ3A QVM modules (qagame, cgame, ui) from src/."
    )
    parser.add_argument(
        "modules",
        nargs="*",
        metavar="MODULE",
        help=f"Modules to build ({', '.join(MODULES.keys())}; default: all three).",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=DEFAULT_OUT_DIR,
        help=f"Output directory for intermediate asm/map and QVM files (default: {DEFAULT_OUT_DIR}).",
    )
    parser.add_argument("--lcc", type=Path, default=None, help="Path to lcc / q3lcc executable.")
    parser.add_argument("--q3asm", type=Path, default=None, help="Path to q3asm executable.")
    parser.add_argument(
        "--jobs",
        type=int,
        default=min(8, os.cpu_count() or 4),
        help="Parallel compiler workers (default: min(8, cpu_count)).",
    )
    return parser.parse_args(argv)


def main(argv: Optional[List[str]] = None) -> int:
    args = parse_args(argv)
    invalid = [m for m in args.modules if m not in MODULES]
    if invalid:
        print(
            f"ERROR: Unknown module(s): {', '.join(invalid)} (choose from {', '.join(MODULES.keys())})",
            file=sys.stderr,
        )
        return 2
    targets = args.modules if args.modules else list(MODULES.keys())
    lcc, q3asm = resolve_toolchain(args.lcc, args.q3asm)

    ok = True
    for name in targets:
        q3asm_file, defines, out_name = MODULES[name]
        ok &= build_module(
            name=name,
            q3asm_file=q3asm_file,
            extra_defines=defines,
            out_name=out_name,
            lcc=lcc,
            q3asm=q3asm,
            out_root=args.out_dir.resolve(),
            jobs=args.jobs,
        )
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
