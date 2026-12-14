"""Writes the baked low-poly bottle (fd_pbr_low.blend) as a NIF, and its maps as BC7 DDS.

Run with bpy: python pbr_export.py -- <work dir> <data out dir> [pbr|vanilla|dbl|dbl-pbr]

pbr: Community Shaders True PBR, 4K base color / normal / RMAOS under textures\\pbr.
vanilla: the default shader, 2K diffuse and a normal map with the specular mask in its alpha.
dbl: patch for Dynamic Bottle Liquids SE. The baked glass is cut out and replaced by a lathed glass
shell named after a DBL profile, which DBL fills with moving liquid; the rest keeps the vanilla
textures. Writes the NIF, the glass textures and the profile layer (profiles.d), not the vanilla textures.
dbl-pbr: the same patch over the 4K True PBR version: the bottle keeps the True PBR material and textures.
"""
import json
import math
import os
import struct
import sys

import bpy
import bmesh
import etcpak
import numpy as np
from mathutils import Vector
from PIL import Image, ImageDraw


def i32(*a):
    """Signed 32-bit values."""
    return struct.pack('<' + 'i' * len(a), *a)


def u32(*a):
    """Unsigned 32-bit values."""
    return struct.pack('<' + 'I' * len(a), *a)


def f32(*a):
    """32-bit floats."""
    return struct.pack('<' + 'f' * len(a), *a)


def unorm8(x):
    """A -1..1 component as a byte, as BSTriShape stores normals and tangents."""
    return max(0, min(255, int(round((x + 1) / 2 * 255))))


class Vertex:
    """One BSTriShape vertex: position, normal, UV, tangent and bitangent."""

    def __init__(self, pos, normal, uv, tangent, bitangent):
        self.pos, self.normal, self.uv, self.tangent, self.bitangent = pos, normal, uv, tangent, bitangent

    def encode(self, color=None):
        """Full-precision position, half UV, byte normal/tangent with the bitangent spread over the spare
        components, and an optional RGBA color."""
        p, n, t, b = self.pos, self.normal, self.tangent, self.bitangent
        out = f32(p.x, p.y, p.z) + f32(b.x) + np.float16(self.uv[0]).tobytes() + np.float16(self.uv[1]).tobytes()
        out += bytes([unorm8(n.x), unorm8(n.y), unorm8(n.z), unorm8(b.y)])
        out += bytes([unorm8(t.x), unorm8(t.y), unorm8(t.z), unorm8(b.z)])
        return out + (bytes(color) if color else b"")


class NifFile:
    """Blocks and header strings of a Skyrim SE NIF (20.2.0.7, user version 12, BS version 100)."""

    SHAPE_FLAGS = 0xE
    ROOT_FLAGS = 0x8000E

    def __init__(self):
        self.strings = []
        self.blocks = []

    def string(self, s):
        """Index of s in the header string table."""
        if s not in self.strings:
            self.strings.append(s)
        return self.strings.index(s)

    def add(self, kind, data):
        """Appends a block and returns its index."""
        self.blocks.append((kind, data))
        return len(self.blocks) - 1

    def object_net(self, name, extra=()):
        """NiObjectNET: name, extra data refs, no controller."""
        return i32(self.string(name)) + u32(len(extra)) + b"".join(i32(e) for e in extra) + i32(-1)

    @staticmethod
    def av_object(flags, collision=-1, translation=(0, 0, 0)):
        """NiAVObject: flags, transform with identity rotation and scale 1, collision ref."""
        return u32(flags) + f32(*translation) + f32(1, 0, 0, 0, 1, 0, 0, 0, 1) + f32(1) + i32(collision)

    def tri_shape(self, name, verts, tris, shader, vertex_desc, alpha=-1, translation=(0, 0, 0), color=None):
        """A BSTriShape with its bounding sphere."""
        vd = b"".join(v.encode(color) for v in verts)
        td = b"".join(struct.pack('<3H', *t) for t in tris)
        P = np.array([[v.pos.x, v.pos.y, v.pos.z] for v in verts])
        c = (P.min(0) + P.max(0)) / 2
        radius = float(np.sqrt(((P - c) ** 2).sum(1)).max())
        data = (self.object_net(name) + self.av_object(self.SHAPE_FLAGS, translation=translation)
                + f32(c[0], c[1], c[2], radius) + i32(-1) + i32(shader) + i32(alpha)
                + struct.pack('<Q', vertex_desc) + struct.pack('<HH', len(tris), len(verts))
                + u32(len(vd) + len(td)) + vd + td + u32(0))
        return self.add("BSTriShape", data)

    def texture_set(self, paths):
        """A BSShaderTextureSet of 9 slots."""
        return self.add("BSShaderTextureSet", u32(len(paths)) + b"".join(u32(len(p)) + p.encode() for p in paths))

    def write(self, path, root=0):
        """Header, blocks and footer (one root)."""
        kinds = []
        for kind, _ in self.blocks:
            if kind not in kinds:
                kinds.append(kind)

        def short_string(s):
            b = s.encode() + b"\0"
            return bytes([len(b)]) + b
        hdr = b"Gamebryo File Format, Version 20.2.0.7\n" + u32(0x14020007) + b"\x01" + u32(12, len(self.blocks))
        hdr += u32(100) + short_string("Raven") + short_string("") + short_string("")
        hdr += struct.pack('<H', len(kinds)) + b"".join(u32(len(k)) + k.encode() for k in kinds)
        hdr += b"".join(struct.pack('<H', kinds.index(k)) for k, _ in self.blocks)
        hdr += b"".join(u32(len(b)) for _, b in self.blocks)
        hdr += u32(len(self.strings), max(len(s) for s in self.strings))
        hdr += b"".join(u32(len(s)) + s.encode() for s in self.strings) + u32(0)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(hdr + b"".join(b for _, b in self.blocks) + u32(1) + i32(root))
        print("wrote", path)


