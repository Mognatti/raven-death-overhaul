#pragma once

namespace Raven::Notify
{
	/// @brief Shows a Prisma UI toast, or the vanilla corner message without Prisma UI.
	/// @param a_title Main line.
	/// @param a_text Smaller line under it; may be empty.
	void Send(const std::string& a_title, const std::string& a_text);
}
