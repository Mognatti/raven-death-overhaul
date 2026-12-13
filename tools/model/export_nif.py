"""Exports the model from build_model.py to a Skyrim SE NIF (BSTriShape, convex collision) and uncompressed DDS textures.
Run with the bpy module: python export_nif.py -- <work dir> <textures out dir> <nif out path>"""
import bpy, bmesh, math, struct, os, sys
import numpy as np
from mathutils import Vector
OUT=sys.argv[-1]
bpy.ops.wm.open_mainfile(filepath=os.path.join(sys.argv[-3],"forgotten_death.blend"))
sc=bpy.context.scene
dg=bpy.context.evaluated_depsgraph_get()

ATLAS={"Bone":(0,0,512,256),"Tooth":(0,256,128,384),"Wax":(128,256,256,384),"Cord":(256,256,384,384),"CordM":(256,256,384,384),"Bead":(384,256,512,384),"Base":(0,384,128,512)}
GROUP={"SmokedGlass":"Glass","Liquid":"Liquid"}
parts={}   # group -> list of (pos, normal, uv) triangles
height=0
for ob in sc.objects:
    if ob.type not in ('MESH','CURVE') or ob.name=="Plane": continue
    ev=ob.evaluated_get(dg); me=ev.to_mesh()
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm,faces=bm.faces[:]); bm.to_mesh(me); bm.free()
    me.transform(ob.matrix_world)
    me.calc_normals_split() if hasattr(me,'calc_normals_split') else None
    mats=[m.name if m else "" for m in me.materials]
    loops=me.loops; verts=me.vertices
    cn=me.corner_normals if hasattr(me,'corner_normals') else None
    for p in me.polygons:
        mname=mats[p.material_index] if mats else ""
        g=GROUP.get(mname,"Opaque")
        tri=[]
        for li in p.loop_indices:
            v=verts[loops[li].vertex_index].co.copy()
            n=(cn[li].vector if cn is not None else (p.normal if not p.use_smooth else verts[loops[li].vertex_index].normal)).copy()
            tri.append((v,n,mname))
        parts.setdefault(g,[]).append(tri)
    ev.to_mesh_clear()

allz=[v[0].z for g in parts.values() for t in g for v in t]
zmin,zmax=min(allz),max(allz)
def uv_for(g,mname,v):
    if g=="Opaque":
        x0,y0,x1,y1=ATLAS.get(mname,(0,384,128,512))
        if mname=="Bone":
            a=(math.atan2(v.y,v.x)/(2*math.pi))%1.0; h=(v.z-zmin)/(zmax-zmin)
            u=x0+4+a*(x1-x0-8); w=y0+4+h*3.0%1.0*(y1-y0-8)
        else:
            u=(x0+x1)/2; w=(y0+y1)/2
        return (u/512, w/512)
    a=(math.atan2(v.y,v.x)/(2*math.pi))%1.0
    return (a,(zmax-v.z)/(zmax-zmin))

def build_shape(g):
    tris=parts[g]; idx={}; V=[]; T=[]
    for tri in tris:
        ids=[]
        for v,n,m in tri:
            uv=uv_for(g,m,v)
            key=(round(v.x,4),round(v.y,4),round(v.z,4),round(n.x,2),round(n.y,2),round(n.z,2),round(uv[0],3),round(uv[1],3))
            if key not in idx: idx[key]=len(V); V.append((v,n,uv))
            ids.append(idx[key])
        T.append(ids)
    return V,T

def tangents(V,T):
    tan=[Vector((0,0,0)) for _ in V]; bit=[Vector((0,0,0)) for _ in V]
    for a,b,c in T:
        p0,p1,p2=V[a][0],V[b][0],V[c][0]; u0,u1,u2=V[a][2],V[b][2],V[c][2]
        e1,e2=p1-p0,p2-p0; du1,dv1=u1[0]-u0[0],u1[1]-u0[1]; du2,dv2=u2[0]-u0[0],u2[1]-u0[1]
        r=du1*dv2-du2*dv1
        if abs(r)<1e-12: continue
        r=1/r; t=(e1*dv2-e2*dv1)*r; bt=(e2*du1-e1*du2)*r
        for i in (a,b,c): tan[i]+=t; bit[i]+=bt
    out=[]
    for i,(p,n,uv) in enumerate(V):
        t=tan[i]-n*n.dot(tan[i])
        if t.length<1e-6:
            t=n.cross(Vector((0,0,1))) if abs(n.z)<0.9 else n.cross(Vector((1,0,0)))
        t.normalize(); b=n.cross(t)
        out.append((t,b))
    return out

