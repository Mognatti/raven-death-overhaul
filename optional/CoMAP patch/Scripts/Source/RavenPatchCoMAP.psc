Scriptname RavenPatchCoMAP Hidden
{Raven patch for CoMAP: a map marker with CoMAP's campfire icon on the checkpoint. Installed by the FOMOD with Raven - CoMAP.esp; Raven calls it only when RavenNative.HasPatch("comap") is true.}

Function Sync(ObjectReference akCheckpoint, Bool abShow) Global
{Moves the marker (Raven - CoMAP.esp 0x800) onto akCheckpoint and shows it, without fast travel. Hidden when abShow is False or the checkpoint is not in Skyrim's own world (an interior, Solstheim, another worldspace), where a Tamriel map marker cannot be.}
	ObjectReference marker = Game.GetFormFromFile(0x00000800, "Raven - CoMAP.esp") as ObjectReference
	WorldSpace tamriel = Game.GetFormFromFile(0x0000003C, "Skyrim.esm") as WorldSpace
	If !marker
		Return
	EndIf
	If abShow && akCheckpoint && tamriel && akCheckpoint.GetWorldSpace() == tamriel
		marker.MoveTo(akCheckpoint)
		marker.Enable()
		marker.AddToMap(False)
		RavenNative.Log("Checkpoint map marker shown (CoMAP patch)", 0)
	Else
		marker.Disable()
		RavenNative.Log("Checkpoint map marker hidden (CoMAP patch)", 0)
	EndIf
EndFunction
