"""Builds data/Raven.esp (ESL-flagged) from scratch. Run: python3 tools/build_esp.py"""
import struct, pathlib

def sub(t, data): return t.encode() + struct.pack('<H', len(data)) + data
def z(s): return s.encode('latin1') + b'\0'
def wstr(s): return struct.pack('<H', len(s)) + s.encode('latin1')
def rec(t, fid, subs, flags=0):
    data = b''.join(subs)
    return t.encode() + struct.pack('<IIIIHH', len(data), flags, fid, 0, 44, 0) + data
def grup(label, recs):
    body = b''.join(recs)
    return b'GRUP' + struct.pack('<I', 24 + len(body)) + label.encode() + struct.pack('<IIHH', 0, 0, 0, 0) + body
def obj(formid, alias=-1): return struct.pack('<Hhi', 0, alias, formid)  # VMAD object, format 2

QUEST = 0x01000800  # own records use master index 1 (one master)
RESCUE_QUEST = 0x01000801
RESCUE_PACK = 0x01000802
TOLL = 0x01000803        # Raven's Toll: get-ups with help since the last respawn
TOLL_LIMIT = 0x01000804  # iTollLimit, copied in by the plugin (Needs Widget reads both)
NO_BENCH = 0x01000805    # keyword no station uses: a recipe keeps it until the plugin finds its station
FD_EFFECT = 0x01000806   # Forgotten Death's effect: shows the description, the work is done by the alias script
FORGOTTEN_DEATH = 0x01000807
RECIPE_COOKPOT = 0x01000808   # the plugin sets its station to CraftingCookpot
RECIPE_CAMPFIRE = 0x01000809  # the plugin sets its station to Campfire's _Camp_CraftingSurvival, if installed
CHARRED_SKEEVER_HIDE = 0x00052695  # Skyrim.esm ingredients, Form IDs from UESP
MUDCRAB_CHITIN = 0x0006BC00
HAWK_FEATHERS = 0x000E7ED0
# Skyrim.esm effects for using a Forgotten Death, Form IDs read from Skyrim.esm
FD_SHADER = 0x0010BEAD     # EFSH AlchArmorPoisonFXS: green haze on the body (Resist Poison potion)
FD_ART = 0x00075271        # ARTO ReanimateTargetFX: the Reanimate spell's target effect
FD_HIT_SOUND = 0x00056AC5  # SNDR MAGMysticismSoulTrapCaptureSD
FD_MENU_SOUND = 0x00056AC6 # SOUN MAGMysticismSoulTrapCapture, played by script from the downed menu
ITM_POTION_UP = 0x0003EDBD    # SNDR ITMPotionUpSD
ITM_POTION_DOWN = 0x0003EDC0  # SNDR ITMPotionDownSD
ITM_POTION_USE = 0x000B6435   # SNDR ITMPotionUse

# Alias script and its object properties
props = [('LocTypeInn', 0x0001CB87), ('XMarker', 0x0000003B), ('RescueQuest', RESCUE_QUEST),
         ('TollGlobal', TOLL), ('TollLimitGlobal', TOLL_LIMIT), ('ForgottenDeath', FORGOTTEN_DEATH),
         ('ForgottenDeathShader', FD_SHADER), ('ForgottenDeathArt', FD_ART), ('ForgottenDeathSound', FD_MENU_SOUND)]
alias_script = wstr('RavenPlayerAlias') + b'\x00' + struct.pack('<H', len(props))
for name, fid in props:
    alias_script += wstr(name) + b'\x01\x01' + obj(fid)

vmad = struct.pack('<hhH', 5, 2, 0)                      # no quest scripts
vmad += b'\x02' + struct.pack('<H', 0) + wstr('')        # quest fragments: none
vmad += struct.pack('<H', 1)                              # one alias with scripts
vmad += obj(QUEST, 0) + struct.pack('<hhH', 5, 2, 1) + alias_script

