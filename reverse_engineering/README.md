# Reverse Engineering Workspace

Tooling, compact static QVM ground-truth analyses, and per-module mapping logs for reconstructing **Generations Arena v0.99f** against retail QVMs (`ref/QVM/Generations_099f/`). Never modify anything under `ref/`.

## Layout

- `reverse_engineering/tools/`:
  - `build_qvms.py` — compiles `src/{game,cgame,ui}/` via `lcc` + `q3asm` into `build/{qagame,cgame,ui}/{qagame,cgame,ui}.qvm` + `.map`.
  - `verify_parity.py` — verifies built QVMs against `ref/QVM/Generations_099f/*.qvm` (full-file SHA-256 identity, per-section byte diffs, sizes, instructions, function counts, cvars, `bg_itemlist`, `spawns[]`, `commands[]`, and `.lit` strings; supports `--strict-sha256`, `--verbose`, `--json`).
  - `qvm_analyze.py` — QVM v1/v2 parser, header summary, annotated disassembler, and binary differ.
  - `qvm_extract_evidence.py` — automated static evidence extractor (functions, call graphs, syscalls, `vmMain`, `cvarTable[]`, `bg_itemlist[]`, `spawns[]`, `commands[]`, stock `.map` symbol matching, `.lit` classification, and v0.99e → v0.99f patch diffing).
  - `qvm_decompile.py` — symbolic stack-to-C pseudo-decompiler for Q3VM functions.
- `reverse_engineering/analysis/` — static JSON ground truth extracted from retail v0.99f, v0.99e, stock `baseq3` 1.32b, and stock `missionpack` 1.32b:
  - `round1_overview.json`, `baseline_parity.json`, `generations_enums.json`
  - `{qagame,cgame,ui}_{summary,syscalls,cvars,itemlist,tables,functions,lit_diff,diff_099e_to_099f}.json`
  - `qagame_spawns.json`, `cgame_commands.json`
- `reverse_engineering/notes/` — `reconstruction_manifest.md` and per-module mapping logs (`{qagame,cgame,ui}_mapping.md`).
- `reverse_engineering/qvm_format.md` — Quake III Arena QVM v1 binary format reference.

## Workflow

```bash
# 1. Build QVMs + .map symbol tables
python reverse_engineering/tools/build_qvms.py

# 2. Check structural parity and bit-for-bit SHA-256 identity against retail Generations Arena v0.99f
python reverse_engineering/tools/verify_parity.py --strict-sha256

# 3. Re-extract full static evidence corpus
python reverse_engineering/tools/qvm_extract_evidence.py

# 4. Decompile a retail function to pseudo-C
python reverse_engineering/tools/qvm_decompile.py ref/QVM/Generations_099f/qagame.qvm \
    --func-id 630 --symbols reverse_engineering/analysis/qagame_functions.json
```