class Collision:
    """Convex hull collision of a small clutter bottle (Havok units = game units / HAVOK_SCALE)."""

    HAVOK_SCALE = 69.99124
    MATERIAL_BOTTLE_SMALL = 2025794648
    LAYER_CLUTTER = 4
    MASS = 5.0
    COLLISION_FLAGS = 129
    MERGE_DISTANCE = 1.0

    def __init__(self, mesh):
        self.hull_verts, self.planes = self.hull(mesh)

    @classmethod
    def hull(cls, mesh):
        """Hull vertices and outward planes. The first hull's vertices are merged and hulled again, which
        drops the near-duplicate planes the first pass leaves."""
        bm = bmesh.new()
        bm.from_mesh(mesh)
        r = bmesh.ops.convex_hull(bm, input=bm.verts[:], use_existing_faces=False)
        first = [v.co.copy() for v in {v for g in r["geom"] if isinstance(g, bmesh.types.BMFace) for v in g.verts}]
        bm.free()
        bm = bmesh.new()
        for p in first:
            bm.verts.new(p)
        bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=cls.MERGE_DISTANCE)
        r = bmesh.ops.convex_hull(bm, input=bm.verts[:], use_existing_faces=False)
        keep = [g for g in r["geom"] if isinstance(g, bmesh.types.BMFace)]
        for f in [f for f in bm.faces if f not in keep]:
            bm.faces.remove(f)
        for v in [v for v in bm.verts if not v.link_faces]:
            bm.verts.remove(v)
        center = sum((v.co for v in bm.verts), Vector()) / len(bm.verts)
        hk = cls.HAVOK_SCALE
        verts = sorted({(round(v.co.x / hk, 6), round(v.co.y / hk, 6), round(v.co.z / hk, 6)) for v in bm.verts})
        planes = {}
        for f in bm.faces:
            n = f.normal.normalized()
            c = f.verts[0].co
            if n.dot(c - center) < 0:
                n = -n
            planes[(round(n.x, 3), round(n.y, 3), round(n.z, 3))] = (n.x, n.y, n.z, -n.dot(c / hk))
        planes = sorted(planes.values())
        bm.free()
        worst = max(p[0]*x + p[1]*y + p[2]*z + p[3] for p in planes for x, y, z in verts)
        print("hull", len(verts), "verts", len(planes), "planes", "violation", worst)
        return verts, planes

    def rigid_body(self, shape):
        """bhkRigidBody (250 bytes): box inertia of the hull's bounds, clutter layer.

        Motion system, deactivator, solver deactivation and quality: 3, 1, 2, 4.
        """
        H = np.array(self.hull_verts)
        mn, mx = H.min(0), H.max(0)
        ctr = (mn + mx) / 2
        dim = mx - mn
        m = self.MASS
        ixx = m / 12 * (dim[1]**2 + dim[2]**2)
        iyy = m / 12 * (dim[0]**2 + dim[2]**2)
        izz = m / 12 * (dim[0]**2 + dim[1]**2)
        rb = (i32(shape) + u32(self.LAYER_CLUTTER) + b"\0"*4 + bytes([1, 0, 0, 0]) + u32(0, 0, 0x80000000)
              + bytes([1, 0]) + struct.pack('<H', 0xffff) + b"\0"*4 + u32(self.LAYER_CLUTTER) + b"\0"*4 + u32(0)
              + bytes([1, 0]) + struct.pack('<H', 0xffff)
              + f32(0, 0, 0, 0) + f32(0, 0, 0, 1) + f32(0, 0, 0, 0) + f32(0, 0, 0, 0)
              + f32(ixx, 0, 0, 0, 0, iyy, 0, 0, 0, 0, izz, 0) + f32(ctr[0], ctr[1], ctr[2], 0)
              + f32(m, 0.099609375, 0.0498046875, 1.0, 1.0, 0.5, 0.0, 0.4, 104.4, 31.57) + f32(0.05)
              + bytes([3, 1, 2, 4]) + bytes([0, 0, 3, 0]) + b"\0"*12 + u32(0) + struct.pack('<H', 0))
        assert len(rb) == 250
        return rb

    def add_to(self, nif, root):
        """Adds shape, body and collision object; returns the collision object."""
        shape = nif.add("bhkConvexVerticesShape",
                        u32(self.MATERIAL_BOTTLE_SMALL) + f32(0.01) + u32(0, 0, 0x80000000) + u32(0, 0, 0x80000000)
                        + u32(len(self.hull_verts)) + b"".join(f32(x, y, z, 0) for x, y, z in self.hull_verts)
                        + u32(len(self.planes)) + b"".join(f32(*p) for p in self.planes))
        body = nif.add("bhkRigidBody", self.rigid_body(shape))
        return nif.add("bhkCollisionObject", i32(root) + struct.pack('<H', self.COLLISION_FLAGS) + i32(body))


