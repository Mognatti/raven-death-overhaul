"""Builds data/Raven.esp (ESL-flagged) from scratch, and the patch plugins.

Run: python3 tools/build_esp.py [--data path/to/Skyrim Special Edition/Data]
Raven - CoMAP.esp is only rebuilt with --data: it carries copies of two Update.esm records.
"""
import pathlib
import struct
import sys
import zlib


class FormIds:
    """Form IDs used by the plugin.

    Own records use master index 1, because Raven.esp has one master (Skyrim.esm).
    The Skyrim.esm ones were read from Skyrim.esm itself, or from UESP for the ingredients.
    """

    QUEST = 0x01000800
    """RavenQuest: holds the essential PlayerRef alias that runs RavenPlayerAlias."""
    RESCUE_QUEST = 0x01000801
    """RavenRescueQuest: 3 aliases that followers are forced into to run to the downed player."""
    RESCUE_PACK = 0x01000802
    """RavenRescueRunToPlayer: the package those aliases carry."""
    TOLL = 0x01000803
    """RavenToll: get-ups with help since the last respawn."""
    TOLL_LIMIT = 0x01000804
    """RavenTollLimit: iTollLimit, copied in by the plugin. Needs Widget reads both globals."""
    NO_BENCH = 0x01000805
    """Keyword that no station uses: a recipe keeps it until the plugin finds its station."""
    FD_EFFECT = 0x01000806
    """Forgotten Death's effect: shows the description and the use effects, the alias script does the work."""
    FORGOTTEN_DEATH = 0x01000807
    RECIPE_COOKPOT = 0x01000808
    """On CraftingCookpot from the start, so mods that list cooking recipes at data load (Hearthcooking) see it."""
    SHAKEN_STAMINA = 0x0100080A
    """Shaken's shown effect: lower maximum Stamina."""
    SHAKEN_STAMINA_RATE = 0x0100080B
    """Shaken's hidden second effect: slower Stamina regeneration."""
    SHAKEN = 0x0100080C
    """RavenShaken: the ability the alias script adds after a fall and takes away when it runs out."""
    LOOT_CORPSE = 0x0100080D
    """RavenLootCorpse: one Forgotten Death at 5%, added by the plugin to the draugr and warlock death items."""
    LOOT_BOSS_CHEST = 0x0100080E
    """RavenLootBossChest: one Forgotten Death at 25%, added by the plugin to draugr boss chests."""
    LOOT_VENDOR = 0x0100080F
    """RavenLootVendor: one Forgotten Death at 50%, added by the plugin to shady merchants' chests."""
    DEBT = 0x01000810
    """RavenDebt: gold owed for "Respawn here and pay the price". Paid in the menu or to a priest."""
    TOLL_PRICE = 0x01000811
    """RavenTollPrice: gold a priest asks to ease the Toll to 0, kept up to date by the alias script."""
    PRICE_HEALTH = 0x01000812
    """The price's effect: lower maximum Health. The alias script sets the magnitude (a % of base Health)."""
    PRICE = 0x01000813
    """RavenPrice: the ability that holds the price's effect until the debt is paid."""
    PAY_DEBT_BRANCH = 0x01000814
    PAY_DEBT_TOPIC = 0x01000815
    PAY_DEBT_NOTHING = 0x01000816
    PAY_DEBT_PAID = 0x01000817
    PAY_DEBT_SHORT = 0x01000818
    EASE_TOLL_BRANCH = 0x01000819
    EASE_TOLL_TOPIC = 0x0100081A
    EASE_TOLL_NOTHING = 0x0100081B
    EASE_TOLL_PAID = 0x0100081C
    EASE_TOLL_SHORT = 0x0100081D
    BACKPACK = 0x0100081E
    """RavenBackpack: the satchel left where you fell when you respawn."""
    BACKPACK_QUEST = 0x0100081F
    """RavenBackpackQuest: Misc quest whose objective points at the satchel."""
    VENGEANCE_HEALTH = 0x01000820
    VENGEANCE_STAMINA = 0x01000821
    VENGEANCE = 0x01000822
    """RavenVengeance: the ability added for a while after killing whoever downed you."""
    REVIVE_TOPIC = 0x01000823
    """RavenReviveLines: said by the follower who gets you up (Say from the alias script)."""
    REVIVE_LINES = (0x01000824, 0x01000825, 0x01000826, 0x01000827)
    WOUND_EFFECTS = (0x01000828, 0x01000829, 0x0100082A)
    """Lower maximum Health for each wound; the alias script sets the magnitude (a % of base Health)."""
    WOUNDS = (0x0100082B, 0x0100082C, 0x0100082D)
    """RavenWoundMinor / Major / Critical: Raven's Toll as an injury. Turned off while Blade and Blunt is active, so its own injuries keep working."""
    VENGEANCE_QUEST = 0x0100082E
    """RavenVengeanceQuest: Misc quest whose objective points at whoever killed you, until you take your vengeance."""
    RETREAT_EFFECT = 0x01000830
    """Raven Retreat's effect: shows the description and the sound, the alias script saves the checkpoint."""
    RAVEN_RETREAT = 0x01000831
    """RavenRetreat: a bundle of firewood that lays Raven's Fire and marks a checkpoint when used."""
    RECIPE_RETREAT = 0x01000832
    """Raven Retreat at the cooking pot, beside the Forgotten Death."""
    # 0x01000833 was RavenCheckpointFeather (the old skull and feather marker): free, not reused.
    LOOT_RETREAT_CORPSE = 0x01000834
    """RavenLootRetreatCorpse: one Raven Retreat, added by the plugin to the draugr and warlock death items."""
    LOOT_RETREAT_BOSS_CHEST = 0x01000835
    """RavenLootRetreatBossChest: one Raven Retreat, added by the plugin to draugr boss chests."""
    LOOT_RETREAT_VENDOR = 0x01000836
    """RavenLootRetreatVendor: one Raven Retreat, added by the plugin to shady merchants' chests."""
    EASE_TOLL_OFFER = 0x01000837
    """The priest asks for an offering (RavenTIFEaseTollOffer shows the price) and offers the two choices below.

    No <Global=...> in the line: the game only fills those in topic prompts, not in responses."""
    EASE_TOLL_ACCEPT_TOPIC = 0x01000838
    """"Here is the gold.": the priest takes it (EASE_TOLL_PAID) or says you lack it (EASE_TOLL_SHORT)."""
    EASE_TOLL_DECLINE_TOPIC = 0x01000839
    EASE_TOLL_DECLINE = 0x0100083A
    BONFIRE = 0x0100083B
    """RavenBonfire: the checkpoint's fire, an activator with the vanilla unlit campfire logs and RavenBonfire on it.
    The alias script places it with a green Dwemer flame and a green light."""
    BONFIRE_MENU = 0x0100083C
    """RavenBonfireMenu: what activating the fire shows: rest, ease the Toll or leave, each with its cost."""
    BONFIRE_REST_COST = 0x0100083D
    """RavenBonfireRestCost: iBonfireRest (0 off, 1 free, 2 Raven Retreat, 3 gold, 4 dragon soul), for the menu's buttons."""
    BONFIRE_TOLL_COST = 0x0100083E
    """RavenBonfireTollCost: iBonfireToll (0 off, 1 gold, 2 dragon soul), for the menu's buttons."""
    BONFIRE_RESTED = 0x0100083F
    """RavenBonfireRested: 1 once you rested at this checkpoint's fire, which hides the rest buttons."""
    CHECKPOINT_QUEST = 0x01000840
    """RavenCheckpointQuest: Misc quest whose objective points at the checkpoint, to find it on the map."""
    BONFIRE_COOK = 0x01000841
    """RavenBonfireCook: 1 while the Campfire patch is installed, which shows the fire menu's Cook button."""
    BONFIRE_LIGHT = 0x01000842
    BONFIRE_BED = 0x01000843
    """RavenBonfireBed: an invisible bedroll the fire menu's Sleep places, so you sleep there (and level up in Survival Mode)."""
    """RavenBonfireLight: the fire's green light, brighter and wider than the vanilla DefaultGreen01NS, flickering."""
    CAMPFIRE_LOGS_MODEL = 'Clutter\\WoodFires\\Campfire01Off.nif'
    """Model of the vanilla Campfire01Off static, read from Skyrim.esm (STAT 0x35F4C, OBND -104 -102 -2 92 93 60)."""

    CLASS_PRIEST = 0x00013276
    CLASS_CHILD = 0x00013279
    GREYBEARD_FACTION = 0x0002C6C8
    PRIEST_FACTIONS = (
        0x0005159A,  # JobPriestFaction
        0x000C139A,  # FalkreathHouseofArkayFaction (Runil, whose class is a Conjuration trainer)
        0x000656EA,  # MarkarthTempleofDibellaFaction
        0x000F122C,  # MarkarthHallofDeadFaction
        0x000A2526,  # RiftenTempleofMaraFaction
        0x000C13FD,  # SolitudeTempleoftheDivinesFaction
        0x000ECC44,  # WhiterunTempleofKynarethFaction
        0x00045F66,  # WindhelmHallOfTheDeadFaction
        0x00045F61,  # WindhelmPriestsFaction
    )
    """Temple factions read from Skyrim.esm: several priests (Runil, Danica, Hamal) do not have the Priest class."""
    GOLD = 0x0000000F
    CRAFTING_COOKPOT = 0x000A5CB3
    """CraftingCookpot, the vanilla cooking pot's keyword."""
    CHARRED_SKEEVER_HIDE = 0x00052695
    MUDCRAB_CHITIN = 0x0006BC00
    HAWK_FEATHERS = 0x000E7ED0
    HAGRAVEN_FEATHERS = 0x0003AD66
    CHARCOAL = 0x00033760
    FIREWOOD = 0x0006F993
    FIREWOOD_MODEL = 'Clutter\\Firewood\\Firewood01.nif'
    """Model of the vanilla Firewood, read from Skyrim.esm (MISC 0x6F993 Firewood01, OBND -11 -32 0 10 32 15)."""
    LOC_TYPE_INN = 0x0001CB87
    XMARKER = 0x0000003B
    PLAYER_REF = 0x00000014
    TRAVEL_TEMPLATE = 0x00016FAA

    FD_SHADER = 0x0010BEAD
    """EFSH AlchArmorPoisonFXS: green haze on the body, from the Resist Poison potion."""
    FD_ART = 0x00075271
    """ARTO ReanimateTargetFX: the Reanimate spell's target effect."""
    FD_HIT_SOUND = 0x00056AC5
    """SNDR MAGMysticismSoulTrapCaptureSD."""
    FD_MENU_SOUND = 0x00056AC6
    """SOUN MAGMysticismSoulTrapCapture, played by the script when the item is used from the downed menu."""
    ITM_POTION_UP = 0x0003EDBD
    """SNDR ITMPotionUpSD."""
    ITM_POTION_DOWN = 0x0003EDC0
    """SNDR ITMPotionDownSD."""
    ITM_POTION_USE = 0x000B6435
    """SNDR ITMPotionUse."""
    VENDOR_ITEM_POTION = 0x0008CDEC
    """KYWD VendorItemPotion: what vanilla potions carry; Ultimate Animated Potions NG animates potions with it."""


