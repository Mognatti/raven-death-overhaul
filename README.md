# Raven - A Death Overhaul

Skyrim SE/AE (SKSE) mod that replaces death with a downed state. When your health hits zero a
menu opens (the game keeps running) where you choose how to get back up: spend a Forgotten Death,
respawn at a safe place, or respawn where you fell and pay the price.

Status: **phase 4** (downed state, downed menu with timer, respawn at last bed / last location /
last inn / where you fell / a checkpoint you set, followers who win the fight or run to get you up, Forgotten Death,
Raven's Toll, pay the price, backpack, Shaken and Vengeance, respawn widget and notifications, settings and
debug log in SKSE Menu Framework).

## Forgotten Death and Raven's Toll
- **Forgotten Death**: while you are down, the downed menu spends one to get you back up. Drunk while
  standing, it eases the Toll by 1 and does nothing else, or only works when down (menu option).
  Recipe: 1 Charred Skeever Hide, 1 Mudcrab Chitin and 1 Hawk Feathers, at a cooking pot, or in
  Campfire's survival crafting with the Campfire patch.
  It also turns up on dead draugr (from any mod), necromancers and conjurers (5%), in draugr boss chests
  (25%) and in the stock of shady merchants (50% per restock): Babette, Grave Concoctions, The Hag's Cure,
  Falion, the orc wise women, Atub and the Khajiit caravans. Recipe, count and chances are on the menu's Loot page (0: off).
- **Raven's Toll**: each get-up with help (a Forgotten Death, or followers) adds 1. At the limit
  (3 by default) only respawning is left. Respawning resets it, and it eases by 1 for every few hours
  of sleep or of game time (your choice in the menu). A no-limit option is off by default.
- **Followers**: the nearest ones run to you. Getting you up takes 5 seconds (menu); a hit stops it,
  and they fight that enemy before trying again.
- **Enemies heal**: when you get up or respawn, enemies fighting you heal a share of their maximum Health
  (0 to 100%, off by default).
- **Wounds**: the Toll weighs on you like an injury: a minor wound (-10% maximum Health), a major one
  (-25%) and a critical one at the limit (-50%). They heal as the Toll eases: rest, an offering to a
  temple priest, or a Forgotten Death drunk while standing (one step down).

## Respawn destinations
- **Last bed**, **last inn**: where you last slept, and the last inn you walked into.
- **Last location**: where you stood before entering the place you are in now, such as the door of a
  dungeon or the edge of a town. A new place counts after 5 seconds in it. Fast travel or carriage saves
  the arrival point.
- **Checkpoint**: use a **Raven Retreat** (an unlit campfire; 1 Firewood, 1 Hagraven Feathers and 1 Charcoal at a
  cooking pot, or Campfire crafting with its patch; found like Forgotten Death; recipe and chances on the Loot page) or press the checkpoint key (unbound by default) to mark where you stand. The key uses up
  a Raven Retreat too, unless free checkpoints are on in the menu. Not while in combat or on a horse.
  **Raven's Fire**, a green fire, marks the spot (you kneel to lay it; off in the menu). The key does nothing in
  menus or while typing. With Campfire, resting at a fire (sitting or waiting; not a bed, workbench or task like digging) also sets it, free, with no Raven's Fire on top.
  A tracked Misc objective shows it on the map (or untracked in the journal, or off, in the menu); with CoMAP, also a campfire icon.
- **Raven's Fire**: activate it to **rest** (fills Health, Magicka and Stamina, clears injuries and needs with
  those patches; once per checkpoint, then the flame burns low) or **ease the Toll** to 0. Costs in the menu: rest
  is free, a Raven Retreat (default), gold or a dragon soul; the Toll costs the temple's price in gold (default) or
  a dragon soul. Not in combat. **Level up** there when a level is due, without sleeping (also in Survival Mode). With Campfire you can also **cook** there and it counts as a Campfire fire; with
  Survival Mode Improved it warms you.
- Respawn choices: **Last bed** (bed or Raven Retreat), **Checkpoint** (fire or Raven Retreat) and
  **Checkpoint or last bed** (any of them); the newest wins.

