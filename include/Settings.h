#pragma once

namespace Raven::Settings
{
	// All settings are numbers (bools are 0/1). Keys follow the Papyrus names (bEnabled, fTimerSeconds...).
	void   Load();
	bool   Save();
	double Get(const std::string& a_key);
	void   Set(const std::string& a_key, double a_value);
	bool   Has(const std::string& a_key);

	inline bool  GetBool(const std::string& k) { return Get(k) != 0.0; }
	inline float GetFloat(const std::string& k) { return static_cast<float>(Get(k)); }
	inline int   GetInt(const std::string& k) { return static_cast<int>(Get(k)); }
}
