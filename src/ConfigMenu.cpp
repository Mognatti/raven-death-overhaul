#include "ConfigMenu.h"
#include "Backpack.h"
#include "DownedMenu.h"
#include "Effects.h"
#include "Keys.h"
#include "ForgottenDeath.h"
#include "Loot.h"
#include "Log.h"
#include "Notify.h"
#include "Patches.h"
#include "Settings.h"
#include "SKSEMenuFramework.h"
#include "Toll.h"

#include <cmath>

namespace Raven::ConfigMenu
{
	namespace
	{
		std::mutex       g_lock;
		std::string      g_labels[5];
		std::atomic<int> g_debugRequest{ 0 };
		std::string      g_status;
		std::string      g_cheatStatus;  ///< Last cheat asked for, shown on the Cheats page.
		std::string      g_capturing;  ///< Setting waiting for a key press; empty when idle.

		/// @brief Hover tooltip for the last widget.
		void Tip(const char* a_tip)
		{
			if (a_tip && *a_tip && ImGuiMCP::BeginItemTooltip()) {
				ImGuiMCP::PushTextWrapPos(ImGuiMCP::GetFontSize() * 28.0f);
				ImGuiMCP::TextUnformatted(a_tip);
				ImGuiMCP::PopTextWrapPos();
				ImGuiMCP::EndTooltip();
			}
		}

		/// @brief Label on its own line, so the widget below can use the full width.
		void Label(const char* a_label, const char* a_tip)
		{
			ImGuiMCP::TextUnformatted(a_label);
			Tip(a_tip);
		}

		void KeySetting(const char* a_label, const char* a_key, const char* a_tip)
		{
			ImGuiMCP::PushID(a_key);
			const int  code = Settings::GetInt(a_key);
			const bool waiting = g_capturing == a_key;
			const std::string button = waiting ? std::string("Press a key... (Esc cancels)") : Keys::Name(code);
			if (ImGuiMCP::Button(button.c_str(), ImGuiMCP::ImVec2{ 220.0f, 0.0f })) {
				g_capturing = a_key;
			}
			Tip(a_tip);
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Clear")) {
				Settings::Set(a_key, 0);
				if (waiting) {
					g_capturing.clear();
				}
			}
			Tip("Unbind this key.");
			ImGuiMCP::SameLine();
			ImGuiMCP::TextUnformatted(a_label);
			Tip(a_tip);
			ImGuiMCP::PopID();
		}

		bool __stdcall OnInput(RE::InputEvent* a_event)
		{
			if (g_capturing.empty() || !a_event || a_event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				return false;
			}
			auto* button = a_event->AsButtonEvent();
			if (!button || !button->IsDown()) {
				return false;
			}
			const auto code = static_cast<int>(button->GetIDCode());
			if (code != 0x01) {
				Settings::Set(g_capturing, code);
				Log::Info("Key for " + g_capturing + " set to " + Keys::Name(code));
			}
			g_capturing.clear();
			return true;
		}

		void CheckboxSetting(const char* a_label, const char* a_key, const char* a_tip)
		{
			bool v = Settings::GetBool(a_key);
			if (ImGuiMCP::Checkbox(a_label, &v)) {
				Settings::Set(a_key, v ? 1.0 : 0.0);
			}
			Tip(a_tip);
		}

		void SliderSetting(const char* a_label, const char* a_key, float a_min, float a_max, const char* a_fmt, const char* a_tip)
		{
			Label(a_label, a_tip);
			float v = Settings::GetFloat(a_key);
			const std::string id = std::string("##") + a_key;
			ImGuiMCP::SetNextItemWidth(-1.0f);
			if (ImGuiMCP::SliderFloat(id.c_str(), &v, a_min, a_max, a_fmt)) {
				Settings::Set(a_key, v);
			}
			Tip(a_tip);
		}

		void ComboSetting(const char* a_label, const char* a_key, const char* const* a_items, int a_count, const char* a_tip)
		{
			Label(a_label, a_tip);
			int v = std::clamp(Settings::GetInt(a_key), 0, a_count - 1);
			const std::string id = std::string("##") + a_key;
			ImGuiMCP::SetNextItemWidth(-1.0f);
			if (ImGuiMCP::Combo(id.c_str(), &v, a_items, a_count)) {
				Settings::Set(a_key, v);
			}
			Tip(a_tip);
		}

