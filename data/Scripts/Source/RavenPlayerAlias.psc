Scriptname RavenPlayerAlias extends ReferenceAlias
{Raven - A Death Overhaul. Downed state and respawn. Lives on the essential PlayerRef alias of RavenQuest.
Destination indexes (Markers, HasMarker) are the kDest* constants; they match Destination in the plugin (core/Types.h).}

Int Property kDestBed = 0 AutoReadOnly
Int Property kDestLocation = 1 AutoReadOnly
Int Property kDestInn = 2 AutoReadOnly
Int Property kDestWhereFell = 3 AutoReadOnly
Int Property kDestCheckpoint = 4 AutoReadOnly
Int Property kDestCount = 5 AutoReadOnly
{What ended the downed state. Match Choice in the plugin (core/Types.h).}
Int Property kChoiceNone = -1 AutoReadOnly
Int Property kChoiceForgottenDeath = 0 AutoReadOnly
Int Property kChoiceRespawn = 1 AutoReadOnly
Int Property kChoiceTimerExpired = 2 AutoReadOnly
Int Property kChoicePayThePrice = 3 AutoReadOnly
Int Property kChoiceFollowerHelped = 4 AutoReadOnly
Int Property kChoiceFollowersWon = 5 AutoReadOnly
Int Property kChoiceLeftBleedout = 99 AutoReadOnly
{Requests from the settings menu. Match Request in the plugin (core/Types.h).}
Int Property kRequestSimulateFall = 1 AutoReadOnly
Int Property kRequestClearDestinations = 2 AutoReadOnly
Int Property kRequestPayDebt = 3 AutoReadOnly
Int Property kRequestSatchelBack = 10 AutoReadOnly
Int Property kRequestClearToll = 11 AutoReadOnly
Int Property kRequestForgiveDebt = 12 AutoReadOnly
Int Property kRequestRemoveShaken = 13 AutoReadOnly
Int Property kRequestGainVengeance = 14 AutoReadOnly
Int Property kRequestGiveForgottenDeath = 15 AutoReadOnly
Int Property kRequestGiveRavenRetreat = 16 AutoReadOnly
{What each rescuing follower is doing.}
Int Property kRescueRunning = 0 AutoReadOnly
Int Property kRescueGettingUp = 1 AutoReadOnly
Int Property kRescueFighting = 2 AutoReadOnly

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
{The Forgotten Death item. Used from the downed menu it gets you up; drunk at any other time it eases the Toll by 1 (unless bFdOnlyDown: then it is given back).}
Spell Property ShakenSpell Auto
{RavenShaken: the ability added for fShakenHours of game time after every fall (bShaken).}
GlobalVariable Property DebtGlobal Auto
{RavenDebt: gold owed for "Respawn here and pay the price".}
GlobalVariable Property TollPriceGlobal Auto
{RavenTollPrice: what a temple priest asks to ease the Toll to 0; kept up to date here.}
Spell Property PriceSpell Auto
{RavenPrice: fPriceHealthPercent % less maximum Health while there is a debt. Its magnitude is set here.}
Container Property BackpackBase Auto
{RavenBackpack: the satchel left where you fell when you respawn (bBackpack).}
Quest Property BackpackQuest Auto
{RavenBackpackQuest: Misc objective 10 points at its Backpack alias.}
Quest Property VengeanceQuest Auto
{RavenVengeanceQuest: Misc objective 10 points at its Foe alias, whoever killed you last.}
Spell Property VengeanceSpell Auto
{RavenVengeance: added for fVengeanceHours after you kill whoever brought you down (bVengeance).}
Topic Property ReviveTopic Auto
{RavenReviveLines: a random line said by the follower who gets you up (bFollowerLines).}
Potion Property RavenRetreat Auto
{RavenRetreat: used, it marks where you stand as the Checkpoint destination. The checkpoint key uses one up too, unless bCheckpointFree.}
EffectShader Property BackpackGlow Auto
{A vanilla glow played on the satchel (bBackpackGlow) until something is taken from it.}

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
Int iLatestRest = 4 ; kDestBed or kDestCheckpoint, whichever was saved last: the "Checkpoint or last bed" respawn
Float fTollDecayHoursBanked = 0.0
Float fLastDecayCheck = 0.0
Float fShakenUntil = 0.0
Float fPricedHealthBase = 0.0
ObjectReference kBackpack = None
Int iBackpackStart = 0
ObjectReference kRecentSpot = None
Bool bWasInterior = False
Bool bRecentSpotSet = False
Bool bRespawning = False
ObjectReference[] kCheckpointParts
; What marks the checkpoint in the world: Raven's Fire's logs, flames and light. See PlaceCheckpointMarker.
Bool bPlacingMarker = False
; True while PlaceCheckpointMarker runs, so a second call (the tick, a rest, a new checkpoint) waits instead of losing pieces.
Cell kCleanedCell = None
; The player's cell when stray fire pieces were last removed (CheckStrayFires).
Int iCheckpointLook = -1
; The marker settings the parts were placed with (CheckpointLook), to redo them when the menu changes them.
Bool bBonfireRested = False
Bool bCheckpointAtWorldFire = False
Bool bSettingCheckpoint = False
; True while SetCheckpoint runs (it waits for the kneel), so a second key press or Raven Retreat does nothing.
; The checkpoint was set by resting at a fire already there (Campfire patch): no Raven's Fire is laid on top of it.
Int iCheckpointQuestMode = 0
Int iMapIconSynced = -1
; What the CoMAP map icon was last set to: -1 unknown (resync), 0 hidden, else 1 + iCheckpointMoves.
Int iCheckpointMoves = 0
; Counts checkpoint moves, so the map icon follows a new checkpoint.
; The iCheckpointQuest the checkpoint's quest runs with now (0 = not running).
; True once the player rested at this checkpoint's fire: one rest per checkpoint, and the flame burns low.
Int[] iRescueState
; Per rescuer: kRescueRunning, kRescueGettingUp or kRescueFighting.
Actor[] kRescueFoe
; Per rescuer: the attacker it fights before trying again.
Int iRescuer = -1
; The rescuer getting the player up now, -1 for none.
Float fRescueDone = 0.0
Location kConfirmedLoc = None
Bool bConfirmedSet = False
Location kPendingLoc = None
Float fPendingSince = 0.0
Bool bPending = False
Actor kLastAttacker = None
Float fLastHitAt = 0.0
Actor kFoe = None
Actor kFallFoe = None
Float fVengeanceUntil = 0.0
Int iWoundLevel = 0
Float fWoundBase = 0.0

Event OnInit()
	Setup()
EndEvent

Event OnPlayerLoadGame()
	bSettingUp = False
	bPlacingMarker = False
	bSettingCheckpoint = False
	kCleanedCell = None
	Setup()
EndEvent

Function FillProperties()
{Properties added after a save started RavenQuest stay empty in that save, so they are looked up in Raven.esp.}
	If !ShakenSpell
		ShakenSpell = Game.GetFormFromFile(0x0000080C, "Raven.esp") as Spell
	EndIf
	If !DebtGlobal
		DebtGlobal = Game.GetFormFromFile(0x00000810, "Raven.esp") as GlobalVariable
	EndIf
	If !TollPriceGlobal
		TollPriceGlobal = Game.GetFormFromFile(0x00000811, "Raven.esp") as GlobalVariable
	EndIf
	If !PriceSpell
		PriceSpell = Game.GetFormFromFile(0x00000813, "Raven.esp") as Spell
	EndIf
	If !BackpackBase
		BackpackBase = Game.GetFormFromFile(0x0000081E, "Raven.esp") as Container
	EndIf
	If !BackpackQuest
		BackpackQuest = Game.GetFormFromFile(0x0000081F, "Raven.esp") as Quest
	EndIf
	If !VengeanceQuest
		VengeanceQuest = Game.GetFormFromFile(0x0000082E, "Raven.esp") as Quest
	EndIf
	If !VengeanceSpell
		VengeanceSpell = Game.GetFormFromFile(0x00000822, "Raven.esp") as Spell
	EndIf
	If !ReviveTopic
		ReviveTopic = Game.GetFormFromFile(0x00000823, "Raven.esp") as Topic
	EndIf
	If !RavenRetreat
		RavenRetreat = Game.GetFormFromFile(0x00000831, "Raven.esp") as Potion
	EndIf
	If !BackpackGlow
		BackpackGlow = Game.GetFormFromFile(0x0010BEAD, "Skyrim.esm") as EffectShader
	EndIf
	RavenNative.Log("Properties: Shaken " + (ShakenSpell != None) + ", price " + (PriceSpell != None) + ", debt " + (DebtGlobal != None) + ", backpack " + (BackpackQuest != None) + ", vengeance " + (VengeanceSpell != None) + ", lines " + (ReviveTopic != None), 0)
