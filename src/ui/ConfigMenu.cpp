#include "ui/ConfigMenu.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Destinations.h"
#include "core/Requests.h"
#include "game/Backpack.h"
#include "game/Crafting.h"
#include "game/Effects.h"
#include "game/Loot.h"
#include "game/Patches.h"
#include "game/Toll.h"
#include "ui/DownedMenu.h"
#include "ui/Hud.h"
#include "ui/Keys.h"
#include "ui/Notify.h"
#include "vendor/SKSEMenuFramework.h"

#include <cmath>

namespace Raven
{
	namespace
	{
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
			Tip("Changes apply now. Save keeps them after a restart.");
			if (!g_status.empty()) {
				ImGuiMCP::SameLine();
				ImGuiMCP::TextDisabled("%s", g_status.c_str());
			}
		}

		void __stdcall RenderGeneral()
		{
			ImGuiMCP::SeparatorText("General");
			CheckboxSetting("Enable Raven", Key::bEnabled, "Off: vanilla death.");

			ImGuiMCP::SeparatorText("Downed screen");
			CheckboxSetting("Use a timer", Key::bTimerEnabled, "Respawn on your own when time runs out.");
			if (Settings::GetBool(Key::bTimerEnabled)) {
				SliderSetting("Seconds until respawn", Key::fTimerSeconds, 5.0f, 600.0f, "%.0f s", "Time before the automatic respawn.");
			}
			static const char* const kMusic[] = { "None", "Death sting (MUSSpecialDeath)", "Dread (MUSDread)" };
			ComboSetting("Music when you fall", Key::iDownedMusic, kMusic, 3,
				"Vanilla music while down. Dread loops until you get up.");

			ImGuiMCP::SeparatorText("Keys");
			CheckboxSetting("Use keys on the downed screen", Key::bHotkeysEnabled,
				"Shortcut keys. Mouse, arrows and gamepad always work.");
			if (Settings::GetBool(Key::bHotkeysEnabled)) {
				constexpr auto kKeyTip = "Click, then press a key. Esc cancels.";
				KeySetting("Use Forgotten Death", Key::iKeyForgottenDeath, kKeyTip);
				KeySetting("Respawn", Key::iKeyRespawn, kKeyTip);
				KeySetting("Respawn here and pay the price", Key::iKeyPayThePrice, kKeyTip);
			}
			KeySetting("Hold to look around", Key::iKeyLook,
				"Hold while down to free the camera. Needs Prisma UI.");
			SliderSetting("Look sensitivity", Key::fLookSensitivity, 0.2f, 3.0f, "%.1fx", "Camera speed while looking around.");
			CheckboxSetting("Invert vertical look", Key::bLookInvertY, "Flip up and down.");
			CheckboxSetting("Clear lingering sounds when you get up", Key::bClearSoundsOnGetUp,
				"Stops stuck sounds (like a looping heartbeat) when you get up.");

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
			ImGuiMCP::TextDisabled("Game hours.");
			SliderSetting("Remind me every", Key::fEffectNotifyEvery, 0.0f, 24.0f, "%.0f h",
				"Game hours between time-left reminders. 0: off.");
		}

		/// @brief Refreshes the HUD widget when a setting it shows changed (sliders move it live).
		void WatchHud()
		{
			static std::string shown;
			std::string now;
			for (const char* key : { Key::bHudRespawn, Key::iHudSide, Key::fHudX, Key::fHudY, Key::fHudScale, Key::fHudOpacity,
					 Key::iRespawnDestination, Key::bAllowRespawnWhereFell }) {
				now += std::to_string(Settings::Get(key)) + ";";
			}
			if (now != shown) {
				shown = now;
				Hud::Refresh();
			}
		}

