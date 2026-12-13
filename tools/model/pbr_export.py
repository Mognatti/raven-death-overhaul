"""Writes the baked low-poly bottle (fd_pbr_low.blend) as a NIF, and its maps as BC7 DDS.
Run with bpy: python pbr_export.py -- <work dir> <data out dir> [pbr|vanilla]
pbr: Community Shaders True PBR, 4K base color / normal / RMAOS under textures\\pbr.
vanilla: the default shader, 2K diffuse and a normal map with the specular mask in its alpha."""
import bpy,bmesh,math,struct,os,sys,numpy as np
from mathutils import Vector
from PIL import Image
import etcpak
MODE=sys.argv[-1] if sys.argv[-1] in ("pbr","vanilla") else "pbr"
args=[a for a in sys.argv[sys.argv.index("--")+1:] if a not in ("pbr","vanilla")]
WORK,OUT=args[0],args[1]
PBR=MODE=="pbr"
bpy.ops.wm.open_mainfile(filepath=os.path.join(WORK,"fd_pbr_low.blend"))
ob=bpy.data.objects["FD"];me=ob.data
me.calc_tangents(uvmap="UV")
uvl=me.uv_layers["UV"].data
V=[];T=[];idx={}
for p in me.polygons:
    ids=[]
    for li in p.loop_indices:
        l=me.loops[li];co=me.vertices[l.vertex_index].co;u=uvl[li].uv
        n=l.normal;t=l.tangent;b=l.bitangent_sign*n.cross(t)
        key=(l.vertex_index,round(u.x,5),round(u.y,5),round(n.x,3),round(n.y,3),round(n.z,3))
        if key not in idx: idx[key]=len(V);V.append((co.copy(),n.copy(),(u.x,1-u.y),t.copy(),b))
        ids.append(idx[key])
    T.append(ids)
print("verts",len(V),"tris",len(T))
TEX="textures\\pbr\\Raven\\ForgottenDeath\\" if PBR else "textures\\Raven\\ForgottenDeath\\"
strings=[];blocks=[]
def sidx(s):
    if s not in strings: strings.append(s)
    return strings.index(s)
def add(t,b): blocks.append((t,b));return len(blocks)-1
I=lambda *a: struct.pack('<'+'i'*len(a),*a);U=lambda *a: struct.pack('<'+'I'*len(a),*a);F=lambda *a: struct.pack('<'+'f'*len(a),*a)
def objnet(name,extra=()): return I(sidx(name))+U(len(extra))+b"".join(I(e) for e in extra)+I(-1)
def avobj(flags,coll=-1): return U(flags)+F(0,0,0)+F(1,0,0,0,1,0,0,0,1)+F(1)+I(coll)
blocks.append(("BSFadeNode",b""));root=0
inv=add("BSInvMarker",I(sidx("INV"))+struct.pack('<HHH',0,0,4712)+F(1.0))
bsx=add("BSXFlags",I(sidx("BSX"))+U(194))
HK=69.99124
bm=bmesh.new();bm.from_mesh(me)
r=bmesh.ops.convex_hull(bm,input=bm.verts[:],use_existing_faces=False)
hv0=[v.co.copy() for v in {v for g in r["geom"] if isinstance(g,bmesh.types.BMFace) for v in g.verts}];bm.free()
bm=bmesh.new()
for p_ in hv0: bm.verts.new(p_)
bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=1.0)
r=bmesh.ops.convex_hull(bm,input=bm.verts[:],use_existing_faces=False)
keep=[g for g in r["geom"] if isinstance(g,bmesh.types.BMFace)]
for f in [f for f in bm.faces if f not in keep]: bm.faces.remove(f)
for v in [v for v in bm.verts if not v.link_faces]: bm.verts.remove(v)
cen=sum((v.co for v in bm.verts),Vector())/len(bm.verts)
hv=sorted({(round(v.co.x/HK,6),round(v.co.y/HK,6),round(v.co.z/HK,6)) for v in bm.verts});planes={}
for f in bm.faces:
    n=f.normal.normalized();c=f.verts[0].co
    if n.dot(c-cen)<0:n=-n
    planes[(round(n.x,3),round(n.y,3),round(n.z,3))]=(n.x,n.y,n.z,-n.dot(c/HK))
