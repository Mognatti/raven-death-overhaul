#pragma once

#include "core/DownedOffer.h"
#include "core/Types.h"

namespace Raven
{
	/// @brief The menu shown while the player is down: Prisma UI when installed, else an SKSE Menu Framework window.
	/// It does not pause the game. The player script polls the choice.
	class DownedMenu
	{
	public:
		static void Register();
		/// @brief Opens the menu, or refreshes the options of the open one without restarting its timer.
		static void Show(DownedOffer a_offer);
		static void Hide();
		/// @brief The choice made so far (Choice::kNone while there is none); also notices the timer running out.
		static Choice Poll();
		static bool IsVisible();
		/// @brief Shows "<name> is getting you up..." with a bar at a_progress (0 to 1); a negative progress hides it.
		static void SetRescue(const std::string& a_name, float a_progress);
		/// @brief After getting up: stops the bleedout camera's looping sound (the heartbeat) and leaves that
		/// camera if the game kept it. Game thread.
		static void EndBleedoutCamera();
	};
}