ESSENTIAL = 0x40
qsubs = [
    sub('EDID', z('RavenQuest')),
    sub('VMAD', vmad),
    sub('FULL', z('Raven - A Death Overhaul')),
    sub('DNAM', struct.pack('<HBBII', 0x0011, 60, 0xff, 0, 0)),   # start game enabled
    sub('NEXT', b''),
    sub('ANAM', struct.pack('<I', 1)),
    sub('ALST', struct.pack('<I', 0)),
    sub('ALID', z('PlayerRef')),
    sub('FNAM', struct.pack('<I', ESSENTIAL)),
    sub('ALFR', struct.pack('<I', 0x14)),
    sub('VTCK', struct.pack('<I', 0)),
    sub('ALED', b''),
]
# Followers who run to the downed player. Up to 3 actors are forced into these aliases; each alias
# carries a run-to-the-player package that ignores combat. Priority 120 beats follower frameworks.
rsubs = [
    sub('EDID', z('RavenRescueQuest')),
    sub('FULL', z('Raven - Follower Rescue')),
    sub('DNAM', struct.pack('<HBBII', 0x0011, 120, 0xff, 0, 0)),
    sub('NEXT', b''),
    sub('ANAM', struct.pack('<I', 3)),
]
for i in range(3):
    rsubs += [
        sub('ALST', struct.pack('<I', i)),
        sub('ALID', z(f'Rescuer{i + 1}')),
        sub('FNAM', struct.pack('<I', 0x0202)),   # optional, allow reserved
        sub('ALPC', struct.pack('<I', RESCUE_PACK)),
        sub('VTCK', struct.pack('<I', 0)),
        sub('ALED', b''),
    ]

# Travel package (template Travel 0x16FAA): run to within 96 units of the player, ignoring combat.
psubs = [
    sub('EDID', z('RavenRescueRunToPlayer')),
    sub('PKDT', bytes.fromhex('002090081200020000000000')),   # flags: preferred speed, ignore combat, weapon drawn, no combat alert; template; run
    sub('PSDT', bytes.fromhex('ffff00ffff00000000000000')),   # any time
    sub('QNAM', struct.pack('<I', RESCUE_QUEST)),
    sub('PKCU', struct.pack('<III', 3, 0x00016FAA, 3)),
    sub('ANAM', z('Location')),
    sub('PLDT', struct.pack('<iIi', 0, 0x14, 96)),            # near reference: PlayerRef, radius 96
    sub('ANAM', z('Bool')), sub('CNAM', b'\x00'),
    sub('ANAM', z('Bool')), sub('CNAM', b'\x00'),
    sub('UNAM', b'\x00'), sub('UNAM', b'\x02'), sub('UNAM', b'\x04'),
    sub('XNAM', b'\x03'),
    sub('POBA', b''), sub('INAM', struct.pack('<I', 0)), sub('PDTO', bytes(8)),
    sub('POEA', b''), sub('INAM', struct.pack('<I', 0)), sub('PDTO', bytes(8)),
    sub('POCA', b''), sub('INAM', struct.pack('<I', 0)), sub('PDTO', bytes(8)),
]

def glob(fid, edid, value):
    return rec('GLOB', fid, [sub('EDID', z(edid)), sub('FNAM', b's'), sub('FLTV', struct.pack('<f', value))])

