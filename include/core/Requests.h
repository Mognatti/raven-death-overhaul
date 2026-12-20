#pragma once

#include <atomic>

#include "core/Types.h"

namespace Raven
{
	/// @brief One pending Request from the settings menu to the player script. A newer request replaces an older one.
	class Requests
	{
	public:
		static void Push(Request a_request) { s_pending = ToInt(a_request); }

		/// @brief Takes the pending request, leaving none.
		static Request Consume() { return static_cast<Request>(s_pending.exchange(ToInt(Request::kNone))); }

	private:
		static inline std::atomic<std::int32_t> s_pending{ ToInt(Request::kNone) };
	};
}
