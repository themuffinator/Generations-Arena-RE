# Project Status

**Current phase:** Round 1 complete — project scaffolded on stock **id Software Quake III Arena 1.32b** game source, read-only retail references staged, QVM build/parity/evidence/decompiler toolchain operational, and full initial static mapping completed across all three retail Generations Arena v0.99f modules (`qagame.qvm`, `cgame.qvm`, `ui.qvm`).

No Generations Arena gameplay modifications have been applied to `src/` yet; `src/` is intentionally pinned to the clean, compiling Q3A 1.32b baseline so all subsequent reconstruction rounds measure exact parity progression from a verified baseline.

## Round 1 Baseline Parity (Stock Q3A 1.32b vs Retail Generations Arena v0.99f)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built Baseline | Instructions (Built / Retail) | Functions (Built / Retail) | Cvars (Built / Retail / Diffs) | `bg_itemlist` (Count / `sizeof`) | Compiled `.lit` Strings |
| --- | ---: | ---: | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 469,796 B | 146,672 / 250,106 (58.64%) | 856 / 1,093 | 46 / 66 (24 diffs) | 35 / 44 (52 / 76 B) | 1,210 / 1,808 (66.92%) |
| `cgame` | 850,924 B | 488,144 B | 148,840 / 260,740 (57.08%) | 888 / 1,039 | 101 / 141 (43 diffs) | 51 / 44 (52 / 76 B) | 1,355 / 2,460 (55.08%) |
| `ui` | 300,372 B | 279,316 B | 82,636 / 87,401 (94.55%) | 611 / 620 | 110 / 110 (6 diffs) | 51 / 44 (52 / 76 B) | 1,108 / 1,343 (82.50%) |
| **Total** | **1,943,740 B** | **1,237,256 B** | **378,148 / 598,247 (63.21%)** | **2,355 / 2,752** | **257 / 317 (73 diffs)** | **44 items, 76 B** | **3,673 / 5,611 (65.46%)** |

Additional Round 1 structural baselines:
- **`qagame` `spawns[]`:** 48 / 93 matched (45 Generations Arena entities missing, 0 extra).
- **`cgame` `commands[]`:** 47 / 54 matched (7 Generations Arena console commands missing, 0 extra).
- **Syscall ABI:** 0 unknown syscalls across all 3 modules (`qagame`: 155, `cgame`: 83, `ui`: 72).

## Round 1 Symbol Recovery Coverage

Multi-pass automated matching against compiled stock Q3A 1.32b `.map` symbols (`qvm_extract_evidence.py`):

| Module | Retail Functions | Matched Total | Exact Bytecode Match to Stock | Modified Stock Functions | New Table-Anchored (`spawns`/`cmds`) | Unmatched (New/Heavily Rewritten) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `qagame` | 1,093 | **789 (72.2%)** | 629 | 115 | 45 | 304 |
| `cgame` | 1,039 | **727 (70.0%)** | 607 | 112 | 8 | 312 |
| `ui` | 620 | **539 (86.9%)** | 502 | 37 | 0 | 81 |
| **Total** | **2,752** | **2,055 (74.7%)** | **1,738** | **264** | **53** | **697** |

## Proven SDK Ancestry (Hybrid BaseQ3 + Team Arena UI/HUD)

Static `.lit`, syscall, and `bg_itemlist` comparison against stock Q3A 1.32b (`baseq3/pak8.pk3`) and Team Arena 1.32b (`missionpack/pak3.pk3`) proves Generations Arena v0.99f uses a **hybrid SDK configuration**:

