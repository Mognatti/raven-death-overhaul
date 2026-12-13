"""Takes one bottle from the AI GLB, decimates it, and writes a Community Shaders True PBR NIF plus BC7 DDS textures.
Run with bpy: python pbr_build.py -- <glb> <work dir>/out <target tris>
Writes fd_pbr_low.blend and the baked PNGs to <work dir>; BAKE_RES (default 4096) and BAKE_SAMPLES set the bake.
Then pbr_export.py -- <work dir> <data out dir> writes the NIF and BC7 DDS files."""
import bpy,bmesh,json,struct,math,os,sys,numpy as np
from mathutils import Vector
GLB,OUT,TARGET=sys.argv[-3],sys.argv[-2],int(sys.argv[-1])
d=open(GLB,'rb').read()
L,=struct.unpack_from('<I',d,12);j=json.loads(d[20:20+L]);o=20+L;BL,=struct.unpack_from('<I',d,o);bin_=memoryview(d)[o+8:o+8+BL]
def acc(i):
    a=j['accessors'][i];bv=j['bufferViews'][a['bufferView']];n={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]
    dt={5126:np.float32,5125:np.uint32,5123:np.uint16}[a['componentType']];off=bv.get('byteOffset',0)+a.get('byteOffset',0)
    r=np.frombuffer(bin_,dt,a['count']*n,off);return r.reshape(-1,n) if n>1 else r
p=j['meshes'][0]['primitives'][0]
pos=acc(p['attributes']['POSITION']).astype(np.float64);uv=acc(p['attributes']['TEXCOORD_0']).astype(np.float32);idx=acc(p['indices']).reshape(-1,3).astype(np.int64)
# the file holds two copies side by side: keep the one at negative X
keep=(pos[idx][:,:,0]<0).all(1);idx=idx[keep]
used=np.unique(idx);remap=-np.ones(len(pos),np.int64);remap[used]=np.arange(len(used));pos=pos[used];uv=uv[used];idx=remap[idx]
# glTF is Y-up; the node turns it +90 deg about X, which makes glTF Z the height
q=j['nodes'][0].get('rotation')
from mathutils import Quaternion,Matrix
R=Quaternion((q[3],q[0],q[1],q[2])).to_matrix() if q else Matrix.Identity(3)
Yup2Zup=Matrix(((1,0,0),(0,0,-1),(0,1,0)))
M=np.array(Yup2Zup@R)
P=pos@M.T
P[:,0]-=(P[:,0].min()+P[:,0].max())/2;P[:,1]-=(P[:,1].min()+P[:,1].max())/2;P[:,2]-=P[:,2].min()
P*=14.0/P[:,2].max()
print("bottle tris",len(idx),"size",P.max(0)-P.min(0))
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
me=bpy.data.meshes.new("FD");me.vertices.add(len(P));me.vertices.foreach_set("co",P.ravel().astype(np.float32))
me.loops.add(idx.size);me.loops.foreach_set("vertex_index",idx.ravel().astype(np.int32))
me.polygons.add(len(idx));me.polygons.foreach_set("loop_start",np.arange(0,idx.size,3,dtype=np.int32));me.polygons.foreach_set("loop_total",np.full(len(idx),3,np.int32))
me.update();ul=me.uv_layers.new();u=uv[idx.ravel()].copy();u[:,1]=1-u[:,1];ul.data.foreach_set("uv",u.ravel())
ob=bpy.data.objects.new("FD",me);sc.collection.objects.link(ob);bpy.context.view_layer.objects.active=ob
for poly in me.polygons: poly.use_smooth=True
# high-poly copy keeps the AI UVs and textures; the low-poly gets fresh UVs and baked maps
high=ob.copy();high.data=me.copy();high.name="High";sc.collection.objects.link(high)
IMG=os.path.join(OUT,"..","glb_images");os.makedirs(IMG,exist_ok=True)
for k,im_ in enumerate(j["images"]):
    bv_=j["bufferViews"][im_["bufferView"]];open(os.path.join(IMG,f"{k}.png"),"wb").write(bytes(bin_[bv_.get("byteOffset",0):bv_.get("byteOffset",0)+bv_["byteLength"]]))