pl=sorted(planes.values());bm.free()
print("hull",len(hv),"verts",len(pl),"planes","violation",max(p[0]*x+p[1]*y+p[2]*z+p[3] for p in pl for x,y,z in hv))
cvs=add("bhkConvexVerticesShape",U(2025794648)+F(0.01)+U(0,0,0x80000000)+U(0,0,0x80000000)+U(len(hv))+b"".join(F(x,y,z,0) for x,y,z in hv)+U(len(pl))+b"".join(F(*p) for p in pl))
H=np.array(hv);mn,mx=H.min(0),H.max(0);ctr=(mn+mx)/2;dim=mx-mn;mass=5.0
Ixx=mass/12*(dim[1]**2+dim[2]**2);Iyy=mass/12*(dim[0]**2+dim[2]**2);Izz=mass/12*(dim[0]**2+dim[1]**2)
rb=(I(cvs)+U(4)+b"\0"*4+bytes([1,0,0,0])+U(0,0,0x80000000)+bytes([1,0])+struct.pack('<H',0xffff)+b"\0"*4+U(4)+b"\0"*4+U(0)+bytes([1,0])+struct.pack('<H',0xffff)
    +F(0,0,0,0)+F(0,0,0,1)+F(0,0,0,0)+F(0,0,0,0)+F(Ixx,0,0,0,0,Iyy,0,0,0,0,Izz,0)+F(ctr[0],ctr[1],ctr[2],0)
    +F(mass,0.099609375,0.0498046875,1.0,1.0,0.5,0.0,0.4,104.4,31.57)+F(0.05)+bytes([3,1,2,4])+bytes([0,0,3,0])+b"\0"*12+U(0)+struct.pack('<H',0))
assert len(rb)==250
body=add("bhkRigidBody",rb);coll=add("bhkCollisionObject",I(root)+struct.pack('<H',129)+I(body))
paths=[TEX+"fd.dds",TEX+"fd_n.dds","","","",TEX+"fd_rmaos.dds","","",""] if PBR else [TEX+"fd.dds",TEX+"fd_n.dds","","","","","","",""]
ts=add("BSShaderTextureSet",U(len(paths))+b"".join(U(len(p))+p.encode() for p in paths))
# True PBR: Shader Flags 2 bit 23 (kMenuScreen); Glossiness = specular level, Specular Strength = roughness scale,
# Lighting Effect 1 / 2 = subsurface opacity / displacement scale (Community Shaders TruePBR.cpp)
PBR_F2=0x800000
if PBR:
    sh=add("BSLightingShaderProperty",U(0)+I(-1)+U(0)+I(-1)+U(0x82000301,0x8001|PBR_F2)+F(0,0)+F(1,1)+I(ts)+F(0,0,0)+F(1.0)+U(3)+F(1.0,0.0,0.04)+F(1,1,1)+F(1.0,0.0,0.0))
else:
    sh=add("BSLightingShaderProperty",U(0)+I(-1)+U(0)+I(-1)+U(0x82000301,0x8001)+F(0,0)+F(1,1)+I(ts)+F(0,0,0)+F(1.0)+U(3)+F(1.0,0.0,60.0)+F(1,1,1)+F(1.5,0.3,2.0))
def nb(x): return max(0,min(255,int(round((x+1)/2*255))))
vd=b""
for p,n,uv,t,b in V:
    vd+=F(p.x,p.y,p.z)+F(b.x)+np.float16(uv[0]).tobytes()+np.float16(uv[1]).tobytes()+bytes([nb(n.x),nb(n.y),nb(n.z),nb(b.y)])+bytes([nb(t.x),nb(t.y),nb(t.z),nb(b.z)])
tri=b"".join(struct.pack('<3H',*t) for t in T)
P=np.array([[p.x,p.y,p.z] for p,*_ in V]);c=(P.min(0)+P.max(0))/2;rr=float(np.sqrt(((P-c)**2).sum(1)).max())
desc=7|(4<<8)|(5<<16)|(6<<20)|((0x1|0x2|0x8|0x10)<<44)
shape=add("BSTriShape",objnet("Bottle")+avobj(0xe)+F(c[0],c[1],c[2],rr)+I(-1)+I(sh)+I(-1)+struct.pack('<Q',desc)+struct.pack('<HH',len(T),len(V))+U(len(vd)+len(tri))+vd+tri+U(0))
blocks[root]=("BSFadeNode",objnet("ForgottenDeath",(inv,bsx))+avobj(0x8000e,coll)+U(1)+I(shape)+U(0))
types=[]
for t,_ in blocks:
    if t not in types: types.append(t)
