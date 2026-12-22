/// Unit tests for the engine-free rules in src/core. Run: g++ -std=c++23 -Iinclude tests/core_tests.cpp src/core/*.cpp && ./a.out
#include <cstdio>
#include <cstdlib>

#include "core/Destinations.h"
#include "core/Rules.h"

namespace
{
	int g_failures = 0;

	void Check(bool a_ok, const char* a_what)
	{
		if (!a_ok) {
			std::printf("FAIL: %s\n", a_what);
			++g_failures;
		}
	}

	void Reset()
	{
		for (int i = 0; i < Raven::kDestinationCount; ++i) {
			Raven::Destinations::SetLabel(static_cast<Raven::Destination>(i), "");
		}
	}
}

int main()
{
	using Raven::Destination;
	using Raven::Destinations;
	using Raven::Rules;

	Reset();
	Check(Destinations::Pick(0, false) == Destination::kWhereFell, "nothing known: where you fell");
	Destinations::SetLabel(Destination::kLocation, "Last location: Riverwood");
	Check(Destinations::Pick(0, false) == Destination::kLocation, "bed unknown: falls back to location");
	Destinations::SetLabel(Destination::kInn, "Last inn: Sleeping Giant");
	Check(Destinations::Pick(0, false) == Destination::kInn, "inn comes before location");
	Destinations::SetLabel(Destination::kCheckpoint, "Checkpoint: Bleak Falls");
	Check(Destinations::Pick(1, false) == Destination::kLocation, "known preference wins");
	Check(Destinations::Pick(0, false) == Destination::kCheckpoint, "checkpoint is the first fallback");
	Check(Destinations::Pick(3, true) == Destination::kWhereFell, "where you fell when allowed");
	Destinations::SetLabel(Destination::kBed, "Last bed: Breezehome");
	Check(Destinations::Pick(3, false) == Destination::kBed, "where you fell not allowed: bed");
	Check(Destinations::Pick(42, false) == Destination::kCheckpoint, "bad preference uses the fallbacks");
	Destinations::SetLatestRest(Destination::kBed);
	Check(Destinations::Pick(Raven::kRespawnLatestRest, false) == Destination::kBed, "latest rest: slept last");
	Destinations::SetLatestRest(Destination::kCheckpoint);
	Check(Destinations::Pick(Raven::kRespawnLatestRest, false) == Destination::kCheckpoint, "latest rest: checkpoint last");
	Check(Destinations::Pick(0, false) == Destination::kCheckpoint, "last bed: a newer Raven Retreat wins");
	Check(Destinations::Pick(3, false) == Destination::kBed, "where you fell not allowed: still the bed");
	Destinations::SetLabel(Destination::kCheckpoint, "");
	Check(Destinations::Pick(Raven::kRespawnLatestRest, false) == Destination::kBed, "latest rest unknown: the other one");

	Check(Rules::CanBeHelped(2, 3, false), "under the limit");
	Check(!Rules::CanBeHelped(3, 3, false), "at the limit");
	Check(Rules::CanBeHelped(9, 3, true), "no limit");
	Check(Rules::CanUseForgottenDeath(1, true, 0), "can use FD");
	Check(!Rules::CanUseForgottenDeath(1, true, 5), "debt blocks FD");
	Check(!Rules::CanUseForgottenDeath(0, true, 0), "none carried");
	Check(Rules::PriceInGold(10, 50.0f) == 500, "price");
	Check(Rules::PayLabel(500, 10, 0) == "500 gold and 10% Health, until paid", "pay label");
	Check(Rules::PayLabel(500, 10, 200) == "500 gold and 10% Health, until paid (you owe 200)", "pay label with debt");
	Check(Rules::ItemsToDrop(100, 20.0f, 0.99f) == 20, "20% of 100");
	Check(Rules::ItemsToDrop(1, 20.0f, 0.1f) == 1, "single item, lucky roll drops");
	Check(Rules::ItemsToDrop(1, 20.0f, 0.5f) == 0, "single item, roll over 20% stays");
	Check(Rules::ItemsToDrop(7, 50.0f, 0.4f) == 4, "half of 7, fraction rounded up");
	Check(Rules::ItemsToDrop(7, 50.0f, 0.6f) == 3, "half of 7, fraction dropped");
	Check(Rules::ItemsToDrop(5, 100.0f, 0.99f) == 5, "100% takes all");
	Check(Rules::ItemsToDrop(5, 0.0f, 0.0f) == 0, "0% takes none");
	Check(Rules::ItemsToDrop(0, 50.0f, 0.0f) == 0, "empty stack");
	Check(Rules::PlaceName("Whiterun", "Breezehome") == "Whiterun", "location name first");
	Check(Rules::PlaceName("", "Breezehome") == "Breezehome", "cell name next");
	Check(Rules::PlaceName(nullptr, "") == "the wilds", "nothing: the wilds");

	std::printf(g_failures ? "%d failure(s)\n" : "All core tests passed\n", g_failures);
	return g_failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