		void SaveButton()
		{
			ImGuiMCP::Spacing();
			if (ImGuiMCP::Button("Save settings")) {
				const bool saved = Settings::Save();
				g_status = saved ? "Saved." : "Could not save: " + Settings::LastSave();
				Log::Write(saved ? 1 : 3, "Settings save from the menu: " + Settings::LastSave());
			}
			Tip("Changes apply right away. Saving writes them to Data/SKSE/Plugins/Raven.ini so they stay after a restart.");
			if (!g_status.empty()) {
				ImGuiMCP::SameLine();
				ImGuiMCP::TextDisabled("%s", g_status.c_str());
			}
		}

		void __stdcall RenderGeneral()
		{
			ImGuiMCP::SeparatorText("General");
			CheckboxSetting("Enable Raven", "bEnabled", "Turn the whole mod on or off. When off, death works as usual.");

			ImGuiMCP::SeparatorText("Downed screen");
			CheckboxSetting("Use a timer", "bTimerEnabled", "When the time runs out you respawn on your own. Off: the screen waits for your choice.");
			if (Settings::GetBool("bTimerEnabled")) {
				SliderSetting("Seconds until respawn", "fTimerSeconds", 5.0f, 600.0f, "%.0f s", "How long the downed screen waits before respawning you.");
			}
			static const char* const kMusic[] = { "None", "Death sting (MUSSpecialDeath)", "Dread (MUSDread)" };
			ComboSetting("Music when you fall", "iDownedMusic", kMusic, 3,
				"Vanilla music played while you are down. The death sting is short; Dread keeps playing until you get up.");

			ImGuiMCP::SeparatorText("Keys");
			CheckboxSetting("Use keys on the downed screen", "bHotkeysEnabled",
				"Extra shortcuts for the options. The mouse, arrows/W-S with Enter/E and the gamepad always work.");
			if (Settings::GetBool("bHotkeysEnabled")) {
				constexpr auto kKeyTip = "Click, then press the key you want. Esc cancels.";
				KeySetting("Use Forgotten Death", "iKeyForgottenDeath", kKeyTip);
				KeySetting("Respawn", "iKeyRespawn", kKeyTip);
				KeySetting("Respawn here and pay the price", "iKeyPayThePrice", kKeyTip);
			}
			KeySetting("Hold to look around", "iKeyLook",
				"Hold while downed to free the camera and watch the fight. Release to get the screen back. Needs Prisma UI.");
			SliderSetting("Look sensitivity", "fLookSensitivity", 0.2f, 3.0f, "%.1fx", "How fast the mouse turns the camera while the look key is held.");
			CheckboxSetting("Invert vertical look", "bLookInvertY", "Flip up and down while looking around.");
			CheckboxSetting("Clear lingering sounds when you get up", "bClearSoundsOnGetUp",
				"Stops every sound still playing at the moment you get up, such as a heartbeat that keeps looping. Ambient sounds and music come back on their own.");

			SaveButton();
		}

		/// @brief Countdown of Raven's timed effects (Shaken, Vengeance), which the game's Active Effects list cannot show.
		void EffectTimers()
		{
			const auto timers = Effects::Running();
			if (timers.empty()) {
				ImGuiMCP::TextDisabled("No timed effect right now.");
			}
			for (const auto& timer : timers) {
				const int minutes = static_cast<int>(std::lround(timer.hoursLeft * 60.0f));
				const int real = static_cast<int>(std::ceil(timer.realMinutesLeft));
				ImGuiMCP::BulletText("%s: %d h %02d min left (about %d real min)", timer.name.c_str(), minutes / 60, minutes % 60, real);
			}
			if (Toll::Available() && Toll::Debt() > 0) {
				ImGuiMCP::BulletText("The Raven's Price: until you pay the %d gold you owe", Toll::Debt());
			}
			ImGuiMCP::TextDisabled("Game hours. Raven's wounds follow the Toll and have no timer.");
			SliderSetting("Remind me every", "fEffectNotifyEvery", 0.0f, 24.0f, "%.0f h",
				"A notification every this many game hours while Shaken or Vengeance lasts, with the time left. 0 turns the reminders off; the message when one wears off follows Notifications > Timed effects.");
		}

