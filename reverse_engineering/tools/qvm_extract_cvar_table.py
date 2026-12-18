#!/usr/bin/env python3
"""
Extract cvarTable entries from a QVM data segment.

Usage:
  qvm_extract_cvar_table.py <qvm> --out <out> [--entry-size N] [--anchor NAME] [--min-run N]
"""
from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path
from typing import Dict, List, Optional, Tuple

VM_MAGIC = 0x12721444
VM_MAGIC_VER2 = 0x12721445


def _read_header(raw: bytes, path: Path) -> Tuple[int, int, int, int, int, int, int, int, Optional[int]]:
    if len(raw) < 32:
        raise ValueError(f"{path}: file too small to contain QVM header")

    vm_magic = struct.unpack_from("<I", raw, 0)[0]
    if vm_magic == VM_MAGIC_VER2:
        if len(raw) < 36:
            raise ValueError(f"{path}: VM_MAGIC_VER2 header is truncated")
        fields = struct.unpack_from("<9I", raw, 0)
        return (*fields,)
    if vm_magic != VM_MAGIC:
        raise ValueError(f"{path}: unknown vmMagic 0x{vm_magic:08X}")

    fields = struct.unpack_from("<8I", raw, 0)
    return (*fields, None)


def read_qvm(path: Path) -> Dict[str, object]:
    raw = path.read_bytes()
    (
        vm_magic,
        instruction_count,
        code_offset,
        code_length,
        data_offset,
        data_length,
        lit_length,
        bss_length,
        jtrg_length,
    ) = _read_header(raw, path)

    code_start = code_offset
    code_end = code_start + code_length
    data_start = data_offset
    data_end = data_start + data_length
    lit_start = data_end
    lit_end = lit_start + lit_length

    if code_end > len(raw):
        raise ValueError(f"{path}: code section extends beyond file length")
    if lit_end > len(raw):
        raise ValueError(f"{path}: data/lit section extends beyond file length")

    return {
        "path": path,
        "raw": raw,
        "data": raw[data_start:data_end],
        "lit": raw[lit_start:lit_end],
        "data_length": data_length,
        "lit_length": lit_length,
        "vm_magic": vm_magic,
        "instruction_count": instruction_count,
        "code_offset": code_offset,
        "code_length": code_length,
        "data_offset": data_offset,
        "bss_length": bss_length,
        "jtrg_length": jtrg_length,
    }


def read_lit_string(data_length: int, lit: bytes, ptr: int) -> Optional[str]:
    if ptr < data_length or ptr >= data_length + len(lit):
        return None
    offset = ptr - data_length
    end = lit.find(b"\x00", offset)
    if end == -1:
        return None
    raw = lit[offset:end]
    try:
        return raw.decode("ascii")
    except UnicodeDecodeError:
        return raw.decode("latin-1")


def extract_entries(
    data: bytes,
    lit: bytes,
    data_length: int,
    entry_size: int,
    fields: int,
) -> List[Dict[str, object]]:
    entries: List[Dict[str, object]] = []
    name_re = re.compile(r"^[A-Za-z0-9_]+$")

    for offset in range(0, len(data) - entry_size + 1, 4):
        values = struct.unpack_from(f"<{fields}i", data, offset)
        vmcvar_ptr = values[0]
        name_ptr = values[1]
        default_ptr = values[2]
        flags = values[3]

        name = read_lit_string(data_length, lit, name_ptr)
        if name is None or not name or not name_re.match(name):
            continue
        default = read_lit_string(data_length, lit, default_ptr)
        if default is None:
            continue

        entry = {
            "data_offset": offset,
            "vmcvar_ptr": vmcvar_ptr,
            "name": name,
            "default": default,
            "flags": flags,
        }
        if fields >= 5:
            entry["modification_count"] = values[4]
        if fields >= 6:
            entry["track_change"] = values[5]
        if fields >= 7:
            entry["team_shader"] = values[6]

        entries.append(entry)

    return entries


def select_run(
    entries: List[Dict[str, object]],
    entry_size: int,
    anchor: Optional[str],
    min_run: int,
) -> List[Dict[str, object]]:
    entries = sorted(entries, key=lambda e: e["data_offset"])
    runs: List[List[Dict[str, object]]] = []
    current: List[Dict[str, object]] = []

    for entry in entries:
        if not current:
            current = [entry]
            continue
        if entry["data_offset"] == current[-1]["data_offset"] + entry_size:
            current.append(entry)
        else:
            runs.append(current)
            current = [entry]
    if current:
        runs.append(current)

    if anchor:
        for run in runs:
            if any(e["name"] == anchor for e in run):
                if len(run) >= min_run:
                    return run
                raise ValueError(f"anchor run for '{anchor}' shorter than min_run {min_run}")
        raise ValueError(f"anchor '{anchor}' not found in any run")

    runs = [run for run in runs if len(run) >= min_run]
    if not runs:
        raise ValueError("no runs meet min_run")
    return max(runs, key=len)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Extract QVM cvar table entries")
    parser.add_argument("qvm", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--entry-size", type=int, default=16)
    parser.add_argument("--anchor", type=str, default=None)
    parser.add_argument("--min-run", type=int, default=8)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    image = read_qvm(args.qvm)
    entry_size = args.entry_size
    if entry_size % 4 != 0:
        raise ValueError("entry-size must be a multiple of 4")
    fields = entry_size // 4

    entries = extract_entries(
        image["data"],
        image["lit"],
        image["data_length"],
        entry_size,
        fields,
    )

    run = select_run(entries, entry_size, args.anchor, args.min_run)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(run, indent=2), encoding="ascii")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
