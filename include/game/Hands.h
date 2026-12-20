#pragma once

namespace Raven
{
	/// @brief What the player held when they fell, given back when they get up.
	class Hands
	{
	public:
		/// @brief Notes what is in each hand (weapon or spell) and the voice slot (shout or power) when the player falls, so getting up can give
		/// it back even if the fall took it away. Game thread.
		static void Remember();

		/// @brief Clears a stuck attack state and casting, then unequips and re-equips the weapons in the
		/// player's hands. After a scripted exit from bleedout the right hand could stop attacking and
		/// refuse equip changes. A spell or weapon that Remember() saw and that is no longer in its hand is
		/// equipped again, and so is the shout or power. Game thread.
		static void Refresh();
	};
}
