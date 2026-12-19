#!/usr/bin/env python3
"""Verify built Generations Arena QVMs against retail Generations Arena v0.99f ground truth.

Checks:
  - Full-file SHA-256 identity and per-section byte diffs (.code, .data, .lit, .bss)
  - QVM header layout, file sizes, instruction counts, and function counts
  - Cvar table parity (count, names, defaults, flags) across qagame, cgame, ui
  - bg_itemlist parity (sizeof(gitem_t), item count, field-for-field comparison)
  - qagame spawns[] table parity & cgame commands[] table parity
  - Compiled .lit string coverage (matched / retail, missing, extra)

Usage:
  python reverse_engineering/tools/verify_parity.py
  python reverse_engineering/tools/verify_parity.py --strict-sha256 --verbose
  python reverse_engineering/tools/verify_parity.py --json .agents/temp/parity_report.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys
from typing import Any, Dict, List, Optional, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[1]
DEFAULT_BUILD_DIR = REPO_ROOT / "build"
DEFAULT_RETAIL_DIR = REPO_ROOT / "ref/QVM/Generations_099f"

sys.path.insert(0, str(SCRIPT_DIR))
import qvm_analyze as qa  # noqa: E402
import qvm_extract_evidence as ev  # noqa: E402


def _diff_bytes(a: bytes, b: bytes) -> int:
    if a == b:
        return 0
    common = min(len(a), len(b))
    return sum(x != y for x, y in zip(a[:common], b[:common])) + abs(len(a) - len(b))


def verify_module(
    mod: str,
    retail_path: Path,
    built_path: Path,
    strict_sha256: bool = False,
) -> Tuple[Dict[str, Any], List[str]]:
    failures: List[str] = []
    cfg = ev.MODULE_CONFIG[mod]

    rq = qa.read_qvm(retail_path)
    ri, _ = qa.decode_instructions(rq)
    rf = qa.extract_functions(ri)
    r_ip_to_fid = {f.entry_ip: f.func_id for f in rf}

    bq = qa.read_qvm(built_path)
    bi, _ = qa.decode_instructions(bq)
    bf = qa.extract_functions(bi)
    b_ip_to_fid = {f.entry_ip: f.func_id for f in bf}

    retail_sha256 = hashlib.sha256(rq.raw).hexdigest()
    built_sha256 = hashlib.sha256(bq.raw).hexdigest()
    sha256_match = retail_sha256 == built_sha256
    section_diffs = {
        "header_match": rq.header == bq.header,
        "code_byte_diffs": _diff_bytes(bq.code, rq.code),
        "data_byte_diffs": _diff_bytes(bq.data, rq.data),
        "lit_byte_diffs": _diff_bytes(bq.lit, rq.lit),
        "bss_match": bq.header.bss_length == rq.header.bss_length,
    }
    if strict_sha256 and not sha256_match:
        failures.append(
            f"[{mod}] SHA-256 mismatch: built={built_sha256} retail={retail_sha256} "
            f"(code={section_diffs['code_byte_diffs']}B, data={section_diffs['data_byte_diffs']}B, "
            f"lit={section_diffs['lit_byte_diffs']}B, bss_match={section_diffs['bss_match']})"
        )

    # Cvars
    r_cvars = ev.extract_cvar_table(rq, cfg["cvar_entry_size"], cfg["cvar_anchor"])
    b_cvars = ev.extract_cvar_table(bq, cfg["cvar_entry_size"], cfg["cvar_anchor"])
    cvar_diff = ev.diff_cvar_tables(b_cvars, r_cvars)
    # Note: diff_cvar_tables(a, b) treats b as stock/target, a as candidate
    cvar_diffs = cvar_diff["added_count"] + cvar_diff["removed_count"] + cvar_diff["changed_count"]
    if cvar_diffs != 0:
        failures.append(
            f"[{mod}] cvar parity: {len(b_cvars)}/{len(r_cvars)} "
            f"(missing={cvar_diff['removed_count']}, extra={cvar_diff['added_count']}, changed={cvar_diff['changed_count']})"
        )

    # bg_itemlist
    r_items = ev.extract_bg_itemlist(rq)
    b_items = ev.extract_bg_itemlist(bq)
    if not r_items.get("found") or not b_items.get("found"):
        item_res = {"retail_count": 0, "built_count": 0, "diff_count": -1}
        failures.append(f"[{mod}] bg_itemlist missing")
    else:
        r_list = r_items["items"]
        b_list = b_items["items"]
        stride_match = r_items["sizeof_gitem_t"] == b_items["sizeof_gitem_t"]
        item_diffs = [
            i + 1
            for i in range(max(len(r_list), len(b_list)))
            if (r_list[i] if i < len(r_list) else None) != (b_list[i] if i < len(b_list) else None)
        ]
        item_res = {
            "retail_sizeof": r_items["sizeof_gitem_t"],
            "built_sizeof": b_items["sizeof_gitem_t"],
            "retail_count": len(r_list),
            "built_count": len(b_list),
            "diff_count": len(item_diffs),
        }
        if not stride_match or item_diffs:
            failures.append(
                f"[{mod}] bg_itemlist parity: sizeof={b_items['sizeof_gitem_t']}/{r_items['sizeof_gitem_t']}B, "
                f"items={len(b_list)}/{len(r_list)}, diffs={len(item_diffs)}"
            )

    # .lit strings
    r_lits = set(rq.extract_lit_strings().values())
    b_lits = set(bq.extract_lit_strings().values())
    matched_lits = r_lits & b_lits

    result: Dict[str, Any] = {
        "retail_size": len(rq.raw),
        "built_size": len(bq.raw),
        "retail_sha256": retail_sha256,
        "built_sha256": built_sha256,
        "sha256_match": sha256_match,
        "section_diffs": section_diffs,
        "retail_instructions": rq.header.instruction_count,
        "built_instructions": bq.header.instruction_count,
        "instruction_pct": round(100.0 * bq.header.instruction_count / rq.header.instruction_count, 2),
        "retail_functions": len(rf),
        "built_functions": len(bf),
        "retail_code": rq.header.code_length,
        "built_code": bq.header.code_length,
        "retail_data": rq.header.data_length,
        "built_data": bq.header.data_length,
        "retail_lit": rq.header.lit_length,
        "built_lit": bq.header.lit_length,
        "retail_bss": rq.header.bss_length,
        "built_bss": bq.header.bss_length,
        "cvars": {
            "retail_count": len(r_cvars),
            "built_count": len(b_cvars),
            "missing_count": cvar_diff["removed_count"],
            "extra_count": cvar_diff["added_count"],
            "changed_count": cvar_diff["changed_count"],
            "diff_count": cvar_diffs,
        },
        "bg_itemlist": item_res,
        "lit_strings": {
            "retail": len(r_lits),
            "built": len(b_lits),
            "matched": len(matched_lits),
            "pct": round(100.0 * len(matched_lits) / len(r_lits), 2),
            "missing_count": len(r_lits - b_lits),
            "extra_count": len(b_lits - r_lits),
        },
    }

    if mod == "qagame":
        r_sp = {s["name"] for s in ev.extract_pointer_func_table(rq, r_ip_to_fid, "info_player_start")}
        b_sp = {s["name"] for s in ev.extract_pointer_func_table(bq, b_ip_to_fid, "info_player_start")}
        result["spawns"] = {
            "retail_count": len(r_sp),
            "built_count": len(b_sp),
            "matched": len(r_sp & b_sp),
            "missing": sorted(r_sp - b_sp),
            "extra": sorted(b_sp - r_sp),
        }
        if r_sp != b_sp:
            failures.append(
                f"[qagame] spawns[] parity: {len(b_sp & r_sp)}/{len(r_sp)} "
                f"(missing={len(r_sp - b_sp)}, extra={len(b_sp - r_sp)})"
            )

    if mod == "cgame":
        r_cmd = {c["name"] for c in ev.extract_pointer_func_table(rq, r_ip_to_fid, "testgun")}
        b_cmd = {c["name"] for c in ev.extract_pointer_func_table(bq, b_ip_to_fid, "testgun")}
        result["cgame_commands"] = {
            "retail_count": len(r_cmd),
            "built_count": len(b_cmd),
            "matched": len(r_cmd & b_cmd),
            "missing": sorted(r_cmd - b_cmd),
            "extra": sorted(b_cmd - r_cmd),
        }
        if r_cmd != b_cmd:
            failures.append(
                f"[cgame] commands[] parity: {len(b_cmd & r_cmd)}/{len(r_cmd)} "
                f"(missing={len(r_cmd - b_cmd)}, extra={len(b_cmd - r_cmd)})"
            )

    return result, failures


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Verify built QVMs against retail Generations Arena v0.99f QVMs."
    )
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD_DIR)
    parser.add_argument("--retail-dir", type=Path, default=DEFAULT_RETAIL_DIR)
    parser.add_argument("--json", type=Path, default=None)
    parser.add_argument(
        "--strict-sha256",
        action="store_true",
        help="Fail with exit code 1 if any module is not bit-for-bit SHA-256 identical to retail.",
    )
    parser.add_argument(
        "--verbose",
        action="store_true",
        help="Print full SHA-256 digests and section sizes/diffs for each module.",
    )
    args = parser.parse_args(argv)

    report: Dict[str, Any] = {"modules": {}, "failures": []}
    tot_r_size = tot_b_size = 0
    tot_r_ins = tot_b_ins = 0
    tot_r_fn = tot_b_fn = 0
    tot_r_cvars = tot_b_cvars = tot_cvar_diffs = 0
    tot_r_lits = tot_m_lits = 0
    exact_count = 0

    for mod in ("qagame", "cgame", "ui"):
        retail_path = args.retail_dir / f"{mod}.qvm"
        built_path = args.build_dir / mod / f"{mod}.qvm"
        if not retail_path.is_file():
            print(f"ERROR: Missing retail QVM: {retail_path}", file=sys.stderr)
            return 2
        if not built_path.is_file():
            print(f"ERROR: Missing built QVM: {built_path} (run build_qvms.py first)", file=sys.stderr)
            return 2

        res, failures = verify_module(mod, retail_path, built_path, strict_sha256=args.strict_sha256)
        report["modules"][mod] = res
        report["failures"].extend(failures)

        tot_r_size += res["retail_size"]
        tot_b_size += res["built_size"]
        tot_r_ins += res["retail_instructions"]
        tot_b_ins += res["built_instructions"]
        tot_r_fn += res["retail_functions"]
        tot_b_fn += res["built_functions"]
        tot_r_cvars += res["cvars"]["retail_count"]
        tot_b_cvars += res["cvars"]["built_count"]
        tot_cvar_diffs += res["cvars"]["diff_count"]
        tot_r_lits += res["lit_strings"]["retail"]
        tot_m_lits += res["lit_strings"]["matched"]
        if res["sha256_match"]:
            exact_count += 1

        sd = res["section_diffs"]
        if res["sha256_match"]:
            sha_str = f"sha256=EXACT ({res['built_sha256'][:16]}...)"
        else:
            sha_str = (
                f"sha256=DIFF (code={sd['code_byte_diffs']}B, data={sd['data_byte_diffs']}B, "
                f"lit={sd['lit_byte_diffs']}B, bss={'OK' if sd['bss_match'] else 'DIFF'})"
            )

        print(
            f"[{mod:6s}] size={res['built_size']:>7,}/{res['retail_size']:>7,} B | "
            f"insns={res['built_instructions']:>7,}/{res['retail_instructions']:>7,} ({res['instruction_pct']:5.2f}%) | "
            f"fns={res['built_functions']:>4}/{res['retail_functions']:>4} | "
            f"cvars={res['cvars']['built_count']}/{res['cvars']['retail_count']} ({res['cvars']['diff_count']} diffs) | "
            f"items={res['bg_itemlist']['built_count']}/{res['bg_itemlist']['retail_count']} ({res['bg_itemlist'].get('built_sizeof',0)}/{res['bg_itemlist'].get('retail_sizeof',0)}B) | "
            f"lit={res['lit_strings']['matched']:,}/{res['lit_strings']['retail']:,} ({res['lit_strings']['pct']:5.2f}%)"
        )
        print(f"         {sha_str}")
        if args.verbose:
            print(
                f"         built_sha256 ={res['built_sha256']}\n"
                f"         retail_sha256={res['retail_sha256']}\n"
                f"         sections: code={res['built_code']:,}/{res['retail_code']:,} B, "
                f"data={res['built_data']:,}/{res['retail_data']:,} B, "
                f"lit={res['built_lit']:,}/{res['retail_lit']:,} B, "
                f"bss={res['built_bss']:,}/{res['retail_bss']:,} B"
            )
        if mod == "qagame":
            sp = res["spawns"]
            print(f"         qagame spawns[]={sp['matched']}/{sp['retail_count']} (missing={len(sp['missing'])}, extra={len(sp['extra'])})")
        if mod == "cgame":
            cc = res["cgame_commands"]
            print(f"         cgame commands[]={cc['matched']}/{cc['retail_count']} (missing={len(cc['missing'])}, extra={len(cc['extra'])})")

    report["sha256_exact_modules"] = exact_count
    report["all_sha256_exact"] = exact_count == 3

    print("-" * 124)
    print(
        f"[TOTAL ] size={tot_b_size:>7,}/{tot_r_size:>7,} B | "
        f"insns={tot_b_ins:>7,}/{tot_r_ins:>7,} ({100.0 * tot_b_ins / tot_r_ins:5.2f}%) | "
        f"fns={tot_b_fn:>4}/{tot_r_fn:>4} | "
        f"cvars={tot_b_cvars}/{tot_r_cvars} ({tot_cvar_diffs} diffs) | "
        f"lit={tot_m_lits:,}/{tot_r_lits:,} ({100.0 * tot_m_lits / tot_r_lits:5.2f}%) | "
        f"sha256={exact_count}/3 EXACT"
    )

    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    if report["failures"]:
        print("\nPARITY GAPS REMAINING:", file=sys.stderr)
        for msg in report["failures"]:
            print(f"  - {msg}", file=sys.stderr)
        return 1

    if exact_count == 3:
        print("\nALL 3/3 QVMs ARE 100.00% BIT-FOR-BIT SHA-256 IDENTICAL TO RETAIL v0.99f!")
    else:
        print(f"\nALL STRUCTURAL PARITY CHECKS PASSED ({exact_count}/3 QVMs bit-for-bit SHA-256 identical).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
