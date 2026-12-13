"""Builds the Forgotten Death model in Blender and renders two previews.
Run with the bpy module: python build_model.py -- <work dir> <render samples>
Writes <work dir>/forgotten_death.blend, front.png and side.png."""
import bpy, bmesh, math, sys, os
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene

def mat(name,color,rough=.5,metal=0,trans=0,emit=None,emit_str=0,alpha=1,ior=1.45):
    m=bpy.data.materials.new(name);m.use_nodes=True
    b=m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value=(*color,1)
    b.inputs["Roughness"].default_value=rough
    b.inputs["Metallic"].default_value=metal
    b.inputs["Transmission Weight"].default_value=trans
    b.inputs["IOR"].default_value=ior
    if emit:
        b.inputs["Emission Color"].default_value=(*emit,1);b.inputs["Emission Strength"].default_value=emit_str
    return m

def lathe(name,profile,segs=48,cap_top=False,cap_bottom=False):
    me=bpy.data.meshes.new(name);bm=bmesh.new()
    rings=[]
    for i in range(segs):
        a=2*math.pi*i/segs
        rings.append([bm.verts.new((r*math.cos(a),r*math.sin(a),z)) for r,z in profile])
    n=len(profile)
    for i in range(segs):
        A=rings[i];B=rings[(i+1)%segs]
        for j in range(n-1):
            bm.faces.new((A[j],B[j],B[j+1],A[j+1]))
    if cap_top: bm.faces.new([rings[i][-1] for i in range(segs)])
    if cap_bottom: bm.faces.new([rings[i][0] for i in reversed(range(segs))])
    bm.to_mesh(me);bm.free()
    ob=bpy.data.objects.new(name,me);sc.collection.objects.link(ob)
    for p in me.polygons:p.use_smooth=True
    return ob


k=13/560.0
def Z(py): return (680-py)*k   # concept y -> height
cz=Z(470)
# bottle outer profile (radius, z)
prof=[(0.001,Z(652)),(2.2,Z(655)),(2.9,Z(640)),(3.0,Z(600)),(3.0,Z(560)),(2.85,Z(480)),(2.45,Z(410)),(1.85,Z(355)),(1.2,Z(318)),(0.82,Z(300)),(0.82,Z(190)),(0.95,Z(178)),(0.95,Z(165)),(0.7,Z(165))]
bottle=lathe("Bottle",prof,segs=56)
bottle.data.materials.append(mat("SmokedGlass",(0.32,0.27,0.29),rough=0.15,trans=1.0))
# liquid inside
lp=[(0.001,Z(645)),(2.0,Z(645)),(2.7,Z(630)),(2.8,Z(590)),(2.8,Z(560)),(2.7,Z(500)),(2.5,Z(450))]
liq=lathe("Liquid",lp,segs=56,cap_top=True)
liq.data.materials.append(mat("Liquid",(0.12,0.55,0.28),rough=0.1,emit=(0.25,0.9,0.45),emit_str=0.9,trans=0.5))
# base
base=lathe("Base",[(0.001,Z(680)),(3.15,Z(680)),(3.3,Z(672)),(3.3,Z(658)),(3.1,Z(650)),(0.001,Z(650))],segs=56)
base.data.materials.append(mat("Base",(0.16,0.12,0.09),rough=.5,metal=.3))
# crimson wax with drips
wp=[(0.001,Z(110)),(0.9,Z(112)),(1.08,Z(122)),(1.1,Z(150)),(1.1,Z(200))]
wax=lathe("Wax",wp,segs=64)
bm=bmesh.new();bm.from_mesh(wax.data)
for v in bm.verts:
    if v.co.z<Z(190):
        a=math.atan2(v.co.y,v.co.x)
        v.co.z-=max(0,math.sin(a*4+0.7))**3*1.0+max(0,math.sin(a*7+2))**6*0.5
bm.to_mesh(wax.data);bm.free()
wax.data.materials.append(mat("Wax",(0.25,0.02,0.04),rough=.3))
# neck band
band=lathe("Band",[(0.86,Z(306)),(0.98,Z(306)),(0.98,Z(292)),(0.86,Z(292))],segs=40)
cordm=mat("Cord",(0.09,0.07,0.06),rough=.9)
band.data.materials.append(cordm)
# mandible: horseshoe around the front, rami rising at the sides
bonem=mat("Bone",(0.6,0.5,0.34),rough=.8)
me=bpy.data.meshes.new("Jaw");bm=bmesh.new()
N=60;A0=math.radians(-118);A1=math.radians(118)
rows=[]
for i in range(N+1):
    t=i/N;a=A0+(A1-A0)*t
    ang=-math.pi/2+a
    e=abs(a)/A1
    ramus=(Z(440)-Z(560))*max(0,(e-0.7)/0.3)**1.4
    z0=Z(648)-0.25*(1-e);z1=Z(598)+(Z(562)-Z(598))*min(1,e/0.6)**2+ramus
    rr=3.18+0.12*math.cos(a)
    x,y=rr*math.cos(ang),rr*math.sin(ang)
    rows.append((bm.verts.new((x,y,z0)),bm.verts.new((x,y,z1)),ang,z1,rr))
