#pragma once

namespace Raven::Hands
{
	/// @brief Clears a stuck attack state and casting, then unequips and re-equips the weapons in the
	/// player's hands. After a scripted exit from bleedout the right hand could stop attacking and
	/// refuse equip changes. Game thread.
	void Refresh();
}
