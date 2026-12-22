#pragma once

#include <cstdint>

namespace Raven
{
	/// @brief Respawn destinations. The numbers are shared with RavenPlayerAlias.psc (Markers[], kDest* constants) and iRespawnDestination.
	enum class Destination : std::int32_t
	{
		kBed = 0,
		kLocation = 1,
		kInn = 2,
		kWhereFell = 3,
		kCheckpoint = 4,
	};

	inline constexpr int kDestinationCount = 5;

	/// @brief iRespawnDestination value that is not a place: "Checkpoint or last bed", whichever was saved last
	/// (bed, Raven Retreat or fire). "Last bed" (0) also takes a newer Raven Retreat checkpoint, but fires do not count.
	inline constexpr int kRespawnLatestRest = 5;

	/// @brief What ended the downed state. 0 to 3 come from the downed menu; the rest are decided by the script.
	/// The numbers are shared with RavenPlayerAlias.psc (kChoice* constants).
	enum class Choice : std::int32_t
	{
		kNone = -1,
		kForgottenDeath = 0,
		kRespawn = 1,
		kTimerExpired = 2,
		kPayThePrice = 3,
		kFollowerHelped = 4,
		kFollowersWon = 5,
		kLeftBleedout = 99,
	};

	/// @brief Actions the settings menu queues for the player script, which runs them once the menu is closed.
	/// The numbers are shared with RavenPlayerAlias.psc (kRequest* constants).
	enum class Request : std::int32_t
	{
		kNone = 0,
		kSimulateFall = 1,
		kClearDestinations = 2,
		kPayDebt = 3,
		kSatchelBack = 10,
		kClearToll = 11,
		kForgiveDebt = 12,
		kRemoveShaken = 13,
		kGainVengeance = 14,
		kGiveForgottenDeath = 15,
		kGiveRavenRetreat = 16,
	};

	constexpr std::int32_t ToInt(auto a_value) { return static_cast<std::int32_t>(a_value); }
}
