# Project Status

**Current phase:** Round 4 complete — **30 of 33 `qagame` translation units (905/905 functions, plus 2 helpers in `g_weapon.c`)** are reconstructed and verified to 100% opcode and operand identity, clearing **all structural `qagame` parity gaps** (`spawns[]=93/93`, `cvars=66/66`, `items=44/44`), while **`ui.qvm`** remains **100.00% bit-for-bit SHA-256 identical** (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`). Only 3 `qagame` TUs (`g_cmds.c`, `g_missile.c`, `g_weapon.c`) remain before `qagame.qvm` reaches ~100% parity.

## Round 4 Parity Progression (Before → After)

Measured by `python reverse_engineering/tools/verify_parity.py`:

| Module | Retail QVM | Built (R3 → R4) | Instructions (R3 → R4) | Functions (R3 → R4) | Cvars (R3 → R4) | `bg_itemlist` | Compiled `.lit` Strings (R3 → R4) |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| `qagame` | 792,444 B | 532,604 → **635,676 B** | 65.86% → **79.03%** (197,658 / 250,106) | 884 → **987 / 1,093** | **66/66 (0 diffs)** | **44/44 (76 B)** | 79.92% → **92.75%** (1,677 / 1,808) |
| `cgame` | 850,924 B | 540,432 B | 63.19% (164,753 / 260,740) | 904 / 1,039 | 101/141 (43 diffs) | **44/44 (76 B)** | 62.97% (1,549 / 2,460) |
| `ui` | 300,372 B | **300,372 B** | **100.00%** (87,401 / 87,401) | **620 / 620** | **110/110 (0 diffs)** | **44/44 (76 B)** | **100.00%** (1,343 / 1,343) |
| **Total** | **1,943,740 B** | **1,373,408 → 1,476,480 B** | **69.68% → 75.19%** (449,812 / 598,247) | **2,408 → 2,511 / 2,752** | **277/317 (43 diffs)** | **44/44 (76 B) × 3** | **77.29% → 81.43%** (4,569 / 5,611) |

Round 4 verification milestones:
- **30 / 33 `qagame` translation units at 100.00% opcode and operand verification (907 verified functions):** Reconstructed `g_session.c` (8/8), `g_bot.c` (26/26), `g_spawn.c` (13/13; 39 `fields[]`, 93/93 `spawns[]`), `g_svcmds.c` (11/11), `g_target.c` (28/28), `g_team.c` (36/36), `g_utils.c` (27/27), `ai_dmnet.c` (35/35), `ai_dmq3.c` (98/98), `ai_chat.c` (24/24), `g_misc.c` (82/82 including all 46 `SP_shooter_*`, `SP_func_breakable`, `SP_func_explodebarrel`), `g_active.c` (19/19), `g_client.c` (27/27), `g_combat.c` (21/21 including all 6 class/water radius-damage functions), `g_items.c` (25/25 including per-class `Add_Ammo`/`Pickup_Backpack`/`Pickup_Weapon`/`Pickup_Armor`/`Pickup_Health`/`TechRespawnThink`), `g_mover.c` (40/40), and `g_weapon.c` top helpers (`G_IsMissile`, `G_CheckGround`).
- **Exact retail struct layouts recovered:** `gentity_t = 8,012 B`, `gclient_t = 980 B`, `clientSession_t = 204 B`, `clientPersistant_t = 152 B`, `level_locals_t = 550,964 B`, `pmove_t = 236 B`, and `bg_event_t = 156 B`.
- **Zero structural `qagame` parity gaps:** `spawns[]=93/93 (missing=0, extra=0)`, `cvars=66/66 (0 diffs)`, `items=44/44 (76/76 B)`, compiled with zero `qagame` compiler warnings.
- **`ui.qvm` SHA-256 exact match preserved:** `build/ui/ui.qvm` (`0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701`) remains bit-for-bit identical to `ref/QVM/Generations_099f/ui.qvm`.
- **Remaining structural gaps:** `cgame` `commands[]` 47/54 (7 missing), `cgame` cvars 101/141 (43 diffs). Remaining `qagame` TUs: `g_cmds.c` (43 fns), `g_missile.c` (77 fns), `g_weapon.c` (66 remaining fns).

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
- **Phase 4 — `qagame` Module Reconstruction (In Progress — 30/33 TUs Complete, 907 Functions 100% Verified):**
  - Completed: `g_local.h` retail struct layouts (`gentity_t = 8,012 B`, `gclient_t = 980 B`, `level_locals_t = 550,964 B`, `pmove_t = 236 B`), `g_main.c` (39/39, 66/66 cvars), `g_session.c` (8/8), `g_bot.c` (26/26), `g_spawn.c` (13/13, 93/93 `spawns[]`), `g_svcmds.c` (11/11), `g_target.c` (28/28), `g_team.c` (36/36), `g_utils.c` (27/27), `ai_dmnet.c` (35/35), `ai_dmq3.c` (98/98), `ai_chat.c` (24/24), `g_misc.c` (82/82 — all 46 `SP_shooter_*`, `SP_func_breakable`, `SP_func_explodebarrel`), `g_active.c` (19/19), `g_client.c` (27/27), `g_combat.c` (21/21 including all 6 class/water radius-damage functions), `g_items.c` (25/25), and `g_mover.c` (40/40).
  - Remaining (Round 5): `g_cmds.c` (43 fns — `Cmd_Drop_f`, `Cmd_Class_f`, `Cmd_Team_f`, `SetTeam`, `Cmd_Give_f`, `Cmd_CallVote_f`, `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_MapList_f`, `Cmd_Stats_f`, `G_PickRandomClass`), `g_missile.c` (77 fns — per-class projectiles, flames, mortar, shrapnel, Vengeance skulls, barrel explosion, grapple hook), and `g_weapon.c` (66 remaining fns — all 5 class arsenals & `FireWeapon`/`FireWeapon2`/`FireWeapon3`).
- **Phase 5 — `cgame` Module Reconstruction:**
  - All 141 cvars (40 added, 3 changed), 7 new console commands (`chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`), `cg_weapons` (`weaponInfo_t` = 1,148 B), `cg_items` (`itemInfo_t` = 48 B), `clientInfo_t` (1,716 B).
  - All 148+ `CG_EntityEvent` cases, per-class `CG_Item_*`, `CG_AddPlayerWeapon_*`, `CG_*Missile`, 95 `CG_Obituary` MOD cases, 5 class HUDs, custom dynamic light/particle/atmospheric effects, and Strogg weapon handedness (`hand 0..4`).
- **Phase 6 — End-to-End Parity Audit & Runtime Verification:**
  - Achieve 100% cvar / `bg_itemlist` / `spawns[]` / `commands[]` / syscall parity and near-100% `.lit` & instruction parity, then run live smoke/gameplay verification under `ioquake3` / Quake III Arena.