class Writer:
    """Encodes subrecords, records and groups in the Skyrim SE plugin format."""

    @staticmethod
    def sub(kind, data):
        """A subrecord: type, 16-bit size, data."""
        return kind.encode() + struct.pack('<H', len(data)) + data

    @staticmethod
    def zstring(text):
        """A zero-terminated string."""
        return text.encode('latin1') + b'\0'

    @staticmethod
    def wstring(text):
        """A string prefixed by its 16-bit length, as VMAD uses."""
        return struct.pack('<H', len(text)) + text.encode('latin1')

    @staticmethod
    def u32(value):
        """An unsigned 32-bit value."""
        return struct.pack('<I', value)

    @staticmethod
    def record(kind, form_id, subs, flags=0):
        """A record with form version 44."""
        data = b''.join(subs)
        return kind.encode() + struct.pack('<IIIIHH', len(data), flags, form_id, 0, 44, 0) + data

    @staticmethod
    def group(label, records):
        """A top-level group of one record type."""
        body = b''.join(records)
        return b'GRUP' + struct.pack('<I', 24 + len(body)) + label.encode() + struct.pack('<IIHH', 0, 0, 0, 0) + body

    @staticmethod
    def child_group(parent_id, group_type, records):
        """A group under a record, such as the infos of a topic (type 7)."""
        body = b''.join(records)
        return b'GRUP' + struct.pack('<IIiHHHH', 24 + len(body), parent_id, group_type, 0, 0, 0, 0) + body

    @staticmethod
    def vmad_object(form_id, alias=-1):
        """A VMAD object property value, object format 2."""
        return struct.pack('<Hhi', 0, alias, form_id)


