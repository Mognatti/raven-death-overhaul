# Raven - A Death Overhaul

Skyrim SE/AE (SKSE) mod that replaces death with a downed state. When your health hits zero a
menu opens (the game keeps running) where you choose how to get back up: spend a Forgotten Death,
respawn at a safe place, or respawn where you fell and pay the price.

Status: **phase 3** (downed state, downed menu with timer, respawn at last bed / last location /
last inn / where you fell, followers who win the fight or run to get you up, Forgotten Death,
Raven's Toll, settings and debug log in SKSE Menu Framework).

## Forgotten Death and Raven's Toll
- **Forgotten Death**: while you are down, the downed menu spends one to get you back up. Drunk while
  standing, it eases the Toll by 1 and does nothing else. Recipe: 1 Charred Skeever Hide, 1 Mudcrab
  Chitin and 1 Hawk Feathers, at a cooking pot or in Campfire's survival crafting.
- **Raven's Toll**: each get-up with help (a Forgotten Death, or followers) adds 1. At the limit
  (3 by default) only respawning is left. Respawning resets it, and it eases by 1 for every few hours
  of sleep or of game time (your choice in the menu). A no-limit option is off by default.

## Requirements
- SKSE64, Address Library for SKSE Plugins
- SKSE Menu Framework 3 (settings menu)
- Recommended: Prisma UI (draws the full-screen downed screen; without it a simple window is used)
- Optional: Survival Mode Improved (needs reset on respawn), Blade and Blunt (injuries cleared on respawn),
  Campfire (the Forgotten Death recipe also shows in its survival crafting),
  Needs Widget AIO 3 (shows Raven's Toll on the HUD; the icon file ships with Raven)

## Install
Download the `Raven - A Death Overhaul` artifact from the latest successful Actions run, install it in MO2 like any
mod and enable `Raven.esp`.

## Compatibility
Not compatible with other mods that replace death or defeat (death alternatives, defeat or
bleedout overhauls). Use only one of them.

## Layout
- `src/`, `include/`: the SKSE plugin (C++23, CommonLibSSE-NG)
- `data/`: files that ship in the mod (`Raven.esp`, scripts and their sources)
- `data/PrismaUI/views/Raven/`: the downed screen (HTML, CSS and JS) shown through Prisma UI
- `data/SKSE/Plugins/NeedsWidget/Icons/`: Raven's Toll icon for Needs Widget AIO (reads the `RavenToll` and
  `RavenTollLimit` globals in `Raven.esp`); its raven picture is in `data/Interface/NeedsWidget/icons/`
- `art/`, `tools/svg2nwswf.py`: source art and the script that turns it into the Needs Widget icon
- `tools/build_esp.py`: rebuilds `data/Raven.esp`
- `tools/model/`: turns the Forgotten Death source model into game files. `pbr_build.py` keeps one bottle,
  voxel-remeshes and decimates it to 12k triangles and bakes its maps; `pbr_export.py` writes the NIF and BC7
  textures, either for the default shader (`vanilla`, 2K, in `data/`), for Community Shaders True PBR (`pbr`, 4K)
  or for Dynamic Bottle Liquids SE (`dbl` over the default, `dbl-pbr` over the 4K PBR version). Each mode also writes the
  hand-held copy that [Ultimate Animated Potions NG](https://www.nexusmods.com/skyrimspecialedition/mods/97674) shows while drinking (`meshes/AnimObjects/`)
- `optional/Forgotten Death 4K PBR/`: the optional 4K True PBR version (needs Community Shaders). Install it below
  Raven in MO2 so its mesh wins. Shipped as its own Actions artifact.
- `optional/Forgotten Death - Dynamic Bottle Liquids patch/`: for [Dynamic Bottle Liquids SE](https://www.nexusmods.com/skyrimspecialedition/mods/199666).
  The baked glass is replaced by a glass shell that DBL fills with moving liquid, and a DBL profile layer goes in
  `SKSE/Plugins/DynamicBottleLiquidsSE/profiles.d/`. Install it below Raven. Shipped as its own Actions artifact.
- `optional/Forgotten Death 4K PBR - Dynamic Bottle Liquids patch/`: the same patch for the 4K PBR version (`dbl-pbr`):
  install it below the 4K PBR version, in place of the patch above.
- Logs: `Documents/My Games/Skyrim Special Edition/SKSE/Raven.log`

## AI disclosure
Raven's code (the SKSE plugin, Papyrus scripts, the ESP builder and the build pipeline) is written
with the help of an LLM, Claude (Anthropic), under the direction of the author, who designs the
features, reviews the changes and tests them in game.

The Forgotten Death model (default, optional 4K PBR and the Dynamic Bottle Liquids patch) is derived from a model generated with an AI
3D-modeling tool and converted to game files by scripts written with Claude.

## License
GPL-3.0. See `LICENSE.md`.
