Scriptname RavenPlayerAlias extends ReferenceAlias
{Raven - A Death Overhaul. Downed state and respawn. Lives on the essential PlayerRef alias of RavenQuest.
Destination indexes (Markers, HasMarker): 0 last bed, 1 last location, 2 last inn, 3 where you fell.}

Keyword Property LocTypeInn Auto
Static Property XMarker Auto
Quest Property RescueQuest Auto
{RavenRescueQuest: 3 aliases with a run-to-the-player package.}
GlobalVariable Property TollGlobal Auto
{RavenToll: get-ups with help since the last respawn.}
GlobalVariable Property TollLimitGlobal Auto
{RavenTollLimit: kept equal to iTollLimit by the plugin.}
Potion Property ForgottenDeath Auto
EffectShader Property ForgottenDeathShader Auto
VisualEffect Property ForgottenDeathArt Auto
Sound Property ForgottenDeathSound Auto
{The Forgotten Death item. Used from the downed menu it gets you up; drunk at any other time it eases the Toll by 1.}
Spell Property ShakenSpell Auto
{RavenShaken: the ability added for fShakenHours of game time after every fall (bShaken).}

ObjectReference[] Markers
Bool[] HasMarker
Bool bDowned = False
Bool bSettingUp = False
Float fHealRateTaken = 0.0
Float fCombatRegenTaken = 0.0
Int iTick = 0
Int iToll = 0
MusicType kDownedMusic = None
Float fSleepStartedAt = 0.0
Float fTollDecayHoursBanked = 0.0
Float fLastDecayCheck = 0.0
Float fShakenUntil = 0.0

Event OnInit()
	Setup()
EndEvent

Event OnPlayerLoadGame()
	bSettingUp = False
	Setup()
EndEvent

Function Setup()
	Actor player = Game.GetPlayer()
	If bSettingUp
		Return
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
	If iToll > 0 && TollGlobal
		TollGlobal.SetValue(iToll)
		iToll = 0
	EndIf
	If TollLimitGlobal
		TollLimitGlobal.SetValue(RavenNative.GetInt("iTollLimit"))
	EndIf
	RegisterForSleep()
	RegisterForSingleUpdate(2.0)
	UpdateLabels()
	bSettingUp = False
	RavenNative.Log("Setup done", 1)
EndFunction

Event OnSleepStart(Float afSleepStartTime, Float afDesiredSleepEndTime)
	fSleepStartedAt = Utility.GetCurrentGameTime()
	Markers[0].MoveTo(Game.GetPlayer())
	HasMarker[0] = True
	UpdateLabel(0)
	RavenNative.Log("Saved last bed: " + LabelFor(0), 1)
	NotifySaved(0)
EndEvent

Event OnSleepStop(Bool abInterrupted)
	If fSleepStartedAt > 0.0 && RavenNative.GetInt("iTollDecayMode") == 1
		EaseTollOverTime((Utility.GetCurrentGameTime() - fSleepStartedAt) * 24.0, "while you slept")
	EndIf
	fSleepStartedAt = 0.0
EndEvent

Event OnObjectEquipped(Form akBaseObject, ObjectReference akReference)
	If akBaseObject && akBaseObject == ForgottenDeath && !bDowned
		Int toll = TollGlobal.GetValueInt()
		If toll <= 0
			Game.GetPlayer().AddItem(ForgottenDeath, 1, True)
			RavenNative.Log("Drank a Forgotten Death with no Toll: given back", 1)
			RavenNative.Notify("The Raven takes nothing", "Your Toll is already clear. The Forgotten Death is kept.")
			Return
		EndIf
		toll -= 1
		TollGlobal.SetValue(toll)
		RavenNative.Log("Drank a Forgotten Death: Raven's Toll is now " + toll, 1)
		RavenNative.Notify("The Raven's Toll eases", TollText(toll))
	EndIf
EndEvent

Event OnLocationChange(Location akOldLoc, Location akNewLoc)
	If akNewLoc && LocTypeInn && akNewLoc.HasKeyword(LocTypeInn)
		Markers[2].MoveTo(Game.GetPlayer())
		HasMarker[2] = True
		UpdateLabel(2)
		RavenNative.Log("Saved last inn: " + LabelFor(2), 1)
		NotifySaved(2)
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

	CheckTimeDecay()
	CheckShaken()

	iTick += 1
	Int every = (RavenNative.GetFloat("fSafeSpotInterval") / 2.0) as Int
	If every < 1
		every = 1
	EndIf
	If iTick >= every
		iTick = 0
		If !bDowned && !player.IsInCombat() && !player.IsBleedingOut() && !player.IsDead() && !player.IsOnMount() && player.Is3DLoaded()
			String before = ""
			If HasMarker[1]
				before = LabelFor(1)
			EndIf
			Markers[1].MoveTo(player)
			HasMarker[1] = True
			UpdateLabel(1)
			If LabelFor(1) != before
				NotifySaved(1)
			EndIf
		EndIf
	EndIf
	RegisterForSingleUpdate(2.0)
