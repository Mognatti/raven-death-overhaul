"""Writes the Forgotten Death straight from the AI GLB, with its own UVs and textures: no remesh, no bake.

Run with bpy: python full_export.py -- <glb> <data out dir> <vanilla|pbr> [target tris]

Without target tris the whole mesh goes in (about 720 thousand triangles for one bottle). With it, the
mesh is first decimated in place (Blender's collapse decimate keeps the AI UVs), so the textures still fit.
A BSTriShape holds at most 65535 vertices and 65535 triangles, so the mesh is split into as many shapes as it needs.
Textures go to textures\\[pbr\\]Raven\\ForgottenDeath\\fd_hq*.dds, apart from the baked set.
"""
import os
import struct
import sys

import bpy
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pbr_build import Glb, BottleMesh  # noqa: E402
from pbr_export import NifFile, Collision, Material, Dds, i32, u32, f32  # noqa: E402


class SourceMesh:
    """One bottle from the GLB as numpy arrays, optionally decimated in Blender first."""

    def __init__(self, glb, target_tris=0):
        bottle = BottleMesh(glb)
        self.pos, self.uv, self.idx = bottle.pos, bottle.uv.astype(np.float64), bottle.idx
        if target_tris and target_tris < len(self.idx):
            self.decimate(bottle, target_tris)
        print("mesh tris", len(self.idx), "verts", len(self.pos))

    def decimate(self, bottle, target_tris):
        """Collapse decimate in Blender, then read the result back, one vertex per distinct position and UV."""
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = bottle.to_blender("FD")
        mod = ob.modifiers.new("Decimate", "DECIMATE")
        mod.ratio = target_tris / len(self.idx)
        mod.use_collapse_triangulate = True
        me = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        me.calc_loop_triangles()
        tris = np.empty(len(me.loop_triangles) * 3, np.int64)
        me.loop_triangles.foreach_get("loops", tris)
        loop_vert = np.empty(len(me.loops), np.int64)
        me.loops.foreach_get("vertex_index", loop_vert)
        co = np.empty(len(me.vertices) * 3, np.float64)
        me.vertices.foreach_get("co", co)
        uv = np.empty(len(me.loops) * 2, np.float64)
        me.uv_layers[0].data.foreach_get("uv", uv)
        uv = uv.reshape(-1, 2)
        uv[:, 1] = 1 - uv[:, 1]
        key = np.column_stack([loop_vert, np.round(uv * 1e5)])
        unique, inverse = np.unique(key, axis=0, return_inverse=True)
        inverse = inverse.ravel()
        first = np.full(len(unique), -1, np.int64)
        first[inverse[::-1]] = np.arange(len(key))[::-1]
        self.pos = co.reshape(-1, 3)[loop_vert[first]]
        self.uv = uv[first]
        self.idx = inverse[tris].reshape(-1, 3)


class Frames:
    """Smooth normals (welded across UV seams) and tangents in the convention the baked exporter used:
    tangent along +U of Blender's flipped UVs, bitangent = sign * normal x tangent."""

    def __init__(self, pos, uv, idx):
        p0, p1, p2 = pos[idx[:, 0]], pos[idx[:, 1]], pos[idx[:, 2]]
        face_n = np.cross(p1 - p0, p2 - p0)
        weld = np.unique(np.round(pos * 1e4), axis=0, return_inverse=True)[1].ravel()
        acc = np.zeros((weld.max() + 1, 3))
        for k in range(3):
            np.add.at(acc, weld[idx[:, k]], face_n)
        n = acc[weld]
        self.normal = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)

        buv = uv.copy()
        buv[:, 1] = 1 - buv[:, 1]
        e1, e2 = p1 - p0, p2 - p0
        d1, d2 = buv[idx[:, 1]] - buv[idx[:, 0]], buv[idx[:, 2]] - buv[idx[:, 0]]
        r = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
        r = np.where(np.abs(r) < 1e-12, 1e-12, r)
        ft = (e1 * d2[:, 1:2] - e2 * d1[:, 1:2]) / r[:, None]
        fb = (e2 * d1[:, 0:1] - e1 * d2[:, 0:1]) / r[:, None]
        t = np.zeros_like(pos)
        b = np.zeros_like(pos)
        for k in range(3):
            np.add.at(t, idx[:, k], ft)
            np.add.at(b, idx[:, k], fb)
        nrm = self.normal
        t -= nrm * (nrm * t).sum(1, keepdims=True)
        t /= np.maximum(np.linalg.norm(t, axis=1, keepdims=True), 1e-12)
        sign = np.where((np.cross(nrm, t) * b).sum(1) < 0, -1.0, 1.0)
        self.tangent = t
        self.bitangent = sign[:, None] * np.cross(nrm, t)