class Material:
    """BSLightingShaderProperty data for each mode.

    True PBR (Community Shaders TruePBR.cpp): Shader Flags 2 bit 23 (kMenuScreen) turns it on;
    Glossiness is the specular level, Specular Strength scales roughness, Lighting Effect 1 / 2 are
    subsurface opacity / displacement scale.
    """

    SLSF1 = 0x82000301
    SLSF2 = 0x8001
    PBR_FLAG = 0x800000

    @staticmethod
    def lighting(shader_type, flags1, flags2, texture_set, alpha, glossiness, spec_strength, effect1, effect2, tail=b""):
        """The property with no name, extra data or controller, UV offset 0 and scale 1, no emissive."""
        return (u32(shader_type) + i32(-1) + u32(0) + i32(-1) + u32(flags1, flags2) + f32(0, 0) + f32(1, 1)
                + i32(texture_set) + f32(0, 0, 0) + f32(1.0) + u32(3) + f32(alpha, 0.0, glossiness)
                + f32(1, 1, 1) + f32(spec_strength, effect1, effect2) + tail)

    @classmethod
    def bottle(cls, texture_set, pbr):
        """The baked bottle: default shader, or True PBR."""
        if pbr:
            return cls.lighting(0, cls.SLSF1, cls.SLSF2 | cls.PBR_FLAG, texture_set, 1.0, 0.04, 1.0, 0.0, 0.0)
        return cls.lighting(0, cls.SLSF1, cls.SLSF2, texture_set, 1.0, 60.0, 1.5, 0.3, 2.0)

    @classmethod
    def glass(cls, texture_set):
        """Environment-mapped, alpha-blended glass, as on DBL's own poison bottle patch; the tail is the
        environment map scale."""
        return cls.lighting(1, 0x82400381, 0x8020, texture_set, 0.98, 93.0, 0.97, 0.3, 2.0, f32(1.06))


