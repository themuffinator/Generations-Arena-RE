#!/usr/bin/env python3
"""
QVM v1/v2 parsing, disassembly, summary, and diffing utilities for Generations Arena RE.

Usage:
  qvm_analyze.py summary <qvm> [--json <out>]
  qvm_analyze.py disasm <qvm> --out <out> [--limit N] [--func-id N]
  qvm_analyze.py diff <qvm_a> <qvm_b> [--json <out>]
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
OPCODE_INDEX_BY_NAME = {name: i for i, name in enumerate(OPCODE_NAMES)}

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

IMM32_OP_INDICES = {OPCODE_INDEX_BY_NAME[n] for n in IMM32_OPS}
IMM8_OPS = {"OP_ARG"}
IMM8_OP_INDICES = {OPCODE_INDEX_BY_NAME["OP_ARG"]}

BRANCH_OPS = {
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
}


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

    @property
    def mem(self) -> bytes:
        return self.data + self.lit

    def read_cstr(self, addr: int, lit_only: bool = False) -> Optional[str]:
        dlen = self.header.data_length
        llen = self.header.lit_length
        if lit_only:
            if addr < dlen or addr >= dlen + llen:
                return None
            off = addr - dlen
            end = self.lit.find(b"\x00", off)
            if end == -1:
                return None
            raw = self.lit[off:end]
        else:
            total = dlen + llen
            if addr <= 0 or addr >= total:
                return None
            mem = self.mem
            end = mem.find(b"\x00", addr)
            if end == -1:
                return None
            raw = mem[addr:end]
        try:
            return raw.decode("ascii")
        except UnicodeDecodeError:
            return raw.decode("latin-1")

    def extract_lit_strings(self) -> Dict[int, str]:
        out: Dict[int, str] = {}
        dlen = self.header.data_length
        lit = self.lit
        p = 0
        n = len(lit)
        while p < n:
            e = lit.find(b"\x00", p)
            if e == -1:
                e = n
            if e > p:
                chunk = lit[p:e]
                try:
                    out[dlen + p] = chunk.decode("ascii")
                except UnicodeDecodeError:
                    out[dlen + p] = chunk.decode("latin-1")
            p = e + 1
        return out


@dataclasses.dataclass
class QvmFunction:
    func_id: int
    entry_ip: int
    end_ip: int
    frame_size: int
    insn_count: int


def sha256_bytes(blob: bytes) -> str:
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

    return QvmImage(
        path=path,
        header=header,
        code=raw[code_start:code_end],
        data=raw[data_start:data_end],
        lit=raw[lit_start:lit_end],
        raw=raw,
    )


def decode_instructions(
    image: QvmImage,
) -> Tuple[List[Tuple[int, Optional[int], int]], List[str]]:
    code = image.code
    icnt = image.header.instruction_count
    instructions: List[Tuple[int, Optional[int], int]] = []
    warnings: List[str] = []

    byte_pc = 0
    clen = len(code)
    idx = 0
    while idx < icnt:
        if byte_pc >= clen:
            warnings.append(f"code ended early at byte {byte_pc}, instruction {idx}")
            break
        op = code[byte_pc]
        start_pc = byte_pc
        byte_pc += 1
        operand: Optional[int] = None
        if op in IMM32_OP_INDICES:
            if byte_pc + 4 > clen:
                warnings.append(f"operand truncated at byte {byte_pc} for op {op}")
                break
            operand = struct.unpack_from("<i", code, byte_pc)[0]
            byte_pc += 4
        elif op in IMM8_OP_INDICES:
            if byte_pc >= clen:
                warnings.append(f"operand truncated at byte {byte_pc} for op {op}")
                break
            operand = code[byte_pc]
            byte_pc += 1
        instructions.append((op, operand, start_pc))
        idx += 1

    if idx != icnt:
        warnings.append(f"instruction count mismatch: decoded {idx}, expected {icnt}")

    return instructions, warnings


def extract_functions(
    instructions: List[Tuple[int, Optional[int], int]],
) -> List[QvmFunction]:
    op_enter = OPCODE_INDEX_BY_NAME["OP_ENTER"]
    entries: List[Tuple[int, int]] = []
    for ip, (op, imm, _bpc) in enumerate(instructions):
        if op == op_enter:
            entries.append((ip, imm if imm is not None else 0))

    funcs: List[QvmFunction] = []
    total = len(instructions)
    for fi, (start_ip, frame_size) in enumerate(entries):
        end_ip = entries[fi + 1][0] if fi + 1 < len(entries) else total
        funcs.append(
            QvmFunction(
                func_id=fi,
                entry_ip=start_ip,
                end_ip=end_ip,
                frame_size=frame_size,
                insn_count=end_ip - start_ip,
            )
        )
    return funcs


def build_summary(
    image: QvmImage,
    instructions: List[Tuple[int, Optional[int], int]],
    warnings: List[str],
) -> Dict:
    op_hist: Dict[str, int] = {name: 0 for name in OPCODE_NAMES}
    unknown_count = 0
    for op, _imm, _pc in instructions:
        name = OPCODE_NAME_BY_INDEX.get(op)
        if name is None:
            unknown_count += 1
        else:
            op_hist[name] += 1

    funcs = extract_functions(instructions)
    lit_strings = image.extract_lit_strings()
    header = image.header
    return {
        "path": str(image.path),
        "file_size": len(image.raw),
        "file_sha256": sha256_bytes(image.raw),
        "vm_magic": f"0x{header.vm_magic:08X}",
        "instruction_count": header.instruction_count,
        "function_count": len(funcs),
        "lit_string_count": len(lit_strings),
        "unique_lit_string_count": len(set(lit_strings.values())),
        "code_offset": header.code_offset,
        "code_length": header.code_length,
        "data_offset": header.data_offset,
        "data_length": header.data_length,
        "lit_length": header.lit_length,
        "bss_length": header.bss_length,
        "jtrg_length": header.jtrg_length,
        "code_sha256": sha256_bytes(image.code),
        "data_sha256": sha256_bytes(image.data),
        "lit_sha256": sha256_bytes(image.lit),
        "op_histogram": op_hist,
        "unknown_opcodes": unknown_count,
        "warnings": warnings,
    }


def summary_to_text(summary: Dict) -> str:
    lines = [
        f"path: {summary['path']}",
        f"file_size: {summary['file_size']:,} B",
        f"file_sha256: {summary['file_sha256']}",
        f"vm_magic: {summary['vm_magic']}",
        f"instruction_count: {summary['instruction_count']:,}",
        f"function_count: {summary['function_count']:,}",
        f"lit_strings: {summary['lit_string_count']:,} ({summary['unique_lit_string_count']:,} unique)",
        f"code: offset={summary['code_offset']} length={summary['code_length']:,}",
        f"data: offset={summary['data_offset']} length={summary['data_length']:,} lit_length={summary['lit_length']:,}",
        f"bss_length: {summary['bss_length']:,}",
        f"code_sha256: {summary['code_sha256']}",
        f"data_sha256: {summary['data_sha256']}",
        f"lit_sha256: {summary['lit_sha256']}",
        f"unknown_opcodes: {summary['unknown_opcodes']}",
    ]
    if summary.get("jtrg_length") is not None:
        lines.append(f"jtrg_length: {summary['jtrg_length']}")
    if summary.get("warnings"):
        lines.append("warnings:")
        for w in summary["warnings"]:
            lines.append(f"  - {w}")
    return "\n".join(lines)


def diff_summaries(
    a: QvmImage,
    a_instr: List[Tuple[int, Optional[int], int]],
    b: QvmImage,
    b_instr: List[Tuple[int, Optional[int], int]],
) -> Dict:
    def _hist(instr: List[Tuple[int, Optional[int], int]]) -> Dict[str, int]:
        res = {name: 0 for name in OPCODE_NAMES}
        for op, _imm, _pc in instr:
            name = OPCODE_NAME_BY_INDEX.get(op)
            if name is not None:
                res[name] += 1
        return res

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
    for f in header_fields:
        av = getattr(a.header, f)
        bv = getattr(b.header, f)
        if av != bv:
            header_diffs[f] = {"a": av, "b": bv, "delta": bv - av}

    a_funcs = extract_functions(a_instr)
    b_funcs = extract_functions(b_instr)
    a_lits = set(a.extract_lit_strings().values())
    b_lits = set(b.extract_lit_strings().values())

    hist_a = _hist(a_instr)
    hist_b = _hist(b_instr)

    return {
        "a_path": str(a.path),
        "b_path": str(b.path),
        "header_differences": header_diffs,
        "file_size": {"a": len(a.raw), "b": len(b.raw), "delta": len(b.raw) - len(a.raw)},
        "function_count": {"a": len(a_funcs), "b": len(b_funcs), "delta": len(b_funcs) - len(a_funcs)},
        "instruction_count": {"a": len(a_instr), "b": len(b_instr), "delta": len(b_instr) - len(a_instr)},
        "lit_strings": {
            "a_unique": len(a_lits),
            "b_unique": len(b_lits),
            "shared": len(a_lits & b_lits),
            "only_in_a_count": len(a_lits - b_lits),
            "only_in_b_count": len(b_lits - a_lits),
        },
        "op_histogram_diff": {n: hist_b[n] - hist_a[n] for n in OPCODE_NAMES if hist_b[n] != hist_a[n]},
    }


def disassemble(
    image: QvmImage,
    instructions: List[Tuple[int, Optional[int], int]],
    out_path: Optional[Path],
    limit: Optional[int] = None,
    start_ip: int = 0,
    end_ip: Optional[int] = None,
) -> str:
    lit_strings = image.extract_lit_strings()
    stop = end_ip if end_ip is not None else len(instructions)
    if limit is not None:
        stop = min(stop, start_ip + limit)
    lines: List[str] = []
    for idx in range(start_ip, stop):
        op, operand, byte_pc = instructions[idx]
        op_name = OPCODE_NAME_BY_INDEX.get(op, f"OP_UNKNOWN_{op:02X}")
        if operand is None:
            lines.append(f"{idx:06d} {byte_pc:08X} {op_name}")
        else:
            comment = ""
            if op_name == "OP_CONST" and operand in lit_strings:
                s = lit_strings[operand]
                if len(s) > 72:
                    s = s[:69] + "..."
                comment = f" ; {s!r}"
            lines.append(
                f"{idx:06d} {byte_pc:08X} {op_name} {operand} (0x{operand & 0xFFFFFFFF:08X}){comment}"
            )
    text = "\n".join(lines) + ("\n" if lines else "")
    if out_path is not None:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(text, encoding="utf-8", newline="\n")
    return text


def parse_args(argv: Optional[Iterable[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="QVM analysis utilities")
    sub = parser.add_subparsers(dest="command", required=True)

    summary = sub.add_parser("summary", help="summarize a QVM")
    summary.add_argument("qvm", type=Path)
    summary.add_argument("--json", type=Path, default=None)

    disasm = sub.add_parser("disasm", help="disassemble a QVM or single function")
    disasm.add_argument("qvm", type=Path)
    disasm.add_argument("--out", type=Path, default=None)
    disasm.add_argument("--limit", type=int, default=None)
    disasm.add_argument("--func-id", type=int, default=None)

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
            args.json.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
        else:
            print(summary_to_text(summary))
        return 0

    if args.command == "disasm":
        image = read_qvm(args.qvm)
        instr, _w = decode_instructions(image)
        start_ip, end_ip = 0, len(instr)
        if args.func_id is not None:
            funcs = extract_functions(instr)
            fn = funcs[args.func_id]
            start_ip, end_ip = fn.entry_ip, fn.end_ip
        text = disassemble(image, instr, args.out, args.limit, start_ip, end_ip)
        if args.out is None:
            print(text, end="")
        return 0

    if args.command == "diff":
        image_a = read_qvm(args.qvm_a)
        instr_a, _ = decode_instructions(image_a)
        image_b = read_qvm(args.qvm_b)
        instr_b, _ = decode_instructions(image_b)
        diff_data = diff_summaries(image_a, instr_a, image_b, instr_b)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(diff_data, indent=2) + "\n", encoding="utf-8")
        else:
            print(json.dumps(diff_data, indent=2))
        return 0

    return 1


if __name__ == "__main__":
    raise SystemExit(main())
