#pragma once

#include <string>

namespace Raven
{
	/// @brief What the downed menu offers: the options, their state and their second lines.
	struct DownedOffer
	{
		int         forgottenDeaths = 0;
		bool        canUseForgottenDeath = false;
		std::string respawnLabel;
		bool        showPay = false;
		std::string payLabel;

		bool operator==(const DownedOffer&) const = default;
	};
}
