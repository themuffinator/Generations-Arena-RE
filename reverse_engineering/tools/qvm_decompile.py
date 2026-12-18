#!/usr/bin/env python3
"""
Q3VM stack-to-expression pseudo-C decompiler/lifter for Generations Arena RE.

Lifts any QVM function (specified by --func-id, --entry-ip, or --name using an
extracted function map JSON) into readable annotated pseudo-C by symbolically
evaluating the Q3VM operand stack across basic blocks.

Usage:
  qvm_decompile.py <qvm> --func-id 0
  qvm_decompile.py <qvm> --name vmMain --symbols reverse_engineering/analysis/qagame_functions.json
  qvm_decompile.py <qvm> --entry-ip 1234 --syscalls src/game/g_syscalls.asm
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from pathlib import Path
from typing import Dict, List, Optional, Set, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import qvm_analyze as qa  # noqa: E402

BINOP_INT = {
    "OP_ADD": "+",
    "OP_SUB": "-",
    "OP_MULI": "*",
    "OP_MULU": "*",
    "OP_DIVI": "/",
    "OP_DIVU": "/",
    "OP_MODI": "%",
    "OP_MODU": "%",
    "OP_BAND": "&",
    "OP_BOR": "|",
    "OP_BXOR": "^",
    "OP_LSH": "<<",
    "OP_RSHI": ">>",
    "OP_RSHU": ">>",
}

BINOP_FLOAT = {
    "OP_ADDF": "+",
    "OP_SUBF": "-",
    "OP_MULF": "*",
    "OP_DIVF": "/",
}

CMP_INT = {
    "OP_EQ": "==",
    "OP_NE": "!=",
    "OP_LTI": "<",
    "OP_LEI": "<=",
    "OP_GTI": ">",
    "OP_GEI": ">=",
    "OP_LTU": "<u",
    "OP_LEU": "<=u",
    "OP_GTU": ">u",
    "OP_GEU": ">=u",
}

CMP_FLOAT = {
    "OP_EQF": "==",
    "OP_NEF": "!=",
    "OP_LTF": "<",
    "OP_LEF": "<=",
    "OP_GTF": ">",
    "OP_GEF": ">=",
}


def parse_syscalls_asm(asm_path: Optional[Path]) -> Dict[int, str]:
    if asm_path is None or not asm_path.is_file():
        return {}
    out: Dict[int, str] = {}
    pat = re.compile(r"^\s*equ\s+([A-Za-z_][A-Za-z0-9_]*)\s+(-?\d+)")
    for line in asm_path.read_text(encoding="latin-1").splitlines():
        m = pat.match(line)
        if m:
            out[int(m.group(2))] = m.group(1)
    return out


def int_to_float_str(val: int) -> str:
    bits = val & 0xFFFFFFFF
    f = struct.unpack("<f", struct.pack("<I", bits))[0]
    if f == 0.0:
        return "0.0f"
    s = f"{f:.6g}"
    if "." not in s and "e" not in s and "E" not in s:
        s += ".0"
    return s + "f"


def fmt_const(
    val: int,
    image: qa.QvmImage,
    lit_strings: Dict[int, str],
    func_names: Dict[int, str],
    syscall_names: Dict[int, str],
    as_float: bool = False,
) -> str:
    if as_float:
        return int_to_float_str(val)
    if val in lit_strings:
        s = lit_strings[val]
        if len(s) > 64:
            s = s[:61] + "..."
        return json.dumps(s)
    dlen = image.header.data_length
    if dlen <= val < dlen + len(image.lit) and image.lit[val - dlen] == 0:
        return '""'
    return str(val)


def fmt_local(off: int, frame_size: int) -> str:
    if off >= frame_size + 8 and (off - (frame_size + 8)) % 4 == 0:
        arg_idx = (off - (frame_size + 8)) // 4
        return f"&arg{arg_idx}"
    return f"&local_0x{off:X}"


def deref_expr(expr: str, width: int) -> str:
    if expr.startswith("&") and width == 4:
        return expr[1:]
    if width == 4:
        return f"*(int *)({expr})"
    if width == 2:
        return f"*(short *)({expr})"
    return f"*(byte *)({expr})"


def maybe_float_expr(expr: str, raw_val: Optional[int]) -> str:
    if raw_val is not None:
        return int_to_float_str(raw_val)
    return expr


def decompile_function(
    image: qa.QvmImage,
    instructions: List[Tuple[int, Optional[int], int]],
    fn: qa.QvmFunction,
    func_names: Dict[int, str],
    syscall_names: Dict[int, str],
    data_names: Optional[Dict[int, str]] = None,
) -> str:
    lit_strings = image.extract_lit_strings()
    data_names = data_names or {}

    # Collect branch targets within function to place labels
    labels: Set[int] = set()
    for ip in range(fn.entry_ip, fn.end_ip):
        op, imm, _ = instructions[ip]
        op_name = qa.OPCODE_NAME_BY_INDEX.get(op, "")
        if op_name in qa.BRANCH_OPS and imm is not None:
            if fn.entry_ip <= imm < fn.end_ip:
                labels.add(imm)
        elif op_name == "OP_JUMP" and ip > fn.entry_ip:
            prev_op, prev_imm, _ = instructions[ip - 1]
            if qa.OPCODE_NAME_BY_INDEX.get(prev_op) == "OP_CONST" and prev_imm is not None:
                if fn.entry_ip <= prev_imm < fn.end_ip:
                    labels.add(prev_imm)

    fn_name = func_names.get(fn.entry_ip, f"fn_{fn.func_id}_ip{fn.entry_ip}")
    lines: List[str] = [
        f"// func_id={fn.func_id} entry_ip={fn.entry_ip} end_ip={fn.end_ip} insns={fn.insn_count} frame=0x{fn.frame_size:X}",
        f"int {fn_name}(/* frame 0x{fn.frame_size:X} */) {{",
    ]

    # Symbolic stack of (expr_str, optional_raw_int_const)
    stack: List[Tuple[str, Optional[int]]] = []
    pending_args: Dict[int, str] = {}
    temp_idx = 0

    def pop() -> Tuple[str, Optional[int]]:
        if stack:
            return stack.pop()
        return ("/*underflow*/0", None)

    def fmt_ptr(expr: str, raw: Optional[int]) -> str:
        if raw is not None:
            if raw in data_names:
                return f"&{data_names[raw]}"
            if raw in lit_strings:
                return json.dumps(lit_strings[raw])
            if raw >= image.header.data_length + image.header.lit_length:
                return f"bss_0x{raw:X}"
            if raw >= 0 and raw < image.header.data_length:
                return f"data_0x{raw:X}"
        return expr

    for ip in range(fn.entry_ip, fn.end_ip):
        if ip in labels:
            lines.append(f"L_{ip}:")
            # Clear stale stack artifacts only if empty/unreliable? Keep simple: LCC clears stack at statement boundaries.

        op, imm, _bpc = instructions[ip]
        op_name = qa.OPCODE_NAME_BY_INDEX.get(op, f"OP_{op}")

        if op_name == "OP_ENTER":
            continue
        if op_name == "OP_IGNORE" or op_name == "OP_UNDEF":
            continue
        if op_name == "OP_BREAK":
            lines.append("    __break();")
            continue
        if op_name == "OP_PUSH":
            stack.append(("0", 0))
            continue
        if op_name == "OP_POP":
            if stack:
                e, _ = stack.pop()
                # Emit bare call result if popped unused
                if e.startswith("/*call*/"):
                    lines.append(f"    {e[8:]};")
            continue
        if op_name == "OP_CONST":
            assert imm is not None
            txt = fmt_const(imm, image, lit_strings, func_names, syscall_names)
            stack.append((txt, imm))
            continue
        if op_name == "OP_LOCAL":
            assert imm is not None
            stack.append((fmt_local(imm, fn.frame_size), None))
            continue
        if op_name == "OP_LOAD4":
            e, raw = pop()
            pe = fmt_ptr(e, raw)
            stack.append((deref_expr(pe, 4), None))
            continue
        if op_name == "OP_LOAD2":
            e, raw = pop()
            pe = fmt_ptr(e, raw)
            stack.append((deref_expr(pe, 2), None))
            continue
        if op_name == "OP_LOAD1":
            e, raw = pop()
            pe = fmt_ptr(e, raw)
            stack.append((deref_expr(pe, 1), None))
            continue
        if op_name in ("OP_STORE4", "OP_STORE2", "OP_STORE1"):
            val_e, val_raw = pop()
            dst_e, dst_raw = pop()
            width = 4 if op_name == "OP_STORE4" else (2 if op_name == "OP_STORE2" else 1)
            lhs = deref_expr(fmt_ptr(dst_e, dst_raw), width)
            if val_e.startswith("/*call*/"):
                val_e = val_e[8:]
            # Annotate likely float constants when stored to memory
            extra = ""
            if width == 4 and val_raw is not None:
                exp = (val_raw >> 23) & 0xFF
                if 110 <= exp <= 150:  # plausible game float magnitude (~2^-17 .. 2^23)
                    extra = f" /* float {int_to_float_str(val_raw)} */"
            lines.append(f"    {lhs} = {val_e};{extra}")
            continue
        if op_name == "OP_ARG":
            assert imm is not None
            val_e, val_raw = pop()
            if val_e.startswith("/*call*/"):
                val_e = val_e[8:]
            slot = (imm - 8) // 4
            if val_raw is not None and val_raw in lit_strings:
                val_e = json.dumps(lit_strings[val_raw])
            elif val_raw is not None and val_raw in data_names:
                val_e = f"&{data_names[val_raw]}"
            pending_args[slot] = val_e
            continue
        if op_name == "OP_CALL":
            tgt_e, tgt_raw = pop()
            if tgt_raw is not None:
                if tgt_raw < 0:
                    callee = syscall_names.get(tgt_raw, f"syscall_{tgt_raw}")
                else:
                    callee = func_names.get(tgt_raw, f"sub_ip{tgt_raw}")
            else:
                callee = f"(*{tgt_e})"
            if pending_args:
                max_slot = max(pending_args.keys())
                arg_list = [pending_args.get(i, "/*?*/") for i in range(max_slot + 1)]
            else:
                arg_list = []
            pending_args.clear()
            call_str = f"{callee}({', '.join(arg_list)})"
            # Peek next instruction: if OP_POP immediately follows, statement; else bind temp or push
            next_op = qa.OPCODE_NAME_BY_INDEX.get(instructions[ip + 1][0], "") if ip + 1 < fn.end_ip else ""
            if next_op == "OP_POP":
                stack.append((f"/*call*/{call_str}", None))
            else:
                temp_idx += 1
                tname = f"r{temp_idx}"
                lines.append(f"    int {tname} = {call_str};")
                stack.append((tname, None))
            continue
        if op_name == "OP_BLOCK_COPY":
            assert imm is not None
            src_e, src_raw = pop()
            dst_e, dst_raw = pop()
            lines.append(f"    memcpy({fmt_ptr(dst_e, dst_raw)}, {fmt_ptr(src_e, src_raw)}, {imm});")
            continue
        if op_name == "OP_JUMP":
            tgt_e, tgt_raw = pop()
            if tgt_raw is not None and fn.entry_ip <= tgt_raw < fn.end_ip:
                lines.append(f"    goto L_{tgt_raw};")
            else:
                lines.append(f"    goto *({tgt_e});")
            continue
        if op_name in CMP_INT:
            assert imm is not None
            rhs_e, _ = pop()
            lhs_e, _ = pop()
            lines.append(f"    if ({lhs_e} {CMP_INT[op_name]} {rhs_e}) goto L_{imm};")
            continue
        if op_name in CMP_FLOAT:
            assert imm is not None
            rhs_e, rhs_raw = pop()
            lhs_e, lhs_raw = pop()
            lines.append(
                f"    if ({maybe_float_expr(lhs_e, lhs_raw)} {CMP_FLOAT[op_name]} {maybe_float_expr(rhs_e, rhs_raw)}) goto L_{imm};"
            )
            continue
        if op_name in BINOP_INT:
            rhs_e, _ = pop()
            lhs_e, lhs_raw = pop()
            if op_name == "OP_ADD" and lhs_raw is not None and lhs_raw in data_names:
                lhs_e = f"&{data_names[lhs_raw]}"
            stack.append((f"({lhs_e} {BINOP_INT[op_name]} {rhs_e})", None))
            continue
        if op_name in BINOP_FLOAT:
            rhs_e, rhs_raw = pop()
            lhs_e, lhs_raw = pop()
            stack.append(
                (f"({maybe_float_expr(lhs_e, lhs_raw)} {BINOP_FLOAT[op_name]} {maybe_float_expr(rhs_e, rhs_raw)})", None)
            )
            continue
        if op_name == "OP_NEGI":
            e, _ = pop()
            stack.append((f"(-{e})", None))
            continue
        if op_name == "OP_NEGF":
            e, raw = pop()
            stack.append((f"(-{maybe_float_expr(e, raw)})", None))
            continue
        if op_name == "OP_BCOM":
            e, _ = pop()
            stack.append((f"(~{e})", None))
            continue
        if op_name == "OP_SEX8":
            e, _ = pop()
            stack.append((f"(signed char)({e})", None))
            continue
        if op_name == "OP_SEX16":
            e, _ = pop()
            stack.append((f"(short)({e})", None))
            continue
        if op_name == "OP_CVIF":
            e, _ = pop()
            stack.append((f"(float)({e})", None))
            continue
        if op_name == "OP_CVFI":
            e, raw = pop()
            stack.append((f"(int)({maybe_float_expr(e, raw)})", None))
            continue
        if op_name == "OP_LEAVE":
            if stack:
                ret_e, _ = pop()
                if ret_e.startswith("/*call*/"):
                    ret_e = ret_e[8:]
                lines.append(f"    return {ret_e};")
            else:
                lines.append("    return;")
            continue

        lines.append(f"    /* unhandled {op_name} {imm} */")

    lines.append("}")
    return "\n".join(lines)


def load_symbols(
    sym_path: Optional[Path],
) -> Tuple[Dict[int, str], Dict[int, str], Dict[int, str]]:
    func_names: Dict[int, str] = {}
    syscall_names: Dict[int, str] = {}
    data_names: Dict[int, str] = {}
    if sym_path is None or not sym_path.is_file():
        return func_names, syscall_names, data_names
    payload = json.loads(sym_path.read_text(encoding="utf-8"))
    if isinstance(payload, dict):
        for fn in payload.get("functions", []):
            name = fn.get("matched_name") or fn.get("inferred_name")
            if name:
                func_names[int(fn["entry_ip"])] = name
        for k, v in payload.get("syscalls", {}).items():
            syscall_names[int(k)] = v
        for k, v in payload.get("data_symbols", {}).items():
            data_names[int(k)] = v
    return func_names, syscall_names, data_names


def main() -> int:
    parser = argparse.ArgumentParser(description="Lift a QVM function to annotated pseudo-C")
    parser.add_argument("qvm", type=Path)
    parser.add_argument("--func-id", type=int, default=None)
    parser.add_argument("--entry-ip", type=int, default=None)
    parser.add_argument("--name", type=str, default=None)
    parser.add_argument("--symbols", type=Path, default=None)
    parser.add_argument("--syscalls", type=Path, default=None)
    parser.add_argument("--out", type=Path, default=None)
    args = parser.parse_args()

    image = qa.read_qvm(args.qvm)
    instrs, _ = qa.decode_instructions(image)
    funcs = qa.extract_functions(instrs)

    func_names, syscall_names, data_names = load_symbols(args.symbols)
    if args.syscalls:
        syscall_names.update(parse_syscalls_asm(args.syscalls))

    target_fn: Optional[qa.QvmFunction] = None
    if args.func_id is not None:
        target_fn = funcs[args.func_id]
    elif args.entry_ip is not None:
        for f in funcs:
            if f.entry_ip == args.entry_ip:
                target_fn = f
                break
    elif args.name is not None:
        for ip, nm in func_names.items():
            if nm == args.name:
                for f in funcs:
                    if f.entry_ip == ip:
                        target_fn = f
                        break
                if target_fn:
                    break

    if target_fn is None:
        print("ERROR: target function not found (specify --func-id, --entry-ip, or --name)", file=sys.stderr)
        return 2

    code = decompile_function(image, instrs, target_fn, func_names, syscall_names, data_names)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(code + "\n", encoding="utf-8", newline="\n")
    else:
        print(code)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