EndFunction

Function Setup()
	Actor player = Game.GetPlayer()
	FillProperties()
	If bSettingUp
		Return
	EndIf
	bSettingUp = True
	GrowDestinations()
	Int i = 0
	While i < kDestCount
		If !Markers[i]
			Markers[i] = player.PlaceAtMe(XMarker, 1, True, False)
		EndIf
		i += 1
	EndWhile
	If !kRecentSpot
		kRecentSpot = player.PlaceAtMe(XMarker, 1, True, False)
	EndIf
	bWasInterior = player.IsInInterior()
	If !bConfirmedSet
		kConfirmedLoc = player.GetCurrentLocation()
		bConfirmedSet = True
	EndIf
	RegisterForModEvent("Raven_Checkpoint", "OnCheckpointKey")
	TrackEffects()
	RavenNative.SetBackpack(kBackpack)
	CheckBackpackOnLoad()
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
	If DebtGlobal && DebtGlobal.GetValueInt() > 0
		ApplyPrice()
	EndIf
	RegisterForSleep()
	RegisterForSingleUpdate(2.0)
	UpdateLabels()
	bSettingUp = False
	RavenNative.Log("Setup done", 1)
EndFunction

Function GrowDestinations()
{Saves from before the checkpoint had 4 destinations: the arrays grow to 5 and keep the places already saved.}
	If Markers.Length == kDestCount && HasMarker.Length == kDestCount
		Return
	EndIf
	ObjectReference[] newMarkers = new ObjectReference[5] ; Papyrus needs a literal size: kDestCount
	Bool[] newFlags = new Bool[5]
	Int i = 0
	While i < kDestCount
		If i < Markers.Length
			newMarkers[i] = Markers[i]
		EndIf
		If i < HasMarker.Length
			newFlags[i] = HasMarker[i]
		EndIf
		i += 1
	EndWhile
	Markers = newMarkers
	HasMarker = newFlags
	RavenNative.Log("Respawn destinations: room made for the checkpoint", 1)
EndFunction

Function CheckBackpackOnLoad()
{Older saves: a satchel quest left running with no satchel is ended, a satchel from before the count was kept gets it now, and the glow (not saved by the game) is played again.}
	If !BackpackQuest
		Return
	EndIf
	If !kBackpack
		If BackpackQuest.IsRunning()
			RavenNative.Log("Backpack: quest running without a satchel; ending it", 2)
			EndBackpackQuest(False)
		EndIf
		Return
	EndIf
	If iBackpackStart <= 0
		iBackpackStart = RavenNative.CountItems(kBackpack)
	EndIf
	If BackpackQuest.IsRunning() && BackpackGlow && RavenNative.GetBool("bBackpackGlow")
		BackpackGlow.Play(kBackpack, -1.0)
	EndIf
EndFunction

Function TrackEffects()
{Gives the plugin the end time of Shaken and Vengeance after a load, for the countdown in the menu.}
	Actor player = Game.GetPlayer()
	If ShakenSpell && player.HasSpell(ShakenSpell)
		RavenNative.TrackEffect("Shaken", fShakenUntil)
	Else
		RavenNative.TrackEffect("Shaken", 0.0)
	EndIf
	If VengeanceSpell && player.HasSpell(VengeanceSpell)
		RavenNative.TrackEffect("Vengeance", fVengeanceUntil)
	Else
		RavenNative.TrackEffect("Vengeance", 0.0)
	EndIf
EndFunction

Event OnSleepStart(Float afSleepStartTime, Float afDesiredSleepEndTime)
	fSleepStartedAt = Utility.GetCurrentGameTime()
	Markers[kDestBed].MoveTo(Game.GetPlayer())
	HasMarker[kDestBed] = True
	UpdateLabel(kDestBed)
	iLatestRest = kDestBed
	RavenNative.SetLatestRest(iLatestRest)
	RavenNative.Log("Saved last bed: " + LabelFor(kDestBed), 1)
EndEvent

Event OnSleepStop(Bool abInterrupted)
{The bed is announced on waking, not when sleep starts; the plugin holds it until a level up menu closes.}
	NotifySaved(kDestBed)
	If fSleepStartedAt > 0.0 && RavenNative.GetInt("iTollDecayMode") == 1
		EaseTollOverTime((Utility.GetCurrentGameTime() - fSleepStartedAt) * 24.0, "while you slept")
	EndIf
	fSleepStartedAt = 0.0
EndEvent

Event OnObjectEquipped(Form akBaseObject, ObjectReference akReference)
	If akBaseObject && RavenRetreat && akBaseObject == RavenRetreat
		If !SetCheckpoint("Checkpoint set", True)
			Game.GetPlayer().AddItem(RavenRetreat, 1, True)
		EndIf
		Return
	EndIf
	If akBaseObject && akBaseObject == ForgottenDeath && !bDowned
		If RavenNative.GetBool("bFdOnlyDown")
			Game.GetPlayer().AddItem(ForgottenDeath, 1, True)
			RavenNative.Log("Drank a Forgotten Death standing with bFdOnlyDown on: given back", 1)
			RavenNative.Notify("Forgotten Death kept", "It only works when you are down.", "toll")
			Return
		EndIf
		Int toll = TollGlobal.GetValueInt()
		If toll <= 0
			Game.GetPlayer().AddItem(ForgottenDeath, 1, True)
			RavenNative.Log("Drank a Forgotten Death with no Toll: given back", 1)
			RavenNative.Notify("The Raven takes nothing", "Your Toll is already clear. The Forgotten Death is kept.", "toll")
			Return
		EndIf
		toll -= 1
		TollGlobal.SetValue(toll)
		RavenNative.Log("Drank a Forgotten Death: Raven's Toll is now " + toll, 1)
		RavenNative.Notify("The Raven's Toll eases", TollText(toll), "toll")
	EndIf
EndEvent

Event OnCheckpointKey(String asEventName, String asStrArg, Float afNumArg, Form akSender)
{From the plugin: asStrArg "key" is the checkpoint key (iKeyCheckpoint), which uses up a Raven Retreat, or nothing with bCheckpointFree; "campfire" is resting at a fire (not in a bed) with the Campfire patch, always free.}
	Actor player = Game.GetPlayer()
	If asStrArg == "campfire"
		If HasMarker[kDestCheckpoint] && player.GetDistance(Markers[kDestCheckpoint]) < 600.0
			Return ; resting at the checkpoint's own fire: it stays as it is, rested or not
		EndIf
		SetCheckpoint("Resting at the campfire", False, True)
		Return
	EndIf
	Bool free = RavenNative.GetBool("bCheckpointFree")
	If !free && (!RavenRetreat || player.GetItemCount(RavenRetreat) <= 0)
		RavenNative.Notify("No Raven Retreat", "You need one to set a checkpoint", "checkpoint")
		Return
	EndIf
	If SetCheckpoint("Checkpoint set", True) && !free
		player.RemoveItem(RavenRetreat, 1, True)
	EndIf
EndEvent

