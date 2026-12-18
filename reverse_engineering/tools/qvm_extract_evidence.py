#!/usr/bin/env python3
"""
Comprehensive QVM static evidence harvester for Generations Arena v0.99f RE.

Extracts from retail Generations Arena v0.99f, v0.99e, stock Q3A 1.32b (baseq3),
stock Team Arena 1.32b (missionpack), and optional built baseline .map symbols:
  - Header/section/opcode summaries
  - Full function inventories, call graphs, and .lit string references
  - Complete syscall maps and diffs against stock Q3A / Missionpack
  - vmMain dispatch targets
  - Full cvarTable[] tables (auto-stride) and diffs against stock Q3A & v0.99e
  - Full bg_itemlist[] tables (auto-detecting expanded sizeof(gitem_t)!)
  - qagame spawns[] entity table and cgame commands[] console command table
  - Multi-pass function symbol recovery against compiled Q3A 1.32b .map baseline
  - Generations v0.99e -> v0.99f function-level patch delta report
  - Complete .lit string classification (baseq3 / missionpack / generations-only / 0.99f delta)

Usage:
  python reverse_engineering/tools/qvm_extract_evidence.py
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import hashlib
import json
import re
import struct
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional, Set, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[1]
sys.path.insert(0, str(SCRIPT_DIR))
import qvm_analyze as qa  # noqa: E402

ANALYSIS_DIR = REPO_ROOT / "reverse_engineering/analysis"

MODULE_CONFIG: Dict[str, Dict[str, Any]] = {
    "qagame": {
        "syscalls_asm": REPO_ROOT / "src/game/g_syscalls.asm",
        "cvar_entry_size": 28,
        "cvar_anchor": "gamename",
        "vmmain_names": {
            0: "G_InitGame",
            1: "G_ShutdownGame",
            2: "ClientConnect",
            3: "ClientBegin",
            4: "ClientUserinfoChanged",
            5: "ClientDisconnect",
            6: "ClientCommand",
            7: "ClientThink",
            8: "G_RunFrame",
            9: "ConsoleCommand",
            10: "BotAIStartFrame",
        },
    },
    "cgame": {
        "syscalls_asm": REPO_ROOT / "src/cgame/cg_syscalls.asm",
        "cvar_entry_size": 16,
        "cvar_anchor": "cg_ignore",
        "vmmain_names": {
            0: "CG_Init",
            1: "CG_Shutdown",
            2: "CG_ConsoleCommand",
            3: "CG_DrawActiveFrame",
            4: "CG_CrosshairPlayer",
            5: "CG_LastAttacker",
            6: "CG_KeyEvent",
            7: "CG_MouseEvent",
            8: "CG_EventHandling",
        },
    },
    "ui": {
        "syscalls_asm": REPO_ROOT / "src/ui/ui_syscalls.asm",
        "cvar_entry_size": 16,
        "cvar_anchor": "ui_ffa_fraglimit",
        "vmmain_names": {
            0: "UI_GETAPIVERSION",
            1: "UI_Init",
            2: "UI_Shutdown",
            3: "UI_KeyEvent",
            4: "UI_MouseEvent",
            5: "UI_Refresh",
            6: "UI_IsFullscreen",
            7: "UI_SetActiveMenu",
            8: "UI_ConsoleCommand",
            9: "UI_DrawConnectScreen",
            10: "UI_HasUniqueCDKey",
        },
    },
}

CVAR_NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def parse_syscalls_asm(asm_path: Path) -> Dict[int, str]:
    out: Dict[int, str] = {}
    if not asm_path.is_file():
        return out
    pat = re.compile(r"^\s*equ\s+([A-Za-z_][A-Za-z0-9_]*)\s+(-?\d+)")
    for line in asm_path.read_text(encoding="latin-1").splitlines():
        m = pat.match(line)
        if m:
            out[int(m.group(2))] = m.group(1)
    return out


def parse_q3asm_map(map_path: Path) -> Tuple[Dict[int, str], Dict[int, str]]:
    """Parse q3asm .map file into (code_ip -> name, data_addr -> name)."""
    code_syms: Dict[int, str] = {}
    data_syms: Dict[int, str] = {}
    if not map_path.is_file():
        return code_syms, data_syms
    for raw in map_path.read_text(encoding="latin-1").splitlines():
        parts = raw.strip().split()
        if len(parts) < 3:
            continue
        try:
            seg = int(parts[0])
            addr = int(parts[1], 16)
        except ValueError:
            continue
        name = parts[2]
        if seg == 0:
            code_syms[addr] = name
        else:
            data_syms[addr] = name
    return code_syms, data_syms


def analyze_functions(
    image: qa.QvmImage,
    instrs: List[Tuple[int, Optional[int], int]],
    syscall_map: Dict[int, str],
) -> Tuple[List[Dict[str, Any]], Dict[int, int]]:
    funcs = qa.extract_functions(instrs)
    ip_to_fid = {f.entry_ip: f.func_id for f in funcs}
    lit_strings = image.extract_lit_strings()

    op_const = qa.OPCODE_INDEX_BY_NAME["OP_CONST"]
    op_call = qa.OPCODE_INDEX_BY_NAME["OP_CALL"]

    records: List[Dict[str, Any]] = []
    callers_map: Dict[int, Set[int]] = defaultdict(set)

    for fn in funcs:
        direct_calls: List[int] = []
        syscalls: List[int] = []
        lit_refs: List[str] = []
        seen_lit: Set[str] = set()
        indirect_calls = 0

        # Fingerprint ignoring absolute addresses so 0.99e vs 0.99f diffing is exact!
        fp_parts: List[str] = [f"F{fn.frame_size}"]

        for ip in range(fn.entry_ip, fn.end_ip):
            op, imm, _ = instrs[ip]
            if op == op_call:
                if ip > fn.entry_ip and instrs[ip - 1][0] == op_const and instrs[ip - 1][1] is not None:
                    tgt = instrs[ip - 1][1]
                    if tgt < 0:
                        syscalls.append(tgt)
                        fp_parts.append(f"SYS({tgt})")
                    else:
                        direct_calls.append(tgt)
                        if tgt in ip_to_fid:
                            callers_map[ip_to_fid[tgt]].add(fn.func_id)
                        fp_parts.append("DCALL")
                else:
                    indirect_calls += 1
                    fp_parts.append("ICALL")
                continue

            if op == op_const and imm is not None:
                # Check if next instruction is OP_CALL (handled above)
                if ip + 1 < fn.end_ip and instrs[ip + 1][0] == op_call:
                    continue
                if imm in lit_strings:
                    s = lit_strings[imm]
                    if s not in seen_lit:
                        seen_lit.add(s)
                        lit_refs.append(s)
                    fp_parts.append(f"S({s})")
                elif imm in ip_to_fid:
                    fp_parts.append("FNADDR")
                elif 0 <= imm < image.header.data_length + image.header.lit_length + image.header.bss_length and imm >= 256:
                    fp_parts.append("GADDR")
                else:
                    fp_parts.append(f"C({imm})")
            elif op in qa.IMM32_OP_INDICES and imm is not None:
                op_name = qa.OPCODE_NAME_BY_INDEX.get(op, str(op))
                if op_name in qa.BRANCH_OPS:
                    rel = imm - fn.entry_ip
                    fp_parts.append(f"{op}:{rel}")
                else:
                    fp_parts.append(f"{op}:{imm}")
            elif op in qa.IMM8_OP_INDICES:
                fp_parts.append(f"{op}:{imm}")
            else:
                fp_parts.append(str(op))

        fingerprint = hashlib.sha1("|".join(fp_parts).encode("utf-8", "replace")).hexdigest()[:16]

        records.append(
            {
                "func_id": fn.func_id,
                "entry_ip": fn.entry_ip,
                "end_ip": fn.end_ip,
                "insn_count": fn.insn_count,
                "frame_size": fn.frame_size,
                "direct_calls_ips": direct_calls,
                "direct_calls_fids": [ip_to_fid[t] for t in direct_calls if t in ip_to_fid],
                "indirect_call_count": indirect_calls,
                "syscalls": [
                    {"target": t, "name": syscall_map.get(t, f"UNKNOWN_SYSCALL_{t}")}
                    for t in syscalls
                ],
                "lit_strings": lit_refs,
                "fingerprint": fingerprint,
                "callers_fids": [],
            }
        )

    for rec in records:
        rec["callers_fids"] = sorted(callers_map.get(rec["func_id"], set()))

    return records, ip_to_fid


def extract_vmmain_dispatch(
    instrs: List[Tuple[int, Optional[int], int]],
    fn0: Dict[str, Any],
    ip_to_fid: Dict[int, int],
    expected_names: Dict[int, str],
) -> List[Dict[str, Any]]:
    """Extract command -> target_ip from vmMain (func_id 0).

    LCC compiles vmMain's switch(command) as comparisons (OP_EQ/OP_NE with small
    command IDs) or a jump table followed by direct OP_CALL to each handler.
    We scan vmMain sequentially for case comparisons and the first direct call
    in each case arm, plus direct call order fallback.
    """
    op_const = qa.OPCODE_INDEX_BY_NAME["OP_CONST"]
    op_call = qa.OPCODE_INDEX_BY_NAME["OP_CALL"]
    op_eq = qa.OPCODE_INDEX_BY_NAME["OP_EQ"]
    op_ne = qa.OPCODE_INDEX_BY_NAME["OP_NE"]

    # Find each (command_id -> label_ip) from OP_CONST <cmd>; OP_EQ <target>
    case_labels: Dict[int, int] = {}
    for ip in range(fn0["entry_ip"], fn0["end_ip"] - 1):
        op, imm, _ = instrs[ip]
        op2, imm2, _ = instrs[ip + 1]
        if op == op_const and imm is not None and 0 <= imm <= 30 and op2 == op_eq and imm2 is not None:
            case_labels[imm] = imm2
        # Also catch NE jump-over (e.g. if (cmd != 0) goto next; call ... )
        if op == op_const and imm is not None and 0 <= imm <= 30 and op2 == op_ne and imm2 is not None:
            case_labels[imm] = ip + 2

    # For each case label, scan forward until OP_LEAVE / OP_JUMP to find first direct call
    op_leave = qa.OPCODE_INDEX_BY_NAME["OP_LEAVE"]
    op_jump = qa.OPCODE_INDEX_BY_NAME["OP_JUMP"]
    results: List[Dict[str, Any]] = []
    for cmd_id in sorted(case_labels):
        start = case_labels[cmd_id]
        target_ip = None
        for ip in range(start, min(start + 60, fn0["end_ip"])):
            op, _imm, _ = instrs[ip]
            if op == op_call and ip > fn0["entry_ip"] and instrs[ip - 1][0] == op_const:
                tgt = instrs[ip - 1][1]
                if tgt is not None and tgt > 0:
                    target_ip = tgt
                    break
            if op in (op_leave, op_jump):
                break
        results.append(
            {
                "command": cmd_id,
                "expected_name": expected_names.get(cmd_id),
                "label_ip": start,
                "target_ip": target_ip,
                "target_fid": ip_to_fid.get(target_ip) if target_ip is not None else None,
            }
        )
    return results


def extract_cvar_table(
    image: qa.QvmImage,
    entry_size: int,
    anchor: Optional[str],
    min_run: int = 8,
) -> List[Dict[str, Any]]:
    data = image.data
    lit = image.lit
    dlen = image.header.data_length
    fields = entry_size // 4

    def read_lit(ptr: int) -> Optional[str]:
        if ptr < dlen or ptr >= dlen + len(lit):
            return None
        off = ptr - dlen
        end = lit.find(b"\x00", off)
        if end == -1:
            return None
        raw = lit[off:end]
        try:
            return raw.decode("ascii")
        except UnicodeDecodeError:
            return raw.decode("latin-1")

    bss_start = dlen + len(lit)
    bss_end = bss_start + image.header.bss_length

    entries: List[Dict[str, Any]] = []
    for offset in range(0, len(data) - entry_size + 1, 4):
        vals = struct.unpack_from(f"<{fields}i", data, offset)
        vmcvar_ptr = vals[0]
        if vmcvar_ptr != 0 and not (bss_start <= vmcvar_ptr < bss_end):
            continue
        if vals[3] < 0 or vals[3] > 0xFFFF:
            continue
        name = read_lit(vals[1])
        if not name or not CVAR_NAME_RE.match(name):
            continue
        default = read_lit(vals[2])
        if default is None:
            continue
        entry: Dict[str, Any] = {
            "data_offset": offset,
            "vmcvar_ptr": vals[0],
            "name": name,
            "default": default,
            "flags": vals[3],
        }
        if fields >= 5:
            entry["modification_count"] = vals[4]
        if fields >= 6:
            entry["track_change"] = vals[5]
        if fields >= 7:
            entry["team_shader"] = vals[6]
        entries.append(entry)

    # Group contiguous runs with stride == entry_size
    entries.sort(key=lambda e: e["data_offset"])
    runs: List[List[Dict[str, Any]]] = []
    cur: List[Dict[str, Any]] = []
    for e in entries:
        if not cur or e["data_offset"] == cur[-1]["data_offset"] + entry_size:
            cur.append(e)
        else:
            runs.append(cur)
            cur = [e]
    if cur:
        runs.append(cur)

    if anchor:
        for run in runs:
            if len(run) >= min_run and any(e["name"] == anchor for e in run):
                return run
    valid = [r for r in runs if len(r) >= min_run]
    return max(valid, key=len) if valid else []


def extract_bg_itemlist(image: qa.QvmImage) -> Dict[str, Any]:
    """Auto-detect sizeof(gitem_t) by measuring stride between item_armor_shard and item_armor_combat."""
    lit_strings = image.extract_lit_strings()
    data = image.data
    dlen = image.header.data_length

    shard_ptrs = [p for p, s in lit_strings.items() if s == "item_armor_shard"]
    combat_ptrs = [p for p, s in lit_strings.items() if s == "item_armor_combat"]
    if not shard_ptrs or not combat_ptrs:
        return {"found": False, "error": "anchor strings not found"}

    shard_offs = [
        off for off in range(0, dlen - 4, 4)
        if struct.unpack_from("<I", data, off)[0] in shard_ptrs
    ]
    combat_offs = [
        off for off in range(0, dlen - 4, 4)
        if struct.unpack_from("<I", data, off)[0] in combat_ptrs
    ]

    stride = None
    item1_off = None
    for so in shard_offs:
        for co in combat_offs:
            diff = co - so
            if 44 <= diff <= 256 and diff % 4 == 0:
                # Entry 0 (index 0) has classname==NULL, pickup_sound==NULL, world_model[0]==NULL
                if so >= diff:
                    prev_vals = struct.unpack_from("<3I", data, so - diff)
                    if prev_vals == (0, 0, 0):
                        stride = diff
                        item1_off = so
                        break
        if stride is not None:
            break

    if stride is None or item1_off is None:
        return {"found": False, "error": f"could not determine stride (shard={shard_offs}, combat={combat_offs})"}

    def get_str(ptr: int) -> Optional[str]:
        if ptr == 0:
            return None
        if ptr in lit_strings:
            return lit_strings[ptr]
        if dlen <= ptr < dlen + len(image.lit) and image.lit[ptr - dlen] == 0:
            return ""
        return None

    nwords = stride // 4
    base_off = item1_off - stride
    items: List[Dict[str, Any]] = []
    off = item1_off
    idx = 1
    while off + stride <= dlen:
        vals = struct.unpack_from(f"<{nwords}I", data, off)
        if vals[0] == 0:
            break
        decoded_fields = []
        for wi, v in enumerate(vals):
            decoded_fields.append(
                {
                    "word": wi,
                    "offset": wi * 4,
                    "raw": v,
                    "signed": struct.unpack("<i", struct.pack("<I", v))[0],
                    "str": get_str(v),
                }
            )
        items.append(
            {
                "idx": idx,
                "data_offset": off,
                "classname": get_str(vals[0]),
                "pickup_sound": get_str(vals[1]),
                "raw_words": list(vals),
                "fields": decoded_fields,
            }
        )
        off += stride
        idx += 1

    field_map = _infer_gitem_layout(items, nwords)
    compact_items = []
    for it in items:
        vals = it["raw_words"]
        row: Dict[str, Any] = {
            "idx": it["idx"],
            "classname": get_str(vals[0]),
            "pickup_sound": get_str(vals[1]),
        }
        if field_map:
            m_start, m_end = field_map["world_model_range"]
            row["world_model"] = [get_str(vals[i]) for i in range(m_start, m_end)]
            row["icon"] = get_str(vals[field_map["icon"]])
            row["pickup_name"] = get_str(vals[field_map["pickup_name"]])
            row["quantity"] = struct.unpack("<i", struct.pack("<I", vals[field_map["quantity"]]))[0]
            row["giType"] = vals[field_map["giType"]]
            row["giTag"] = vals[field_map["giTag"]]
            row["precaches"] = get_str(vals[field_map["precaches"]])
            row["sounds"] = get_str(vals[field_map["sounds"]])
            extra_start = field_map["sounds"] + 1
            if extra_start < nwords:
                row["extra_words"] = [
                    {
                        "word": i,
                        "offset": i * 4,
                        "val": vals[i],
                        "str": get_str(vals[i]),
                    }
                    for i in range(extra_start, nwords)
                ]
        else:
            row["fields"] = it["fields"]
        compact_items.append(row)

    return {
        "found": True,
        "base_offset": base_off,
        "sizeof_gitem_t": stride,
        "num_words": nwords,
        "field_map": field_map,
        "item_count": len(compact_items),
        "items": compact_items,
    }


def _infer_gitem_layout(items: List[Dict[str, Any]], nwords: int) -> Optional[Dict[str, Any]]:
    if not items:
        return None
    # Locate "icons/iconr_shard" and "Armor Shard" in item 1!
    shard = items[0]
    icon_w = None
    name_w = None
    for f in shard["fields"]:
        s = f["str"] or ""
        if s.startswith("icons/"):
            icon_w = f["word"]
        elif s == "Armor Shard":
            name_w = f["word"]
    if icon_w is None or name_w is None or name_w != icon_w + 1:
        return None
    if name_w + 5 >= nwords:
        return None
    return {
        "classname": 0,
        "pickup_sound": 1,
        "world_model_range": [2, icon_w],
        "max_item_models": icon_w - 2,
        "icon": icon_w,
        "pickup_name": name_w,
        "quantity": name_w + 1,
        "giType": name_w + 2,
        "giTag": name_w + 3,
        "precaches": name_w + 4,
        "sounds": name_w + 5,
        "extra_word_count": nwords - (name_w + 6),
    }


def extract_pointer_func_table(
    image: qa.QvmImage,
    ip_to_fid: Dict[int, int],
    anchor_str: str,
) -> List[Dict[str, Any]]:
    """Extract a NULL-terminated { const char *name; void (*fn)(...); } table (e.g., spawns[] or commands[])."""
    lit_strings = image.extract_lit_strings()
    data = image.data
    dlen = image.header.data_length

    anchor_ptrs = [p for p, s in lit_strings.items() if s == anchor_str]
    if not anchor_ptrs:
        return []

    start_off = None
    for off in range(0, dlen - 8, 4):
        p_str, fn_ip = struct.unpack_from("<2I", data, off)
        if p_str in anchor_ptrs and fn_ip in ip_to_fid:
            start_off = off
            break
    if start_off is None:
        return []

    # Walk backward in case anchor wasn't entry 0
    while start_off >= 8:
        p_str, fn_ip = struct.unpack_from("<2I", data, start_off - 8)
        s = lit_strings.get(p_str)
        if s and fn_ip in ip_to_fid and all(32 <= ord(c) < 127 for c in s):
            start_off -= 8
        else:
            break

    rows: List[Dict[str, Any]] = []
    off = start_off
    while off + 8 <= dlen:
        p_str, fn_ip = struct.unpack_from("<2I", data, off)
        if p_str == 0:
            break
        s = lit_strings.get(p_str)
        if not s or fn_ip not in ip_to_fid:
            break
        rows.append(
            {
                "index": len(rows),
                "data_offset": off,
                "name": s,
                "func_ip": fn_ip,
                "func_id": ip_to_fid[fn_ip],
            }
        )
        off += 8
    return rows


def extract_string_pointer_array(
    image: qa.QvmImage,
    anchor_str: str,
    max_len: int = 256,
) -> List[Dict[str, Any]]:
    """Extract a contiguous array of const char* pointers in .data containing anchor_str."""
    lit_strings = image.extract_lit_strings()
    data = image.data
    dlen = image.header.data_length
    anchor_ptrs = [p for p, s in lit_strings.items() if s == anchor_str]
    if not anchor_ptrs:
        return []

    hit_off = None
    for off in range(0, dlen - 4, 4):
        p = struct.unpack_from("<I", data, off)[0]
        if p in anchor_ptrs:
            hit_off = off
            break
    if hit_off is None:
        return []

    # Walk backward while valid lit string pointers
    start_off = hit_off
    while start_off >= 4:
        p = struct.unpack_from("<I", data, start_off - 4)[0]
        if p in lit_strings:
            start_off -= 4
        else:
            break

    out: List[Dict[str, Any]] = []
    off = start_off
    while off + 4 <= dlen and len(out) < max_len:
        p = struct.unpack_from("<I", data, off)[0]
        if p not in lit_strings:
            break
        out.append({"index": len(out), "data_offset": off, "value": lit_strings[p]})
        off += 4
    return out


def match_functions_to_stock(
    retail_funcs: List[Dict[str, Any]],
    stock_funcs: List[Dict[str, Any]],
    stock_code_syms: Dict[int, str],
    vmmain_entries: List[Dict[str, Any]],
    spawns: List[Dict[str, Any]],
    cgame_cmds: List[Dict[str, Any]],
    mod_name: str,
) -> Dict[str, Any]:
    """Multi-pass symbol matching from retail functions to compiled stock Q3A 1.32b .map names."""
    # Annotate stock functions with their true .map names
    stock_by_name: Dict[str, Dict[str, Any]] = {}
    for sf in stock_funcs:
        nm = stock_code_syms.get(sf["entry_ip"])
        if nm:
            sf["name"] = nm
            stock_by_name[nm] = sf

    matched_by_fid: Dict[int, Tuple[str, str, float]] = {}  # fid -> (name, method, conf)
    used_names: Set[str] = set()

    def assign(fid: int, name: str, method: str, conf: float) -> None:
        if fid in matched_by_fid or name in used_names:
            return
        matched_by_fid[fid] = (name, method, conf)
        used_names.add(name)

    # Pass 0: vmMain + vmMain dispatch targets
    assign(0, "vmMain", "entry0", 1.0)
    for row in vmmain_entries:
        if row["target_fid"] is not None and row["expected_name"]:
            assign(row["target_fid"], row["expected_name"], "vmMain_dispatch", 1.0)

    # Pass 1: spawns[] (qagame) & commands[] (cgame)
    for sp in spawns:
        # Match against stock spawns or infer SP_<classname>
        # If stock has SP_<classname> use exact stock name, else SP_<classname>
        cname = sp["name"]
        # Try common Q3A spawn name conventions
        candidates = [f"SP_{cname}"]
        chosen = None
        for cand in candidates:
            if cand in stock_by_name:
                chosen = cand
                break
        if chosen is None:
            # Find matching stock function by checking stock spawns
            chosen = f"SP_{cname}"
        assign(sp["func_id"], chosen, "spawns_table", 0.98)

    if mod_name == "cgame":
        # Map known stock command names -> exact C handler names if present in stock_by_name
        cmd_to_c = {
            "testgun": "CG_TestGun_f",
            "testmodel": "CG_TestModel_f",
            "nextframe": "CG_TestModelNextFrame_f",
            "prevframe": "CG_TestModelPrevFrame_f",
            "nextskin": "CG_TestModelNextSkin_f",
            "prevskin": "CG_TestModelPrevSkin_f",
            "viewpos": "CG_Viewpos_f",
            "+scores": "CG_ScoresDown_f",
            "-scores": "CG_ScoresUp_f",
            "+zoom": "CG_ZoomDown_f",
            "-zoom": "CG_ZoomUp_f",
            "sizeup": "CG_SizeUp_f",
            "sizedown": "CG_SizeDown_f",
            "weapnext": "CG_NextWeapon_f",
            "weapprev": "CG_PrevWeapon_f",
            "weapon": "CG_Weapon_f",
            "tell_target": "CG_TellTarget_f",
            "tell_attacker": "CG_TellAttacker_f",
            "vtell_target": "CG_VoiceTellTarget_f",
            "vtell_attacker": "CG_VoiceTellAttacker_f",
            "tcmd": "CG_TargetCommand_f",
            "nextTeamMember": "CG_NextTeamMember_f",
            "prevTeamMember": "CG_PrevTeamMember_f",
            "nextOrder": "CG_NextOrder_f",
            "confirmOrder": "CG_ConfirmOrder_f",
            "denyOrder": "CG_DenyOrder_f",
            "taskOffense": "CG_TaskOffense_f",
            "taskDefense": "CG_TaskDefense_f",
            "taskPatrol": "CG_TaskPatrol_f",
            "taskCamp": "CG_TaskCamp_f",
            "taskFollow": "CG_TaskFollow_f",
            "taskRetrieve": "CG_TaskRetrieve_f",
            "taskEscort": "CG_TaskEscort_f",
            "taskSuicide": "CG_TaskSuicide_f",
            "taskOwnFlag": "CG_TaskOwnFlag_f",
            "tauntKillInsult": "CG_TauntKillInsult_f",
            "tauntPraise": "CG_TauntPraise_f",
            "tauntTaunt": "CG_TauntTaunt_f",
            "tauntDeathInsult": "CG_TauntDeathInsult_f",
            "tauntGauntlet": "CG_TauntGauntlet_f",
            "spWin": "CG_spWin_f",
            "spLose": "CG_spLose_f",
            "scoresDown": "CG_scrollScoresDown_f",
            "scoresUp": "CG_scrollScoresUp_f",
            "startOrbit": "CG_StartOrbit_f",
            "loaddeferred": "CG_LoadDeferredPlayers",
        }
        for cmd in cgame_cmds:
            cname = cmd["name"]
            fn_name = cmd_to_c.get(cname, f"CG_Cmd_{re.sub(r'[^A-Za-z0-9_]', '_', cname)}_f")
            assign(cmd["func_id"], fn_name, "cgame_commands_table", 0.98)

    # Pass 2: Exact bytecode fingerprint match against stock Q3A!
    stock_by_fp: Dict[str, List[Dict[str, Any]]] = defaultdict(list)
    for sf in stock_funcs:
        if "name" in sf:
            stock_by_fp[sf["fingerprint"]].append(sf)

    retail_by_fp: Dict[str, List[Dict[str, Any]]] = defaultdict(list)
    for rf in retail_funcs:
        retail_by_fp[rf["fingerprint"]].append(rf)

    for fp, s_list in stock_by_fp.items():
        if len(s_list) == 1 and len(retail_by_fp.get(fp, [])) == 1:
            rf = retail_by_fp[fp][0]
            sf = s_list[0]
            if sf["insn_count"] >= 12:
                assign(rf["func_id"], sf["name"], "exact_fingerprint", 0.99)

    # Pass 3: Unique .lit string anchor matching
    stock_str_owners: Dict[str, List[Dict[str, Any]]] = defaultdict(list)
    for sf in stock_funcs:
        if "name" in sf:
            for s in sf["lit_strings"]:
                if len(s) >= 4:
                    stock_str_owners[s].append(sf)

    retail_str_owners: Dict[str, List[Dict[str, Any]]] = defaultdict(list)
    for rf in retail_funcs:
        for s in rf["lit_strings"]:
            if len(s) >= 4:
                retail_str_owners[s].append(rf)

    # Score candidate pairs by count of mutually-unique shared strings
    pair_votes: Dict[Tuple[int, str], int] = Counter()
    for s, s_owners in stock_str_owners.items():
        if len(s_owners) == 1:
            r_owners = retail_str_owners.get(s, [])
            if len(r_owners) == 1:
                pair_votes[(r_owners[0]["func_id"], s_owners[0]["name"])] += 1

    # Assign highest-vote unambiguous string matches
    for (fid, sname), votes in sorted(pair_votes.items(), key=lambda kv: -kv[1]):
        if fid in matched_by_fid or sname in used_names:
            continue
        # Ensure this fid doesn't tie with another stock name
        other = [v for (f2, n2), v in pair_votes.items() if f2 == fid and n2 != sname and n2 not in used_names]
        if other and max(other) >= votes:
            continue
        conf = min(0.95, 0.78 + 0.05 * votes)
        assign(fid, sname, f"unique_lit_strings({votes})", round(conf, 2))

    # Pass 4: Exact callee-list order propagation from matched functions (2 iterations)
    for _it in range(2):
        new_assigns: List[Tuple[int, str, str, float]] = []
        for rf in retail_funcs:
            fid = rf["func_id"]
            if fid not in matched_by_fid:
                continue
            rname = matched_by_fid[fid][0]
            sf = stock_by_name.get(rname)
            if sf is None:
                continue
            r_callees = rf["direct_calls_fids"]
            s_callee_names = [stock_code_syms.get(ip) for ip in sf["direct_calls_ips"]]
            if len(r_callees) == len(s_callee_names) and len(r_callees) > 0:
                for rc_fid, sc_nm in zip(r_callees, s_callee_names):
                    if sc_nm and rc_fid not in matched_by_fid and sc_nm not in used_names:
                        # Sanity check instruction count proximity (within 3x)
                        rc_ins = retail_funcs[rc_fid]["insn_count"]
                        sc_ins = stock_by_name[sc_nm]["insn_count"] if sc_nm in stock_by_name else rc_ins
                        if sc_ins > 0 and 0.25 <= (rc_ins / sc_ins) <= 4.0:
                            new_assigns.append((rc_fid, sc_nm, f"callee_pos_from({rname})", 0.80))
        for fid, nm, meth, conf in new_assigns:
            assign(fid, nm, meth, conf)

    # Apply matches back to retail_funcs
    for rf in retail_funcs:
        fid = rf["func_id"]
        if fid in matched_by_fid:
            nm, meth, conf = matched_by_fid[fid]
            rf["matched_name"] = nm
            rf["match_method"] = meth
            rf["match_confidence"] = conf
            if nm in stock_by_name:
                rf["stock_insn_count"] = stock_by_name[nm]["insn_count"]
                rf["insn_delta_vs_stock"] = rf["insn_count"] - stock_by_name[nm]["insn_count"]
                rf["exact_match_to_stock"] = rf["fingerprint"] == stock_by_name[nm]["fingerprint"]
        else:
            rf["matched_name"] = None
            rf["match_method"] = None
            rf["match_confidence"] = 0.0

    # Summary stats
    exact_matches = sum(1 for r in retail_funcs if r.get("exact_match_to_stock"))
    modified_matches = sum(
        1 for r in retail_funcs if r["matched_name"] and r.get("stock_insn_count") is not None and not r.get("exact_match_to_stock")
    )
    inferred_only = sum(
        1 for r in retail_funcs if r["matched_name"] and r.get("stock_insn_count") is None
    )
    unmatched = sum(1 for r in retail_funcs if not r["matched_name"])
    return {
        "retail_function_count": len(retail_funcs),
        "stock_function_count": len(stock_funcs),
        "matched_total": len(matched_by_fid),
        "exact_match_to_stock": exact_matches,
        "matched_but_modified_vs_stock": modified_matches,
        "matched_new_table_entries": inferred_only,
        "unmatched_functions": unmatched,
    }


def diff_099e_vs_099f(
    funcs_99e: List[Dict[str, Any]],
    funcs_99f: List[Dict[str, Any]],
) -> Dict[str, Any]:
    """Compare v0.99e and v0.99f functions by exact fingerprint to isolate the exact v0.99f patch."""
    fp_99e = Counter(f["fingerprint"] for f in funcs_99e)
    fp_99f = Counter(f["fingerprint"] for f in funcs_99f)

    # Functions present identically in both
    unchanged_99f = []
    changed_or_new_99f = []
    rem_e = Counter(fp_99e)
    for f in funcs_99f:
        if rem_e[f["fingerprint"]] > 0:
            rem_e[f["fingerprint"]] -= 1
            unchanged_99f.append(f["func_id"])
            f["status_vs_099e"] = "unchanged"
        else:
            changed_or_new_99f.append(
                {
                    "func_id": f["func_id"],
                    "entry_ip": f["entry_ip"],
                    "insn_count": f["insn_count"],
                    "frame_size": f["frame_size"],
                    "matched_name": f.get("matched_name"),
                    "lit_strings": f["lit_strings"][:12],
                    "syscalls": sorted(set(s["name"] for s in f["syscalls"])),
                }
            )
            f["status_vs_099e"] = "changed_or_added_in_099f"

    rem_f = Counter(fp_99f)
    changed_or_removed_99e = []
    for f in funcs_99e:
        if rem_f[f["fingerprint"]] > 0:
            rem_f[f["fingerprint"]] -= 1
        else:
            changed_or_removed_99e.append(
                {
                    "func_id": f["func_id"],
                    "entry_ip": f["entry_ip"],
                    "insn_count": f["insn_count"],
                    "lit_strings": f["lit_strings"][:12],
                }
            )

    return {
        "funcs_099e": len(funcs_99e),
        "funcs_099f": len(funcs_99f),
        "unchanged_count": len(unchanged_99f),
        "changed_or_added_in_099f_count": len(changed_or_new_99f),
        "changed_or_removed_in_099e_count": len(changed_or_removed_99e),
        "changed_or_added_in_099f": changed_or_new_99f,
        "changed_or_removed_in_099e": changed_or_removed_99e,
    }


def diff_cvar_tables(
    gen_cvars: List[Dict[str, Any]],
    stock_cvars: List[Dict[str, Any]],
) -> Dict[str, Any]:
    g_map = {e["name"]: e for e in gen_cvars}
    s_map = {e["name"]: e for e in stock_cvars}
    added = [g_map[k] for k in sorted(set(g_map) - set(s_map))]
    removed = [s_map[k] for k in sorted(set(s_map) - set(g_map))]
    changed = []
    for k in sorted(set(g_map) & set(s_map)):
        ge, se = g_map[k], s_map[k]
        diffs = {}
        for fld in ("default", "flags", "track_change", "team_shader"):
            if fld in ge and fld in se and ge[fld] != se[fld]:
                diffs[fld] = {"stock": se[fld], "generations": ge[fld]}
        if diffs:
            changed.append({"name": k, "diffs": diffs})
    return {
        "generations_count": len(gen_cvars),
        "stock_count": len(stock_cvars),
        "added_count": len(added),
        "removed_count": len(removed),
        "changed_count": len(changed),
        "added": added,
        "removed": removed,
        "changed": changed,
    }


def summarize_syscalls(
    funcs: List[Dict[str, Any]],
    syscall_map: Dict[int, str],
) -> Dict[str, Any]:
    counts: Counter = Counter()
    callers: Dict[int, List[int]] = defaultdict(list)
    for fn in funcs:
        seen_in_fn = set()
        for sc in fn["syscalls"]:
            t = sc["target"]
            counts[t] += 1
            if t not in seen_in_fn:
                seen_in_fn.add(t)
                callers[t].append(fn["func_id"])

    rows = []
    for tgt in sorted(counts.keys(), reverse=True):
        rows.append(
            {
                "target": tgt,
                "syscall_num": -(tgt + 1),
                "name": syscall_map.get(tgt, f"UNKNOWN_SYSCALL_{tgt}"),
                "call_sites": counts[tgt],
                "caller_func_count": len(callers[tgt]),
            }
        )
    return {
        "unique_syscalls_used": len(rows),
        "total_syscall_sites": sum(counts.values()),
        "unknown_syscalls": [r for r in rows if r["name"].startswith("UNKNOWN_")],
        "syscalls": rows,
    }


def write_json(path: Path, data: Any) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def run_module(mod: str, build_dir: Path) -> Dict[str, Any]:
    cfg = MODULE_CONFIG[mod]
    syscall_map = parse_syscalls_asm(cfg["syscalls_asm"])

    p_99f = REPO_ROOT / f"ref/QVM/Generations_099f/{mod}.qvm"
    p_99e = REPO_ROOT / f"ref/QVM/Generations_099e/{mod}.qvm"
    p_base = REPO_ROOT / f"ref/QVM/Quake3Arena_132b/{mod}.qvm"
    p_mp = REPO_ROOT / f"ref/QVM/Missionpack_132b/{mod}.qvm"
    p_built = build_dir / mod / f"{mod}.qvm"
    p_map = build_dir / mod / f"{mod}.map"

    img_99f = qa.read_qvm(p_99f)
    ins_99f, w_99f = qa.decode_instructions(img_99f)

    img_99e = qa.read_qvm(p_99e)
    ins_99e, w_99e = qa.decode_instructions(img_99e)

    img_base = qa.read_qvm(p_base)
    ins_base, w_base = qa.decode_instructions(img_base)

    img_mp = qa.read_qvm(p_mp)
    ins_mp, w_mp = qa.decode_instructions(img_mp)

    # 1. Summaries
    summaries = {
        "generations_099f": qa.build_summary(img_99f, ins_99f, w_99f),
        "generations_099e": qa.build_summary(img_99e, ins_99e, w_99e),
        "baseq3_132b": qa.build_summary(img_base, ins_base, w_base),
        "missionpack_132b": qa.build_summary(img_mp, ins_mp, w_mp),
    }
    write_json(ANALYSIS_DIR / f"{mod}_summary.json", summaries)

    # 2. Functions & syscalls
    funcs_99f, ip_to_fid_99f = analyze_functions(img_99f, ins_99f, syscall_map)
    funcs_99e, _ = analyze_functions(img_99e, ins_99e, syscall_map)
    funcs_base, _ = analyze_functions(img_base, ins_base, syscall_map)
    funcs_mp, _ = analyze_functions(img_mp, ins_mp, syscall_map)

    sc_99f = summarize_syscalls(funcs_99f, syscall_map)
    sc_base = summarize_syscalls(funcs_base, syscall_map)
    sc_mp = summarize_syscalls(funcs_mp, syscall_map)
    sc_99f_set = {r["target"] for r in sc_99f["syscalls"]}
    sc_base_set = {r["target"] for r in sc_base["syscalls"]}
    sc_mp_set = {r["target"] for r in sc_mp["syscalls"]}
    write_json(
        ANALYSIS_DIR / f"{mod}_syscalls.json",
        {
            "generations_099f": sc_99f,
            "diff_vs_baseq3_132b": {
                "only_in_generations": [
                    {"target": t, "name": syscall_map.get(t, f"UNKNOWN_{t}")}
                    for t in sorted(sc_99f_set - sc_base_set, reverse=True)
                ],
                "only_in_baseq3": [
                    {"target": t, "name": syscall_map.get(t, f"UNKNOWN_{t}")}
                    for t in sorted(sc_base_set - sc_99f_set, reverse=True)
                ],
            },
            "diff_vs_missionpack_132b": {
                "only_in_generations": [
                    {"target": t, "name": syscall_map.get(t, f"UNKNOWN_{t}")}
                    for t in sorted(sc_99f_set - sc_mp_set, reverse=True)
                ],
                "only_in_missionpack": [
                    {"target": t, "name": syscall_map.get(t, f"UNKNOWN_{t}")}
                    for t in sorted(sc_mp_set - sc_99f_set, reverse=True)
                ],
            },
        },
    )

    # 3. vmMain dispatch
    vmmain = extract_vmmain_dispatch(ins_99f, funcs_99f[0], ip_to_fid_99f, cfg["vmmain_names"])

    # 4. Cvars
    entry_size = cfg["cvar_entry_size"]
    anchor = cfg["cvar_anchor"]
    cvars_99f = extract_cvar_table(img_99f, entry_size, anchor)
    cvars_99e = extract_cvar_table(img_99e, entry_size, anchor)
    cvars_base = extract_cvar_table(img_base, entry_size, anchor)
    cvars_mp = extract_cvar_table(img_mp, entry_size, anchor)
    cvar_payload = {
        "entry_size": entry_size,
        "generations_099f": cvars_99f,
        "diff_vs_baseq3_132b": diff_cvar_tables(cvars_99f, cvars_base),
        "diff_vs_missionpack_132b": diff_cvar_tables(cvars_99f, cvars_mp),
        "diff_099f_vs_099e": diff_cvar_tables(cvars_99f, cvars_99e),
    }
    write_json(ANALYSIS_DIR / f"{mod}_cvars.json", cvar_payload)

    # 5. bg_itemlist
    items_99f = extract_bg_itemlist(img_99f)
    items_base = extract_bg_itemlist(img_base)
    items_mp = extract_bg_itemlist(img_mp)
    write_json(
        ANALYSIS_DIR / f"{mod}_itemlist.json",
        {
            "generations_099f": items_99f,
            "baseq3_132b_summary": {
                "found": items_base.get("found"),
                "sizeof_gitem_t": items_base.get("sizeof_gitem_t"),
                "item_count": items_base.get("item_count"),
            },
            "missionpack_132b_summary": {
                "found": items_mp.get("found"),
                "sizeof_gitem_t": items_mp.get("sizeof_gitem_t"),
                "item_count": items_mp.get("item_count"),
            },
        },
    )

    # 6. Module-specific tables
    spawns_99f: List[Dict[str, Any]] = []
    cgame_cmds_99f: List[Dict[str, Any]] = []
    tables_out: Dict[str, Any] = {"vmMain_dispatch": vmmain}

    if mod == "qagame":
        spawns_99f = extract_pointer_func_table(img_99f, ip_to_fid_99f, "info_player_start")
        _, ip_to_fid_base = analyze_functions(img_base, ins_base, syscall_map)
        spawns_base = extract_pointer_func_table(img_base, ip_to_fid_base, "info_player_start")
        s99 = {s["name"] for s in spawns_99f}
        sbase = {s["name"] for s in spawns_base}
        write_json(
            ANALYSIS_DIR / "qagame_spawns.json",
            {
                "retail_count": len(spawns_99f),
                "baseq3_count": len(spawns_base),
                "added_vs_baseq3": sorted(s99 - sbase),
                "removed_vs_baseq3": sorted(sbase - s99),
                "spawns": spawns_99f,
            },
        )
        tables_out["modNames"] = extract_string_pointer_array(img_99f, "MOD_UNKNOWN")
        tables_out["entityType_names"] = extract_string_pointer_array(img_99f, "ET_GENERAL          ")
        tables_out["eventnames"] = extract_string_pointer_array(img_99f, "EV_NONE")

    if mod == "cgame":
        cgame_cmds_99f = extract_pointer_func_table(img_99f, ip_to_fid_99f, "testgun")
        _, ip_to_fid_mp = analyze_functions(img_mp, ins_mp, syscall_map)
        cmds_mp = extract_pointer_func_table(img_mp, ip_to_fid_mp, "testgun")
        c99 = {c["name"] for c in cgame_cmds_99f}
        cmp = {c["name"] for c in cmds_mp}
        write_json(
            ANALYSIS_DIR / "cgame_commands.json",
            {
                "retail_count": len(cgame_cmds_99f),
                "missionpack_count": len(cmds_mp),
                "added_vs_missionpack": sorted(c99 - cmp),
                "removed_vs_missionpack": sorted(cmp - c99),
                "commands": cgame_cmds_99f,
            },
        )
        tables_out["eventnames_cgame"] = extract_string_pointer_array(img_99f, "EV_NONE\n")
        if not tables_out["eventnames_cgame"]:
            tables_out["eventnames_cgame"] = extract_string_pointer_array(img_99f, "EV_NONE")

    if mod == "ui":
        tables_out["eventnames_ui"] = extract_string_pointer_array(img_99f, "EV_NONE")
        tables_out["gametype_names"] = extract_string_pointer_array(img_99f, "Free For All")

    write_json(ANALYSIS_DIR / f"{mod}_tables.json", tables_out)

    # 7. Function matching against compiled Q3A 1.32b .map baseline
    match_stats: Dict[str, Any] = {}
    if p_built.is_file() and p_map.is_file():
        img_built = qa.read_qvm(p_built)
        ins_built, _ = qa.decode_instructions(img_built)
        funcs_built, _ = analyze_functions(img_built, ins_built, syscall_map)
        code_syms, _data_syms = parse_q3asm_map(p_map)
        match_stats = match_functions_to_stock(
            funcs_99f, funcs_built, code_syms, vmmain, spawns_99f, cgame_cmds_99f, mod
        )
    else:
        match_stats = {"warning": f"missing {p_built} or {p_map}; run build_qvms.py first for symbol matching"}

    # 8. v0.99e vs v0.99f diff
    delta_99f = diff_099e_vs_099f(funcs_99e, funcs_99f)
    write_json(ANALYSIS_DIR / f"{mod}_diff_099e_to_099f.json", delta_99f)

    # 9. Write full function database (usable directly by qvm_decompile.py --symbols!)
    write_json(
        ANALYSIS_DIR / f"{mod}_functions.json",
        {
            "module": mod,
            "qvm_path": str(p_99f.relative_to(REPO_ROOT).as_posix()),
            "match_stats": match_stats,
            "syscalls": {str(k): v for k, v in syscall_map.items()},
            "functions": funcs_99f,
        },
    )

    # 10. .lit string classification
    lits_99f = set(img_99f.extract_lit_strings().values())
    lits_99e = set(img_99e.extract_lit_strings().values())
    lits_base = set(img_base.extract_lit_strings().values())
    lits_mp = set(img_mp.extract_lit_strings().values())
    gen_new = sorted(lits_99f - lits_base - lits_mp)
    lit_payload = {
        "counts": {
            "generations_099f_unique": len(lits_99f),
            "generations_099e_unique": len(lits_99e),
            "baseq3_132b_unique": len(lits_base),
            "missionpack_132b_unique": len(lits_mp),
            "shared_with_baseq3": len(lits_99f & lits_base),
            "shared_with_missionpack_only": len((lits_99f & lits_mp) - lits_base),
            "generations_new_strings": len(gen_new),
            "added_in_099f_vs_099e": len(lits_99f - lits_99e),
            "removed_in_099f_vs_099e": len(lits_99e - lits_99f),
        },
        "added_in_099f_vs_099e": sorted(lits_99f - lits_99e),
        "removed_in_099f_vs_099e": sorted(lits_99e - lits_99f),
        "generations_new_strings": gen_new,
    }
    write_json(ANALYSIS_DIR / f"{mod}_lit_diff.json", lit_payload)

    return {
        "module": mod,
        "file_size": len(img_99f.raw),
        "insns": len(ins_99f),
        "funcs": len(funcs_99f),
        "cvars": len(cvars_99f),
        "items": items_99f.get("item_count"),
        "sizeof_gitem_t": items_99f.get("sizeof_gitem_t"),
        "syscalls_used": sc_99f["unique_syscalls_used"],
        "unknown_syscalls": len(sc_99f["unknown_syscalls"]),
        "match_stats": match_stats,
        "changed_in_099f": delta_99f["changed_or_added_in_099f_count"],
        "gen_new_lits": len(gen_new),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract Round 1 static QVM evidence for Generations Arena v0.99f")
    parser.add_argument("--build-dir", type=Path, default=REPO_ROOT / "build")
    args = parser.parse_args()

    overview = []
    for mod in ("qagame", "cgame", "ui"):
        res = run_module(mod, args.build_dir)
        overview.append(res)
        ms = res["match_stats"]
        matched_str = (
            f"{ms.get('matched_total', 0)}/{res['funcs']} matched "
            f"(exact={ms.get('exact_match_to_stock', 0)}, mod={ms.get('matched_but_modified_vs_stock', 0)})"
            if "matched_total" in ms
            else "no .map"
        )
        print(
            f"[{mod:6s}] {res['file_size']:>7,} B | {res['insns']:>7,} insns | {res['funcs']:>4} funcs ({matched_str}) | "
            f"cvars={res['cvars']} | items={res['items']} (gitem_t={res['sizeof_gitem_t']}B) | "
            f"syscalls={res['syscalls_used']} (unk={res['unknown_syscalls']}) | "
            f"0.99f_delta_fns={res['changed_in_099f']} | gen_new_lits={res['gen_new_lits']}"
        )

    write_json(ANALYSIS_DIR / "round1_overview.json", overview)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
