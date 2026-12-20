#pragma once

namespace Raven
{
	/// @brief JSON text helpers for the Prisma UI views.
	class Json
	{
	public:
		/// @brief Escapes text for a JSON string value, without the quotes.
		static std::string Escape(const std::string& a_text)
		{
			std::string out;
			out.reserve(a_text.size() + 8);
			for (const char c : a_text) {
				switch (c) {
				case '"':
					out += "\\\"";
					break;
				case '\\':
					out += "\\\\";
					break;
				case '\n':
					out += "\\n";
					break;
				default:
					out += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
				}
			}
			return out;
		}
	};
}
