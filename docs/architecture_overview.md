# Generations Arena v0.99f — Architecture Overview (Round 1 Evidence)

Every constant, struct size, enum value, cvar, entity classname, and protocol detail below is verified directly from the retail v0.99f QVM binaries (`ref/QVM/Generations_099f/{qagame,cgame,ui}.qvm`) and cross-checked against v0.99e (`ref/QVM/Generations_099e/`), stock Q3A 1.32b, and extracted retail headers (`ref/Generations/pk3_text/`).

## 1. Core Data Structure Sizes & ABI Layout

All engine-shared structs (`entityState_t` = 208 B, `entityShared_t` = 308 B, `playerState_t` = 472 B) preserve exact Quake III Arena 1.32b binary compatibility.

| Struct | Module(s) | Stock Q3A 1.32b | Generations v0.99f | Evidence Source |
| --- | --- | ---: | ---: | --- |
| `gitem_t` | `qagame`, `cgame`, `ui` | 52 B (`MAX_ITEM_MODELS=4`) | **76 B** (`MAX_ITEM_MODELS=10`) | `bg_itemlist` stride across all 3 QVMs |
| `gentity_t` | `qagame` | 804 B | **8,012 B** (`ent->client` at `+516`, `inuse` at `+520`, `classname` at `+524`, high Generations fields at `+7880..+8008`) | `G_InitGame` (`trap_LocateGameData`), `Svcmd_EntityList_f` |
| `gclient_t` | `qagame` | 920 B | **980 B** (`sess.spectatorState` at `+628`, `sess.playerClass` at `+652`, `sess.randomClass` at `+656`, `switchClassTime` at `+948`, `hookFire` at `+956`) | `G_InitGame` (`trap_LocateGameData`), `Cmd_Class_f`, `ClientCommand` |
| `level_locals_t` | `qagame` | 526,064 B | **550,964 B** (`+24,900 B`, includes maplist rotation state) | `G_InitGame` (`memset(level, 0, 550964)`) |
| `cgs_t` | `cgame` | ~148 KB | **155,492 B** | `CG_Init` (`memset(&cgs, 0, 155492)`) |
| `cg_t` | `cgame` | ~125 KB | **125,744 B** | `CG_Init` (`memset(&cg, 0, 125744)`) |
| `centity_t` | `cgame` | 732 B | **780 B** (`1024 * 780 = 798,720 B`) | `CG_Init` (`memset(cg_entities, 0, 798720)`) |
| `weaponInfo_t` | `cgame` | 240 B | **1,148 B** (`16 * 1148 = 18,368 B`, `MAX_WEAPONS=16`) | `CG_Init`, `CG_RegisterWeapon` (`fn#530`) |
| `itemInfo_t` | `cgame` | 24 B | **48 B** (`256 * 48 = 12,288 B`: `registered` + `models[10]` + `icon`) | `CG_Init` (`memset(cg_items, 0, 12288)`) |
| `clientInfo_t` | `cgame` | ~1,648 B | **1,716 B** (`playerClass` at `+1656`) | `CG_AddCEntity` (`fn#291`) |

## 2. Generations Classes, `playerState_t` Stats, and Flags

### Player Classes (`client->sess.playerClass` / `ps->stats[9]`)
Recovered from `Cmd_Class_f` (`qagame fn#630`), `BG_CanItemBeGrabbed` (`qagame fn#44`), and `CG_AddCEntity` (`cgame fn#291`):

| ID | Class Name | Shorthand | Default Model (`cgame` cvar) | `genflags` Ban Bit |
| --: | --- | --- | --- | --: |
| `1` | **Earth Soldier** (*Wolfenstein*) | `earth` / `e` | `sarge` (`earth_model`) | `1` (`0x01`) |
| `2` | **Doom Warrior** (*Doom II*) | `doom` / `d` | `doom` (`doom_model`) | `2` (`0x02`) |
| `3` | **Slipgater** (*Quake*) | `slipgate` / `sl` | `ranger` (`slipgate_model`) | `4` (`0x04`) |
| `4` | **Strogg Trooper** (*Quake II*) | `strogg` / `st` | `grunt` (`strogg_model`) | `8` (`0x08`) |
| `5` | **Arena Gladiator** (*Quake III Arena*) | `arena` / `gladiator` | `visor` (`arena_model`) | `16` (`0x10`) |
| `7` | No class / spectator sentinel | — | — | — |