src=lambda t:os.path.join(IMG,f"{j['textures'][t['index']]['source']}.png")
mt=j['materials'][0]
hm=bpy.data.materials.new("High");hm.use_nodes=True;nt=hm.node_tree;bsdf=nt.nodes["Principled BSDF"]
def img(t,color=True):
    n=nt.nodes.new("ShaderNodeTexImage");n.image=bpy.data.images.load(src(t),check_existing=True)
    if not color: n.image.colorspace_settings.name='Non-Color'
    return n
tc=img(mt['pbrMetallicRoughness']['baseColorTexture']);nt.links.new(tc.outputs[0],bsdf.inputs["Base Color"])
tr=img(mt['pbrMetallicRoughness']['metallicRoughnessTexture'],False);sp=nt.nodes.new("ShaderNodeSeparateColor");nt.links.new(tr.outputs[0],sp.inputs[0])
nt.links.new(sp.outputs[1],bsdf.inputs["Roughness"]);nt.links.new(sp.outputs[2],bsdf.inputs["Metallic"])
tn=img(mt['normalTexture'],False);nm=nt.nodes.new("ShaderNodeNormalMap");nt.links.new(tn.outputs[0],nm.inputs[1]);nt.links.new(nm.outputs[0],bsdf.inputs["Normal"])
emit=nt.nodes.new("ShaderNodeEmission");out=nt.nodes["Material Output"]
high.data.materials.clear();high.data.materials.append(hm)
# voxel remesh first: a single watertight outer skin, so no inner shell (liquid, glass back) pokes through after decimating
rm=ob.modifiers.new("R","REMESH");rm.mode='VOXEL';rm.voxel_size=float(os.environ.get("VOXEL","0.045"));rm.use_smooth_shade=True
dg=bpy.context.evaluated_depsgraph_get();ev=ob.evaluated_get(dg);skin=bpy.data.meshes.new_from_object(ev);ob.modifiers.clear();ob.data=skin
print("remesh faces",len(skin.polygons))
dm=ob.modifiers.new("D","DECIMATE");dm.ratio=TARGET/sum(len(p_.vertices)-2 for p_ in skin.polygons);dm.use_collapse_triangulate=True
dg=bpy.context.evaluated_depsgraph_get();ev=ob.evaluated_get(dg);low=bpy.data.meshes.new_from_object(ev)
ob.modifiers.clear();ob.data=low
bm=bmesh.new();bm.from_mesh(low);bmesh.ops.triangulate(bm,faces=bm.faces[:]);bm.to_mesh(low);bm.free()
for p_ in low.polygons: p_.use_smooth=True
print("low tris",len(low.polygons))
while low.uv_layers: low.uv_layers.remove(low.uv_layers[0])
low.uv_layers.new(name="UV")
bpy.ops.object.select_all(action='DESELECT');bpy.context.view_layer.objects.active=ob;ob.select_set(True)
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66),island_margin=0.004)
bpy.ops.object.mode_set(mode='OBJECT')
RES=int(os.environ.get("BAKE_RES","4096"))
lm=bpy.data.materials.new("Low");lm.use_nodes=True;ln=lm.node_tree;low.materials.clear();low.materials.append(lm)
bake_node=ln.nodes.new("ShaderNodeTexImage");ln.nodes.active=bake_node
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=int(os.environ.get("BAKE_SAMPLES","4"))
bk=sc.render.bake;bk.use_selected_to_active=True;bk.cage_extrusion=0.25;bk.max_ray_distance=0.6;bk.margin=8
high.select_set(True);ob.select_set(True);bpy.context.view_layer.objects.active=ob
def bake(name,type_,colorspace,**kw):
    im=bpy.data.images.new(name,RES,RES,alpha=False,float_buffer=False);im.colorspace_settings.name=colorspace;bake_node.image=im
    bpy.ops.object.bake(type=type_,**kw);im.filepath_raw=os.path.join(OUT,"..",name+".png");im.file_format='PNG';im.save();print("baked",name)
bake("bake_color","DIFFUSE","sRGB",pass_filter={'COLOR'})
bake("bake_rough","ROUGHNESS","Non-Color")
bake("bake_normal","NORMAL","Non-Color",normal_space='TANGENT')
# metallic: route it through emission for the bake
nt.links.new(sp.outputs[2],emit.inputs[0]);nt.links.new(emit.outputs[0],out.inputs[0])
bake("bake_metal","EMIT","Non-Color")
high.hide_render=True
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT,"..","fd_pbr_low.blend"))