		void __stdcall RenderDeath()
		{
			ImGuiMCP::SeparatorText("Timed effects");
			EffectTimers();

			ImGuiMCP::SeparatorText("Fall");
			ImGuiMCP::TextWrapped("Every time you go down and get back up, whatever got you up (Forgotten Death, followers or a respawn).");
			CheckboxSetting("Shaken", "bShaken",
				"Every time you get back up: 25 less Stamina and 20% slower Stamina regeneration for a while. A new fall starts the time again; it never stacks.");
			if (Settings::GetBool("bShaken")) {
				SliderSetting("Shaken lasts", "fShakenHours", 1.0f, 72.0f, "%.0f h", "In game hours.");
			}
			SliderSetting("Who brought you down: last hit within", "fBlameSeconds", 1.0f, 15.0f, "%.0f s",
				"The enemy who hit you this many real seconds before you fell is the one to blame (Vengeance). No hit in that time, such as a fall from a cliff, drowning or a trap, means no one is blamed.");

			ImGuiMCP::SeparatorText("Death");
			ImGuiMCP::TextWrapped("When you respawn or pay the price, Death took you.");
			CheckboxSetting("Vengeance", "bVengeance",
				"Kill the enemy who killed you: 25 more Health and Stamina for a while, and gold for its level. A Misc marker points at them until you do. A new death moves it to the new culprit; an accident (a fall, a trap) leaves no one to avenge.");
			if (Settings::GetBool("bVengeance")) {
				static const char* const kAfter[] = { "Only after you die (respawn or pay the price)", "After every fall" };
				ComboSetting("Vengeance after", "iVengeanceAfter", kAfter, 2,
					"Only after you die: getting up with a Forgotten Death or a follower does not count, so you cannot fall, get up and cash in on the same enemy.");
				SliderSetting("Vengeance lasts", "fVengeanceHours", 1.0f, 72.0f, "%.0f h", "In game hours.");
				SliderSetting("Vengeance gold per enemy level", "fVengeanceGoldPerLevel", 0.0f, 100.0f, "%.0f",
					"Gold you get for the kill: the enemy's level times this.");
			}

			CheckboxSetting("Leave your belongings where you fell", "bBackpack",
				"On a respawn, a satchel stays where you fell with the kinds of items picked below that you are not wearing (never quest items) and part of your gold. A Misc marker shows it until you take something from it. Dying again before you empty it loses the old one. Getting up where you fell leaves nothing.");
			if (Settings::GetBool("bBackpack")) {
				SliderSetting("Gold left in it", "fBackpackGoldPercent", 0.0f, 100.0f, "%.0f%%", "Share of the gold you carry that goes into the satchel.");
				Label("What goes into the satchel", "Items you wear or hold always stay with you, and so do quest items.");
				CheckboxSetting("Weapons", "bBackpackWeapons", "Weapons you are not holding.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Armor and clothes", "bBackpackArmor",
					Patches::Has("myprecious") ? "Armor, clothes and jewelry you are not wearing. Rings always stay with you (My Precious patch)."
											   : "Armor, clothes and jewelry you are not wearing.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Arrows and bolts", "bBackpackAmmo", "Ammunition you do not have equipped.");
				CheckboxSetting("Potions and food", "bBackpackPotions", "Potions, poisons, food and drinks. Forgotten Deaths and Raven Retreats too.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Ingredients", "bBackpackIngredients", "Alchemy ingredients.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Books and scrolls", "bBackpackBooks", "Books, notes, spell tomes and scrolls.");
				CheckboxSetting("Soul gems", "bBackpackSoulGems", "Empty and filled soul gems.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Keys", "bBackpackKeys", "Keys that are not quest items.");
				ImGuiMCP::SameLine();
				CheckboxSetting("Everything else", "bBackpackMisc", "Loot, ore, gems, pelts, tools, torches and anything not listed above.");
				CheckboxSetting("Keep favorites", "bBackpackKeepFavorites", "Items marked as favorites stay with you, whatever their kind.");
				CheckboxSetting("Make the satchel glow", "bBackpackGlow", "A faint glow on the satchel so it is easier to spot. It goes once you take something from it.");
			}
			SaveButton();
		}

