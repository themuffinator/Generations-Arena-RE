# Tooling & Ghidra / QVM Analysis Guide

## Binary Format & Ghidra / Ghidra MCP Status

Generations Arena v0.99f (and v0.99e) was distributed by Wirehead Studios strictly as **Quake III Arena Virtual Machine (QVM v1)** bytecode archives inside `pak9_genv99f.pk3` (`vm/qagame.qvm`, `vm/cgame.qvm`, `vm/ui.qvm`, magic `0x12721444`). No official native x86 `.dll` or Linux `.so` binaries are present in the retail client/patch archives.

Two practical constraints govern Ghidra / Ghidra MCP usage on this codebase:

1. **No stock Q3VM SLEIGH backend in Ghidra:** Stock Ghidra (11.3.2 / 12.1.3) does not ship a native loader or SLEIGH processor specification for the Harvard-architecture stack-based Quake 3 VM (`QVM v1`).
2. **Ghidra MCP session status:** No Ghidra MCP server is currently attached in this workspace environment. If native `.dll` / `.so` builds are later added (e.g., via a CMake native build target for cross-checking compiled x86/x64 output, or if a custom Q3VM Ghidra SLEIGH extension and Ghidra MCP server are attached), Ghidra can complement the QVM pipeline.

Because Q3VM bytecode is LCC's clean, unoptimized stack-machine IR with explicit `OP_ENTER`/`OP_LEAVE` function boundaries, exact `.data`/`.lit` segments, and deterministic instruction-index addressing, **direct QVM static analysis and symbolic stack-to-C lifting** provide complete, zero-loss visibility equivalent to Ghidra/Binary Ninja HLIL — and matches the workflow proven in the ThreewaveQ3A reconstruction.

## QVM Reverse-Engineering Pipeline (`reverse_engineering/tools/`)

| Tool | Purpose |
| --- | --- |
| `build_qvms.py` | Compiles `src/{game,cgame,ui}/` via Q3A `lcc` + `q3asm` into `build/{qagame,cgame,ui}/{qagame,cgame,ui}.qvm` plus `.map` symbol tables. Auto-discovers `lcc`/`q3asm` from CLI flags, `Q3_LCC`/`Q3_ASM`, `PATH`, `.agents/temp/tools/`, or local Q3A source checkouts. |
| `verify_parity.py` | Verifies built QVMs against `ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`: full-file SHA-256 identity, per-section byte diffs (`.code`, `.data`, `.lit`, `.bss`), file sizes, instruction counts, function counts, `cvarTable[]`, `bg_itemlist[]` (including expanded `sizeof(gitem_t)`), `qagame` `spawns[]`, `cgame` `commands[]`, and `.lit` string coverage. Supports `--strict-sha256`, `--verbose`, and `--json`. |
| `qvm_analyze.py` | Core QVM v1/v2 binary parser, opcode decoder, header/SHA-256 summarizer, per-function/full disassembler (annotated with `.lit` strings), and QVM diffing utility. |
| `qvm_extract_evidence.py` | Automated static evidence harvester across Generations v0.99f, v0.99e, stock Q3A 1.32b `baseq3`, stock Team Arena 1.32b `missionpack`, and built `.map` baselines. Extracts function inventories, call graphs, syscall usage, `vmMain` dispatch tables, `cvarTable[]` diffs, `bg_itemlist[]`, `spawns[]`, `commands[]`, multi-pass stock symbol recovery, and exact v0.99e → v0.99f patch deltas. |
| `qvm_decompile.py` | Symbolic stack-to-expression Q3VM pseudo-C lifter. Decompiles any retail function (`--func-id`, `--entry-ip`, or `--name`) with resolved function symbols, engine syscall names (`trap_*`), `.lit` string literals, IEEE-754 float constants, local/argument stack slots, and control-flow labels. |

## Toolchain Validation

### Stock 1.32b Baseline Proof
Compiling the unmodified official id Software Quake III Arena 1.32b source with `build_qvms.py` produced:

- `qagame.qvm`: **469,796 B** — exact byte-size match to retail `baseq3/pak8.pk3` `vm/qagame.qvm` (**469,796 B**).
- `cgame.qvm` (`cgame_ta.q3asm`): **488,144 B** — within 4 B of retail `missionpack/pak3.pk3` `vm/cgame.qvm` (**488,148 B**).
- `ui.qvm`: **279,316 B** — within 4 B of retail `missionpack/pak3.pk3` `vm/ui.qvm` (**279,320 B**).

### Reconstructed Generations Arena v0.99f Verification (3/3 Bit-Exact SHA-256)
Building `src/{game,cgame,ui}/` with `build_qvms.py` reproduces all three retail `pak9_genv99f.pk3` QVMs with **0 diff bytes**:

- `qagame.qvm`: **792,444 B** — SHA-256 `cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390` (exact match).
- `cgame.qvm`: **850,924 B** — SHA-256 `9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c` (exact match).
- `ui.qvm`: **300,372 B** — SHA-256 `0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701` (exact match).

## Common Commands

```bash
# Build all three QVM modules from src/
python reverse_engineering/tools/build_qvms.py

# Verify structural parity and bit-for-bit SHA-256 identity against retail v0.99f
python reverse_engineering/tools/verify_parity.py --strict-sha256 --verbose

# Re-run full static evidence extraction into reverse_engineering/analysis/
python reverse_engineering/tools/qvm_extract_evidence.py

# Lift any retail function to annotated pseudo-C
python reverse_engineering/tools/qvm_decompile.py ref/QVM/Generations_099f/qagame.qvm \
    --name ClientCommand --symbols reverse_engineering/analysis/qagame_functions.json

# Disassemble a single retail function to stdout
python reverse_engineering/tools/qvm_analyze.py disasm ref/QVM/Generations_099f/qagame.qvm --func-id 630
```
