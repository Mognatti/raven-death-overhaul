#pragma once

namespace Raven::Hands
{
	/// @brief Notes what is in each hand (weapon or spell) when the player falls, so getting up can give
	/// it back even if the fall took it away. Game thread.
	void Remember();

	/// @brief Clears a stuck attack state and casting, then unequips and re-equips the weapons in the
	/// player's hands. After a scripted exit from bleedout the right hand could stop attacking and
	/// refuse equip changes. A spell or weapon that Remember() saw and that is no longer in its hand is
	/// equipped again. Game thread.
	void Refresh();
}
