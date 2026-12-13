Scriptname RavenPlayerAlias extends ReferenceAlias
{Raven - A Death Overhaul. Downed state and respawn. Lives on the essential PlayerRef alias of RavenQuest.}

Keyword Property LocTypeInn Auto
Static Property XMarker Auto

; 0 = last bed, 1 = last location, 2 = last inn, 3 = where you fell
ObjectReference[] Markers
Bool[] HasMarker
Bool bDowned = False
Bool bSettingUp = False
Float fHealRateTaken = 0.0
Float fCombatRegenTaken = 0.0
Int iTick = 0

Event OnInit()
	Setup()
EndEvent

Event OnPlayerLoadGame()
	bSettingUp = False  ; never carried over from a save
	Setup()
EndEvent

Function Setup()
	Actor player = Game.GetPlayer()
	If bSettingUp
		Return  ; OnInit and OnPlayerLoadGame can arrive together on the first load
	EndIf
	bSettingUp = True
	If Markers.Length != 4
		ObjectReference[] newMarkers = new ObjectReference[4]
		Markers = newMarkers
	EndIf
	If HasMarker.Length != 4
		Bool[] newFlags = new Bool[4]
		HasMarker = newFlags
	EndIf
	Int i = 0
	While i < 4
		If !Markers[i]
			Markers[i] = player.PlaceAtMe(XMarker, 1, True, False)
		EndIf
		i += 1
	EndWhile
	If bDowned && !player.IsBleedingOut()
		RavenNative.Log("Loaded a save with a stale downed state; cleaning up", 2)
		ExitDowned(False)
	EndIf
	RegisterForSleep()
	RegisterForSingleUpdate(2.0)
	UpdateLabels()
	bSettingUp = False
	RavenNative.Log("Setup done", 1)
EndFunction

Event OnSleepStart(Float afSleepStartTime, Float afDesiredSleepEndTime)
	Markers[0].MoveTo(Game.GetPlayer())
	HasMarker[0] = True
	UpdateLabel(0)
	RavenNative.Log("Saved last bed: " + LabelFor(0), 1)
EndEvent

Event OnLocationChange(Location akOldLoc, Location akNewLoc)
	If akNewLoc && LocTypeInn && akNewLoc.HasKeyword(LocTypeInn)
		Markers[2].MoveTo(Game.GetPlayer())
		HasMarker[2] = True
		UpdateLabel(2)
		RavenNative.Log("Saved last inn: " + LabelFor(2), 1)
	EndIf
EndEvent

Event OnUpdate()
	Actor player = Game.GetPlayer()
	Int request = RavenNative.ConsumeDebugRequest()
	If request == 1
		RavenNative.Log("Debug: simulating a fall", 1)
		player.DamageActorValue("Health", player.GetActorValue("Health") + 10.0)
	ElseIf request == 2
		Int i = 0
		While i < 4
			HasMarker[i] = False
			i += 1
		EndWhile
		UpdateLabels()
		RavenNative.Log("Debug: saved destinations cleared", 1)
	EndIf

	iTick += 1
	Int every = (RavenNative.GetFloat("fSafeSpotInterval") / 2.0) as Int
	If every < 1
		every = 1
	EndIf
	If iTick >= every
		iTick = 0
		If !bDowned && !player.IsInCombat() && !player.IsBleedingOut() && !player.IsDead() && !player.IsOnMount() && player.Is3DLoaded()
			Markers[1].MoveTo(player)
			HasMarker[1] = True
			UpdateLabel(1)
		EndIf
	EndIf
	RegisterForSingleUpdate(2.0)
EndEvent

Event OnEnterBleedout()
	If bDowned
		Return
	EndIf
	If !RavenNative.GetBool("bEnabled")
		RavenNative.Log("Bleedout ignored: Raven is disabled in the menu", 1)
		Return
	EndIf
	bDowned = True
	Actor player = Game.GetPlayer()

	Markers[3].MoveTo(player)
	HasMarker[3] = True
	UpdateLabel(3)

	player.SetNoBleedoutRecovery(True)
	player.SetGhost(True)
	fHealRateTaken = player.GetActorValue("HealRateMult")
	player.DamageActorValue("HealRateMult", fHealRateTaken)
	fCombatRegenTaken = player.GetActorValue("CombatHealthRegenMult")
	player.DamageActorValue("CombatHealthRegenMult", fCombatRegenTaken)
	RavenNative.Log("Player downed at " + LabelFor(3), 1)

	Int dest = PickDestination()
	String respawnLabel = "Where you fell"
	If dest >= 0
		respawnLabel = LabelFor(dest)
	EndIf
	RavenNative.ShowDownedMenu(0, False, respawnLabel, False, "")

	Int choice = -1
	While choice < 0 && bDowned
		Utility.Wait(0.2)
		choice = RavenNative.PollDownedChoice()
		If choice < 0 && !player.IsBleedingOut() && !player.IsDead()
			RavenNative.Log("Player left bleedout without a choice; cleaning up", 2)
			choice = 99
		EndIf
	EndWhile
	RavenNative.HideDownedMenu()

	If choice == 1 || choice == 2
		If choice == 2
			RavenNative.Log("Timer ran out; respawning", 1)
		Else
			RavenNative.Log("Chose Respawn", 1)
		EndIf
		DoRespawn(dest)
	ElseIf choice == 99
		ExitDowned(False)
		RavenNative.Notify("You got back up", "")
	Else
		RavenNative.Log("Choice " + choice + " is not available yet in this version; respawning", 2)
		DoRespawn(dest)
	EndIf