for i in range(N):
    a,b=rows[i],rows[i+1]
    bm.faces.new((a[0],b[0],b[1],a[1]))
bm.to_mesh(me);bm.free()
jaw=bpy.data.objects.new("Jaw",me);sc.collection.objects.link(jaw)
for p in me.polygons:p.use_smooth=True
sol=jaw.modifiers.new("S","SOLIDIFY");sol.thickness=0.45;sol.offset=1
jaw.modifiers.new("B","BEVEL").width=0.08
jaw.data.materials.append(bonem)
# teeth along the front of the top edge
toothm=mat("Tooth",(0.72,0.64,0.47),rough=.6)
for i in range(N+1):
    if i%4: continue
    a=A0+(A1-A0)*i/N
    if abs(a)>math.radians(62): continue
    ang=-math.pi/2+a; rr=rows[i][4]+0.22
    bpy.ops.mesh.primitive_cube_add(size=1,location=(rr*math.cos(ang),rr*math.sin(ang),rows[i][3]+0.28),rotation=(0,0,ang))
    t=bpy.context.active_object;t.scale=(0.32,0.38,0.6);t.data.materials.append(toothm)
    for v in t.data.vertices:
        if v.co.z>0: v.co.x*=0.55;v.co.y*=0.55;v.co.z*=1.15
    b=t.modifiers.new("B","BEVEL");b.width=0.1;b.segments=2
# cords from the neck band to the jaw, with purple beads
beadm=mat("Bead",(0.25,0.08,0.38),rough=.25)
def cord(p0,p1,bulge):
    cd=bpy.data.curves.new("c","CURVE");cd.dimensions='3D';cd.bevel_depth=0.06;cd.bevel_resolution=2
    sp=cd.splines.new('BEZIER');sp.bezier_points.add(1)
    a,b=sp.bezier_points
    a.co=p0;a.handle_left=p0;a.handle_right=p0+bulge
    b.co=p1;b.handle_right=p1;b.handle_left=p1+Vector((0,0,1.5))+bulge*0.3
    o=bpy.data.objects.new("Cord",cd);sc.collection.objects.link(o);cd.materials.append(cordm);return o
for deg,bead_t in ((-70,0.45),(-20,0.35),(20,0.5),(70,0.4)):
    a=math.radians(deg);ang=-math.pi/2+a
    p0=Vector((0.98*math.cos(ang),0.98*math.sin(ang),Z(299)))
    i=round((a-A0)/(A1-A0)*N);rr=rows[i][4]+0.25
    p1=Vector((rr*math.cos(ang),rr*math.sin(ang),rows[i][3]+0.1))
    out=Vector((math.cos(ang),math.sin(ang),0))
    bul=out*1.3+Vector((0,0,-0.6))
    cord(p0,p1,bul)
    c0,c1,c2,c3=p0,p0+bul,p1+Vector((0,0,1.5))+bul*0.3,p1
    t=0.35+bead_t*0.3
    q=(1-t)**3*c0+3*(1-t)**2*t*c1+3*(1-t)*t*t*c2+t**3*c3
    bpy.ops.mesh.primitive_cylinder_add(radius=0.16,depth=0.6,location=q)
    bb=bpy.context.active_object;bb.data.materials.append(beadm)
    v=bb.modifiers.new("B","BEVEL");v.width=0.08;v.segments=3
# render setup
cam_d=bpy.data.cameras.new("Cam");cam=bpy.data.objects.new("Cam",cam_d);sc.collection.objects.link(cam)
cam_d.lens=70
import mathutils
def look(o,t):
    d=Vector(t)-o.location;o.rotation_euler=d.to_track_quat('-Z','Y').to_euler()
sc.camera=cam
def light(loc,e,c=(1,1,1),size=6):
    ld=bpy.data.lights.new("L","AREA");ld.energy=e;ld.color=c;ld.size=size
    l=bpy.data.objects.new("L",ld);l.location=loc;sc.collection.objects.link(l);look(l,(0,0,cz))
light((-12,-12,16),1800);light((14,-6,8),900,(0.7,0.9,1));light((0,14,10),1200,(0.6,1,0.7))
w=bpy.data.worlds.new("W");w.use_nodes=True;w.node_tree.nodes["Background"].inputs[0].default_value=(0.012,0.014,0.016,1);sc.world=w
# floor
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,0));fl=bpy.context.active_object;fl.data.materials.append(mat("Floor",(0.03,0.03,0.035),rough=.6))
sc.render.engine='CYCLES';sc.cycles.samples=int(sys.argv[-1])
WORK=os.path.abspath(sys.argv[-2]);os.makedirs(WORK,exist_ok=True);sc.cycles.device='CPU'
sc.render.resolution_x=900;sc.render.resolution_y=1000
sc.view_settings.view_transform='AgX'
views={"front":((0,-34,cz+2.5),(0,0,cz+1.2)),"side":((24,-24,cz+7),(0,0,cz+1.2))}
for n,(loc,tgt) in views.items():
    cam.location=loc;look(cam,tgt)
    sc.render.filepath=os.path.join(WORK,f"{n}.png");bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(WORK,"forgotten_death.blend"))
tris=sum(len(o.data.polygons) for o in sc.objects if o.type=='MESH' and o.name!='Plane')
print("FACES",tris)
