# Documentation Index

Documentation for the **Generations Arena v0.99f Reverse Engineering & Source Reconstruction** project.

This index organizes current reconstruction status, verified binary architecture documentation, the completed divergence ledger, and per-module mapping logs validated against retail Generations Arena v0.99f QVMs.

## Start here

| Document | What it is |
| --- | --- |
| [../README.md](../README.md) | Project overview, 100% SHA-256 parity dashboard, repository layout, and QVM build/verify instructions |
| [project_status.md](project_status.md) | Final reconstruction status, verified parity metrics, SDK provenance proof, and completed roadmap |
| [ghidra_and_tooling.md](ghidra_and_tooling.md) | Tooling guide: Q3VM bytecode format, Ghidra / Ghidra MCP applicability & status, `lcc`+`q3asm` build pipeline, evidence harvester, and QVM pseudo-C decompiler |
| [../AGENTS.md](../AGENTS.md) | Repository rules, constraints, and reverse-engineering workflow |

## Ground-Truth Evidence & Architecture

| Document | What it covers |
| --- | --- |
| [architecture_overview.md](architecture_overview.md) | Verified Generations Arena v0.99f binary architecture: struct sizes, enums (`ET_*`, `MOD_*`, `EV_*`, classes), `bg_itemlist[]`, cvars, entity spawns, commands, configstrings, syscalls, and v0.99e → v0.99f deltas |
| [retail_divergence_backlog.md](retail_divergence_backlog.md) | Completed subsystem-by-subsystem divergence ledger mapping every retail QVM delta back to `src/{game,cgame,ui}/` (all items `VERIFIED`) |

## Reverse Engineering Workspace (`reverse_engineering/`)

| Path | What it covers |
| --- | --- |
| [../reverse_engineering/README.md](../reverse_engineering/README.md) | QVM tooling usage and analysis workflow |
| [../reverse_engineering/qvm_format.md](../reverse_engineering/qvm_format.md) | Quake III Arena QVM v1 binary format and instruction set reference |
| [../reverse_engineering/notes/reconstruction_manifest.md](../reverse_engineering/notes/reconstruction_manifest.md) | Authoritative parity ledger and reconstructed feature manifest |
| [../reverse_engineering/notes/qagame_mapping.md](../reverse_engineering/notes/qagame_mapping.md) | `qagame.qvm` function map, cvar/spawn/syscall evidence, v0.99f delta log, and Rounds 3–5 bit-exact closure |
| [../reverse_engineering/notes/cgame_mapping.md](../reverse_engineering/notes/cgame_mapping.md) | `cgame.qvm` function map, cvar/command/event evidence, v0.99f delta log, and Round 6 bit-exact closure |
| [../reverse_engineering/notes/ui_mapping.md](../reverse_engineering/notes/ui_mapping.md) | `ui.qvm` function map, cvar/header/hunkmegs evidence, v0.99f delta log, and Round 2 bit-exact closure |

## Read-Only Reference Corpus (`ref/`)

| Path | What it covers |
| --- | --- |
| [../ref/README.md](../ref/README.md) | SHA-256 provenance manifest for all retail Generations Arena v0.99f/v0.99e QVMs, stock Q3A/Missionpack 1.32b QVMs, and extracted plaintext mod scripts/manuals |
