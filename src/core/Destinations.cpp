#include "core/Destinations.h"

namespace Raven
{
	bool Destinations::Valid(Destination a_destination)
	{
		const auto index = ToInt(a_destination);
		return index >= 0 && index < kDestinationCount;
	}

	void Destinations::SetLabel(Destination a_destination, std::string a_label)
	{
		if (!Valid(a_destination)) {
			return;
		}
		std::lock_guard lock(s_lock);
		s_labels[ToInt(a_destination)] = std::move(a_label);
	}

	std::string Destinations::Label(Destination a_destination)
	{
		if (!Valid(a_destination)) {
			return {};
		}
		std::lock_guard lock(s_lock);
		return s_labels[ToInt(a_destination)];
	}

	bool Destinations::Known(Destination a_destination)
	{
		return !Label(a_destination).empty();
	}

	void Destinations::SetLatestRest(Destination a_destination)
	{
		if (a_destination == Destination::kBed || a_destination == Destination::kCheckpoint) {
			std::lock_guard lock(s_lock);
			s_latestRest = a_destination;
		}
	}

	Destination Destinations::Pick(int a_preferred, bool a_allowWhereFell)
	{
		if (a_preferred == kRespawnLatestRest || a_preferred == ToInt(Destination::kBed)) {
			Destination latest;
			{
				std::lock_guard lock(s_lock);
				latest = s_latestRest;
			}
			const auto other = latest == Destination::kBed ? Destination::kCheckpoint : Destination::kBed;
			a_preferred = ToInt(Known(latest) ? latest : other);
		}
		auto preferred = static_cast<Destination>(a_preferred);
		if (preferred == Destination::kWhereFell) {
			if (a_allowWhereFell) {
				return Destination::kWhereFell;
			}
			preferred = Destination::kBed;
		}
		if (Valid(preferred) && Known(preferred)) {
			return preferred;
		}
		for (const auto fallback : { Destination::kCheckpoint, Destination::kBed, Destination::kInn, Destination::kLocation }) {
			if (Known(fallback)) {
				return fallback;
			}
		}
		return Destination::kWhereFell;
	}
}
