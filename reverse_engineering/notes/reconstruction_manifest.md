# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 4 — 30/33 `qagame` TUs 100% Verified + `ui.qvm` 100% Bit-Exact)

All three QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`, zero warnings in `qagame`). Round 4 finalized retail `qagame` struct layouts (`gentity_t = 8,012 B`, `gclient_t = 980 B`, `pmove_t = 236 B`) and reconstructed 16 additional `qagame` TUs — bringing **30 of 33 `qagame` TUs (907 verified functions)** to 100% opcode and operand verification and clearing all structural `qagame` parity gaps while preserving **`ui.qvm` 100.00% bit-for-bit SHA-256 identity** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`):

| Module | Retail QVM | Built (R3 → R4) | Instructions (R3 → R4) | Functions (R3 → R4) | Cvars (R3 → R4) | `bg_itemlist` | Compiled `.lit` Strings (R3 → R4) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 532,604 → **635,676 B** | 65.86% → **79.03%** (197,658 / 250,106) | 884 → **987 / 1,093** | **0 diffs (66/66)** | **44 / 44 (76 B)** | 79.92% → **92.75%** (1,677 / 1,808) |
| `cgame` | 850,924 B | 540,432 B | 63.19% (164,753 / 260,740) | 904 / 1,039 | 101 / 141 (43 diffs) | **44 / 44 (76 B)** | 62.97% (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **0 diffs (110/110)** | **44 / 44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,373,408 → 1,476,480 B** | **69.68% → 75.19%** (449,812 / 598,247) | **2,408 → 2,511 / 2,752** | **277/317 (43 diffs)** | **44/44 (76 B) × 3** | **77.29% → 81.43%** (4,569 / 5,611) |

Additional structural status:
- `ui.qvm`: **100.00% bit-for-bit SHA-256 match** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`), 0 parity gaps.
- `qagame`: **0 structural parity gaps** — `cvars=66/66 (0 diffs)`, `spawns[]=93/93 (missing=0, extra=0)`, `items=44/44 (76/76 B)`; 30/33 TUs verified (remaining: `g_cmds.c`, `g_missile.c`, `g_weapon.c`).
- `cgame` `commands[]`: 47 / 54 (7 Generations commands remaining); `cgame` cvars: 101 / 141 (43 diffs).
- Syscalls: 0 unknown across all 3 modules (`qagame`: 155, `cgame`: 83, `ui`: 72)

## Round 1 Evidence Artifacts Generated (`reverse_engineering/analysis/`)

- `round1_overview.json`, `baseline_parity.json`, `generations_enums.json` (28 `ET_*`, 95 `MOD_*`, 135 decoded `EV_*` from 161-entry `CG_EntityEvent` jump table)
- `{qagame,cgame,ui}_summary.json` (v0.99f, v0.99e, stock `baseq3` 1.32b, stock `missionpack` 1.32b)
- `{qagame,cgame,ui}_syscalls.json`
- `{qagame,cgame,ui}_cvars.json`
- `{qagame,cgame,ui}_itemlist.json` (all 44 items, 76 B `gitem_t`, `MAX_ITEM_MODELS=10`)
- `{qagame,cgame,ui}_tables.json`, `qagame_spawns.json`, `cgame_commands.json`
- `{qagame,cgame,ui}_functions.json` (2,055 / 2,752 functions matched to Q3A 1.32b symbols; full call graphs and `.lit` references)
- `{qagame,cgame,ui}_lit_diff.json`
- `{qagame,cgame,ui}_diff_099e_to_099f.json` (exact v0.99f patch delta functions: 72 `qagame`, 48 `cgame`, 31 `ui`)

## Next Milestones
See [docs/retail_divergence_backlog.md](../../docs/retail_divergence_backlog.md) for the prioritized reconstruction backlog (`BG-*` → `UI-*` → `G-*` → `CG-*`).
