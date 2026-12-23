#pragma once

namespace Raven
{
	/// @brief The respawn widget on the HUD (Prisma UI, Data/PrismaUI/views/Raven/hud.html): where you would respawn
	/// now (the destination the menu picks, with its fallbacks) and its place, on the side and spot the menu sets.
	/// Hidden in menus, while loading, on the downed screen, with the SKSE Menu Framework or a time-freezing overlay open,
	/// and with the HUD off.
	class Hud :
		public RE::BSTEventSink<RE::MenuOpenCloseEvent>,
		public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		static void Register();

		/// @brief True while an overlay that sends no menu event is open: the SKSE Menu Framework, or any tool that
		/// freezes game time (IED with its "Freeze time" option, photo modes).
		static bool OverlayOpen();

		/// @brief Queues Update on the game thread. Safe from any thread.
		static void Refresh();

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

		/// @brief A key or button press may open an overlay, which sends no menu event: the widget checks again over the
		/// next moments. Overlays block input, so their closing is caught by Watch, which runs while one is open.
		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override;

	private:
		/// @brief True for a menu that covers the world (inventory, map, loading screen...).
		static bool Covers(std::string_view a_menu);
		/// @brief True when no covering menu is open and the HUD is showing.
		static bool WorldShowing();
		/// @brief Sends the widget its state when it changed: after a new place, a menu, or a setting. Game thread.
		static void Update();
		/// @brief Sends the state again even if unchanged (the page has just loaded).
		static void Resend();
		/// @brief Runs Update every 100 ms for the next a_ms, and for as long as an overlay stays open. Any thread.
		static void Watch(std::uint64_t a_ms);

	};
}
