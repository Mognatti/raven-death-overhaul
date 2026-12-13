# Raven - A Death Overhaul

Skyrim SE/AE (SKSE) mod that replaces death with a downed state. When your health hits zero a
menu opens (the game keeps running) where you choose how to get back up: spend a Forgotten Death,
respawn at a safe place, or respawn where you fell and pay the price.

Status: **phase 2** (downed state, downed menu with timer, respawn at last bed / last location /
last inn / where you fell, followers who win the fight or run to get you up, Raven's Toll,
settings and debug log in SKSE Menu Framework).

## Requirements
- SKSE64, Address Library for SKSE Plugins
- SKSE Menu Framework 3 (settings menu)
- Recommended: Prisma UI (draws the full-screen downed screen; without it a simple window is used)
- Optional: Survival Mode Improved (needs reset on respawn), Blade and Blunt (injuries cleared on respawn),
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
- Logs: `Documents/My Games/Skyrim Special Edition/SKSE/Raven.log`

## AI disclosure
Raven's code (the SKSE plugin, Papyrus scripts, the ESP builder and the build pipeline) is written
with the help of an LLM, Claude (Anthropic), under the direction of the author, who designs the
features, reviews the changes and tests them in game. Commits made this way carry a
`Co-Authored-By: Claude` line.

## License
GPL-3.0. See `LICENSE.md`.