1. **`qagame.qvm` (`src/game/`)** — Built from **baseq3** (`MISSIONPACK` **not** defined). Uses the exact 155 syscalls of stock `baseq3`, retains baseq3 `tinfo`/`postgame` formatting, omits Team Arena's `botlib` extensions (`trap_BotLibDefine`, `trap_AAS_AlternativeRouteGoals`), and selectively incorporates `holdable_kamikaze` (Vengeance) plus all 5 Generations classes.
2. **`cgame.qvm` (`src/cgame/`)** — Built from **baseq3 gameplay + Team Arena scriptable HUD (`ui_shared.c` + `cg_newdraw.c`)**. Uses all Missionpack menu/HUD/cinematic syscalls **plus** Q3A 1.32b's `trap_R_AddAdditiveLightToScene` and `trap_R_AddPolysToScene`, while keeping baseq3 gameplay code (e.g., `models/misc/telep.md3`) and sharing the 44-item non-`MISSIONPACK` `bg_itemlist[]`.
3. **`ui.qvm` (`src/ui/`)** — Built directly from **`code/ui/`** (Team Arena scriptable UI, NOT `code/q3_ui/`), with 94.55% instruction overlap and 110/110 cvar names matching stock Missionpack `ui.qvm`. Wirehead Studios' actual modified `ui/menudef.h` is preserved inside `pak9_genv99e.pk3`.

## Phased Reconstruction Roadmap

- **Phase 1 (Complete):** Scaffold, retail reference staging, QVM analysis/decompiler/parity toolchain, and Round 1 full evidence map.
- **Phase 2 — Shared `bg_*` & Headers (`bg_public.h`, `bg_misc.c`, `bg_pmove.c`, `ui/menudef.h`):**
  - `gitem_t` (`MAX_ITEM_MODELS = 10`, `sizeof(gitem_t) = 76 B`) and all 44 `bg_itemlist[]` entries.
  - Exact enums: `entityType_t` (28), `meansOfDeath_t` (95), `entity_event_t` (148+), `weapon_t`, `powerup_t`, `genclass_t` (1..5), `STAT_PLAYERCLASS = stats[9]`, `dmflags`/`genflags`, configstrings `CS_28..31`.
  - Shared `BG_CanItemBeGrabbed` (4-arg signature with `dmflags`), `BG_EvaluateTrajectory` (Q1/Q2 physics), and per-class `PM_*` weapon/movement state machines.
- **Phase 3 — `ui` Module Reconstruction (Closest to 100% Parity):**
  - Only 6 cvar default/flag changes, 37 modified stock functions, and 81 unmatched functions (class model memory, `UI_EFFECTS2`, `UI_BOTCLASS`, `ITEM_TYPE_PLAYERCLASS`, `com_hunkmegs >= 128` enforcement in `UI_UpdateCvars`).
- **Phase 4 — `qagame` Module Reconstruction:**
  - All 66 cvars (19 added, 5 changed, exact `teamdmMapList` and duplicate `g_friendlyFire` parity), `gentity_t` (8,012 B), `gclient_t` (980 B), `level_locals_t` (550,964 B).
  - Class selection (`Cmd_Class_f`), class-based teams, `ClientSpawn`, `G_Damage`, `player_die`, `Cmd_Drop_f`, `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_MapList_f`.
  - All 5 class weapon arsenals & missiles, 45 new `spawns[]` (`func_breakable`, `func_explodebarrel`, 43 `shooter_*`), CTF techs/runes, Vengeance/holdables, v0.99f maplist rotation engine, and Bot AI updates.
- **Phase 5 — `cgame` Module Reconstruction:**
  - All 141 cvars (40 added, 3 changed), 7 new console commands (`chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`), `cg_weapons` (`weaponInfo_t` = 1,148 B), `cg_items` (`itemInfo_t` = 48 B), `clientInfo_t` (1,716 B).
  - All 148+ `CG_EntityEvent` cases, per-class `CG_Item_*`, `CG_AddPlayerWeapon_*`, `CG_*Missile`, 95 `CG_Obituary` MOD cases, 5 class HUDs, custom dynamic light/particle/atmospheric effects, and Strogg weapon handedness (`hand 0..4`).
- **Phase 6 — End-to-End Parity Audit & Runtime Verification:**
  - Achieve 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall parity and near-100% `.lit` & instruction parity, then run live smoke/gameplay verification under `ioquake3` / Quake III Arena.
