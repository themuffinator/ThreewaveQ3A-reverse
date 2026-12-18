#!/usr/bin/env python3
"""Verify built ThreewaveQ3A QVMs against retail ThreewaveQ3A v1.7 ground truth.

Checks:
  - QVM header layout, file sizes, and instruction counts
  - Cvar table parity (count, names, defaults, flags) across qagame, cgame, ui
  - bg_itemlist field-for-field parity across all three modules
  - cgame console commands[] table parity
  - Compiled .lit string coverage (matched / retail, missing, extra)

Usage:
  python reverse_engineering/tools/verify_parity.py
  python reverse_engineering/tools/verify_parity.py --build-dir build --verbose
  python reverse_engineering/tools/verify_parity.py --json build/parity_report.json
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import struct
import sys
from typing import Any, Dict, List, Optional, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[1]
DEFAULT_BUILD_DIR = REPO_ROOT / "build"
DEFAULT_RETAIL_DIR = REPO_ROOT / "ref/QVM/ThreewaveQ3"

sys.path.insert(0, str(SCRIPT_DIR))
import qvm_extract_cvar_table as cvar_tool  # noqa: E402

VM_MAGIC = 0x12721444
VM_MAGIC_VER2 = 0x12721445
OP_IMM4 = {3, 4, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 34}

CVAR_SPECS: Dict[str, Tuple[int, str]] = {
    "qagame": (28, "gamename"),
    "cgame": (16, "cg_ignore"),
    "ui": (16, "ui_ffa_fraglimit"),
}


def load_qvm(path: Path) -> Dict[str, Any]:
    raw = path.read_bytes()
    magic = struct.unpack_from("<I", raw, 0)[0]
    if magic == VM_MAGIC_VER2:
        fields = struct.unpack_from("<9I", raw, 0)
        _, icnt, coff, clen, doff, dlen, llen, blen, _ = fields
    elif magic == VM_MAGIC:
        fields = struct.unpack_from("<8I", raw, 0)
        _, icnt, coff, clen, doff, dlen, llen, blen = fields
    else:
        raise ValueError(f"{path}: unknown vmMagic 0x{magic:08X}")

    code = raw[coff : coff + clen]
    mem = raw[doff : doff + dlen + llen]

    starts = set()
    pos = 0
    ip = 0
    while pos < len(code) and ip < icnt:
        op = code[pos]
        pos += 1
        if op in OP_IMM4:
            pos += 4
        elif op == 33:
            pos += 1
        if op == 3:
            starts.add(ip)
        ip += 1

    lit_strings: Dict[int, str] = {}
    p = dlen
    end_mem = len(mem)
    while p < end_mem:
        e = mem.find(b"\x00", p)
        if e == -1:
            e = end_mem
        if e > p:
            chunk = mem[p:e]
            try:
                lit_strings[p] = chunk.decode("ascii")
            except UnicodeDecodeError:
                lit_strings[p] = chunk.decode("latin-1")
        p = e + 1

    return {
        "path": str(path),
        "file_size": len(raw),
        "icnt": icnt,
        "clen": clen,
        "dlen": dlen,
        "llen": llen,
        "blen": blen,
        "mem": mem,
        "func_starts": starts,
        "lit_strings": lit_strings,
    }


def get_cstr(qvm: Dict[str, Any], ptr: int) -> Optional[str]:
    if ptr == 0:
        return None
    mem = qvm["mem"]
    if 0 <= ptr < len(mem):
        e = mem.find(b"\x00", ptr)
        if e != -1:
            return mem[ptr:e].decode("ascii", "replace")
    return f"<bad@{ptr}>"


def find_bg_itemlist(qvm: Dict[str, Any]) -> Optional[int]:
    mem = qvm["mem"]
    target = next((p for p, s in qvm["lit_strings"].items() if s == "item_armor_shard"), None)
    if target is None:
        return None
    for off in range(0, qvm["dlen"] - 52, 4):
        if struct.unpack_from("<I", mem, off)[0] == target:
            if off >= 52 and struct.unpack_from("<I", mem, off - 52)[0] == 0:
                return off - 52
    return None


def parse_bg_itemlist(qvm: Dict[str, Any], base: int) -> List[Dict[str, Any]]:
    items = []
    mem = qvm["mem"]
    off = base + 52
    idx = 1
    while off + 52 <= qvm["dlen"]:
        vals = struct.unpack_from("<13I", mem, off)
        if vals[0] == 0:
            break
        items.append(
            {
                "idx": idx,
                "classname": get_cstr(qvm, vals[0]),
                "pickup_sound": get_cstr(qvm, vals[1]),
                "world_model": [
                    get_cstr(qvm, vals[2]),
                    get_cstr(qvm, vals[3]),
                    get_cstr(qvm, vals[4]),
                    get_cstr(qvm, vals[5]),
                ],
                "icon": get_cstr(qvm, vals[6]),
                "pickup_name": get_cstr(qvm, vals[7]),
                "quantity": struct.unpack_from("<i", mem, off + 32)[0],
                "giType": vals[9],
                "giTag": vals[10],
                "precaches": get_cstr(qvm, vals[11]),
                "sounds": get_cstr(qvm, vals[12]),
            }
        )
        off += 52
        idx += 1
    return items


def extract_cvar_table(path: Path, entry_size: int, anchor: str) -> List[Dict[str, Any]]:
    img = cvar_tool.read_qvm(path)
    entries = cvar_tool.extract_entries(
        img["data"], img["lit"], img["data_length"], entry_size, entry_size // 4
    )
    return cvar_tool.select_run(entries, entry_size, anchor, min_run=8)


def compare_cvars(
    retail_path: Path, built_path: Path, entry_size: int, anchor: str
) -> Dict[str, Any]:
    r_list = extract_cvar_table(retail_path, entry_size, anchor)
    b_list = extract_cvar_table(built_path, entry_size, anchor)

    r_map = {e["name"]: e for e in r_list}
    b_map = {e["name"]: e for e in b_list}

    missing = sorted(set(r_map) - set(b_map))
    extra = sorted(set(b_map) - set(r_map))
    mismatched = []
    for name in sorted(set(r_map) & set(b_map)):
        re_entry = r_map[name]
        be_entry = b_map[name]
        diffs = {}
        for field in ("default", "flags", "track_change", "team_shader"):
            if field in re_entry and re_entry[field] != be_entry.get(field):
                diffs[field] = {"retail": re_entry[field], "built": be_entry.get(field)}
        if diffs:
            mismatched.append({"name": name, "diffs": diffs})

    return {
        "retail_count": len(r_list),
        "built_count": len(b_list),
        "missing": missing,
        "extra": extra,
        "mismatched": mismatched,
        "diff_count": len(missing) + len(extra) + len(mismatched),
    }


def extract_cgame_commands(qvm: Dict[str, Any]) -> List[str]:
    tg_ptr = next((p for p, s in qvm["lit_strings"].items() if s == "testgun"), None)
    if tg_ptr is None:
        return []
    mem = qvm["mem"]
    base = next(
        (
            off
            for off in range(0, qvm["dlen"] - 8, 4)
            if struct.unpack_from("<I", mem, off)[0] == tg_ptr
        ),
        None,
    )
    if base is None:
        return []

    cmds = []
    off = base
    while off + 8 <= qvm["dlen"]:
        p_str, fn_addr = struct.unpack_from("<2I", mem, off)
        name = get_cstr(qvm, p_str)
        if not name or fn_addr not in qvm["func_starts"]:
            break
        cmds.append(name)
        off += 8
    return cmds


def verify_module(
    mod: str, retail_path: Path, built_path: Path
) -> Tuple[Dict[str, Any], List[str]]:
    failures: List[str] = []
    rq = load_qvm(retail_path)
    bq = load_qvm(built_path)

    entry_size, anchor = CVAR_SPECS[mod]
    cvar_res = compare_cvars(retail_path, built_path, entry_size, anchor)
    if cvar_res["diff_count"] != 0:
        failures.append(f"[{mod}] cvar parity failed ({cvar_res['diff_count']} diffs)")

    rb = find_bg_itemlist(rq)
    bb = find_bg_itemlist(bq)
    if rb is None or bb is None:
        item_res = {"retail_count": 0, "built_count": 0, "diff_count": -1}
        failures.append(f"[{mod}] bg_itemlist not found (retail={rb}, built={bb})")
    else:
        ri = parse_bg_itemlist(rq, rb)
        bi = parse_bg_itemlist(bq, bb)
        item_diffs = [
            i + 1
            for i in range(max(len(ri), len(bi)))
            if (ri[i] if i < len(ri) else None) != (bi[i] if i < len(bi) else None)
        ]
        item_res = {
            "retail_count": len(ri),
            "built_count": len(bi),
            "diff_count": len(item_diffs),
            "diff_indices": item_diffs,
        }
        if item_diffs:
            failures.append(f"[{mod}] bg_itemlist mismatch at items {item_diffs}")

    r_lits = set(rq["lit_strings"].values())
    b_lits = set(bq["lit_strings"].values())
    matched_lits = r_lits & b_lits
    missing_lits = sorted(r_lits - b_lits)
    extra_lits = sorted(b_lits - r_lits)

    result: Dict[str, Any] = {
        "retail_size": rq["file_size"],
        "built_size": bq["file_size"],
        "retail_instructions": rq["icnt"],
        "built_instructions": bq["icnt"],
        "instruction_pct": round(100.0 * bq["icnt"] / rq["icnt"], 2),
        "retail_data": rq["dlen"],
        "built_data": bq["dlen"],
        "retail_lit": rq["llen"],
        "built_lit": bq["llen"],
        "retail_bss": rq["blen"],
        "built_bss": bq["blen"],
        "cvars": cvar_res,
        "bg_itemlist": item_res,
        "lit_strings": {
            "retail": len(r_lits),
            "built": len(b_lits),
            "matched": len(matched_lits),
            "pct": round(100.0 * len(matched_lits) / len(r_lits), 2),
            "missing": missing_lits,
            "extra": extra_lits,
        },
    }

    if mod == "cgame":
        r_cmds = extract_cgame_commands(rq)
        b_cmds = extract_cgame_commands(bq)
        cmd_missing = sorted(set(r_cmds) - set(b_cmds))
        cmd_extra = sorted(set(b_cmds) - set(r_cmds))
        result["cgame_commands"] = {
            "retail_count": len(r_cmds),
            "built_count": len(b_cmds),
            "missing": cmd_missing,
            "extra": cmd_extra,
        }
        if cmd_missing or cmd_extra or len(r_cmds) != len(b_cmds):
            failures.append(
                f"[cgame] commands[] mismatch (missing={cmd_missing}, extra={cmd_extra})"
            )

    return result, failures


def parse_args(argv: Optional[List[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Verify built ThreewaveQ3A QVMs against retail v1.7 QVMs."
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=DEFAULT_BUILD_DIR,
        help=f"Directory containing built <mod>/<mod>.qvm files (default: {DEFAULT_BUILD_DIR}).",
    )
    parser.add_argument(
        "--retail-dir",
        type=Path,
        default=DEFAULT_RETAIL_DIR,
        help=f"Directory containing retail ThreewaveQ3A QVMs (default: {DEFAULT_RETAIL_DIR}).",
    )
    parser.add_argument(
        "--verbose",
        action="store_true",
        help="Print missing/extra compiled .lit strings for each module.",
    )
    parser.add_argument(
        "--json",
        type=Path,
        default=None,
        help="Optional path to write full JSON parity report.",
    )
    return parser.parse_args(argv)


def main(argv: Optional[List[str]] = None) -> int:
    args = parse_args(argv)
    report: Dict[str, Any] = {"modules": {}, "failures": []}

    tot_r_size = tot_b_size = 0
    tot_r_ins = tot_b_ins = 0
    tot_r_cvars = tot_b_cvars = tot_cvar_diffs = 0
    tot_r_lits = tot_m_lits = 0

    for mod in ("qagame", "cgame", "ui"):
        retail_path = args.retail_dir / f"{mod}.qvm"
        built_path = args.build_dir / mod / f"{mod}.qvm"
        if not retail_path.is_file():
            print(f"ERROR: Missing retail QVM: {retail_path}", file=sys.stderr)
            return 2
        if not built_path.is_file():
            print(
                f"ERROR: Missing built QVM: {built_path} (run build_qvms.py first)",
                file=sys.stderr,
            )
            return 2

        res, failures = verify_module(mod, retail_path, built_path)
        report["modules"][mod] = res
        report["failures"].extend(failures)

        tot_r_size += res["retail_size"]
        tot_b_size += res["built_size"]
        tot_r_ins += res["retail_instructions"]
        tot_b_ins += res["built_instructions"]
        tot_r_cvars += res["cvars"]["retail_count"]
        tot_b_cvars += res["cvars"]["built_count"]
        tot_cvar_diffs += res["cvars"]["diff_count"]
        tot_r_lits += res["lit_strings"]["retail"]
        tot_m_lits += res["lit_strings"]["matched"]

        print(
            f"[{mod:6s}] size={res['built_size']:>7,}/{res['retail_size']:>7,} B | "
            f"insns={res['built_instructions']:>7,}/{res['retail_instructions']:>7,} ({res['instruction_pct']:5.2f}%) | "
            f"cvars={res['cvars']['built_count']}/{res['cvars']['retail_count']} ({res['cvars']['diff_count']} diffs) | "
            f"items={res['bg_itemlist']['built_count']}/{res['bg_itemlist']['retail_count']} ({res['bg_itemlist']['diff_count']} diffs) | "
            f"lit={res['lit_strings']['matched']:,}/{res['lit_strings']['retail']:,} ({res['lit_strings']['pct']:5.2f}%)"
        )
        if mod == "cgame":
            cc = res["cgame_commands"]
            print(
                f"         cgame commands[]={cc['built_count']}/{cc['retail_count']} "
                f"(missing={len(cc['missing'])}, extra={len(cc['extra'])})"
            )
        if args.verbose:
            print(f"         missing .lit ({len(res['lit_strings']['missing'])}):")
            for s in res["lit_strings"]["missing"]:
                print(f"           - {s!r}")
            print(f"         extra .lit ({len(res['lit_strings']['extra'])}):")
            for s in res["lit_strings"]["extra"]:
                print(f"           + {s!r}")

    print("-" * 108)
    print(
        f"[TOTAL ] size={tot_b_size:>7,}/{tot_r_size:>7,} B | "
        f"insns={tot_b_ins:>7,}/{tot_r_ins:>7,} ({100.0 * tot_b_ins / tot_r_ins:5.2f}%) | "
        f"cvars={tot_b_cvars}/{tot_r_cvars} ({tot_cvar_diffs} diffs) | "
        f"lit={tot_m_lits:,}/{tot_r_lits:,} ({100.0 * tot_m_lits / tot_r_lits:5.2f}%)"
    )

    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    if report["failures"]:
        print("\nPARITY FAILURES:", file=sys.stderr)
        for msg in report["failures"]:
            print(f"  - {msg}", file=sys.stderr)
        return 1

    print("\nALL STRUCTURAL PARITY CHECKS PASSED.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
