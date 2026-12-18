# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 3 — Shared `bg_pmove`/`bg_slidemove`, `g_main`, `g_session` + `ui.qvm` 100% Bit-Exact)

All three QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`). Round 3 completed all shared `bg_*` physics/weapon modules (`bg_misc.c`, `bg_pmove.c`, `bg_slidemove.c`), `src/game/g_main.c` (all 66 cvars, 0 diffs, and v0.99f maplist rotation engine), and `src/game/g_session.c` session persistence (116/116 reconstructed functions 100% opcode-exact) while preserving **`ui.qvm` 100.00% bit-for-bit SHA-256 identity** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`):

| Module | Retail QVM | Built (R2 → R3) | Instructions (R2 → R3) | Functions (R2 → R3) | Cvars (R2 → R3) | `bg_itemlist` | Compiled `.lit` Strings (R2 → R3) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 484,868 → **532,604 B** | 59.51% → **65.86%** (164,726 / 250,106) | 860 → **884 / 1,093** | 24 → **0 diffs (66/66)** | **44 / 44 (76 B)** | 76.83% → **79.92%** (1,445 / 1,808) |
| `cgame` | 850,924 B | 502,044 → **540,432 B** | 58.07% → **63.19%** (164,753 / 260,740) | 892 → **904 / 1,039** | 101 / 141 (43 diffs) | **44 / 44 (76 B)** | 62.76% → **62.97%** (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **0 diffs (110/110)** | **44 / 44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,287,284 → 1,373,408 B** | **64.80% → 69.68%** (416,880 / 598,247) | **2,372 → 2,408 / 2,752** | **67 → 43 diffs** | **44/44 (76 B) × 3** | **76.21% → 77.29%** (4,337 / 5,611) |

Additional structural status:
- `ui.qvm`: **100.00% bit-for-bit SHA-256 match** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`), 0 parity gaps.
- `qagame` cvars: **66 / 66 (0 diffs)**; `qagame` `spawns[]`: 48 / 93 (45 Generations entities remaining)
- `cgame` `commands[]`: 47 / 54 (7 Generations commands remaining)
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
