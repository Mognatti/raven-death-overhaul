#include "core/Rules.h"

namespace Raven
{
	bool Rules::CanBeHelped(int a_toll, int a_limit, bool a_noLimit)
	{
		return a_noLimit || a_toll < a_limit;
	}

	bool Rules::CanUseForgottenDeath(int a_carried, bool a_canBeHelped, int a_debt)
	{
		return a_carried > 0 && a_canBeHelped && a_debt == 0;
	}

	int Rules::PriceInGold(int a_level, float a_goldPerLevel)
	{
		return static_cast<int>(static_cast<float>(a_level) * a_goldPerLevel);
	}

	std::string Rules::PayLabel(int a_price, int a_healthPercent, int a_debt)
	{
		std::string text = std::to_string(a_price) + " gold and " + std::to_string(a_healthPercent) + "% Health, until paid";
		if (a_debt > 0) {
			text += " (you owe " + std::to_string(a_debt) + ")";
		}
		return text;
	}

	std::string Rules::PlaceName(const char* a_location, const char* a_cell)
	{
		if (a_location && *a_location) {
			return a_location;
		}
		if (a_cell && *a_cell) {
			return a_cell;
		}
		return "the wilds";
	}
}