Bool Function SetCheckpoint(String asTitle = "Checkpoint set", Bool abKneel = False, Bool abAtWorldFire = False)
{Saves where the player stands as the Checkpoint destination. Not while down, in combat or on a horse. abKneel (Raven Retreat or the key, with bCheckpointKneel): the player kneels to lay the fire, in third person. abAtWorldFire (resting at a fire already there): no Raven's Fire is laid. True when it was saved.}
	Actor player = Game.GetPlayer()
	If bDowned || player.IsBleedingOut() || player.IsDead()
		Return False
	EndIf
	If player.IsInCombat()
		RavenNative.Notify("Not now", "The Raven will not mark a place while you fight", "checkpoint")
		Return False
	EndIf
	If player.IsOnMount()
		RavenNative.Notify("Not now", "Get off your horse first", "checkpoint")
		Return False
	EndIf
	If bSettingCheckpoint
		Return False
	EndIf
	bSettingCheckpoint = True
	Bool firstPerson = False
	Idle kneel = Game.GetFormFromFile(0x000EFC64, "Skyrim.esm") as Idle ; IdleSearchBody: kneels (event IdleKneeling), no conditions
	Bool kneeling = abKneel && !abAtWorldFire && kneel && RavenNative.GetBool("bCheckpointMarker") && RavenNative.GetBool("bCheckpointKneel") && player.GetSitState() == 0
	If kneeling
		firstPerson = RavenNative.IsFirstPerson()
		If firstPerson
			Game.ForceThirdPerson()
		EndIf
		If player.IsWeaponDrawn()
			RavenNative.SheatheWeapon(player)
			Int tries = 0
			While player.IsWeaponDrawn() && tries < 30
				Utility.Wait(0.1)
				tries += 1
			EndWhile
			Utility.Wait(0.3)
		EndIf
		Bool played = player.PlayIdle(kneel)
		RavenNative.Log("Kneeling to lay the fire: " + played, 1)
		Utility.Wait(1.6)
	EndIf
	Markers[kDestCheckpoint].MoveTo(player)
	HasMarker[kDestCheckpoint] = True
	UpdateLabel(kDestCheckpoint)
	iLatestRest = kDestCheckpoint
	RavenNative.SetLatestRest(iLatestRest)
	bBonfireRested = False
	bCheckpointAtWorldFire = abAtWorldFire
	iCheckpointMoves += 1
	PlaceCheckpointMarker()
	If kneeling
		Utility.Wait(0.8)
		Debug.SendAnimationEvent(player, "IdleForceDefaultState")
		If firstPerson
			Utility.Wait(1.2)
			Game.ForceFirstPerson()
		EndIf
	EndIf
	RavenNative.Log("Checkpoint set: " + LabelFor(kDestCheckpoint), 1)
	RavenNative.Notify(asTitle, LabelFor(kDestCheckpoint), "checkpoint")
	bSettingCheckpoint = False
	Return True
EndFunction

Int Function CheckpointLook()
{The marker as one number: 0 none (bCheckpointMarker off, or the checkpoint is a fire already there), 100 Raven's Fire, 101 after resting there.}
	If !RavenNative.GetBool("bCheckpointMarker") || bCheckpointAtWorldFire
		Return 0
	ElseIf bBonfireRested
		Return 101
	EndIf
	Return 100
EndFunction

ObjectReference Function PlacePart(ObjectReference akSpot, Form akBase, Float afX, Float afY, Float afZ, Float afTurn, Float afScale)
{Places akBase at akSpot, moved by afX/afY/afZ, turned by afTurn degrees and scaled.}
	If !akBase
		Return None
	EndIf
	ObjectReference part = akSpot.PlaceAtMe(akBase, 1, True, True)
	part.MoveTo(akSpot, afX, afY, afZ)
	part.SetAngle(0.0, 0.0, akSpot.GetAngleZ() + afTurn)
	If afScale != 1.0
		part.SetScale(afScale)
	EndIf
	part.Enable()
	Return part
EndFunction

Function RemoveCheckpointMarker()
	Int i = 0
	While i < kCheckpointParts.Length
		If kCheckpointParts[i]
			kCheckpointParts[i].Disable()
			kCheckpointParts[i].Delete()
			kCheckpointParts[i] = None
		EndIf
		i += 1
	EndWhile
EndFunction

Function PlaceCheckpointMarker()
{Raven's Fire on the checkpoint (bCheckpointMarker), vanilla pieces: the unlit campfire logs (RavenBonfire, which you activate for its menu), three green Dwemer flames (one low flame once you rested) and RavenBonfireLight. Replaces the old one. One call at a time: another waits for it to finish.}
	Int waited = 0
	While bPlacingMarker && waited < 100
		Utility.Wait(0.1)
		waited += 1
	EndWhile
	bPlacingMarker = True
	RemoveCheckpointMarker()
	iCheckpointLook = CheckpointLook()
	If !HasMarker[kDestCheckpoint] || iCheckpointLook == 0
		bPlacingMarker = False
		Return
	EndIf
	ObjectReference spot = Markers[kDestCheckpoint]
	kCheckpointParts = new ObjectReference[5]
	kCheckpointParts[0] = PlacePart(spot, Game.GetFormFromFile(0x0000083B, "Raven.esp"), 0.0, 0.0, 0.0, 0.0, 1.0) ; RavenBonfire
	If bBonfireRested
		kCheckpointParts[1] = PlacePart(spot, Game.GetFormFromFile(0x000E7AFB, "Skyrim.esm"), 0.0, 0.0, 6.0, 0.0, 1.0) ; FXDweGreenFlameSputter
	Else
		Form flame = Game.GetFormFromFile(0x000E76A2, "Skyrim.esm") ; FXDweGreenFlameCalm, stacked so it shows by day
		kCheckpointParts[1] = PlacePart(spot, flame, 0.0, 0.0, 8.0, 0.0, 2.2)
		kCheckpointParts[2] = PlacePart(spot, flame, 10.0, 4.0, 6.0, 120.0, 1.5)
		kCheckpointParts[3] = PlacePart(spot, flame, -8.0, -6.0, 6.0, 240.0, 1.5)
	EndIf
	kCheckpointParts[4] = PlacePart(spot, Game.GetFormFromFile(0x00000842, "Raven.esp"), 0.0, 0.0, 60.0, 0.0, 1.0) ; RavenBonfireLight
	bPlacingMarker = False
	RavenNative.Log("Checkpoint fire placed (rested " + bBonfireRested + ")", 1)
EndFunction

Function CheckStrayFires(Actor akPlayer)
{Every tick, when the player is in a new cell: removes pieces of Raven's Fire that an older checkpoint left behind (RavenNative.CleanStrayFires), keeping the current fire. Not while a fire is being placed.}
	Cell here = akPlayer.GetParentCell()
	If here == kCleanedCell || bPlacingMarker || bSettingCheckpoint
		Return
	EndIf
	kCleanedCell = here
	If HasMarker[kDestCheckpoint]
		RavenNative.CleanStrayFires(Markers[kDestCheckpoint])
	Else
		RavenNative.CleanStrayFires(None)
	EndIf
EndFunction

Function CheckCheckpointMarker()
{Every tick: redoes the fire when its setting or rested state changed.}
	If iCheckpointLook != CheckpointLook()
		PlaceCheckpointMarker()
	EndIf
EndFunction

Function CheckMapIcon()
{Every tick, with the CoMAP patch: keeps its map icon on the checkpoint (bCheckpointMapIcon), moved after each new checkpoint and set again after a load.}
	If !RavenNative.HasPatch("comap")
		Return
	EndIf
	Int want = 0
	If HasMarker[kDestCheckpoint] && RavenNative.GetBool("bCheckpointMapIcon")
		want = 1 + iCheckpointMoves
	EndIf
	If want == iMapIconSynced
		Return
	EndIf
	RavenPatchCoMAP.Sync(Markers[kDestCheckpoint], want > 0)
	iMapIconSynced = want
EndFunction

Function CheckCheckpointQuest()
{Every tick: RavenCheckpointQuest runs while a checkpoint exists and iCheckpointQuest is not 0, its objective on the checkpoint's marker (the marker moves with the checkpoint, so the alias stays). 2 tracks it, so the map and the compass show it; 1 leaves it untracked in the journal.}
	Quest q = Game.GetFormFromFile(0x00000840, "Raven.esp") as Quest
	If !q
		Return
	EndIf
	Int mode = RavenNative.GetInt("iCheckpointQuest")
	If !HasMarker[kDestCheckpoint]
		mode = 0
	EndIf
	If mode == iCheckpointQuestMode && (mode == 0) == !q.IsRunning()
		Return
	EndIf
	If mode == 0
		If q.IsRunning()
			q.SetObjectiveDisplayed(10, False)
			(q.GetAlias(0) as ReferenceAlias).Clear()
			q.Stop()
		EndIf
		iCheckpointQuestMode = 0
		Return
	EndIf
	If !q.IsRunning()
		q.Start()
		(q.GetAlias(0) as ReferenceAlias).ForceRefTo(Markers[kDestCheckpoint])
		q.SetObjectiveDisplayed(10, True, False)
	EndIf
	q.SetActive(mode == 2)
	iCheckpointQuestMode = mode
	RavenNative.Log("Checkpoint quest: mode " + mode + ", running " + q.IsRunning(), 1)
EndFunction

Function OpenBonfire(ObjectReference akFire)
{Activating Raven's Fire (RavenBonfire): the RavenBonfireMenu message box. Rest (iBonfireRest: 0 off, 1 free, 2 a Raven Retreat, 3 level x fBonfireRestGoldPerLevel gold, 4 a dragon soul) fills Health, Magicka and Stamina, clears injuries and restores needs with those patches, once per checkpoint. Ease the Toll (iBonfireToll: 0 off, 1 the temple's price in gold, 2 a dragon soul) sets the Toll to 0. Cook (Campfire patch) opens Campfire's cooking menu. Level up (when a level is due) opens the skills menu without sleeping, also in Survival Mode. Not in combat or while down.}
	Actor player = Game.GetPlayer()
	If bDowned || player.IsBleedingOut()
		Return
	EndIf
	If player.IsInCombat()
		RavenNative.Notify("Not now", "The fire gives no rest while you fight", "checkpoint")
		Return
	EndIf
	Message menu = Game.GetFormFromFile(0x0000083C, "Raven.esp") as Message
	GlobalVariable restCost = Game.GetFormFromFile(0x0000083D, "Raven.esp") as GlobalVariable
	GlobalVariable tollCost = Game.GetFormFromFile(0x0000083E, "Raven.esp") as GlobalVariable
	GlobalVariable rested = Game.GetFormFromFile(0x0000083F, "Raven.esp") as GlobalVariable
	GlobalVariable cook = Game.GetFormFromFile(0x00000841, "Raven.esp") as GlobalVariable
	GlobalVariable levelUp = Game.GetFormFromFile(0x00000844, "Raven.esp") as GlobalVariable
	If !menu || !restCost || !tollCost || !rested || !cook || !levelUp
		Return
	EndIf
	cook.SetValue(RavenNative.HasPatch("campfire") as Int)
	levelUp.SetValue(RavenNative.CanLevelUp() as Int)
	Int restMode = RavenNative.GetInt("iBonfireRest")
	Int tollMode = RavenNative.GetInt("iBonfireToll")
	restCost.SetValue(restMode)
	tollCost.SetValue(tollMode)
	rested.SetValue(bBonfireRested as Int)
	Int toll = TollGlobal.GetValueInt()
	Int restGold = (player.GetLevel() * RavenNative.GetFloat("fBonfireRestGoldPerLevel")) as Int
	Int tollGold = (toll * player.GetLevel() * RavenNative.GetFloat("fTollPriestGoldPerLevel")) as Int
	String prices = ""
	If restMode == 3 && !bBonfireRested
		prices = "Rest: " + restGold + " gold"
	EndIf
	If tollMode == 1 && toll > 0
		If prices != ""
			prices += ". "
		EndIf
		prices += "Ease the Toll: " + tollGold + " gold"
	EndIf
	If prices != ""
		RavenNative.Notify("Raven's Fire", prices, "toll")
	EndIf
	Int choice = menu.Show(toll)
	If choice >= 0 && choice <= 3
		BonfireRest(choice, restGold)
	ElseIf choice == 4 || choice == 5
		BonfireEaseToll(choice == 5, tollGold)
	ElseIf choice == 6 && RavenNative.HasPatch("campfire")
		RavenPatchCampfire.Cook(akFire)
	ElseIf choice == 7
		RavenNative.Log("Level up at Raven's Fire", 1)
		RavenNative.OpenLevelUp()
	EndIf
EndFunction

Bool Function PayAtFire(Int aiKind, Int aiGold)
{Takes one payment: 0 nothing, 1 a Raven Retreat, 2 aiGold gold, 3 a dragon soul. False, with a notification, when the player has not got it.}
	Actor player = Game.GetPlayer()
	If aiKind == 1
		If !RavenRetreat || player.GetItemCount(RavenRetreat) <= 0
			RavenNative.Notify("No Raven Retreat", "You need one to rest here", "checkpoint")
			Return False
		EndIf
		player.RemoveItem(RavenRetreat, 1, True)
	ElseIf aiKind == 2
		MiscObject gold = Game.GetFormFromFile(0x0000000F, "Skyrim.esm") as MiscObject
		If player.GetItemCount(gold) < aiGold
			RavenNative.Notify("Not enough gold", "You need " + aiGold + " gold", "checkpoint")
			Return False
		EndIf
		If aiGold > 0
			player.RemoveItem(gold, aiGold)
		EndIf
	ElseIf aiKind == 3
		If player.GetActorValue("DragonSouls") < 1.0
			RavenNative.Notify("No dragon soul", "You need one dragon soul", "checkpoint")
			Return False
		EndIf
		player.ModActorValue("DragonSouls", -1.0)
	EndIf
	Return True
EndFunction

Function BonfireRest(Int aiButton, Int aiGold)
{Menu buttons 0 to 3 (free, Raven Retreat, gold, dragon soul): pays, then rests.}
	If bBonfireRested || !PayAtFire(aiButton, aiGold)
		Return
	EndIf
	Actor player = Game.GetPlayer()
	player.RestoreActorValue("Health", 100000.0)
	player.RestoreActorValue("Magicka", 100000.0)
	player.RestoreActorValue("Stamina", 100000.0)
	If RavenNative.HasPatch("smi")
		RavenPatchSMI.RestoreNeeds()
	EndIf
	If RavenNative.HasPatch("bnb")
		RavenPatchBnB.ClearInjuries(player)
	EndIf
	bBonfireRested = True
	PlaceCheckpointMarker()
	RavenNative.Log("Rested at Raven's Fire (button " + aiButton + ")", 1)
	RavenNative.Notify("You rest by the fire", "The flame burns low until your next checkpoint", "checkpoint")
EndFunction

Function BonfireEaseToll(Bool abSoul, Int aiGold)
{Menu buttons 4 (gold, the temple's price) and 5 (a dragon soul): sets the Toll to 0.}
	If TollGlobal.GetValueInt() <= 0
		Return
	EndIf
	Int kind = 2
	If abSoul
		kind = 3
	EndIf
	If !PayAtFire(kind, aiGold)
		Return
	EndIf
	TollGlobal.SetValue(0)
	RavenNative.Log("Raven's Fire eased the Toll to 0", 1)
	RavenNative.Notify("The Raven looks away", TollText(0), "toll")
EndFunction

Bool Function SaveLastLocation(String asWhy)
{Last location is where the player stood before entering the place they are in now: the last safe spot outside in the previous location (kRecentSpot), copied when a new location is confirmed or when going indoors. Arriving outside far from that spot (fast travel, a carriage) saves the arrival point instead. A respawn's own move saves nothing. Returns whether it saved.}
	Actor player = Game.GetPlayer()
	If !kRecentSpot || bRespawning || bDowned
		Return False
	EndIf
	ObjectReference source = kRecentSpot
	If !player.IsInInterior() && (!bRecentSpotSet || kRecentSpot.GetWorldSpace() != player.GetWorldSpace() || kRecentSpot.GetDistance(player) > 4096.0)
		If player.IsInCombat()
			Return False
		EndIf
		source = player
		asWhy += ", arrived from far away"
	ElseIf !bRecentSpotSet
		Return False
	EndIf
	Markers[kDestLocation].MoveTo(source)
	HasMarker[kDestLocation] = True
	UpdateLabel(kDestLocation)
	RavenNative.Log("Saved last location (" + asWhy + "): " + LabelFor(kDestLocation), 1)
	Return True
EndFunction

Event OnLocationChange(Location akOldLoc, Location akNewLoc)
{A new location only counts after the player stays in it for 5 seconds (CheckPendingLocation), so walking along a border does not save or notify over and over.}
	If bConfirmedSet && akNewLoc == kConfirmedLoc
		bPending = False
		Return
	EndIf
	kPendingLoc = akNewLoc
	fPendingSince = Utility.GetCurrentRealTime()
	bPending = True
EndEvent

Function CheckPendingLocation(Actor akPlayer)
{Confirms the pending location once the player has stayed in it for 5 seconds. Back in the confirmed location cancels it; a third location restarts the wait.}
	If !bPending || bDowned || bRespawning
		Return
	EndIf
	Location current = akPlayer.GetCurrentLocation()
	If bConfirmedSet && current == kConfirmedLoc
		bPending = False
		Return
	EndIf
	If current != kPendingLoc
		kPendingLoc = current
		fPendingSince = Utility.GetCurrentRealTime()
		Return
	EndIf
	If Utility.GetCurrentRealTime() - fPendingSince < 5.0
		Return
	EndIf
	bPending = False
	Bool saved = SaveLastLocation("new location")
	kConfirmedLoc = current
	bConfirmedSet = True
	If saved
		RavenNative.Notify("Current location: " + RavenNative.PlaceName(akPlayer), "Checkpoint location: " + RavenNative.PlaceName(Markers[kDestLocation]), "saved1")
	EndIf
	If current && LocTypeInn && current.HasKeyword(LocTypeInn)
		Markers[kDestInn].MoveTo(akPlayer)
		HasMarker[kDestInn] = True
		UpdateLabel(kDestInn)
		RavenNative.Log("Saved last inn: " + LabelFor(kDestInn), 1)
		NotifySaved(kDestInn)
	EndIf
EndFunction

Event OnUpdate()
	Actor player = Game.GetPlayer()
	Int request = RavenNative.ConsumeDebugRequest()
	If request == kRequestSimulateFall
		RavenNative.Log("Debug: simulating a fall", 1)
		player.DamageActorValue("Health", player.GetActorValue("Health") + 10.0)
	ElseIf request == kRequestClearDestinations
		Int i = 0
		While i < kDestCount
			HasMarker[i] = False
			i += 1
		EndWhile
		RemoveCheckpointMarker()
		UpdateLabels()
		RavenNative.Log("Debug: saved destinations cleared", 1)
	ElseIf request == kRequestPayDebt
		PayDebtFromMenu()
	ElseIf request >= kRequestSatchelBack
		Cheat(request)
	EndIf

	RavenNative.TickEffects()
	CheckTimeDecay()
	CheckShaken()
	CheckPrice()
	CheckBackpack()
	CheckVengeance()
	CheckWounds()
	CheckCheckpointMarker()
	CheckStrayFires(player)
	CheckCheckpointQuest()
	CheckMapIcon()

	Bool inside = player.IsInInterior()
	If inside && !bWasInterior
		SaveLastLocation("went indoors")
	EndIf
	bWasInterior = inside
	CheckPendingLocation(player)
	If !inside && !bPending && (!bConfirmedSet || player.GetCurrentLocation() == kConfirmedLoc) && !bDowned && !player.IsInCombat() && !player.IsBleedingOut() && !player.IsDead() && !player.IsOnMount() && player.Is3DLoaded()
		kRecentSpot.MoveTo(player)
		bRecentSpotSet = True
	EndIf
	RegisterForSingleUpdate(2.0)
EndEvent

Event OnHit(ObjectReference akAggressor, Form akSource, Projectile akProjectile, Bool abPowerAttack, Bool abSneakAttack, Bool abBashAttack, Bool abHitBlocked)
{Remembers the last enemy that hit the player, for Vengeance.}
	Actor attacker = akAggressor as Actor
	If attacker && attacker != Game.GetPlayer() && !attacker.IsPlayerTeammate() && !bDowned
		kLastAttacker = attacker
		fLastHitAt = Utility.GetCurrentRealTime()
	EndIf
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

	RememberFoe()
	Markers[kDestWhereFell].MoveTo(player)
	HasMarker[kDestWhereFell] = True
	UpdateLabel(kDestWhereFell)

	player.SetNoBleedoutRecovery(True)
	player.SetGhost(True)
	fHealRateTaken = player.GetActorValue("HealRateMult")
	player.DamageActorValue("HealRateMult", fHealRateTaken)
	fCombatRegenTaken = player.GetActorValue("CombatHealthRegenMult")
	player.DamageActorValue("CombatHealthRegenMult", fCombatRegenTaken)
	RavenNative.Log("Player downed at " + LabelFor(kDestWhereFell), 1)

	Int dest = RavenNative.PickDestination()
	StartDownedMusic()
	Bool canBeHelped = RavenNative.CanBeHelped()
	Int price = RavenNative.PriceInGold()
	RavenNative.OpenDownedMenu()
	Actor[] rescuers = new Actor[3]
	Bool rescuing = False
	If canBeHelped && RavenNative.GetBool("bFollowerRescue")
		rescuing = StartRescue(rescuers)
	ElseIf !canBeHelped
		RavenNative.Log("Raven's Toll at its limit (" + TollGlobal.GetValueInt() + "): followers cannot help", 1)
	EndIf
	Bool checkWin = canBeHelped && RavenNative.GetBool("bFollowersWin")
	Float winRadius = RavenNative.GetFloat("fFightOverRadius")

	Int choice = kChoiceNone
	Int tick = 0
	Float fightOverFor = 0.0
	Actor savior = None
	While choice < 0 && bDowned
		Utility.Wait(0.2)
		tick += 1
		choice = RavenNative.PollDownedChoice()
		If choice < 0 && !player.IsBleedingOut() && !player.IsDead()
			RavenNative.Log("Player left bleedout without a choice; cleaning up", 2)
			choice = kChoiceLeftBleedout
		EndIf
		If choice < 0 && tick % 2 == 0
			If rescuing
				savior = CheckRescuers(rescuers, player, tick)
				If savior
					choice = kChoiceFollowerHelped
				EndIf
			EndIf
			If choice < 0 && checkWin
				If !RavenNative.IsFightOver(winRadius)
					sawFight = True
					fightOverFor = 0.0
				ElseIf sawFight
					fightOverFor += 0.4
					If fightOverFor >= 2.0
						choice = kChoiceFollowersWon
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

	If choice == kChoiceForgottenDeath
		If player.GetItemCount(ForgottenDeath) > 0
			player.RemoveItem(ForgottenDeath, 1, True)
			PlayForgottenDeathEffects(player)
			RavenNative.Log("Used a Forgotten Death (" + player.GetItemCount(ForgottenDeath) + " left)", 1)
			GetUpWithHelp(None, "A Forgotten Death brought you back")
		Else
			RavenNative.Log("Forgotten Death chosen but none left; respawning", 2)
			DoRespawn(dest)
		EndIf
	ElseIf choice == kChoiceRespawn || choice == kChoiceTimerExpired
		If choice == kChoiceTimerExpired
			RavenNative.Log("Timer ran out; respawning", 1)
		Else
			RavenNative.Log("Chose Respawn", 1)
		EndIf
		DoRespawn(dest)
	ElseIf choice == kChoicePayThePrice
		PayThePrice(price)
	ElseIf choice == kChoiceFollowerHelped
		String name = savior.GetLeveledActorBase().GetName()
		RavenNative.Log("Revived by follower " + name, 1)
		GetUpWithHelp(savior, name + " got you back on your feet")
	ElseIf choice == kChoiceFollowersWon
		RavenNative.Log("Followers won the fight", 1)
		GetUpWithHelp(None, "Your companions won the fight")
	ElseIf choice == kChoiceLeftBleedout
		ExitDowned(False)
		HealFoes()
		RavenNative.Notify("You got back up", "", "getup")
	Else
		RavenNative.Log("Downed state ended elsewhere (choice " + choice + "); nothing to do", 2)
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
		If ReviveTopic && RavenNative.GetBool("bFollowerLines")
			akHelper.Say(ReviveTopic)
		EndIf
	EndIf
	Float share = RavenNative.GetFloat("fReviveHealth") / 100.0
	If share < 0.25
		share = 0.25
	EndIf
	Float now = player.GetActorValue("Health")
	Float most = RavenNative.GetMaxHealth(player)
	Float target = most * share
	RavenNative.Log("Getting up: health " + now + " of " + most + ", setting " + target, 1)
	If target > now
		player.RestoreActorValue("Health", target - now)
	ElseIf now > target
		player.DamageActorValue("Health", now - target)
	EndIf
	ExitDowned(False)
	HealFoes()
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
	RavenNative.Notify(asTitle, TollText(toll), "getup")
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
	iRescueState = new Int[3]
	kRescueFoe = new Actor[3]
	iRescuer = -1
	fRescueDone = 0.0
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
	RavenNative.WatchRescuers(akOut)
	RavenNative.Log("Rescue: " + i + " follower(s) running: " + names, 1)
	Return True
EndFunction

Actor Function CheckRescuers(Actor[] akRescuers, Actor akPlayer, Int aiTick)
{Called every 0.4 s while down. Returns the follower who finished getting the player up, or None.
The first follower in reach kneels for fReviveSeconds. A hit sends it to fight that attacker; once the attacker is dead or gone, it runs back and starts over.}
	Float reach = 200.0
	Float needed = RavenNative.GetFloat("fReviveSeconds")
	Int i = 0
	While i < akRescuers.Length
		Actor a = akRescuers[i]
		If a && !a.IsDead() && !a.IsBleedingOut()
			If iRescueState[i] == kRescueFighting
				CheckRescuerFight(i, a)
			ElseIf iRescueState[i] == kRescueGettingUp
				Actor foe = RavenNative.TakeRescuerAttacker(a)
				If foe
					InterruptRescue(i, a, foe)
				Else
					If a.IsInCombat()
						a.StopCombat()
					EndIf
					fRescueDone += 0.4
					If fRescueDone >= needed
						FinishRescue(a)
						Return a
					EndIf
					RavenNative.ShowRescueProgress(a.GetLeveledActorBase().GetName(), fRescueDone / needed)
				EndIf
			ElseIf iRescuer < 0 && a.GetDistance(akPlayer) <= reach
				If needed <= 0.0
					Return a
				EndIf
				BeginRescue(i, a, akPlayer)
			Else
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
		ElseIf a && iRescuer == i
			RavenNative.Log("Rescue: " + a.GetLeveledActorBase().GetName() + " went down while getting you up", 1)
			iRescuer = -1
			iRescueState[i] = kRescueRunning
			RavenNative.ShowRescueProgress("", -1.0)
		EndIf
		i += 1
	EndWhile
	Return None
EndFunction

Function BeginRescue(Int aiIndex, Actor akRescuer, Actor akPlayer)
{akRescuer reached the player: kneels and starts the fReviveSeconds count. Hits taken on the way do not count.}
	RavenNative.TakeRescuerAttacker(akRescuer)
	iRescueState[aiIndex] = kRescueGettingUp
	iRescuer = aiIndex
	fRescueDone = 0.0
	akRescuer.StopCombat()
	akRescuer.SetLookAt(akPlayer)
	Idle kneel = Game.GetFormFromFile(0x000E8E52, "Skyrim.esm") as Idle
	If kneel
		akRescuer.PlayIdle(kneel)
	EndIf
	String name = akRescuer.GetLeveledActorBase().GetName()
	RavenNative.ShowRescueProgress(name, 0.0)
	RavenNative.Log("Rescue: " + name + " is getting you up", 1)
EndFunction

Function FinishRescue(Actor akRescuer)
{The count is over: akRescuer stands up from kneeling.}
	RavenNative.ShowRescueProgress("", -1.0)
	Idle stand = Game.GetFormFromFile(0x000E8E53, "Skyrim.esm") as Idle
	If stand
		akRescuer.PlayIdle(stand)
	EndIf
EndFunction

Function InterruptRescue(Int aiIndex, Actor akRescuer, Actor akFoe)
{akRescuer was hit while getting the player up: it leaves the rescue package and fights akFoe.}
	iRescueState[aiIndex] = kRescueFighting
	kRescueFoe[aiIndex] = akFoe
	iRescuer = -1
	fRescueDone = 0.0
	RavenNative.ShowRescueProgress("", -1.0)
	akRescuer.ClearLookAt()
	(RescueQuest.GetAlias(aiIndex) as ReferenceAlias).Clear()
	akRescuer.EvaluatePackage()
	akRescuer.StartCombat(akFoe)
	RavenNative.Log("Rescue: " + akRescuer.GetLeveledActorBase().GetName() + " was hit by " + akFoe.GetLeveledActorBase().GetName() + "; fighting back", 1)
EndFunction

Function CheckRescuerFight(Int aiIndex, Actor akRescuer)
{Back to the rescue once the attacker is dead, down, disabled or unloaded; until then it keeps fighting it.}
	Actor foe = kRescueFoe[aiIndex]
	If foe && !foe.IsDead() && !foe.IsBleedingOut() && !foe.IsDisabled() && foe.Is3DLoaded()
		If !akRescuer.IsInCombat()
			akRescuer.StartCombat(foe)
		EndIf
		Return
	EndIf
	kRescueFoe[aiIndex] = None
	iRescueState[aiIndex] = kRescueRunning
	(RescueQuest.GetAlias(aiIndex) as ReferenceAlias).ForceRefTo(akRescuer)
	akRescuer.StopCombat()
	akRescuer.EvaluatePackage()
	RavenNative.TakeRescuerAttacker(akRescuer)
	RavenNative.Log("Rescue: " + akRescuer.GetLeveledActorBase().GetName() + " is coming back", 1)
EndFunction

Function ClearRescue(Actor[] akRescuers)
	RavenNative.ShowRescueProgress("", -1.0)
	RavenNative.WatchRescuers(new Actor[1])
	iRescuer = -1
	Int i = 0
	While i < akRescuers.Length
		(RescueQuest.GetAlias(i) as ReferenceAlias).Clear()
		If akRescuers[i]
			akRescuers[i].ClearLookAt()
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

	HealFoes() ; before combat stops and before the move, so a faraway respawn still heals them
	player.StopCombat()
	player.StopCombatAlarm()
	ExitDowned(True)
	Int waited = 0
	While player.IsBleedingOut() && waited < 15
		Utility.Wait(0.2)
		waited += 1
	EndWhile
	If aiDest >= 0 && aiDest != kDestWhereFell && aiDest < kDestCount
		DropBackpack()
		bRespawning = True
		player.MoveTo(Markers[aiDest])
		bRecentSpotSet = False
		bWasInterior = player.IsInInterior()
		kConfirmedLoc = player.GetCurrentLocation()
		bConfirmedSet = True
		bPending = False
	EndIf

	If RavenNative.GetBool("bRestoreNeeds") && RavenNative.HasPatch("smi")
		RavenPatchSMI.RestoreNeeds()
	EndIf
	If RavenNative.GetBool("bClearInjuries") && RavenNative.HasPatch("bnb")
		RavenPatchBnB.ClearInjuries(player)
	EndIf

	Utility.Wait(1.0)
	bRespawning = False
	If fadeHold
		fadeHold.PopTo(fadeBack)
	EndIf
	RavenNative.Log("Respawned at " + LabelFor(aiDest), 1)
	MarkFoe(True)
	TollGlobal.SetValue(0)
	fTollDecayHoursBanked = 0.0
	RavenNative.EndBleedoutCamera()
	RavenNative.RefreshHands()
	RavenNative.Notify("The Raven carried you back", LabelFor(aiDest), "respawn")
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
	RavenNative.TrackEffect("Shaken", fShakenUntil)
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
		RavenNative.TrackEffect("Shaken", 0.0)
		RavenNative.Log("Shaken wore off", 1)
	EndIf
EndFunction

Function HealFoes()
{Falling in a fight has a price: enemies fighting the player heal fFoeHeal % of their maximum Health (0 = off), on every way out of the downed state: getting up, and respawning (before the move).}
	Float percent = RavenNative.GetFloat("fFoeHeal")
	If percent > 0.0
		RavenNative.HealFoes(percent)
	EndIf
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
		RavenNative.Notify("The Raven's Toll eases", TollText(toll), "toll")
	EndIf
EndFunction

Function NotifySaved(Int aiIndex)
{Shows that a respawn destination was saved. The last location has its own notice in CheckPendingLocation.}
	RavenNative.Notify("Respawn point saved", LabelFor(aiIndex), "saved" + aiIndex)
EndFunction

String Function LabelFor(Int aiIndex)
{"<destination>: <place>", e.g. "Last bed: Whiterun". The names come from the plugin.}
	If aiIndex < 0 || aiIndex >= kDestCount
		Return RavenNative.DestinationName(kDestWhereFell)
	EndIf
	Return RavenNative.DestinationName(aiIndex) + ": " + RavenNative.PlaceName(Markers[aiIndex])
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
	While i < kDestCount
		UpdateLabel(i)
		i += 1
	EndWhile
	RavenNative.SetLatestRest(iLatestRest)
EndFunction

Function PayThePrice(Int aiPrice)
{Gets up where you fell. The gold becomes debt (it adds up), the Health penalty stays until the whole debt is paid. Works at the Toll limit, which it still raises.}
	Int debt = DebtGlobal.GetValueInt() + aiPrice
	DebtGlobal.SetValue(debt)
	MarkFoe(True)
	RavenNative.Log("Paid the price: " + aiPrice + " gold added, debt now " + debt, 1)
	ApplyPrice()
	GetUpWithHelp(None, "The Raven will collect its price")
	RavenNative.Notify("You owe Death " + debt + " gold", "Pay it in the Raven menu or to a temple priest", "debt")
EndFunction

Function ApplyPrice()
{Sets the price's magnitude to fPriceHealthPercent % of base Health and (re)adds the ability so the new value is used.}
	If !PriceSpell
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Float base = player.GetBaseActorValue("Health")
	Float magnitude = base * RavenNative.GetFloat("fPriceHealthPercent") / 100.0
	PriceSpell.SetNthEffectMagnitude(0, magnitude)
	If player.HasSpell(PriceSpell)
		player.RemoveSpell(PriceSpell)
	EndIf
	player.AddSpell(PriceSpell, False)
	fPricedHealthBase = base
	RavenNative.Log("Price: " + magnitude as Int + " less maximum Health", 0)
EndFunction

Function CheckPrice()
{Removes the penalty once the debt is paid; follows base Health changes (level ups) while it lasts. Also keeps the priest's Toll price current.}
	Actor player = Game.GetPlayer()
	If TollPriceGlobal
		TollPriceGlobal.SetValue((TollGlobal.GetValueInt() * player.GetLevel() * RavenNative.GetFloat("fTollPriestGoldPerLevel")) as Int)
	EndIf
	If !PriceSpell || !DebtGlobal
		Return
	EndIf
	If DebtGlobal.GetValueInt() <= 0
		If player.HasSpell(PriceSpell)
			player.RemoveSpell(PriceSpell)
			RavenNative.Log("Debt paid: Health penalty removed", 1)
			RavenNative.Notify("The Raven's price is paid", "Your strength returns", "debt")
		EndIf
	ElseIf !player.HasSpell(PriceSpell) || player.GetBaseActorValue("Health") != fPricedHealthBase
		ApplyPrice()
	EndIf
EndFunction

Function PayDebtFromMenu()
{Pays as much of the debt as the gold carried allows.}
	Actor player = Game.GetPlayer()
	MiscObject gold = Game.GetFormFromFile(0x0000000F, "Skyrim.esm") as MiscObject
	Int debt = DebtGlobal.GetValueInt()
	Int pay = player.GetItemCount(gold)
	If pay > debt
		pay = debt
	EndIf
	If pay <= 0
		RavenNative.Notify("Nothing paid", "No debt or no gold", "debt")
		Return
	EndIf
	player.RemoveItem(gold, pay)
	DebtGlobal.SetValue(debt - pay)
	RavenNative.Log("Paid " + pay + " gold of the debt from the menu; " + (debt - pay) + " left", 1)
	If debt - pay > 0
		RavenNative.Notify("Paid " + pay + " gold", "You still owe " + (debt - pay), "debt")
	EndIf
	CheckPrice()
EndFunction

Function RememberFoe()
{The enemy that hit the player in the last fBlameSeconds (real time) is the one who brought you down; with no hit that recent (a fall, drowning, a trap) no one is. With iVengeanceAfter 1 every fall marks it at once; otherwise only a death does (MarkFoe from a respawn or the price).}
	kFallFoe = None
	If kLastAttacker && !kLastAttacker.IsDead() && Utility.GetCurrentRealTime() - fLastHitAt <= RavenNative.GetFloat("fBlameSeconds")
		kFallFoe = kLastAttacker
		RavenNative.Log("Brought down by " + kFallFoe.GetLeveledActorBase().GetName(), 1)
	ElseIf kLastAttacker
		RavenNative.Log("No one to blame: the last hit was " + (Utility.GetCurrentRealTime() - fLastHitAt) as Int + " s before the fall", 1)
	EndIf
	If RavenNative.GetInt("iVengeanceAfter") == 1
		MarkFoe(False)
	EndIf
EndFunction

Function MarkFoe(Bool abDeath)
{Makes the one who brought you down the target of Vengeance, with a tracked Misc marker on them. A death with no foe (a fall, drowning, a trap) clears the old target: an accident leaves no one to avenge.}
	If !abDeath && !kFallFoe
		Return
	EndIf
	kFoe = kFallFoe
	kFallFoe = None
	If !VengeanceQuest
		Return
	EndIf
	If VengeanceQuest.IsRunning()
		VengeanceQuest.Stop()
	EndIf
	If !kFoe || !RavenNative.GetBool("bVengeance")
		If abDeath
			RavenNative.Log("Vengeance: no one to blame for this death", 1)
		EndIf
		Return
	EndIf
	VengeanceQuest.Start()
	(VengeanceQuest.GetAlias(0) as ReferenceAlias).ForceRefTo(kFoe)
	VengeanceQuest.SetObjectiveDisplayed(10, True, True)
	VengeanceQuest.SetActive(True)
	RavenNative.Log("Vengeance: marked " + kFoe.GetLeveledActorBase().GetName(), 1)
EndFunction

Function EndVengeanceQuest(Bool abDone)
{Takes the Vengeance marker away: completed when you took it, hidden when the foe died some other way or is gone. Stop alone leaves a displayed objective in the journal.}
	If VengeanceQuest && VengeanceQuest.IsRunning()
		If abDone
			VengeanceQuest.SetObjectiveCompleted(10, True)
		Else
			VengeanceQuest.SetObjectiveDisplayed(10, False)
		EndIf
		VengeanceQuest.Stop()
	EndIf
EndFunction

Function CheckVengeance()
{When the foe dies by the player's hand: Vengeance for fVengeanceHours and level x fVengeanceGoldPerLevel gold. Takes Vengeance away when its time is up. A foe that is gone (its reference deleted by a cell reset, disabled, or an empty alias) ends the quest, so no objective points at "[...]". An objective that an older version left displayed on a stopped quest is hidden.}
	Actor player = Game.GetPlayer()
	If VengeanceSpell && player.HasSpell(VengeanceSpell) && (Utility.GetCurrentGameTime() >= fVengeanceUntil || !RavenNative.GetBool("bVengeance"))
		player.RemoveSpell(VengeanceSpell)
		RavenNative.TrackEffect("Vengeance", 0.0)
		RavenNative.Log("Vengeance wore off", 1)
	EndIf
	If VengeanceQuest && !VengeanceQuest.IsRunning() && VengeanceQuest.IsObjectiveDisplayed(10) && !VengeanceQuest.IsObjectiveCompleted(10)
		RavenNative.Log("Vengeance: stale objective left in the journal; removed", 1)
		VengeanceQuest.Start()
		VengeanceQuest.SetObjectiveDisplayed(10, False)
		VengeanceQuest.Stop()
	EndIf
	If VengeanceQuest && VengeanceQuest.IsRunning()
		Actor marked = (VengeanceQuest.GetAlias(0) as ReferenceAlias).GetActorReference()
		If !kFoe || !marked || marked != kFoe || kFoe.IsDisabled()
			RavenNative.Log("Vengeance: the foe is gone (despawned, disabled or forgotten); marker removed", 1)
			kFoe = None
			EndVengeanceQuest(False)
			Return
		EndIf
	EndIf
	If !kFoe || !kFoe.IsDead()
		Return
	EndIf
	Actor foe = kFoe
	kFoe = None
	If foe.GetKiller() != player || !RavenNative.GetBool("bVengeance") || !VengeanceSpell
		RavenNative.Log("Foe died, not by your hand: no Vengeance", 1)
		EndVengeanceQuest(False)
		Return
	EndIf
	EndVengeanceQuest(True)
	fVengeanceUntil = Utility.GetCurrentGameTime() + RavenNative.GetFloat("fVengeanceHours") / 24.0
	If !player.HasSpell(VengeanceSpell)
		player.AddSpell(VengeanceSpell, False)
	EndIf
	RavenNative.TrackEffect("Vengeance", fVengeanceUntil)
	Int reward = (foe.GetLevel() * RavenNative.GetFloat("fVengeanceGoldPerLevel")) as Int
	If reward > 0
		player.AddItem(Game.GetFormFromFile(0x0000000F, "Skyrim.esm"), reward, True)
	EndIf
	String name = foe.GetLeveledActorBase().GetName()
	RavenNative.Log("Vengeance on " + name + ": " + reward + " gold", 1)
	RavenNative.Notify("Vengeance", name + " paid for it. " + reward + " gold", "vengeance")
EndFunction

Function DropBackpack()
{Leaves a satchel where you fell with the items you are not wearing whose kind is turned on in the Death page, and fBackpackGoldPercent % of your gold (never quest items). An older satchel is lost. A Misc objective marks it until something is taken from it. The satchel is drawn larger, with a glow (bBackpackGlow), so it is easy to spot.}
	If !RavenNative.GetBool("bBackpack") || !BackpackBase || !BackpackQuest
		Return
	EndIf
	Actor player = Game.GetPlayer()
	If kBackpack
		kBackpack.Delete()
		kBackpack = None
		RavenNative.SetBackpack(None)
		RavenNative.Log("Backpack: the older satchel is lost", 1)
	EndIf
	ObjectReference bag = player.PlaceAtMe(BackpackBase, 1, True, False)
	Int moved = RavenNative.FillBackpack(bag)
	If moved <= 0
		bag.Delete()
		RavenNative.Log("Backpack: nothing to leave behind", 1)
		Return
	EndIf
	kBackpack = bag
	iBackpackStart = RavenNative.CountItems(bag)
	RavenNative.SetBackpack(bag)
	bag.SetScale(1.75)
	If BackpackGlow && RavenNative.GetBool("bBackpackGlow")
		BackpackGlow.Play(bag, -1.0)
	EndIf
	EndBackpackQuest(False)
	BackpackQuest.Start()
	(BackpackQuest.GetAlias(0) as ReferenceAlias).ForceRefTo(bag)
	BackpackQuest.SetObjectiveDisplayed(10, True, True)
	BackpackQuest.SetActive(True)
	RavenNative.Log("Backpack: " + moved + " kind(s) of items (" + iBackpackStart + " in all) left where you fell, quest running " + BackpackQuest.IsRunning(), 1)
EndFunction

Function EndBackpackQuest(Bool abRecovered)
{Takes the satchel's objective out of the journal and stops its quest, waiting until it has stopped so a new satchel can start it again.}
	If !BackpackQuest || !BackpackQuest.IsRunning()
		Return
	EndIf
	If abRecovered
		BackpackQuest.SetObjectiveCompleted(10, True)
	EndIf
	BackpackQuest.SetObjectiveDisplayed(10, False)
	(BackpackQuest.GetAlias(0) as ReferenceAlias).Clear()
	BackpackQuest.Stop()
	Int waited = 0
	While !BackpackQuest.IsStopped() && waited < 20
		Utility.Wait(0.1)
		waited += 1
	EndWhile
	RavenNative.Log("Backpack: quest stopped " + BackpackQuest.IsStopped(), 1)
EndFunction

Function CheckBackpack()
{Once anything is taken from the satchel: objective done and out of the journal, glow gone. Once it is empty and its menu closed: satchel removed.}
	If !kBackpack
		Return
	EndIf
	Int left = RavenNative.CountItems(kBackpack)
	If left < iBackpackStart && BackpackQuest.IsRunning()
		RavenNative.Log("Backpack: " + (iBackpackStart - left) + " item(s) taken, " + left + " left: belongings recovered", 1)
		If BackpackGlow
			BackpackGlow.Stop(kBackpack)
		EndIf
		EndBackpackQuest(True)
	EndIf
	If left > 0 || RavenNative.IsMenuOpen("ContainerMenu")
		Return
	EndIf
	EndBackpackQuest(True)
	kBackpack.Delete()
	kBackpack = None
	iBackpackStart = 0
	RavenNative.SetBackpack(None)
	RavenNative.Log("Backpack: empty, satchel removed", 1)
EndFunction

Function Cheat(Int aiRequest)
{Runs a button from the Cheats page of the menu: 10 satchel back, 11 Toll to 0, 12 debt forgiven, 13 Shaken removed, 14 Vengeance given, 15 one Forgotten Death given, 16 one Raven Retreat given.}
	Actor player = Game.GetPlayer()
	If aiRequest == kRequestSatchelBack
		If kBackpack
			kBackpack.RemoveAllItems(player, True, True)
			RavenNative.Log("Cheat: satchel items taken back", 1)
			CheckBackpack()
		EndIf
	ElseIf aiRequest == kRequestClearToll
		TollGlobal.SetValue(0)
		fTollDecayHoursBanked = 0.0
		RavenNative.Log("Cheat: Toll cleared", 1)
		RavenNative.Notify("The Raven looks away", TollText(0), "toll")
	ElseIf aiRequest == kRequestForgiveDebt
		If DebtGlobal
			DebtGlobal.SetValue(0)
			RavenNative.Log("Cheat: debt forgiven", 1)
			CheckPrice()
		EndIf
	ElseIf aiRequest == kRequestRemoveShaken
		If ShakenSpell && player.HasSpell(ShakenSpell)
			player.RemoveSpell(ShakenSpell)
			fShakenUntil = 0.0
			RavenNative.TrackEffect("Shaken", 0.0)
			RavenNative.Log("Cheat: Shaken removed", 1)
		EndIf
	ElseIf aiRequest == kRequestGainVengeance
		If VengeanceSpell
			fVengeanceUntil = Utility.GetCurrentGameTime() + RavenNative.GetFloat("fVengeanceHours") / 24.0
			If !player.HasSpell(VengeanceSpell)
				player.AddSpell(VengeanceSpell, False)
			EndIf
			RavenNative.TrackEffect("Vengeance", fVengeanceUntil)
			RavenNative.Log("Cheat: Vengeance given", 1)
		EndIf
	ElseIf aiRequest == kRequestGiveForgottenDeath
		player.AddItem(ForgottenDeath, 1)
		RavenNative.Log("Cheat: Forgotten Death given", 1)
	ElseIf aiRequest == kRequestGiveRavenRetreat && RavenRetreat
		player.AddItem(RavenRetreat, 1)
		RavenNative.Log("Cheat: Raven Retreat given", 1)
	EndIf
EndFunction

Int Function WoundLevelFor(Int aiToll)
{0 with no Toll, then 1 minor, 2 major, 3 critical: thirds of iTollLimit, critical at the limit.}
	If aiToll <= 0
		Return 0
	EndIf
	Int limit = RavenNative.GetInt("iTollLimit")
	If limit < 1
		limit = 3
	EndIf
	Int level = (3 * aiToll + limit - 1) / limit
	If level > 3
		level = 3
	ElseIf level < 1
		level = 1
	EndIf
	Return level
EndFunction

Function CheckWounds()
{Keeps the wound that matches Raven's Toll (iTollWounds: 0 off, 1 on but off while Blade and Blunt is active so its injuries keep working, 2 on also with Blade and Blunt). The wound follows the Toll, so rest and a priest's offering heal it too.}
	Int mode = RavenNative.GetInt("iTollWounds")
	Bool on = mode == 2 || (mode == 1 && !RavenNative.IsPluginLoaded("BladeAndBlunt.esp"))
	Int level = 0
	If on
		level = WoundLevelFor(TollGlobal.GetValueInt())
	EndIf
	Actor player = Game.GetPlayer()
	Float base = player.GetBaseActorValue("Health")
	If level == iWoundLevel && (level == 0 || base == fWoundBase)
		Return
	EndIf
	Int i = 1
	While i <= 3
		Spell wound = Game.GetFormFromFile(0x82A + i, "Raven.esp") as Spell
		If wound && player.HasSpell(wound)
			player.RemoveSpell(wound)
		EndIf
		i += 1
	EndWhile
	Int before = iWoundLevel
	iWoundLevel = level
	fWoundBase = base
	If level == 0
		RavenNative.Log("Wounds healed", 1)
		If before > 0
			RavenNative.Notify("Your wounds have healed", "Raven's Toll is clear", "toll")
		EndIf
		Return
	EndIf
	Spell current = Game.GetFormFromFile(0x82A + level, "Raven.esp") as Spell
	If !current
		Return
	EndIf
	Float pct = RavenNative.GetFloat("fWoundMinor")
	String name = "Minor Wound"
	If level == 2
		pct = RavenNative.GetFloat("fWoundMajor")
		name = "Major Wound"
	ElseIf level == 3
		pct = RavenNative.GetFloat("fWoundCritical")
		name = "Critical Wound"
	EndIf
	current.SetNthEffectMagnitude(0, base * pct / 100.0)
	player.AddSpell(current, False)
	RavenNative.Log(name + ": -" + pct + "% of base Health (" + base * pct / 100.0 + ")", 1)
	If level > before
		RavenNative.Notify(name, "-" + (pct as Int) + "% maximum Health until the Toll eases", "toll")
	EndIf
EndFunction
