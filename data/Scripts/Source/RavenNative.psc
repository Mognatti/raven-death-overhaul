Scriptname RavenNative Hidden
{Native functions provided by Raven.dll (SKSE plugin).}

Function Log(String asMessage, Int aiLevel = 1) global native
{aiLevel: 0 debug, 1 info, 2 warning, 3 error.}

Bool Function GetBool(String asKey) global native
Float Function GetFloat(String asKey) global native
Int Function GetInt(String asKey) global native

Function OpenDownedMenu() global native
{Opens the downed menu with the current offer (Forgotten Death, respawn destination, pay the price), without pausing. The plugin runs the timer. Already open: only refreshes it.}
Function HideDownedMenu() global native

Int Function PollDownedChoice() global native
{kChoiceNone (-1) while there is none, else kChoiceForgottenDeath, kChoiceRespawn, kChoiceTimerExpired or kChoicePayThePrice.}

Int Function PickDestination() global native
{The destination a respawn goes to now: the preferred one when known, else checkpoint, bed, inn, location, else where you fell.}

Int Function PriceInGold() global native
{Gold "Respawn here and pay the price" adds to the debt: player level x fPriceGoldPerLevel.}

Bool Function CanBeHelped() global native
{True while the Toll is under its limit (or there is no limit), so followers and items can get the player up.}

String Function DestinationName(Int aiIndex) global native
{"Last bed", "Last location", "Last inn", "Where you fell" or "Checkpoint".}

String Function PlaceName(ObjectReference akRef) global native
{The location akRef is in, else its cell's name, else "the wilds".}

Function Notify(String asTitle, String asText = "", String asKind = "") global native
{Prisma UI toast, or the vanilla corner message without Prisma UI. asText may be empty. asKind (getup, respawn, toll, saved0..saved4, debt, vengeance, effects, checkpoint) lets the Notifications settings filter it; messages wait while the sleep or level up menu is open.}

Function SetDestinationLabel(Int aiIndex, String asLabel) global native
{aiIndex: 0 last bed, 1 last location, 2 last inn, 3 where you fell, 4 checkpoint.}

Function SetLatestRest(Int aiIndex) global native
{0 (last bed) or 4 (checkpoint): whichever was saved last. "Checkpoint or last bed" (iRespawnDestination 5) respawns there.}

Int Function ConsumeDebugRequest() global native
{The pending request from the settings menu (kRequest* in RavenPlayerAlias), 0 for none.}

Actor[] Function FindRescuers(Float afMaxDistance, Int aiMaxCount) global native
{Teammates able to help (standing NPCs, not summons), nearest first.}

Bool Function IsFightOver(Float afRadius) global native
{True when a teammate is standing and no hostile within afRadius is in combat.}

Function WatchRescuers(Actor[] akRescuers) global native
{Records who hits these followers from now on (TakeRescuerAttacker). An empty array stops it.}

Actor Function TakeRescuerAttacker(Actor akRescuer) global native
{Who last hit akRescuer since the previous call, or None. The player and teammates do not count.}

Function ShowRescueProgress(String asName, Float afProgress) global native
{Shows "<name> is getting you up..." with a bar at afProgress (0 to 1) on the downed screen. Negative hides it.}

Function EndBleedoutCamera() global native
{After getting up: stops the bleedout camera's heartbeat and leaves that camera if the game kept it.}

Function RefreshHands() global native
{Unequips and re-equips the weapons in the player's hands, so they work again after getting up.}

Int Function FillBackpack(ObjectReference akBackpack) global native
{Moves fBackpackItemPercent % of the items the player may lose into akBackpack, plus fBackpackGoldPercent % of the gold. Returns how many kinds of items moved.}

Int Function CountItems(ObjectReference akContainer) global native
{Items in akContainer, all kinds added up.}

Bool Function IsMenuOpen(String asMenu) global native
{True while the named menu (ContainerMenu, InventoryMenu...) is open.}

Float Function GetMaxHealth(Actor akActor) global native
{Maximum Health with every bonus (level ups, race, fortify effects, debuffs), also while at 0 or below.}

Int Function HealFoes(Float afPercent) global native
{Heals every nearby enemy in combat with the player by afPercent of its maximum Health. Returns how many.}

Bool Function IsFirstPerson() global native
{Whether the camera is in first person.}

Function SheatheWeapon(Actor akActor) global native
{Puts away akActor's weapons or spells, if drawn.}

Function CleanStrayFires(ObjectReference akCheckpoint) global native
{Removes pieces of Raven's Fire left in the loaded cells by an older checkpoint, keeping those next to akCheckpoint (all of them when None).}

Bool Function CanLevelUp() global native
{Whether the player has enough experience for a new level.}

Function OpenLevelUp() global native
{Opens the skills menu with Survival Mode's sleep rule lifted until it closes, so the player can level up there.}

Function SetBackpack(ObjectReference akBackpack) global native
{Tells the plugin which satchel holds the items left on the last respawn (None when there is none), for the cheats menu.}

Bool Function HasPatch(String asId) global native
{True when the FOMOD patch asId (smi, bnb) is installed and the mod it patches is loaded.}

Bool Function IsPluginLoaded(String asPlugin) global native
{True when the plugin (esp, esm or esl) is loaded.}

Function TrackEffect(String asName, Float afUntil) global native
{Tells the plugin when a timed ability (Shaken, Vengeance) ends, in game days as Utility.GetCurrentGameTime gives them, for the countdown in the menu and the reminders. 0 forgets it.}

Function TickEffects() global native
{Sends the reminders that are due (fEffectNotifyEvery) and the "wore off" messages. Call it before taking expired abilities away.}
