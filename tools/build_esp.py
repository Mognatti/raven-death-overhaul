"""Builds data/Raven.esp (ESL-flagged) from scratch.

Run: python3 tools/build_esp.py
"""
import pathlib
import struct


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
    RECIPE_CAMPFIRE = 0x01000809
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
    """The plugin sets its station to Campfire's _Camp_CraftingSurvival, if installed."""

    CRAFTING_COOKPOT = 0x000A5CB3
    """CraftingCookpot, the vanilla cooking pot's keyword."""
    CHARRED_SKEEVER_HIDE = 0x00052695
    MUDCRAB_CHITIN = 0x0006BC00
    HAWK_FEATHERS = 0x000E7ED0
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
    ]
    """Object properties of RavenPlayerAlias, filled from these Form IDs."""

    RECIPE_ITEMS = [(FormIds.CHARRED_SKEEVER_HIDE, 1), (FormIds.MUDCRAB_CHITIN, 1), (FormIds.HAWK_FEATHERS, 1)]
    ALIAS_ESSENTIAL = 0x40
    ALIAS_OPTIONAL_RESERVED = 0x0202
    ALIAS_FORCED_PLAYER = 0x14
    QUEST_START_GAME_ENABLED = 0x0011
    FUNCTION_GET_GLOBAL_VALUE = 74
    OPERATOR_GREATER = 2 << 5

    def header(self):
        """TES4: ESL flag, one master."""
        sub, z = self.sub, self.zstring
        return self.record('TES4', 0, [
            sub('HEDR', struct.pack('<fII', 1.71, 16, 0x810)),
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

    def global_short(self, form_id, editor_id, value):
        """A short GLOB."""
        sub = self.sub
        return self.record('GLOB', form_id, [sub('EDID', self.zstring(editor_id)), sub('FNAM', b's'),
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
            sub('DNAM', z("Eases the Raven's Toll by 1. While you are down, it lets you get back up.")),
        ])

    SHAKEN_STAMINA_LOSS = 25.0
    SHAKEN_RATE_LOSS = 20.0

    AV_STAMINA = 26
    AV_STAMINA_RATE_MULT = 157

    def shaken_effect(self, form_id, editor_id, actor_value, hidden, description):
        """A constant, detrimental peak value modifier on the player, laid out like the game's own
        AbDamageStaminaRateVisible (0x1729D): flags recover, detrimental, no area, painless."""
        data = bytearray(152)
        layout = [
            ('flags', '<I', 0x00, 0x2 | 0x4 | 0x800 | 0x200000 | (0x8000 if hidden else 0)),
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
            sub('EDID', z(editor_id)), sub('FULL', z('Shaken')), sub('DATA', bytes(data)), sub('DNAM', z(description)),
        ])

    def shaken_effects(self):
        """Shaken's two effects: -25 maximum Stamina (shown) and -20% Stamina regeneration (hidden, told in the
        first one's description)."""
        return [
            self.shaken_effect(FormIds.SHAKEN_STAMINA, 'RavenShakenStamina', self.AV_STAMINA, False,
                               'Death let you go, but not unmarked: <mag> less Stamina, and it recovers '
                               f'{self.SHAKEN_RATE_LOSS:.0f}% slower.'),
            self.shaken_effect(FormIds.SHAKEN_STAMINA_RATE, 'RavenShakenStaminaRate', self.AV_STAMINA_RATE_MULT, True,
                               '<mag>% slower Stamina regeneration.'),
        ]

    def shaken(self):
        """RavenShaken: an ability holding both effects."""
        sub, z = self.sub, self.zstring
        spit = struct.pack('<IIIfIIffI', 0, 0x1, 4, 0.0, 0, 0, 0.0, 0.0, 0)
        effects = []
        for effect, magnitude in ((FormIds.SHAKEN_STAMINA, self.SHAKEN_STAMINA_LOSS),
                                  (FormIds.SHAKEN_STAMINA_RATE, self.SHAKEN_RATE_LOSS)):
            effects += [sub('EFID', self.u32(effect)), sub('EFIT', struct.pack('<fII', magnitude, 0, 0))]
        return self.record('SPEL', FormIds.SHAKEN, [sub('EDID', z('RavenShaken')), sub('FULL', z('Shaken')),
                                                    sub('SPIT', spit)] + effects)

    def toll_above_zero(self):
        """CTDA: GetGlobalValue RavenToll > 0, on the subject.

        With the Toll at 0 the effect does not apply, so drinking shows and does nothing and the
        alias script gives the potion back.
        """
        return self.sub('CTDA', struct.pack('<B3xfHHIIIIi', self.OPERATOR_GREATER, 0.0, self.FUNCTION_GET_GLOBAL_VALUE,
                                            0, FormIds.TOLL, 0, 0, 0, -1))

    def forgotten_death(self):
        """The potion: manual value, medicine, vanilla potion sounds. OBND matches the model, in game units."""
        sub, z, u32 = self.sub, self.zstring, self.u32
        return self.record('ALCH', FormIds.FORGOTTEN_DEATH, [
            sub('EDID', z('RavenForgottenDeath')),
            sub('OBND', struct.pack('<6h', -4, -4, 0, 4, 4, 14)),
            sub('FULL', z('Forgotten Death')),
            sub('KSIZ', u32(1)),
            sub('KWDA', u32(FormIds.VENDOR_ITEM_POTION)),
            sub('MODL', z('Raven\\ForgottenDeath.nif')),
            sub('YNAM', u32(FormIds.ITM_POTION_UP)),
            sub('ZNAM', u32(FormIds.ITM_POTION_DOWN)),
            sub('DATA', struct.pack('<f', 0.5)),
            sub('ENIT', struct.pack('<IIIII', 200, 0x00001 | 0x10000, 0, 0, FormIds.ITM_POTION_USE)),
            sub('EFID', u32(FormIds.FD_EFFECT)),
            sub('EFIT', struct.pack('<fII', 0.0, 0, 0)),
            self.toll_above_zero(),
        ])

    def recipe(self, form_id, editor_id, bench=FormIds.NO_BENCH):
        """A Forgotten Death recipe made at the station with keyword bench (the placeholder by default)."""
        sub, u32 = self.sub, self.u32
        subs = [sub('EDID', self.zstring(editor_id)), sub('COCT', u32(len(self.RECIPE_ITEMS)))]
        subs += [sub('CNTO', struct.pack('<II', item, count)) for item, count in self.RECIPE_ITEMS]
        subs += [sub('CNAM', u32(FormIds.FORGOTTEN_DEATH)), sub('BNAM', u32(bench)),
                 sub('NAM1', struct.pack('<H', 1))]
        return self.record('COBJ', form_id, subs)

    def loot_list(self, form_id, editor_id, chance_none):
        """A leveled item list with one Forgotten Death at level 1.

        chance_none is only the default: the plugin sets it from the loot settings at data load.
        """
        sub = self.sub
        return self.record('LVLI', form_id, [
            sub('EDID', self.zstring(editor_id)),
            sub('OBND', struct.pack('<6h', 0, 0, 0, 0, 0, 0)),
            sub('LVLD', struct.pack('<B', chance_none)),
            sub('LVLF', struct.pack('<B', 0)),
            sub('LLCT', struct.pack('<B', 1)),
            sub('LVLO', struct.pack('<HHIHH', 1, 0, FormIds.FORGOTTEN_DEATH, 1, 0)),
        ])

    def loot_lists(self):
        """The three lists the plugin hands out: corpses, boss chests, shady merchants."""
        return [self.loot_list(FormIds.LOOT_CORPSE, 'RavenLootCorpse', 95),
                self.loot_list(FormIds.LOOT_BOSS_CHEST, 'RavenLootBossChest', 75),
                self.loot_list(FormIds.LOOT_VENDOR, 'RavenLootVendor', 50)]

    def build(self):
        """The whole plugin."""
        group = self.group
        body = group('KYWD', [self.record('KYWD', FormIds.NO_BENCH, [self.sub('EDID', self.zstring('RavenNoBench'))])])
        body += group('GLOB', [self.global_short(FormIds.TOLL, 'RavenToll', 0),
                               self.global_short(FormIds.TOLL_LIMIT, 'RavenTollLimit', 3)])
        body += group('MGEF', [self.forgotten_death_effect()] + self.shaken_effects())
        body += group('SPEL', [self.shaken()])
        body += group('ALCH', [self.forgotten_death()])
        body += group('COBJ', [self.recipe(FormIds.RECIPE_COOKPOT, 'RavenRecipeForgottenDeathCookpot', FormIds.CRAFTING_COOKPOT),
                               self.recipe(FormIds.RECIPE_CAMPFIRE, 'RavenRecipeForgottenDeathCampfire')])
        body += group('LVLI', self.loot_lists())
        body += group('QUST', [self.quest(), self.rescue_quest()])
        body += group('PACK', [self.rescue_package()])
        return self.header() + body


if __name__ == '__main__':
    out = pathlib.Path(__file__).resolve().parent.parent / 'data' / 'Raven.esp'
    data = RavenPlugin().build()
    out.write_bytes(data)
    print('wrote', out, len(data), 'bytes')