class RavenPlugin(Writer):
    """The records of Raven.esp, in the order they are written."""

    ALIAS_PROPERTIES = [
        ('LocTypeInn', FormIds.LOC_TYPE_INN), ('XMarker', FormIds.XMARKER),
        ('RescueQuest', FormIds.RESCUE_QUEST), ('TollGlobal', FormIds.TOLL),
        ('TollLimitGlobal', FormIds.TOLL_LIMIT), ('ForgottenDeath', FormIds.FORGOTTEN_DEATH),
        ('ForgottenDeathShader', FormIds.FD_SHADER), ('ForgottenDeathArt', FormIds.FD_ART),
        ('ForgottenDeathSound', FormIds.FD_MENU_SOUND), ('ShakenSpell', FormIds.SHAKEN),
        ('DebtGlobal', FormIds.DEBT), ('TollPriceGlobal', FormIds.TOLL_PRICE), ('PriceSpell', FormIds.PRICE),
        ('BackpackBase', FormIds.BACKPACK), ('BackpackQuest', FormIds.BACKPACK_QUEST), ('VengeanceQuest', FormIds.VENGEANCE_QUEST),
        ('VengeanceSpell', FormIds.VENGEANCE), ('ReviveTopic', FormIds.REVIVE_TOPIC),
        ('RavenRetreat', FormIds.RAVEN_RETREAT), ('BackpackGlow', FormIds.FD_SHADER),
    ]
    """Object properties of RavenPlayerAlias, filled from these Form IDs."""

    RECIPE_ITEMS = [(FormIds.CHARRED_SKEEVER_HIDE, 1), (FormIds.MUDCRAB_CHITIN, 1), (FormIds.HAWK_FEATHERS, 1)]
    RETREAT_RECIPE_ITEMS = [(FormIds.FIREWOOD, 1), (FormIds.HAGRAVEN_FEATHERS, 1), (FormIds.CHARCOAL, 1)]
    ALIAS_ESSENTIAL = 0x40
    ALIAS_OPTIONAL_RESERVED = 0x0202
    ALIAS_FORCED_PLAYER = 0x14
    QUEST_START_GAME_ENABLED = 0x0011
    FUNCTION_GET_ITEM_COUNT = 47
    FUNCTION_GET_IS_CLASS = 68
    FUNCTION_GET_IN_FACTION = 71
    FUNCTION_GET_GLOBAL_VALUE = 74
    OPERATOR_EQUAL = 0 << 5
    OPERATOR_GREATER = 2 << 5
    OPERATOR_GREATER_OR_EQUAL = 3 << 5
    CONDITION_OR = 0x01
    CONDITION_USE_GLOBAL = 0x04
    RUN_ON_SUBJECT = 0
    RUN_ON_REFERENCE = 2
    QUEST_TYPE_MISC = 6

    def header(self):
        """TES4: ESL flag, one master."""
        sub, z = self.sub, self.zstring
        return self.record('TES4', 0, [
            sub('HEDR', struct.pack('<fII', 1.71, 83, 0x844)),
            sub('CNAM', z('Mognatti')),
            sub('SNAM', z('Raven - A Death Overhaul')),
            sub('MAST', z('Skyrim.esm')), sub('DATA', struct.pack('<Q', 0)),
        ], flags=0x200)

    def alias_vmad(self):
        """VMAD of RavenQuest: no quest scripts or fragments, RavenPlayerAlias on alias 0."""
        script = self.wstring('RavenPlayerAlias') + b'\x00' + struct.pack('<H', len(self.ALIAS_PROPERTIES))
        for name, form_id in self.ALIAS_PROPERTIES:
            script += self.wstring(name) + b'\x01\x01' + self.vmad_object(form_id)
        vmad = struct.pack('<hhH', 5, 2, 0)
        vmad += b'\x02' + struct.pack('<H', 0) + self.wstring('')
        vmad += struct.pack('<H', 1)
        vmad += self.vmad_object(FormIds.QUEST, 0) + struct.pack('<hhH', 5, 2, 1) + script
        return vmad

    def quest(self):
        """RavenQuest: start game enabled, with the essential PlayerRef alias."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('QUST', FormIds.QUEST, [
            sub('EDID', z('RavenQuest')),
            sub('VMAD', self.alias_vmad()),
            sub('FULL', z('Raven - A Death Overhaul')),
            sub('DNAM', struct.pack('<HBBII', self.QUEST_START_GAME_ENABLED, 60, 0xff, 0, 0)),
            sub('NEXT', b''),
            sub('ANAM', u32(1)),
            sub('ALST', u32(0)),
            sub('ALID', z('PlayerRef')),
            sub('FNAM', u32(self.ALIAS_ESSENTIAL)),
            sub('ALFR', u32(FormIds.PLAYER_REF)),
            sub('VTCK', u32(0)),
            sub('ALED', b''),
        ])

    def rescue_quest(self):
        """RavenRescueQuest: up to 3 followers are forced into its aliases.

        Each alias carries the run-to-the-player package. Priority 120 beats follower frameworks.
        """
        sub, z, u32 = self.sub, self.zstring, self.u32
        subs = [
            sub('EDID', z('RavenRescueQuest')),
            sub('FULL', z('Raven - Follower Rescue')),
            sub('DNAM', struct.pack('<HBBII', self.QUEST_START_GAME_ENABLED, 120, 0xff, 0, 0)),
            sub('NEXT', b''),
            sub('ANAM', u32(3)),
        ]
        for i in range(3):
            subs += [
                sub('ALST', u32(i)),
                sub('ALID', z(f'Rescuer{i + 1}')),
                sub('FNAM', u32(self.ALIAS_OPTIONAL_RESERVED)),
                sub('ALPC', u32(FormIds.RESCUE_PACK)),
                sub('VTCK', u32(0)),
                sub('ALED', b''),
            ]
        return self.record('QUST', FormIds.RESCUE_QUEST, subs)

    def rescue_package(self):
        """Travel package: run to within 96 units of the player, ignoring combat, at any time.

        PKDT flags: preferred speed, ignore combat, weapon drawn, no combat alert; template; run.
        """
        sub, z, u32 = self.sub, self.zstring, self.u32
        no_procedure = [sub('INAM', u32(0)), sub('PDTO', bytes(8))]
        return self.record('PACK', FormIds.RESCUE_PACK, [
            sub('EDID', z('RavenRescueRunToPlayer')),
            sub('PKDT', bytes.fromhex('002090081200020000000000')),
            sub('PSDT', bytes.fromhex('ffff00ffff00000000000000')),
            sub('QNAM', u32(FormIds.RESCUE_QUEST)),
            sub('PKCU', struct.pack('<III', 3, FormIds.TRAVEL_TEMPLATE, 3)),
            sub('ANAM', z('Location')),
            sub('PLDT', struct.pack('<iIi', 0, FormIds.PLAYER_REF, 96)),
            sub('ANAM', z('Bool')), sub('CNAM', b'\x00'),
            sub('ANAM', z('Bool')), sub('CNAM', b'\x00'),
            sub('UNAM', b'\x00'), sub('UNAM', b'\x02'), sub('UNAM', b'\x04'),
            sub('XNAM', b'\x03'),
            sub('POBA', b''), *no_procedure,
            sub('POEA', b''), *no_procedure,
            sub('POCA', b''), *no_procedure,
        ])

    def global_short(self, form_id, editor_id, value, kind=b's'):
        """A GLOB: short by default, long with kind b'l'."""
        sub = self.sub
        return self.record('GLOB', form_id, [sub('EDID', self.zstring(editor_id)), sub('FNAM', kind),
                                             sub('FLTV', struct.pack('<f', value))])

    def forgotten_death_effect(self):
        """Script effect with no script: self, fire and forget, no magnitude, area or duration.

        Drinking it plays the hit shader, the hit art and the on-hit sound.
        """
        data = bytearray(152)
        layout = [
            ('flags: no duration, magnitude, area', '<I', 0x00, 0x200 | 0x400 | 0x800),
            ('magic skill', '<i', 0x0C, -1),
            ('resistance', '<i', 0x10, -1),
            ('hit shader', '<I', 0x20, FormIds.FD_SHADER),
            ('archetype: script', '<I', 0x40, 1),
            ('primary actor value', '<i', 0x44, -1),
            ('casting: fire and forget', '<I', 0x50, 1),
            ('delivery: self', '<I', 0x54, 0),
            ('second actor value', '<i', 0x58, -1),
            ('hit effect art', '<I', 0x60, FormIds.FD_ART),
            ('dual cast scale', '<f', 0x70, 1.0),
        ]
        for _field, fmt, offset, value in layout:
            struct.pack_into(fmt, data, offset, value)
        sub, z = self.sub, self.zstring
        return self.record('MGEF', FormIds.FD_EFFECT, [
            sub('EDID', z('RavenForgottenDeathEffect')),
            sub('FULL', z('Forgotten Death')),
            sub('DATA', bytes(data)),
            sub('SNDD', struct.pack('<II', 5, FormIds.FD_HIT_SOUND)),
            sub('DNAM', z("Gets you up while down. Standing: eases the Toll by 1.")),
        ])

    SHAKEN_STAMINA_LOSS = 25.0
    SHAKEN_RATE_LOSS = 20.0

    AV_STAMINA = 26
    AV_STAMINA_RATE_MULT = 157

    AV_HEALTH = 24
    VENGEANCE_HEALTH_GAIN = 25.0
    VENGEANCE_STAMINA_GAIN = 25.0

    def ability_effect(self, form_id, editor_id, name, actor_value, hidden, description, detrimental=True):
        """A constant peak value modifier on the player, laid out like the game's own
        AbDamageStaminaRateVisible (0x1729D): flags recover, detrimental (unless a buff), no area, painless."""
        data = bytearray(152)
        layout = [
            ('flags', '<I', 0x00, 0x2 | (0x4 if detrimental else 0) | 0x800 | 0x200000 | (0x8000 if hidden else 0)),
            ('magic skill', '<i', 0x0C, -1),
            ('resistance', '<i', 0x10, -1),
            ('archetype: peak value modifier', '<I', 0x40, 34),
            ('actor value', '<i', 0x44, actor_value),
            ('casting: constant effect', '<I', 0x50, 0),
            ('delivery: self', '<I', 0x54, 0),
            ('second actor value', '<i', 0x58, -1),
            ('dual cast scale', '<f', 0x70, 1.0),
        ]
        for _field, fmt, offset, value in layout:
            struct.pack_into(fmt, data, offset, value)
        sub, z = self.sub, self.zstring
        return self.record('MGEF', form_id, [
            sub('EDID', z(editor_id)), sub('FULL', z(name)), sub('DATA', bytes(data)), sub('DNAM', z(description)),
        ])

    def shaken_effects(self):
        """Shaken's two effects: -25 maximum Stamina (shown) and -20% Stamina regeneration (hidden, told in the
        first one's description)."""
        return [
            self.ability_effect(FormIds.SHAKEN_STAMINA, 'RavenShakenStamina', 'Shaken', self.AV_STAMINA, False,
                               f'<mag> less Stamina, {self.SHAKEN_RATE_LOSS:.0f}% slower regeneration.'),
            self.ability_effect(FormIds.SHAKEN_STAMINA_RATE, 'RavenShakenStaminaRate', 'Shaken', self.AV_STAMINA_RATE_MULT, True,
                               '<mag>% slower Stamina regeneration.'),
        ]

    def ability(self, form_id, editor_id, name, effects):
        """An ability (SPEL type 4) holding (effect, magnitude) pairs."""
        sub, z = self.sub, self.zstring
        spit = struct.pack('<IIIfIIffI', 0, 0x1, 4, 0.0, 0, 0, 0.0, 0.0, 0)
        subs = [sub('EDID', z(editor_id)), sub('FULL', z(name)), sub('SPIT', spit)]
        for effect, magnitude in effects:
            subs += [sub('EFID', self.u32(effect)), sub('EFIT', struct.pack('<fII', magnitude, 0, 0))]
        return self.record('SPEL', form_id, subs)

    def shaken(self):
        """RavenShaken: an ability holding both effects."""
        return self.ability(FormIds.SHAKEN, 'RavenShaken', 'Shaken',
                            [(FormIds.SHAKEN_STAMINA, self.SHAKEN_STAMINA_LOSS),
                             (FormIds.SHAKEN_STAMINA_RATE, self.SHAKEN_RATE_LOSS)])

    def price_effect(self):
        """The price: lower maximum Health until the debt is paid."""
        return self.ability_effect(FormIds.PRICE_HEALTH, 'RavenPriceHealth', "The Raven's Price", self.AV_HEALTH,
                                   False, '<mag> less maximum Health until your debt is paid.')

    def price(self):
        """RavenPrice. 10 is a placeholder: the alias script sets the real magnitude before adding it."""
        return self.ability(FormIds.PRICE, 'RavenPrice', "The Raven's Price", [(FormIds.PRICE_HEALTH, 10.0)])

    WOUND_NAMES = ('Minor Wound', 'Major Wound', 'Critical Wound')

    def wound_effects(self):
        """One effect per wound: lower maximum Health."""
        return [self.ability_effect(form_id, f'RavenWound{name.split()[0]}Health', name, self.AV_HEALTH, False,
                                    "<mag> less maximum Health. Eases with the Toll.")
                for form_id, name in zip(FormIds.WOUND_EFFECTS, self.WOUND_NAMES)]

    def wounds(self):
        """The three wound abilities. 10 is a placeholder: the alias script sets the real magnitude."""
        return [self.ability(spell, f'RavenWound{name.split()[0]}', name, [(effect, 10.0)])
                for spell, effect, name in zip(FormIds.WOUNDS, FormIds.WOUND_EFFECTS, self.WOUND_NAMES)]

    def vengeance_effects(self):
        """Vengeance: more maximum Health (shown) and Stamina (hidden, told in the first one's description)."""
        return [
            self.ability_effect(FormIds.VENGEANCE_HEALTH, 'RavenVengeanceHealth', 'Vengeance', self.AV_HEALTH, False,
                                f'<mag> more Health and {self.VENGEANCE_STAMINA_GAIN:.0f} more Stamina.', detrimental=False),
            self.ability_effect(FormIds.VENGEANCE_STAMINA, 'RavenVengeanceStamina', 'Vengeance', self.AV_STAMINA, True,
                                '<mag> more Stamina.', detrimental=False),
        ]

    def vengeance(self):
        """RavenVengeance: an ability holding both effects."""
        return self.ability(FormIds.VENGEANCE, 'RavenVengeance', 'Vengeance',
                            [(FormIds.VENGEANCE_HEALTH, self.VENGEANCE_HEALTH_GAIN),
                             (FormIds.VENGEANCE_STAMINA, self.VENGEANCE_STAMINA_GAIN)])

    def toll_above_zero(self):
        """CTDA: GetGlobalValue RavenToll > 0, on the subject.

        With the Toll at 0 the effect does not apply, so drinking shows and does nothing and the
        alias script gives the potion back.
        """
        return self.sub('CTDA', struct.pack('<B3xfHHIIIIi', self.OPERATOR_GREATER, 0.0, self.FUNCTION_GET_GLOBAL_VALUE,
                                            0, FormIds.TOLL, 0, 0, 0, -1))

    FD_MODEL = 'Raven\\ForgottenDeath.nif'
    FD_BOUNDS = (-6, -8, 0, 8, 7, 21)  # the Raven vial (tools/model/vial_build.py prints it)

    def forgotten_death(self, model=FD_MODEL, bounds=FD_BOUNDS):
        """The potion: manual value, medicine, vanilla potion sounds. OBND matches the model, in game units."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('ALCH', FormIds.FORGOTTEN_DEATH, [
            sub('EDID', z('RavenForgottenDeath')),
            sub('OBND', struct.pack('<6h', *bounds)),
            sub('FULL', z('Forgotten Death')),
            sub('KSIZ', u32(1)),
            sub('KWDA', u32(FormIds.VENDOR_ITEM_POTION)),
            sub('MODL', z(model)),
            sub('YNAM', u32(FormIds.ITM_POTION_UP)),
            sub('ZNAM', u32(FormIds.ITM_POTION_DOWN)),
            sub('DATA', struct.pack('<f', 0.5)),
            sub('ENIT', struct.pack('<IIIII', 200, 0x00001 | 0x10000, 0, 0, FormIds.ITM_POTION_USE)),
            sub('EFID', u32(FormIds.FD_EFFECT)),
            sub('EFIT', struct.pack('<fII', 0.0, 0, 0)),
            self.toll_above_zero(),
        ])

    def retreat_effect(self):
        """Script effect with no script, like the Forgotten Death's: self, fire and forget, with the soul trap sound."""
        data = bytearray(152)
        layout = [
            ('flags: no duration, magnitude, area', '<I', 0x00, 0x200 | 0x400 | 0x800),
            ('magic skill', '<i', 0x0C, -1),
            ('resistance', '<i', 0x10, -1),
            ('archetype: script', '<I', 0x40, 1),
            ('primary actor value', '<i', 0x44, -1),
            ('casting: fire and forget', '<I', 0x50, 1),
            ('delivery: self', '<I', 0x54, 0),
            ('second actor value', '<i', 0x58, -1),
            ('dual cast scale', '<f', 0x70, 1.0),
        ]
        for _field, fmt, offset, value in layout:
            struct.pack_into(fmt, data, offset, value)
        sub, z = self.sub, self.zstring
        return self.record('MGEF', FormIds.RETREAT_EFFECT, [
            sub('EDID', z('RavenRetreatEffect')),
            sub('FULL', z('Raven Retreat')),
            sub('DATA', bytes(data)),
            sub('SNDD', struct.pack('<II', 5, FormIds.FD_HIT_SOUND)),
            sub('DNAM', z('Marks this place as your checkpoint. Not in combat.')),
        ])

    def raven_retreat(self):
        """The checkpoint item, laid as Raven's Fire: the vanilla Firewood model, no new textures. Used like a potion."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('ALCH', FormIds.RAVEN_RETREAT, [
            sub('EDID', z('RavenRetreat')),
            sub('OBND', struct.pack('<6h', -11, -32, 0, 10, 32, 15)),
            sub('FULL', z('Raven Retreat')),
            sub('MODL', z(FormIds.FIREWOOD_MODEL)),
            sub('YNAM', u32(FormIds.ITM_POTION_UP)),
            sub('ZNAM', u32(FormIds.ITM_POTION_DOWN)),
            sub('DATA', struct.pack('<f', 0.1)),
            sub('ENIT', struct.pack('<IIIII', 50, 0x00001, 0, 0, 0)),
            sub('EFID', u32(FormIds.RETREAT_EFFECT)),
            sub('EFIT', struct.pack('<fII', 0.0, 0, 0)),
        ])

    def recipe(self, form_id, editor_id, bench=FormIds.NO_BENCH, items=None, product=FormIds.FORGOTTEN_DEATH):
        """A recipe for product (the Forgotten Death by default) made at the station with keyword bench (the placeholder by default)."""
        sub, u32 = self.sub, self.u32
        items = items or self.RECIPE_ITEMS
        subs = [sub('EDID', self.zstring(editor_id)), sub('COCT', u32(len(items)))]
        subs += [sub('CNTO', struct.pack('<II', item, count)) for item, count in items]
        subs += [sub('CNAM', u32(product)), sub('BNAM', u32(bench)),
                 sub('NAM1', struct.pack('<H', 1))]
        return self.record('COBJ', form_id, subs)

    def loot_list(self, form_id, editor_id, chance_none, item=FormIds.FORGOTTEN_DEATH):
        """A leveled item list with one item (Forgotten Death by default) at level 1.

        chance_none is only the default: the plugin sets it from the loot settings at data load.
        """
        sub = self.sub
        return self.record('LVLI', form_id, [
            sub('EDID', self.zstring(editor_id)),
            sub('OBND', struct.pack('<6h', 0, 0, 0, 0, 0, 0)),
            sub('LVLD', struct.pack('<B', chance_none)),
            sub('LVLF', struct.pack('<B', 0)),
            sub('LLCT', struct.pack('<B', 1)),
            sub('LVLO', struct.pack('<HHIHH', 1, 0, item, 1, 0)),
        ])

    def loot_lists(self):
        """The lists the plugin hands out, for each item: corpses, boss chests, shady merchants."""
        retreat = FormIds.RAVEN_RETREAT
        return [self.loot_list(FormIds.LOOT_CORPSE, 'RavenLootCorpse', 95),
                self.loot_list(FormIds.LOOT_BOSS_CHEST, 'RavenLootBossChest', 75),
                self.loot_list(FormIds.LOOT_VENDOR, 'RavenLootVendor', 50),
                self.loot_list(FormIds.LOOT_RETREAT_CORPSE, 'RavenLootRetreatCorpse', 95, retreat),
                self.loot_list(FormIds.LOOT_RETREAT_BOSS_CHEST, 'RavenLootRetreatBossChest', 75, retreat),
                self.loot_list(FormIds.LOOT_RETREAT_VENDOR, 'RavenLootRetreatVendor', 50, retreat)]

    def ctda(self, operator, value, function, param1=0, param2=0, run_on=0, reference=0, flags=0):
        """A condition. With CONDITION_USE_GLOBAL in flags, value is a GLOB Form ID compared against."""
        packed = struct.pack('<I', value) if flags & self.CONDITION_USE_GLOBAL else struct.pack('<f', value)
        return self.sub('CTDA', struct.pack('<B3x', operator | flags) + packed +
                        struct.pack('<HHIIIIi', function, 0, param1, param2, run_on, reference, -1))

    def priest_conditions(self):
        """The speaker serves a temple, wherever they stand (priests also walk the town):
        not a child AND not a Greybeard AND (class Priest OR one of the temple factions)."""
        conds = [
            self.ctda(self.OPERATOR_EQUAL, 0.0, self.FUNCTION_GET_IS_CLASS, FormIds.CLASS_CHILD),
            self.ctda(self.OPERATOR_EQUAL, 0.0, self.FUNCTION_GET_IN_FACTION, FormIds.GREYBEARD_FACTION),
            self.ctda(self.OPERATOR_EQUAL, 1.0, self.FUNCTION_GET_IS_CLASS, FormIds.CLASS_PRIEST, flags=self.CONDITION_OR),
        ]
        last = len(FormIds.PRIEST_FACTIONS) - 1
        for i, faction in enumerate(FormIds.PRIEST_FACTIONS):
            conds.append(self.ctda(self.OPERATOR_EQUAL, 1.0, self.FUNCTION_GET_IN_FACTION, faction,
                                   flags=0 if i == last else self.CONDITION_OR))
        return conds

    def global_is(self, operator, global_id, value):
        """GetGlobalValue global_id <operator> value."""
        return self.ctda(operator, value, self.FUNCTION_GET_GLOBAL_VALUE, global_id)

    def player_gold_at_least(self, global_id):
        """The player's gold >= the value of global_id."""
        return self.ctda(self.OPERATOR_GREATER_OR_EQUAL, global_id, self.FUNCTION_GET_ITEM_COUNT, FormIds.GOLD,
                         run_on=self.RUN_ON_REFERENCE, reference=FormIds.PLAYER_REF, flags=self.CONDITION_USE_GLOBAL)

    def fragment_vmad(self, script):
        """INFO VMAD: the fragment script with no properties, and Fragment_0 run when the line begins."""
        sub_script = self.wstring(script) + b'\x00' + struct.pack('<H', 0)
        vmad = struct.pack('<hhH', 5, 2, 1) + sub_script
        vmad += b'\x02\x01' + self.wstring(script) + b'\x00' + self.wstring(script) + self.wstring('Fragment_0')
        return vmad

    INFO_RANDOM = 0x0002

    def info(self, form_id, editor_id, text, conditions, fragment=None, flags=0, choices=()):
        """A response line with no voice: Fuz Ro D-oh shows it for the right time.

        choices: the topics the player picks from after the line (TCLT).
        """
        sub, z = self.sub, self.zstring
        subs = [sub('EDID', z(editor_id))]
        if fragment:
            subs.append(sub('VMAD', self.fragment_vmad(fragment)))
        subs += [
            sub('ENAM', struct.pack('<HH', flags, 0)),
            sub('CNAM', b'\x00'),
            *(sub('TCLT', self.u32(c)) for c in choices),
            sub('TRDT', struct.pack('<IIIB3xIB3x', 0, 50, 0, 1, 0, 1)),
            sub('NAM1', z(text)),
            sub('NAM2', b'\x00'),
            sub('NAM3', b'\x00'),
        ]
        return self.record('INFO', form_id, subs + conditions)

    def topic(self, branch_id, topic_id, editor_id, prompt, infos):
        """A top-level player topic of RavenQuest: its branch, the topic and the topic's group of infos."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        branch = self.record('DLBR', branch_id, [
            sub('EDID', z(editor_id + 'Branch')), sub('QNAM', u32(FormIds.QUEST)), sub('TNAM', u32(0)),
            sub('DNAM', u32(1)), sub('SNAM', u32(topic_id)),
        ])
        dial = self.record('DIAL', topic_id, [
            sub('EDID', z(editor_id)), sub('FULL', z(prompt)), sub('PNAM', struct.pack('<f', 50.0)),
            sub('BNAM', u32(branch_id)), sub('QNAM', u32(FormIds.QUEST)), sub('DATA', bytes(4)),
            sub('SNAM', b'CUST'), sub('TIFC', u32(len(infos))),
        ])
        return branch, dial + self.child_group(topic_id, 7, infos)

    def follow_up(self, branch_id, topic_id, editor_id, prompt, infos):
        """A topic offered only by an info's choices (TCLT), in that info's branch, and its group of infos."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        dial = self.record('DIAL', topic_id, [
            sub('EDID', z(editor_id)), sub('FULL', z(prompt)), sub('PNAM', struct.pack('<f', 50.0)),
            sub('BNAM', u32(branch_id)), sub('QNAM', u32(FormIds.QUEST)), sub('DATA', bytes(4)),
            sub('SNAM', b'CUST'), sub('TIFC', u32(len(infos))),
        ])
        return dial + self.child_group(topic_id, 7, infos)

    def priest_topics(self):
        """Two lines for temple priests: pay the debt, and ease the Toll for gold (the priest asks for an offering, a notification shows the price, then
        "Here is the gold." or "Not now."). First matching info wins."""
        priest = self.priest_conditions()
        debt, toll, price = FormIds.DEBT, FormIds.TOLL, FormIds.TOLL_PRICE
        pay = self.topic(FormIds.PAY_DEBT_BRANCH, FormIds.PAY_DEBT_TOPIC, 'RavenPayDebtTopic',
                         "I want to pay the Raven's price.", [
            self.info(FormIds.PAY_DEBT_NOTHING, 'RavenPayDebtNothing', 'You owe nothing to Death.',
                      priest + [self.global_is(self.OPERATOR_EQUAL, debt, 0.0)]),
            self.info(FormIds.PAY_DEBT_PAID, 'RavenPayDebtPaid', 'The debt is paid. Death will leave you be for now.',
                      priest + [self.player_gold_at_least(debt)], fragment='RavenTIFPayDebt'),
            self.info(FormIds.PAY_DEBT_SHORT, 'RavenPayDebtShort',
                      'You do not carry enough gold for what you owe. Death can wait. Not forever.', priest),
        ])
        ease = self.topic(FormIds.EASE_TOLL_BRANCH, FormIds.EASE_TOLL_TOPIC, 'RavenEaseTollTopic',
                          "Can you ease the Raven's Toll?", [
            self.info(FormIds.EASE_TOLL_NOTHING, 'RavenEaseTollNothing', 'The Raven has not marked you. Go in peace.',
                      priest + [self.global_is(self.OPERATOR_EQUAL, toll, 0.0)]),
            self.info(FormIds.EASE_TOLL_OFFER, 'RavenEaseTollOffer',
                      'For an offering, the temple will ask the Raven to forget your face.',
                      priest, fragment='RavenTIFEaseTollOffer', choices=(FormIds.EASE_TOLL_ACCEPT_TOPIC, FormIds.EASE_TOLL_DECLINE_TOPIC)),
        ])
        accept = self.follow_up(FormIds.EASE_TOLL_BRANCH, FormIds.EASE_TOLL_ACCEPT_TOPIC, 'RavenEaseTollAccept',
                                'Here is the gold.', [
            self.info(FormIds.EASE_TOLL_PAID, 'RavenEaseTollPaid',
                      'It is done. The Raven forgets your face, for now. The temple thanks you for your offering.',
                      priest + [self.player_gold_at_least(price)], fragment='RavenTIFEaseToll'),
            self.info(FormIds.EASE_TOLL_SHORT, 'RavenEaseTollShort',
                      'You do not carry enough gold. Come back when you do.', priest),
        ])
        decline = self.follow_up(FormIds.EASE_TOLL_BRANCH, FormIds.EASE_TOLL_DECLINE_TOPIC, 'RavenEaseTollDecline',
                                 'Not now.', [
            self.info(FormIds.EASE_TOLL_DECLINE, 'RavenEaseTollDeclined', 'As you wish. The Raven is patient.', priest),
        ])
        ease = ease[0], ease[1] + accept + decline
        return [pay[0], ease[0]], pay[1] + ease[1]

    REVIVE_TEXTS = ('Up you get. Not today.', 'Stay with me! Come on, on your feet.',
                    "I've got you. Lean on me.", 'Not yet, friend. The Raven can wait.')

    def revive_topic(self):
        """RavenReviveLines: a plain topic of RavenQuest (no branch) with random lines, for Say."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        infos = [self.info(form_id, f'RavenReviveLine{n + 1}', text, [], flags=self.INFO_RANDOM)
                 for n, (form_id, text) in enumerate(zip(FormIds.REVIVE_LINES, self.REVIVE_TEXTS))]
        dial = self.record('DIAL', FormIds.REVIVE_TOPIC, [
            sub('EDID', z('RavenReviveLines')), sub('PNAM', struct.pack('<f', 50.0)),
            sub('QNAM', u32(FormIds.QUEST)), sub('DATA', bytes(4)), sub('SNAM', b'CUST'), sub('TIFC', u32(len(infos))),
        ])
        return dial + self.child_group(FormIds.REVIVE_TOPIC, 7, infos)

    def backpack(self):
        """The satchel: vanilla Clutter\\Containers\\Satchel.nif, no respawn."""
        sub, z = self.sub, self.zstring
        return self.record('CONT', FormIds.BACKPACK, [
            sub('EDID', z('RavenBackpack')),
            sub('OBND', struct.pack('<6h', -14, -10, 0, 14, 10, 16)),
            sub('FULL', z('Your Belongings')),
            sub('MODL', z('Clutter\\Containers\\Satchel.nif')),
            sub('DATA', struct.pack('<Bf', 0, 0.0)),
        ])

    def backpack_quest(self):
        """RavenBackpackQuest: Misc quest, started by the alias script, objective 10 on the Backpack alias."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('QUST', FormIds.BACKPACK_QUEST, [
            sub('EDID', z('RavenBackpackQuest')),
            sub('FULL', z('Your Belongings')),
            sub('DNAM', struct.pack('<HBBII', 0, 50, 0xff, 0, self.QUEST_TYPE_MISC)),
            sub('NEXT', b''),
            sub('QOBJ', struct.pack('<H', 10)),
            sub('FNAM', u32(0)),
            sub('NNAM', z('Recover your belongings')),
            sub('QSTA', struct.pack('<iI', 0, 0)),
            sub('ANAM', u32(1)),
            sub('ALST', u32(0)),
            sub('ALID', z('Backpack')),
            sub('FNAM', u32(self.ALIAS_OPTIONAL_RESERVED)),
            sub('VTCK', u32(0)),
            sub('ALED', b''),
        ])

    def vengeance_quest(self):
        """RavenVengeanceQuest: Misc quest, started by the alias script after a death, objective 10 on the Foe alias."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('QUST', FormIds.VENGEANCE_QUEST, [
            sub('EDID', z('RavenVengeanceQuest')),
            sub('FULL', z('The Raven\'s Vengeance')),
            sub('DNAM', struct.pack('<HBBII', 0, 50, 0xff, 0, self.QUEST_TYPE_MISC)),
            sub('NEXT', b''),
            sub('QOBJ', struct.pack('<H', 10)),
            sub('FNAM', u32(0)),
            sub('NNAM', z('Take your vengeance on <Alias=Foe>')),
            sub('QSTA', struct.pack('<iI', 0, 0)),
            sub('ANAM', u32(1)),
            sub('ALST', u32(0)),
            sub('ALID', z('Foe')),
            sub('FNAM', u32(self.ALIAS_OPTIONAL_RESERVED)),
            sub('VTCK', u32(0)),
            sub('ALED', b''),
        ])

    def bonfire(self):
        """RavenBonfire: activating it runs RavenBonfire, which asks the player alias for the fire's menu."""
        sub, z = self.sub, self.zstring
        vmad = struct.pack('<hhH', 5, 2, 1) + self.wstring('RavenBonfire') + b'\x00' + struct.pack('<H', 0)
        return self.record('ACTI', FormIds.BONFIRE, [
            sub('EDID', z('RavenBonfire')),
            sub('VMAD', vmad),
            sub('OBND', struct.pack('<6h', -104, -102, -2, 92, 93, 60)),
            sub('FULL', z("Raven's Fire")),
            sub('MODL', z(FormIds.CAMPFIRE_LOGS_MODEL)),
            sub('RNAM', z('Rest')),
            sub('FNAM', struct.pack('<H', 0)),
        ])

    def bonfire_light(self):
        """RavenBonfireLight: DefaultGreen01NS's data (Skyrim.esm LIGH 0xF7CC2) with twice the radius, a brighter
        green, a flicker and twice the fade, so Raven's Fire reads as a fire by day too."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        dynamic, flicker = 0x1, 0x8
        data = struct.pack('<iI4BIffffffIf', -1, 512, 60, 255, 90, 0, dynamic | flicker, 1.0, 90.0, 26.8, 0.5, 0.3, 0.0, 0, 0.0)
        return self.record('LIGH', FormIds.BONFIRE_LIGHT, [
            sub('EDID', z('RavenBonfireLight')),
            sub('OBND', struct.pack('<6h', -38, -40, -74, 38, 40, 48)),
            sub('DATA', data),
            sub('FNAM', struct.pack('<f', 2.0)),
        ])

    def bonfire_bed(self):
        """RavenBonfireBed: the furniture data of the vanilla DA11AltarInvisibleBed (Skyrim.esm FURN 0xE605D: the
        invisible lay down marker, sleep flags) with the FurnitureBedRoll keyword of BedrollGround (0xB8371)."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('FURN', FormIds.BONFIRE_BED, [
            sub('EDID', z('RavenBonfireBed')),
            sub('OBND', struct.pack('<6h', -84, -86, -10, 87, 86, 24)),
            sub('FULL', z("Raven's Fire")),
            sub('MODL', z('Furniture\\Invisible\\LayDownMarker01.nif')),
            sub('KSIZ', u32(1)),
            sub('KWDA', u32(self.FURNITURE_BEDROLL)),
            sub('PNAM', u32(0)),
            sub('FNAM', struct.pack('<H', 0)),
            sub('KNAM', u32(0x00013794)),
            sub('MNAM', u32(0x88000001)),
            sub('WBDT', bytes([0, 0xFF])),
            sub('FNPR', struct.pack('<HH', 2, 0x0C)),
        ])

    FURNITURE_BEDROLL = 0x000E4AD6

    BONFIRE_BUTTONS = [
        ('Rest', FormIds.BONFIRE_REST_COST, 1.0),
        ('Rest (1 Raven Retreat)', FormIds.BONFIRE_REST_COST, 2.0),
        ('Rest (gold)', FormIds.BONFIRE_REST_COST, 3.0),
        ('Rest (1 dragon soul)', FormIds.BONFIRE_REST_COST, 4.0),
        ('Ease the Toll (gold)', FormIds.BONFIRE_TOLL_COST, 1.0),
        ('Ease the Toll (1 dragon soul)', FormIds.BONFIRE_TOLL_COST, 2.0),
    ]
    """Menu buttons 0 to 5 with the cost global and value that shows each; button 6 is Cook (Campfire patch), 7 Sleep,
    8 Leave.
    Show() returns the button's own index even when others are hidden."""

    def bonfire_menu(self):
        """RavenBonfireMenu: a message box. Rest buttons hide once rested, Toll buttons while the Toll is 0."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        subs = [
            sub('EDID', z('RavenBonfireMenu')),
            sub('DESC', z("Raven's Toll: %.0f\nRest heals your injuries and restores your needs, once per fire.")),
            sub('FULL', z("Raven's Fire")),
            sub('INAM', u32(0)),
            sub('DNAM', u32(1)),
        ]
        for i, (text, cost, value) in enumerate(self.BONFIRE_BUTTONS):
            subs.append(sub('ITXT', z(text)))
            subs.append(self.global_is(self.OPERATOR_EQUAL, cost, value))
            if i < 4:
                subs.append(self.global_is(self.OPERATOR_EQUAL, FormIds.BONFIRE_RESTED, 0.0))
            else:
                subs.append(self.global_is(self.OPERATOR_GREATER, FormIds.TOLL, 0.0))
        subs.append(sub('ITXT', z('Cook')))
        subs.append(self.global_is(self.OPERATOR_EQUAL, FormIds.BONFIRE_COOK, 1.0))
        subs.append(sub('ITXT', z('Sleep')))
        subs.append(sub('ITXT', z('Leave')))
        return self.record('MESG', FormIds.BONFIRE_MENU, subs)

    def checkpoint_quest(self):
        """RavenCheckpointQuest: Misc quest, run by the alias script while a checkpoint exists, objective 10 on the
        Checkpoint alias (the checkpoint's marker)."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('QUST', FormIds.CHECKPOINT_QUEST, [
            sub('EDID', z('RavenCheckpointQuest')),
            sub('FULL', z("Raven's Checkpoint")),
            sub('DNAM', struct.pack('<HBBII', 0, 50, 0xff, 0, self.QUEST_TYPE_MISC)),
            sub('NEXT', b''),
            sub('QOBJ', struct.pack('<H', 10)),
            sub('FNAM', u32(0)),
            sub('NNAM', z('Your checkpoint')),
            sub('QSTA', struct.pack('<iI', 0, 0)),
            sub('ANAM', u32(1)),
            sub('ALST', u32(0)),
            sub('ALID', z('Checkpoint')),
            sub('FNAM', u32(self.ALIAS_OPTIONAL_RESERVED)),
            sub('VTCK', u32(0)),
            sub('ALED', b''),
        ])

    def build(self):
        """The whole plugin."""
        group = self.group
        body = group('KYWD', [self.record('KYWD', FormIds.NO_BENCH, [self.sub('EDID', self.zstring('RavenNoBench'))])])
        body += group('GLOB', [self.global_short(FormIds.TOLL, 'RavenToll', 0),
                               self.global_short(FormIds.TOLL_LIMIT, 'RavenTollLimit', 3),
                               self.global_short(FormIds.DEBT, 'RavenDebt', 0, b'l'),
                               self.global_short(FormIds.TOLL_PRICE, 'RavenTollPrice', 0, b'l'),
                               self.global_short(FormIds.BONFIRE_REST_COST, 'RavenBonfireRestCost', 2),
                               self.global_short(FormIds.BONFIRE_TOLL_COST, 'RavenBonfireTollCost', 1),
                               self.global_short(FormIds.BONFIRE_RESTED, 'RavenBonfireRested', 0),
                               self.global_short(FormIds.BONFIRE_COOK, 'RavenBonfireCook', 0)])
        body += group('MGEF', [self.forgotten_death_effect()] + self.shaken_effects() + [self.price_effect()]
                      + self.vengeance_effects() + self.wound_effects() + [self.retreat_effect()])
        body += group('SPEL', [self.shaken(), self.price(), self.vengeance()] + self.wounds())
        body += group('ACTI', [self.bonfire()])
        body += group('LIGH', [self.bonfire_light()])
        body += group('FURN', [self.bonfire_bed()])
        body += group('CONT', [self.backpack()])
        body += group('ALCH', [self.forgotten_death(), self.raven_retreat()])
        body += group('COBJ', [self.recipe(FormIds.RECIPE_COOKPOT, 'RavenRecipeForgottenDeathCookpot', FormIds.CRAFTING_COOKPOT),
                               self.recipe(FormIds.RECIPE_RETREAT, 'RavenRecipeRavenRetreatCookpot', FormIds.CRAFTING_COOKPOT,
                                           self.RETREAT_RECIPE_ITEMS, FormIds.RAVEN_RETREAT)])
        body += group('LVLI', self.loot_lists())
        branches, topics = self.priest_topics()
        body += group('DIAL', [topics, self.revive_topic()])
        body += group('QUST', [self.quest(), self.rescue_quest(), self.backpack_quest(), self.vengeance_quest(),
                               self.checkpoint_quest()])
        body += group('PACK', [self.rescue_package()])
        body += group('MESG', [self.bonfire_menu()])
        body += group('DLBR', branches)
        return self.header() + body


