#include "common/Log.h"
#include "common/Settings.h"

#include <spdlog/sinks/basic_file_sink.h>

namespace Raven
{
	namespace
	{
		std::mutex                       g_lock;
		std::deque<std::string>          g_recent;
		std::shared_ptr<spdlog::logger>  g_logger;
		constexpr std::size_t            kRecentMax = 200;
		constexpr const char*            kNames[] = { "DEBUG", "INFO", "WARN", "ERROR" };
	}

	void Log::Init()
	{
		auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto path = *dir / "Raven.log";
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path.string(), true);
		g_logger = std::make_shared<spdlog::logger>("Raven", std::move(sink));
		g_logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] %v");
		g_logger->set_level(spdlog::level::trace);
		g_logger->flush_on(spdlog::level::trace);
	}

	void Log::Write(int a_level, const std::string& a_message)
	{
		a_level = std::clamp(a_level, 0, 3);
		if (a_level < 3) {
			if (!Settings::GetBool(Key::bDebugLog)) {
				return;
			}
			if (a_level < Settings::GetInt(Key::iLogLevel)) {
				return;
			}
		}
		const std::string line = std::string("[") + kNames[a_level] + "] " + a_message;
		std::lock_guard lock(g_lock);
		if (g_logger) {
			g_logger->info(line);
		}
		g_recent.push_back(line);
		while (g_recent.size() > kRecentMax) {
			g_recent.pop_front();
		}
	}

	std::vector<std::string> Log::Recent()
	{
		std::lock_guard lock(g_lock);
		return { g_recent.begin(), g_recent.end() };
	}
}