- **`STAT_PLAYERCLASS = 9`** (`playerState_t` offset `+220`, where `stats[0]` is at `+184`).
- `genflags` additional bits: `32` (`0x20`) = No Random, `64` (`0x40`) = Class-based Teams (Red = `g_redteam`, Blue = `g_blueteam`), `31` (`0x1F`) = Random Class Required.
- `dmflags` bitmask (latched, default `"64"`):
  - `1` No Health, `2` No Powerups, `4` No Armor, `8` No Falling Damage, `16` Fully Loaded, `32` Infinite Ammo, `64` PowerUps Drop, `128` Spawn Farthest, `256` Force Respawn, `512` Fixed FOV, `1024` Old Q3 BFG, `2048` CTF Techs, `4096` Allow Grapple to Sky, `8192` Allow Grapple, `16384` Offhand Grapple, `32768` No Footsteps Sound.

## 3. Protocol Configstrings (`CS_*`)

Recovered from `SP_worldspawn` (`qagame fn#900`), `SaveRegisteredItems` (`qagame fn#674`), and `CG_Init` (`cgame fn#43`):

| Index | Stock Q3A Name | Generations Arena Value / Purpose |
| --: | --- | --- |
| `20` | `CS_GAME_VERSION` | `"generations"` (rejects `"generations-1"` as older version) |
| `21` | `CS_LEVEL_START_TIME` | `level.startTime` |
| `22` | `CS_INTERMISSION` | Intermission flag |
| `23` | `CS_FLAGSTATUS` | CTF flag status |
| `24` | `CS_SHADERSTATE` | Remapped shader state |
| `27` | `CS_ITEMS` | Registered item bitstring (`SaveRegisteredItems`) |
| `28` | *(new)* `CS_ATMOSEFFECT` | Worldspawn `"atmosphere"` spawn key |
| `29` | *(new)* `CS_ITEMRAINSPAWN` | Worldspawn `"itemrainspawn"` spawn key |
| `30` | *(new)* `CS_MOTD_FILE` | Contents of `"motd.cfg"` (max 4,999 bytes) |
| `31` | *(new)* `CS_GEN_VERSION` | `"99f"` (strict client/server version gate in `CG_Init`) |

## 4. `bg_itemlist[]` (44 Items, `sizeof(gitem_t) = 76 B`)

Verified identical across all three retail QVMs (`reverse_engineering/analysis/{qagame,cgame,ui}_itemlist.json`) and corroborated by `ref/Generations/pk3_text/botfiles/inv.h`:
- `MAX_ITEM_MODELS` is expanded from `4` to **`10`** (`world_model[0..9]` holding per-class primary/secondary models for Arena, Earth, Doom, Slipgate, Strogg).
- Items `1..35` correspond to stock Q3A 1.32b `baseq3` slots, with `item_enviro` (`#29`) renamed to `"Invulnerability"` and `item_haste` (`#30`) renamed to `"Speed"`.
- Items `36..44` add Generations Arena's 9 custom items:
  - `#36` `weapon_boomstick` (`IT_WEAPON=1`, `tag=11`, qty 10)
  - `#37` `weapon_pistol` (`IT_WEAPON=1`, `tag=12`, qty 0)
  - `#38` `weapon_grenades` (`IT_WEAPON=1`, `tag=13`, qty 0, `"Hand Grenades"`)
  - `#39` `""` / `"Backpack"` (`IT_BACKPACK=9`, `tag=0`)
  - `#40` `item_amplifier` (`IT_PERSISTANT_POWERUP=7`, `tag=12`, `"Power Amplifier"`)
  - `#41` `item_autodoc` (`IT_PERSISTANT_POWERUP=7`, `tag=13`, `"AutoDoc"`)
  - `#42` `item_timeaccel` (`IT_PERSISTANT_POWERUP=7`, `tag=15`, `"Time Accelerator"`)
  - `#43` `item_disruptor` (`IT_PERSISTANT_POWERUP=7`, `tag=14`, `"Disruptor Shield"`)
  - `#44` `holdable_kamikaze` (`IT_HOLDABLE=6`, `tag=3`, `"Vengeance"`)
