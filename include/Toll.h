#pragma once

namespace Raven::Toll
{
	/// @brief Get-ups with help since the last respawn (global RavenToll, 0x803 in Raven.esp).
	int  Current();
	/// @brief The iTollLimit setting.
	int  Limit();
	bool Available();

	/// @brief Gold owed for "Respawn here and pay the price" (global RavenDebt, 0x810 in Raven.esp).
	int Debt();
	/// @brief Gold a temple priest asks to ease the Toll to 0 (global RavenTollPrice, 0x811).
	int PriestPrice();

	/// @brief Copies iTollLimit into the RavenTollLimit global (0x804) on the game thread.
	void SyncLimit();
}
