#pragma once

namespace Raven
{
	/// @brief Raven.log in the SKSE log folder, plus the recent lines for the settings menu's Debug page.
	class Log
	{
	public:
		static void Init();
		/// @param a_level 0 debug, 1 info, 2 warning, 3 error. Errors are always written.
		static void Write(int a_level, const std::string& a_message);
		static std::vector<std::string> Recent();

		static void Debug(const std::string& a_message) { Write(0, a_message); }
		static void Info(const std::string& a_message) { Write(1, a_message); }
		static void Warn(const std::string& a_message) { Write(2, a_message); }
		static void Error(const std::string& a_message) { Write(3, a_message); }
	};
}
