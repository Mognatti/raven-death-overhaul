#include "core/Rules.h"

#include <algorithm>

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

	int Rules::ItemsToDrop(int a_count, float a_percent, float a_roll)
	{
		if (a_count <= 0) {
			return 0;
		}
		const float exact = static_cast<float>(a_count) * std::clamp(a_percent, 0.0f, 100.0f) / 100.0f;
		const int   whole = static_cast<int>(exact);
		return std::min(a_count, whole + (a_roll < exact - static_cast<float>(whole) ? 1 : 0));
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
