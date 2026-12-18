# Generations-Arena-RE

Accurate reverse engineering and source code reconstruction of **Generations Arena v0.99f** (by Wirehead Studios) for Quake III Arena, rooted in the official **id Software Quake III Arena 1.32b** game source code and validated directly against the retail QVM binaries (`qagame.qvm`, `cgame.qvm`, `ui.qvm`).

## Reconstruction Status (Round 5 — `qagame.qvm` & `ui.qvm` Both 100.00% Bit-for-Bit SHA-256 Identical)

Rooted in stock **Quake III Arena 1.32b** (`src/game`, `src/cgame`, `src/ui`), all three QVMs compile cleanly via `lcc` + `q3asm` (zero warnings in `qagame`). Round 5 completed all remaining `qagame` translation units (`g_cmds.c`, `g_missile.c`, `g_weapon.c`) and closed every remaining `.code`, `.data`, `.lit`, and stack-frame delta — achieving **100.00% bit-for-bit SHA-256 identity** for **`qagame.qvm`** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`, 792,444 B, 1,093/1,093 functions, 250,106/250,106 instructions) alongside **`ui.qvm`** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`, 300,372 B, 620/620 functions) against retail **Generations Arena v0.99f**:

| Module | Retail QVM (v0.99f) | Built QVM (R5) | Instructions (Built / Retail) | Functions (Built / Retail) | Cvars (Built / Retail / Diffs) | `bg_itemlist` | Compiled `.lit` Strings |
| --- | ---: | ---: | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | **792,444 B** | **250,106 / 250,106 (100.00%)** | **1,093 / 1,093** | **66 / 66 (0 diffs)** | **44 / 44 (76 B)** | **1,808 / 1,808 (100.00%)** |
| `cgame` | 850,924 B | 540,432 B | 164,753 / 260,740 (63.19%) | 904 / 1,039 | 101 / 141 (43 diffs) | **44 / 44 (76 B)** | 1,549 / 2,460 (62.97%) |
| `ui` | 300,372 B | **300,372 B** | **87,401 / 87,401 (100.00%)** | **620 / 620** | **110 / 110 (0 diffs)** | **44 / 44 (76 B)** | **1,343 / 1,343 (100.00%)** |
| **Total** | **1,943,740 B** | **1,633,248 B** | **502,260 / 598,247 (83.96%)** | **2,617 / 2,752** | **277 / 317 (43 diffs)** | **44/44 (76 B) × 3** | **4,700 / 5,611 (83.76%)** |

See [docs/README.md](docs/README.md), [docs/project_status.md](docs/project_status.md), [docs/architecture_overview.md](docs/architecture_overview.md), and [docs/retail_divergence_backlog.md](docs/retail_divergence_backlog.md) for the complete evidence inventory and reconstruction plan.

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