		void __stdcall RenderNotifications()
		{
			ImGuiMCP::SeparatorText("Notifications");
			CheckboxSetting("Show notifications", "bNotifications", "Short messages when you respawn, get back up and similar events.");
			if (!Settings::GetBool("bNotifications")) {
				SaveButton();
				return;
			}
			SliderSetting("Notification time", "fNotificationSeconds", 2.0f, 15.0f, "%.0f s", "How long each notification stays on screen.");
			ImGuiMCP::TextWrapped("Messages wait while the sleep, level up or stats menu is open, and show once it closes.");

			ImGuiMCP::SeparatorText("What to show");
			CheckboxSetting("Getting up and respawning", "bNotifyGetUp", "Who or what got you up, the Toll after it, and where the Raven carried you.");
			CheckboxSetting("Raven's Toll easing", "bNotifyToll", "The Toll going down while you sleep, as time passes or with a Forgotten Death.");
			static const char* const kSaved[] = { "Never", "Only the place you respawn at", "Every place" };
			ComboSetting("Respawn point saved", "iNotifySaved", kSaved, 3,
				"\"Only the place you respawn at\" follows Respawn > Respawn at: with Last location chosen, each new location is announced and new beds or inns are not; with Last bed, the bed is announced when you wake up.");
			CheckboxSetting("Debt", "bNotifyDebt", "What you owe after paying the price, payments and the debt being cleared.");
			CheckboxSetting("Vengeance", "bNotifyVengeance", "Killing the enemy who brought you down.");
			CheckboxSetting("Timed effects", "bNotifyEffects", "Shaken and Vengeance wearing off, and the reminders set in Death > Timed effects.");
			if (ImGuiMCP::Button("Test notification")) {
				Notify::Send("The Raven watches", "This is how Raven's notifications look.");
			}
			SaveButton();
		}

		void IntSliderSetting(const char* a_label, const char* a_key, int a_min, int a_max, const char* a_tip)
		{
			Label(a_label, a_tip);
			int v = Settings::GetInt(a_key);
			const std::string id = std::string("##") + a_key;
			ImGuiMCP::SetNextItemWidth(-1.0f);
			if (ImGuiMCP::SliderInt(id.c_str(), &v, a_min, a_max)) {
				Settings::Set(a_key, v);
			}
			Tip(a_tip);
		}

