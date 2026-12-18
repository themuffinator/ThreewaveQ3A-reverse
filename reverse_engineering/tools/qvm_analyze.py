#!/usr/bin/env python3
"""
QVM analysis tooling for ThreewaveQ3A reverse engineering.

Usage:
  qvm_analyze.py summary <qvm>
  qvm_analyze.py summary <qvm> --json <out>
  qvm_analyze.py disasm <qvm> --out <out> [--limit N]
  qvm_analyze.py diff <qvm_a> <qvm_b>
  qvm_analyze.py diff <qvm_a> <qvm_b> --json <out>
"""
from __future__ import annotations

import argparse
import dataclasses
import hashlib
import json
import struct
from pathlib import Path
from typing import Dict, Iterable, List, Optional, Tuple

VM_MAGIC = 0x12721444
# VM_MAGIC_VER2 appears in newer QVMs; header includes an extra jtrgLength.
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


@dataclasses.dataclass(frozen=True)
class QvmHeader:
    vm_magic: int
    instruction_count: int
    code_offset: int
    code_length: int
    data_offset: int
    data_length: int
    lit_length: int
    bss_length: int
    jtrg_length: Optional[int] = None

    @property
    def header_size(self) -> int:
        return 36 if self.jtrg_length is not None else 32


@dataclasses.dataclass
class QvmImage:
    path: Path
    header: QvmHeader
    code: bytes
    data: bytes
    lit: bytes
    raw: bytes


def _sha256(blob: bytes) -> str:
    return hashlib.sha256(blob).hexdigest()


def _read_header(raw: bytes, path: Path) -> QvmHeader:
    if len(raw) < 32:
        raise ValueError(f"{path}: file too small to contain QVM header")

    vm_magic = struct.unpack_from("<I", raw, 0)[0]
    if vm_magic == VM_MAGIC_VER2:
        if len(raw) < 36:
            raise ValueError(f"{path}: VM_MAGIC_VER2 header is truncated")
        fields = struct.unpack_from("<9I", raw, 0)
        return QvmHeader(*fields)
    if vm_magic != VM_MAGIC:
        raise ValueError(f"{path}: unknown vmMagic 0x{vm_magic:08X}")

    fields = struct.unpack_from("<8I", raw, 0)
    return QvmHeader(*fields)


def read_qvm(path: Path) -> QvmImage:
    raw = path.read_bytes()
    header = _read_header(raw, path)

    code_start = header.code_offset
    code_end = code_start + header.code_length
    data_start = header.data_offset
    data_end = data_start + header.data_length
    lit_start = data_end
    lit_end = lit_start + header.lit_length

    if code_end > len(raw):
        raise ValueError(f"{path}: code section extends beyond file length")
    if lit_end > len(raw):
        raise ValueError(f"{path}: data/lit section extends beyond file length")

    code = raw[code_start:code_end]
    data = raw[data_start:data_end]
    lit = raw[lit_start:lit_end]

    return QvmImage(path=path, header=header, code=code, data=data, lit=lit, raw=raw)


def decode_instructions(image: QvmImage) -> Tuple[List[Tuple[int, Optional[int], int]], List[str]]:
    code = image.code
    header = image.header
    instructions: List[Tuple[int, Optional[int], int]] = []
    warnings: List[str] = []

    byte_pc = 0
    instruction_index = 0
    while instruction_index < header.instruction_count:
        if byte_pc >= len(code):
            warnings.append(
                f"code ended early at byte {byte_pc}, instruction {instruction_index}"
            )
            break

        op = code[byte_pc]
        op_name = OPCODE_NAME_BY_INDEX.get(op, f"OP_UNKNOWN_{op:02X}")
        start_pc = byte_pc
        byte_pc += 1

        operand: Optional[int] = None
        if op_name in IMM32_OPS:
            if byte_pc + 4 > len(code):
                warnings.append(
                    f"operand truncated at byte {byte_pc} for {op_name}"
                )
                break
            operand = struct.unpack_from("<i", code, byte_pc)[0]
            byte_pc += 4
        elif op_name in IMM8_OPS:
            if byte_pc >= len(code):
                warnings.append(
                    f"operand truncated at byte {byte_pc} for {op_name}"
                )
                break
            operand = code[byte_pc]
            byte_pc += 1

        instructions.append((op, operand, start_pc))
        instruction_index += 1

    if instruction_index != header.instruction_count:
        warnings.append(
            f"instruction count mismatch: decoded {instruction_index}, expected {header.instruction_count}"
        )

    return instructions, warnings


