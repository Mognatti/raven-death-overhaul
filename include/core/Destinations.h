#pragma once

#include <array>
#include <mutex>
#include <string>

#include "core/Types.h"

namespace Raven
{
	/// @brief The respawn destinations the player script has saved, as labels ("Last bed: Whiterun").
	/// An empty label means the destination is not known yet. The script is the source of truth and mirrors
	/// every change here (RavenNative.SetDestinationLabel), so the plugin can choose before the script runs.
	class Destinations
	{
	public:
		static void SetLabel(Destination a_destination, std::string a_label);
		static std::string Label(Destination a_destination);
		static bool Known(Destination a_destination);

		/// @brief Which of the last bed and the checkpoint was saved last (the script mirrors it, also on load).
		static void SetLatestRest(Destination a_destination);

		/// @brief The destination a respawn goes to: the preferred one when known, else checkpoint, bed, inn, location,
		/// and where you fell as the last resort. "Where you fell" as the preference falls back to the bed when not allowed.
		/// "Last bed" and kRespawnLatestRest prefer the newer of the checkpoint and the last bed, then the other one
		/// (with "Last bed", fires do not set the checkpoint, so it only holds a Raven Retreat's).
		static Destination Pick(int a_preferred, bool a_allowWhereFell);

		/// @brief Menu name of each destination, in Destination order.
		static constexpr std::array<const char*, kDestinationCount> kNames{ "Last bed", "Last location", "Last inn", "Where you fell", "Checkpoint" };

		/// @brief Choices of iRespawnDestination: the destinations, then "Checkpoint or last bed" (kRespawnLatestRest).
		static constexpr std::array<const char*, kDestinationCount + 1> kPreferenceNames{ "Last bed", "Last location", "Last inn", "Where you fell", "Checkpoint", "Checkpoint or last bed" };

	private:
		static bool Valid(Destination a_destination);

		static inline std::mutex                                 s_lock;
		static inline std::array<std::string, kDestinationCount> s_labels;
		static inline Destination                                s_latestRest{ Destination::kCheckpoint };
	};
}