EndEvent

Int Function PickDestination()
	Int primary = RavenNative.GetInt("iRespawnDestination")
	If primary == 3 && !RavenNative.GetBool("bAllowRespawnWhereFell")
		primary = 0
	EndIf
	If primary >= 0 && primary < 4 && HasMarker[primary]
		Return primary
	EndIf
	If HasMarker[0]
		Return 0
	ElseIf HasMarker[2]
		Return 2
	ElseIf HasMarker[1]
		Return 1
	EndIf
	Return 3
EndFunction

Function DoRespawn(Int aiDest)
	Actor player = Game.GetPlayer()
	ImageSpaceModifier fadeIn = Game.GetFormFromFile(0x000F756D, "Skyrim.esm") as ImageSpaceModifier
	ImageSpaceModifier fadeHold = Game.GetFormFromFile(0x000F756E, "Skyrim.esm") as ImageSpaceModifier
	ImageSpaceModifier fadeBack = Game.GetFormFromFile(0x000F756F, "Skyrim.esm") as ImageSpaceModifier
	If fadeIn
		fadeIn.Apply()
		Utility.Wait(1.5)
		fadeIn.PopTo(fadeHold)
	EndIf

	player.StopCombat()
	player.StopCombatAlarm()
	; Health first: the engine refuses to move a player who is still at 0 health ("dead").
	ExitDowned(True)
	Int waited = 0
	While player.IsBleedingOut() && waited < 15
		Utility.Wait(0.2)
		waited += 1
	EndWhile
	If aiDest >= 0 && aiDest < 3
		player.MoveTo(Markers[aiDest])
	EndIf

	If RavenNative.GetBool("bRestoreNeeds")
		SurvivalModeImprovedApi.RestoreHungerLevel(100000.0)
		SurvivalModeImprovedApi.RestoreColdLevel(100000.0)
		SurvivalModeImprovedApi.RestoreExhaustionLevel(100000.0)
		RavenNative.Log("Needs restored (Survival Mode Improved)", 0)
	EndIf
	If RavenNative.GetBool("bClearInjuries")
		ClearInjuries(player)
	EndIf

	Utility.Wait(1.0)
	If fadeHold
		fadeHold.PopTo(fadeBack)
	EndIf
	RavenNative.Log("Respawned at " + LabelFor(aiDest), 1)
	RavenNative.Notify("The Raven carried you back", LabelFor(aiDest))
EndFunction

Function ClearInjuries(Actor akPlayer)
	Int[] ids = new Int[3]
	ids[0] = 0x84A
	ids[1] = 0x84B
	ids[2] = 0x84D
	Int i = 0
	Int removed = 0
	While i < 3
		Spell injury = Game.GetFormFromFile(ids[i], "BladeAndBlunt.esp") as Spell
		If injury && akPlayer.HasSpell(injury)
			akPlayer.RemoveSpell(injury)
			removed += 1
		EndIf
		i += 1
	EndWhile
	RavenNative.Log("Blade and Blunt injuries removed: " + removed, 1)
EndFunction

Function ExitDowned(Bool abFullRestore)
	Actor player = Game.GetPlayer()
	player.RestoreActorValue("HealRateMult", fHealRateTaken)
	player.RestoreActorValue("CombatHealthRegenMult", fCombatRegenTaken)
	fHealRateTaken = 0.0
	fCombatRegenTaken = 0.0
	If abFullRestore
		player.RestoreActorValue("Health", 100000.0)
		player.RestoreActorValue("Magicka", 100000.0)
		player.RestoreActorValue("Stamina", 100000.0)
	EndIf
	player.SetNoBleedoutRecovery(False)
	player.SetGhost(False)
	bDowned = False
EndFunction

String Function LabelFor(Int aiIndex)
	If aiIndex < 0 || aiIndex > 3
		Return "Where you fell"
	EndIf
	String prefix = "Where you fell"
	If aiIndex == 0
		prefix = "Last bed"
	ElseIf aiIndex == 1
		prefix = "Last location"
	ElseIf aiIndex == 2
		prefix = "Last inn"
	EndIf
	ObjectReference marker = Markers[aiIndex]
	String place = ""
	If marker
		Location loc = marker.GetCurrentLocation()
		If loc
			place = loc.GetName()
		EndIf
		If place == ""
			Cell parentCell = marker.GetParentCell()
			If parentCell
				place = parentCell.GetName()
			EndIf
		EndIf
	EndIf
	If place == ""
		place = "the wilds"
	EndIf
	Return prefix + ": " + place
EndFunction

Function UpdateLabel(Int aiIndex)
	If HasMarker[aiIndex]
		RavenNative.SetDestinationLabel(aiIndex, LabelFor(aiIndex))
	Else
		RavenNative.SetDestinationLabel(aiIndex, "")
	EndIf
EndFunction

Function UpdateLabels()
	Int i = 0
	While i < 4
		UpdateLabel(i)
		i += 1
	EndWhile
EndFunction
