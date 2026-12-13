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

# Alias script with two object properties
props = [('LocTypeInn', 0x0001CB87), ('XMarker', 0x0000003B)]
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
body = grup('QUST', [rec('QUST', QUEST, qsubs)])
tes4 = rec('TES4', 0, [
    sub('HEDR', struct.pack('<fII', 1.71, 1, 0x801)),
    sub('CNAM', z('Mognatti')),
    sub('SNAM', z('Raven - A Death Overhaul')),
    sub('MAST', z('Skyrim.esm')), sub('DATA', struct.pack('<Q', 0)),
], flags=0x200)
out = pathlib.Path(__file__).resolve().parent.parent / 'data' / 'Raven.esp'
out.write_bytes(tes4 + body)
print('wrote', out, len(tes4 + body), 'bytes')
