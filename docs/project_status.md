# Project Status

**Current phase:** Round 3 complete — all shared `bg_*` modules (`bg_misc.c`, `bg_pmove.c`, `bg_slidemove.c` — 71/71 functions 100% opcode-exact), `src/game/g_main.c` (39/39 functions 100% opcode-exact, 66/66 cvars with 0 diffs, v0.99f maplist rotation engine), and `src/game/g_session.c` maplist/client session persistence (6/6 reconstructed functions 100% opcode-exact) are reconstructed, while **`ui.qvm`** remains **100.00% bit-for-bit SHA-256 identical** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`).

## Round 3 Parity Progression (Before → After)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built (R2 → R3) | Instructions (R2 → R3) | Functions (R2 → R3) | Cvars (R2 → R3) | `bg_itemlist` | Compiled `.lit` Strings (R2 → R3) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 484,868 → **532,604 B** | 59.51% → **65.86%** (164,726 / 250,106) | 860 → **884 / 1,093** | 24 diffs → **66/66 (0 diffs)** | **44/44 (76 B)** | 76.83% → **79.92%** (1,445 / 1,808) |
| `cgame` | 850,924 B | 502,044 → **540,432 B** | 58.07% → **63.19%** (164,753 / 260,740) | 892 → **904 / 1,039** | 101/141 (43 diffs) | **44/44 (76 B)** | 62.76% → **62.97%** (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **110/110 (0 diffs)** | **44/44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,287,284 → 1,373,408 B** | **64.80% → 69.68%** (416,880 / 598,247) | **2,372 → 2,408 / 2,752** | **67 → 43 diffs** | **44/44 (76 B) × 3** | **76.21% → 77.29%** (4,337 / 5,611) |

Round 3 verification milestones:
- **116 / 116 reconstructed functions at 100.00% opcode identity:** `bg_misc.c` (16/16), `bg_pmove.c` (52/52 across both `qagame.qvm` and `cgame.qvm`), `bg_slidemove.c` (3/3 across both `qagame.qvm` and `cgame.qvm`), `g_main.c` (39/39), and `g_session.c` (6/6).
- **`qagame` cvar parity 100.00%:** All 66 `gameCvarTable[]` entries match retail (`0 diffs`), including `teamdmMapList`, `matchlimit`, `genflags`, `g_newlevel`, `g_hook*`, `g_invuln*`, and the duplicate `g_friendlyFire` entry.
- **`level_locals_t` exact byte size:** Reconstructed to exact retail `550,964 B` (`mapList[256][64]`, `mapOptions[256][32][64]`, `mapFlag[256]`, `next100Time`, `next50Time`, and maplist rotation fields).
- **`ui.qvm` SHA-256 exact match preserved:** `build/ui/ui.qvm` (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) remains bit-for-bit identical to `ref/QVM/Generations_099f/ui.qvm`.
- **Remaining structural gaps:** `qagame` `spawns[]` 48/93 (45 missing), `cgame` `commands[]` 47/54 (7 missing), `cgame` cvars 101/141 (43 diffs).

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
- **Phase 2 — Shared `bg_*` & Headers (Complete — 71/71 Functions 100% Opcode-Exact):**
  - Completed: `ui/menudef.h`, `bg_public.h`, `bg_local.h`, `bg_misc.c` (16/16), `bg_pmove.c` (52/52 — all 5 per-class `PM_Weapon_*` state machines, Q1/Q2 movement & air-acceleration, ladder movement, per-class `PM_CrashLand` armor absorption, `PM_GrappleMove`, 3-arg `Pmove(pmove, dmflags, hookpull)`), and `bg_slidemove.c` (3/3 including `PM_StepSlideMove2`).
- **Phase 3 — `ui` Module Reconstruction (Complete — 100.00% Bit-for-Bit SHA-256 Match):**
  - Reconstructed `ui_main.c`, `ui_local.h`, `ui_public.h`, `ui_players.c`, `ui_shared.h`, `ui_shared.c`, `ui_syscalls.c`, and `ui_syscalls.asm` to exact SHA-256 identity with retail `ref/QVM/Generations_099f/ui.qvm`.
- **Phase 4 — `qagame` Module Reconstruction (In Progress — `g_main.c` & `g_session.c` maplist/client persistence Complete):**
  - Completed: `g_main.c` (39/39 opcode-exact, 66/66 cvars with 0 diffs, v0.99f maplist rotation engine `G_LoadMapList`/`G_SortMapList`/`G_NextMap`, `matchlimit` tournament exit, `G_RunFrame` multi-class missile dispatch), `level_locals_t` (`550,964 B` exact), and `g_session.c` (`G_WriteClientSessionData`/`G_ReadSessionData`/`G_WriteMapListSession`/`G_ReadMapListSession`/`G_WriteSessionData`).
  - Remaining: `gentity_t` (`8,012 B`) & `gclient_t` (`980 B`) full field recovery, `SP_worldspawn` (`CS_28..31`, `motd.cfg`), class selection (`Cmd_Class_f`), class-based teams, `ClientSpawn`, `G_Damage`, `player_die`, `Cmd_Drop_f`, `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_MapList_f`, all 5 class weapon arsenals & missiles, 45 new `spawns[]`, CTF techs/runes, Vengeance/holdables, and Bot AI updates.
- **Phase 5 — `cgame` Module Reconstruction:**
  - All 141 cvars (40 added, 3 changed), 7 new console commands (`chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`), `cg_weapons` (`weaponInfo_t` = 1,148 B), `cg_items` (`itemInfo_t` = 48 B), `clientInfo_t` (1,716 B).
  - All 148+ `CG_EntityEvent` cases, per-class `CG_Item_*`, `CG_AddPlayerWeapon_*`, `CG_*Missile`, 95 `CG_Obituary` MOD cases, 5 class HUDs, custom dynamic light/particle/atmospheric effects, and Strogg weapon handedness (`hand 0..4`).
- **Phase 6 — End-to-End Parity Audit & Runtime Verification:**
  - Achieve 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall parity and near-100% `.lit` & instruction parity, then run live smoke/gameplay verification under `ioquake3` / Quake III Arena.
