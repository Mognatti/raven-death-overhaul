Scriptname RavenPatchSMI Hidden
{Raven patch for Survival Mode Improved: resets hunger, cold and fatigue on respawn. Installed by the FOMOD; Raven calls it only when RavenNative.HasPatch("smi") is true.}

Function RestoreNeeds() Global
{Fills hunger, cold and fatigue back up through Survival Mode Improved's API.}
	SurvivalModeImprovedApi.RestoreHungerLevel(100000.0)
	SurvivalModeImprovedApi.RestoreColdLevel(100000.0)
	SurvivalModeImprovedApi.RestoreExhaustionLevel(100000.0)
	RavenNative.Log("Needs restored (Survival Mode Improved patch)", 0)
EndFunction
