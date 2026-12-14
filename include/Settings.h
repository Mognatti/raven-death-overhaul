#pragma once

namespace Raven::Settings
{
	/// @brief Settings are numbers (bools 0/1), keyed by their Papyrus names (bEnabled, fTimerSeconds...).
	void   Load();
	bool   Save();
	/// @brief What the last Save did ("wrote <path>" or why it failed).
	std::string LastSave();
	/// @brief The settings file read at startup, empty when there was none (all defaults).
	std::string LoadedFrom();
	double Get(const std::string& a_key);
	void   Set(const std::string& a_key, double a_value);
	bool   Has(const std::string& a_key);

	inline bool  GetBool(const std::string& k) { return Get(k) != 0.0; }
	inline float GetFloat(const std::string& k) { return static_cast<float>(Get(k)); }
	inline int   GetInt(const std::string& k) { return static_cast<int>(Get(k)); }
}