class GlassShell:
    """The DBL glass: a surface of revolution fitted to the baked glass faces, and its DBL profile.

    DBL draws a shape whose name is a profile in its profiles.d layers, with the profile's index
    count and 32-byte vertices; the profile's rings give the inner cavity as (height, radius) pairs
    along the shape's own Z axis, at most 16.
    """

    NAME = "DBL_SSE_Raven_ForgottenDeath"
    VISIBLE_Z = (1.0, 10.4)
    """Glass seen between the base and the wax cap."""
    ENDS_Z = (0.9, 11.6)
    """The shell's ends, hidden in the base and under the cap."""
    STEP = 0.25
    SEGMENTS = 32
    INSET = 0.02
    WALL = 0.22
    VERTEX_DESC = 0x3b00007650408
    """Position, UV, normal, tangent and vertex color: the 32-byte layout DBL draws."""
    WHITE = (255, 255, 255, 255)
    LIQUID_RGB = (0x6F, 0xD0, 0x8C)
    LIQUID_HEX = "#6FD08C"

    def __init__(self, glass_polys):
        self.centers = np.array([p.center[:] for p in glass_polys])
        self.cx, self.cy, self.radius_z, self.radius = self.fit()
        z0, z1 = self.ENDS_Z
        self.prof_z = np.concatenate([[z0], self.radius_z, [z1]])
        self.prof_r = np.concatenate([[self.radius[0]], self.radius, [self.radius[-1]]]) - self.INSET
        self.verts, self.tris = self.lathe()

    @staticmethod
    def circle(xy):
        """Least-squares circle (Kasa): center x, y and radius."""
        A = np.c_[2 * xy, np.ones(len(xy))]
        b = (xy ** 2).sum(1)
        c = np.linalg.lstsq(A, b, rcond=None)[0]
        return c[0], c[1], math.sqrt(c[2] + c[0]**2 + c[1]**2)

    def slice(self, z):
        """Glass face centers in the band around height z."""
        pts = self.centers
        return pts[(pts[:, 2] >= z - 0.25) & (pts[:, 2] < z + 0.5)]

    def fit(self):
        """Axis from the median of per-slice circle centers; radius per slice from the median distance
        to that axis, smoothed over 5 slices."""
        zs = np.arange(*self.VISIBLE_Z, self.STEP)
        fits = [self.circle(s[:, :2]) for s in map(self.slice, zs) if len(s) >= 12]
        cx = float(np.median([f[0] for f in fits]))
        cy = float(np.median([f[1] for f in fits]))
        rad = np.array([np.median(np.hypot(s[:, 0] - cx, s[:, 1] - cy)) for s in map(self.slice, zs)])
        rad = np.convolve(np.pad(rad, 2, mode="edge"), np.ones(5) / 5, mode="valid")
        print("glass axis", cx, cy, "radius", np.round(rad, 2))
        return cx, cy, zs, rad

    def ring(self, verts, z, r, dr_dz):
        """One ring of SEGMENTS + 1 vertices (the last repeats the first for the UV seam)."""
        z0, z1 = self.ENDS_Z
        n_r, n_z = 1.0, -dr_dz
        length = math.hypot(n_r, n_z)
        n_r /= length
        n_z /= length
        out = []
        for k in range(self.SEGMENTS + 1):
            a = 2 * math.pi * k / self.SEGMENTS
            ca, sa = math.cos(a), math.sin(a)
            n = Vector((n_r * ca, n_r * sa, n_z))
            t = Vector((-sa, ca, 0))
            out.append(len(verts))
            verts.append(Vertex(Vector((r * ca, r * sa, z)), n, (k / self.SEGMENTS, 1 - (z - z0) / (z1 - z0)), t, n.cross(t)))
        return out

    def lathe(self):
        """Side quads between rings, closed by a fan at each end."""
        verts, tris, rings = [], [], []
        pz, pr = self.prof_z, self.prof_r
        for i, (z, r) in enumerate(zip(pz, pr)):
            j0, j1 = max(0, i - 1), min(len(pz) - 1, i + 1)
            rings.append(self.ring(verts, z, r, (pr[j1] - pr[j0]) / (pz[j1] - pz[j0])))
        for a, b in zip(rings, rings[1:]):
            for k in range(self.SEGMENTS):
                tris += [(a[k], a[k + 1], b[k + 1]), (a[k], b[k + 1], b[k])]
        for ring, z, nz, bottom in ((rings[0], self.ENDS_Z[0], -1, True), (rings[-1], self.ENDS_Z[1], 1, False)):
            c = len(verts)
            verts.append(Vertex(Vector((0, 0, z)), Vector((0, 0, nz)), (0.5, 0.5), Vector((1, 0, 0)), Vector((0, nz, 0))))
            for k in range(self.SEGMENTS):
                tris.append((c, ring[k + 1], ring[k]) if bottom else (c, ring[k], ring[k + 1]))
        return verts, tris

    TEXTURES = "textures\\Raven\\ForgottenDeath\\"
    """The glass textures, the same for both patches: the glass never uses True PBR."""

    def add_to(self, nif):
        """Texture set, glass material, alpha blending and the shape."""
        tex = self.TEXTURES
        ts = nif.texture_set([tex + "fd_glass.dds", tex + "fd_glass_n.dds", "", "", "textures\\cubemaps\\ShinyGlass_e.dds",
                              tex + "fd_glass_m.dds", "", "", ""])
        shader = nif.add("BSLightingShaderProperty", Material.glass(ts))
        blend = nif.add("NiAlphaProperty", i32(-1) + u32(0) + i32(-1) + struct.pack('<HB', 0x00ED, 0))
        return nif.tri_shape(self.NAME, self.verts, self.tris, shader, self.VERTEX_DESC, alpha=blend,
                             translation=(self.cx, self.cy, 0), color=self.WHITE)

    def offset(self, point):
        """How far a point lies outside the shell, along the radius."""
        r = math.hypot(point[0] - self.cx, point[1] - self.cy)
        return r - float(np.interp(point[2], self.prof_z, self.prof_r))

    def covers(self, poly, flush=0.06):
        """True for a face the shell replaces: within the visible glass and no more than flush outside the
        shell (the dark streaks and rope undersides that the bake left on the glass)."""
        z0, z1 = self.VISIBLE_Z
        return z0 < poly.center.z < z1 and self.offset(poly.center) < flush

    def profile(self):
        """The DBL profile: 16 rings from just above the bottom to below the neck, inner radius one wall
        thickness inside the shell. liquid_opacity only counts with fixed_liquid_opacity on (DBL's
        ReadLiquidCoverage); without it the liquid falls back to a faint extinction-based tint."""
        z0, z1 = self.ENDS_Z
        rings = [[round(float(z), 4), round(float(max(0.3, np.interp(z, self.prof_z, self.prof_r) - self.WALL)), 4)]
                 for z in np.linspace(z0 + 0.15, z1 - 0.6, 16)]
        linear = [round((c / 255) ** 2.2, 4) for c in self.LIQUID_RGB]
        return [{"name": self.NAME, "rings": rings, "indices": len(self.tris) * 3, "hex": self.LIQUID_HEX, "color": linear,
                 "liquid_opacity": 0.6, "fixed_liquid_opacity": True, "glass_opacity": 0.28, "fill": 0.85,
                 "agitation": 0.35, "carbonation": 0, "viscosity": 4, "extinction": 0.45, "muddiness": 0.15,
                 "neutral_glass_tint": True}]

    def write_profile(self, out):
        """Writes the profile layer where DBL reads profiles.d."""
        path = os.path.join(out, "SKSE", "Plugins", "DynamicBottleLiquidsSE", "profiles.d", "50-Raven-ForgottenDeath.json")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        json.dump(self.profile(), open(path, "w"), indent=2)
        print("wrote", path)


