"""Builds the Forgotten Death vial from the game's own poison vials.

The vial is Skyrim.esm's PoisonParalyze04.nif (the square paralysis vial) with:
- the feather of PoisonDamageHealth05.nif, moved to the corner of the neck and darkened to black;
- a dark green label with Raven's icon (art/raven_skull.svg) in place of the swirl;
- its glass cut out into a shape of its own, alpha-blended so the liquid inside shows;
- a green liquid inside the body, which the vanilla vial does not have.

Inputs are the vanilla files, extracted from Skyrim - Meshes0.bsa and Skyrim - Textures*.bsa into one folder
with the game's layout (meshes/clutter/potions/..., textures/clutter/...). Writes the world mesh, the hand-held
copy for Ultimate Animated Potions NG (meshes/AnimObjects, found by file name) and the textures:

    python3 tools/model/vial_build.py <vanilla folder> <out folder> [--dbl <patch folder>]

The repository ships the output in data/ (the default model). With --dbl it also writes the Dynamic Bottle
Liquids SE patch: the same meshes without the painted liquid, the glass named after a DBL profile, and that profile.
"""
import json
import argparse
import os
import pathlib
import re
import struct

import etcpak
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

from anim_object import IDENTITY, ROOT_FLAGS, Nif

TEXTURES = 'textures\\Raven\\ForgottenDeath\\'
ICON = pathlib.Path(__file__).resolve().parents[2] / 'art' / 'raven_skull.svg'


