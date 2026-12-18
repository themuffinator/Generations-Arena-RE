# Retail Divergence Backlog

Structured subsystem-by-subsystem tracking ledger of every verified divergence between the stock Quake III Arena 1.32b baseline in `src/` and retail **Generations Arena v0.99f** (`ref/QVM/Generations_099f/`).

Status key: `OPEN` (mapped, not yet implemented in `src/`), `IN_PROGRESS`, `VERIFIED` (implemented and verified against retail QVM).

## 1. Shared (`src/game/bg_*`, `src/game/q_shared.h`, `ui/menudef.h`)

| ID | Subsystem | Retail Evidence / Anchors | Delta Summary | Status |
| --- | --- | --- | --- | --- |
| `BG-01` | `ui/menudef.h` | `ref/Generations/pk3_text/ui/menudef.h` | Add `ITEM_TYPE_PLAYERCLASS=14`, `CG_SHOW_REDTEAM/BLUETEAM`, `UI_EFFECTS2=257`, `UI_BOTCLASS=258` | `OPEN` |
| `BG-02` | `bg_public.h` enums & configstrings | `generations_enums.json`, `SP_worldspawn` (`fn#900`), `CG_Init` (`fn#43`) | Add 28-entry `entityType_t`, 95-entry `meansOfDeath_t`, 148+-entry `entity_event_t`, `weapon_t` (`11..13`), `IT_BACKPACK=9`, `PW_AMPLIFIER..TIMEACCEL`, `STAT_PLAYERCLASS=9`, class IDs `1..5`, `dmflags`/`genflags` bits, `CS_28..31` | `OPEN` |
| `BG-03` | `gitem_t` & `bg_itemlist[]` | `{qagame,cgame,ui}_itemlist.json` | Expand `MAX_ITEM_MODELS` 4 → 10 (`sizeof(gitem_t) = 76 B`), disable Missionpack items 45..51, add all 44 Generations items & per-class world models | `OPEN` |
| `BG-04` | `BG_CanItemBeGrabbed` | `qagame fn#44`, `cgame fn#668`, `ui fn#479` (1,895 insns vs 305 stock) | 4-argument signature `(gametype, dmflags, ent, ps)`, per-class ammo caps, armor/health/backpack/tech pickup rules, Fully Loaded & Infinite Ammo | `OPEN` |
| `BG-05` | `BG_EvaluateTrajectory*` & Q1/Q2 physics | `ui fn#480..481`, `qagame fn#51`, `cgame fn#617` (`PM_GroundTrace`) | Quake 1 & Quake 2 missile flight/bounce/roll dynamics and Slipgate/Strogg viewheights & waterlevel handling | `OPEN` |
| `BG-06` | `bg_pmove.c` per-class weapon/move state machines | `qagame fn#121..125, 131..133` & `cgame fn#625..628` (10,600+ insns shared) | Per-class `PM_Weapon_*` state machines (Earth, Doom, Slipgate, Strogg, Arena), weapon switching, reload/spin-down, offhand grapple, handgrenade priming | `OPEN` |

## 2. User Interface (`src/ui/`) — Closest to 100% Parity

| ID | Subsystem | Retail Evidence / Anchors | Delta Summary | Status |
| --- | --- | --- | --- | --- |
| `UI-01` | `ui_main.c` cvars & `com_hunkmegs` | `ui_cvars.json`, `UI_UpdateCvars` (`fn#156`), `_UI_Init` (`fn#144`) | Update 6 cvar defaults/flags (`ui_netSource="2"`, `ui_redteam/teamName="Doom"`, `ui_blueteam/opponentName="Strogg"`, `ui_q3model` flags `0x100`), enforce `com_hunkmegs >= 128` | `OPEN` |
| `UI-02` | `ui_shared.c` / `ITEM_TYPE_PLAYERCLASS` | `ui fn#279, 296, 304, 341, 352` | Support `ITEM_TYPE_PLAYERCLASS` control (`playerclass` / class-default model switching) and listbox/slider fixes | `OPEN` |
| `UI-03` | `ui_main.c` ownerdraws & feeders | `ui fn#43, 54, 57..62, 77, 80..81, 88, 128..130, 143` | Implement `UI_EFFECTS2`, `UI_BOTCLASS`, class model memory (`*_model` / `*_teammodel`), class-filtered `UI_BuildQ3Model_List`, server browser empty/full fix, driverinfo fix | `OPEN` |
| `UI-04` | `ui_players.c` class weapon preview | `UI_PlayerInfo_SetWeapon` (`fn#184`, +669 insns) | Per-class player preview weapon models (`rocketlslip.md3`, etc.) and class-model preview behavior | `OPEN` |

