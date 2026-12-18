# AGENTS

## Mission
Faithfully reverse engineer and reconstruct the original **Generations Arena v0.99f** source code (`qagame`, `cgame`, `ui`) on top of the official **id Software Quake III Arena (1.32b)** game source code, validated directly against the retail QVM binaries.

## Constraints
- **Never modify anything under `ref/`.** Treat `ref/` as read-only ground truth.
- Changes in `src/` must faithfully replicate retail **Generations Arena v0.99f** behavior as proven by QVM binary evidence. Do not invent modern rewrites or speculative features not present in the retail binaries.
- Keep project-specific temporary/scratch files, helper dumps, and heavy full-module disassemblies under `.agents/temp/` (gitignored).
- Never attribute authorship or co-authorship to an AI/agent in git commits, code comments, or documentation.
- When completing a reconstruction milestone, report **before and after parity percentages** measured by `python reverse_engineering/tools/verify_parity.py`.

## References (`ref/`, read-only)
- `ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm` — Primary retail ground truth (extracted from `pak9_genv99f.pk3`, Jan 2005).
- `ref/QVM/Generations_099e/{qagame,cgame,ui}.qvm` — Prior release ground truth (extracted from `pak9_genv99e.pk3`, Aug 2004), used for 0.99e → 0.99f delta pinpointing alongside `manual/changes.html`.
- `ref/QVM/Quake3Arena_132b/{qagame,cgame,ui}.qvm` — Stock Q3A 1.32b `baseq3` reference QVMs (`pak8.pk3`).
- `ref/QVM/Missionpack_132b/{qagame,cgame,ui}.qvm` — Stock Q3A 1.32b Team Arena `missionpack` reference QVMs (`pak3.pk3`).
- `ref/Generations/pk3_text/` — Extracted plaintext mod scripts from `pak9_genv99e.pk3` + `pak9_genv99f.pk3`, including original author headers (`ui/menudef.h`, `ui/ui_shared.h`, `botfiles/inv.h`), menu scripts (`ui/*.menu`), bot configs (`botfiles/*.c`), and shaders.
- `ref/Generations/install/` — Official Generations Arena v0.99f manual (`manual/*.html`), readmes, server/class configs (`*.cfg`), and map rotations (`rotations/*.cfg`).

## Repository Layout
- `src/{game,cgame,ui}/` — Reconstructed Generations Arena C source, headers, syscall stubs, and `.q3asm` manifests, rooted in official Q3A 1.32b game source.
- `reverse_engineering/tools/` — Reproducible QVM build (`build_qvms.py`), parity checker (`verify_parity.py`), bytecode disassembler/differ (`qvm_analyze.py`), automated evidence extractor (`qvm_extract_evidence.py`), and stack-to-C pseudo-decompiler (`qvm_decompile.py`).
- `reverse_engineering/analysis/` — Curated compact JSON/text ground-truth summaries, syscall maps, cvar tables, `bg_itemlist`, entity spawns, function maps, and 0.99e→0.99f diffs.
- `reverse_engineering/notes/` — Per-module mapping logs (`{qagame,cgame,ui}_mapping.md`) and `reconstruction_manifest.md`.
- `docs/` — Structured engineering documentation (`README.md`, `project_status.md`, `architecture_overview.md`, `retail_divergence_backlog.md`, `ghidra_and_tooling.md`).

## Recommended Workflow
1. Treat `ref/QVM/Generations_099f/*.qvm` as the final ground truth whenever docs, manuals, or stock Q3A disagree.
2. Inspect functions and data structures using `reverse_engineering/tools/qvm_extract_evidence.py`, `qvm_analyze.py`, and `qvm_decompile.py` (pseudo-C lifting of QVM functions).
3. Cross-check against stock Q3A 1.32b (`baseq3` and `missionpack`) and the v0.99e→v0.99f diff to isolate exact Generations Arena deltas.
4. Implement verified deltas incrementally in `src/{game,cgame,ui}/`, logging evidence and function addresses in `docs/retail_divergence_backlog.md` and `reverse_engineering/notes/`.
5. Rebuild and verify parity after every substantive change:
   ```bash
   python reverse_engineering/tools/build_qvms.py
   python reverse_engineering/tools/verify_parity.py
   ```
