# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 5 — `qagame.qvm` & `ui.qvm` Both 100.00% Bit-Exact SHA-256)

All three QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`, zero warnings in `qagame`). Round 5 completed the final 3 `qagame` TUs (`g_cmds.c`, `g_missile.c`, `g_weapon.c`) and closed every remaining `.code`, `.data`, `.lit`, and stack-frame delta — achieving **100.00% bit-for-bit SHA-256 identity** for **`qagame.qvm`** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`) alongside **`ui.qvm`** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`):

| Module | Retail QVM | Built (R4 → R5) | Instructions (R4 → R5) | Functions (R4 → R5) | Cvars (R4 → R5) | `bg_itemlist` | Compiled `.lit` Strings (R4 → R5) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 635,676 → **792,444 B** | 79.03% → **100.00%** (250,106 / 250,106) | 987 → **1,093 / 1,093** | **0 diffs (66/66)** | **44 / 44 (76 B)** | 92.75% → **100.00%** (1,808 / 1,808) |
| `cgame` | 850,924 B | 540,432 B | 63.19% (164,753 / 260,740) | 904 / 1,039 | 101 / 141 (43 diffs) | **44 / 44 (76 B)** | 62.97% (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **0 diffs (110/110)** | **44 / 44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,476,480 → 1,633,248 B** | **75.19% → 83.96%** (502,260 / 598,247) | **2,511 → 2,617 / 2,752** | **277/317 (43 diffs)** | **44/44 (76 B) × 3** | **81.43% → 83.76%** (4,700 / 5,611) |

Additional structural status:
- `qagame.qvm`: **100.00% bit-for-bit SHA-256 match** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`), 0 parity gaps (`cvars=66/66`, `spawns[]=93/93`, `items=44/44`, 33/33 TUs, 0 warnings).
- `ui.qvm`: **100.00% bit-for-bit SHA-256 match** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`), 0 parity gaps.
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
