# Raven - A Death Overhaul

Skyrim SE/AE (SKSE) mod that replaces death with a downed state. When your health hits zero a
menu opens (the game keeps running) where you choose how to get back up: spend a Forgotten Death,
respawn at a safe place, or respawn where you fell and pay the price.

Status: **phase 4** (downed state, downed menu with timer, respawn at last bed / last location /
last inn / where you fell / a checkpoint you set, followers who win the fight or run to get you up, Forgotten Death,
Raven's Toll, pay the price, backpack, Shaken and Vengeance, settings and debug log in SKSE Menu
Framework).

## Forgotten Death and Raven's Toll
- **Forgotten Death**: while you are down, the downed menu spends one to get you back up. Drunk while
  standing, it eases the Toll by 1 and does nothing else. Recipe: 1 Charred Skeever Hide, 1 Mudcrab
  Chitin and 1 Hawk Feathers, at a cooking pot, or in Campfire's survival crafting with the Campfire patch.
  It also turns up on dead draugr, necromancers and conjurers (5%), in draugr boss chests (25%) and in
  the stock of shady merchants (50% per restock): Babette, Grave Concoctions, The Hag's Cure, Falion,
  the orc wise women, Atub and the Khajiit caravans. All three chances are in the menu (0 turns one off).
- **Raven's Toll**: each get-up with help (a Forgotten Death, or followers) adds 1. At the limit
  (3 by default) only respawning is left. Respawning resets it, and it eases by 1 for every few hours
  of sleep or of game time (your choice in the menu). A no-limit option is off by default.
- **Wounds**: the Toll weighs on you like an injury: a minor wound (-10% maximum Health), a major one
  (-25%) and a critical one at the limit (-50%). They heal as the Toll eases: rest, an offering to a
  temple priest, or a Forgotten Death drunk while standing (one step down).

## Respawn destinations
- **Last bed**, **last inn**: where you last slept, and the last inn you walked into.
- **Last location**: where you stood before entering the place you are in now, such as the door of a
  dungeon or the edge of a town. Arriving somewhere by fast travel or carriage saves the arrival point.
- **Checkpoint**: use a **Raven Retreat** (a hagraven feather; 1 Hagraven Feathers and 1 Charcoal at a
  cooking pot) or press the checkpoint key (unbound by default) to mark where you stand. The key uses up
  a Raven Retreat too, unless free checkpoints are on in the menu. Not while in combat or on a horse.

## Pay the price, backpack, Shaken and Vengeance
- **Respawn here and pay the price**: offered when a Forgotten Death cannot get you up (none left,
  Toll at its limit or a debt). You get up where you fell; your level x 50 gold becomes a debt and
  your maximum Health drops by 10% until the whole debt is paid. The debt adds up, the Health loss
  does not, and sleep or time never remove it. It still adds 1 to the Toll, even at the limit. A
  debt also keeps Forgotten Deaths from getting you up.
- **Paying**: in the menu (Pay the price > Pay debt, as much as you carry) or to a temple priest
  ("I want to pay the Raven's price", the whole debt). Priests in temples (LocTypeTemple, Priest
  class or JobPriestFaction) also ease the Toll to 0 for an offering: Toll x level x 25 gold.
  The lines have no voice; Fuz Ro D-oh shows them for the right time.
- **Backpack**: on a respawn, a larger, glowing satchel stays where you fell with what you are not wearing
  (never quest items) and 50% of your gold, marked by a tracked Misc objective until you take something
  from it. Which kinds of items go in (weapons, armor, potions, ingredients, books, keys...) and whether
  favorites stay with you are set in the menu's Death page. Dying again before you empty it loses the old one.
- **Shaken**: every time you get back up, 25 less Stamina and 20% slower Stamina regeneration for
  24 h.
- **Timers**: Shaken and Vengeance are abilities, so the game's Active Effects list shows no time left.
  The menu's Death page shows a countdown, and Raven can remind you every few game hours.
- **Vengeance**: kill the enemy who killed you to get 25 more Health and Stamina for 24 h and its
  level x 10 gold. A tracked Misc objective points at them. Only a death counts (respawn or pay the
  price), not getting up with a Forgotten Death or a follower; the menu can make every fall count.
  The one to blame is the enemy who hit you in the last 3 seconds before you fell (set in the menu);
  with no hit that recent, no one is. A new death moves the marker to the new culprit, and an accident
  (a fall, a trap) clears it.

All numbers and switches are in the menu. Its Cheats page shows what your satchel holds and can give it back, clear
the Toll, forgive the debt, remove Shaken, give Vengeance, a Forgotten Death or a Raven Retreat, for testing or for anyone who wants it.

## Requirements
- SKSE64, Address Library for SKSE Plugins
- SKSE Menu Framework 3 (settings menu)
- Recommended: Prisma UI (draws the full-screen downed screen; without it a simple window is used)

