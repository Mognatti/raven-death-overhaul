Scriptname RavenTIFEaseTollOffer extends TopicInfo Hidden
{Temple priest line "For an offering...": shows the price of easing the Toll (RavenTollPrice) as a toll notification. The game does not fill <Global=...> in response text, so the price cannot go in the line itself.}

Function Fragment_0(ObjectReference akSpeakerRef)
	GlobalVariable price = Game.GetFormFromFile(0x00000811, "Raven.esp") as GlobalVariable
	MiscObject gold = Game.GetFormFromFile(0x0000000F, "Skyrim.esm") as MiscObject
	Int cost = price.GetValueInt()
	Int carried = Game.GetPlayer().GetItemCount(gold)
	RavenNative.Notify("Offering: " + cost + " gold", "You carry " + carried + " gold", "toll")
EndFunction
