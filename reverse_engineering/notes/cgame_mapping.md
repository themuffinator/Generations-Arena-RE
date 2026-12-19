# `cgame.qvm` — Mapping & Reconstruction Log

Target: `ref/QVM/Generations_099f/cgame.qvm` (850,924 B, 260,740 insns, 1,039 functions, built `Jan 17 2005`, internal version `"99f"`).
Analysis JSON: `reverse_engineering/analysis/cgame_*.json`.
**Status (Round 6): COMPLETE — 100.00% bit-for-bit SHA-256 identical** (`9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c`).

## Binary Profile & SDK Ancestry
- **Header:** `vmMagic=0x12721444`, `code=774,528 B`, `data=21,252 B`, `lit=55,112 B`, `bss=8,030,616 B`.
- **Ancestry:** Hybrid **baseq3 gameplay + Team Arena scriptable HUD (`ui_shared.c` + `cg_newdraw.c`)**.
  - 83 syscalls used (0 unknown): full Missionpack set **plus** `trap_R_AddAdditiveLightToScene` and `trap_R_AddPolysToScene`.
  - Shares the exact 44-item, 76 B `bg_itemlist[]` with `qagame` (non-`MISSIONPACK` item table).
  - 1,355 / 1,589 Missionpack `.lit` strings present, 2/2 `baseq3`-only strings (`models/misc/telep.md3`, `teleportEffect`) present, plus 1,103 new Generations Arena `.lit` strings.
- **Function recovery:** 727 / 1,039 (70.0%) matched in Round 1:
  - 607 exact bytecode matches to stock Team Arena 1.32b
  - 112 modified stock functions
  - 8 table-anchored new command/dispatcher functions
  - 312 unmatched (per-class rendering, weapons, particles, atmospherics, dynamic lights, class HUDs)

## Verified Structs & Globals (Lifted from `CG_Init`, `CG_AddCEntity`, `CG_RegisterWeapon`, `CG_EntityEvent`)
- `sizeof(cgs_t) = 155,492 B`
- `sizeof(cg_t) = 125,744 B`
- `sizeof(centity_t) = 780 B` (`1024 * 780 = 798,720 B`)
- `sizeof(weaponInfo_t) = 1,148 B` (`16 * 1148 = 18,368 B`, `MAX_WEAPONS = 16`)
- `sizeof(itemInfo_t) = 48 B` (`256 * 48 = 12,288 B`: `registered` + `models[10]` + `icon`)
- `sizeof(clientInfo_t) = 1,716 B` (`playerClass` at `+1656`)
- `CG_Init` (`fn#43`) validates `CS_GAME_VERSION` (`20`) == `"generations"` (rejecting `"generations-1"`) and `CS_GEN_VERSION` (`31`) == `"99f"`.
- `CG_EntityEvent` (`fn#298`) uses a 161-entry jump table at `.data+0x1F0C` (base `EV_FOOTSTEP=1`) encoding all **148+ `entity_event_t` values** through `EV_VENGEANCE_SUMMON=148` (full map in `reverse_engineering/analysis/generations_enums.json`).

## Cvar Table (`141` entries, `140` unique) & Console `commands[]` (`54` entries)
- **Added cvars (40):** 10 class model memory cvars (`{earth,doom,slipgate,strogg,arena}_{model,teammodel}`), `currentclass`, `playerclass`, `randomclass`, `hand`, `hookdown`, `hookup`, `g_hookpull` (`"800"`), `cg_announcer`, `cg_atmosphericEffects`, `cg_customPlasma`, `cg_dedicatedSpectator`, `cg_dlightFlame`, `cg_dlightLevel`, `cg_dlightLightning`, `cg_dlightPlasma`, `cg_dlighttype`, `cg_gunPitch`, `cg_gunRoll`, `cg_gunYaw`, `cg_headmodels`, `cg_lowEffects`, `cg_nopredictflame`, `cg_nopredictlightning`, `cg_nopredictshaft`, `cg_particleMaxSize` (`"20"`), `cg_particleMinSize` (`"2"`), `cg_playerColorLevel`, `cg_team`, `cg_testblend`, `cg_weaponkick`.
- **Modified cvars (3):** `cg_deferPlayers` (`"1"`), `g_redteam` (`"Doom"`), `g_blueteam` (`"Strogg"`). Duplicate `ui_singlePlayerActive` entry preserved from Missionpack.
- **Added console commands (7):** `chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight`, `testlight2`, `testlightdual`.

## Major Modified & New Function Hotspots
- **Top modified stock functions:** `CG_RegisterWeapon` (`fn#530`, +4,752 insns), `CG_EntityEvent` (`fn#298`, +2,803 insns), `CG_Obituary` (`fn#294`, +1,651 insns), `BG_CanItemBeGrabbed` (`fn#668`, +1,404 insns), `CG_RegisterGraphics` (`fn#17`, +1,139 insns), `CG_NewClientInfo` (`fn#395`, +999), `CG_DrawSpectator` (`fn#110`, +849), `CG_FireWeapon` (`fn#556`, +803), `CG_MissileHitWall` (`fn#573`, +769), `CG_RegisterSounds` (`fn#16`, +624), `CG_PrevWeapon_f`/`CG_NextWeapon_f` (`fn#551/550`, +414/+409), `CG_DrawTeamOverlay` (`fn#97`, +399), `CG_LoadClientInfo` (`fn#388`, +352), `CG_AddCEntity` (`fn#291`, +304).
- **Major new/unmatched functions identified:**
  - `fn#346` (`ip=88486`, 9,359 insns) & `fn#228` (`ip=36035`, 2,999 insns) — custom particle / atmospheric / poly rendering engine
  - `fn#267..271` (`ip=48099, 49194, 51154, 53564, 55206`) — `CG_Item_{Arena,Earth,Doom,Slipgate,Strogg}` dispatched from `CG_AddCEntity`
  - `fn#275..278` (`ip=58162, 59621, 60847`, `ip=62817`, `ip=57841`, `ip=57154`) — per-class `CG_{Strogg,Earth,Doom,Slipgate,Vengeance,Generic1}Missile`
  - `fn#542, 543, 545, 546` — per-class `CG_AddPlayerWeapon_*` (including Dual Gatling `tag_barrel2` and Strogg handedness)
  - `fn#549` (`ip=173898`, 3,279 insns) — per-class `CG_DrawWeaponSelect`
  - `fn#625..628` — shared `bg_pmove.c` per-class weapon state machines (identical to `qagame fn#121..124`)
  - `fn#393..394` (`ip=111582, 111697`) — class-model validator & model-memory switcher