def build_summary(image: QvmImage, instructions: List[Tuple[int, Optional[int], int]], warnings: List[str]) -> Dict:
    op_hist: Dict[str, int] = {name: 0 for name in OPCODE_NAMES}
    unknown_count = 0
    for op, _operand, _pc in instructions:
        name = OPCODE_NAME_BY_INDEX.get(op)
        if name is None:
            unknown_count += 1
        else:
            op_hist[name] += 1

    header = image.header
    summary = {
        "path": str(image.path),
        "file_size": len(image.raw),
        "vm_magic": f"0x{header.vm_magic:08X}",
        "instruction_count": header.instruction_count,
        "code_offset": header.code_offset,
        "code_length": header.code_length,
        "data_offset": header.data_offset,
        "data_length": header.data_length,
        "lit_length": header.lit_length,
        "bss_length": header.bss_length,
        "jtrg_length": header.jtrg_length,
        "code_sha256": _sha256(image.code),
        "data_sha256": _sha256(image.data),
        "lit_sha256": _sha256(image.lit),
        "op_histogram": op_hist,
        "unknown_opcodes": unknown_count,
        "warnings": warnings,
    }
    return summary


def summary_to_text(summary: Dict) -> str:
    lines = []
    lines.append(f"path: {summary['path']}")
    lines.append(f"file_size: {summary['file_size']}")
    lines.append(f"vm_magic: {summary['vm_magic']}")
    lines.append(f"instruction_count: {summary['instruction_count']}")
    lines.append(
        f"code: offset={summary['code_offset']} length={summary['code_length']}"
    )
    lines.append(
        f"data: offset={summary['data_offset']} length={summary['data_length']} lit_length={summary['lit_length']}"
    )
    lines.append(f"bss_length: {summary['bss_length']}")
    if summary.get("jtrg_length") is not None:
        lines.append(f"jtrg_length: {summary['jtrg_length']}")
    lines.append(f"code_sha256: {summary['code_sha256']}")
    lines.append(f"data_sha256: {summary['data_sha256']}")
    lines.append(f"lit_sha256: {summary['lit_sha256']}")
    lines.append(f"unknown_opcodes: {summary['unknown_opcodes']}")
    if summary.get("warnings"):
        lines.append("warnings:")
        for warning in summary["warnings"]:
            lines.append(f"  - {warning}")
    return "\n".join(lines)


def diff_summaries(
    a: QvmImage,
    a_instr: List[Tuple[int, Optional[int], int]],
    b: QvmImage,
    b_instr: List[Tuple[int, Optional[int], int]],
) -> Dict:
    def _hist(instr: List[Tuple[int, Optional[int], int]]) -> Dict[str, int]:
        result: Dict[str, int] = {name: 0 for name in OPCODE_NAMES}
        for op, _operand, _pc in instr:
            name = OPCODE_NAME_BY_INDEX.get(op)
            if name is not None:
                result[name] += 1
        return result

    header_fields = [
        "instruction_count",
        "code_offset",
        "code_length",
        "data_offset",
        "data_length",
        "lit_length",
        "bss_length",
    ]
    header_diffs = {}
    for field in header_fields:
        aval = getattr(a.header, field)
        bval = getattr(b.header, field)
        if aval != bval:
            header_diffs[field] = {"a": aval, "b": bval}

    code_a = a.code
    code_b = b.code
    min_code = min(len(code_a), len(code_b))
    code_byte_mismatches = sum(1 for i in range(min_code) if code_a[i] != code_b[i])

    min_instr = min(len(a_instr), len(b_instr))
    op_mismatches = 0
    operand_mismatches = 0
    prefix_match = 0
    for i in range(min_instr):
        op_a, imm_a, _pc_a = a_instr[i]
        op_b, imm_b, _pc_b = b_instr[i]
        if op_a != op_b or imm_a != imm_b:
            op_mismatches += 1 if op_a != op_b else 0
            operand_mismatches += 1 if imm_a != imm_b else 0
            if prefix_match == i:
                prefix_match = i
        else:
            if prefix_match == i:
                prefix_match = i + 1

    hist_a = _hist(a_instr)
    hist_b = _hist(b_instr)

    return {
        "a_path": str(a.path),
        "b_path": str(b.path),
        "header_differences": header_diffs,
        "file_size": {"a": len(a.raw), "b": len(b.raw)},
        "code_length": {"a": len(code_a), "b": len(code_b)},
        "data_length": {"a": len(a.data), "b": len(b.data)},
        "lit_length": {"a": len(a.lit), "b": len(b.lit)},
        "code_sha256": {"a": _sha256(code_a), "b": _sha256(code_b)},
        "data_sha256": {"a": _sha256(a.data), "b": _sha256(b.data)},
        "lit_sha256": {"a": _sha256(a.lit), "b": _sha256(b.lit)},
        "code_byte_mismatches": code_byte_mismatches,
        "code_byte_extra": abs(len(code_a) - len(code_b)),
        "instruction_count": {"a": len(a_instr), "b": len(b_instr)},
        "instruction_extra": abs(len(a_instr) - len(b_instr)),
        "op_mismatches": op_mismatches,
        "operand_mismatches": operand_mismatches,
        "matching_prefix_instructions": prefix_match,
        "op_histogram_diff": {name: hist_b[name] - hist_a[name] for name in OPCODE_NAMES},
    }


