#pragma once

namespace Raven::Toll
{
	// Raven's Toll lives in two globals in Raven.esp so other mods (Needs Widget AIO) can read it:
	// RavenToll (0x803), the get-ups with help since the last respawn, and RavenTollLimit (0x804),
	// a copy of iTollLimit.
	int  Current();
	int  Limit();
	bool Available();

	// Sets RavenToll back to 0. Runs on the game thread.
	void Reset();

	// Copies iTollLimit into RavenTollLimit when they differ. Runs on the game thread.
	void SyncLimit();
}