- `BG_CanItemBeGrabbed` takes **4 parameters** `(int gametype, int dmflags, const entityState_t *ent, const playerState_t *ps)` to enforce per-class ammo caps, Fully Loaded (`dmflags & 16`), and Infinite Ammo (`dmflags & 32`).

## 5. Verified Enums (`reverse_engineering/analysis/generations_enums.json`)

- **`entityType_t` (28 values, `0..27`):** Stock `ET_GENERAL` (`0`) .. `ET_TEAM` (`12`), followed by `ET_BREAKABLE` (`13`), `ET_EXPLODEBARREL` (`14`), `ET_EARTHMISSILE` (`15`), `ET_DOOMMISSILE` (`16`), `ET_SLIPGATEMISSILE` (`17`), `ET_STROGGMISSILE` (`18`), `ET_VENGEANCEMISSILE` (`19`), `ET_GENERICMISSILE1` (`20`), `ET_EARTH_SHOOTER` (`21`), `ET_DOOM_SHOOTER` (`22`), `ET_SLIPGATE_SHOOTER` (`23`), `ET_STROGG_SHOOTER` (`24`), `ET_SHOOTER` (`25`), `ET_SHOOTER2` (`26`), `ET_EVENTS` (`27`).
- **`meansOfDeath_t` (95 values, `0..94`):** Stock `MOD_UNKNOWN` (`0`) .. `MOD_GRAPPLE` (`23`), followed by Earth (`24..40`), Doom (`41..52`), Slipgate (`53..67`), Strogg (`68..85`), Vengeance (`86..88`), Keen BFG (`89..90`), Barrel/Lavaball/Q3BFG (`91..94`).
- **`entity_event_t` (`0..148+`):** Stock events `0..81` (with `EV_POWERUP_BERSERKER` at `66`, `EV_BREAK_GLASS` at `68`, `EV_EXPLODE_BARREL` at `69`), followed by Generations Arena events `88..148` (`EV_PRIME_GRENADE` .. `EV_VENGEANCE_SUMMON`), extracted directly from `CG_EntityEvent`'s 161-entry jump table at `cgame` `.data` `0x1F0C`.

## 6. Cvar, Entity Spawn, Command, and Syscall Surfaces

