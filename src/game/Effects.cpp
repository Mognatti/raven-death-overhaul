#include "game/Effects.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "ui/Notify.h"

#include <algorithm>
#include <cmath>

namespace Raven
{
	float Effects::Now()
	{
		auto* calendar = RE::Calendar::GetSingleton();
		return calendar ? calendar->GetCurrentGameTime() : -1.0f;
	}

	std::string Effects::FormatHours(float a_hours)
	{
		const int minutes = std::max(0, static_cast<int>(std::lround(a_hours * 60.0f)));
		if (minutes < 60) {
			return std::to_string(minutes) + " min";
		}
		const int hours = minutes / 60;
		const int rest = minutes % 60;
		return rest == 0 ? std::to_string(hours) + " h" : std::format("{} h {} min", hours, rest);
	}

	void Effects::Track(const std::string& a_name, float a_until)
	{
		std::lock_guard lock(s_lock);
		if (a_until <= 0.0f) {
			s_entries.erase(a_name);
			return;
		}
		const auto it = s_entries.find(a_name);
		if (it != s_entries.end() && it->second.until == a_until) {
			return;
		}
		s_entries[a_name] = { a_until, -1 };
		Log::Info(std::format("Effect timer: {} ends at game day {:.3f}", a_name, a_until));
	}

	std::vector<Effects::Timer> Effects::Running()
	{
		const float now = Now();
		auto*       calendar = RE::Calendar::GetSingleton();
		const float timescale = calendar ? std::max(1.0f, calendar->GetTimescale()) : 20.0f;
		std::vector<Timer> timers;
		{
			std::lock_guard lock(s_lock);
			for (const auto& [name, entry] : s_entries) {
				const float hours = now < 0.0f ? 0.0f : std::max(0.0f, (entry.until - now) * 24.0f);
				timers.push_back({ name, hours, hours * 60.0f / timescale });
			}
		}
		std::ranges::sort(timers, {}, &Timer::hoursLeft);
		return timers;
	}

	void Effects::Tick()
	{
		const float now = Now();
		const float every = Settings::GetFloat(Key::fEffectNotifyEvery);
		if (now < 0.0f) {
			return;
		}
		std::vector<std::pair<std::string, std::string>> messages;
		{
			std::lock_guard lock(s_lock);
			for (auto it = s_entries.begin(); it != s_entries.end();) {
				auto&       [name, entry] = *it;
				const float hours = (entry.until - now) * 24.0f;
				if (hours <= 0.0f) {
					messages.emplace_back(name + " wore off", "");
					it = s_entries.erase(it);
					continue;
				}
				if (every > 0.0f) {
					// Step n is "n * every hours left". Announce each step once, the first time we pass below it.
					const int step = static_cast<int>(std::floor(hours / every));
					if (entry.lastReminder < 0) {
						entry.lastReminder = step;
					} else if (step < entry.lastReminder) {
						entry.lastReminder = step;
						messages.emplace_back(name, FormatHours(hours) + " left");
					}
				}
				++it;
			}
		}
		for (const auto& [title, text] : messages) {
			Notify::Send(title, text, "effects");
		}
	}
}