		void __stdcall RenderToll()
		{
			ImGuiMCP::SeparatorText("Raven's Toll");
			CheckboxSetting("No limit", "bTollNoLimit",
				"Followers and Forgotten Deaths can always get you up. The Toll still counts, but reaching the limit changes nothing. Off by default.");
			IntSliderSetting("Get-ups before a respawn", "iTollLimit", 1, 10,
				"Each get-up with help (followers or a Forgotten Death) adds 1 to Raven's Toll. At the limit only respawning is left. Respawning resets it.");
			Toll::SyncLimit();
			if (Toll::Available()) {
				const int  toll = Toll::Current();
				const int  limit = Toll::Limit();
				const auto overlay = std::format("{} / {}", toll, limit);
				Label("Current Toll", "Get-ups with help since your last respawn. Needs Widget AIO can show it on the HUD.");
				ImGuiMCP::ProgressBar(std::clamp(static_cast<float>(toll) / static_cast<float>(limit), 0.0f, 1.0f),
					ImGuiMCP::ImVec2{ -1.0f, 0.0f }, overlay.c_str());
				Tip("Get-ups with help since your last respawn. Needs Widget AIO can show it on the HUD.");
				if (toll >= limit && !Settings::GetBool("bTollNoLimit")) {
					ImGuiMCP::TextDisabled("At the limit: nothing can get you up until you respawn or the Toll eases.");
				}
			} else {
				ImGuiMCP::TextDisabled("Raven.esp is not loaded, so the Toll cannot be shown.");
			}

			ImGuiMCP::SeparatorText("Wounds");
			static const char* const kWounds[] = { "Off", "On (Blade and Blunt's injuries take over)", "On, also with Blade and Blunt" };
			ComboSetting("Raven's wounds", "iTollWounds", kWounds, 3,
				"Each point of Raven's Toll weighs on you like an injury: minor, then major, then critical at the limit (lower maximum Health). It heals as the Toll eases: rest, an offering to a temple priest, or a Forgotten Death drunk while standing (one step down). With Blade and Blunt active, Raven turns its wounds off so Blade and Blunt's own injuries keep working, unless you pick the last option.");
			if (Settings::GetInt("iTollWounds") != 0) {
				if (Settings::GetInt("iTollWounds") == 1 && Patches::PluginLoaded("BladeAndBlunt.esp")) {
					ImGuiMCP::TextDisabled("Blade and Blunt is active: its injuries are used and Raven's wounds are off.");
				}
				SliderSetting("Minor wound", "fWoundMinor", 0.0f, 50.0f, "%.0f%% Health", "Maximum Health lost at the first third of the limit.");
				SliderSetting("Major wound", "fWoundMajor", 0.0f, 75.0f, "%.0f%% Health", "Maximum Health lost from the second third.");
				SliderSetting("Critical wound", "fWoundCritical", 0.0f, 90.0f, "%.0f%% Health", "Maximum Health lost at the limit.");
			}

			ImGuiMCP::SeparatorText("Easing the Toll");
			static const char* const kDecay[] = { "Never", "While sleeping", "As time passes" };
			ComboSetting("The Toll eases", "iTollDecayMode", kDecay, 3,
				"How the Toll goes down by itself, 1 at a time. Drinking a Forgotten Death while standing also eases it by 1.");
			if (Settings::GetInt("iTollDecayMode") != 0) {
				SliderSetting("Hours for each point", "fTollDecayHours", 1.0f, 48.0f, "%.0f h",
					"In-game hours (of sleep, or of time passing) that ease the Toll by 1.");
			}

			SaveButton();
		}

		void __stdcall RenderPayThePrice()
		{
			ImGuiMCP::SeparatorText("Respawn here and pay the price");
			CheckboxSetting("Offer it on the downed screen", "bPayThePrice",
				"Shown when a Forgotten Death cannot get you up (none left, Toll at its limit or a debt). You get up where you fell, the gold becomes debt and your maximum Health drops until the whole debt is paid. It still adds 1 to the Toll, even at the limit.");
			SliderSetting("Gold per player level", "fPriceGoldPerLevel", 10.0f, 200.0f, "%.0f", "The price: your level times this. It adds up with any debt you already have.");
			SliderSetting("Health lost while in debt", "fPriceHealthPercent", 5.0f, 50.0f, "%.0f%%",
				"Share of your base Health. It applies once and never stacks; sleep and time do not remove it.");

			ImGuiMCP::SeparatorText("Your debt");
			if (Toll::Available()) {
				const int debt = Toll::Debt();
				if (debt > 0) {
					ImGuiMCP::Text("You owe Death %d gold.", debt);
					if (ImGuiMCP::Button("Pay debt")) {
						g_debugRequest = 3;
						Log::Info("Pay debt requested from the menu (runs within 2 s after closing the menu)");
					}
					Tip("Pays as much as the gold you carry allows, right after you close this menu. A temple priest takes only the whole debt.");
				} else {
					ImGuiMCP::TextDisabled("You owe nothing.");
				}
			} else {
				ImGuiMCP::TextDisabled("Raven.esp is not loaded, so the debt cannot be shown.");
			}

			ImGuiMCP::SeparatorText("Temple priests");
			ImGuiMCP::TextWrapped("Priests in temples take your debt (\"I want to pay the Raven's price\") and, for an offering, ease Raven's Toll to 0 (\"Can you ease the Raven's Toll?\").");
			SliderSetting("Offering per Toll point and level", "fTollPriestGoldPerLevel", 0.0f, 100.0f, "%.0f",
				"The offering: Toll x your level x this.");
			if (Toll::Available() && Toll::Current() > 0) {
				ImGuiMCP::Text("Easing your Toll now costs %d gold.", Toll::PriestPrice());
			}
			SaveButton();
		}

