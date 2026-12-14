Scriptname RavenTIFPayDebt extends TopicInfo Hidden
{Temple priest line "The debt is paid": takes the whole debt in gold and clears RavenDebt. The alias script then removes the Health penalty. The line only shows when the player carries enough gold.}

Function Fragment_0(ObjectReference akSpeakerRef)
	Actor player = Game.GetPlayer()
	GlobalVariable debt = Game.GetFormFromFile(0x00000810, "Raven.esp") as GlobalVariable
	MiscObject gold = Game.GetFormFromFile(0x0000000F, "Skyrim.esm") as MiscObject
	Int owed = debt.GetValueInt()
	If owed > 0 && player.GetItemCount(gold) >= owed
		player.RemoveItem(gold, owed)
		debt.SetValue(0)
		RavenNative.Log("Paid the debt of " + owed + " gold to a priest", 1)
	EndIf
EndFunction
