"""Takes one bottle from the AI GLB, makes a low-poly version and bakes its maps.

Run with bpy: python pbr_build.py -- <glb> <work dir>/out <target tris>
Writes fd_pbr_low.blend and the baked PNGs to <work dir>; BAKE_RES (default 4096), BAKE_SAMPLES
(default 4) and VOXEL (default 0.045) tune it.
Then pbr_export.py -- <work dir> <data out dir> writes the NIF and BC7 DDS files.
"""
import json
import math
import os
import struct
import sys

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Quaternion


class Glb:
    """Reads the parts of a binary glTF that the bottle needs: one mesh, its images and material."""

    def __init__(self, path):
        d = open(path, 'rb').read()
        length, = struct.unpack_from('<I', d, 12)
        self.json = json.loads(d[20:20 + length])
        o = 20 + length
        bin_length, = struct.unpack_from('<I', d, o)
        self.bin = memoryview(d)[o + 8:o + 8 + bin_length]

    def accessor(self, i):
        """An accessor as a numpy array, one row per element."""
        a = self.json['accessors'][i]
        bv = self.json['bufferViews'][a['bufferView']]
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}[a['type']]
        dtype = {5126: np.float32, 5125: np.uint32, 5123: np.uint16}[a['componentType']]
        r = np.frombuffer(self.bin, dtype, a['count'] * n, bv.get('byteOffset', 0) + a.get('byteOffset', 0))
        return r.reshape(-1, n) if n > 1 else r

    def primitive(self):
        """Positions, UVs and triangles of the first primitive."""
        p = self.json['meshes'][0]['primitives'][0]
        pos = self.accessor(p['attributes']['POSITION']).astype(np.float64)
        uv = self.accessor(p['attributes']['TEXCOORD_0']).astype(np.float32)
        idx = self.accessor(p['indices']).reshape(-1, 3).astype(np.int64)
        return pos, uv, idx

    def node_rotation(self):
        """Rotation of the first node, identity if it has none."""
        q = self.json['nodes'][0].get('rotation')
        return Quaternion((q[3], q[0], q[1], q[2])).to_matrix() if q else Matrix.Identity(3)

    def extract_images(self, folder):
        """Writes the embedded images as <index>.png and returns a texture-info to path function."""
        os.makedirs(folder, exist_ok=True)
        for k, im in enumerate(self.json["images"]):
            bv = self.json["bufferViews"][im["bufferView"]]
            start = bv.get("byteOffset", 0)
            open(os.path.join(folder, f"{k}.png"), "wb").write(bytes(self.bin[start:start + bv["byteLength"]]))
        return lambda t: os.path.join(folder, f"{self.json['textures'][t['index']]['source']}.png")


class BottleMesh:
    """The bottle at negative X (the file holds two copies side by side), Z up, standing on Z = 0,
    HEIGHT game units tall."""

    HEIGHT = 14.0
    Y_UP_TO_Z_UP = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0)))

    def __init__(self, glb):
        pos, uv, idx = glb.primitive()
        idx = idx[(pos[idx][:, :, 0] < 0).all(1)]
        used = np.unique(idx)
        remap = -np.ones(len(pos), np.int64)
        remap[used] = np.arange(len(used))
        pos, self.uv, self.idx = pos[used], uv[used], remap[idx]
        P = pos @ np.array(self.Y_UP_TO_Z_UP @ glb.node_rotation()).T
        P[:, 0] -= (P[:, 0].min() + P[:, 0].max()) / 2
        P[:, 1] -= (P[:, 1].min() + P[:, 1].max()) / 2
        P[:, 2] -= P[:, 2].min()
        self.pos = P * self.HEIGHT / P[:, 2].max()
        print("bottle tris", len(self.idx), "size", self.pos.max(0) - self.pos.min(0))

    def to_blender(self, name):
        """A smooth-shaded object with the AI UVs, linked to the scene."""
        P, idx = self.pos, self.idx
        me = bpy.data.meshes.new(name)
        me.vertices.add(len(P))
        me.vertices.foreach_set("co", P.ravel().astype(np.float32))
        me.loops.add(idx.size)
        me.loops.foreach_set("vertex_index", idx.ravel().astype(np.int32))
        me.polygons.add(len(idx))
        me.polygons.foreach_set("loop_start", np.arange(0, idx.size, 3, dtype=np.int32))
        me.polygons.foreach_set("loop_total", np.full(len(idx), 3, np.int32))
        me.update()
        u = self.uv[idx.ravel()].copy()
        u[:, 1] = 1 - u[:, 1]
        me.uv_layers.new().data.foreach_set("uv", u.ravel())
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        for poly in me.polygons:
            poly.use_smooth = True
        return ob


class HighMaterial:
    """The AI model's PBR material on the high-poly copy, plus an emission node used to bake metallic."""

    def __init__(self, glb, image_path):
        mt = glb.json['materials'][0]
        self.material = bpy.data.materials.new("High")
        self.material.use_nodes = True
        nt = self.nodes = self.material.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        self.image_path = image_path
        color = self.image(mt['pbrMetallicRoughness']['baseColorTexture'])
        nt.links.new(color.outputs[0], bsdf.inputs["Base Color"])
        rm = self.image(mt['pbrMetallicRoughness']['metallicRoughnessTexture'], False)
        self.split = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(rm.outputs[0], self.split.inputs[0])
        nt.links.new(self.split.outputs[1], bsdf.inputs["Roughness"])
        nt.links.new(self.split.outputs[2], bsdf.inputs["Metallic"])
        normal = self.image(mt['normalTexture'], False)
        nmap = nt.nodes.new("ShaderNodeNormalMap")
        nt.links.new(normal.outputs[0], nmap.inputs[1])
        nt.links.new(nmap.outputs[0], bsdf.inputs["Normal"])
        self.emit = nt.nodes.new("ShaderNodeEmission")

    def image(self, texture, color=True):
        """An image texture node."""
        n = self.nodes.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(self.image_path(texture), check_existing=True)
        if not color:
            n.image.colorspace_settings.name = 'Non-Color'
        return n

    def route_metallic_to_emission(self):
        """Makes the surface emit its metallic value, so an EMIT bake records it."""
        nt = self.nodes
        nt.links.new(self.split.outputs[2], self.emit.inputs[0])
        nt.links.new(self.emit.outputs[0], nt.nodes["Material Output"].inputs[0])