		void __stdcall RenderForgottenDeath()
		{
			ImGuiMCP::SeparatorText("Forgotten Death");
			ImGuiMCP::TextWrapped("While you are down, a Forgotten Death gets you back up (adds 1 to the Toll). Drunk while standing, it eases the Toll by 1 and does nothing else.");
			ImGuiMCP::Text("You carry: %d", ForgottenDeath::Carried());

			ImGuiMCP::SeparatorText("Recipe");
			const auto recipe = ForgottenDeath::Recipe();
			if (recipe.empty()) {
				ImGuiMCP::TextDisabled("Raven.esp is not loaded, so the recipe cannot be shown.");
			}
			for (const auto& item : recipe) {
				const auto line = std::format("{} x {}  (you have {})", item.needed, item.name, item.carried);
				if (item.carried >= item.needed) {
					ImGuiMCP::TextUnformatted(line.c_str());
				} else {
					ImGuiMCP::TextDisabled("%s", line.c_str());
				}
			}
			const auto& stations = ForgottenDeath::Stations();
			if (stations.empty()) {
				ImGuiMCP::TextDisabled("No crafting station was found for the recipe.");
			}
			for (const auto& station : stations) {
				ImGuiMCP::BulletText("Craft it at: %s", station.c_str());
			}

			ImGuiMCP::SeparatorText("Where it turns up");
			IntSliderSetting("Draugr and warlock corpses (%)", "iLootCorpseChance", 0, 100,
				"Chance that a dead draugr, necromancer or conjurer carries one. 0 turns it off.");
			IntSliderSetting("Draugr boss chests (%)", "iLootBossChestChance", 0, 100,
				"Chance of one in the chest at the end of a draugr crypt. 0 turns it off.");
			IntSliderSetting("Shady merchants (%)", "iLootVendorChance", 0, 100,
				"Chance of one in stock each time these merchants restock: Babette, Grave Concoctions, The Hag's Cure, Falion, the orc wise women, Atub and the Khajiit caravans. 0 turns it off.");
			Loot::ApplyChances();
			SaveButton();
		}

		void __stdcall RenderFollowers()
		{
			ImGuiMCP::SeparatorText("Companions win the fight");
			CheckboxSetting("Get up when your companions win", "bFollowersWin",
				"If a follower is still standing and no enemy nearby is fighting, you get back up. Adds 1 to Raven's Toll.");
			if (Settings::GetBool("bFollowersWin")) {
				SliderSetting("Fight area", "fFightOverRadius", 1000.0f, 8000.0f, "%.0f units",
					"Enemies farther than this do not count. About 70 units per meter.");
			}

			ImGuiMCP::SeparatorText("Followers run to you");
			CheckboxSetting("Followers run to get you up", "bFollowerRescue",
				"When you fall, the nearest followers drop what they are doing and run to you. The first to arrive gets you up. Adds 1 to Raven's Toll.");
			CheckboxSetting("Followers say a line when they get you up", "bFollowerLines",
				"A short line from the follower who reached you. No voice: Fuz Ro D-oh shows it as a subtitle.");
			if (Settings::GetBool("bFollowerRescue")) {
				IntSliderSetting("How many followers come", "iRescueMax", 1, 3, "The nearest ones are sent.");
				SliderSetting("Farthest follower that comes", "fRescueDistance", 1000.0f, 12000.0f, "%.0f units",
					"Followers farther than this stay where they are. About 70 units per meter.");
			}

			ImGuiMCP::SeparatorText("Getting up");
			SliderSetting("Health when helped up", "fReviveHealth", 10.0f, 100.0f, "%.0f%%",
				"Share of your health you get back when followers get you up.");
			SaveButton();
		}

		/// @brief A checkbox that works through a FOMOD patch. Without the patch only a note says how to get it.
		void PatchSetting(const char* a_patch, const char* a_label, const char* a_key, const char* a_tip)
		{
			if (Patches::Has(a_patch)) {
				CheckboxSetting(a_label, a_key, a_tip);
			} else {
				const auto name = Patches::Name(a_patch);
				ImGuiMCP::TextDisabled("%s: needs %.*s and the Raven patch for it (FOMOD, Compatibility page).", a_label,
					static_cast<int>(name.size()), name.data());
			}
		}

