Scriptname RavenPatchCampfire Hidden
{Raven patch for Campfire: cooking at Raven's Fire. Installed by the FOMOD with Raven - Campfire.esp; Raven calls it only when RavenNative.HasPatch("campfire") is true.}

Function Cook(ObjectReference akFire) Global
{Opens Campfire's campfire cooking menu at akFire: places RavenBonfireCook (Raven - Campfire.esp 0x802, an invisible furniture with Campfire's campfire crafting keywords), tells Campfire a lit fire is in use (the globals its own campfire sets) and removes the furniture when you leave it.}
	Actor player = Game.GetPlayer()
	Furniture station = Game.GetFormFromFile(0x00000802, "Raven - Campfire.esp") as Furniture
	GlobalVariable fireSize = Game.GetFormFromFile(0x00CC0E0C, "Update.esm") as GlobalVariable ; _Camp_LastUsedCampfireSize, from Campfire.esm
	GlobalVariable fireStage = Game.GetFormFromFile(0x00CC0E0D, "Update.esm") as GlobalVariable ; _Camp_LastUsedCampfireStage
	GlobalVariable canCook = Game.GetFormFromFile(0x00CC0D01, "Update.esm") as GlobalVariable ; CampfireCanCookFood
	If !station || !akFire
		Return
	EndIf
	ObjectReference spot = akFire.PlaceAtMe(station)
	Utility.Wait(0.2)
	If fireSize
		fireSize.SetValue(5)
	EndIf
	If fireStage
		fireStage.SetValue(2)
	EndIf
	If canCook
		canCook.SetValue(1)
	EndIf
	If spot
		spot.Activate(player)
		Utility.Wait(0.5)
		While spot.IsFurnitureInUse()
			Utility.Wait(0.5)
		EndWhile
		Utility.Wait(0.5)
		spot.Disable()
		spot.Delete()
	EndIf
	If fireSize
		fireSize.SetValue(0)
	EndIf
	If fireStage
		fireStage.SetValue(0)
	EndIf
	If canCook
		canCook.SetValue(0)
	EndIf
	RavenNative.Log("Cooked at Raven's Fire (Campfire patch)", 1)
EndFunction
