Scriptname RavenTIFEaseToll extends TopicInfo Hidden
{Temple priest line "It is done" (after "Here is the gold."): takes RavenTollPrice in gold, sets the Toll to 0 and shows the toll notification. The line only shows when the player carries enough gold.}

Function Fragment_0(ObjectReference akSpeakerRef)
	Actor player = Game.GetPlayer()
	GlobalVariable toll = Game.GetFormFromFile(0x00000803, "Raven.esp") as GlobalVariable
	GlobalVariable price = Game.GetFormFromFile(0x00000811, "Raven.esp") as GlobalVariable
	MiscObject gold = Game.GetFormFromFile(0x0000000F, "Skyrim.esm") as MiscObject
	Int cost = price.GetValueInt()
	If toll.GetValueInt() > 0 && player.GetItemCount(gold) >= cost
		If cost > 0
			player.RemoveItem(gold, cost)
		EndIf
		toll.SetValue(0)
		RavenNative.Log("A priest eased the Toll to 0 for " + cost + " gold", 1)
		String count = "Raven's Toll 0"
		If !RavenNative.GetBool("bTollNoLimit")
			count += " / " + RavenNative.GetInt("iTollLimit")
		EndIf
		RavenNative.Notify("The Raven looks away", count, "toll")
	EndIf
EndFunction
