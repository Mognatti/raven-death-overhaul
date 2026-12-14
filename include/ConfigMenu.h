#pragma once

namespace Raven::ConfigMenu
{
	void Register();
	void SetDestinationLabel(int a_index, std::string a_label);
	/// @brief The label the script last sent for a destination; empty while it is not known.
	std::string DestinationLabel(int a_index);
	int  ConsumeDebugRequest();
}
