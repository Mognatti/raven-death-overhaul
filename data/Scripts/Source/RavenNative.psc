Scriptname RavenNative Hidden
{Native functions provided by Raven.dll (SKSE plugin).}

Function Log(String asMessage, Int aiLevel = 1) global native
{aiLevel: 0 debug, 1 info, 2 warning, 3 error.}

Bool Function GetBool(String asKey) global native
Float Function GetFloat(String asKey) global native
Int Function GetInt(String asKey) global native

Function ShowDownedMenu(Int aiForgottenDeaths, Bool abCanUseForgottenDeath, String asRespawnLabel, Bool abShowPayPrice, String asPayLabel) global native
{Opens the downed menu without pausing the game. The plugin runs the timer.}
Function HideDownedMenu() global native

Int Function PollDownedChoice() global native
{-1 nothing yet, 0 Use Forgotten Death, 1 Respawn, 2 timer ran out, 3 Respawn here and pay the price.}

Function Notify(String asTitle, String asText = "", String asKind = "") global native
{Prisma UI toast, or the vanilla corner message without Prisma UI. asText may be empty. asKind (getup, respawn, toll, saved0..saved4, debt, vengeance, effects, checkpoint) lets the Notifications settings filter it; messages wait while the sleep or level up menu is open.}

Function SetDestinationLabel(Int aiIndex, String asLabel) global native
{aiIndex: 0 last bed, 1 last location, 2 last inn, 3 where you fell, 4 checkpoint.}

Int Function ConsumeDebugRequest() global native
{Request from the debug page: 0 none, 1 simulate a fall, 2 clear saved destinations.}

Actor[] Function FindRescuers(Float afMaxDistance, Int aiMaxCount) global native
{Teammates able to help (standing NPCs, not summons), nearest first.}

Bool Function IsFightOver(Float afRadius) global native
{True when a teammate is standing and no hostile within afRadius is in combat.}

Function EndBleedoutCamera() global native
{After getting up: stops the bleedout camera's heartbeat and leaves that camera if the game kept it.}

Function RefreshHands() global native
{Unequips and re-equips the weapons in the player's hands. This prevents a issue when the player gets up and can't use the current equipped weapons.}

Int Function FillBackpack(ObjectReference akBackpack, Float afGoldPercent) global native
{Moves the player's items that are not worn, not quest items and playable into akBackpack, plus afGoldPercent % of the gold. Returns how many kinds of items moved.}

Int Function CountItems(ObjectReference akContainer) global native
{Items in akContainer, all kinds added up.}

Bool Function IsMenuOpen(String asMenu) global native
{True while the named menu (ContainerMenu, InventoryMenu...) is open.}

Float Function GetMaxHealth(Actor akActor) global native
{Maximum Health with every bonus (level ups, race, fortify effects, debuffs), also while at 0 or below.}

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