class ShapeWriter:
    """Packs vertices the way pbr_export.Vertex does, but for whole arrays, and splits the mesh into
    BSTriShapes of at most 32767 vertices and triangles by default. Both counts are 16-bit in Skyrim SE, and a shape at the
    full 65535 froze the game when shown in the inventory, so the default keeps well under it."""

    MAX_VERTS = int(os.environ.get("MAX_VERTS", "32767"))
    MAX_TRIS = int(os.environ.get("MAX_TRIS", "32767"))
    DESC = 7 | (4 << 8) | (5 << 16) | (6 << 20) | ((0x1 | 0x2 | 0x8 | 0x10) << 44)

    def __init__(self, pos, uv, idx, frames):
        self.pos, self.uv, self.idx, self.frames = pos, uv, idx, frames

    @staticmethod
    def unorm8(x):
        """-1..1 as bytes."""
        return np.clip(np.round((x + 1) / 2 * 255), 0, 255).astype(np.uint8)

    def encode(self, verts):
        """28 bytes per vertex: position, bitangent x, half UV, normal + bitangent y, tangent + bitangent z."""
        f = self.frames
        n, t, b = f.normal[verts], f.tangent[verts], f.bitangent[verts]
        dt = np.dtype([("p", "<f4", 3), ("bx", "<f4"), ("uv", "<f2", 2), ("n", "u1", 4), ("t", "u1", 4)])
        out = np.zeros(len(verts), dt)
        out["p"] = self.pos[verts]
        out["bx"] = b[:, 0]
        out["uv"] = self.uv[verts]
        out["n"] = np.column_stack([self.unorm8(n), self.unorm8(b[:, 1])])
        out["t"] = np.column_stack([self.unorm8(t), self.unorm8(b[:, 2])])
        return out.tobytes()

    def chunks(self):
        """Triangle ranges, in file order, whose vertices fit in one shape."""
        start, seen = 0, set()
        for i, tri in enumerate(self.idx.tolist()):
            new = seen | set(tri)
            if len(new) > self.MAX_VERTS or i - start >= self.MAX_TRIS:
                yield start, i
                start, new = i, set(tri)
            seen = new
        yield start, len(self.idx)

    def add_to(self, nif, make_shader):
        """One BSTriShape per chunk, each with its own shader property from make_shader(); returns their block indices.
        Shapes never share a property block, as in the game's own meshes."""
        kids = []
        for k, (a, b) in enumerate(self.chunks()):
            tris = self.idx[a:b]
            verts, local = np.unique(tris, return_inverse=True)
            local = local.reshape(-1, 3).astype("<u2")
            vd, td = self.encode(verts), local.tobytes()
            P = self.pos[verts]
            c = (P.min(0) + P.max(0)) / 2
            radius = float(np.sqrt(((P - c) ** 2).sum(1)).max())
            shader = make_shader()
            data = (nif.object_net(f"Bottle{k:02d}") + nif.av_object(NifFile.SHAPE_FLAGS)
                    + f32(*c, radius) + i32(-1) + i32(shader) + i32(-1)
                    + struct.pack('<Q', self.DESC) + struct.pack('<HH', len(tris), len(verts))
                    + u32(len(vd) + len(td)) + vd + td + u32(0))
            kids.append(nif.add("BSTriShape", data))
            print(f"shape {k}: {len(tris)} tris, {len(verts)} verts")
        return kids