# Script effect with nothing attached: Self, fire and forget, no magnitude, area or duration.
mgef_data = bytearray(152)
struct.pack_into('<I', mgef_data, 0x00, 0x200 | 0x400 | 0x800)  # no duration, magnitude, area
struct.pack_into('<i', mgef_data, 0x0C, -1)                      # skill: none
struct.pack_into('<i', mgef_data, 0x10, -1)                      # resistance: none
struct.pack_into('<I', mgef_data, 0x40, 1)                       # effect type: script
struct.pack_into('<i', mgef_data, 0x44, -1)                      # primary actor value: none
struct.pack_into('<I', mgef_data, 0x50, 1)                       # fire and forget
struct.pack_into('<I', mgef_data, 0x54, 0)                       # self
struct.pack_into('<i', mgef_data, 0x58, -1)                      # second actor value: none
struct.pack_into('<f', mgef_data, 0x70, 1.0)                     # dual cast scale
struct.pack_into('<I', mgef_data, 0x20, FD_SHADER)                # hit shader
struct.pack_into('<I', mgef_data, 0x60, FD_ART)                   # hit effect art
mgef = rec('MGEF', FD_EFFECT, [
    sub('EDID', z('RavenForgottenDeathEffect')),
    sub('FULL', z('Forgotten Death')),
    sub('DATA', bytes(mgef_data)),
    sub('SNDD', struct.pack('<II', 5, FD_HIT_SOUND)),               # on hit
    sub('DNAM', z("Eases the Raven's Toll by 1. While you are down, it lets you get back up.")),
])
alch = rec('ALCH', FORGOTTEN_DEATH, [
    sub('EDID', z('RavenForgottenDeath')),
    sub('OBND', struct.pack('<6h', -4, -4, 0, 4, 4, 14)),   # bounds of the model, in game units
    sub('FULL', z('Forgotten Death')),
    sub('MODL', z('Raven\\ForgottenDeath.nif')),
    sub('YNAM', struct.pack('<I', ITM_POTION_UP)),
    sub('ZNAM', struct.pack('<I', ITM_POTION_DOWN)),
    sub('DATA', struct.pack('<f', 0.5)),
    sub('ENIT', struct.pack('<IIIII', 200, 0x00001 | 0x10000, 0, 0, ITM_POTION_USE)),   # manual value, medicine, drink sound
    sub('EFID', struct.pack('<I', FD_EFFECT)),
    sub('EFIT', struct.pack('<fII', 0.0, 0, 0)),
])

def recipe(fid, edid):
    items = [(CHARRED_SKEEVER_HIDE, 1), (MUDCRAB_CHITIN, 1), (HAWK_FEATHERS, 1)]
    subs = [sub('EDID', z(edid)), sub('COCT', struct.pack('<I', len(items)))]
    subs += [sub('CNTO', struct.pack('<II', item, count)) for item, count in items]
    subs += [sub('CNAM', struct.pack('<I', FORGOTTEN_DEATH)), sub('BNAM', struct.pack('<I', NO_BENCH)),
             sub('NAM1', struct.pack('<H', 1))]
    return rec('COBJ', fid, subs)

body = grup('KYWD', [rec('KYWD', NO_BENCH, [sub('EDID', z('RavenNoBench'))])])
body += grup('GLOB', [glob(TOLL, 'RavenToll', 0), glob(TOLL_LIMIT, 'RavenTollLimit', 3)])
body += grup('MGEF', [mgef])
body += grup('ALCH', [alch])
body += grup('COBJ', [recipe(RECIPE_COOKPOT, 'RavenRecipeForgottenDeathCookpot'),
                      recipe(RECIPE_CAMPFIRE, 'RavenRecipeForgottenDeathCampfire')])
body += grup('QUST', [rec('QUST', QUEST, qsubs), rec('QUST', RESCUE_QUEST, rsubs)])
body += grup('PACK', [rec('PACK', RESCUE_PACK, psubs)])
tes4 = rec('TES4', 0, [
    sub('HEDR', struct.pack('<fII', 1.71, 10, 0x80A)),
    sub('CNAM', z('Mognatti')),
    sub('SNAM', z('Raven - A Death Overhaul')),
    sub('MAST', z('Skyrim.esm')), sub('DATA', struct.pack('<Q', 0)),
], flags=0x200)
out = pathlib.Path(__file__).resolve().parent.parent / 'data' / 'Raven.esp'
out.write_bytes(tes4 + body)
print('wrote', out, len(tes4 + body), 'bytes')
