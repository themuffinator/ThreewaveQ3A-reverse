#!/usr/bin/env python3
"""
Extract cvar registrations and command registrations from QVM bytecode.

Usage:
  qvm_extract_cvar_cmds.py <qvm> --syscall-map <map.json> --out <out.json>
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

OPCODE_NAMES = [
    "OP_UNDEF",
    "OP_IGNORE",
    "OP_BREAK",
    "OP_ENTER",
    "OP_LEAVE",
    "OP_CALL",
    "OP_PUSH",
    "OP_POP",
    "OP_CONST",
    "OP_LOCAL",
    "OP_JUMP",
    "OP_EQ",
    "OP_NE",
    "OP_LTI",
    "OP_LEI",
    "OP_GTI",
    "OP_GEI",
    "OP_LTU",
    "OP_LEU",
    "OP_GTU",
    "OP_GEU",
    "OP_EQF",
    "OP_NEF",
    "OP_LTF",
    "OP_LEF",
    "OP_GTF",
    "OP_GEF",
    "OP_LOAD1",
    "OP_LOAD2",
    "OP_LOAD4",
    "OP_STORE1",
    "OP_STORE2",
    "OP_STORE4",
    "OP_ARG",
    "OP_BLOCK_COPY",
    "OP_SEX8",
    "OP_SEX16",
    "OP_NEGI",
    "OP_ADD",
    "OP_SUB",
    "OP_DIVI",
    "OP_DIVU",
    "OP_MODI",
    "OP_MODU",
    "OP_MULI",
    "OP_MULU",
    "OP_BAND",
    "OP_BOR",
    "OP_BXOR",
    "OP_BCOM",
    "OP_LSH",
    "OP_RSHI",
    "OP_RSHU",
    "OP_NEGF",
    "OP_ADDF",
    "OP_SUBF",
    "OP_DIVF",
    "OP_MULF",
    "OP_CVIF",
    "OP_CVFI",
]

OPCODE_NAME_BY_INDEX = {i: name for i, name in enumerate(OPCODE_NAMES)}

IMM32_OPS = {
    "OP_ENTER",
    "OP_CONST",
    "OP_LOCAL",
    "OP_LEAVE",
    "OP_EQ",
    "OP_NE",
    "OP_LTI",
    "OP_LEI",
    "OP_GTI",
    "OP_GEI",
    "OP_LTU",
    "OP_LEU",
    "OP_GTU",
    "OP_GEU",
    "OP_EQF",
    "OP_NEF",
    "OP_LTF",
    "OP_LEF",
    "OP_GTF",
    "OP_GEF",
    "OP_BLOCK_COPY",
}

IMM8_OPS = {"OP_ARG"}

PRINTABLE = set(range(0x20, 0x7F))
CVAR_NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


class QvmImage:
    def __init__(self, raw: bytes, code: bytes, memory: bytes, instruction_count: int):
        self.raw = raw
        self.code = code
        self.memory = memory
        self.instruction_count = instruction_count


def read_qvm(path: Path) -> QvmImage:
    raw = path.read_bytes()
    if len(raw) < 32:
        raise ValueError(f"{path}: file too small to contain QVM header")

    vm_magic = struct.unpack_from("<I", raw, 0)[0]
    if vm_magic == VM_MAGIC_VER2:
        if len(raw) < 36:
            raise ValueError(f"{path}: VM_MAGIC_VER2 header is truncated")
        fields = struct.unpack_from("<9I", raw, 0)
        (
            _vm_magic,
            instruction_count,
            code_offset,
            code_length,
            data_offset,
            data_length,
            lit_length,
            _bss_length,
            _jtrg_length,
        ) = fields
    elif vm_magic == VM_MAGIC:
        fields = struct.unpack_from("<8I", raw, 0)
        (
            _vm_magic,
            instruction_count,
            code_offset,
            code_length,
            data_offset,
            data_length,
            lit_length,
            _bss_length,
        ) = fields
    else:
        raise ValueError(f"{path}: unknown vmMagic 0x{vm_magic:08X}")

    code = raw[code_offset : code_offset + code_length]
    data_start = data_offset
    lit_start = data_offset + data_length
    memory = raw[data_start : lit_start + lit_length]
    return QvmImage(raw=raw, code=code, memory=memory, instruction_count=instruction_count)


def decode_instructions(image: QvmImage) -> List[Tuple[str, Optional[int], int]]:
    code = image.code
    instructions: List[Tuple[str, Optional[int], int]] = []
    byte_pc = 0
    for _idx in range(image.instruction_count):
        if byte_pc >= len(code):
            break
        op = code[byte_pc]
        op_name = OPCODE_NAME_BY_INDEX.get(op, f"OP_UNKNOWN_{op:02X}")
        start_pc = byte_pc
        byte_pc += 1
        operand: Optional[int] = None
        if op_name in IMM32_OPS:
            if byte_pc + 4 > len(code):
                break
            operand = struct.unpack_from("<i", code, byte_pc)[0]
            byte_pc += 4
        elif op_name in IMM8_OPS:
            if byte_pc >= len(code):
                break
            operand = code[byte_pc]
            byte_pc += 1
        instructions.append((op_name, operand, start_pc))
    return instructions


def read_string_at(memory: bytes, offset: int) -> Optional[str]:
    if offset < 0 or offset >= len(memory):
        return None
    end = offset
    while end < len(memory) and memory[end] != 0:
        b = memory[end]
        if b not in PRINTABLE:
            return None
        end += 1
    if end == offset:
        return None
    try:
        return memory[offset:end].decode("ascii")
    except Exception:
        return None


def infer_cvar_name(strings: List[str]) -> Optional[str]:
    for s in strings:
        if not CVAR_NAME_RE.match(s):
            continue
        if s.isdigit():
            continue
        return s
    return None


def extract_calls(
    instructions: List[Tuple[str, Optional[int], int]],
    memory: bytes,
    syscall_targets: Dict[int, str],
    window: int = 40,
) -> Dict[str, List[Dict]]:
    call_records = {"trap_Cvar_Register": [], "trap_AddCommand": []}

    for idx in range(1, len(instructions)):
        op_name, _operand, _pc = instructions[idx]
        if op_name != "OP_CALL":
            continue
        prev_op, prev_operand, _prev_pc = instructions[idx - 1]
        if prev_op != "OP_CONST" or prev_operand is None:
            continue
        target = prev_operand
        target_name = syscall_targets.get(target)
        if target_name not in call_records:
            continue

        start = max(0, idx - window)
        strings: List[Dict] = []
        ints: List[Dict] = []
        # scan backward for proximity
        for scan_idx in range(idx - 1, start - 1, -1):
            scan_op, scan_operand, _scan_pc = instructions[scan_idx]
            if scan_op != "OP_CONST" or scan_operand is None:
                continue
            string_value = read_string_at(memory, scan_operand)
            if string_value is not None:
                strings.append(
                    {
                        "idx": scan_idx,
                        "operand": scan_operand,
                        "value": string_value,
                    }
                )
            else:
                ints.append(
                    {
                        "idx": scan_idx,
                        "operand": scan_operand,
                    }
                )

        # Strings are scanned from closest to farthest.
        string_values = [entry["value"] for entry in strings]
        inferred_name = infer_cvar_name(string_values)
        inferred_default = None
        if inferred_name:
            for value in string_values:
                if value != inferred_name:
                    inferred_default = value
                    break
        elif len(string_values) >= 2:
            inferred_name = string_values[0]
            inferred_default = string_values[1]

        inferred_flags = None
        if ints:
            # Choose the closest small-ish integer constant.
            for entry in ints:
                operand = entry["operand"]
                if -65535 <= operand <= 65535:
                    inferred_flags = operand
                    break

        call_records[target_name].append(
            {
                "call_idx": idx,
                "target": target,
                "target_name": target_name,
                "strings": strings,
                "ints": ints,
                "inferred_name": inferred_name,
                "inferred_default": inferred_default,
                "inferred_flags": inferred_flags,
            }
        )

    return call_records


def build_syscall_target_map(path: Path) -> Dict[int, str]:
    data = json.loads(path.read_text(encoding="ascii"))
    return {entry["target"]: entry["name"] for entry in data}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Extract cvar/command registrations from QVM")
    parser.add_argument("qvm", type=Path)
    parser.add_argument("--syscall-map", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--window", type=int, default=40)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    image = read_qvm(args.qvm)
    instructions = decode_instructions(image)
    syscall_targets = build_syscall_target_map(args.syscall_map)

    call_records = extract_calls(instructions, image.memory, syscall_targets, window=args.window)

    out_data = {
        "qvm": str(args.qvm),
        "syscall_map": str(args.syscall_map),
        "window": args.window,
        "cvar_register_calls": call_records["trap_Cvar_Register"],
        "addcommand_calls": call_records["trap_AddCommand"],
    }

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(out_data, indent=2), encoding="ascii")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