class Dds:
    """BC7 DDS files with a DX10 header and a full mip chain."""

    SRGB = 99
    LINEAR = 98

    @staticmethod
    def write(path, img, srgb, normal=False):
        """Compresses img (renormalizing each mip of a normal map) and writes it."""
        img = img.convert("RGBA")
        w, h = img.size
        mips = []
        cur = img
        while True:
            a = np.asarray(cur, np.uint8)
            if normal:
                v = a[..., :3].astype(np.float32) / 127.5 - 1
                v /= np.linalg.norm(v, axis=2, keepdims=True) + 1e-6
                a = a.copy()
                a[..., :3] = np.clip((v + 1) * 127.5, 0, 255).astype(np.uint8)
            pw, ph = max(4, (a.shape[1] + 3) // 4 * 4), max(4, (a.shape[0] + 3) // 4 * 4)
            if (pw, ph) != (a.shape[1], a.shape[0]):
                a = np.pad(a, ((0, ph - a.shape[0]), (0, pw - a.shape[1]), (0, 0)), mode='edge')
            mips.append(etcpak.compress_bc7(np.ascontiguousarray(a).tobytes(), pw, ph))
            if cur.size == (1, 1):
                break
            cur = cur.resize((max(1, cur.size[0] // 2), max(1, cur.size[1] // 2)), Image.LANCZOS)
        head = b"DDS " + u32(124, 0x1 | 0x2 | 0x4 | 0x1000 | 0x20000 | 0x80000, h, w, len(mips[0]), 0, len(mips))
        head += u32(*([0] * 11)) + u32(32, 0x4) + b"DX10" + u32(0, 0, 0, 0, 0) + u32(0x1000 | 0x8 | 0x400000, 0, 0, 0, 0)
        head += u32(Dds.SRGB if srgb else Dds.LINEAR, 3, 0, 1, 0)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(head + b"".join(mips))
        print("dds", path, os.path.getsize(path))


class Exporter:
    """Reads the low-poly bottle and writes one mode's files."""

    MODES = ("pbr", "vanilla", "dbl", "dbl-pbr")

    def __init__(self, work, out, mode):
        self.work, self.out, self.mode = work, out, mode
        self.pbr = mode in ("pbr", "dbl-pbr")
        self.dbl = mode in ("dbl", "dbl-pbr")
        self.tex = "textures\\pbr\\Raven\\ForgottenDeath\\" if self.pbr else "textures\\Raven\\ForgottenDeath\\"
        self.tex_dir = os.path.join(out, "textures", *(["pbr"] if self.pbr else []), "Raven", "ForgottenDeath")
        bpy.ops.wm.open_mainfile(filepath=os.path.join(work, "fd_pbr_low.blend"))
        self.mesh = bpy.data.objects["FD"].data
        self.mesh.calc_tangents(uvmap="UV")
        self.uvs = self.mesh.uv_layers["UV"].data

    def face_color(self, bake, poly):
        """Baked color at the face's UV center."""
        h, w, _ = bake.shape
        u = np.mean([self.uvs[li].uv[:] for li in poly.loop_indices], 0)
        return bake[min(h - 1, int((1 - u[1]) * h)), min(w - 1, int(u[0] * w))]

    def glass_faces(self):
        """Faces of the baked glass: green in the color bake."""
        bake = np.asarray(Image.open(os.path.join(self.work, "bake_color.png")).convert("RGB")).astype(int)
        return {p.index for p in self.mesh.polygons if (lambda c: c[1] > c[0] + 25 and c[1] > 60)(self.face_color(bake, p))}

    def cut_faces(self, shell, glass, min_island=12):
        """Faces the glass shell replaces: the green ones, those lying on the shell, and any piece left
        with fewer than min_island faces (shards around the ropes)."""
        cut = set(glass) | {p.index for p in self.mesh.polygons if shell.covers(p)}
        bm = bmesh.new()
        bm.from_mesh(self.mesh)
        bm.faces.ensure_lookup_table()
        seen = set(cut)
        for f in bm.faces:
            if f.index in seen:
                continue
            island, todo = [], [f]
            seen.add(f.index)
            while todo:
                g = todo.pop()
                island.append(g.index)
                for e in g.edges:
                    for h in e.link_faces:
                        if h.index not in seen:
                            seen.add(h.index)
                            todo.append(h)
            if len(island) < min_island:
                cut.update(island)
        bm.free()
        print("cut faces", len(cut), "of", len(self.mesh.polygons))
        return cut

    def bottle_geometry(self, skip=frozenset()):
        """Vertices split on UV and normal seams, and triangles, from Blender's loops."""
        me = self.mesh
        verts, tris, index = [], [], {}
        for p in me.polygons:
            if p.index in skip:
                continue
            ids = []
            for li in p.loop_indices:
                loop = me.loops[li]
                co = me.vertices[loop.vertex_index].co
                u = self.uvs[li].uv
                n = loop.normal
                t = loop.tangent
                key = (loop.vertex_index, round(u.x, 5), round(u.y, 5), round(n.x, 3), round(n.y, 3), round(n.z, 3))
                if key not in index:
                    index[key] = len(verts)
                    verts.append(Vertex(co.copy(), n.copy(), (u.x, 1 - u.y), t.copy(), loop.bitangent_sign * n.cross(t)))
                ids.append(index[key])
            tris.append(ids)
        print("verts", len(verts), "tris", len(tris))
        return verts, tris

    def prepare(self):
        """Bottle geometry, and in the DBL modes the glass shell and the faces it replaces."""
        self.shell = None
        cut = set()
        if self.dbl:
            glass = self.glass_faces()
            self.shell = GlassShell([self.mesh.polygons[i] for i in glass])
            cut = self.cut_faces(self.shell, glass)
        self.verts, self.tris = self.bottle_geometry(cut)

    def add_shapes(self, nif):
        """The bottle shape, plus the DBL glass in the DBL modes; returns their block indices."""
        t = self.tex
        paths = [t + "fd.dds", t + "fd_n.dds", "", "", "", t + "fd_rmaos.dds" if self.pbr else "", "", "", ""]
        ts = nif.texture_set(paths)
        shader = nif.add("BSLightingShaderProperty", Material.bottle(ts, self.pbr))
        desc = 7 | (4 << 8) | (5 << 16) | (6 << 20) | ((0x1 | 0x2 | 0x8 | 0x10) << 44)
        kids = [nif.tri_shape("Bottle", self.verts, self.tris, shader, desc)]
        if self.shell:
            kids.append(self.shell.add_to(nif))
        return kids

    def write_nif(self):
        """The world and inventory model: root with inventory marker, BSX flags and collision, and the shapes."""
        nif = NifFile()
        nif.blocks.append(("BSFadeNode", b""))
        root = 0
        inv = nif.add("BSInvMarker", i32(nif.string("INV")) + struct.pack('<HHH', 0, 0, 4712) + f32(1.0))
        bsx = nif.add("BSXFlags", i32(nif.string("BSX")) + u32(194))
        coll = Collision(self.mesh).add_to(nif, root)
        kids = self.add_shapes(nif)
        nif.blocks[root] = ("BSFadeNode", nif.object_net("ForgottenDeath", (inv, bsx)) + nif.av_object(NifFile.ROOT_FLAGS, coll)
                            + u32(len(kids)) + b"".join(i32(k) for k in kids) + u32(0))
        nif.write(os.path.join(self.out, "meshes", "Raven", "ForgottenDeath.nif"))
        if self.shell:
            self.shell.write_profile(self.out)

    ANIM_OBJECT_PATHS = (("AnimObjects", "ForgottenDeath.nif"), ("AnimObjects", "Raven", "ForgottenDeath.nif"))
    """Where Ultimate Animated Potions NG may look for the hand-held copy: its page says an anim object is named
    exactly like the item's model and placed in meshes\\animobjects. Both the file name alone and the model's
    folder are covered."""

    def write_anim_object(self):
        """The copy held in the hand while drinking, laid out like Ultimate Animated Potions NG's own anim objects:
        a "Scene Root" node with Prn = AnimObjectR and the same shapes, no collision."""
        nif = NifFile()
        nif.blocks.append(("BSFadeNode", b""))
        prn = nif.add("NiStringExtraData", i32(nif.string("Prn")) + i32(nif.string("AnimObjectR")))
        kids = self.add_shapes(nif)
        nif.blocks[0] = ("BSFadeNode", nif.object_net("Scene Root", (prn,)) + nif.av_object(NifFile.ROOT_FLAGS)
                         + u32(len(kids)) + b"".join(i32(k) for k in kids) + u32(0))
        for parts in self.ANIM_OBJECT_PATHS:
            nif.write(os.path.join(self.out, "meshes", *parts))

    def load(self, name, size, mode="RGBA"):
        """A bake resized to the texture size."""
        return Image.open(os.path.join(self.work, name)).convert(mode).resize((size, size), Image.LANCZOS)

    @staticmethod
    def greenish(rgb):
        """The glass test of glass_faces, per texel."""
        return (rgb[..., 1] > rgb[..., 0] + 25) & (rgb[..., 1] > 60)

    def uv_mask(self, faces, size):
        """Texels covered by the given faces in UV space."""
        img = Image.new("L", (size, size), 0)
        draw = ImageDraw.Draw(img)
        for p in faces:
            draw.polygon([(self.uvs[li].uv.x * size, (1 - self.uvs[li].uv.y) * size) for li in p.loop_indices], fill=255)
        return np.asarray(img) > 0

    @staticmethod
    def grow(mask, steps):
        """mask widened by steps texels (4-neighbour)."""
        out = mask.copy()
        for _ in range(steps):
            out[1:] |= out[:-1].copy(); out[:-1] |= out[1:].copy()
            out[:, 1:] |= out[:, :-1].copy(); out[:, :-1] |= out[:, 1:].copy()
        return out

    def color_without_glass_bleed(self, size):
        """The color bake with the green the bake caught from the glass taken off everything that is not glass
        (rope and bead edges, the cap's rim), refilled from the nearest texels of the same part. Glass faces
        keep their green, so the same texture serves the model with and without the DBL patch."""
        img = np.asarray(Image.open(os.path.join(self.work, "bake_color.png")).convert("RGBA")).astype(np.float32)
        res = img.shape[0]
        glass = self.glass_faces()
        glass_uv = self.uv_mask([p for p in self.mesh.polygons if p.index in glass], res)
        solid_uv = self.uv_mask([p for p in self.mesh.polygons if p.index not in glass], res)
        region = self.grow(solid_uv, max(2, res // 512)) & ~glass_uv
        bad = region & self.greenish(img)
        good = region & ~bad
        print("glass bleed texels", int(bad.sum()))
        for _ in range(res // 16):
            if not bad.any():
                break
            total = np.zeros_like(img)
            count = np.zeros(bad.shape, np.float32)
            for axis, shift in ((0, 1), (0, -1), (1, 1), (1, -1)):
                g = np.roll(good, shift, axis)
                total += np.roll(img, shift, axis) * g[..., None]
                count += g
            fill = bad & (count > 0)
            img[fill] = total[fill] / count[fill][:, None]
            good |= fill
            bad &= ~fill
        return Image.fromarray(img.clip(0, 255).astype(np.uint8)).resize((size, size), Image.LANCZOS)

    def write_textures(self):
        """The bottle maps (pbr, vanilla) or the small glass maps (dbl)."""
        td = self.tex_dir
        if self.dbl:
            td = os.path.join(self.out, "textures", "Raven", "ForgottenDeath")
            solid = lambda c: Image.new("RGBA", (64, 64), c)
            Dds.write(os.path.join(td, "fd_glass.dds"), solid((150, 190, 165, 70)), False)
            Dds.write(os.path.join(td, "fd_glass_n.dds"), solid((128, 128, 255, 230)), False, normal=True)
            Dds.write(os.path.join(td, "fd_glass_m.dds"), solid((170, 170, 170, 255)), False)
            return
        size = 4096 if self.pbr else 2048
        nrm = np.asarray(self.load("bake_normal.png", size)).copy()
        nrm[..., 1] = 255 - nrm[..., 1]
        rough = np.asarray(self.load("bake_rough.png", size, "L"))
        metal = np.asarray(self.load("bake_metal.png", size, "L"))
        if self.pbr:
            Dds.write(os.path.join(td, "fd.dds"), self.color_without_glass_bleed(size), True)
            Dds.write(os.path.join(td, "fd_n.dds"), Image.fromarray(nrm), False, normal=True)
            full = np.full_like(rough, 255)
            Dds.write(os.path.join(td, "fd_rmaos.dds"), Image.fromarray(np.stack([rough, metal, full, full], 2)), False)
        else:
            Dds.write(os.path.join(td, "fd.dds"), self.color_without_glass_bleed(size), False)
            nrm[..., 3] = np.clip((1 - rough / 255.0) ** 1.5 * 255, 0, 255).astype(np.uint8)
            Dds.write(os.path.join(td, "fd_n.dds"), Image.fromarray(nrm), False, normal=True)


if __name__ == "__main__":
    mode = sys.argv[-1] if sys.argv[-1] in Exporter.MODES else "pbr"
    work, out = [a for a in sys.argv[sys.argv.index("--") + 1:] if a not in Exporter.MODES][:2]
    exporter = Exporter(work, out, mode)
    exporter.prepare()
    exporter.write_nif()
    exporter.write_anim_object()
    exporter.write_textures()
