#pragma once

namespace Raven::Followers
{
	// Nearest player teammates that can run over and help: alive, not bleeding out, enabled,
	// NPCs (not creatures), not summons. Sorted by distance, at most a_maxCount.
	std::vector<RE::Actor*> FindRescuers(float a_maxDistance, int a_maxCount);

	// True when at least one teammate is still standing within a_radius and no hostile actor
	// in that radius is in combat. Used for "your companions won the fight".
	bool IsFightOver(float a_radius);
}
