#pragma once

namespace Raven
{
	/// @brief The RavenNative functions the player script calls (data/Scripts/Source/RavenNative.psc).
	class Papyrus
	{
	public:
		static bool Register(RE::BSScript::IVirtualMachine* a_vm);
	};
}