class Dds:
    """BC7 DDS files with a DX10 header and a full mip chain (linear, for the game's default shader)."""

    @staticmethod
    def half(img):
        """img at half size, each channel on its own.

        Resizing RGBA in Pillow premultiplies by alpha: where alpha is a specular mask near 0 (the normal map), the
        mips came out black and the label showed dark holes in game.
        """
        size = (max(1, img.size[0] // 2), max(1, img.size[1] // 2))
        return Image.merge('RGBA', [band.resize(size, Image.LANCZOS) for band in img.split()])

    @staticmethod
    def write(path, img):
        """Compresses img and writes it to path."""
        img = img.convert('RGBA')
        mips, cur = [], img
        while True:
            a = np.asarray(cur, np.uint8)
            pw, ph = max(4, (a.shape[1] + 3) // 4 * 4), max(4, (a.shape[0] + 3) // 4 * 4)
            if (pw, ph) != (a.shape[1], a.shape[0]):
                a = np.pad(a, ((0, ph - a.shape[0]), (0, pw - a.shape[1]), (0, 0)), mode='edge')
            mips.append(etcpak.compress_bc7(np.ascontiguousarray(a).tobytes(), pw, ph))
            if cur.size == (1, 1):
                break
            cur = Dds.half(cur)
        w, h = img.size
        u32 = lambda *v: struct.pack('<' + 'I' * len(v), *v)
        head = b'DDS ' + u32(124, 0x1 | 0x2 | 0x4 | 0x1000 | 0x20000 | 0x80000, h, w, len(mips[0]), 0, len(mips))
        head += u32(*([0] * 11)) + u32(32, 0x4) + b'DX10' + u32(0, 0, 0, 0, 0) + u32(0x1000 | 0x8 | 0x400000, 0, 0, 0, 0)
        head += u32(98, 3, 0, 1, 0)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(head + b''.join(mips))


class Shape:
    """A BSTriShape (SSE, 32-byte vertices: position, bitangent x, half UV, normal, tangent, color)."""

    def __init__(self, block):
        """Reads the shape block: NiAVObject head, vertex desc, vertices and triangles."""
        _, _, _, end = Nif.av_object(block)
        self.head = bytes(block[:end])
        p = end + 28
        self.desc = struct.unpack_from('<Q', block, p)[0]
        ntri, nv = struct.unpack_from('<HH', block, p + 8)
        v0 = p + 16
        self.verts = np.frombuffer(bytes(block[v0:v0 + nv * 32]), np.uint8).reshape(nv, 32).copy()
        self.tris = np.frombuffer(bytes(block[v0 + nv * 32:v0 + nv * 32 + ntri * 6]), '<u2').reshape(ntri, 3).copy()

    @property
    def pos(self):
        """Vertex positions (n, 3)."""
        return self.verts[:, :12].copy().view('<f4').reshape(-1, 3)

    @property
    def uv(self):
        """Vertex UVs (n, 2)."""
        return self.verts[:, 16:20].copy().view('<f2').reshape(-1, 2).astype(np.float32)

    def subset(self, mask):
        """A copy with only the triangles in mask, its vertices compacted."""
        sel = self.tris[mask]
        idx = np.unique(sel)
        remap = np.full(len(self.verts), -1)
        remap[idx] = np.arange(len(idx))
        out = object.__new__(Shape)
        out.head, out.desc = self.head, self.desc
        out.verts, out.tris = self.verts[idx].copy(), remap[sel].astype(np.uint16)
        return out

    def append(self, verts, tris):
        """Adds vertices and triangles (indices local to verts)."""
        self.tris = np.vstack([self.tris, tris + len(self.verts)]).astype(np.uint16)
        self.verts = np.vstack([self.verts, verts])

    def encode(self, name, shader, alpha):
        """The block, with its name string index, shader and alpha refs and a bounding sphere around the vertices.

        Its data size counts the vertices and the triangles, and the block ends with the (empty) particle data
        size: without them the game reads the next block from the wrong place."""
        if len(self.verts) > 65535 or len(self.tris) > 65535:
            raise ValueError('a BSTriShape holds at most 65535 vertices and triangles')
        head = bytearray(self.head)
        struct.pack_into('<i', head, 0, name)
        p = self.pos
        c = (p.min(0) + p.max(0)) / 2
        r = float(np.linalg.norm(p - c, axis=1).max())
        return (bytes(head) + struct.pack('<4f3i', *c, r, -1, shader, alpha)
                + struct.pack('<QHHI', self.desc, len(self.tris), len(self.verts), len(self.verts) * 32 + len(self.tris) * 6)
                + self.verts.tobytes() + self.tris.astype('<u2').tobytes()
                + struct.pack('<I', 0))  # particle data size (SSE), none


class Vectors:
    """Packing of normals, tangents and positions into the 32-byte vertex."""

    @staticmethod
    def unorm(x):
        """[-1, 1] floats as bytes."""
        return np.clip(np.round((np.asarray(x) + 1) * 127.5), 0, 255).astype(np.uint8)

    @staticmethod
    def normals(v, off):
        """Normals or tangents at a byte offset, as floats."""
        return v[:, off:off + 3].astype(np.float32) / 127.5 - 1.0

    @classmethod
    def rotate(cls, v, rot):
        """Rotates the normal (20) and tangent (24) of every vertex."""
        for off in (20, 24):
            n = cls.normals(v, off) @ rot.T
            v[:, off:off + 3] = cls.unorm(n / np.linalg.norm(n, axis=1, keepdims=True))

    @classmethod
    def make(cls, pos, nrm, uv):
        """New vertices from positions, normals and UVs (tangents follow the outline, white vertex color)."""
        tan = np.cross(nrm, [0, 0, 1])
        tan[np.linalg.norm(tan, axis=1) < 1e-3] = (1, 0, 0)
        tan /= np.linalg.norm(tan, axis=1, keepdims=True)
        bit = np.cross(nrm, tan)
        v = np.zeros((len(pos), 32), np.uint8)
        v[:, :12] = pos.astype('<f4').view(np.uint8).reshape(-1, 12)
        v[:, 12:16] = bit[:, 0].astype('<f4').view(np.uint8).reshape(-1, 4)
        v[:, 16:20] = uv.astype('<f2').view(np.uint8).reshape(-1, 4)
        v[:, 20:23], v[:, 23] = cls.unorm(nrm), cls.unorm(bit[:, 1])
        v[:, 24:27], v[:, 27] = cls.unorm(tan), cls.unorm(bit[:, 2])
        v[:, 28:32] = 255
        return v


class Feather:
    """The feather of PoisonDamageHealth05 (its shape's triangles in the feather part of the atlas)."""

    def __init__(self, shape):
        """shape: PoisonDamageHealth05's bottle shape."""
        u = shape.uv
        keep = np.array([all(u[k][0] > 0.6 and 0.6 < u[k][1] < 0.77 for k in t) for t in shape.tris])
        self.part = shape.subset(keep)

    @staticmethod
    def rotation(axis, angle):
        """Rotation matrix around a unit axis."""
        k = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])
        return np.eye(3) + np.sin(angle) * k + (1 - np.cos(angle)) * k @ k

    def placed(self, base, tip, roll):
        """Vertices and double-sided triangles with the quill at base, pointing at tip, turned by roll radians."""
        v = self.part.verts.copy()
        p = self.part.pos.astype(np.float64)
        u = self.part.uv[:, 0]
        quill, end = p[u < u.min() + 0.03].mean(0), p[u > u.max() - 0.03].mean(0)
        a, b = (end - quill) / np.linalg.norm(end - quill), np.subtract(tip, base) / np.linalg.norm(np.subtract(tip, base))
        cross, cos = np.cross(a, b), a @ b
        k = np.array([[0, -cross[2], cross[1]], [cross[2], 0, -cross[0]], [-cross[1], cross[0], 0]])
        rot = self.rotation(b, roll) @ (np.eye(3) + k + k @ k / (1 + cos))
        scale = np.linalg.norm(np.subtract(tip, base)) / np.linalg.norm(end - quill)
        v[:, :12] = ((p - quill) @ rot.T * scale + base).astype('<f4').view(np.uint8).reshape(-1, 12)
        Vectors.rotate(v, rot)
        return v, np.vstack([self.part.tris, self.part.tris[:, ::-1]])


class Liquid:
    """A closed liquid mesh following the inside of the glass body, up to a fill height."""

    BOTTOM, FILL, WALL, SIDES = 0.75, 7.0, 0.45, 48

    @staticmethod
    def hull(pts):
        """Convex hull of 2D points (monotone chain), counter-clockwise."""
        pts = sorted({(float(x), float(y)) for x, y in pts})

        def half(ps):
            h = []
            for p in ps:
                while len(h) >= 2 and ((h[-1][0] - h[-2][0]) * (p[1] - h[-2][1])
                                       - (h[-1][1] - h[-2][1]) * (p[0] - h[-2][0])) <= 0:
                    h.pop()
                h.append(p)
            return h

        return np.array(half(pts)[:-1] + half(pts[::-1])[:-1])

    @classmethod
    def build(cls, glass, template):
        """A Shape for the liquid. glass: the glass Shape; template: a Shape whose head and vertex desc are reused.

        UVs: the sides use the left half of the liquid texture (top of the liquid at v 0, bottom at 0.5), the
        surface and the bottom a disc in the right half."""
        p = glass.pos
        h = cls.hull(p[p[:, 2] < 8.6][:, :2])
        seg = np.linalg.norm(np.roll(h, -1, 0) - h, axis=1)
        s = np.concatenate([[0], np.cumsum(seg)])
        k = np.linspace(0, s[-1], cls.SIDES + 1)[:-1]
        ring = np.stack([np.interp(k, s, np.append(h[:, i], h[0, i])) for i in (0, 1)], 1)
        c = ring.mean(0)
        d = ring - c
        r = np.linalg.norm(d, axis=1, keepdims=True)
        ring = c + d * (r - cls.WALL) / r
        out = np.hstack([d / r, np.zeros((len(ring), 1))])
        n = len(ring)
        P, N, UV, T = [], [], [], []
        for z, v in ((cls.BOTTOM, 0.5), (cls.FILL, 0.0)):
            for i in range(n + 1):
                P.append((*ring[i % n], z))
                N.append(out[i % n])
                UV.append((0.5 * i / n, v))
        for i in range(n):
            T += [(i, i + 1, n + 2 + i), (i, n + 2 + i, n + 1 + i)]
        ext = np.abs(ring - c).max()
        for z, nz, flip in ((cls.FILL, 1, False), (cls.BOTTOM, -1, True)):
            base = len(P)
            P.append((*c, z))
            N.append((0, 0, nz))
            UV.append((0.75, 0.25))
            for j in range(n):
                P.append((*ring[j], z))
                N.append((0, 0, nz))
                UV.append((0.75 + 0.24 * (ring[j][0] - c[0]) / ext, 0.25 + 0.24 * (ring[j][1] - c[1]) / ext))
            for j in range(n):
                t = (base, base + 1 + j, base + 1 + (j + 1) % n)
                T.append(t[::-1] if flip else t)
        shape = object.__new__(Shape)
        shape.head, shape.desc = template.head, template.desc
        shape.verts = Vectors.make(np.array(P, np.float32), np.array(N, np.float32), np.array(UV, np.float32))
        shape.tris = np.array(T, np.uint16)
        return shape


class Textures:
    """The vial's textures, made from the vanilla PoisonBottle atlas (upscaled to 1024)."""

    SIZE = 1024
    LABEL = (272, 14, 498, 164)      # the paralysis vial's label, at 512
    FEATHER = (310, 312, 510, 392)   # the feather, at 512
    GREEN = np.array([38, 62, 40], np.float32)
    BONE = np.array([214, 206, 184], np.float32)

    def __init__(self, vanilla):
        """vanilla: the folder with textures/clutter/poisonbottle.dds and poisonbottle_n.dds."""
        tex = pathlib.Path(vanilla) / 'textures' / 'clutter'
        self.atlas = self.load(tex / 'poisonbottle.dds')
        self.normal = self.load(tex / 'poisonbottle_n.dds')

    def load(self, path):
        """An RGBA float array of a texture, at SIZE."""
        return np.asarray(Image.open(path).convert('RGBA').resize((self.SIZE, self.SIZE), Image.LANCZOS)).astype(np.float32)

    @staticmethod
    def icon(size):
        """Raven's icon as a mask: the SVG's path, its subpaths combined by XOR (even-odd fill)."""
        d = re.search(r' d="([^"]*)"', ICON.read_text()).group(1)
        mask = Image.new('1', (size, size), 0)
        for sub in re.findall(r'M[^M]*', d):
            pts = [(float(x) * size / 512, float(y) * size / 512) for x, y in re.findall(r'([-\d.]+)[ ,]([-\d.]+)', sub)]
            if len(pts) >= 3:
                one = Image.new('1', (size, size), 0)
                ImageDraw.Draw(one).polygon(pts, fill=1)
                mask = ImageChops.logical_xor(mask, one)
        return mask.convert('L')

    def box(self, r):
        """A 512-scale rectangle at SIZE."""
        s = self.SIZE // 512
        return tuple(x * s for x in r)

    def diffuse(self):
        """The atlas with the green label and icon, and a black feather.

        The label is painted from scratch (soft paper grain, a clean dark edge and a thin bone frame): the vanilla
        paper's cracks and torn border looked broken once tinted and upscaled.
        """
        a = self.atlas.copy()
        x0, y0, x1, y1 = self.box(self.LABEL)
        h, w = y1 - y0, x1 - x0
        grain = self.grain(w, h)
        new = self.GREEN * (0.85 + 0.3 * grain)[..., None]
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
        inset = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
        unit = self.SIZE / 512
        shade = np.clip(inset / (6 * unit), 0, 1) ** 0.6
        new *= (0.45 + 0.55 * shade)[..., None]
        frame = np.clip(1 - np.abs(inset - 7 * unit) / (0.9 * unit), 0, 1)[..., None] * 0.55
        new = new * (1 - frame) + self.BONE * 0.8 * frame
        size = int(min(h, w) * 0.80)
        mask = np.asarray(self.icon(size).filter(ImageFilter.GaussianBlur(0.6 * unit))).astype(np.float32)[..., None] / 255
        iy, ix = (h - size) // 2, (w - size) // 2
        wear = (0.9 + 0.1 * grain[iy:iy + size, ix:ix + size])[..., None]
        reg = new[iy:iy + size, ix:ix + size]
        new[iy:iy + size, ix:ix + size] = reg * (1 - mask) + self.BONE * wear * mask
        a[y0:y1, x0:x1, :3] = new
        fx0, fy0, fx1, fy1 = self.box(self.FEATHER)
        a[fy0:fy1, fx0:fx1, :3] = a[fy0:fy1, fx0:fx1, :3].mean(2, keepdims=True) * 0.45 * np.array([1, 1, 1.05])
        return Image.fromarray(a.clip(0, 255).astype(np.uint8))

    @staticmethod
    def grain(w, h, seed=3):
        """Soft paper grain in 0..1: smooth noise at a few scales, no cracks or seams."""
        rng = np.random.default_rng(seed)
        out = np.zeros((h, w), np.float32)
        for cells, weight in ((4, 0.5), (12, 0.3), (40, 0.2)):
            g = rng.random((max(2, cells * h // w), cells)).astype(np.float32)
            out += weight * np.asarray(Image.fromarray((g * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC),
                                       np.float32) / 255
        return out

    def normals(self):
        """The atlas normal map with the label flattened (its swirl is gone)."""
        n = self.normal.copy()
        x0, y0, x1, y1 = self.box(self.LABEL)
        n[y0:y1, x0:x1, :3] = (128, 128, 255)
        return Image.fromarray(n.clip(0, 255).astype(np.uint8))

    def glass(self, diffuse, alpha=0.30):
        """Smoky, slightly green glass: the atlas grain kept in the colour and, a little, in the alpha."""
        a = np.asarray(diffuse.convert('RGBA')).astype(np.float32)
        lum = a[..., :3].mean(2, keepdims=True) / 255
        rgb = np.array([150, 168, 156], np.float32) * (0.75 + 0.5 * lum)
        al = np.clip(alpha + (0.35 - lum[..., 0]) * 0.35, 0.15, 0.6) * 255
        return Image.fromarray(np.dstack([rgb, al]).clip(0, 255).astype(np.uint8))

    MARBLE_RECT = (0.5, 0.5, 1.0, 1.0)
    """Where the DBL glass texture holds the liquid pattern (min u, min v, max u, max v): no glass UV falls there."""

    def dbl_glass(self, diffuse):
        """The DBL glass shape's own texture: the atlas, with a marbled green liquid in MARBLE_RECT.

        DBL samples that rectangle of the shape's diffuse as the liquid's pattern (liquid_texture_rect), like the
        swirled liquid of ElSopa's potions instead of one flat colour.
        """
        a = np.asarray(diffuse.convert('RGBA')).copy()
        x0, y0, x1, y1 = (int(v * self.SIZE) for v in self.MARBLE_RECT)
        a[y0:y1, x0:x1] = self.marble(x1 - x0, y1 - y0)
        return Image.fromarray(a)

    @staticmethod
    def marble(w, h, seed=11):
        """Glowing green filaments on a dark green liquid, like ElSopa's potion liquids. Tiles both ways.

        Ridged noise (1 - |2n - 1|) over a domain-warped grid turns each noise layer into thin crossing lines; their
        sum, raised to high powers, gives a soft green glow with hot, almost white cores where lines meet.
        """
        rng = np.random.default_rng(seed)

        def noise(cells):
            """Smooth value noise at w x h, wrapping both ways."""
            grid = np.tile(rng.random((cells, cells)), (3, 3))
            img = Image.fromarray((grid * 255).astype(np.uint8)).resize((3 * w, 3 * h), Image.BICUBIC)
            return np.asarray(img, np.float32)[h:2 * h, w:2 * w] / 255

        def sample(a, x, y):
            """a at the (wrapped) points x, y, bilinear."""
            x, y = np.mod(x, w), np.mod(y, h)
            x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
            fx, fy = x - x0, y - y0
            x1, y1 = (x0 + 1) % w, (y0 + 1) % h
            return (a[y0, x0] * (1 - fx) + a[y0, x1] * fx) * (1 - fy) + (a[y1, x0] * (1 - fx) + a[y1, x1] * fx) * fy

        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
        wx, wy = (noise(3) + noise(6) * 0.5 - 0.75 for _ in range(2))
        xs, ys = xx + wx * w * 0.35, yy + wy * h * 0.35
        ridge = sum(0.5 ** i * (1 - np.abs(2 * sample(noise(c), xs, ys) - 1)) ** 3 for i, c in enumerate((4, 8, 16)))
        r = np.clip((ridge / 1.75 - 0.15) / 0.85, 0, 1)[..., None]
        base, glow, hot = np.array([12, 40, 22]), np.array([30, 130, 62]), np.array([190, 255, 205])
        rgb = base + glow * r ** 2 * 1.5 + hot * r ** 9 * 1.6
        return np.dstack([rgb.clip(0, 255), np.full((h, w), 255)]).astype(np.uint8)

    @staticmethod
    def liquid(size=128):
        """Left half: the sides (light line at the surface, darker to the bottom). Right half: surface and bottom."""
        img = np.zeros((size, size, 3), np.float32)
        deep, mid, top = np.array([20, 70, 38]), np.array([55, 150, 85]), np.array([140, 230, 160])
        half = size // 2
        for y in range(half):
            img[y, :half] = top if y < 3 else mid * (1 - y / half) + deep * (y / half)
        img[half:, :half] = deep
        yy, xx = np.mgrid[0:size, 0:half]
        rr = np.hypot(xx - size / 4, (yy % half) - size / 4) / (size / 4)
        img[:, half:] = mid * (1 - rr[..., None] * 0.4) + top * 0.15
        return Image.fromarray(img.clip(0, 255).astype(np.uint8))

    @staticmethod
    def flat_normal(size=64, gloss=200):
        """A flat normal map with the specular mask in its alpha."""
        return Image.new('RGBA', (size, size), (128, 128, 255, gloss))


class DblProfile:
    """The Dynamic Bottle Liquids SE profile of the vial's glass.

    DBL draws a shape whose name is a profile in its profiles.d layers, with the profile's index count. The cavity
    is the inside of the vanilla PoisonParalyze04 glass, the same vertices as the vial's: rings give the half-width
    by height and cavity_shape the rounded, flattened section (DBL's support planes). Both come from DBL's own profile
    for that bottle (DBL_SSE_nf_a8494e244f7936f6_0_vis10 in its profiles.json, GPL-3). The liquid is Raven's green.
    """

    NAME = 'DBL_SSE_Raven_ForgottenDeath'
    RINGS = [[0.1221250370144844, 3.7271738544463386], [0.7817772030830383, 4.635893725856818],
             [8.148747444152832, 4.635894174080917], [9.017402648925781, 3.344505627266185],
             [9.04045295715332, 3.2410939987979552], [9.349433898925781, 1.7158795952127026],
             [9.377523422241211, 1.5692395660864824], [9.454097747802734, 1.1290476169235955],
             [14.083515167236328, 1.1290478322791937], [14.083516120910645, 1.1290497076254498],
             [14.124601364135742, 1.3213257332164356], [14.152690887451172, 1.455284917227137],
             [14.166735649108887, 1.5238572070534673], [14.174179077148438, 1.0842902384847593],
             [14.174180030822754, 0.8074368706731482], [14.503806114196777, 1.5071650673204173]]
    PLANES = [[1.0, 0.1515428528174728], [0.8477590650225736, 0.43155753285033965],
              [0.5664544973505213, 0.6458714905855196], [0.19891236737965817, 0.7618573687186959],
              [-0.19891236737965814, 0.7618573687186957], [-0.5664544973505213, 0.6458714905855196],
              [-0.8477590650225734, 0.4315575328503399], [-1.0, 0.1515428528174728],
              [-1.0, -0.15154285281747262], [-0.8477590650225736, -0.4315575328503396],
              [-0.5664544973505217, -0.6458714905855194], [-0.1989123673796584, -0.7618573687186958],
              [0.19891236737965795, -0.7618573687186958], [0.5664544973505216, -0.6458714905855195],
              [0.8477590650225733, -0.43155753285034004], [1.0, -0.151542852817473]]
    RADIUS_SCALE = 1.3125816472469334
    LIQUID_RGB = (0x6F, 0xD0, 0x8C)

    @classmethod
    def profile(cls, indices):
        """The profile layer. indices: the glass shape's triangle count times 3.

        DBL refuses a profile whose ring heights are not strictly increasing, so the rings keep DBL's full precision
        (two pairs differ by about 0.000001).
        """
        heights = [z for z, _ in cls.RINGS]
        assert all(b > a for a, b in zip(heights, heights[1:])), 'DBL needs strictly increasing ring heights'
        linear = [round((c / 255) ** 2.2, 4) for c in cls.LIQUID_RGB]
        return [{'name': cls.NAME, 'rings': cls.RINGS,
                 'cavity_shape': {'planes': cls.PLANES, 'radius_scale': cls.RADIUS_SCALE},
                 'indices': indices, 'hex': '#%02X%02X%02X' % cls.LIQUID_RGB, 'color': linear,
                 'liquid_opacity': 1, 'fixed_liquid_opacity': True, 'glass_opacity': 0.28, 'fill': 0.8,
                 'agitation': 0.3, 'carbonation': 0, 'viscosity': 6, 'extinction': 4, 'muddiness': 0.5,
                 'liquid_emission': 0.65,
                 'neutral_glass_tint': True, 'colorless_glass': True, 'liquid_texture_strength': 1,
                 'liquid_texture_rect': list(Textures.MARBLE_RECT), 'liquid_texture_bulk_slosh': True,
                 'liquid_texture_unmirrored': True}]

    @classmethod
    def write(cls, out, indices):
        """Writes the layer where DBL reads profiles.d."""
        path = pathlib.Path(out) / 'SKSE' / 'Plugins' / 'DynamicBottleLiquidsSE' / 'profiles.d' / '50-Raven-ForgottenDeath.json'
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(cls.profile(indices), indent=2) + '\n')


class Vial:
    """Assembles the world mesh and the hand-held copy from the vanilla vials.

    dbl: the Dynamic Bottle Liquids SE version. Its glass is the faces DBL's own PoisonParalyze04 patch uses (the
    vial's glass plus the rim of the neck), named DblProfile.NAME, with DBL's glass material (no depth write, alpha
    0.98, the bottle's textures); the painted liquid is left out, since DBL draws the liquid."""

    BODY_GLASS_UV = staticmethod(lambda u: ((u[:, 0] < 0.235) & (u[:, 1] > 0.34)) | ((u[:, 0] < 0.5) & (u[:, 1] < 0.33)))
    DBL_GLASS_UV = staticmethod(lambda u: Vial.BODY_GLASS_UV(u) | ((u[:, 0] > 0.24) & (u[:, 0] < 0.36) & (u[:, 1] > 0.74) & (u[:, 1] < 0.86))
                                | ((u[:, 0] < 0.235) & (u[:, 1] > 0.32)))
    FEATHER_AT = ((1.28, -0.78, 12.3), (6.48, -3.98, 19.3), 0.9)  # quill tucked under the neck band (z 11.8-13.8)
    LABEL_UV = (272 / 512, 14 / 512, 498 / 512, 164 / 512)
    LABEL_LIFT = 0.12  # the vanilla label sits 0.03 units off the glass: too close once the glass is see-through
    ZBUFFER_WRITE = 0x1
    ENV_MAP = 0x80
    CAST_SHADOWS = 0x200
    BLEND = 0x00ED  # blend on, source alpha / inverse source alpha

    def __init__(self, vanilla, dbl=False):
        """vanilla: the folder with meshes/clutter/potions/poisonparalyze04.nif and poisondamagehealth05.nif."""
        potions = pathlib.Path(vanilla) / 'meshes' / 'clutter' / 'potions'
        self.dbl = dbl
        self.nif = Nif(potions / 'poisonparalyze04.nif')
        b = self.nif.blocks
        self.beads = Shape(b[6][1])          # the string, its beads and the neck band (GenericPotion01)
        body = Shape(b[10][1])               # bottle, label, stopper (PoisonBottle atlas)
        glass = (self.DBL_GLASS_UV if dbl else self.BODY_GLASS_UV)(body.uv[body.tris].mean(1))
        self.glass, self.body = body.subset(glass), body.subset(~glass)
        self.lift_label()
        self.body.append(*Feather(Shape(Nif(potions / 'poisondamagehealth05.nif').blocks[6][1])).placed(*self.FEATHER_AT))
        self.liquid = Liquid.build(self.glass, self.body)

    def lift_label(self):
        """Moves the label off the glass along its normals, so the two do not z-fight in game."""
        u0, v0, u1, v1 = self.LABEL_UV
        c = self.body.uv[self.body.tris].mean(1)
        on = (c[:, 0] > u0) & (c[:, 0] < u1) & (c[:, 1] > v0) & (c[:, 1] < v1)
        idx = np.unique(self.body.tris[on])
        p = self.body.pos
        p[idx] += Vectors.normals(self.body.verts[idx], 20) * self.LABEL_LIFT
        self.body.verts[:, :12] = p.astype('<f4').view(np.uint8).reshape(-1, 12)

    @staticmethod
    def texture_set(block, **slots):
        """A copy of a BSShaderTextureSet block with some slots changed (slot0=..., slot4=...)."""
        paths, p = [], 4
        for _ in range(struct.unpack_from('<I', block, 0)[0]):
            n = struct.unpack_from('<I', block, p)[0]
            paths.append(bytes(block[p + 4:p + 4 + n]).decode())
            p += 4 + n
        for k, v in slots.items():
            paths[int(k[4:])] = v
        return struct.pack('<I', len(paths)) + b''.join(struct.pack('<I', len(x)) + x.encode() for x in paths)

    @staticmethod
    def shader(block, type_=None, flags1_clear=0, flags2_clear=0, emissive=None):
        """A copy of a BSLightingShaderProperty with another type, flags and emissive colour."""
        s = bytearray(block)
        struct.pack_into('<i', s, 4, -1)
        f1, f2 = struct.unpack_from('<II', s, 16)
        struct.pack_into('<II', s, 16, f1 & ~flags1_clear, f2 & ~flags2_clear)
        if emissive:
            struct.pack_into('<4f', s, 44, *emissive)
        if type_ is not None and type_ != struct.unpack_from('<I', s, 0)[0]:
            struct.pack_into('<I', s, 0, type_)
            s = s[:100]  # only the environment map type has the env map scale at the end
        return bytes(s)

    def parts(self):
        """(name, Shape, shader, texture set, alpha (flags, threshold) or None) of every shape, opaque ones first."""
        b = self.nif.blocks
        shader, textures = bytes(b[11][1]), b[12][1]
        vial_textures = self.texture_set(textures, slot0=TEXTURES + 'vial.dds', slot1=TEXTURES + 'vial_n.dds')
        if self.dbl:
            glass = bytearray(self.shader(shader, flags2_clear=self.ZBUFFER_WRITE))
            struct.pack_into('<f', glass, 64, 0.98)
            return [
                ('ForgottenDeathBeads', self.beads, bytes(b[7][1]), bytes(b[8][1]), (0x12EC, 128)),
                ('ForgottenDeathVial', self.body, shader, vial_textures, (0x12EC, 80)),
                (DblProfile.NAME, self.glass, bytes(glass),
                 self.texture_set(textures, slot0=TEXTURES + 'vial_dbl.dds', slot1=TEXTURES + 'vial_n.dds'),
                 (self.BLEND, 0)),
            ]
        return [
            ('ForgottenDeathBeads', self.beads, bytes(b[7][1]), bytes(b[8][1]), (0x12EC, 128)),
            ('ForgottenDeathVial', self.body, shader, vial_textures, (0x12EC, 80)),
            ('ForgottenDeathLiquid', self.liquid,
             self.shader(shader, type_=0, flags1_clear=self.ENV_MAP, emissive=(0.25, 0.75, 0.4, 0.3)),
             self.texture_set(textures, slot0=TEXTURES + 'vial_liquid.dds', slot1=TEXTURES + 'vial_liquid_n.dds',
                              slot4='', slot5=''), None),
            ('ForgottenDeathGlass', self.glass,
             self.shader(shader, flags1_clear=self.CAST_SHADOWS, flags2_clear=self.ZBUFFER_WRITE),
             self.texture_set(textures, slot0=TEXTURES + 'vial_glass.dds', slot1=TEXTURES + 'vial_n.dds',
                              slot4='textures\\cubemaps\\ShinyGlass_e.dds'), (self.BLEND, 0)),
        ]

    def blocks(self, first, name_index):
        """Shape blocks starting at block index first; name_index maps a shape name to its string index."""
        out, refs = [], []
        for name, shape, shader, texset, alpha in self.parts():
            i = first + len(out)
            refs.append(i)
            alpha_ref = i + 3 if alpha is not None else -1
            out.append(('BSTriShape', shape.encode(name_index[name], i + 1, alpha_ref)))
            sh = bytearray(shader)
            struct.pack_into('<i', sh, 40, i + 2)
            out.append(('BSLightingShaderProperty', bytes(sh)))
            out.append(('BSShaderTextureSet', texset))
            if alpha is not None:
                out.append(('NiAlphaProperty', struct.pack('<iIiHB', -1, 0, -1, *alpha)))
        return out, refs

    def names(self, extra):
        """String table: extra strings first, then the shape names."""
        strings = list(extra) + [p[0] for p in self.parts()]
        return strings, {s: i for i, s in enumerate(strings)}

    def write_world(self, path):
        """The world mesh: the vanilla root, BSX, inventory marker and collision, then the new shapes."""
        b = self.nif.blocks
        strings, index = self.names(['ForgottenDeath', 'BSX', 'INV'])
        shapes, refs = self.blocks(6, index)
        root = bytearray(b[0][1])
        _, _, _, end = Nif.av_object(root)
        root = bytes(root[:end]) + struct.pack('<I', len(refs)) + struct.pack(f'<{len(refs)}i', *refs) + struct.pack('<I', 0)
        blocks = [(b[0][0], root)] + [(t, bytes(d)) for t, d in b[1:6]] + shapes
        path.parent.mkdir(parents=True, exist_ok=True)
        self.nif.write(path, blocks, strings)

    def write_hand(self, path, drop=2.0):
        """The hand-held copy for Ultimate Animated Potions NG: Scene Root with Prn = AnimObjectR, the shapes
        lowered by drop units, no collision."""
        strings, index = self.names(['Scene Root', 'Prn', 'AnimObjectR'])
        shapes, refs = self.blocks(2, index)
        for i in refs:
            t, d = shapes[i - 2]
            d = bytearray(d)
            _, _, translation, _ = Nif.av_object(d)
            struct.pack_into('<f', d, translation + 8, struct.unpack_from('<f', d, translation + 8)[0] - drop)
            shapes[i - 2] = (t, bytes(d))
        root = (struct.pack('<iIiiI', 0, 1, 1, -1, ROOT_FLAGS) + IDENTITY + struct.pack('<i', -1)
                + struct.pack('<I', len(refs)) + struct.pack(f'<{len(refs)}i', *refs) + struct.pack('<I', 0))
        blocks = [('BSFadeNode', root), ('NiStringExtraData', struct.pack('<ii', 1, 2))] + shapes
        path.parent.mkdir(parents=True, exist_ok=True)
        self.nif.write(path, blocks, strings)

    def bounds(self):
        """OBND of the world mesh, in whole game units (min x y z, max x y z)."""
        p = np.vstack([s.pos for _, s, *_ in self.parts()])
        return tuple(int(v) for v in np.floor(p.min(0))) + tuple(int(v) for v in np.ceil(p.max(0)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('vanilla')
    parser.add_argument('out')
    parser.add_argument('--dbl', help='also write the Dynamic Bottle Liquids SE patch to this folder')
    args = parser.parse_args()
    out = pathlib.Path(args.out)
    vial = Vial(args.vanilla)
    for folder, model in ((out, vial),) + (((pathlib.Path(args.dbl), Vial(args.vanilla, dbl=True)),) if args.dbl else ()):
        model.write_world(folder / 'meshes' / 'Raven' / 'ForgottenDeath.nif')
        for hand in ('ForgottenDeath.nif', 'Raven/ForgottenDeath.nif'):
            model.write_hand(folder / 'meshes' / 'AnimObjects' / hand)
    if args.dbl:
        dbl = Vial(args.vanilla, dbl=True)
        DblProfile.write(args.dbl, len(dbl.glass.tris) * 3)
        print('DBL glass triangles', len(dbl.glass.tris))
    tex = Textures(args.vanilla)
    folder = out / 'textures' / 'Raven' / 'ForgottenDeath'
    diffuse = tex.diffuse()
    Dds.write(folder / 'vial.dds', diffuse)
    Dds.write(folder / 'vial_n.dds', tex.normals())
    Dds.write(folder / 'vial_glass.dds', tex.glass(diffuse))
    Dds.write(folder / 'vial_liquid.dds', tex.liquid())
    Dds.write(folder / 'vial_liquid_n.dds', tex.flat_normal())
    if args.dbl:
        Dds.write(pathlib.Path(args.dbl) / 'textures' / 'Raven' / 'ForgottenDeath' / 'vial_dbl.dds', tex.dbl_glass(diffuse))
    print('OBND', vial.bounds())