## v0.99e → v0.99f Delta (`48` functions)
Added `cg_dlightPlasma`, `cg_weaponkick`, version bump `"99f"`, deferred-model/class-warning fix (`fn#393..394`), HUD & small team statusbar fixes (`fn#41, 113, 164, 180..189`), `CG_EntityEvent` / `CG_Obituary` fixes (`fn#294, 298`), and weapon viewkick/out-of-ammo icon fixes (`fn#542..549`).

## Round 6 Reconstruction Log (100.00% Bit-for-Bit SHA-256 Identical `cgame.qvm`)
- **All 28 `cgame` translation units reconstructed and bit-verified (`1,039/1,039` functions, `260,740/260,740` instructions):**
  - Core & commands: `cg_main.c` (`45/45`, 141-entry `cvarTable`, burst-fire scheduler, `CG_RegisterSounds`, `CG_RegisterGraphics`, `CG_Init`), `cg_consolecmds.c` (`40/40`, 54-entry `commands[]`, `+/-` held-button alias support, `chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight*`).
  - HUD, draw, info & scoreboard: `cg_draw.c` (`37/37`), `cg_drawtools.c` (`27/27`), `cg_newdraw.c` (`72/72`, including unconditional `healthColors[4][4]`), `cg_info.c` (`4/4`, MOTD loading screen with `sizeof(motd)`), `cg_scoreboard.c` (`5/5`).
  - State, prediction, server, snapshot & view: `cg_playerstate.c` (`8/8`, `WP_PROX_LAUNCHER` omitted from `CG_CheckAmmo`), `cg_predict.c` (`8/8`, item-rain thunder trigger on `CHAN_ITEM`), `cg_servercmds.c` (`23/23`, `CG_ParseScores` `perfect`/`captures` order), `cg_snapshot.c` (`7/7`), `cg_view.c` (`30/30`, dynamic lights, rocket-cam, item-rain frame control).
  - Trails, atmospherics, effects, localents & marks: `cg_trails.c` (`9/9`, ribbon trail renderer `CG_AddTrailToScene`), `cg_atmospheric.c` (`12/12`, rain/snow/item-rain atmospheric engine with unused second `cg_atmosphericEffect_t` struct), `cg_effects.c` (`27/27`, debris/spark/smoke/fireball/glass/BFG effects, `vec4_t color` in `CG_AddDebrisTrail`, `sizeof(types)/sizeof(types[0])` in `CG_BreakGlass`), `cg_localents.c` (`24/24`, Vengeance `CG_AddKamikaze` `KAMI_*` timings shortened by 1,000 ms), `cg_marks.c` (`36/36`, full custom particle engine).
  - Entities, events, players & weapons: `cg_ents.c` (`36/36`, per-class `CG_Item_*` and `CG_*Missile`, `M_PI` in `CG_ItemDoom`, `ent.shaderTime = 0` in `CG_EarthMissile`), `cg_event.c` (`7/7`, 148+ `CG_EntityEvent` cases and 95-MOD `CG_Obituary`), `cg_players.c` (`49/49`, including `CG_StripSkin` and `CG_CheckClassBinds` with `case CLASS_NONE:`), `cg_weapons.c` (`76/76`, `CG_RegisterWeapon`, `CG_DrawWeaponSelect`, all 5 per-class `CG_AddPlayerWeapon*` with `PW_FLIGHT` ready-sound mute, `CG_SlipgateLightning` `ET_SLIPGATE_SHOOTER`, `CG_FireWeapon` `CHAN_AUTO` powerup fire sounds, all 5 class hit-wall/hit-player/bullet/rail/flame/laser/lightning effects).
  - Shared TUs (`bg_slidemove`, `bg_pmove`, `bg_lib`, `bg_misc`, `q_math`, `ui_shared`, `q_shared`): `457/457` bit-exact; `cgame` compiled with `-DMISSIONPACK` (no `-DCGAME`, matching stock `cgame_ta.bat` so `ui_shared` uses `STRING_POOL_SIZE=384*1024` and `MEM_POOL_SIZE=1024*1024`); `bg_misc.c` uses `#if defined(MISSIONPACK) && defined(UI)` for `GT_HARVESTER`; item-rain globals mapped into `bg_pmove_pad[5]` (`[0],[2],[3]`); `DEFAULT_TEAM_MODEL`/`DEFAULT_TEAM_HEAD` set to `"sarge"`.
- **Final binary verification:**
  - `build/cgame/cgame.qvm` == `ref/QVM/Generations_099f/cgame.qvm` (**SHA-256 `9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c`**; 850,924/850,924 B; 0 `.code`/`.data`/`.lit` diff bytes; `bss=8,030,616 B`; 1,039/1,039 functions; 260,740/260,740 instructions; 0 warnings across all `cg_*.c`).
