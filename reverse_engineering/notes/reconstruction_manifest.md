# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 2 — `ui.qvm` 100% Bit-Exact + Shared `bg_misc.c`)

All three QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`). Round 2 reconstructed `ui/menudef.h`, `src/game/bg_public.h`, `src/game/bg_misc.c`, and all of `src/ui/`, bringing `ui.qvm` to **100.00% bit-for-bit SHA-256 identity** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) and achieving **44/44 `bg_itemlist` parity (76 B)** across all three modules:

| Module | Retail QVM | Built (R1 → R2) | Instructions (R1 → R2) | Functions (R1 → R2) | Cvars (R1 → R2) | `bg_itemlist` (R1 → R2) | Compiled `.lit` Strings (R1 → R2) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 469,796 → 484,868 B | 58.64% → 59.51% (148,840 / 250,106) | 856 → 860 / 1,093 | 46 / 66 (24 diffs) | 35 → **44 / 44 (76 B)** | 66.92% → **76.83%** (1,389 / 1,808) |
| `cgame` | 850,924 B | 488,144 → 502,044 B | 57.08% → 58.07% (151,399 / 260,740) | 888 → 892 / 1,039 | 101 / 141 (43 diffs) | 51 → **44 / 44 (76 B)** | 55.08% → **62.76%** (1,544 / 2,460) |
| `ui` | 300,372 B | 279,316 → **300,372 B** | 94.55% → **100.00%** (87,401 / 87,401) | 611 → **620 / 620** | 6 → **0 diffs (110/110)** | 51 → **44 / 44 (76 B)** | 82.50% → **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,237,256 → 1,287,284 B** | **63.21% → 64.80%** (387,640 / 598,247) | **2,355 → 2,372 / 2,752** | **73 → 67 diffs** | **44/44 (76 B) × 3** | **65.46% → 76.21%** (4,276 / 5,611) |

Additional structural status:
- `ui.qvm`: **100.00% bit-for-bit SHA-256 match** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`), 0 parity gaps.
- `qagame` `spawns[]`: 48 / 93 (45 Generations entities remaining)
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