class LowPoly:
    """Voxel remesh, decimate and unwrap.

    The voxel remesh comes first: it leaves one watertight outer skin, so no inner shell (liquid,
    glass back) pokes through after decimating.
    """

    def __init__(self, ob, target_tris, voxel):
        self.ob = ob
        skin = self.apply(ob, "REMESH", mode='VOXEL', voxel_size=voxel, use_smooth_shade=True)
        print("remesh faces", len(skin.polygons))
        ratio = target_tris / sum(len(p.vertices) - 2 for p in skin.polygons)
        low = self.apply(ob, "DECIMATE", ratio=ratio, use_collapse_triangulate=True)
        bm = bmesh.new()
        bm.from_mesh(low)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.to_mesh(low)
        bm.free()
        for p in low.polygons:
            p.use_smooth = True
        print("low tris", len(low.polygons))
        self.mesh = low
        self.unwrap()

    @staticmethod
    def apply(ob, kind, **settings):
        """Applies one modifier and makes its result the object's mesh."""
        mod = ob.modifiers.new(kind, kind)
        for key, value in settings.items():
            setattr(mod, key, value)
        ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = bpy.data.meshes.new_from_object(ev)
        ob.modifiers.clear()
        ob.data = mesh
        return mesh

    def unwrap(self):
        """Replaces the UVs with a smart projection named UV."""
        low = self.mesh
        while low.uv_layers:
            low.uv_layers.remove(low.uv_layers[0])
        low.uv_layers.new(name="UV")
        bpy.ops.object.select_all(action='DESELECT')
        bpy.context.view_layer.objects.active = self.ob
        self.ob.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.004)
        bpy.ops.object.mode_set(mode='OBJECT')


class Baker:
    """Cycles selected-to-active bakes from the high-poly copy onto the low-poly one."""

    CAGE = 0.25
    MAX_RAY = 0.6
    MARGIN = 8

    def __init__(self, low, high, folder, resolution, samples):
        self.folder, self.resolution = folder, resolution
        sc = bpy.context.scene
        material = bpy.data.materials.new("Low")
        material.use_nodes = True
        low.data.materials.clear()
        low.data.materials.append(material)
        self.target = material.node_tree.nodes.new("ShaderNodeTexImage")
        material.node_tree.nodes.active = self.target
        sc.render.engine = 'CYCLES'
        sc.cycles.device = 'CPU'
        sc.cycles.samples = samples
        bk = sc.render.bake
        bk.use_selected_to_active = True
        bk.cage_extrusion = self.CAGE
        bk.max_ray_distance = self.MAX_RAY
        bk.margin = self.MARGIN
        high.select_set(True)
        low.select_set(True)
        bpy.context.view_layer.objects.active = low

    def bake(self, name, kind, colorspace, **settings):
        """Bakes one map into <folder>/<name>.png."""
        im = bpy.data.images.new(name, self.resolution, self.resolution, alpha=False, float_buffer=False)
        im.colorspace_settings.name = colorspace
        self.target.image = im
        bpy.ops.object.bake(type=kind, **settings)
        im.filepath_raw = os.path.join(self.folder, name + ".png")
        im.file_format = 'PNG'
        im.save()
        print("baked", name)


class Build:
    """The whole pipeline, from GLB to fd_pbr_low.blend and its four bakes."""

    def __init__(self, glb_path, out, target_tris):
        self.glb = Glb(glb_path)
        self.work = os.path.join(out, "..")
        self.target_tris = target_tris

    def run(self):
        """Low-poly with fresh UVs and baked maps; the high-poly copy keeps the AI UVs and textures."""
        bpy.ops.wm.read_factory_settings(use_empty=True)
        sc = bpy.context.scene
        ob = BottleMesh(self.glb).to_blender("FD")
        bpy.context.view_layer.objects.active = ob
        high = ob.copy()
        high.data = ob.data.copy()
        high.name = "High"
        sc.collection.objects.link(high)
        material = HighMaterial(self.glb, self.glb.extract_images(os.path.join(self.work, "glb_images")))
        high.data.materials.clear()
        high.data.materials.append(material.material)
        LowPoly(ob, self.target_tris, float(os.environ.get("VOXEL", "0.045")))
        baker = Baker(ob, high, self.work, int(os.environ.get("BAKE_RES", "4096")), int(os.environ.get("BAKE_SAMPLES", "4")))
        baker.bake("bake_color", "DIFFUSE", "sRGB", pass_filter={'COLOR'})
        baker.bake("bake_rough", "ROUGHNESS", "Non-Color")
        baker.bake("bake_normal", "NORMAL", "Non-Color", normal_space='TANGENT')
        material.route_metallic_to_emission()
        baker.bake("bake_metal", "EMIT", "Non-Color")
        high.hide_render = True
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(self.work, "fd_pbr_low.blend"))


if __name__ == "__main__":
    Build(sys.argv[-3], sys.argv[-2], int(sys.argv[-1])).run()
