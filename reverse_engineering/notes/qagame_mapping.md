# `qagame.qvm` — Mapping & Reconstruction Log

Target: `ref/QVM/Generations_099f/qagame.qvm` (792,444 B, 250,106 insns, 1,093 functions, built `Jan 21 2005`, internal version `"99f"`).
Analysis JSON: `reverse_engineering/analysis/qagame_*.json`.
**Status (Round 5): COMPLETE — 100.00% bit-for-bit SHA-256 identical** (`cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`).

## Binary Profile & SDK Ancestry
- **Header:** `vmMagic=0x12721444`, `code=738,016 B`, `data=13,664 B`, `lit=40,732 B`, `bss=9,367,116 B`.
- **Ancestry:** Stock Q3A 1.32b `baseq3` (`MISSIONPACK` **not** defined).
  - Exact 155/155 syscall parity with stock `baseq3/pak8.pk3` `qagame.qvm` (0 unknown syscalls; omits `trap_BotLibDefine` and `trap_AAS_AlternativeRouteGoals`).
  - 1,210 / 1,229 stock `baseq3` `.lit` strings present; 592 new Generations Arena `.lit` strings.
- **Function recovery:** 789 / 1,093 (72.2%) matched in Round 1:
  - 629 exact bytecode matches to stock `baseq3` 1.32b
  - 115 modified stock functions
  - 45 new `spawns[]` functions (`SP_func_breakable`, `SP_func_explodebarrel`, 43 `SP_shooter_*`)
  - 304 unmatched (new Generations Arena functions or heavily rewritten stock routines)

## Verified Structs & Globals (Lifted from `G_InitGame`, `SP_worldspawn`, `Svcmd_EntityList_f`, `Cmd_Class_f`, `ClientCommand`)
- `sizeof(gentity_t) = 8,012 B` (`1024 * 8012 = 8,204,288 B` at `g_entities = 133984`). `ent->client` at `+516`, `ent->inuse` at `+520`, `ent->classname` at `+524`, Generations shooter/entity fields at `+7880..+8008`.
- `sizeof(gclient_t) = 980 B` (`64 * 980 = 62,720 B` at `g_clients = 55756`). `sess.spectatorState` at `+628`, `sess.playerClass` at `+652`, `sess.randomClass` at `+656`, `switchClassTime` at `+948`, `hookFire` at `+956`.
- `sizeof(level_locals_t) = 550,964 B` (`level = 8338272`).
- `sizeof(gitem_t) = 76 B` (`MAX_ITEM_MODELS = 10`, 44 items at `bg_itemlist = 1924`).
- `playerState_t`: `STAT_PLAYERCLASS = stats[9]` (`+220`), values `1=Earth`, `2=Doom`, `3=Slipgate`, `4=Strogg`, `5=Arena`, `7=none/spectator`.
- Configstrings set in `SP_worldspawn` (`fn#900`): `CS_20="generations"`, `CS_28=atmosphere`, `CS_29=itemrainspawn`, `CS_30=motd.cfg`, `CS_31="99f"`.

## Cvar Table (`66` entries, `65` unique)
- **Added (19):** `g_blueteam` (`"Strogg"`), `g_botsOff` (`"0"`), `g_ctfMapList` (`"gen_ctf_maplist.cfg"`), `g_ffaMapList` (`"gen_ffa_maplist.cfg"`), `g_hookdamage` (`"0"`), `g_hookpull` (`"650"`), `g_hookthrow` (`"650"`), `g_invulnFactor` (`"66"`), `g_invulnSplashFactor` (`"66"`), `g_mapsort` (`"0"`), `g_newlevel` (`"0"`), `g_noweapons` (`"0"`), `g_redteam` (`"Doom"`), `g_spawnprotect` (`"0"`), `g_tourneyMapList` (`"gen_tourney_maplist.cfg"`), `g_useMapLists` (`"1"`), `genflags` (`"0"`), `matchlimit` (`"5"`), **`teamdmMapList`** (`"gen_teamdm_maplist.cfg"` — no `g_` prefix in retail!).
- **Modified (5):** `dmflags` (`"64"`, flags `0x25`), `g_gravity` (flags `0x5`), `g_quadfactor` (`"4"`), `gamename` (`"generations"`), `gamedate` (`"Jan 21 2005"`).
- **Retail quirk:** `g_friendlyFire` is listed twice (`data+788` flags `5`, `data+956` flags `1`, both pointing to `bss 130448`).