def disassemble(
    image: QvmImage,
    instructions: List[Tuple[int, Optional[int], int]],
    out_path: Path,
    limit: Optional[int],
) -> None:
    limit_count = limit if limit is not None else len(instructions)
    with out_path.open("w", encoding="ascii", newline="\n") as handle:
        for idx, (op, operand, byte_pc) in enumerate(instructions[:limit_count]):
            op_name = OPCODE_NAME_BY_INDEX.get(op, f"OP_UNKNOWN_{op:02X}")
            if operand is None:
                handle.write(f"{idx:06d} {byte_pc:08X} {op_name}\n")
            else:
                handle.write(
                    f"{idx:06d} {byte_pc:08X} {op_name} {operand} (0x{operand & 0xFFFFFFFF:08X})\n"
                )


def parse_args(argv: Optional[Iterable[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="QVM analysis utilities")
    sub = parser.add_subparsers(dest="command", required=True)

    summary = sub.add_parser("summary", help="summarize a QVM")
    summary.add_argument("qvm", type=Path)
    summary.add_argument("--json", type=Path, default=None)

    disasm = sub.add_parser("disasm", help="disassemble a QVM")
    disasm.add_argument("qvm", type=Path)
    disasm.add_argument("--out", type=Path, required=True)
    disasm.add_argument("--limit", type=int, default=None)

    diff = sub.add_parser("diff", help="diff two QVMs")
    diff.add_argument("qvm_a", type=Path)
    diff.add_argument("qvm_b", type=Path)
    diff.add_argument("--json", type=Path, default=None)

    return parser.parse_args(argv)


def main(argv: Optional[Iterable[str]] = None) -> int:
    args = parse_args(argv)

    if args.command == "summary":
        image = read_qvm(args.qvm)
        instr, warnings = decode_instructions(image)
        summary = build_summary(image, instr, warnings)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(summary, indent=2), encoding="ascii")
        else:
            print(summary_to_text(summary))
        return 0

    if args.command == "disasm":
        image = read_qvm(args.qvm)
        instr, _warnings = decode_instructions(image)
        args.out.parent.mkdir(parents=True, exist_ok=True)
        disassemble(image, instr, args.out, args.limit)
        return 0

    if args.command == "diff":
        image_a = read_qvm(args.qvm_a)
        instr_a, _warnings_a = decode_instructions(image_a)
        image_b = read_qvm(args.qvm_b)
        instr_b, _warnings_b = decode_instructions(image_b)

        diff_data = diff_summaries(image_a, instr_a, image_b, instr_b)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(diff_data, indent=2), encoding="ascii")
        else:
            print(json.dumps(diff_data, indent=2))
        return 0

    return 1


if __name__ == "__main__":
    raise SystemExit(main())