EndEvent

Event OnEnterBleedout()
{Companions can win only if you were in combat when you fell or enemies show up while you are down.}
	If bDowned
		Return
	EndIf
	If !RavenNative.GetBool("bEnabled")
		RavenNative.Log("Bleedout ignored: Raven is disabled in the menu", 1)
		Return
	EndIf
	bDowned = True
	Actor player = Game.GetPlayer()
	Bool sawFight = player.IsInCombat()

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
	StartDownedMusic()
	Bool canBeHelped = RavenNative.GetBool("bTollNoLimit") || TollGlobal.GetValueInt() < RavenNative.GetInt("iTollLimit")
	Int fdCount = 0
	If ForgottenDeath
		fdCount = player.GetItemCount(ForgottenDeath)
	EndIf
	RavenNative.ShowDownedMenu(fdCount, fdCount > 0 && canBeHelped, respawnLabel, False, "")
	Actor[] rescuers = new Actor[3]
	Bool rescuing = False
	If canBeHelped && RavenNative.GetBool("bFollowerRescue")
		rescuing = StartRescue(rescuers)
	ElseIf !canBeHelped
		RavenNative.Log("Raven's Toll at its limit (" + TollGlobal.GetValueInt() + "): followers cannot help", 1)
	EndIf
	Bool checkWin = canBeHelped && RavenNative.GetBool("bFollowersWin")
	Float winRadius = RavenNative.GetFloat("fFightOverRadius")

	Int choice = -1
	Int tick = 0
	Float fightOverFor = 0.0
	Actor savior = None
	While choice < 0 && bDowned
		Utility.Wait(0.2)
		tick += 1
		choice = RavenNative.PollDownedChoice()
		If choice < 0 && !player.IsBleedingOut() && !player.IsDead()
			RavenNative.Log("Player left bleedout without a choice; cleaning up", 2)
			choice = 99
		EndIf
		If choice < 0 && tick % 2 == 0
			If rescuing
				savior = CheckRescuers(rescuers, player, tick)
				If savior
					choice = 4
				EndIf
			EndIf
			If choice < 0 && checkWin
				If !RavenNative.IsFightOver(winRadius)
					sawFight = True
					fightOverFor = 0.0
				ElseIf sawFight
					fightOverFor += 0.4
					If fightOverFor >= 2.0
						choice = 5
					EndIf
				EndIf
			EndIf
		EndIf
	EndWhile
	RavenNative.HideDownedMenu()
	If rescuing
		ClearRescue(rescuers)
	EndIf
	StopDownedMusic()

	If choice == 0
		If player.GetItemCount(ForgottenDeath) > 0
			player.RemoveItem(ForgottenDeath, 1, True)
			PlayForgottenDeathEffects(player)
			RavenNative.Log("Used a Forgotten Death (" + player.GetItemCount(ForgottenDeath) + " left)", 1)
			GetUpWithHelp(None, "A Forgotten Death brought you back")
		Else
			RavenNative.Log("Forgotten Death chosen but none left; respawning", 2)
			DoRespawn(dest)
		EndIf
	ElseIf choice == 1 || choice == 2
		If choice == 2
			RavenNative.Log("Timer ran out; respawning", 1)
		Else
			RavenNative.Log("Chose Respawn", 1)
		EndIf
		DoRespawn(dest)
	ElseIf choice == 4
		String name = savior.GetLeveledActorBase().GetName()
		RavenNative.Log("Revived by follower " + name, 1)
		GetUpWithHelp(savior, name + " got you back on your feet")
	ElseIf choice == 5
		RavenNative.Log("Followers won the fight", 1)
		GetUpWithHelp(None, "Your companions won the fight")
	ElseIf choice == 99
		ExitDowned(False)
		RavenNative.Notify("You got back up", "")
	Else
		RavenNative.Log("Choice " + choice + " is not available yet in this version; respawning", 2)
		DoRespawn(dest)
	EndIf
