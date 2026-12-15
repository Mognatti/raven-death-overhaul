"""Turns a one-shape world mesh into the hand-held copy Ultimate Animated Potions NG shows while drinking.

UAP NG finds that copy by the item model's file name in meshes\\AnimObjects. Its own copies are a "Scene Root"
BSFadeNode with a Prn = AnimObjectR string, the bottle's shape and no collision, lowered a little so the hand
holds the body of the bottle. Used for the vanilla flask:

    python3 tools/model/anim_object.py <PoisonDamageHealth05.nif from Assorted mesh fixes> \\
        "optional/Forgotten Death vanilla flask/meshes/AnimObjects/PoisonDamageHealth05.nif"
"""
import argparse
import struct

ROOT_FLAGS = 524302
IDENTITY = struct.pack("<3f9ff", 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 1)


class Nif:
    """Header pieces and raw blocks of a Skyrim SE NIF (20.2.0.7, user version 12, BS version 100)."""

    def __init__(self, path):
        """Reads the file at path."""
        d = open(path, "rb").read()
        p = d.index(b"\n") + 1
        self.head = d[:p]
        self.ver, self.endian, self.user, count, self.bsver = struct.unpack_from("<IBIII", d, p)
        p += 17
        self.meta = []
        for _ in range(3):
            n = d[p]
            self.meta.append(d[p:p + 1 + n])
            p += 1 + n
        ntypes = struct.unpack_from("<H", d, p)[0]
        p += 2
        types = []
        for _ in range(ntypes):
            n = struct.unpack_from("<I", d, p)[0]
            types.append(d[p + 4:p + 4 + n].decode())
            p += 4 + n
        index = struct.unpack_from(f"<{count}H", d, p)
        p += 2 * count
        sizes = struct.unpack_from(f"<{count}I", d, p)
        p += 4 * count
        nstrings = struct.unpack_from("<I", d, p)[0]
        p += 8
        self.strings = []
        for _ in range(nstrings):
            n = struct.unpack_from("<I", d, p)[0]
            self.strings.append(d[p + 4:p + 4 + n].decode("latin1"))
            p += 4 + n
        p += 4 + 4 * struct.unpack_from("<I", d, p)[0]
        self.blocks = []
        for t, size in zip(index, sizes):
            self.blocks.append((types[t], bytearray(d[p:p + size])))
            p += size

    @staticmethod
    def av_object(block):
        """Name index, extra data refs, translation offset and end offset of a NiAVObject block."""
        name, nextra = struct.unpack_from("<iI", block, 0)
        extras = list(struct.unpack_from(f"<{nextra}i", block, 8))
        translation = 8 + 4 * nextra + 8
        return name, extras, translation, translation + 12 + 36 + 4 + 4

    def write(self, path, blocks, strings):
        """Writes blocks ((type, bytes) pairs) and a string table with this file's header version."""
        types = []
        for t, _ in blocks:
            if t not in types:
                types.append(t)
        out = bytearray(self.head)
        out += struct.pack("<IBIII", self.ver, self.endian, self.user, len(blocks), self.bsver)
        for m in self.meta:
            out += m
        out += struct.pack("<H", len(types))
        for t in types:
            out += struct.pack("<I", len(t)) + t.encode()
        out += struct.pack(f"<{len(blocks)}H", *[types.index(t) for t, _ in blocks])
        out += struct.pack(f"<{len(blocks)}I", *[len(b) for _, b in blocks])
        out += struct.pack("<II", len(strings), max(len(s) for s in strings))
        for s in strings:
            out += struct.pack("<I", len(s)) + s.encode("latin1")
        out += struct.pack("<I", 0)
        for _, b in blocks:
            out += b
        out += struct.pack("<II", 1, 0)
        open(path, "wb").write(out)


class AnimObject:
    """Builds the anim object from the first BSTriShape of a world mesh, with its shader, textures and alpha."""

    def __init__(self, source, drop=2.0):
        """source: the world mesh; drop: how far the bottle goes down, like UAP NG's own copies (about 2 units)."""
        self.nif = Nif(source)
        self.drop = drop

    def write(self, path):
        """Writes the anim object to path."""
        nif = self.nif
        shape = bytearray(next(b for t, b in nif.blocks if t == "BSTriShape"))
        name, _, translation, end = Nif.av_object(shape)
        skin, shader_i, alpha_i = struct.unpack_from("<3i", shape, end + 16)
        if skin != -1:
            raise ValueError("skinned shapes are not supported")
        shader = bytearray(nif.blocks[shader_i][1])
        nextra = struct.unpack_from("<I", shader, 8)[0]
        texture_ref = 12 + 4 * nextra + 4 + 8 + 16
        texture_i = struct.unpack_from("<i", shader, texture_ref)[0]
        alpha = bytearray(nif.blocks[alpha_i][1])
        struct.pack_into("<i", shape, 0, 3)
        z = struct.unpack_from("<f", shape, translation + 8)[0]
        struct.pack_into("<f", shape, translation + 8, z - self.drop)
        struct.pack_into("<2i", shape, end + 20, 3, 4)
        struct.pack_into("<i", shader, 4, -1)
        struct.pack_into("<i", shader, texture_ref, 5)
        struct.pack_into("<i", alpha, 0, -1)
        root = (struct.pack("<iIiiI", 0, 1, 1, -1, ROOT_FLAGS) + IDENTITY + struct.pack("<i", -1)
                + struct.pack("<IiI", 1, 2, 0))
        blocks = [("BSFadeNode", root), ("NiStringExtraData", struct.pack("<ii", 1, 2)), ("BSTriShape", shape),
                  ("BSLightingShaderProperty", shader), ("NiAlphaProperty", alpha),
                  ("BSShaderTextureSet", nif.blocks[texture_i][1])]
        nif.write(path, blocks, ["Scene Root", "Prn", "AnimObjectR", nif.strings[name]])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source")
    parser.add_argument("target")
    parser.add_argument("--drop", type=float, default=2.0)
    args = parser.parse_args()
    AnimObject(args.source, args.drop).write(args.target)