class CampfirePatch(Writer):
    """Raven - Campfire.esp (ESL): the Forgotten Death and Raven Retreat recipes in Campfire's "Create Item" menu, and
    the furniture RavenPatchCampfire.Cook opens at Raven's Fire.

    Masters: Skyrim.esm (00), Raven.esp (01), Campfire.esm (02), Update.esm (03). _Camp_CraftingSurvival and
    _Camp_CraftingCampfire are Campfire.esm's own KYWDs; CraftingCampfire is a KYWD Campfire.esm injects into
    Update.esm (0xCCA003). Campfire's own campfire furniture (_Camp_Campfire) carries those two crafting keywords,
    so the cook furniture shows the same cooking menu.
    """

    RAVEN = 0x01000000
    CAMP_CRAFTING_SURVIVAL = 0x02019831
    CAMP_CRAFTING_CAMPFIRE = 0x02031DB0
    CRAFTING_CAMPFIRE = 0x03CCA003
    FURNITURE_SPECIAL = 0x0006E9C7
    IS_KNEELING = 0x000E8E4F
    ACTOR_TYPE_NPC = 0x00013794
    INVISIBLE_POT_MODEL = 'Furniture\\SmallCookingPotNoHandleInv.nif'
    """Model of the vanilla CraftingCookingPotInvisible (FURN 0x10BFE3): invisible, with one kneeling marker."""
    RECIPE = 0x04000800
    RETREAT_RECIPE = 0x04000801
    COOK = 0x04000802

    def cook(self):
        """RavenBonfireCook: an invisible kneeling furniture with Campfire's campfire crafting keywords, placed at
        Raven's Fire while you cook (the furniture data of CraftingCookingPotInvisible)."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        keywords = (self.FURNITURE_SPECIAL, self.IS_KNEELING, self.CRAFTING_CAMPFIRE, self.CAMP_CRAFTING_CAMPFIRE)
        return self.record('FURN', self.COOK, [
            sub('EDID', z('RavenBonfireCook')),
            sub('OBND', struct.pack('<6h', -32, -10, -34, 32, 64, 64)),
            sub('FULL', z("Raven's Fire")),
            sub('MODL', z(self.INVISIBLE_POT_MODEL)),
            sub('KSIZ', u32(len(keywords))),
            sub('KWDA', struct.pack(f'<{len(keywords)}I', *keywords)),
            sub('PNAM', u32(0)),
            sub('FNAM', struct.pack('<H', 2)),
            sub('KNAM', u32(self.ACTOR_TYPE_NPC)),
            sub('MNAM', u32(0x40000001)),
            sub('WBDT', bytes([1, 0xFF])),
            sub('FNPR', struct.pack('<HH', 1, 2)),
        ])

    def build(self):
        """The whole patch."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        header = self.record('TES4', 0, [
            sub('HEDR', struct.pack('<fII', 1.71, 3, 0x803)),
            sub('CNAM', z('Mognatti')),
            sub('SNAM', z('Raven - A Death Overhaul: recipes for Campfire, and cooking at the Raven\'s Fire')),
            sub('MAST', z('Skyrim.esm')), sub('DATA', struct.pack('<Q', 0)),
            sub('MAST', z('Raven.esp')), sub('DATA', struct.pack('<Q', 0)),
            sub('MAST', z('Campfire.esm')), sub('DATA', struct.pack('<Q', 0)),
            sub('MAST', z('Update.esm')), sub('DATA', struct.pack('<Q', 0)),
        ], flags=0x200)
        raven = RavenPlugin()
        recipes = [
            raven.recipe(self.RECIPE, 'RavenRecipeForgottenDeathCampfire', self.CAMP_CRAFTING_SURVIVAL),
            raven.recipe(self.RETREAT_RECIPE, 'RavenRecipeRavenRetreatCampfire', self.CAMP_CRAFTING_SURVIVAL,
                         RavenPlugin.RETREAT_RECIPE_ITEMS, FormIds.RAVEN_RETREAT),
        ]
        return header + self.group('FURN', [self.cook()]) + self.group('COBJ', recipes)