def ss(s): b=s.encode()+b"\0";return bytes([len(b)])+b
hdr=b"Gamebryo File Format, Version 20.2.0.7\n"+U(0x14020007)+b"\x01"+U(12,len(blocks))+U(100)+ss("Raven")+ss("")+ss("")
hdr+=struct.pack('<H',len(types))+b"".join(U(len(t))+t.encode() for t in types)+b"".join(struct.pack('<H',types.index(t)) for t,_ in blocks)+b"".join(U(len(b)) for _,b in blocks)
hdr+=U(len(strings),max(len(s) for s in strings))+b"".join(U(len(s))+s.encode() for s in strings)+U(0)
nif=os.path.join(OUT,"meshes","Raven","ForgottenDeath.nif");os.makedirs(os.path.dirname(nif),exist_ok=True)
open(nif,"wb").write(hdr+b"".join(b for _,b in blocks)+U(1)+I(root));print("wrote",nif)
def dds_bc7(path,img,srgb,normal=False):
    img=img.convert("RGBA");w,h=img.size;mips=[];cur=img
    while True:
        a=np.asarray(cur,np.uint8)
        if normal:
            v=a[...,:3].astype(np.float32)/127.5-1;v/=np.linalg.norm(v,axis=2,keepdims=True)+1e-6;a=a.copy();a[...,:3]=np.clip((v+1)*127.5,0,255).astype(np.uint8)
        pw,ph=max(4,(a.shape[1]+3)//4*4),max(4,(a.shape[0]+3)//4*4)
        if (pw,ph)!=(a.shape[1],a.shape[0]): a=np.pad(a,((0,ph-a.shape[0]),(0,pw-a.shape[1]),(0,0)),mode='edge')
        mips.append(etcpak.compress_bc7(np.ascontiguousarray(a).tobytes(),pw,ph))
        if cur.size==(1,1): break
        cur=cur.resize((max(1,cur.size[0]//2),max(1,cur.size[1]//2)),Image.LANCZOS)
    head=b"DDS "+U(124,0x1|0x2|0x4|0x1000|0x20000|0x80000,h,w,len(mips[0]),0,len(mips))+U(*([0]*11))+U(32,0x4)+b"DX10"+U(0,0,0,0,0)+U(0x1000|0x8|0x400000,0,0,0,0)
    head+=U(99 if srgb else 98,3,0,1,0)
    os.makedirs(os.path.dirname(path),exist_ok=True);open(path,"wb").write(head+b"".join(mips));print("dds",path,os.path.getsize(path))
TD=os.path.join(OUT,"textures","pbr","Raven","ForgottenDeath") if PBR else os.path.join(OUT,"textures","Raven","ForgottenDeath")
SIZE=4096 if PBR else 2048
ld=lambda n,m="RGBA":Image.open(os.path.join(WORK,n)).convert(m).resize((SIZE,SIZE),Image.LANCZOS)
nrm=np.asarray(ld("bake_normal.png")).copy();nrm[...,1]=255-nrm[...,1]  # OpenGL -> DirectX
r=np.asarray(ld("bake_rough.png","L"));m=np.asarray(ld("bake_metal.png","L"))
if PBR:
    dds_bc7(os.path.join(TD,"fd.dds"),ld("bake_color.png"),True)
    dds_bc7(os.path.join(TD,"fd_n.dds"),Image.fromarray(nrm),False,normal=True)
    rm=np.stack([r,m,np.full_like(r,255),np.full_like(r,255)],2)  # roughness, metallic, AO (none), specular (x specular level)
    dds_bc7(os.path.join(TD,"fd_rmaos.dds"),Image.fromarray(rm),False)
else:
    dds_bc7(os.path.join(TD,"fd.dds"),ld("bake_color.png"),False)
    nrm[...,3]=np.clip((1-r/255.0)**1.5*255,0,255).astype(np.uint8)  # specular mask: smooth parts shine
    dds_bc7(os.path.join(TD,"fd_n.dds"),Image.fromarray(nrm),False,normal=True)
