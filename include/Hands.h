#pragma once

namespace Raven::Hands
{
	/// @brief Unequips and re-equips the weapons in the player's hands. After a scripted exit from
	/// bleedout a staff (and other weapons) can stop attacking until re-equipped. Game thread.
	void Refresh();
}