## 3. Server Game (`src/game/`)

| ID | Subsystem | Retail Evidence / Anchors | Delta Summary | Status |
| --- | --- | --- | --- | --- |
| `G-01` | `g_main.c` cvars, init, frame, exit | `qagame_cvars.json`, `G_RegisterCvars` (`fn#5`), `G_UpdateCvars` (`fn#6`), `G_InitGame` (`fn#10`), `ExitLevel` (`fn#24`), `G_RunFrame` (`fn#38`) | 66-entry `cvarTable` (+19 new, 5 changed, `teamdmMapList`, duplicate `g_friendlyFire`), `matchlimit` tourney exit, `g_newlevel`, CTF tech spawn init, `SP_worldspawn` (`CS_28..31`, `motd.cfg`) | `OPEN` |
| `G-02` | Maplist rotation engine (v0.99f) | `qagame fn#7, 8, 9` (`_mapCycleInit`, `_mapFlag%i`, `_startMap`, `rotations/`) | Scripted `mapname { ... }` maplist parser (up to 32 per-map commands), `g_useMapLists`, `g_mapsort` (0/1/2), 4 gametype maplists, `Cmd_MapList_f` | `OPEN` |
| `G-03` | `g_local.h` struct layouts | `G_InitGame`, `Svcmd_EntityList_f`, high-offset scan | Match `sizeof(gentity_t) = 8,012 B`, `sizeof(gclient_t) = 980 B`, `sizeof(level_locals_t) = 550,964 B` | `OPEN` |
| `G-04` | Class selection, spawn, teams & voting | `Cmd_Class_f` (`fn#630`, 2,042 insns), `ClientConnect` (`fn#583`), `ClientSpawn` (`fn#585`, +2,081 insns), `Cmd_Team_f` (`fn#608`), `SetTeam` (`fn#606`), `Cmd_CallVote_f` (`fn#622`) | 5-class selection & 5s cooldown, `genflags` restrictions, class-based teams (`g_redteam`/`g_blueteam`), spawn protection (`g_spawnprotect`), Fully Loaded spawn kit, extended `callvote` (`dmflags`, `genflags`, `g_redteam`, `g_blueteam`, `matchlimit`) | `OPEN` |
| `G-05` | Client commands & item dropping | `ClientCommand` (`fn#632`), `Cmd_Drop_f` (`fn#628`, 9,710 insns), `Cmd_Give_f` (`fn#597`), `Cmd_Gib_f`, `Cmd_IDKFA_f`, `Cmd_Hook_f`, `Cmd_Stats_f` | Full `drop` command (flags/techs + sv_cheats weapon/ammo), `kill` vs `gib`, `idkfa`, offhand grapple `hookon`/`hookoff`/`hooktoggle`, `stats` | `OPEN` |
| `G-06` | Combat, damage, death & invulnerability | `G_Damage` (`fn#645`, +1,229 insns), `player_die` (`fn#642`, +1,321 insns), `TossClientItems` (`fn#635`), `fn#657..662` | `g_invulnFactor` / `g_invulnSplashFactor` (66% default), per-class armor absorption, handicap/botskill damage-only scaling, fire/burn DoT, backpacks, Vengeance/Kamikaze, Berserker, Disruptor Shield, CTF techs | `OPEN` |
| `G-07` | 5-Class weapons & missiles | `g_weapon.c`, `g_missile.c`, `fn#776..821`, `fn#1031..1090` | Earth (Knife, Luger, MP-40, Gatling, Dual Gats, Mortar, Rifle+ricochet, Napalm+burn, Hand Grenades+shrapnel), Doom (Fists, Chainsaw, Pistol, 12 Gauge, Combat Shotgun, Heavy Chaingun, Rocket, Plasma, BFG9000), Slipgate (Axe, Shotgun, Double Shotgun, Nailgun, Super Nailgun, Q1 Grenade/Rocket, Shaft+water discharge), Strogg (Blaster, Shotgun, Super Shotgun, Machinegun, Chaingun, Q2 Grenade/Rocket/Hand Grenade, Railgun, Hyperblaster, BFG10K), Arena (new particle BFG + old Q3 BFG via `dmflags 1024`), Grapple (`g_hookthrow`/`g_hookpull`/`g_hookdamage`) | `OPEN` |
| `G-08` | Custom map entities & movers | `qagame_spawns.json` (45 new `spawns[]`), `G_TryPushingEntity` (`fn#845`) | `func_breakable`, `func_explodebarrel`, 43 `shooter_*` hazard entities, enhanced mover projectile reflection/pushing/riding | `OPEN` |
| `G-9` | Bot AI (`ai_*.c`) | `BotUpdateInventory` (`fn#305`), `BotAggression` (`fn#318`), `BotWeaponNameForMeansOfDeath` (`fn#438`), `BotRandomWeaponName` (`fn#439`), `BotGoForPowerups` (`fn#328`), `g_bot.c` | Automatic class assignment from bot model, `g_botsOff`, Vengeance/Medkit/Teleporter/BFG/Chainsaw bot logic, 95-MOD weapon naming | `OPEN` |

