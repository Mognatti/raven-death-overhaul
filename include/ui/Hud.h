#pragma once

namespace Raven
{
	/// @brief The checkpoint widget on the HUD (Prisma UI, Data/PrismaUI/views/Raven/hud.html): the place of the
	/// current checkpoint, where the menu puts it. Hidden with no checkpoint, in menus, while loading and with the HUD off.
	class Hud : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static void Register();

		/// @brief Queues Update on the game thread. Safe from any thread.
		static void Refresh();

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		/// @brief True when no menu covers the world and the HUD is showing.
		static bool WorldShowing();
		/// @brief "Riverwood" from the checkpoint label "Checkpoint: Riverwood"; empty with no checkpoint.
		static std::string Place();
		/// @brief Sends the widget its state when it changed: after a new checkpoint, a menu, or a setting. Game thread.
		static void Update();
		/// @brief Sends the state again even if unchanged (the page has just loaded).
		static void Resend();
	};
}
