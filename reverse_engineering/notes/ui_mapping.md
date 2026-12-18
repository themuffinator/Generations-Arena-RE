# `ui.qvm` — Round 1 Mapping Log

Target: `ref/QVM/Generations_099f/ui.qvm` (300,372 B, 87,401 insns, 620 functions, built `Oct 07 2004`).
Analysis JSON: `reverse_engineering/analysis/ui_*.json`.

## Binary Profile & SDK Ancestry
- **Header:** `vmMagic=0x12721444`, `code=262,784 B`, `data=12,672 B`, `lit=24,884 B`, `bss=1,886,752 B`.
- **Ancestry:** Directly descended from **Quake III: Team Arena (`code/ui/`)** scriptable menu system (NOT `code/q3_ui/`).
  - Baseline stock Missionpack `ui.qvm` already hits **94.55% instruction count** (82,636 / 87,401), **611 / 620 functions**, **110 / 110 cvar names**, and **82.50% `.lit` strings**.
  - 72 syscalls used (0 unknown) — exact Missionpack syscall set minus `trap_SetPbClStatus`.
  - Original author header preserved verbatim at `ref/Generations/pk3_text/ui/menudef.h` (`ITEM_TYPE_PLAYERCLASS = 14`, `CG_SHOW_REDTEAM = 0x1000`, `CG_SHOW_BLUETEAM = 0x2000`, `UI_EFFECTS2 = 257`, `UI_BOTCLASS = 258`).
- **Function recovery:** 539 / 620 (86.9%) matched in Round 1:
  - 502 exact bytecode matches to stock Team Arena 1.32b
  - 37 modified stock functions
  - 81 unmatched functions (largely small ownerdraw/key-handler helpers + shared `bg_misc.c` helpers)

## Cvar Table (`110` entries, `0` added, `0` removed, `6` changed)
- `ui_blueteam`: `"Stroggs"` → `"Strogg"`
- `ui_opponentName`: `"Stroggs"` → `"Strogg"`
- `ui_redteam`: `"Pagans"` → `"Doom"`
- `ui_teamName`: `"Pagans"` → `"Doom"`
- `ui_netSource`: `"0"` → `"2"` (Internet default, changed in v0.99f)
- `ui_q3model`: flags `1` (`CVAR_ARCHIVE`) → `256` (`CVAR_ROM` / `0x100`)

## Major Modified & New Function Hotspots
- **Shared `bg_misc.c`:** `BG_CanItemBeGrabbed` (`fn#479`, +1,412 insns), `BG_EvaluateTrajectory*` (`fn#480..481`), plus `bg_itemlist[]` (44 items, 76 B `gitem_t`).
- **UI-specific modified stock functions (very compact delta!):**
  - `UI_PlayerInfo_SetWeapon` (`fn#184`, +669 insns — class preview weapons such as `models/weapons2/rocketl/rocketlslip.md3`)
  - `UI_BuildQ3Model_List` (`fn#143`, +213 insns — class-filtered model list)
  - `UI_FeederSelection` (`fn#130`, +212 insns — class model memory updates)
  - `_UI_Init` (`fn#144`, +51 insns)
  - `Item_ListBox_ThumbPosition` (`fn#279`, +39), `UI_NetSource_HandleKey` (`fn#89`, -30), `_UI_Refresh` (`fn#15`, +23), `UI_UpdateCvars` (`fn#156`, +22 — v0.99f `com_hunkmegs >= 128` enforcement), `Item_ValidateTypeData` (`fn#352`, +22), `UI_RunMenuScript` (`fn#109`, -18), `Item_HandleKey` (`fn#304`, +15).
- **Notable unmatched UI functions identified:**
  - `fn#43` (`ip=6226`, 684 insns) — `UI_DrawPlayerModel` / class-aware model memory (`arena_model` / `arena_teammodel`)
  - `fn#296` (`ip=49817`, 513 insns) — `ITEM_TYPE_PLAYERCLASS` handler (`playerclass` → default class model)
  - `fn#5` (`ip=610`, 318 insns) — class/model file parser (`class`, `earth`, `doom`, `ui_Q3Model`)
  - `fn#80, 81` (`ip=12723, 12824`) — `UI_Effects_HandleKey` / `UI_Effects2_HandleKey` (`color1`/`color2`)
  - `fn#57..62` (`ip=8107..8927`) — team/opponent logo shaders (`%s_metal`, `%s_name`)

## v0.99e → v0.99f Delta (`31` functions)
Only 2 new `.lit` strings added in v0.99f (`"com_hunkmegs"`, `"128"`), directly lifted in `UI_UpdateCvars` (`fn#156`):
```c
if ( (int)trap_Cvar_VariableValue("com_hunkmegs") < 128 ) {
    trap_Cvar_Set("com_hunkmegs", "128");
}
```
Along with `ui_netSource` default `"2"` and server browser empty/full display fixes (`UI_BuildServerDisplayList` `fn#117`, `UI_DrawGLInfo` `fn#76`).

**Recommendation:** `ui.qvm` is by far the smallest and cleanest delta (~4,765 instructions away from retail, only ~30 UI-specific modified/new functions) and is the ideal first module to push to 100% parity right after shared `bg_*` headers & `bg_itemlist[]`!
