# QVM Format (Quake III Arena)

This describes the observed QVM v1 format used by the `ref/QVM/` files in this repo.
It is a summary of the Quake III VM loader behavior and the bytes on disk.

## Header (v1)
Little-endian 32-bit integers, 8 fields total (32 bytes):
1. `vmMagic` = `0x12721444`
2. `instructionCount` (number of opcodes)
3. `codeOffset` (byte offset to code; typically 32)
4. `codeLength` (byte length of code)
5. `dataOffset` (byte offset to data segment)
6. `dataLength` (byte length of initialized data)
7. `litLength` (byte length of literal/string data)
8. `bssLength` (byte length of zero-initialized data; not stored on disk)

File length should equal `dataOffset + dataLength + litLength`.

## Sections
- Code: variable-length bytecode starting at `codeOffset` with length `codeLength`.
- Data: 32-bit little-endian initialized data.
- Lit: raw bytes, typically strings and constants.
- BSS: not stored; runtime zeroed region of size `bssLength`.

## Instruction encoding
The code stream is byte-based. Each instruction starts with a 1-byte opcode.
Some opcodes have an immediate operand:
- 4-byte little-endian signed immediates:
  `OP_ENTER`, `OP_CONST`, `OP_LOCAL`, `OP_LEAVE`,
  `OP_EQ`, `OP_NE`, `OP_LTI`, `OP_LEI`, `OP_GTI`, `OP_GEI`,
  `OP_LTU`, `OP_LEU`, `OP_GTU`, `OP_GEU`,
  `OP_EQF`, `OP_NEF`, `OP_LTF`, `OP_LEF`, `OP_GTF`, `OP_GEF`,
  `OP_BLOCK_COPY`
- 1-byte immediate:
  `OP_ARG`
- All other opcodes are 1 byte only.

`instructionCount` counts opcodes, not bytes. Parse until that many opcodes are read.

## Notes
- Newer QVM variants (VM_MAGIC_VER2) add a jump-table region after the lit segment.
  The QVMs in this repo match the v1 header (no jump-table block).