## Major Modified & New Function Hotspots
- **Top modified stock functions:** `ClientSpawn` (`fn#585`, +2,081 insns), `BG_CanItemBeGrabbed` (`fn#44`, +1,590 insns, 4-arg signature), `player_die` (`fn#642`, +1,321 insns), `G_Damage` (`fn#645`, +1,229 insns), `ClientThink_real` (`fn#524`, +1,025 insns), `Cmd_Give_f` (`fn#597`, +708), `Cmd_Team_f` (`fn#608`, +680), `ClientConnect` (`fn#583`, +657), `SetTeam` (`fn#606`, +548), `TossClientItems` (`fn#635`, +460), `BotUpdateInventory` (`fn#305`, +381), `G_UpdateCvars` (`fn#6`, +344), `BotAggression` (`fn#318`, +330), `ExitLevel` (`fn#24`, +226), `Cmd_CallVote_f` (`fn#622`, +216), `ClientCommand` (`fn#632`, +191).
- **Major new/unmatched functions already identified:**
  - `fn#628` (`ip=139147`, 9,710 insns) — `Cmd_Drop_f`
  - `fn#630` (`ip=149042`, 2,042 insns) — `Cmd_Class_f`
  - `fn#629` / `ip=130711` — `Cmd_IDKFA_f`; `ip=132350` — `Cmd_Kill_f`; `ip=132426` — `Cmd_Gib_f`; `ip=151084` — `Cmd_Hook_f`; `ip=130182` — `Cmd_MapList_f`; `ip=139144` — `Cmd_Stats_f`
  - `fn#7, fn#8, fn#9` (`ip=1043, 1585, 1820`) — v0.99f maplist file loader, shuffler, and `nextmap` selector
  - `fn#121..125, 131` (shared with `cgame fn#625..628`) — per-class `PM_Weapon_*` state machines
  - `fn#776, 778, 781, 782, 817, 821` — Earth napalm/flame/mortar/rifle/shrapnel, Strogg handgrenade, `G_MissileImpact` (`HookLING639`/`hookLINE715`/Vengeance)
  - `fn#657, 658, 660, 662` — custom item/armor/weapon pickup & backpack logic
  - `fn#909` (`Svcmd_EntityList_f`) — proves exact 28-entry `entityType_t` enum (`0..27`)

## v0.99e → v0.99f Delta (`72` functions)
Key changed/added functions in v0.99f: `G_RegisterCvars` (`fn#5`), `G_UpdateCvars` (`fn#6`), maplist subsystem (`fn#7..9`), `G_InitGame` (`fn#10`), `ExitLevel` (`fn#24`), `PM_*` waterlevel & weapon switch fixes (`fn#93, 96, 99, 110, 114, 120, 122, 124, 125, 131..133`), `BotGoForPowerups` & bot AI team-switch fixes (`fn#247, 265, 268, 270, 272, 328`), and `g_invulnFactor`/`g_invulnSplashFactor` (`66`).

