Scriptname RavenNative Hidden
{Native functions provided by Raven.dll (SKSE plugin).}

; Log levels: 0 debug, 1 info, 2 warning, 3 error
Function Log(String asMessage, Int aiLevel = 1) global native

Bool Function GetBool(String asKey) global native
Float Function GetFloat(String asKey) global native
Int Function GetInt(String asKey) global native

; Opens the downed menu (does not pause the game). The timer is handled by the plugin.
Function ShowDownedMenu(Int aiForgottenDeaths, Bool abCanUseForgottenDeath, String asRespawnLabel, Bool abShowPayPrice, String asPayLabel) global native
Function HideDownedMenu() global native

; -1 = nothing yet, 0 = Use Forgotten Death, 1 = Respawn, 2 = timer ran out, 3 = Respawn here and pay the price
Int Function PollDownedChoice() global native

; Shows a notification (Prisma UI toast, or the vanilla corner message without Prisma UI).
; asTitle is the big line, asText the small line under it. Either can be empty.
Function Notify(String asTitle, String asText = "") global native

; Saved respawn destinations shown in the SKSE menu (0 bed, 1 last location, 2 inn, 3 where you fell)
Function SetDestinationLabel(Int aiIndex, String asLabel) global native

; Requests made from the SKSE menu debug page: 0 none, 1 simulate a fall, 2 clear saved destinations
Int Function ConsumeDebugRequest() global native

; Nearest player teammates that can run over (NPCs, alive, not bleeding out, not summons), nearest first.
Actor[] Function FindRescuers(Float afMaxDistance, Int aiMaxCount) global native

; True when a teammate is still standing within afRadius and no hostile actor there is in combat.
Bool Function IsFightOver(Float afRadius) global native
