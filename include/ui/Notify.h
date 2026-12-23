#pragma once

namespace Raven
{
	/// @brief Raven's toasts: a Prisma UI notification, or the vanilla corner message without Prisma UI.
	///
	/// Each message has a kind that the Notifications settings can turn off. While the sleep, level up or stats
	/// menu (or a loading screen) is up, or an overlay the HUD hides under (SKSE Menu Framework, frozen time), messages
	/// wait and show once it closes.
	class Notify final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		/// @brief Starts listening for menus closing, to show the messages that waited.
		static void Register();

		/// @param a_title Main line.
		/// @param a_text Smaller line under it; may be empty.
		/// @param a_kind getup, respawn, toll, saved0..saved4 (respawn destination index), debt, vengeance, effects (timers of Shaken and Vengeance); empty
		/// for messages that are always shown.
		static void Send(const std::string& a_title, const std::string& a_text, const std::string& a_rawKind = "");

		/// @brief Shows the messages that waited, unless something still blocks them. Call on the game thread.
		static void Flush();

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		struct Message
		{
			std::string title;
			std::string text;
		};

		/// @brief Whether the settings let this kind through.
		static bool Allowed(const std::string& a_kind);
		/**
		 * Lowercases a notification kind. Papyrus hands strings over as BSFixedString, whose pool ignores case,
		 * so "saved1" can arrive as "Saved1" or "SAVED1" when the game already holds that text in another case.
		 */
		static std::string NormalizeKind(std::string_view a_kind);

		/// @brief A menu that would hide the toast or that the player is busy with is open.
		static bool Blocked();

		static void Show(const Message& a_message);

		static inline std::mutex           s_lock;
		static inline std::vector<Message> s_waiting;
	};
}