## Round 3 Reconstruction Log (`g_main.c`, `bg_misc.c`, `bg_pmove.c`, `bg_slidemove.c`, `g_session.c`)
- **`g_main.c` (`fn#0..38`, 39/39 functions 100% opcode-exact):**
  - Reconstructed all 66 `gameCvarTable[]` entries (`66/66`, `0 diffs`), exact `level_locals_t` (`550,964 B`), and all 12 modified/new functions (`fn#5 G_RegisterCvars`, `fn#6 G_UpdateCvars`, `fn#7 G_LoadMapList`, `fn#8 G_SortMapList`, `fn#9 G_NextMap`, `fn#10 G_InitGame`, `fn#14 AddTournamentPlayer`, `fn#23 BeginIntermission`, `fn#24 ExitLevel`, `fn#27 CheckIntermissionExit`, `fn#29 CheckExitRules`, `fn#38 G_RunFrame`).
  - Verified `fn#680` in `G_InitGame` is stock `G_InitMemory()`, `fn#588` is `G_SpawnTechs()` (CTF tech rune spawning when `dmflags & DF_CTF_TECHS`), and `G_RunFrame` dispatches `ET_DOOMMISSILE`, `ET_STROGGMISSILE`/`ET_SLIPGATEMISSILE` (shared runner), `ET_EARTHMISSILE`, `ET_GENERICMISSILE1`, and `ET_VENGEANCEMISSILE`.
- **`g_session.c` (`fn#881, 882, 885..888`, 6/6 functions 100% opcode-exact):**
  - Recovered 12-int `clientSession_t` (`+620..+668`, adding `playerClass` at `+648` and `resetMatch` at `+664`) plus `G_WriteMapListSession` (`fn#886`) and `G_ReadMapListSession` (`fn#887`) persisting `_mapCycleInit`, `_startMap`, and `_mapFlag%i`.
- **`bg_misc.c` (`fn#39..54`, 16/16 functions 100% opcode-exact):**
  - Wrapped `GT_HARVESTER` in `BG_CanItemBeGrabbed` (`fn#44`) under `#ifdef MISSIONPACK`, matching retail `qagame` (`1,895` insns, `frame=0xd4`) while preserving `ui.qvm` (`1,903` insns) bit-for-bit.
- **`bg_pmove.c` (`fn#81..132`, 52/52 functions 100% opcode-exact) & `bg_slidemove.c` (`fn#133..135`, 3/3 functions 100% opcode-exact):**
  - Recovered `Pmove(pmove_t *pmove, int dmflags, int hookpull)` 3-argument signature, `pml_t.ladder` (`sizeof(pml_t) = 144 B`), `bg_event_t.grenadeTime` (`+28`) and `doomWait` (`+52`), `weaponstate_t` (`WEAPON_PRIME=4`, `WEAPON_CHARGING=5`, `WEAPON_COOLDOWN=6`), `PMF_SPAWNPROTECT`/`PMF_TIME_NOACCEL`, `PM_CalcMuzzlePoint` (`fn#81`), `PM_AddBGEvent` (`fn#83`), `PM_Friction2` (`fn#92`), `PM_AirAccelerate` (`fn#94`), `PM_CheckJump2` (`fn#98`), `PM_AirMove2` (`fn#104`), `PM_LadderMove` (`fn#129`), `PM_CheckLadder` (`fn#130`), `PM_StepSlideMove2` (`fn#135`), and all 5 class weapon state machines (`fn#121..125`: Earth, Doom, Slipgate, Strogg, Arena). Verified identical 55/55 opcode match in both `qagame.qvm` and `cgame.qvm`.

## Round 4 Reconstruction Log (30/33 `qagame` TUs — 907 Functions 100% Opcode & Operand Verified)
- **Retail struct layouts finalized (`g_local.h`, `bg_public.h`, `inv.h`):**
  - Exact sizes verified against retail QVM offsets: `gentity_t = 8,012 B`, `gclient_t = 980 B`, `clientSession_t = 204 B`, `clientPersistant_t = 152 B`, `level_locals_t = 550,964 B`, `pmove_t = 236 B` (trailing `int reserved;`), `bg_event_t = 156 B`.
