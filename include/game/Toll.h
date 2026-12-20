#pragma once

namespace Raven
{
	/// @brief Raven's Toll, the debt and the priest's price, kept in Raven.esp globals.
	class Toll
	{
	public:
		/// @brief Get-ups with help since the last respawn (global RavenToll, 0x803 in Raven.esp).
		static int Current();
		/// @brief The iTollLimit setting, at least 1.
		static int Limit();
		static bool Available();
		/// @brief Followers and items can still get the player up (Rules::CanBeHelped with the current values).
		static bool CanBeHelped();

		/// @brief Gold owed for "Respawn here and pay the price" (global RavenDebt, 0x810 in Raven.esp).
		static int Debt();
		/// @brief Gold a temple priest asks to ease the Toll to 0 (global RavenTollPrice, 0x811).
		static int PriestPrice();

		/// @brief Copies iTollLimit into the RavenTollLimit global (0x804) on the game thread.
		static void SyncLimit();

	private:
		static RE::TESGlobal* Global(RE::FormID a_localID);
		static int Value(RE::FormID a_localID);

		static constexpr RE::FormID kToll = 0x803;
		static constexpr RE::FormID kLimit = 0x804;
		static constexpr RE::FormID kDebt = 0x810;
		static constexpr RE::FormID kPriestPrice = 0x811;
	};
}