		/// @brief A cheat button: queues a_request for the player script, which runs it once the menu is closed.
		void CheatButton(const char* a_label, int a_request, const char* a_tip)
		{
			if (ImGuiMCP::Button(a_label)) {
				g_debugRequest = a_request;
				g_cheatStatus = std::string(a_label) + ": done within 2 s after you close the menu.";
				Log::Info(std::string("Cheat requested from the menu: ") + a_label);
			}
			Tip(a_tip);
		}

		void __stdcall RenderCheats()
		{
			ImGuiMCP::TextWrapped("For testing the mod, or for when you just want it. Each button runs right after you close this menu.");

			ImGuiMCP::SeparatorText("Your satchel");
			if (Backpack::HasCurrent()) {
				const auto items = Backpack::Contents();
				ImGuiMCP::BeginChild("RavenSatchel", ImGuiMCP::ImVec2{ 0.0f, 180.0f }, ImGuiMCP::ImGuiChildFlags_Border);
				if (items.empty()) {
					ImGuiMCP::TextDisabled("Reading the satchel...");
				}
				for (const auto& item : items) {
					ImGuiMCP::BulletText("%s x %d", item.name.c_str(), item.count);
				}
				ImGuiMCP::EndChild();
				CheatButton("Get it all back", 10, "Moves everything from the satchel to you and ends its quest.");
			} else {
				ImGuiMCP::TextDisabled("No satchel is waiting where you fell.");
			}

			ImGuiMCP::SeparatorText("Raven's Toll and debt");
			if (Toll::Available()) {
				ImGuiMCP::Text("Toll: %d / %d    Debt: %d gold", Toll::Current(), Toll::Limit(), Toll::Debt());
			}
			CheatButton("Clear the Toll", 11, "Sets Raven's Toll to 0, for free.");
			ImGuiMCP::SameLine();
			CheatButton("Forgive the debt", 12, "Sets the debt to 0 and lifts the Health penalty.");

			ImGuiMCP::SeparatorText("Effects and items");
			CheatButton("Remove Shaken", 13, "Takes Shaken away now.");
			ImGuiMCP::SameLine();
			CheatButton("Gain Vengeance", 14, "Gives you Vengeance for the usual time (fVengeanceHours), with no gold.");
			ImGuiMCP::SameLine();
			CheatButton("Give a Forgotten Death", 15, "Adds one Forgotten Death to your inventory.");
			ImGuiMCP::SameLine();
			CheatButton("Give a Raven Retreat", 16, "Adds one Raven Retreat to your inventory.");

			if (!g_cheatStatus.empty()) {
				ImGuiMCP::TextDisabled("%s", g_cheatStatus.c_str());
			}
		}

		void __stdcall RenderRespawn()
		{
			static const char* const kItems[] = { "Last bed", "Last location", "Last inn", "Where you fell", "Checkpoint" };
			ImGuiMCP::SeparatorText("Destination");
			CheckboxSetting("Allow respawning where you fell", "bAllowRespawnWhereFell",
				"Lets \"Where you fell\" be picked below. Off: it is only used when no other place is known.");
			ComboSetting("Respawn at", "iRespawnDestination", kItems, 5,
				"Where Respawn takes you. Last location is where you stood before entering the place you are in now, such as the door of a dungeon. If the chosen place is not known yet: checkpoint, then last bed, last inn and last location.");

			ImGuiMCP::SeparatorText("Checkpoint");
			ImGuiMCP::TextWrapped("Use a Raven Retreat (a hagraven feather, made at a cooking pot) or press the key below to mark where you stand as your checkpoint. Not while in combat or down.");
			KeySetting("Set a checkpoint", "iKeyCheckpoint", "Click, then press the key you want. Esc cancels. The key uses up a Raven Retreat unless checkpoints are free.");
			CheckboxSetting("Free checkpoints", "bCheckpointFree", "The key sets a checkpoint without using up a Raven Retreat.");
			PatchSetting("campfire", "Sitting at a campfire sets a checkpoint", "bCampfireCheckpoint",
				"Sit down at a campfire (Campfire's \"Sit\" option) to make it your checkpoint, for free, like resting at a bonfire.");

			ImGuiMCP::SeparatorText("On respawn");
			PatchSetting("smi", "Reset hunger, cold and fatigue", "bRestoreNeeds", "Fills your needs back up when you respawn.");
			PatchSetting("bnb", "Remove Blade and Blunt injuries", "bClearInjuries", "Takes away Blade and Blunt's injuries when you respawn.");

			ImGuiMCP::SeparatorText("Saved places");
			{
				std::lock_guard lock(g_lock);
				for (int i = 0; i < 5; ++i) {
					if (g_labels[i].empty()) {
						ImGuiMCP::TextDisabled("%s: not known yet", kItems[i]);
					} else {
						ImGuiMCP::TextUnformatted(g_labels[i].c_str());
					}
				}
			}
			SaveButton();
		}

