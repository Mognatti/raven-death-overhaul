#pragma once

namespace Raven::Log
{
	void Init();
	/// @param a_level 0 debug, 1 info, 2 warning, 3 error.
	void Write(int a_level, const std::string& a_message);
	std::vector<std::string> Recent();

	inline void Debug(const std::string& m) { Write(0, m); }
	inline void Info(const std::string& m) { Write(1, m); }
	inline void Warn(const std::string& m) { Write(2, m); }
	inline void Error(const std::string& m) { Write(3, m); }
}
