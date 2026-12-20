#pragma once

namespace Raven
{
	/// @brief Timed effects that Raven adds as abilities (Shaken, Vengeance). Abilities show no time left in the
	/// game's Active Effects list, so their end time is kept here: the settings menu shows a countdown and Tick()
	/// warns every fEffectNotifyEvery game hours and when one wears off.
	class Effects
	{
	public:
		/// @brief One effect and how long it has left.
		struct Timer
		{
			std::string name;
			float       hoursLeft;     ///< In game hours.
			float       realMinutesLeft;  ///< About how long that is in real time, at the current timescale.
		};

		/// @brief Records when a_name ends, in game days (Utility.GetCurrentGameTime). 0 or less forgets it.
		static void Track(const std::string& a_name, float a_until);

		/// @brief The effects still running, soonest first.
		static std::vector<Timer> Running();

		/// @brief Sends the reminders that are due. Called by the player script every 2 s.
		static void Tick();

	private:
		struct Entry
		{
			float until;          ///< Game days.
			int   lastReminder;   ///< Index of the last fEffectNotifyEvery step announced, so each is said once.
		};

		/// @brief Current game time in days, or a negative value before a game is loaded.
		static float Now();

		/// @brief "3 h 20 min" for a number of game hours.
		static std::string FormatHours(float a_hours);

		static inline std::mutex                   s_lock;
		static inline std::map<std::string, Entry> s_entries;

	};
}
