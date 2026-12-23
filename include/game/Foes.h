#pragma once

namespace Raven
{
	/// @brief The enemies around a fall.
	class Foes
	{
	public:
		/// @brief Heals every loaded actor in combat and hostile to the player by a_percent of its maximum Health
		/// (fFoeHeal), as a price for falling in a fight: on getting up and on respawning.
		/// @return How many were healed.
		static int Heal(float a_percent);
	};
}