## 4. Client Game (`src/cgame/`)

| ID | Subsystem | Retail Evidence / Anchors | Delta Summary | Status |
| --- | --- | --- | --- | --- |
| `CG-01` | `cg_main.c` cvars, init, sounds & graphics | `cgame_cvars.json`, `CG_Init` (`fn#43`), `CG_RegisterSounds` (`fn#16`, +624 insns), `CG_RegisterGraphics` (`fn#17`, +1,139 insns) | 141-entry `cvarTable` (+40 new, 3 changed), `CS_GAME_VERSION`/`CS_GEN_VERSION` (`"99f"`), `r_znear 1` enforcement, 3 announcers (`cg_announcer`), all 5-class media handles | `OPEN` |
| `CG-02` | Console commands & demo recording | `cgame_commands.json` (+7 commands) | `chooseclass`, `demorecord` (auto-stop & local/remote detection), `flipweapon`, `fmodel`, `testlight`, `testlight2`, `testlightdual` | `OPEN` |
| `CG-03` | Weapons registration, viewmodels & selector | `CG_RegisterWeapon` (`fn#530`, 6,337 insns), `CG_FireWeapon` (`fn#556`), `CG_Next/PrevWeapon_f` (`fn#550..551`), `fn#542..549` | `weaponInfo_t` (1,148 B), per-class first-person rendering (`tag_barrel2` for Dual Gats, Strogg `hand 0..4` handedness, `cg_weaponkick`), class-specific weapon selector (`fn#549`) | `OPEN` |
| `CG-04` | Entity rendering (`CG_AddCEntity`, items, missiles) | `CG_AddCEntity` (`fn#291`), `fn#267..278`, `CG_AdjustPositionForMover` (`fn#287`) | `itemInfo_t` (48 B, 10 models), per-class `CG_Item_*` (`fn#267..271`), per-class `CG_*Missile` (`fn#275..278`), `ET_BREAKABLE`/`ET_EXPLODEBARREL`/`ET_SHOOTER*` | `OPEN` |
| `CG-05` | Events & obituaries | `CG_EntityEvent` (`fn#298`, 6,018 insns, 148+ events), `CG_Obituary` (`fn#294`, 2,340 insns, 95 MODs), `CG_MissileHitWall` (`fn#573`), `CG_UseItem` (`fn#295`) | Full 148-event switch, 95-MOD obituaries, global `EV_HOLYSHIT`, BFG9000/BFG10K/Q3BFG particle blasts, Doom custom plasma (`cg_customPlasma`), team-colored rails/lasers/plasma | `OPEN` |
| `CG-06` | Clients, models & HUD/Scoreboard | `CG_NewClientInfo` (`fn#395`), `CG_LoadClientInfo` (`fn#388`), `fn#393..394`, `CG_Player` (`fn#416`), `CG_DrawSpectator` (`fn#110`), `CG_DrawTeamOverlay` (`fn#97`), `cg_newdraw.c` (`fn#156..189`) | Class model memory & validation, `cg_headmodels`, `cg_playerColorLevel` (QW Ranger shirt/pants), 5 class HUD scripts (`hud-*.menu`, `min_hud-*.menu`), side-by-side team scoreboard with class head icons | `OPEN` |
| `CG-07` | Dynamic lighting, particles & atmospherics | `fn#346` (9,359 insns), `fn#228` (2,999 insns), `cgame_syscalls.json` | Particle/atmospheric engine (`cg_atmosphericEffects`, `cg_particleMin/MaxSize`, `trap_R_AddPolysToScene`) and configurable dynamic lights (`cg_dlighttype` additive/multiply via `trap_R_AddAdditiveLightToScene`, `cg_dlightLevel/Flame/Lightning/Plasma`) | `OPEN` |
