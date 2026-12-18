# Project Status

**Current phase:** Round 2 complete — shared `ui/menudef.h`, `src/game/bg_public.h`, `src/game/bg_misc.c` (all 44 items, 76 B `gitem_t`, `BG_CanItemBeGrabbed`, `BG_EvaluateTrajectory*`, `BG_AddBGEvent`, `BG_TouchJumpPad`, `BG_PlayerStateToEntityState*`, and vector helpers), and the entire **`ui.qvm` module (`src/ui/`)** are reconstructed to **100.00% bit-for-bit SHA-256 identity** against retail Generations Arena v0.99f (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`).

## Round 2 Parity Progression (Before → After)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built (R1 → R2) | Instructions (R1 → R2) | Functions (R1 → R2) | Cvars (R1 → R2) | `bg_itemlist` (R1 → R2) | Compiled `.lit` Strings (R1 → R2) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 469,796 → 484,868 B | 58.64% → **59.51%** (148,840 / 250,106) | 856 → 860 / 1,093 | 46/66 (24 diffs) | 35/44 (52 B) → **44/44 (76 B)** | 66.92% → **76.83%** (1,389 / 1,808) |
| `cgame` | 850,924 B | 488,144 → 502,044 B | 57.08% → **58.07%** (151,399 / 260,740) | 888 → 892 / 1,039 | 101/141 (43 diffs) | 51/44 (52 B) → **44/44 (76 B)** | 55.08% → **62.76%** (1,544 / 2,460) |
| `ui` | 300,372 B | 279,316 → **300,372 B** | 94.55% → **100.00%** (87,401 / 87,401) | 611 → **620 / 620** | 6 diffs → **110/110 (0 diffs)** | 51/44 (52 B) → **44/44 (76 B)** | 82.50% → **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,237,256 → 1,287,284 B** | **63.21% → 64.80%** (387,640 / 598,247) | **2,355 → 2,372 / 2,752** | **73 → 67 diffs** | **44/44 (76 B) × 3** | **65.46% → 76.21%** (4,276 / 5,611) |

Round 2 verification milestones:
- **`ui.qvm` SHA-256 exact match:** `build/ui/ui.qvm` (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) matches `ref/QVM/Generations_099f/ui.qvm` across all 300,372 bytes (code `262,784 B`, data `12,672 B`, lit `24,884 B`, bss `1,886,752 B`, 620/620 functions, 87,401/87,401 instructions, 0 diffs).
- **Shared `bg_misc.c` & `ui_shared.c` proven bit-exact:** Both shared compilation units (`bg_misc.c` shared across all 3 modules; `ui_shared.c` shared across `ui` and `cgame`) compile to identical bytecode inside `ui.qvm`.
- **Remaining structural gaps:** `qagame` `spawns[]` 48/93 (45 missing), `cgame` `commands[]` 47/54 (7 missing), `qagame` cvars 46/66 (24 diffs), `cgame` cvars 101/141 (43 diffs).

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
- **Phase 2 — Shared `bg_*` & Headers (Partial Complete — `menudef.h`, `bg_public.h`, `bg_misc.c` Bit-Exact; `bg_pmove.c` Pending):**
  - Completed: `ui/menudef.h`, `gitem_t` (`MAX_ITEM_MODELS = 10`, `sizeof(gitem_t) = 76 B`), all 44 `bg_itemlist[]` entries, full `bg_public.h` enums & configstrings (`CS_28..31`), `BG_CanItemBeGrabbed`, `BG_PlayerTouchesItem`, `BG_EvaluateTrajectory*` (`gravity`), `BG_AddBGEvent` (`bg_events[MAX_CLIENTS]`, 156 B/client), `BG_TouchJumpPad` (`PMF_JUMPPAD`), `BG_PlayerStateToEntityState*`, and vector helpers (`BG_CalcNormal`, `BG_ProjectPointOnLine`, `BG_Distance`).
  - Remaining: `bg_pmove.c` per-class weapon/movement state machines (`BG-06`).
- **Phase 3 — `ui` Module Reconstruction (Complete — 100.00% Bit-for-Bit SHA-256 Match):**
  - Reconstructed `ui_main.c`, `ui_local.h`, `ui_public.h`, `ui_players.c`, `ui_shared.h`, `ui_shared.c`, `ui_syscalls.c`, and `ui_syscalls.asm` to exact SHA-256 identity with retail `ref/QVM/Generations_099f/ui.qvm`.
- **Phase 4 — `qagame` Module Reconstruction:**
  - All 66 cvars (19 added, 5 changed, exact `teamdmMapList` and duplicate `g_friendlyFire` parity), `gentity_t` (8,012 B), `gclient_t` (980 B), `level_locals_t` (550,964 B).
  - Class selection (`Cmd_Class_f`), class-based teams, `ClientSpawn`, `G_Damage`, `player_die`, `Cmd_Drop_f`, `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_MapList_f`.
  - All 5 class weapon arsenals & missiles, 45 new `spawns[]` (`func_breakable`, `func_explodebarrel`, 43 `shooter_*`), CTF techs/runes, Vengeance/holdables, v0.99f maplist rotation engine, and Bot AI updates.
- **Phase 5 — `cgame` Module Reconstruction:**
  - All 141 cvars (40 added, 3 changed), 7 new console commands (`chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`), `cg_weapons` (`weaponInfo_t` = 1,148 B), `cg_items` (`itemInfo_t` = 48 B), `clientInfo_t` (1,716 B).
  - All 148+ `CG_EntityEvent` cases, per-class `CG_Item_*`, `CG_AddPlayerWeapon_*`, `CG_*Missile`, 95 `CG_Obituary` MOD cases, 5 class HUDs, custom dynamic light/particle/atmospheric effects, and Strogg weapon handedness (`hand 0..4`).
- **Phase 6 — End-to-End Parity Audit & Runtime Verification:**
  - Achieve 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall parity and near-100% `.lit` & instruction parity, then run live smoke/gameplay verification under `ioquake3` / Quake III Arena.
