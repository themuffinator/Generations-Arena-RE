# Project Status

**Current phase:** Round 5 complete — **all 33 of 33 `qagame` translation units (1,093/1,093 functions, 250,106/250,106 instructions)** are reconstructed and verified to **100.00% bit-for-bit SHA-256 identity** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`), joining **`ui.qvm`** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) as a byte-identical retail match. Only **`cgame.qvm`** remains for Round 6.

## Round 5 Parity Progression (Before → After)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built (R4 → R5) | Instructions (R4 → R5) | Functions (R4 → R5) | Cvars (R4 → R5) | `bg_itemlist` | Compiled `.lit` Strings (R4 → R5) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 635,676 → **792,444 B** | 79.03% → **100.00%** (250,106 / 250,106) | 987 → **1,093 / 1,093** | **66/66 (0 diffs)** | **44/44 (76 B)** | 92.75% → **100.00%** (1,808 / 1,808) |
| `cgame` | 850,924 B | 540,432 B | 63.19% (164,753 / 260,740) | 904 / 1,039 | 101/141 (43 diffs) | **44/44 (76 B)** | 62.97% (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **110/110 (0 diffs)** | **44/44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,476,480 → 1,633,248 B** | **75.19% → 83.96%** (502,260 / 598,247) | **2,511 → 2,617 / 2,752** | **277/317 (43 diffs)** | **44/44 (76 B) × 3** | **81.43% → 83.76%** (4,700 / 5,611) |

Round 5 verification milestones:
- **`qagame.qvm` 100.00% bit-for-bit SHA-256 identical (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`):** Reconstructed the final 3 `qagame` TUs — `g_cmds.c` (43/43, including `DeathmatchScoreboardMessage`, `Cmd_Drop_f`, `Cmd_Class_f`, `Cmd_Team_f`, `SetTeam`, `Cmd_Give_f`, `Cmd_CallVote_f`, `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_MapList_f`, `Cmd_Stats_f`, `G_PickRandomClass`), `g_missile.c` (77/77 — all 5 class projectile runners, explosions, napalm/flame/mortar/shrapnel, Vengeance skulls, BFG9000/BFG10K/Q3BFG, barrel explosion, grapple hook), and `g_weapon.c` (68/68 — all 5 class weapon fire routines, `FireWeapon`/`FireWeapon2`/`FireWeapon3`, `DoomBFG_Cone`/`DoomBFG_TraceRay`, `Weapon_HookThink`) — with **0 diff bytes** across `.code` (738,016 B), `.data` (13,664 B), `.lit` (40,732 B), header, and `.bss` (9,367,116 B), and zero compiler warnings.
- **Cross-TU retail parity fixes discovered during full-module binary diffing:** `ET_GENERICMISSILE1` (19) vs `ET_VENGEANCEMISSILE` (20) enum ordering in `bg_public.h`, `EF_BOUNCE_STICK` (`0x00100000`), `ai_cmd.c` `"Invulnerability"` in `nearbyitems[]`, `g_combat.c` `player_die` primed grenade explosion callbacks (`G_ExplodeEarthMissile`/`G_ExplodeStroggMissile`), `g_mover.c` `SP_func_door` `Blocked_Plat`, `g_main.c`/`g_local.h` BSS declaration ordering (`vmCvar_t` externs and `numDroppedItems`), and all 28 remaining local/stack-frame alignments.
- **`ui.qvm` SHA-256 exact match preserved:** `build/ui/ui.qvm` (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) remains bit-for-bit identical to `ref/QVM/Generations_099f/ui.qvm`.
- **Remaining structural gaps (`cgame.qvm` only):** `cgame` `commands[]` 47/54 (7 missing), `cgame` cvars 101/141 (43 diffs).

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
- **Phase 5 — `cgame` Module Reconstruction (Next — Round 6):**
  - All 141 cvars (40 added, 3 changed), 7 new console commands (`chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`), `cg_weapons` (`weaponInfo_t` = 1,148 B), `cg_items` (`itemInfo_t` = 48 B), `clientInfo_t` (1,716 B).
  - All 148+ `CG_EntityEvent` cases, per-class `CG_Item_*`, `CG_AddPlayerWeapon_*`, `CG_*Missile`, 95 `CG_Obituary` MOD cases, 5 class HUDs, custom dynamic light/particle/atmospheric effects, and Strogg weapon handedness (`hand 0..4`).
- **Phase 6 — End-to-End Parity Audit & Runtime Verification:**
  - Achieve 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall parity and near-100% `.lit` & instruction parity, then run live smoke/gameplay verification under `ioquake3` / Quake III Arena.