## On screen
- **Respawn widget** (Prisma UI): where you would respawn now and its place. Left or right side, position, size and
  opacity in the menu's HUD page. Hidden in menus, loading screens, the SKSE menu and tools that freeze time (IED with
  "Freeze time" on, photo modes).
- **Notifications**: short messages for getting up, the Toll, saved places, debt, Vengeance and timed effects, each
  one switchable. With Prisma UI, their position, size and opacity are in the menu.

## Pay the price, backpack, Shaken and Vengeance
- **Respawn here and pay the price**: offered when a Forgotten Death cannot get you up (none left,
  Toll at its limit or a debt). You get up where you fell; your level x 50 gold becomes a debt and
  your maximum Health drops by 10% until the whole debt is paid. The debt adds up, the Health loss
  does not, and sleep or time never remove it. It still adds 1 to the Toll, even at the limit. A
  debt also keeps Forgotten Deaths from getting you up.
- **Paying**: in the menu (Pay the price > Pay debt, as much as you carry) or to a temple priest
  ("I want to pay the Raven's price", the whole debt). Priests in temples (LocTypeTemple, Priest
  class or JobPriestFaction) also ease the Toll to 0 for an offering: Toll x level x 25 gold. The priest asks for an offering and a notification shows
  the price; the player answers "Here is the gold." or "Not now." (fixed lines, so player voice mods voice them once).
  The lines have no voice; Fuz Ro D-oh shows them for the right time.
- **Backpack**: on a respawn, a glowing satchel stays where you fell with 20% of each stack you carry and 50%
  of your gold, marked by a Misc objective until you take something from it. Worn items stay unless you turn
  them on; quest items always stay. Percentages, item kinds and favorites are in the menu's Death page.
  Dying again before you empty it loses the old one.
- **Shaken**: every time you get back up, 25 less Stamina and 20% slower Stamina regeneration for
  24 h.
- **Timers**: Shaken and Vengeance are abilities, so the game's Active Effects list shows no time left.
  The menu's Death page shows a countdown, and Raven can remind you every few game hours.
- **Vengeance**: kill the enemy who killed you to get 25 more Health and Stamina for 24 h and its
  level x 10 gold. A tracked Misc objective points at them. Only a death counts (respawn or pay the
  price), not getting up with a Forgotten Death or a follower; the menu can make every fall count.
  If the enemy is gone (despawned or disabled), the objective ends and leaves the journal.
  The one to blame is the enemy who hit you in the last 3 seconds before you fell (set in the menu);
  with no hit that recent, no one is. A new death moves the marker to the new culprit, and an accident
  (a fall, a trap) clears it.

All numbers and switches are in the menu. Its Cheats page shows what your satchel holds and can give it back, clear
the Toll, forgive the debt, remove Shaken, give Vengeance, a Forgotten Death or a Raven Retreat, for testing or for anyone who wants it.

## Requirements
- SKSE64, Address Library for SKSE Plugins
- SKSE Menu Framework 3 (settings menu)
- Recommended: Prisma UI (draws the downed screen and the respawn HUD; without it a simple window is used)

## Install
Download the `Raven - A Death Overhaul` artifact from the latest successful Actions run and install it in MO2.
The FOMOD asks for the patches. Patches marked ⚠ are for DLL-only mods: tick them by
hand. Enable `Raven.esp`, plus `Raven - Campfire.esp` and `Raven - CoMAP.esp` if installed (after `Raven.esp`).

