#pragma once

namespace Raven::DownedMenu
{
	enum Choice : int
	{
		kNone = -1,
		kForgottenDeath = 0,
		kRespawn = 1,
		kTimerExpired = 2,
		kPayThePrice = 3,
	};

	void Register();
	void Show(int a_forgottenDeaths, bool a_canUseForgottenDeath, std::string a_respawnLabel, bool a_showPay, std::string a_payLabel);
	void Hide();
	int  Poll();
	bool IsVisible();
}
