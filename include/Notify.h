#pragma once

namespace Raven::Notify
{
	// Shows a notification: a toast on the Prisma UI view, or the vanilla corner message without it.
	// a_title is the big line, a_text the small one under it (either can be empty).
	void Send(const std::string& a_title, const std::string& a_text);
}