## Compatibility
Raven works alone. FOMOD patches:
- **[Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549)**: keeps its injuries working and clears them on respawn.
- **[Survival Mode Improved](https://www.nexusmods.com/skyrimspecialedition/mods/78244)** (and Starfrost): resets hunger, cold and fatigue on respawn; Raven's Fire warms you.
- **[Campfire](https://www.nexusmods.com/skyrimspecialedition/mods/667)**: Forgotten Death and Raven Retreat recipes in its crafting; sitting or waiting at any fire (not in a bed) sets your checkpoint; cooking at Raven's Fire, which counts as a Campfire fire.
- **[CoMAP](https://www.nexusmods.com/skyrimspecialedition/mods/56123)**: the checkpoint on the world map with its campfire icon (Skyrim's own map, not interiors or Solstheim).
- **[SVG and PNG Icon Injector](https://www.nexusmods.com/skyrimspecialedition/mods/196710)**: a campfire icon for Raven Retreat in the inventory.
- **[My Precious...es](https://www.nexusmods.com/skyrimspecialedition/mods/180015)**: all rings count as worn when you fall (it can't tell Raven which are worn).
- **[Dynamic Bottle Liquids SE](https://www.nexusmods.com/skyrimspecialedition/mods/199666)**: moving liquid with glowing green streaks in the Raven vial.
- **[Ultimate Animated Potions NG](https://www.nexusmods.com/skyrimspecialedition/mods/97674)**: the bottle in your hand while drinking.
- **Needs Widget AIO 3**: shows Raven's Toll on the HUD (icon included, no patch).

Not compatible with other death, defeat or bleedout overhauls.

## Layout
- `src/`, `include/`: the SKSE plugin (C++23, CommonLibSSE-NG), in layers:
  `core/` rules with no engine access (unit tested in `tests/`), `game/` engine access, `ui/` menus and
  notifications, `app/` the fall flow, `papyrus/` the RavenNative bindings, `common/` log and settings,
  `vendor/` third-party API headers
- `data/`: files that ship in the mod (`Raven.esp`, scripts and their sources)
- `data/PrismaUI/views/Raven/`: the downed screen, notifications and respawn HUD (HTML, CSS and JS) shown through Prisma UI
- `data/SKSE/Plugins/NeedsWidget/Icons/`: Raven's Toll icon for Needs Widget AIO (reads the `RavenToll` and
  `RavenTollLimit` globals in `Raven.esp`); its raven picture is in `data/Interface/NeedsWidget/icons/`
- `art/`, `tools/svg2nwswf.py`: source art and the script that turns it into the Needs Widget icon
- `tools/build_esp.py`: rebuilds `data/Raven.esp`
- `tools/model/vial_build.py`: builds the Raven vial (the default model, in `data/`) from the game's own
  `PoisonParalyze04.nif`, the feather of `PoisonDamageHealth05.nif` and the `PoisonBottle` textures: label and
  feather repainted, the glass split into an alpha-blended shape, a liquid shape added inside, and its hand-held
  copy for Ultimate Animated Potions NG ([UAP NG](https://www.nexusmods.com/skyrimspecialedition/mods/97674), `meshes/AnimObjects/`).
  With `--dbl` it also writes the [Dynamic Bottle Liquids SE](https://www.nexusmods.com/skyrimspecialedition/mods/199666) patch:
  no painted liquid, the glass named after a DBL profile, and that profile in `SKSE/Plugins/DynamicBottleLiquidsSE/profiles.d/`.
  The glass gets its own texture, `vial_dbl.dds`, whose lower right quarter is the liquid's pattern (`liquid_texture_rect`).
  It prints the OBND that `tools/build_esp.py` uses
- `tools/model/anim_object.py`: NIF reading and writing shared with `vial_build.py`, and making a hand-held copy from a game mesh
- `fomod/`: the installer. The build packs the plugin and `data/` as `core`, and the `optional/` folders as
  `dbl` (the vial's DBL patch) and the other patches. The `meshes/AnimObjects/` of
  `core` and `dbl` move to their own `uap*` folders, installed only with the Ultimate Animated Potions NG patch
- Logs: `Documents/My Games/Skyrim Special Edition/SKSE/Raven.log`

## AI disclosure
Raven's code (the SKSE plugin, Papyrus scripts, the ESP builder and the build pipeline) is written
with the help of an LLM, Claude (Anthropic), under the direction of the author, who designs the
features, reviews the changes and tests them in game.

The Raven vial is the game's own meshes and textures, edited by a script written with Claude.

## Credits
- The Raven vial is made from Skyrim's own meshes and textures (Bethesda Game Studios).
- The DBL patch's cavity (rings and section of the vial's glass) comes from the PoisonParalyze04 profile of
  [Dynamic Bottle Liquids SE](https://www.nexusmods.com/skyrimspecialedition/mods/199666) (GPL-3).

## License
GPL-3.0. See `LICENSE.md`.