- **Core entity, spawn, team, target, server-command, and utility TUs (100% opcode & operand verified):**
  - `g_session.c` (`fn#881..888`, 8/8), `g_bot.c` (`fn#537..562`, 26/26 — `G_ExtractModelName`, `G_ParseAnimation2Class`, `g_botsOff`), `g_spawn.c` (`fn#889..901`, 13/13 — 39 `fields[]`, 93/93 `spawns[]`, `G_ItemAllowed`, `SP_worldspawn` `CS_28..31` & `motd.cfg`), `g_svcmds.c` (`fn#902..912`, 11/11 — 28-entry `Svcmd_EntityList_f`), `g_target.c` (`fn#913..940`, 28/28), `g_team.c` (`fn#941..976`, 36/36 — `SP_item_botroam`), `g_utils.c` (`fn#998..1024`, 27/27 — `findradius`, `visible`, `ClipVelocity`).
- **Bot AI (`inv.h`, `ai_dmnet.c`, `ai_dmq3.c`, `ai_chat.c` — 100% verified):**
  - `ai_dmnet.c` (`fn#240..274`, 35/35), `ai_dmq3.c` (`fn#275..372`, 98/98 — `"Invulnerability"` in `BotGoForPowerups`, per-class inventory/aggression), `ai_chat.c` (`fn#431..454`, 24/24 — all 94 MOD names + 37 random weapon names).
- **Hazard, shooter, and mover TUs (100% verified):**
  - `g_misc.c` (`fn#682..763`, 82/82 — all 14 `Think_Shooter*`, 46 `SP_shooter_*`, `G_CheckRandomPoint` with `SURF_NOIMPACT`, `G_FindRandomPoint`, `SP_func_breakable`, `G_BreakGlass`, `SP_func_explodebarrel`), `g_mover.c` (`fn#841..880`, 40/40 — `G_TestEntityPosition`, `G_TryPushingEntity` Earth plasma/missile crush handling, `G_MoverPush`, `G_MoverTeam`, `Touch_DoorTriggerSpectator`).
- **Client, active, combat, and item TUs (100% verified):**
  - `g_active.c` (`fn#510..528`, 19/19 — `G_StartVengeance`, `G_VengeanceExplode`, `ClientBGEvents`, 1,880-insn `ClientThink_real` including Keen ammo regen on `WP_BFG`), `g_client.c` (`fn#563..589`, 27/27 — `"Generations Player"`, 3,017-insn `ClientSpawn`, `G_DynamicOrigin`, `G_SpawnTechs`, `DeathmatchScoreboardMessage`), `g_combat.c` (`fn#633..653`, 21/21 — `TossClientItems`, `TossClientPersistantPowerups`, `player_die`, `CheckArmor`, `G_Damage`, `G_RadiusDamage`, `G_DoomRadiusDamage`, `G_EarthRadiusDamage`, `G_SlipgateRadiusDamage`, `G_SlipgateSplashKnockback`, `G_StroggRadiusDamage`, `G_WaterRadiusDamage`), `g_items.c` (`fn#654..678`, 25/25 — `Pickup_Powerup`, `Pickup_PersistantPowerup`, `Pickup_Holdable`, `Add_Ammo`, `Pickup_Backpack`, `Pickup_Ammo`, 4,643-insn `Pickup_Weapon`, `Pickup_Health`, 2,932-insn `Pickup_Armor`, `G_RandomHoldable`, `RespawnItem`, `TechRespawnThink`, `Touch_Item`, `LaunchItem`, `FinishSpawningItem`, `ClearRegisteredItems`, `G_SpawnItem`, `G_RunItem`), and `g_weapon.c` top helpers (`fn#1025..1026`, `G_IsMissile`, `G_CheckGround`).
- **Remaining `qagame` TUs for Round 5 (3 TUs, 186 functions):** `g_cmds.c` (`fn#590..632`, 43 fns), `g_missile.c` (`fn#764..840`, 77 fns), and `g_weapon.c` (`fn#1027..1092`, 66 remaining fns).

