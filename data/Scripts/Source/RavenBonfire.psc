Scriptname RavenBonfire extends ObjectReference
{Raven's Fire, the checkpoint's fire (ACTI RavenBonfire): activating it opens the fire's menu on the player alias.}

Event OnActivate(ObjectReference akActionRef)
	If akActionRef != Game.GetPlayer()
		Return
	EndIf
	Quest raven = Game.GetFormFromFile(0x00000800, "Raven.esp") as Quest
	RavenPlayerAlias player = None
	If raven
		player = raven.GetAlias(0) as RavenPlayerAlias
	EndIf
	If player
		player.OpenBonfire(self)
	EndIf
EndEvent
