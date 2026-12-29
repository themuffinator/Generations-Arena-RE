# Generations Arena v0.99f — Source Reconstruction

Accurate reverse engineering and source code reconstruction of **Generations Arena v0.99f** (by Wirehead Studios) for Quake III Arena, rooted in the official **id Software Quake III Arena 1.32b** game source code and validated directly against the retail QVM binaries (`qagame.qvm`, `cgame.qvm`, `ui.qvm`).

## Reconstruction Status (Round 6 — All 3 Retail QVMs 100.00% Bit-for-Bit SHA-256 Identical)

Rooted in stock **Quake III Arena 1.32b** (`src/game`, `src/cgame`, `src/ui`), all three QVM modules compile cleanly via `lcc` + `q3asm` (zero warnings in `qagame` and all `cg_*.c` translation units). Round 6 completed all 28 `cgame` translation units (`1,039/1,039` functions, `260,740/260,740` instructions) and closed every `.code`, `.data`, `.lit`, `.bss`, and stack-frame delta — achieving **100.00% bit-for-bit SHA-256 identity across all three retail Generations Arena v0.99f QVMs** (`1,943,740 / 1,943,740` bytes, `598,247 / 598,247` instructions, `2,752 / 2,752` functions):

| Module | Retail QVM (v0.99f) | Built QVM (R6) | Instructions (Built / Retail) | Functions (Built / Retail) | Cvars (Built / Retail / Diffs) | `bg_itemlist` | Compiled `.lit` Strings | SHA-256 Match |
| --- | ---: | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | **792,444 B** | **250,106 / 250,106 (100.00%)** | **1,093 / 1,093** | **66 / 66 (0 diffs)** | **44 / 44 (76 B)** | **1,808 / 1,808 (100.00%)** | **100% Exact** (`cb0a5aaa451712f0...`) |
| `cgame` | 850,924 B | **850,924 B** | **260,740 / 260,740 (100.00%)** | **1,039 / 1,039** | **141 / 141 (0 diffs)** | **44 / 44 (76 B)** | **2,460 / 2,460 (100.00%)** | **100% Exact** (`9a4a80358e469578...`) |
| `ui` | 300,372 B | **300,372 B** | **87,401 / 87,401 (100.00%)** | **620 / 620** | **110 / 110 (0 diffs)** | **44 / 44 (76 B)** | **1,343 / 1,343 (100.00%)** | **100% Exact** (`0ad23c526c374935...`) |
| **Total** | **1,943,740 B** | **1,943,740 B** | **598,247 / 598,247 (100.00%)** | **2,752 / 2,752** | **317 / 317 (0 diffs)** | **44/44 (76 B) × 3** | **5,611 / 5,611 (100.00%)** | **3 / 3 Bit-Exact** |

See [docs/README.md](docs/README.md), [docs/project_status.md](docs/project_status.md), [docs/architecture_overview.md](docs/architecture_overview.md), and [docs/retail_divergence_backlog.md](docs/retail_divergence_backlog.md) for the complete evidence inventory, verified architecture, and module reconstruction logs.

## Repository Layout

- `src/{game,cgame,ui}/` — Reconstructed Generations Arena v0.99f C source (`qagame`, `cgame`, `ui`), headers, syscall stubs, and `.q3asm` link manifests (rooted in official Quake III Arena 1.32b game source).
- `ui/menudef.h` — Shared UI/menu preprocessor header (matching id Software's relative `../../ui/menudef.h` include path).
- `ref/` — **Read-only** retail ground truth: Generations Arena v0.99f and v0.99e QVMs, stock Q3A 1.32b `baseq3` and `missionpack` QVMs (`ref/QVM/`), extracted plaintext mod headers/scripts/menus/botfiles (`ref/Generations/pk3_text/`), and official v0.99f manual & configs (`ref/Generations/install/`). See [ref/README.md](ref/README.md).
- `reverse_engineering/` — QVM build, parity verification, static evidence extraction, disassembly, and stack-to-C pseudo-decompiler tooling (`tools/`), extracted static JSON ground truth (`analysis/`), QVM v1 format spec (`qvm_format.md`), and per-module mapping logs (`notes/`).
- `docs/` — Structured project status, tooling/Ghidra guide, verified architecture overview, and completed retail divergence ledger.

## Building & Verifying QVMs

### Prerequisites
- Python 3.9+
- Quake III Arena QVM toolchain (`lcc` + `q3cpp` + `q3rcc` and `q3asm`), on `PATH`, passed via `--lcc` / `--q3asm` (or `Q3_LCC` / `Q3_ASM`), or placed under `.agents/temp/tools/`.

### Build
```bash
# Build all three QVMs (plus .map symbol files) into build/{qagame,cgame,ui}/
python reverse_engineering/tools/build_qvms.py

# Build a single module
python reverse_engineering/tools/build_qvms.py qagame
```

### Verify Parity Against Retail v0.99f
```bash
# Full structural + SHA-256 bit-exact parity check
python reverse_engineering/tools/verify_parity.py --strict-sha256
```

### Inspect & Decompile Retail QVM Functions
```bash
# Re-run full static evidence sweep into reverse_engineering/analysis/
python reverse_engineering/tools/qvm_extract_evidence.py

# Lift any retail function to annotated pseudo-C
python reverse_engineering/tools/qvm_decompile.py ref/QVM/Generations_099f/qagame.qvm \
    --name SP_worldspawn --symbols reverse_engineering/analysis/qagame_functions.json
```

## License

The Quake III Arena base source code and reconstructed C code are licensed under the GNU General Public License v2.0 — see [LICENSE](LICENSE). Generations Arena assets, documentation, and retail QVM binaries under `ref/` remain the property of their original authors (Wirehead Studios / id Software) and are kept strictly as read-only reverse-engineering reference material.