		void __stdcall RenderHud()
		{
			ImGuiMCP::SeparatorText("Respawn point");
			CheckboxSetting("Show where you respawn", Key::bHudRespawn, "The destination set in Respawn, and its place. Needs Prisma UI.");
			if (Settings::GetBool(Key::bHudRespawn)) {
				static const char* kSides[] = { "Left", "Right" };
				ComboSetting("Side", Key::iHudSide, kSides, 2, "");
				SliderSetting("From the side", Key::fHudX, 0.0f, 95.0f, "%.1f%%", "Distance from that edge of the screen.");
				SliderSetting("From the top", Key::fHudY, 0.0f, 95.0f, "%.1f%%", "");
				SliderSetting("Size", Key::fHudScale, 50.0f, 200.0f, "%.0f%%", "");
				SliderSetting("Opacity", Key::fHudOpacity, 10.0f, 100.0f, "%.0f%%", "");
			}
			WatchHud();
			SaveButton();
		}

		void __stdcall RenderDeath()
		{
			ImGuiMCP::SeparatorText("Timed effects");
			EffectTimers();

			ImGuiMCP::SeparatorText("Fall");
			ImGuiMCP::TextWrapped("Every time you go down.");
			CheckboxSetting("Shaken", Key::bShaken,
				"After getting up: -25 Stamina, -20% Stamina regen. Doesn't stack.");
			if (Settings::GetBool(Key::bShaken)) {
				SliderSetting("Shaken lasts", Key::fShakenHours, 1.0f, 72.0f, "%.0f h", "Game hours.");
			}
			SliderSetting("Who brought you down: last hit within", Key::fBlameSeconds, 1.0f, 15.0f, "%.0f s",
				"Real seconds. No hit in this time (falls, traps): no one to blame.");

			ImGuiMCP::SeparatorText("Death");
			ImGuiMCP::TextWrapped("When you respawn or pay the price.");
			CheckboxSetting("Vengeance", Key::bVengeance,
				"Kill your killer: +25 Health and Stamina, plus gold. A marker shows them.");
			if (Settings::GetBool(Key::bVengeance)) {
				static const char* const kAfter[] = { "Only after you die (respawn or pay the price)", "After every fall" };
				ComboSetting("Vengeance after", Key::iVengeanceAfter, kAfter, 2,
					"Only after you die: stops farming the same enemy.");
				SliderSetting("Vengeance lasts", Key::fVengeanceHours, 1.0f, 72.0f, "%.0f h", "Game hours.");
				SliderSetting("Vengeance gold per enemy level", Key::fVengeanceGoldPerLevel, 0.0f, 100.0f, "%.0f",
					"Enemy level x this.");
			}

			CheckboxSetting("Leave your belongings where you fell", Key::bBackpack,
				"On respawn, a satchel with part of your items and gold stays where you fell. Dying again loses it.");
			if (Settings::GetBool(Key::bBackpack)) {
				SliderSetting("Items left in it", Key::fBackpackItemPercent, 0.0f, 100.0f, "%.0f%%", "Share of each stack. Single items roll this chance.");
				SliderSetting("Gold left in it", Key::fBackpackGoldPercent, 0.0f, 100.0f, "%.0f%%", "Share of your gold.");
				CheckboxSetting("Equipped items too", Key::bBackpackEquipped, "Off: what you wear and hold stays.");
				Label("What goes into the satchel", "Quest items always stay.");
				if (ImGuiMCP::BeginTable("##RavenSatchelKinds", 3, ImGuiMCP::ImGuiTableFlags_SizingStretchSame)) {
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Weapons", Key::bBackpackWeapons, "");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Armor and clothes", Key::bBackpackArmor,
						Patches::Has(Patches::kMyPrecious) ? "Jewelry included. My Precious patch: rings count as worn."
												   : "Jewelry included.");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Arrows and bolts", Key::bBackpackAmmo, "");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Potions and food", Key::bBackpackPotions, "Potions, poisons, food, drinks.");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Ingredients", Key::bBackpackIngredients, "");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Books and scrolls", Key::bBackpackBooks, "Books, notes, tomes, scrolls.");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Soul gems", Key::bBackpackSoulGems, "");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Keys", Key::bBackpackKeys, "");
					ImGuiMCP::TableNextColumn();
					CheckboxSetting("Everything else", Key::bBackpackMisc, "Anything not listed above.");
					ImGuiMCP::EndTable();
				}
				CheckboxSetting("Keep favorites", Key::bBackpackKeepFavorites, "Favorites stay with you.");
				CheckboxSetting("Make the satchel glow", Key::bBackpackGlow, "Easier to spot. Ends when you loot it.");
			}
			SaveButton();
		}

		void __stdcall RenderNotifications()
		{
			ImGuiMCP::SeparatorText("Notifications");
			CheckboxSetting("Show notifications", Key::bNotifications, "Short messages on screen.");
			if (!Settings::GetBool(Key::bNotifications)) {
				SaveButton();
				return;
			}
			SliderSetting("Notification time", Key::fNotificationSeconds, 2.0f, 15.0f, "%.0f s", "");
			ImGuiMCP::TextWrapped("Wait while sleep, level up or stats menus are open.");
			SliderSetting("From the left", Key::fNotifyX, 0.0f, 100.0f, "%.1f%%", "Where their center sits. 50% = middle. Needs Prisma UI, like the rest below.");
			SliderSetting("From the top", Key::fNotifyY, 0.0f, 90.0f, "%.1f%%", "");
			SliderSetting("Size", Key::fNotifyScale, 50.0f, 200.0f, "%.0f%%", "");
			SliderSetting("Opacity", Key::fNotifyOpacity, 10.0f, 100.0f, "%.0f%%", "");

			ImGuiMCP::SeparatorText("What to show");
			CheckboxSetting("Getting up and respawning", Key::bNotifyGetUp, "Who got you up, Toll and destination.");
			CheckboxSetting("Raven's Toll easing", Key::bNotifyToll, "When the Toll goes down.");
			static const char* const kSaved[] = { "Never", "Only the place you respawn at", "Every place" };
			ComboSetting("Respawn point saved", Key::iNotifySaved, kSaved, 3,
				"\"Only the place you respawn at\" follows Respawn > Respawn at.");
			CheckboxSetting("Debt", Key::bNotifyDebt, "New debt, payments, debt cleared.");
			CheckboxSetting("Vengeance", Key::bNotifyVengeance, "Avenging yourself.");
			CheckboxSetting("Timed effects", Key::bNotifyEffects, "Effects ending, and reminders.");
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
			CheckboxSetting("No limit", Key::bTollNoLimit,
				"The limit never blocks getting up.");
			IntSliderSetting("Get-ups before a respawn", Key::iTollLimit, 1, 10,
				"Each helped get-up adds 1. At the limit you must respawn.");
			Toll::SyncLimit();
			if (Toll::Available()) {
				const int  toll = Toll::Current();
				const int  limit = Toll::Limit();
				const auto overlay = std::format("{} / {}", toll, limit);
				Label("Current Toll", "Helped get-ups since your last respawn.");
				ImGuiMCP::ProgressBar(std::clamp(static_cast<float>(toll) / static_cast<float>(limit), 0.0f, 1.0f),
					ImGuiMCP::ImVec2{ -1.0f, 0.0f }, overlay.c_str());
				Tip("Helped get-ups since your last respawn.");
				if (toll >= limit && !Settings::GetBool(Key::bTollNoLimit)) {
					ImGuiMCP::TextDisabled("At the limit: respawn or wait for the Toll to ease.");
				}
			} else {
				ImGuiMCP::TextDisabled("Raven.esp not loaded.");
			}

			ImGuiMCP::SeparatorText("Wounds");
			static const char* const kWounds[] = { "Off", "On", "Always on" };
			ComboSetting("Raven's wounds", Key::iTollWounds, kWounds, 3,
				"The Toll lowers your max Health in 3 steps. Heals as the Toll eases. On: off when another injury mod takes over.");
			if (Settings::GetInt(Key::iTollWounds) != 0) {
				if (Patches::PluginLoaded("BladeAndBlunt.esp")) {
					ImGuiMCP::TextDisabled(Settings::GetInt(Key::iTollWounds) == 1 ? "Blade and Blunt active: Raven's wounds are off."
					                                                               : "Blade and Blunt active: both apply.");
				}
				SliderSetting("Minor wound", Key::fWoundMinor, 0.0f, 50.0f, "%.0f%% Health", "Max Health lost, first third of the limit.");
				SliderSetting("Major wound", Key::fWoundMajor, 0.0f, 75.0f, "%.0f%% Health", "Max Health lost, second third.");
				SliderSetting("Critical wound", Key::fWoundCritical, 0.0f, 90.0f, "%.0f%% Health", "Max Health lost at the limit.");
			}

			ImGuiMCP::SeparatorText("Easing the Toll");
			static const char* const kDecay[] = { "Never", "While sleeping", "As time passes" };
			ComboSetting("The Toll eases", Key::iTollDecayMode, kDecay, 3,
				"How the Toll drops by itself, 1 at a time.");
			CheckboxSetting("Forgotten Death only when down", Key::bFdOnlyDown,
				"On: it only gets you up and does nothing standing. Off: drinking one standing eases the Toll by 1.");
			if (Settings::GetInt(Key::iTollDecayMode) != 0) {
				SliderSetting("Hours for each point", Key::fTollDecayHours, 1.0f, 48.0f, "%.0f h",
					"Game hours per point.");
			}

			SaveButton();
		}

		void __stdcall RenderPayThePrice()
		{
			ImGuiMCP::SeparatorText("Respawn here and pay the price");
			CheckboxSetting("Offer it on the downed screen", Key::bPayThePrice,
				"When nothing else gets you up: get up here, owe gold and lose max Health until paid.");
			SliderSetting("Gold per player level", Key::fPriceGoldPerLevel, 10.0f, 200.0f, "%.0f", "Your level x this. Adds to your debt.");
			SliderSetting("Health lost while in debt", Key::fPriceHealthPercent, 5.0f, 50.0f, "%.0f%%",
				"Of base Health. Doesn't stack.");

			ImGuiMCP::SeparatorText("Your debt");
			if (Toll::Available()) {
				const int debt = Toll::Debt();
				if (debt > 0) {
					ImGuiMCP::Text("You owe Death %d gold.", debt);
					if (ImGuiMCP::Button("Pay debt")) {
						Requests::Push(Request::kPayDebt);
						Log::Info("Pay debt requested from the menu (runs within 2 s after closing the menu)");
					}
					Tip("Pays what you can when the menu closes.");
				} else {
					ImGuiMCP::TextDisabled("You owe nothing.");
				}
			} else {
				ImGuiMCP::TextDisabled("Raven.esp not loaded.");
			}

			ImGuiMCP::SeparatorText("Temple priests");
			ImGuiMCP::TextWrapped("Temple priests take your debt and, for an offering, clear the Toll.");
			SliderSetting("Offering per Toll point and level", Key::fTollPriestGoldPerLevel, 0.0f, 100.0f, "%.0f",
				"Toll x your level x this.");
			if (Toll::Available() && Toll::Current() > 0) {
				ImGuiMCP::Text("Easing your Toll now costs %d gold.", Toll::PriestPrice());
			}
			SaveButton();
		}

		/// @brief A Raven.esp recipe: each ingredient with how many you carry (grey when short), then where to craft it.
		void RecipeLines(RE::FormID a_recipe)
		{
			const auto recipe = Crafting::Recipe(a_recipe);
			if (recipe.empty()) {
				ImGuiMCP::TextDisabled("Raven.esp not loaded.");
			}
			for (const auto& item : recipe) {
				const auto line = std::format("{} x {}  (you have {})", item.needed, item.name, item.carried);
				if (item.carried >= item.needed) {
					ImGuiMCP::TextUnformatted(line.c_str());
				} else {
					ImGuiMCP::TextDisabled("%s", line.c_str());
				}
			}
			for (const auto& station : Crafting::Stations()) {
				ImGuiMCP::BulletText("Craft it at: %s", station.c_str());
			}
		}

		/// @brief The chances of one item in the three places it turns up.
		void LootChances(const char* a_corpseKey, const char* a_bossChestKey, const char* a_vendorKey)
		{
			IntSliderSetting("Draugr and warlock corpses (%)", a_corpseKey, 0, 100,
				"Any draugr, necromancers, conjurers. 0: off.");
			IntSliderSetting("Draugr boss chests (%)", a_bossChestKey, 0, 100, "Final chest of draugr crypts. 0: off.");
			IntSliderSetting("Shady merchants (%)", a_vendorKey, 0, 100,
				"Babette, Falion, Khajiit caravans and similar. 0: off.");
		}

		/// @brief One item on the Loot page: what it does, how many you carry, its recipe and where it turns up.
		void LootItem(const char* a_name, const char* a_effect, RE::FormID a_item, RE::FormID a_recipe,
			const char* a_corpseKey, const char* a_bossChestKey, const char* a_vendorKey)
		{
			ImGuiMCP::SeparatorText(a_name);
			ImGuiMCP::TextWrapped("%s", a_effect);
			ImGuiMCP::Text("You carry: %d", Crafting::Carried(a_item));
			ImGuiMCP::TextDisabled("Recipe");
			RecipeLines(a_recipe);
			ImGuiMCP::TextDisabled("Where it turns up");
			LootChances(a_corpseKey, a_bossChestKey, a_vendorKey);
		}

		void __stdcall RenderLoot()
		{
			LootItem("Forgotten Death", "Down: gets you up (+1 Toll). Standing: eases the Toll by 1 (optional).",
				Crafting::kForgottenDeath, Crafting::kForgottenDeathRecipe, Key::iLootCorpseChance,
				Key::iLootBossChestChance, Key::iLootVendorChance);
			LootItem("Raven Retreat", "Marks a checkpoint where you stand.", Crafting::kRavenRetreat,
				Crafting::kRavenRetreatRecipe, Key::iLootRetreatCorpseChance, Key::iLootRetreatBossChestChance,
				Key::iLootRetreatVendorChance);
			Loot::ApplyChances();
			SaveButton();
		}

		void __stdcall RenderFollowers()
		{
			ImGuiMCP::SeparatorText("Companions win the fight");
			CheckboxSetting("Get up when your companions win", Key::bFollowersWin,
				"Fight over with a follower standing: you get up (+1 Toll).");
			if (Settings::GetBool(Key::bFollowersWin)) {
				SliderSetting("Fight area", Key::fFightOverRadius, 1000.0f, 8000.0f, "%.0f units",
					"Farther enemies don't count. ~70 units = 1 m.");
			}

			ImGuiMCP::SeparatorText("Followers run to you");
			CheckboxSetting("Followers run to get you up", Key::bFollowerRescue,
				"Nearest followers run to you and get you up (+1 Toll).");
			CheckboxSetting("Followers say a line when they get you up", Key::bFollowerLines,
				"Subtitle only (Fuz Ro D-oh).");
			if (Settings::GetBool(Key::bFollowerRescue)) {
				IntSliderSetting("How many followers come", Key::iRescueMax, 1, 3, "");
				SliderSetting("Farthest follower that comes", Key::fRescueDistance, 1000.0f, 12000.0f, "%.0f units",
					"Farther followers stay. ~70 units = 1 m.");
				SliderSetting("Time to get you up", Key::fReviveSeconds, 0.0f, 30.0f, "%.0f s",
					"A hit stops it; they fight back, then try again.");
			}

			ImGuiMCP::SeparatorText("Getting up");
			SliderSetting("Health when helped up", Key::fReviveHealth, 10.0f, 100.0f, "%.0f%%",
				"When followers get you up.");
			SliderSetting("Enemies heal", Key::fFoeHeal, 0.0f, 100.0f, "%.0f%%",
				"When you get up or respawn, enemies fighting you heal this much of their max Health. 0 = off.");
			SaveButton();
		}

		/// @brief A checkbox that works through a FOMOD patch. Without the patch only a note says how to get it.
		void PatchSetting(std::string_view a_patch, const char* a_label, const char* a_key, const char* a_tip)
		{
			if (Patches::Has(a_patch)) {
				CheckboxSetting(a_label, a_key, a_tip);
			} else {
				const auto name = Patches::Name(a_patch);
				ImGuiMCP::TextDisabled("%s: needs %.*s and its Raven patch.", a_label,
					static_cast<int>(name.size()), name.data());
			}
		}

		/// @brief A cheat button: queues a_request for the player script, which runs it once the menu is closed.
		void CheatButton(const char* a_label, Request a_request, const char* a_tip)
		{
			if (ImGuiMCP::Button(a_label)) {
				Requests::Push(a_request);
				g_cheatStatus = std::string(a_label) + ": runs when the menu closes.";
				Log::Info(std::string("Cheat requested from the menu: ") + a_label);
			}
			Tip(a_tip);
		}

		void __stdcall RenderCheats()
		{
			ImGuiMCP::TextWrapped("Buttons run when the menu closes.");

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
				CheatButton("Get it all back", Request::kSatchelBack, "");
			} else {
				ImGuiMCP::TextDisabled("No satchel waiting.");
			}

			ImGuiMCP::SeparatorText("Raven's Toll and debt");
			if (Toll::Available()) {
				ImGuiMCP::Text("Toll: %d / %d    Debt: %d gold", Toll::Current(), Toll::Limit(), Toll::Debt());
			}
			CheatButton("Clear the Toll", Request::kClearToll, "");
			ImGuiMCP::SameLine();
			CheatButton("Forgive the debt", Request::kForgiveDebt, "");

			ImGuiMCP::SeparatorText("Effects and items");
			CheatButton("Remove Shaken", Request::kRemoveShaken, "");
			ImGuiMCP::SameLine();
			CheatButton("Gain Vengeance", Request::kGainVengeance, "No gold.");
			ImGuiMCP::SameLine();
			CheatButton("Give a Forgotten Death", Request::kGiveForgottenDeath, "");
			ImGuiMCP::SameLine();
			CheatButton("Give a Raven Retreat", Request::kGiveRavenRetreat, "");

			if (!g_cheatStatus.empty()) {
				ImGuiMCP::TextDisabled("%s", g_cheatStatus.c_str());
			}
		}

		void __stdcall RenderRespawn()
		{
			const auto& kItems = Destinations::kPreferenceNames;
			ImGuiMCP::SeparatorText("Destination");
			CheckboxSetting("Allow respawning where you fell", Key::bAllowRespawnWhereFell,
				"Off: used only as a last resort.");
			ComboSetting("Respawn at", Key::iRespawnDestination, kItems.data(), static_cast<int>(kItems.size()),
				"Last bed: bed or Raven Retreat. Checkpoint: fire or Raven Retreat. Checkpoint or last bed: any of them. The newest wins. Last location: where you entered the current place (e.g. a dungeon door).");

			ImGuiMCP::SeparatorText("Checkpoint");
			ImGuiMCP::TextWrapped("Use a Raven Retreat or the key to mark a checkpoint. Not in combat.");
			KeySetting("Set a checkpoint", Key::iKeyCheckpoint, "Uses a Raven Retreat unless checkpoints are free.");
			ImGuiMCP::TextDisabled("Recipe and how many you carry: see Loot.");
			CheckboxSetting("Free checkpoints", Key::bCheckpointFree, "The key needs no Raven Retreat.");
			PatchSetting(Patches::kCampfire, "Resting at a fire sets a checkpoint", Key::bCampfireCheckpoint,
				"Sit or wait next to any fire. Not beds, workbenches or tasks like digging. Free.");
			CheckboxSetting("Mark the checkpoint", Key::bCheckpointMarker, "");
			if (Settings::GetBool(Key::bCheckpointMarker)) {
				static const char* kStyles[] = { "Raven's Fire", "Skull and feather" };
				ComboSetting("Look", Key::iCheckpointStyle, kStyles, 2,
					"Raven's Fire: a green fire you can rest at. With Campfire it counts as a Campfire fire.");
				if (Settings::GetInt(Key::iCheckpointStyle) == 1) {
					static const char* kParticles[] = { "None", "Green flame", "Dark mist" };
					CheckboxSetting("Glow", Key::bCheckpointGlow, "The skull glows.");
					ComboSetting("Particles", Key::iCheckpointParticles, kParticles, 3, "");
				}
			}

			static const char* kQuestModes[] = { "Off", "In the journal", "Tracked" };
			ComboSetting("Map marker", Key::iCheckpointQuest, kQuestModes, 3,
				"A Misc objective on the checkpoint. In the journal: track it there to see it on the map.");
			PatchSetting(Patches::kComap, "Campfire icon on the map", Key::bCheckpointMapIcon,
				"Skyrim's own map only: not in interiors or Solstheim.");

			ImGuiMCP::SeparatorText("Raven's Fire");
			static const char* kRestCosts[] = { "Off", "Free", "1 Raven Retreat", "Gold", "1 dragon soul" };
			ComboSetting("Rest", Key::iBonfireRest, kRestCosts, 5,
				"Heals Health, Magicka, Stamina and injuries, restores needs. Once per checkpoint, not in combat.");
			if (Settings::GetInt(Key::iBonfireRest) == 3) {
				SliderSetting("Rest gold per level", Key::fBonfireRestGoldPerLevel, 1.0f, 100.0f, "%.0f", "Your level x this.");
			}
			static const char* kTollCosts[] = { "Off", "Gold", "1 dragon soul" };
			ComboSetting("Ease the Toll", Key::iBonfireToll, kTollCosts, 3, "Sets the Toll to 0. Gold: the temple's price.");

			ImGuiMCP::SeparatorText("On respawn");
			PatchSetting(Patches::kSmi, "Reset hunger, cold and fatigue", Key::bRestoreNeeds, "");
			PatchSetting(Patches::kBnb, "Remove injuries", Key::bClearInjuries, "");

			ImGuiMCP::SeparatorText("Saved places");
			for (int i = 0; i < kDestinationCount; ++i) {
				const auto label = Destinations::Label(static_cast<Destination>(i));
				if (label.empty()) {
					ImGuiMCP::TextDisabled("%s: not known yet", kItems[i]);
				} else {
					ImGuiMCP::TextUnformatted(label.c_str());
				}
			}
			WatchHud();
			SaveButton();
		}

		void __stdcall RenderDebug()
		{
			static const char* const kLevels[] = { "Debug", "Info", "Warning", "Error" };
			ImGuiMCP::SeparatorText("Logs");
			CheckboxSetting("Write debug logs", Key::bDebugLog, "Raven.log in My Games/Skyrim Special Edition/SKSE. Errors always logged.");
			ComboSetting("Minimum level", Key::iLogLevel, kLevels, 4, "");

			ImGuiMCP::SeparatorText("Tools");
			if (ImGuiMCP::Button("Simulate a fall")) {
				Requests::Push(Request::kSimulateFall);
				Log::Info("Debug: fall requested from the menu (runs within 2 s after closing the menu)");
			}
			Tip("Runs when the menu closes.");
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Clear saved places")) {
				Requests::Push(Request::kClearDestinations);
			}
			Tip("Forgets all respawn places.");
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Test notification")) {
				Notify::Send("The Raven watches", "This is how Raven's notifications look.");
			}
			Tip("");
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

	void ConfigMenu::Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			Log::Error("SKSE Menu Framework not found: settings menu unavailable");
			return;
		}
		SKSEMenuFramework::SetSection("Raven - A Death Overhaul");
		SKSEMenuFramework::AddSectionItem("General", RenderGeneral);
		SKSEMenuFramework::AddSectionItem("HUD", RenderHud);
		SKSEMenuFramework::AddSectionItem("Death", RenderDeath);
		SKSEMenuFramework::AddSectionItem("Raven's Toll", RenderToll);
		SKSEMenuFramework::AddSectionItem("Loot", RenderLoot);
		SKSEMenuFramework::AddSectionItem("Pay the price", RenderPayThePrice);
		SKSEMenuFramework::AddSectionItem("Followers", RenderFollowers);
		SKSEMenuFramework::AddSectionItem("Respawn", RenderRespawn);
		SKSEMenuFramework::AddSectionItem("Notifications", RenderNotifications);
		SKSEMenuFramework::AddSectionItem("Cheats", RenderCheats);
		SKSEMenuFramework::AddSectionItem("Debug", RenderDebug);
		SKSEMenuFramework::AddInputEvent(OnInput);
		Log::Info("Settings menu registered");
	}
}