EndEvent

Function PlayForgottenDeathEffects(Actor akTarget)
{The potion's own effects only play when it is drunk, so the downed menu plays them here.}
	If ForgottenDeathSound
		ForgottenDeathSound.Play(akTarget)
	EndIf
	If ForgottenDeathShader
		ForgottenDeathShader.Play(akTarget, 3.0)
	EndIf
	If ForgottenDeathArt
		ForgottenDeathArt.Play(akTarget, 3.0)
	EndIf
EndFunction

Function GetUpWithHelp(Actor akHelper, String asTitle)
{Health is set to fReviveHealth % of the current maximum, at least 25%, also when it was higher (a debug fall keeps full health), before bleedout recovery is allowed again, in the same order as DoRespawn (which does not leave the heartbeat playing).}
	Actor player = Game.GetPlayer()
	If akHelper
		akHelper.SetLookAt(player)
	EndIf
	Float share = RavenNative.GetFloat("fReviveHealth") / 100.0
	If share < 0.25
		share = 0.25
	EndIf
	Float now = player.GetActorValue("Health")
	Float pct = player.GetActorValuePercentage("Health")
	Float most = player.GetBaseActorValue("Health")
	If pct > 0.01 && now > 0.0
		most = now / pct
	EndIf
	Float target = most * share
	If target > now
		player.RestoreActorValue("Health", target - now)
	ElseIf now > target
		player.DamageActorValue("Health", now - target)
	EndIf
	ExitDowned(False)
	Int waited = 0
	While player.IsBleedingOut() && waited < 30
		Utility.Wait(0.1)
		waited += 1
	EndWhile
	RavenNative.EndBleedoutCamera()
	RavenNative.RefreshHands()
	RavenNative.Log("Got up: health " + player.GetActorValue("Health") + " (" + (player.GetActorValuePercentage("Health") * 100.0) as Int + "%), still bleeding out: " + player.IsBleedingOut(), 1)
	Int toll = TollGlobal.GetValueInt() + 1
	TollGlobal.SetValue(toll)
	fTollDecayHoursBanked = 0.0
	RavenNative.Notify(asTitle, TollText(toll))
	RavenNative.Log("Raven's Toll is now " + toll, 1)
	ApplyShaken()
	If akHelper
		Utility.Wait(1.5)
		akHelper.ClearLookAt()
	EndIf
EndFunction

Bool Function StartRescue(Actor[] akOut)
{Sends the nearest followers running to the player. True if at least one was sent.}
	Actor[] found = RavenNative.FindRescuers(RavenNative.GetFloat("fRescueDistance"), RavenNative.GetInt("iRescueMax"))
	If !RescueQuest || found.Length == 0
		RavenNative.Log("Rescue: no follower close enough", 1)
		Return False
	EndIf
	Int i = 0
	String names = ""
	While i < found.Length && i < 3
		akOut[i] = found[i]
		(RescueQuest.GetAlias(i) as ReferenceAlias).ForceRefTo(found[i])
		found[i].StopCombat()
		found[i].EvaluatePackage()
		names += found[i].GetLeveledActorBase().GetName() + " "
		i += 1
	EndWhile
	RavenNative.Log("Rescue: " + i + " follower(s) running: " + names, 1)
	Return True
EndFunction

Actor Function CheckRescuers(Actor[] akRescuers, Actor akPlayer, Int aiTick)
{The first rescuer within reach of the player, or None.}
	Float reach = 200.0
	Int i = 0
	While i < akRescuers.Length
		Actor a = akRescuers[i]
		If a && !a.IsDead() && !a.IsBleedingOut()
			If a.GetDistance(akPlayer) <= reach
				Return a
			EndIf
			If a.IsInCombat()
				a.StopCombat()
			EndIf
			If aiTick % 8 == 0
				a.EvaluatePackage()
				Package current = a.GetCurrentPackage()
				Int packageID = 0
				If current
					packageID = current.GetFormID()
				EndIf
				RavenNative.Log("Rescue: " + a.GetLeveledActorBase().GetName() + " is " + a.GetDistance(akPlayer) as Int + " away, package " + packageID + ", running " + a.IsRunning() + ", in combat " + a.IsInCombat() + ", in alias " + (a == (RescueQuest.GetAlias(i) as ReferenceAlias).GetActorReference()), 0)
			EndIf
		EndIf
		i += 1
	EndWhile
	Return None
EndFunction

Function ClearRescue(Actor[] akRescuers)
	Int i = 0
	While i < akRescuers.Length
		(RescueQuest.GetAlias(i) as ReferenceAlias).Clear()
		If akRescuers[i]
			akRescuers[i].EvaluatePackage()
		EndIf
		i += 1
	EndWhile
EndFunction

Function StartDownedMusic()
{iDownedMusic: 1 MUSSpecialDeath, 2 MUSDread.}
	Int choice = RavenNative.GetInt("iDownedMusic")
	kDownedMusic = None
	If choice == 1
		kDownedMusic = Game.GetFormFromFile(0x00013686, "Skyrim.esm") as MusicType
	ElseIf choice == 2
		kDownedMusic = Game.GetFormFromFile(0x0004DA92, "Skyrim.esm") as MusicType
	EndIf
	If kDownedMusic
		kDownedMusic.Add()
	EndIf
EndFunction

Function StopDownedMusic()
	If kDownedMusic
		kDownedMusic.Remove()
		kDownedMusic = None
	EndIf
EndFunction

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
{Restores health before moving: the engine will not move a player at 0 health.}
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
	TollGlobal.SetValue(0)
	fTollDecayHoursBanked = 0.0
	RavenNative.EndBleedoutCamera()
	RavenNative.RefreshHands()
	RavenNative.Notify("The Raven carried you back", LabelFor(aiDest))
	ApplyShaken()
EndFunction

Function ApplyShaken()
{Adds Shaken for fShakenHours of game time. A new fall while shaken starts the time again; it never stacks.}
	If !ShakenSpell || !RavenNative.GetBool("bShaken")
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Float hours = RavenNative.GetFloat("fShakenHours")
	fShakenUntil = Utility.GetCurrentGameTime() + hours / 24.0
	If !player.HasSpell(ShakenSpell)
		player.AddSpell(ShakenSpell, False)
	EndIf
	RavenNative.Log("Shaken for " + hours + " h", 1)
EndFunction

Function CheckShaken()
{Takes Shaken away once its time is up, or right away when bShaken is turned off.}
	If !ShakenSpell
		Return
	EndIf
	Actor player = Game.GetPlayer()
	If player.HasSpell(ShakenSpell) && (Utility.GetCurrentGameTime() >= fShakenUntil || !RavenNative.GetBool("bShaken"))
		player.RemoveSpell(ShakenSpell)
		fShakenUntil = 0.0
		RavenNative.Log("Shaken wore off", 1)
	EndIf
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

String Function TollText(Int aiToll)
	If RavenNative.GetBool("bTollNoLimit")
		Return "Raven's Toll " + aiToll
	EndIf
	Return "Raven's Toll " + aiToll + " / " + RavenNative.GetInt("iTollLimit")
EndFunction

Function CheckTimeDecay()
{iTollDecayMode 2: the Toll eases by 1 for every fTollDecayHours of game time while it is above 0. Time spent at 0 is not banked.}
	Float now = Utility.GetCurrentGameTime()
	Float last = fLastDecayCheck
	fLastDecayCheck = now
	If RavenNative.GetInt("iTollDecayMode") != 2 || bDowned || last <= 0.0 || now <= last
		Return
	EndIf
	EaseTollOverTime((now - last) * 24.0, "as time passed")
EndFunction

Function EaseTollOverTime(Float afHours, String asHow)
{Banks afHours and takes 1 from the Toll for every fTollDecayHours banked.}
	Int toll = TollGlobal.GetValueInt()
	If toll <= 0
		fTollDecayHoursBanked = 0.0
		Return
	EndIf
	Float every = RavenNative.GetFloat("fTollDecayHours")
	If every < 0.5
		every = 0.5
	EndIf
	fTollDecayHoursBanked += afHours
	Int eased = 0
	While fTollDecayHoursBanked >= every && toll > 0
		fTollDecayHoursBanked -= every
		toll -= 1
		eased += 1
	EndWhile
	If toll == 0
		fTollDecayHoursBanked = 0.0
	EndIf
	If eased > 0
		TollGlobal.SetValue(toll)
		RavenNative.Log("Raven's Toll eased by " + eased + " " + asHow + "; now " + toll, 1)
		RavenNative.Notify("The Raven's Toll eases", TollText(toll))
	EndIf
EndFunction

Function NotifySaved(Int aiIndex)
{Shows that a respawn destination was saved. The last location is saved every few seconds, so it is announced only when its place differs from the one already saved.}
	RavenNative.Notify("Respawn point saved", LabelFor(aiIndex))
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