def half(x): return np.float16(x).tobytes()
def nb(x): return max(0,min(255,int(round((x+1)/2*255))))

# ---------------- NIF writer ----------------
strings=[]
def sidx(s):
    if s is None: return -1
    if s not in strings: strings.append(s)
    return strings.index(s)
blocks=[]  # (type, bytes)
def add(t,b): blocks.append((t,b)); return len(blocks)-1
def reserve(t): blocks.append((t,b"")); return len(blocks)-1
def setb(i,b): blocks[i]=(blocks[i][0],b)
I=lambda *a: struct.pack('<'+'i'*len(a),*a)
U=lambda *a: struct.pack('<'+'I'*len(a),*a)
F=lambda *a: struct.pack('<'+'f'*len(a),*a)
def objnet(name,extra=()):
    return I(sidx(name))+U(len(extra))+b"".join(I(e) for e in extra)+I(-1)
def avobj(flags,coll=-1):
    return U(flags)+F(0,0,0)+F(1,0,0,0,1,0,0,0,1)+F(1)+I(coll)

root=reserve("BSFadeNode")
inv=add("BSInvMarker",I(sidx("INV"))+struct.pack('<HHH',0,0,4712)+F(1.0))
bsx=add("BSXFlags",I(sidx("BSX"))+U(194))

# collision: convex hull of every vertex, in havok units
HK=69.99124
pts=[v for g in parts.values() for t in g for v,_,_ in t]
bm=bmesh.new()
for p in pts[::1]: bm.verts.new(p)
res=bmesh.ops.convex_hull(bm,input=bm.verts[:])
for gone in [v for v in bm.verts if not v.link_faces]: bm.verts.remove(gone)
bmesh.ops.dissolve_limit(bm,angle_limit=math.radians(8),verts=bm.verts[:],edges=bm.edges[:])
# simplify: weld close vertices
bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=1.0)
bmesh.ops.convex_hull(bm,input=bm.verts[:])
for gone in [f for f in bm.faces]: pass
hv0=[v.co.copy() for v in bm.verts]
bm.free()
bm=bmesh.new()
for p in hv0: bm.verts.new(p)
r=bmesh.ops.convex_hull(bm,input=bm.verts[:],use_existing_faces=False)
keep_faces=[g for g in r["geom"] if isinstance(g,bmesh.types.BMFace)]
for f in [f for f in bm.faces if f not in keep_faces]: bm.faces.remove(f)
for v in [v for v in bm.verts if not v.link_faces]: bm.verts.remove(v)
bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
hv=sorted({(round(v.co.x/HK,6),round(v.co.y/HK,6),round(v.co.z/HK,6)) for v in bm.verts})
planes={}
cen=sum((v.co for v in bm.verts),Vector())/len(bm.verts)
for f in bm.faces:
    n=f.normal.normalized(); c=f.verts[0].co
    if n.dot(c-cen)<0: n=-n
    key=(round(n.x,3),round(n.y,3),round(n.z,3))
    planes[key]=(n.x,n.y,n.z,-n.dot(c/HK))