class FullExporter:
    """GLB to NIF and DDS for one shader mode."""

    def __init__(self, glb_path, out, mode, target_tris):
        self.glb = Glb(glb_path)
        self.out, self.pbr = out, mode == "pbr"
        self.mesh = SourceMesh(self.glb, target_tris)
        self.tex = "textures\\pbr\\Raven\\ForgottenDeath\\" if self.pbr else "textures\\Raven\\ForgottenDeath\\"
        self.tex_dir = os.path.join(out, "textures", *(["pbr"] if self.pbr else []), "Raven", "ForgottenDeath")

    def collision(self, nif, root):
        """The convex hull collision of the baked exporter, from a bpy mesh made of a sample of the vertices."""
        me = bpy.data.meshes.new("Hull")
        step = max(1, len(self.mesh.pos) // 20000)
        pts = self.mesh.pos[::step].astype(np.float32)
        me.vertices.add(len(pts))
        me.vertices.foreach_set("co", pts.ravel())
        return Collision(me).add_to(nif, root)

    def write_nif(self):
        """World/inventory model and the hand-held copy for Ultimate Animated Potions NG."""
        m = self.mesh
        writer = ShapeWriter(m.pos, m.uv, m.idx, Frames(m.pos, m.uv, m.idx))
        for anim in (False, True):
            nif = NifFile()
            nif.blocks.append(("BSFadeNode", b""))
            t = self.tex

            def shader(nif=nif):
                ts = nif.texture_set([t + "fd_hq.dds", t + "fd_hq_n.dds", "", "", "", t + "fd_hq_rmaos.dds" if self.pbr else "", "", "", ""])
                return nif.add("BSLightingShaderProperty", self.material(ts))
            if anim:
                prn = nif.add("NiStringExtraData", i32(nif.string("Prn")) + i32(nif.string("AnimObjectR")))
                kids = writer.add_to(nif, shader)
                nif.blocks[0] = ("BSFadeNode", nif.object_net("Scene Root", (prn,)) + nif.av_object(NifFile.ROOT_FLAGS)
                                 + u32(len(kids)) + b"".join(i32(k) for k in kids) + u32(0))
                for parts in (("AnimObjects", "ForgottenDeath.nif"), ("AnimObjects", "Raven", "ForgottenDeath.nif")):
                    nif.write(os.path.join(self.out, "meshes", *parts))
            else:
                inv = nif.add("BSInvMarker", i32(nif.string("INV")) + struct.pack('<HHH', 0, 0, 4712) + f32(1.0))
                bsx = nif.add("BSXFlags", i32(nif.string("BSX")) + u32(194))
                coll = self.collision(nif, 0)
                kids = writer.add_to(nif, shader)
                nif.blocks[0] = ("BSFadeNode", nif.object_net("ForgottenDeath", (inv, bsx)) + nif.av_object(NifFile.ROOT_FLAGS, coll)
                                 + u32(len(kids)) + b"".join(i32(k) for k in kids) + u32(0))
                nif.write(os.path.join(self.out, "meshes", "Raven", "ForgottenDeath.nif"))

    DOUBLE_SIDED = 0x10 if os.environ.get("DOUBLE_SIDED", "1") == "1" else 0
    """Shader Flags 2 bit 4: the GLB material is double sided, and AI meshes have open or one-sided parts."""

    def material(self, ts):
        """The baked exporter's material, drawn on both sides."""
        if self.pbr:
            return Material.lighting(0, Material.SLSF1, Material.SLSF2 | Material.PBR_FLAG | self.DOUBLE_SIDED, ts, 1.0, 0.04, 1.0, 0.0, 0.0)
        return Material.lighting(0, Material.SLSF1, Material.SLSF2 | self.DOUBLE_SIDED, ts, 1.0, 60.0, 1.5, 0.3, 2.0)

    def image(self, which):
        """One of the GLB's maps, by material slot."""
        mt = self.glb.json["materials"][0]
        info = mt["normalTexture"] if which == "normal" else mt["pbrMetallicRoughness"][which]
        path = self.glb.extract_images(os.path.join(self.out, "..", "glb_images"))(info)
        return Image.open(path)

    def write_textures(self):
        """The GLB maps as DDS: base color, normal (green flipped to DirectX), and RMAOS or the specular mask."""
        size = 4096 if self.pbr else 2048
        color = self.image("baseColorTexture").convert("RGBA").resize((size, size), Image.LANCZOS)
        nrm = np.asarray(self.image("normal").convert("RGBA").resize((size, size), Image.LANCZOS)).copy()
        nrm[..., 1] = 255 - nrm[..., 1]
        mr = np.asarray(self.image("metallicRoughnessTexture").convert("RGB").resize((size, size), Image.LANCZOS))
        rough, metal = mr[..., 1], mr[..., 2]
        td = self.tex_dir
        Dds.write(os.path.join(td, "fd_hq.dds"), color, self.pbr)
        if self.pbr:
            Dds.write(os.path.join(td, "fd_hq_n.dds"), Image.fromarray(nrm), False, normal=True)
            full = np.full_like(rough, 255)
            Dds.write(os.path.join(td, "fd_hq_rmaos.dds"), Image.fromarray(np.stack([rough, metal, full, full], 2)), False)
        else:
            nrm[..., 3] = np.clip((1 - rough / 255.0) ** 1.5 * 255, 0, 255).astype(np.uint8)
            Dds.write(os.path.join(td, "fd_hq_n.dds"), Image.fromarray(nrm), False, normal=True)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:]
    target = int(args[3]) if len(args) > 3 else 0
    exporter = FullExporter(args[0], args[1], args[2], target)
    exporter.write_nif()
    exporter.write_textures()
