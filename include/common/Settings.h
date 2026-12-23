#pragma once

namespace Raven
{
	/// @brief Raven.ini settings: defaults, then the file, edited live by the settings menu.
	class Settings
	{
	public:
		/// @brief Every setting's name. Use these instead of string literals, so a typo fails to compile.
		/// The player script passes the same names as strings; an unknown one is logged as an error once.
		struct Key
		{
		static constexpr const char* bEnabled = "bEnabled";
		static constexpr const char* bTimerEnabled = "bTimerEnabled";
		static constexpr const char* fTimerSeconds = "fTimerSeconds";
		static constexpr const char* iRespawnDestination = "iRespawnDestination";
		static constexpr const char* bAllowRespawnWhereFell = "bAllowRespawnWhereFell";
		static constexpr const char* bRestoreNeeds = "bRestoreNeeds";
		static constexpr const char* bClearInjuries = "bClearInjuries";
		static constexpr const char* bNotifications = "bNotifications";
		static constexpr const char* iDownedMusic = "iDownedMusic";
		static constexpr const char* iTollLimit = "iTollLimit";
		static constexpr const char* bTollNoLimit = "bTollNoLimit";
		static constexpr const char* iTollWounds = "iTollWounds";
		static constexpr const char* fWoundMinor = "fWoundMinor";
		static constexpr const char* fWoundMajor = "fWoundMajor";
		static constexpr const char* fWoundCritical = "fWoundCritical";
		static constexpr const char* iTollDecayMode = "iTollDecayMode";
		static constexpr const char* bFdOnlyDown = "bFdOnlyDown";
		static constexpr const char* fTollDecayHours = "fTollDecayHours";
		static constexpr const char* bFollowersWin = "bFollowersWin";
		static constexpr const char* fFightOverRadius = "fFightOverRadius";
		static constexpr const char* bFollowerRescue = "bFollowerRescue";
		static constexpr const char* iRescueMax = "iRescueMax";
		static constexpr const char* fRescueDistance = "fRescueDistance";
		static constexpr const char* fReviveHealth = "fReviveHealth";
		static constexpr const char* fFoeHeal = "fFoeHeal";
		static constexpr const char* fReviveSeconds = "fReviveSeconds";
		static constexpr const char* bShaken = "bShaken";
		static constexpr const char* fShakenHours = "fShakenHours";
		static constexpr const char* bPayThePrice = "bPayThePrice";
		static constexpr const char* fPriceGoldPerLevel = "fPriceGoldPerLevel";
		static constexpr const char* fPriceHealthPercent = "fPriceHealthPercent";
		static constexpr const char* fTollPriestGoldPerLevel = "fTollPriestGoldPerLevel";
		static constexpr const char* bBackpack = "bBackpack";
		static constexpr const char* fBackpackGoldPercent = "fBackpackGoldPercent";
		static constexpr const char* fBackpackItemPercent = "fBackpackItemPercent";
		static constexpr const char* bBackpackEquipped = "bBackpackEquipped";
		static constexpr const char* bBackpackWeapons = "bBackpackWeapons";
		static constexpr const char* bBackpackArmor = "bBackpackArmor";
		static constexpr const char* bBackpackAmmo = "bBackpackAmmo";
		static constexpr const char* bBackpackPotions = "bBackpackPotions";
		static constexpr const char* bBackpackIngredients = "bBackpackIngredients";
		static constexpr const char* bBackpackBooks = "bBackpackBooks";
		static constexpr const char* bBackpackSoulGems = "bBackpackSoulGems";
		static constexpr const char* bBackpackKeys = "bBackpackKeys";
		static constexpr const char* bBackpackMisc = "bBackpackMisc";
		static constexpr const char* bBackpackKeepFavorites = "bBackpackKeepFavorites";
		static constexpr const char* bBackpackGlow = "bBackpackGlow";
		static constexpr const char* fBlameSeconds = "fBlameSeconds";
		static constexpr const char* fEffectNotifyEvery = "fEffectNotifyEvery";
		static constexpr const char* bNotifyEffects = "bNotifyEffects";
		static constexpr const char* iKeyCheckpoint = "iKeyCheckpoint";
		static constexpr const char* bCheckpointFree = "bCheckpointFree";
		static constexpr const char* bCampfireCheckpoint = "bCampfireCheckpoint";
		static constexpr const char* bCheckpointMarker = "bCheckpointMarker";
		static constexpr const char* bCheckpointGlow = "bCheckpointGlow";
		static constexpr const char* iCheckpointParticles = "iCheckpointParticles";
		static constexpr const char* iCheckpointStyle = "iCheckpointStyle";
		static constexpr const char* iCheckpointQuest = "iCheckpointQuest";
		static constexpr const char* bCheckpointMapIcon = "bCheckpointMapIcon";
		static constexpr const char* iBonfireRest = "iBonfireRest";
		static constexpr const char* fBonfireRestGoldPerLevel = "fBonfireRestGoldPerLevel";
		static constexpr const char* iBonfireToll = "iBonfireToll";
		static constexpr const char* bHudRespawn = "bHudRespawn";
		static constexpr const char* fNotifyX = "fNotifyX";
		static constexpr const char* fNotifyY = "fNotifyY";
		static constexpr const char* fNotifyScale = "fNotifyScale";
		static constexpr const char* fNotifyOpacity = "fNotifyOpacity";
		static constexpr const char* iHudSide = "iHudSide";
		static constexpr const char* fHudX = "fHudX";
		static constexpr const char* fHudY = "fHudY";
		static constexpr const char* fHudScale = "fHudScale";
		static constexpr const char* fHudOpacity = "fHudOpacity";
		static constexpr const char* bVengeance = "bVengeance";
		static constexpr const char* bFollowerLines = "bFollowerLines";
		static constexpr const char* bNotifyGetUp = "bNotifyGetUp";
		static constexpr const char* bNotifyToll = "bNotifyToll";
		static constexpr const char* iNotifySaved = "iNotifySaved";
		static constexpr const char* bNotifyDebt = "bNotifyDebt";
		static constexpr const char* bNotifyVengeance = "bNotifyVengeance";
		static constexpr const char* fVengeanceHours = "fVengeanceHours";
		static constexpr const char* iVengeanceAfter = "iVengeanceAfter";
		static constexpr const char* fVengeanceGoldPerLevel = "fVengeanceGoldPerLevel";
		static constexpr const char* iLootCorpseChance = "iLootCorpseChance";
		static constexpr const char* iLootBossChestChance = "iLootBossChestChance";
		static constexpr const char* iLootVendorChance = "iLootVendorChance";
		static constexpr const char* iLootRetreatCorpseChance = "iLootRetreatCorpseChance";
		static constexpr const char* iLootRetreatBossChestChance = "iLootRetreatBossChestChance";
		static constexpr const char* iLootRetreatVendorChance = "iLootRetreatVendorChance";
		static constexpr const char* fNotificationSeconds = "fNotificationSeconds";
		static constexpr const char* bHotkeysEnabled = "bHotkeysEnabled";
		static constexpr const char* iKeyForgottenDeath = "iKeyForgottenDeath";
		static constexpr const char* iKeyRespawn = "iKeyRespawn";
		static constexpr const char* iKeyPayThePrice = "iKeyPayThePrice";
		static constexpr const char* iKeyLook = "iKeyLook";
		static constexpr const char* fLookSensitivity = "fLookSensitivity";
		static constexpr const char* bLookInvertY = "bLookInvertY";
		static constexpr const char* bClearSoundsOnGetUp = "bClearSoundsOnGetUp";
		static constexpr const char* bDebugLog = "bDebugLog";
		static constexpr const char* iLogLevel = "iLogLevel";
		};

		static void Load();
		static bool Save();
		static std::string LastSave();
		static std::string LoadedFrom();
		static double Get(const std::string& a_key);
		static void Set(const std::string& a_key, double a_value);
		static bool Has(const std::string& a_key);
		static bool GetBool(const std::string& a_key) { return Get(a_key) != 0.0; }
		static float GetFloat(const std::string& a_key) { return static_cast<float>(Get(a_key)); }
		static int GetInt(const std::string& a_key) { return static_cast<int>(Get(a_key)); }

	private:
		static void ReportUnknown(const std::string& a_key);
	};

	using Key = Settings::Key;
}