pl=sorted(planes.values())
worst=max(p[0]*x+p[1]*y+p[2]*z+p[3] for p in pl for x,y,z in hv)
print("max plane violation (hk units)",worst)
bm.free()
print("hull verts",len(hv),"planes",len(pl))
radius=0.01
cvs=add("bhkConvexVerticesShape",U(2025794648)+F(radius)+U(0,0,0x80000000)+U(0,0,0x80000000)+U(len(hv))+b"".join(F(x,y,z,0) for x,y,z in hv)+U(len(pl))+b"".join(F(*p) for p in pl))
mn=np.array(hv).min(0);mx=np.array(hv).max(0);ctr=(mn+mx)/2;dim=mx-mn
mass=5.0
Ixx=mass/12*(dim[1]**2+dim[2]**2);Iyy=mass/12*(dim[0]**2+dim[2]**2);Izz=mass/12*(dim[0]**2+dim[1]**2)
filt=4  # SKYL_CLUTTER
rb=(I(cvs)+U(filt)+b"\0"*4+bytes([1,0,0,0])+U(0,0,0x80000000)+bytes([1,0])+struct.pack('<H',0xffff)
    +b"\0"*4+U(filt)+b"\0"*4+U(0)+bytes([1,0])+struct.pack('<H',0xffff)
    +F(0,0,0,0)+F(0,0,0,1)+F(0,0,0,0)+F(0,0,0,0)
    +F(Ixx,0,0,0, 0,Iyy,0,0, 0,0,Izz,0)+F(ctr[0],ctr[1],ctr[2],0)
    +F(mass,0.099609375,0.0498046875,1.0,1.0,0.5,0.0,0.4,104.4,31.57)+F(0.05)
    +bytes([3,1,2,4])+bytes([0,0,3,0])+b"\0"*12+U(0)+struct.pack('<H',0))
assert len(rb)==250,len(rb)
body=add("bhkRigidBody",rb)
coll=add("bhkCollisionObject",I(root)+struct.pack('<H',129)+I(body))

TEX="textures\\Raven\\ForgottenDeath\\"
def texset(paths):
    paths=list(paths)+[""]*(9-len(paths))
    return add("BSShaderTextureSet",U(len(paths))+b"".join(U(len(p))+p.encode() for p in paths))
def lighting(ts,f1,f2,emis=(0,0,0),emult=1.0,alpha=1.0,gloss=80.0,spec=(1,1,1),sstr=1.0):
    return add("BSLightingShaderProperty",U(0)+I(-1)+U(0)+I(-1)+U(f1,f2)+F(0,0)+F(1,1)+I(ts)+F(*emis)+F(emult)+U(3)+F(alpha,0.0,gloss)+F(*spec)+F(sstr,0.3,2.0))

children=[]
def shape(name,g,shader,alpha=-1):
    V,T=build_shape(g); TB=tangents(V,T)
    attrs=0x1|0x2|0x8|0x10
    desc=7 | (4<<8) | (5<<16) | (6<<20) | (attrs<<44)
    vd=b""
    for (p,n,uv),(t,bt) in zip(V,TB):
        vd+=F(p.x,p.y,p.z)+F(bt.x)+half(uv[0])+half(uv[1])+bytes([nb(n.x),nb(n.y),nb(n.z),nb(bt.y)])+bytes([nb(t.x),nb(t.y),nb(t.z),nb(bt.z)])
    assert len(vd)==28*len(V)
    P=np.array([[p.x,p.y,p.z] for p,_,_ in V]);c=(P.min(0)+P.max(0))/2;r=float(np.sqrt(((P-c)**2).sum(1)).max())
    tri=b"".join(struct.pack('<3H',*t) for t in T)
    assert len(V)<65536 and len(T)<65536
    b=(objnet(name)+avobj(0xe)+F(c[0],c[1],c[2],r)+I(-1)+I(shader)+I(alpha)+struct.pack('<Q',desc)
       +struct.pack('<HH',len(T),len(V))+U(len(vd)+len(tri))+vd+tri+U(0))
    print(name,len(V),"verts",len(T),"tris")
    children.append(add("BSTriShape",b))

ts_op=texset([TEX+"fd_atlas.dds",TEX+"fd_flat_n.dds"])
sh_op=lighting(ts_op,0x82000301,0x8001,gloss=30.0,sstr=0.4)
shape("Vessel","Opaque",sh_op)
ts_lq=texset([TEX+"fd_liquid.dds",TEX+"fd_flat_n.dds"])
sh_lq=lighting(ts_lq,0x82400301,0x8001,emis=(0.25,0.9,0.45),emult=1.2,gloss=120.0)
shape("Liquid","Liquid",sh_lq)
ts_gl=texset([TEX+"fd_glass.dds",TEX+"fd_flat_n.dds"])
sh_gl=lighting(ts_gl,0x82000301,0x8011,gloss=300.0,sstr=2.0)
alp=add("NiAlphaProperty",I(-1)+U(0)+I(-1)+struct.pack('<HB',4845,70))
shape("Glass","Glass",sh_gl,alp)