## Round 5 Reconstruction Log (100.00% Bit-for-Bit SHA-256 Identical `qagame.qvm`)
- **Final 3 `qagame` TUs reconstructed and bit-verified (188 functions):**
  - `g_cmds.c` (`fn#589..632`, 44 fns including `DeathmatchScoreboardMessage` moved to top of `g_cmds.c` to match retail `.lit` ordering): `Cmd_MapList_f`, `Cmd_IDKFA_f`, `Cmd_Give_f`, `Cmd_Kill_f`, `Cmd_Gib_f`, `SetTeam`, `Cmd_Team_f`, `Cmd_CallVote_f`, `Cmd_Stats_f`, 9,710-insn `Cmd_Drop_f`, `G_PickRandomClass`, 2,042-insn `Cmd_Class_f`, `Cmd_Hook_f`, `ClientCommand`, and `dedicatedSpectator` support (`g_active.c`, `g_session.c`, `g_local.h`).
  - `g_missile.c` (`fn#764..840`, 77/77 fns): `G_ReflectMissile`, `G_BounceMissile`, `G_AddGravity`, `G_TouchImpact`, `G_PushEntity` (with Quake 2 `!&g_entities[...].inuse` idiom), `G_ExplodeMissile`, `G_MissileImpact`, `G_RunMissile`, Earth/Doom/Slipgate/Strogg/Vengeance/Generic missile runners, flame/napalm/mortar/shrapnel/rifle-ricochet/hand-grenade/BFG9000/BFG10K/Q3BFG/barrel/grapple handlers (`EF_BOUNCE_STICK = 0x00100000`).
  - `g_weapon.c` (`fn#1025..1092`, 68/68 fns): `s_quadFactor = 1.0f`, `weapon_supershotgun_fire`, all 5 class weapon fire routines (Earth knife/luger/MG/mortar/rifle/flamethrower/hand-grenades, Doom fist/chainsaw/pistol/chaingun/rocket/plasma/BFG9000 + `DoomBFG_TraceRay`/`DoomBFG_Cone`/`DoomBFG_FireFlash`, Slipgate axe/nailgun/SNG/grenade/rocket/shaft/discharge, Strogg blaster/MG/grenade/rocket/hyperblaster/railgun/BFG10K/hand-grenades, Arena gauntlet/MG/GL/RL/LG/RG/PG/BFG/NewBFG, lavaball, target laser), `CalcMuzzlePoint2`/`CalcMuzzlePointSafe`, `Weapon_GrapplingHook_Fire`/`Weapon_HookFree`/`Weapon_HookThink`, and `FireWeapon`/`FireWeapon2`/`FireWeapon3`.
- **Cross-TU & bit-exact parity closure (0 diff bytes across entire `792,444 B` QVM):**
  - Swapped `ET_GENERICMISSILE1` (19, lavaball) and `ET_VENGEANCEMISSILE` (20, vengeance skull) in `bg_public.h` (fixing the final 2 bytes of `.data` in `Svcmd_EntityList_f` plus `G_RadiusDamage` and `G_IsMissile`).
  - Fixed `ai_cmd.c` `nearbyitems[]` (`"Battle Suit"` → `"Invulnerability"`), `g_combat.c` `player_die` primed grenade callbacks (`G_ExplodeEarthMissile`/`G_ExplodeStroggMissile`), `g_mover.c` `SP_func_door` (`ent->blocked = Blocked_Plat`), and `g_main.c`/`g_local.h` BSS extern ordering (`numDroppedItems` moved to `g_main.c`).
  - Closed all 28 remaining local/stack-frame slot alignments (`g_main.c`, `bg_pmove.c`, `ai_dmq3.c`, `g_active.c`, `g_client.c`, `g_cmds.c`, `g_combat.c`, `g_misc.c`, `g_missile.c`, `g_mover.c`, `g_session.c`, `g_spawn.c`, `g_utils.c`, `g_weapon.c`).
- **Final binary verification:**
  - `build/qagame/qagame.qvm` == `ref/QVM/Generations_099f/qagame.qvm` (**SHA-256 `cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390`**; 792,444/792,444 B; 0 `.code`/`.data`/`.lit` diff bytes; 1,093/1,093 functions; 250,106/250,106 instructions; 0 warnings).