## Install
Download the `Raven - A Death Overhaul` artifact from the latest successful Actions run and install it in MO2: its
FOMOD asks for the Forgotten Death model (the Raven vial, the default: the game's square poison vial with
see-through glass, green liquid, a black feather and Raven's label; the classic model in 2K, or in 4K True PBR for
Community Shaders or a shader mod with its True PBR, such as Bottled Shaders V2; or a vanilla flask: the game's
dark poison vial) and which patches to add: Blade and Blunt, Survival Mode Improved, Campfire, My Precious...es, Dynamic Bottle Liquids SE and
Ultimate Animated Potions NG. The Blade and Blunt, Survival Mode Improved and Campfire patches are ticked by themselves when
those mods are active (they have plugins). The other three,
marked with ⚠, usually have to be ticked by hand: those mods are only a DLL, and MO2 looks for files other than
plugins only with "allow dependencies on any file" on in Settings > Plugins > Fomod Installer, which is off unless
you changed it. Then enable `Raven.esp` (and `Raven - Campfire.esp` with the
Campfire patch, `Raven - Vanilla Flask.esp` with the vanilla flask, both after `Raven.esp`).

## Compatibility
Raven is complete on its own. With the mods below it adapts, through the FOMOD patches:
- **Blade and Blunt**: Raven turns its own wounds off so Blade and Blunt's injuries keep working, and
  clears those injuries when you respawn. The menu can keep both, if you want.
- **Survival Mode Improved** (and Starfrost, which runs on it): hunger, cold and fatigue reset when you respawn.
- **My Precious...es - Multiple Rings SKSE**: every ring stays with you when you fall. My Precious wears rings
  on extra fingers that the game does not count as worn and has no way to ask which ones they are, so Raven keeps
  all rings out of the satchel (spare ones too) instead of taking them off your fingers.
- **Campfire**: the Forgotten Death recipe also shows in its survival crafting, and sitting down at a campfire
  sets your checkpoint for free (a setting on the Respawn page).
- **Dynamic Bottle Liquids SE**: real glass on the classic Forgotten Death, filled with moving liquid. The Raven
  vial needs no patch (it has its own glass and liquid), and neither does the vanilla flask: it uses the game's poison vial mesh, which Dynamic Bottle Liquids SE (and its patches for bottle
  replacers) already fills, so the FOMOD greys this patch out with those two models. Each model's description in the FOMOD
  lists which patches work with it and why the others do not.
- **Ultimate Animated Potions NG**: the bottle in hand while you drink it. It finds that bottle by the model's file
  name, so the vanilla flask gets its own one too (`meshes/AnimObjects/PoisonDamageHealth05.nif`); without it the
  mod would show its generic potion bottle.
- **Needs Widget AIO 3**: shows Raven's Toll on the HUD (the icon file ships with Raven).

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
  textures of the classic model, either for the default shader (`vanilla`, 2K, in `optional/Forgotten Death classic model/`), for Community Shaders True PBR (`pbr`, 4K)
  or for Dynamic Bottle Liquids SE (`dbl` over the default, `dbl-pbr` over the 4K PBR version). Each mode also writes the
  hand-held copy that [Ultimate Animated Potions NG](https://www.nexusmods.com/skyrimspecialedition/mods/97674) shows while drinking (`meshes/AnimObjects/`)
- `tools/model/vial_build.py`: builds the Raven vial (the default model, in `data/`) from the game's own
  `PoisonParalyze04.nif`, the feather of `PoisonDamageHealth05.nif` and the `PoisonBottle` textures: label and
  feather recoloured, the glass split into an alpha-blended shape, a liquid shape added inside, and its hand-held
  copy for Ultimate Animated Potions NG. It prints the OBND that `tools/build_esp.py` uses
- `tools/model/anim_object.py`: makes that hand-held copy from a game mesh (used for the vanilla flask's vial)
- `fomod/`: the installer. The build packs the plugin and `data/` as `core`, and the `optional/` folders as `classic`
  (the classic model), `pbr` (its 4K True PBR version), `vanilla` (the vanilla flask), `dbl` and `dbl-pbr` (the [Dynamic Bottle Liquids SE](https://www.nexusmods.com/skyrimspecialedition/mods/199666)
  patch over each model: the baked glass becomes a glass shell that DBL fills with moving liquid, set up by a profile
  layer in `SKSE/Plugins/DynamicBottleLiquidsSE/profiles.d/`). The `meshes/AnimObjects/` of each one move to their
  own `uap*` folders, installed only with the Ultimate Animated Potions NG patch
- Logs: `Documents/My Games/Skyrim Special Edition/SKSE/Raven.log`

## AI disclosure
Raven's code (the SKSE plugin, Papyrus scripts, the ESP builder and the build pipeline) is written
with the help of an LLM, Claude (Anthropic), under the direction of the author, who designs the
features, reviews the changes and tests them in game.

The classic Forgotten Death model (2K, optional 4K PBR and the Dynamic Bottle Liquids patch) is derived from a model generated with an AI
3D-modeling tool and converted to game files by scripts written with Claude. The Raven vial is the game's own
meshes and textures, edited by a script written with Claude.

## Credits
- The Raven vial is made from Skyrim's own meshes and textures (Bethesda Game Studios).
- The vanilla flask's hand-held vial (Ultimate Animated Potions NG patch) is built from the fixed
  `PoisonDamageHealth05.nif` of [Assorted mesh fixes](https://www.nexusmods.com/skyrimspecialedition/mods/32117)
  by wankingSkeever, whose permissions allow use of its assets with credit.

## License
GPL-3.0. See `LICENSE.md`.
