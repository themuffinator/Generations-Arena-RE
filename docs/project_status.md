# Project Status

**Current phase:** Round 6 complete — **all 3 of 3 Generations Arena v0.99f QVM modules (`qagame.qvm`, `cgame.qvm`, `ui.qvm`) are reconstructed and verified to 100.00% bit-for-bit SHA-256 identity** against retail ground truth (`1,943,740 / 1,943,740` bytes, `598,247 / 598,247` instructions, `2,752 / 2,752` functions, `317 / 317` cvars with 0 diffs, `5,611 / 5,611` `.lit` strings).

## Round 6 Parity Progression (Before → After)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built (R5 → R6) | Instructions (R5 → R6) | Functions (R5 → R6) | Cvars (R5 → R6) | `bg_itemlist` | Compiled `.lit` Strings (R5 → R6) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | **792,444 B** | **100.00%** (250,106 / 250,106) | **1,093 / 1,093** | **66/66 (0 diffs)** | **44/44 (76 B)** | **100.00%** (1,808 / 1,808) |
| `cgame` | 850,924 B | 540,432 → **850,924 B** | 63.19% → **100.00%** (260,740 / 260,740) | 904 → **1,039 / 1,039** | 101/141 → **141/141 (0 diffs)** | **44/44 (76 B)** | 62.97% → **100.00%** (2,460 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **110/110 (0 diffs)** | **44/44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,633,248 → 1,943,740 B** | **83.96% → 100.00%** (598,247 / 598,247) | **2,617 → 2,752 / 2,752** | **277/317 → 317/317 (0 diffs)** | **44/44 (76 B) × 3** | **83.76% → 100.00%** (5,611 / 5,611) |

Round 6 verification milestones:
- **`cgame.qvm` 100.00% bit-for-bit SHA-256 identical (`9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c`):** Reconstructed all 21 `cg_*.c` translation units (including new `cg_trails.c` and `cg_atmospheric.c`) on top of the 7 verified shared TUs (`28/28` TUs, `1,039/1,039` functions, `260,740/260,740` instructions, `141/141` cvars with 0 diffs, `54/54` console commands) with **0 diff bytes** across header (`32 B`), `.code` (`774,528 B`), `.data` (`21,252 B`), `.lit` (`55,112 B`), and `.bss` (`8,030,616 B`), and zero warnings across all `cg_*.c` files.
- **Retail build & behavioral subtleties verified during full-module binary closure:**
  - `cgame` compiles with `-DMISSIONPACK` only (no `-DCGAME`, matching stock `cgame_ta.bat`), giving `ui_shared` `STRING_POOL_SIZE = 384*1024` and `MEM_POOL_SIZE = 1024*1024`; `bg_misc.c` gates `GT_HARVESTER` on `#if defined(MISSIONPACK) && defined(UI)`.
  - `DEFAULT_TEAM_MODEL` and `DEFAULT_TEAM_HEAD` set to `"sarge"` (`cg_local.h`); `healthColors[4][4]` kept unconditionally in `cg_newdraw.c`; `WP_PROX_LAUNCHER` removed from `CG_CheckAmmo` (`cg_playerstate.c`); `CG_StripSkin` and `CG_CheckClassBinds` (with `case CLASS_NONE:`) placed at top of `cg_players.c`; second unused `cg_atmosphericEffect_t` in `cg_atmospheric.c`; item-rain state globals (`cg_itemRainActive`/`Drawing`/`EndTime`) mapped into the `bg_pmove_pad[5]` slots shared across modules.
  - Behavioral parity fixes caught by byte-level diffing: `KAMI_*` Vengeance shockwave timing constants shortened by `1000 ms` (`bg_public.h`), `CG_ParseScores` `perfect`/`captures` argument order (`cg_servercmds.c`), `CG_SlipgateLightning` `ET_SLIPGATE_SHOOTER` check (`cg_weapons.c`), `CG_AddPlayerWeapon*` `PW_FLIGHT` mute check (`cg_weapons.c`), `CG_FireWeapon` `CHAN_AUTO` powerup fire sounds (`cg_weapons.c`), `CG_AddAtmosphericEffects` & `CG_TouchItem` `CHAN_ITEM` rain/thunder channels, `CG_EarthMissile` `ent.shaderTime = 0`, `CG_ItemDoom` `M_PI`, and `CG_AddDebrisTrail` `vec4_t color` alpha assignment.
- **All 3 retail SHA-256 hashes verified bit-for-bit simultaneously:**
  - `build/qagame/qagame.qvm`: `cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390` (`792,444 B`)
  - `build/cgame/cgame.qvm`: `9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c` (`850,924 B`)
  - `build/ui/ui.qvm`: `0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701` (`300,372 B`)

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
- **Phase 4 — `qagame` Module Reconstruction (Complete — 100.00% Bit-for-Bit SHA-256 Match):**
  - Reconstructed all 33/33 `qagame` translation units (1,093/1,093 functions, 250,106/250,106 instructions, 792,444/792,444 B) to exact SHA-256 identity (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`) with retail `ref/QVM/Generations_099f/qagame.qvm`.
- **Phase 5 — `cgame` Module Reconstruction (Complete — 100.00% Bit-for-Bit SHA-256 Match):**
  - Reconstructed all 28/28 `cgame` translation units (`1,039/1,039` functions, `260,740/260,740` instructions, `850,924/850,924 B`, `141/141` cvars, `54/54` console commands) to exact SHA-256 identity (`9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c`) with retail `ref/QVM/Generations_099f/cgame.qvm`.
- **Phase 6 — End-to-End Parity Audit (Complete — 3/3 Bit-Exact SHA-256):**
  - Verified 100.00% bit-for-bit SHA-256 identity across all three QVMs (`qagame.qvm`, `cgame.qvm`, `ui.qvm`) with 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall / `.lit` / `.data` / `.code` / `.bss` parity.
