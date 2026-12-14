Scriptname RavenPatchBnB Hidden
{Raven patch for Blade and Blunt: removes its injuries on respawn. Installed by the FOMOD; Raven calls it only when RavenNative.HasPatch("bnb") is true.}

Function ClearInjuries(Actor akPlayer) Global
{Removes the three Blade and Blunt injury spells (BladeAndBlunt.esp 0x84A, 0x84B, 0x84D).}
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
	RavenNative.Log("Blade and Blunt injuries removed: " + removed + " (Blade and Blunt patch)", 1)
EndFunction
