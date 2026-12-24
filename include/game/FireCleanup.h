#pragma once

namespace Raven
{
	/// @brief Removes pieces of Raven's Fire left behind by an older checkpoint.
	///
	/// Two placements at once (before v0.53.2, or the tick redoing the fire while a checkpoint was being set) could lose
	/// track of some pieces, so a flame and the green light stayed where the old checkpoint was. A stray piece is a
	/// reference made in game (FF form ID) of RavenBonfire, RavenBonfireLight or the green Dwemer flames that is not
	/// next to the current checkpoint.
	class FireCleanup
	{
	public:
		/// @brief Removes stray pieces in the loaded cells, keeping those within kKeepRadius of a_checkpoint (all of
		/// them when it is None). Its position is read when the removal runs, on the game thread.
		static void Run(RE::TESObjectREFR* a_checkpoint);

		static constexpr float kKeepRadius = 150.0f;  ///< The pieces sit at most ~60 units from the checkpoint marker.
	};
}
