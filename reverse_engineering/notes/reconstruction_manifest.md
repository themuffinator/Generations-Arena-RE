# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 6 — All 3 Retail QVMs 100.00% Bit-Exact SHA-256)

All three QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`, zero warnings in `qagame` and all `cg_*.c`). Round 6 completed all 28 `cgame` translation units and closed every `.code`, `.data`, `.lit`, `.bss`, and stack-frame delta — achieving **100.00% bit-for-bit SHA-256 identity across all three retail Generations Arena v0.99f QVMs**:

| Module | Retail QVM | Built (R5 → R6) | Instructions (R5 → R6) | Functions (R5 → R6) | Cvars (R5 → R6) | `bg_itemlist` | Compiled `.lit` Strings (R5 → R6) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | **792,444 B** | **100.00%** (250,106 / 250,106) | **1,093 / 1,093** | **0 diffs (66/66)** | **44 / 44 (76 B)** | **100.00%** (1,808 / 1,808) |
| `cgame` | 850,924 B | 540,432 → **850,924 B** | 63.19% → **100.00%** (260,740 / 260,740) | 904 → **1,039 / 1,039** | 43 diffs → **0 diffs (141/141)** | **44 / 44 (76 B)** | 62.97% → **100.00%** (2,460 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **0 diffs (110/110)** | **44 / 44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,633,248 → 1,943,740 B** | **83.96% → 100.00%** (598,247 / 598,247) | **2,617 → 2,752 / 2,752** | **0 diffs (317/317)** | **44/44 (76 B) × 3** | **83.76% → 100.00%** (5,611 / 5,611) |

Additional structural status:
- `qagame.qvm`: **100.00% bit-for-bit SHA-256 match** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`), 0 parity gaps (`cvars=66/66`, `spawns[]=93/93`, `items=44/44`, 33/33 TUs, 0 warnings).
- `cgame.qvm`: **100.00% bit-for-bit SHA-256 match** (`9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c`), 0 parity gaps (`cvars=141/141`, `commands[]=54/54`, `items=44/44`, 28/28 TUs, 0 warnings in `cg_*.c`).
- `ui.qvm`: **100.00% bit-for-bit SHA-256 match** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`), 0 parity gaps (`cvars=110/110`, `items=44/44`).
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

## Completion Ledger
All `BG-*`, `UI-*`, `G-*`, and `CG-*` items in [docs/retail_divergence_backlog.md](../../docs/retail_divergence_backlog.md) are `VERIFIED` and validated with `python reverse_engineering/tools/verify_parity.py --strict-sha256`.