- **`qagame` cvars (66 entries, 65 unique):** +19 added (`g_blueteam`, `g_botsOff`, `g_ctfMapList`, `g_ffaMapList`, `g_hookdamage`, `g_hookpull`, `g_hookthrow`, `g_invulnFactor`, `g_invulnSplashFactor`, `g_mapsort`, `g_newlevel`, `g_noweapons`, `g_redteam`, `g_spawnprotect`, `g_tourneyMapList`, `g_useMapLists`, `genflags`, `matchlimit`, **`teamdmMapList`** — note retail omits the `g_` prefix documented in the manual!), 5 modified (`dmflags` default `"64"` / flags `0x25`, `g_gravity` flags `0x5`, `g_quadfactor` default `"4"`, `gamename` `"generations"`, `gamedate` `"Jan 21 2005"`), plus a retail quirk where `g_friendlyFire` is registered twice (`flags=5` and `flags=1`, same `vmCvar_t` pointer).
- **`cgame` cvars (141 entries, 140 unique):** +40 added (10 class model/teammodel memory cvars, `currentclass`/`playerclass`/`randomclass`, `hand`, `hookdown`/`hookup`/`g_hookpull`, `cg_announcer`, `cg_atmosphericEffects`, `cg_customPlasma`, `cg_dedicatedSpectator`, `cg_dlight*` x5, `cg_gunPitch/Roll/Yaw`, `cg_headmodels`, `cg_lowEffects`, `cg_nopredict*` x3, `cg_particleMin/MaxSize`, `cg_playerColorLevel`, `cg_team`, `cg_testblend`, `cg_weaponkick`), 3 modified (`cg_deferPlayers` `"1"`, `g_redteam` `"Doom"`, `g_blueteam` `"Strogg"`), and duplicate `ui_singlePlayerActive`.
- **`ui` cvars (110 entries):** Exact 110 Missionpack cvar names, 6 defaults/flags modified (`ui_redteam`/`ui_teamName` `"Doom"`, `ui_blueteam`/`ui_opponentName` `"Strogg"`, `ui_netSource` `"2"`, `ui_q3model` flags `0x100`).
- **`qagame` `spawns[]` (93 entries = 48 stock + 45 new):** `func_breakable`, `func_explodebarrel`, and 43 `shooter_*` map hazard entities across all 5 classes.
- **`qagame` `ClientCommand` additions (9 commands):** `gib`, `class`, `maplist`, `idkfa`, `drop`, `hooktoggle`, `hookon`, `hookoff`, `stats`.
- **`cgame` `commands[]` (54 entries = 47 Missionpack + 7 new):** `chooseclass`, `demorecord`, `flipweapon`, `fmodel`, `testlight`, `testlight2`, `testlightdual`.
- **UI Header Extensions (`ref/Generations/pk3_text/ui/menudef.h`):** Only 3 header additions over stock Q3A 1.32b `ui/menudef.h`: `ITEM_TYPE_PLAYERCLASS` (`14`), `CG_SHOW_REDTEAM` (`0x1000`) / `CG_SHOW_BLUETEAM` (`0x2000`), and `UI_EFFECTS2` (`257`) / `UI_BOTCLASS` (`258`).
- **Syscalls:** 0 unknown syscalls across all 3 modules. `qagame` matches stock `baseq3` 155/155; `cgame` adds `trap_R_AddAdditiveLightToScene` and `trap_R_AddPolysToScene` over Missionpack (83 total); `ui` matches Missionpack minus `trap_SetPbClStatus` (72 total).

## 7. v0.99e → v0.99f Patch Deltas

Comparing `ref/QVM/Generations_099e/` vs `ref/QVM/Generations_099f/` isolates the exact v0.99f patch surface (corroborated against `ref/Generations/install/manual/changes.html`):
- **`qagame` (72 changed/added functions):** New list-style map rotation parser/shuffler (`fn#7..9`, `_mapCycleInit`, `_mapFlag%i`, `_startMap`, `rotations/`, `g_useMapLists`, `g_mapsort`, 4 `*MapList` cvars), configurable invulnerability damage absorption (`g_invulnFactor`, `g_invulnSplashFactor`, default `66`), Mortar/Dual-Gatling/Rifle/Railgun/Earth-shard/Arena-spawn-health balance tweaks, Slipgate/Strogg waterlevel viewheight fixes, and internal version `"99f"` / `"Jan 21 2005"`.
- **`cgame` (48 changed/added functions):** Added `cg_dlightPlasma` and `cg_weaponkick` cvars, fixed deferred client model handling and class-model warning spam (`fn#393..394`), fixed onfire shader in spectator/demo views, fixed Slipgate/Doom small team HUDs and out-of-ammo icons, and bumped version check to `"99f"`.
- **`ui` (31 changed/added functions):** Enforced minimum `com_hunkmegs 128` inside `UI_UpdateCvars` (`fn#156`), changed default `ui_netSource` from `"0"` to `"2"` (Internet), and fixed server browser empty/full filtering and driverinfo menu.