class CoMAPPatch(Writer):
    """Raven - CoMAP.esp (ESL): one map marker, initially disabled, that RavenPatchCoMAP moves onto the checkpoint.

    The marker is a persistent reference in Tamriel's persistent cell, so the plugin carries the winning Tamriel WRLD
    (0x3C, from Update.esm) and that CELL (0xD74, from Update.esm), as xEdit copies them: unchanged, without the
    large-reference (RNAM) and offset (OFST) subrecords. Its icon is CoMAP's CampfireMarker, set in
    Data/MapMarkers/Raven - CoMAP.json; without Map Marker Framework it shows the vanilla camp icon (type 5).
    """

    TAMRIEL = 0x3C
    TAMRIEL_PERSISTENT_CELL = 0xD74
    MAP_MARKER = 0x10
    MARKER = 0x02000800
    MARKER_TYPE_CAMP = 5
    FLAG_PERSISTENT = 0x400
    FLAG_INITIALLY_DISABLED = 0x800
    FLAG_COMPRESSED = 0x40000
    MARKER_VISIBLE = 0x01
    DROPPED = (b'RNAM', b'OFST')

    def __init__(self, data_folder):
        self.update = (pathlib.Path(data_folder) / 'Update.esm').read_bytes()

    @staticmethod
    def find_record(plugin, kind, form_id):
        """The bytes of a record of a plugin, header included, found by type and Form ID anywhere in its groups."""
        p, end = 0, len(plugin)
        while p < end:
            tag = plugin[p:p + 4]
            size = struct.unpack_from('<I', plugin, p + 4)[0]
            if tag == b'GRUP':
                p += 24
                continue
            if tag == kind.encode() and struct.unpack_from('<I', plugin, p + 12)[0] == form_id:
                return plugin[p:p + 24 + size]
            p += 24 + size
        raise KeyError(f'{kind} {form_id:08X} not found')

    def without(self, record, dropped):
        """record, uncompressed, without the subrecords in dropped."""
        flags = struct.unpack_from('<I', record, 8)[0]
        data = record[24:]
        if flags & self.FLAG_COMPRESSED:
            data = zlib.decompress(data[4:])
        kept, q = b'', 0
        while q < len(data):
            tag = data[q:q + 4]
            size = struct.unpack_from('<H', data, q + 4)[0]
            if tag not in dropped:
                kept += data[q:q + 6 + size]
            q += 6 + size
        return record[:4] + struct.pack('<II', len(kept), flags & ~self.FLAG_COMPRESSED) + record[12:24] + kept

    def marker(self):
        """The map marker: persistent, initially disabled, visible once enabled, no fast travel."""
        sub, z = self.sub, self.zstring
        return self.record('REFR', self.MARKER, [
            sub('NAME', self.u32(self.MAP_MARKER)),
            sub('XMRK', b''),
            sub('FNAM', bytes([self.MARKER_VISIBLE])),
            sub('FULL', z("Raven's Checkpoint")),
            sub('TNAM', bytes([self.MARKER_TYPE_CAMP, 0])),
            sub('DATA', struct.pack('<6f', 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)),
        ], flags=self.FLAG_PERSISTENT | self.FLAG_INITIALLY_DISABLED)

    def build(self):
        """The whole patch."""
        sub, z = self.sub, self.zstring
        header = self.record('TES4', 0, [
            sub('HEDR', struct.pack('<fII', 1.71, 3, 0x801)),
            sub('CNAM', z('Mognatti')),
            sub('SNAM', z("Raven - A Death Overhaul: the checkpoint on the map with CoMAP's campfire icon")),
            sub('MAST', z('Skyrim.esm')), sub('DATA', struct.pack('<Q', 0)),
            sub('MAST', z('Update.esm')), sub('DATA', struct.pack('<Q', 0)),
        ], flags=0x200)
        world = self.without(self.find_record(self.update, 'WRLD', self.TAMRIEL), self.DROPPED)
        cell = self.find_record(self.update, 'CELL', self.TAMRIEL_PERSISTENT_CELL)
        persistent = self.child_group(self.TAMRIEL_PERSISTENT_CELL, 8, [self.marker()])
        cell_children = self.child_group(self.TAMRIEL_PERSISTENT_CELL, 6, [persistent])
        world_children = self.child_group(self.TAMRIEL, 1, [cell + cell_children])
        return header + self.group('WRLD', [world + world_children])


if __name__ == '__main__':
    root = pathlib.Path(__file__).resolve().parent.parent
    plugins = [(RavenPlugin(), root / 'data' / 'Raven.esp'),
               (CampfirePatch(), root / 'optional' / 'Campfire patch' / 'Raven - Campfire.esp')]
    if '--data' in sys.argv:
        plugins.append((CoMAPPatch(sys.argv[sys.argv.index('--data') + 1]),
                        root / 'optional' / 'CoMAP patch' / 'Raven - CoMAP.esp'))
    for plugin, out in plugins:
        out.parent.mkdir(parents=True, exist_ok=True)
        data = plugin.build()
        out.write_bytes(data)
        print('wrote', out, len(data), 'bytes')
