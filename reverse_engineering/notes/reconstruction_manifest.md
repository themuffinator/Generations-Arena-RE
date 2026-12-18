# Reconstruction Manifest

Scope: `src/{game,cgame,ui}/` (seeded from official id Software Quake III Arena 1.32b GPL source) measured against retail **Generations Arena v0.99f** QVM ground truth (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`).

## Build & Parity Status (Round 1 Baseline)

All three baseline QVM modules compile cleanly via `lcc` + `q3asm` (`python reverse_engineering/tools/build_qvms.py`). No Generations Arena code deltas have been applied to `src/` yet; this table records the exact Round 1 baseline before reconstruction edits begin:

| Module | Retail QVM | Built QVM | Instructions (Built / Retail) | Functions (Built / Retail) | Cvars (Built / Retail / Diffs) | `bg_itemlist` | Compiled `.lit` Strings |
| --- | ---: | ---: | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 469,796 B | 146,672 / 250,106 (58.64%) | 856 / 1,093 | 46 / 66 (24 diffs) | 35 / 44 (52 / 76 B) | 1,210 / 1,808 (66.92%) |
| `cgame` | 850,924 B | 488,144 B | 148,840 / 260,740 (57.08%) | 888 / 1,039 | 101 / 141 (43 diffs) | 51 / 44 (52 / 76 B) | 1,355 / 2,460 (55.08%) |
| `ui` | 300,372 B | 279,316 B | 82,636 / 87,401 (94.55%) | 611 / 620 | 110 / 110 (6 diffs) | 51 / 44 (52 / 76 B) | 1,108 / 1,343 (82.50%) |
| **Total** | **1,943,740 B** | **1,237,256 B** | **378,148 / 598,247 (63.21%)** | **2,355 / 2,752** | **257 / 317 (73 diffs)** | **44 items, 76 B** | **3,673 / 5,611 (65.46%)** |

Additional structural baselines:
- `qagame` `spawns[]`: 48 / 93 (45 Generations entities unimplemented)
- `cgame` `commands[]`: 47 / 54 (7 Generations commands unimplemented)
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
