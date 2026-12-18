#!/usr/bin/env python3
"""Build qagame.qvm, cgame.qvm, and ui.qvm from src/{game,cgame,ui}/ using Q3A lcc + q3asm.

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

# module -> (src_subdir, q3asm_manifest, extra_defines, out_name)
# Note: Generations Arena v0.99f uses a hybrid Q3A 1.32b configuration:
#   - qagame: baseq3 game/ (no -DMISSIONPACK)
#   - cgame:  cgame/ + ui_shared + cg_newdraw (Missionpack HUD script engine;
#             baseline stock Q3A compiles cgame_ta.q3asm with -DMISSIONPACK)
#   - ui:     code/ui/ (Missionpack scriptable UI with -DMISSIONPACK)
MODULES: Dict[str, Tuple[str, str, List[str], str]] = {
    "qagame": ("game", "game.q3asm", [], "qagame"),
    "cgame": ("cgame", "cgame_ta.q3asm", ["-DCGAME", "-DMISSIONPACK"], "cgame"),
    "ui": ("ui", "ui.q3asm", ["-DUI", "-DMISSIONPACK"], "ui"),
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
    parent_repos = REPO_ROOT.parent

    lcc = find_tool(
        lcc_arg,
        "Q3_LCC",
        ["lcc", "q3lcc"],
        [
            REPO_ROOT / f".agents/temp/tools/lcc{exe}",
            q3_ref / f"lcc/bin/lcc{exe}",
            q3_ref / f"lcc/build-win32-x86/lcc{exe}",
            parent_repos / f"ThreewaveQ3A/reverse_engineering/reference/quake3_source/lcc/bin/lcc{exe}",
            parent_repos / f"Quake-III-Arena-R/vm/win32/bin/lcc{exe}",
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
            parent_repos / f"Quake-III-Arena-R/vm/win32/bin/q3asm{exe}",
            parent_repos / f"ThreewaveQ3A/.agents/temp/tools/q3asm{exe}",
        ],
    )

    missing = []
    if lcc is None:
        missing.append(
            "lcc (set --lcc / Q3_LCC, add lcc/q3lcc to PATH, or place toolchain under .agents/temp/tools/)"
        )
    if q3asm is None:
        missing.append(
            "q3asm (set --q3asm / Q3_ASM, add q3asm to PATH, or place toolchain under .agents/temp/tools/)"
        )
    if missing:
        for msg in missing:
            print(f"ERROR: Missing required QVM tool: {msg}", file=sys.stderr)
        raise SystemExit(2)

    return lcc, q3asm


def resolve_source_c(mod_subdir: str, stem: str) -> Optional[Path]:
    for candidate in (
        SRC_DIR / mod_subdir / f"{stem}.c",
        SRC_DIR / "game" / f"{stem}.c",
        SRC_DIR / "ui" / f"{stem}.c",
        SRC_DIR / "cgame" / f"{stem}.c",
    ):
        if candidate.is_file():
            return candidate
    return None


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build_module(
    name: str,
    mod_subdir: str,
    q3asm_file: str,
    extra_defines: List[str],
    out_name: str,
    lcc: Path,
    q3asm: Path,
    out_root: Path,
    jobs: int,
    emit_map: bool = True,
) -> bool:
    out_dir = out_root / name
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    manifest = SRC_DIR / mod_subdir / q3asm_file
    if not manifest.is_file():
        print(f"[{name}] ERROR: missing manifest {manifest}", file=sys.stderr)
        return False

    asm_entries: List[str] = []
    c_entries: List[Tuple[str, Path]] = []
    for raw in manifest.read_text(encoding="ascii").splitlines():
        line = raw.strip()
        if not line or line.startswith("-o"):
            continue
        if line.startswith(".."):
            base = line.replace("..\\", "").replace("../", "")
            asm_src = SRC_DIR / mod_subdir / f"{base}.asm"
            if not asm_src.is_file():
                print(f"[{name}] ERROR: missing syscall asm {asm_src}", file=sys.stderr)
                return False
            shutil.copy2(asm_src, out_dir / f"{base}.asm")
            asm_entries.append(base)
        else:
            c_path = resolve_source_c(mod_subdir, line)
            if c_path is None:
                print(f"[{name}] ERROR: missing C source for {line}", file=sys.stderr)
                return False
            c_entries.append((line, c_path))
            asm_entries.append(line)

    env = os.environ.copy()
    env["PATH"] = str(lcc.parent) + os.pathsep + env.get("PATH", "")

    inc_flags = [
        f"-I{SRC_DIR / 'cgame'}",
        f"-I{SRC_DIR / 'game'}",
        f"-I{SRC_DIR / 'ui'}",
    ]

    def compile_one(item: Tuple[str, Path]) -> Tuple[str, int, str, str]:
        stem, c_path = item
        cmd = [
            str(lcc),
            "-DQ3_VM",
            "-S",
            "-Wf-target=bytecode",
            "-Wf-g",
            *inc_flags,
            *extra_defines,
            str(c_path),
        ]
        res = subprocess.run(cmd, cwd=out_dir, env=env, capture_output=True, text=True)
        return stem, res.returncode, res.stdout, res.stderr

    errors = []
    warnings = []
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        for stem, rc, out, err in pool.map(compile_one, c_entries):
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

    asm_cmd = [str(q3asm)]
    if emit_map:
        asm_cmd.append("-m")
    asm_cmd.extend(["-f", name])
    res = subprocess.run(asm_cmd, cwd=out_dir, capture_output=True, text=True)
    if res.returncode != 0 and emit_map:
        # Some older q3asm builds always write .map and reject -m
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
    map_note = " (+map)" if (out_dir / f"{out_name}.map").is_file() else ""
    print(f"[{name}] SUCCESS -> {qvm_path} ({size:,} B, sha256={digest[:16]}...){map_note}")
    return True


def parse_args(argv: Optional[List[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Build Generations Arena QVM modules (qagame, cgame, ui) from src/."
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
        mod_subdir, q3asm_file, defines, out_name = MODULES[name]
        ok &= build_module(
            name=name,
            mod_subdir=mod_subdir,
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
