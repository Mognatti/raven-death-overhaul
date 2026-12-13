#pragma once

namespace Raven::Toll
{
	/// @brief Get-ups with help since the last respawn (global RavenToll, 0x803 in Raven.esp).
	int  Current();
	/// @brief The iTollLimit setting.
	int  Limit();
	bool Available();

	/// @brief Sets RavenToll to 0 on the game thread.
	void Reset();

	/// @brief Copies iTollLimit into the RavenTollLimit global (0x804) on the game thread.
	void SyncLimit();
}
