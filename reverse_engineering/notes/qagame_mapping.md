# `qagame.qvm` — Round 1 Mapping Log

Target: `ref/QVM/Generations_099f/qagame.qvm` (792,444 B, 250,106 insns, 1,093 functions, built `Jan 21 2005`, internal version `"99f"`).
Analysis JSON: `reverse_engineering/analysis/qagame_*.json`.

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