		void __stdcall RenderDebug()
		{
			static const char* const kLevels[] = { "Debug", "Info", "Warning", "Error" };
			ImGuiMCP::SeparatorText("Logs");
			CheckboxSetting("Write debug logs", "bDebugLog", "File: Documents/My Games/Skyrim Special Edition/SKSE/Raven.log. Errors are always written.");
			ComboSetting("Minimum level", "iLogLevel", kLevels, 4, "Lines below this level are left out of the log.");

			ImGuiMCP::SeparatorText("Tools");
			if (ImGuiMCP::Button("Simulate a fall")) {
				g_debugRequest = 1;
				Log::Info("Debug: fall requested from the menu (runs within 2 s after closing the menu)");
			}
			Tip("Drops you to the downed state about 2 s after you close this menu.");
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Clear saved places")) {
				g_debugRequest = 2;
			}
			Tip("Forgets the last bed, last location, last inn, where you fell and the checkpoint.");
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Test notification")) {
				Notify::Send("The Raven watches", "This is how Raven's notifications look.");
			}
			Tip("Shows a sample notification.");
			ImGuiMCP::Text("Downed menu open: %s", DownedMenu::IsVisible() ? "yes" : "no");

			ImGuiMCP::SeparatorText("Recent log lines");
			ImGuiMCP::BeginChild("RavenLog", ImGuiMCP::ImVec2{ 0.0f, 320.0f }, ImGuiMCP::ImGuiChildFlags_Border);
			for (const auto& line : Log::Recent()) {
				ImGuiMCP::TextUnformatted(line.c_str());
			}
			if (ImGuiMCP::GetScrollY() >= ImGuiMCP::GetScrollMaxY() - 1.0f) {
				ImGuiMCP::SetScrollHereY(1.0f);  ///< follows new lines only while already at the bottom
			}
			ImGuiMCP::EndChild();
			SaveButton();
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			Log::Error("SKSE Menu Framework not found: settings menu unavailable");
			return;
		}
		SKSEMenuFramework::SetSection("Raven - A Death Overhaul");
		SKSEMenuFramework::AddSectionItem("General", RenderGeneral);
		SKSEMenuFramework::AddSectionItem("Death", RenderDeath);
		SKSEMenuFramework::AddSectionItem("Raven's Toll", RenderToll);
		SKSEMenuFramework::AddSectionItem("Forgotten Death", RenderForgottenDeath);
		SKSEMenuFramework::AddSectionItem("Pay the price", RenderPayThePrice);
		SKSEMenuFramework::AddSectionItem("Followers", RenderFollowers);
		SKSEMenuFramework::AddSectionItem("Respawn", RenderRespawn);
		SKSEMenuFramework::AddSectionItem("Notifications", RenderNotifications);
		SKSEMenuFramework::AddSectionItem("Cheats", RenderCheats);
		SKSEMenuFramework::AddSectionItem("Debug", RenderDebug);
		SKSEMenuFramework::AddInputEvent(OnInput);
		Log::Info("Settings menu registered");
	}

	void SetDestinationLabel(int a_index, std::string a_label)
	{
		if (a_index < 0 || a_index > 4) {
			return;
		}
		std::lock_guard lock(g_lock);
		g_labels[a_index] = std::move(a_label);
	}

	std::string DestinationLabel(int a_index)
	{
		if (a_index < 0 || a_index > 4) {
			return {};
		}
		std::lock_guard lock(g_lock);
		return g_labels[a_index];
	}

	int ConsumeDebugRequest()
	{
		return g_debugRequest.exchange(0);
	}
}
