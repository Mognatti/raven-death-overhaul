#pragma once

namespace Raven::ConfigMenu
{
	void Register();
	void SetDestinationLabel(int a_index, std::string a_label);
	int  ConsumeDebugRequest();
}
