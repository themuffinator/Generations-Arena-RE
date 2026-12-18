# Generations-Arena-RE

Accurate reverse engineering and source code reconstruction of **Generations Arena v0.99f** (by Wirehead Studios) for Quake III Arena, rooted in the official **id Software Quake III Arena 1.32b** game source code and validated directly against the retail QVM binaries (`qagame.qvm`, `cgame.qvm`, `ui.qvm`).

## Reconstruction Status (Round 1 Baseline)

The project is scaffolded on stock **Quake III Arena 1.32b** (`src/game`, `src/cgame`, `src/ui`), builds all three QVMs cleanly via `lcc` + `q3asm` (matching retail stock Q3A 1.32b `qagame.qvm` to the exact byte), and has completed its first extensive static reverse-engineering pass against retail **Generations Arena v0.99f** (and v0.99e):

| Module | Retail QVM (v0.99f) | Built Baseline (Stock Q3A) | Instructions (Built / Retail) | Functions Matched (Round 1) | Cvars (Built / Retail / Diffs) | `bg_itemlist` | Compiled `.lit` Strings |
| --- | ---: | ---: | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 469,796 B | 146,672 / 250,106 (58.64%) | 789 / 1,093 (72.2%) | 46 / 66 (24 diffs) | 35 / 44 (52 / 76 B) | 1,210 / 1,808 (66.92%) |
| `cgame` | 850,924 B | 488,144 B | 148,840 / 260,740 (57.08%) | 727 / 1,039 (70.0%) | 101 / 141 (43 diffs) | 51 / 44 (52 / 76 B) | 1,355 / 2,460 (55.08%) |
| `ui` | 300,372 B | 279,316 B | 82,636 / 87,401 (94.55%) | 539 / 620 (86.9%) | 110 / 110 (6 diffs) | 51 / 44 (52 / 76 B) | 1,108 / 1,343 (82.50%) |
| **Total** | **1,943,740 B** | **1,237,256 B** | **378,148 / 598,247 (63.21%)** | **2,055 / 2,752 (74.7%)** | **257 / 317 (73 diffs)** | **44 items, 76 B** | **3,673 / 5,611 (65.46%)** |

See [docs/README.md](docs/README.md), [docs/project_status.md](docs/project_status.md), [docs/architecture_overview.md](docs/architecture_overview.md), and [docs/retail_divergence_backlog.md](docs/retail_divergence_backlog.md) for the complete Round 1 evidence inventory and reconstruction plan.

## Repository Layout

- `src/{game,cgame,ui}/` — Quake III Arena 1.32b game source baseline (`qagame`, `cgame`, `ui`), headers, syscall stubs, and `.q3asm` link manifests.
- `ui/menudef.h` — Shared UI/menu preprocessor header (matching id Software's relative `../../ui/menudef.h` include path).
- `ref/` — **Read-only** retail ground truth: Generations Arena v0.99f and v0.99e QVMs, stock Q3A 1.32b `baseq3` and `missionpack` QVMs (`ref/QVM/`), extracted plaintext mod headers/scripts/menus/botfiles (`ref/Generations/pk3_text/`), and official v0.99f manual & configs (`ref/Generations/install/`). See [ref/README.md](ref/README.md).
- `reverse_engineering/` — QVM build, parity verification, static evidence extraction, disassembly, and stack-to-C pseudo-decompiler tooling (`tools/`), extracted static JSON ground truth (`analysis/`), QVM v1 format spec (`qvm_format.md`), and per-module mapping logs (`notes/`).
- `docs/` — Structured project status, tooling/Ghidra guide, Round 1 architecture overview, and retail divergence backlog.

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
python reverse_engineering/tools/verify_parity.py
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