setb(root,objnet("ForgottenDeath",(inv,bsx))+avobj(0x8000e,coll)+U(len(children))+b"".join(I(c) for c in children)+U(0))

types=[]
for t,_ in blocks:
    if t not in types: types.append(t)
def sstr(s): b=s.encode()+b"\0"; return bytes([len(b)])+b
hdr=b"Gamebryo File Format, Version 20.2.0.7\n"+U(0x14020007)+b"\x01"+U(12,len(blocks))+U(100)+sstr("Raven")+sstr("")+sstr("")
hdr+=struct.pack('<H',len(types))+b"".join(U(len(t))+t.encode() for t in types)
hdr+=b"".join(struct.pack('<H',types.index(t)) for t,_ in blocks)+b"".join(U(len(b)) for _,b in blocks)
hdr+=U(len(strings),max(len(s) for s in strings))+b"".join(U(len(s))+s.encode() for s in strings)+U(0)
data=hdr+b"".join(b for _,b in blocks)+U(1)+I(root)
os.makedirs(os.path.dirname(OUT),exist_ok=True)
open(OUT,"wb").write(data); print("wrote",OUT,len(data))

# ---------------- textures ----------------
def dds(path,img):
    img=np.clip(img,0,255).astype(np.uint8); h,w,_=img.shape
    mips=[img]
    while mips[-1].shape[0]>1 and mips[-1].shape[1]>1:
        m=mips[-1].astype(np.float32); m=(m[0::2,0::2]+m[1::2,0::2]+m[0::2,1::2]+m[1::2,1::2])/4; mips.append(m.astype(np.uint8))
    head=b"DDS "+U(124,0x1|0x2|0x4|0x8|0x1000|0x20000,h,w,w*4,0,len(mips))+U(*([0]*11))
    head+=U(32,0x41,0,32,0x00ff0000,0x0000ff00,0x000000ff,0xff000000)+U(0x1000|0x8|0x400000,0,0,0,0)
    body=b"".join(m[:,:,[2,1,0,3]].tobytes() for m in mips)
    os.makedirs(os.path.dirname(path),exist_ok=True); open(path,"wb").write(head+body)
TD=sys.argv[-2]
rng=np.random.default_rng(3)
def noise(h,w,scale):
    n=rng.random((h//scale+2,w//scale+2))
    n=np.kron(n,np.ones((scale,scale)))[:h,:w]
    return n
A=np.zeros((512,512,4));A[:,:,3]=255
cols={"Tooth":(196,180,140),"Wax":(70,8,14),"Cord":(26,20,16),"Bead":(70,24,100),"Base":(45,34,26)}
for k,(x0,y0,x1,y1) in ATLAS.items():
    if k=="Bone":
        n=0.6*noise(y1-y0,x1-x0,16)+0.3*noise(y1-y0,x1-x0,4)+0.1*noise(y1-y0,x1-x0,1)
        base=np.array([150,128,88]);dark=np.array([95,78,52])
        A[y0:y1,x0:x1,:3]=dark+(base-dark)*n[:,:,None]
    elif k in cols:
        n=0.85+0.15*noise(y1-y0,x1-x0,2)
        A[y0:y1,x0:x1,:3]=np.array(cols[k])*n[:,:,None]
dds(TD+"/fd_atlas.dds",A)
N=np.zeros((16,16,4));N[:,:,0]=128;N[:,:,1]=128;N[:,:,2]=255;N[:,:,3]=255
dds(TD+"/fd_flat_n.dds",N)
G=np.zeros((64,64,4));G[:,:,:3]=(85,75,80);G[:,:,3]=110+40*noise(64,64,8)
dds(TD+"/fd_glass.dds",G)
L=np.zeros((64,64,4));L[:,:,:3]=np.array([40,150,80])*(0.8+0.2*noise(64,64,8))[:,:,None];L[:,:,3]=255
dds(TD+"/fd_liquid.dds",L)
print("textures done")
