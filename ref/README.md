# Read-Only Retail Reference Corpus (`ref/`)

Everything under `ref/` is strictly **read-only ground truth**. Never edit files in this directory.

## Source Archives (Not Vendored)

| Archive | Size | SHA-256 | Notes |
| --- | ---: | --- | --- |
| `pak9_genv99e.pk3` | 72,763,873 B | `8273f9e69cb735c475c39cd448c17586bddda25baa942f60345d217ced2dd1fa` | Generations Arena v0.99e base release (2004-08-05) |
| `pak9_genv99f.pk3` | 633,539 B | `78f087faf57c76aa836574484c72df6e20a00c40d8ccd306d65f3fa2b31aa4d6` | Generations Arena v0.99f update (2005-01-22) |
| `baseq3/pak8.pk3` | 454,478 B | `812c9e97f231e89cefede3848c6110b7bd34245093af6f22c2cacde3e6b15663` | Stock Quake III Arena 1.32b `baseq3` update |
| `missionpack/pak3.pk3` | 384,282 B | `77c0bcbb61be81a389d8959b76969a801a5e589d97ab8aeb2cb7ced54f187fc7` | Stock Quake III: Team Arena 1.32b `missionpack` update |

## Extracted Retail QVMs (`ref/QVM/`)

| Path | Size | SHA-256 | Role |
| --- | ---: | --- | --- |
| `ref/QVM/Generations_099f/qagame.qvm` | 792,444 B | `cb0a5aaa451712f05c334187c6c8c6f70c9de16e76445b6afa1c497d43b2f390` | **Primary target** (`qagame` v0.99f, 2005-01-21) |
| `ref/QVM/Generations_099f/cgame.qvm` | 850,924 B | `9a4a80358e46957890314c5beab5c41565e5d6eba343451520ae380ce743a85c` | **Primary target** (`cgame` v0.99f, 2005-01-17) |
| `ref/QVM/Generations_099f/ui.qvm` | 300,372 B | `0ad23c526c374935cf22ce6cc6cb971079f86a6cffd820b29eb0643745b60701` | **Primary target** (`ui` v0.99f, 2004-10-07) |
| `ref/QVM/Generations_099e/qagame.qvm` | 786,404 B | `cc2a67630b473550e0911ab9d7a43c0a8cc58db9bc03c901b663ba85a9820a81` | Prior release for 0.99e → 0.99f patch diffing |
| `ref/QVM/Generations_099e/cgame.qvm` | 850,656 B | `694478c96d34e1443c3856ef0eba207d0fe36a3fbbd5fe0e24853d65f5028c19` | Prior release for 0.99e → 0.99f patch diffing |
| `ref/QVM/Generations_099e/ui.qvm` | 300,284 B | `3969f0780d1603157679863d16a971ba11e3785c7174e64e3d0cf2a5b241ae57` | Prior release for 0.99e → 0.99f patch diffing |
| `ref/QVM/Quake3Arena_132b/qagame.qvm` | 469,796 B | `57c52bf22e4f528c064f8af1553a7103723bab0a02276bb11eed944bf829b219` | Stock Q3A 1.32b `baseq3` baseline |
| `ref/QVM/Quake3Arena_132b/cgame.qvm` | 325,220 B | `4ea18569bf56a282d26dc89eb9efcc5eedbe0b69c10182fc38446174c1e55b49` | Stock Q3A 1.32b `baseq3` baseline |
| `ref/QVM/Quake3Arena_132b/ui.qvm` | 278,308 B | `3a6fd12b889f5d35df22a09b51bf8eca46966d014be55ffad38ddc2ffb38c807` | Stock Q3A 1.32b `baseq3` baseline |
| `ref/QVM/Missionpack_132b/qagame.qvm` | 551,776 B | `48435ea5770eaee8457c1fa7057b6efdfd919aa7e66b05bb0657574467d4f183` | Stock Team Arena 1.32b baseline |
| `ref/QVM/Missionpack_132b/cgame.qvm` | 488,148 B | `6ac3a861aa28e21c2710bc893fc2f30cae8e421835e239f135c89f1f514f53bb` | Stock Team Arena 1.32b baseline |
| `ref/QVM/Missionpack_132b/ui.qvm` | 279,320 B | `ef956cca46edbb5cfc38d09127c2788bc3d5842df6de07b3fa9e553a98ba4e5b` | Stock Team Arena 1.32b baseline |

## Plaintext Mod References (`ref/Generations/`)
- `ref/Generations/pk3_text/` — Extracted text files from `pak9_genv99e.pk3` overlaid with `pak9_genv99f.pk3`:
  - Original author headers: `ui/menudef.h`, `ui/ui_shared.h`, `botfiles/inv.h`
  - Menu & HUD definitions: `ui/*.menu`, `ui/menus.txt`, `ui/hud.txt`, `ui/hud2.txt`, `ui/ingame.txt`
  - Bot AI definitions: `botfiles/items.c`, `botfiles/weapons.c`, `botfiles/fw_items.c`, `botfiles/fw_weap.c`, `botfiles/bots/*_{c,i,w}.c`
  - Shaders & metadata: `scripts/*.shader`, `scripts/bots.txt`, `scripts/genbots.bot`, `gameinfo.txt`, `teaminfo.txt`
- `ref/Generations/install/` — Official Generations Arena v0.99f documentation (`manual/*.html`, `readme*.txt`), class configs (`earth.cfg`, `doom.cfg`, `slipgate.cfg`, `strogg.cfg`, `arena.cfg`), server configs (`gen_*.cfg`, `autoexec.cfg`), and maplist rotations (`rotations/*.cfg`).
