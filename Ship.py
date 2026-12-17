"""Generate the editable Vega and its triangle stream. Run with Blender bpy 5.3."""
import bpy as b, math, struct, pathlib
from mathutils import Vector
from math import sin,cos,tau
b.ops.wm.read_factory_settings(use_empty=True)
path=pathlib.Path(__file__).resolve().parent
scene=b.context.scene
scene.unit_settings.scale_length=.01
scene.unit_settings.system='METRIC'
palette=['233549','e6e9df','cc4423','162735','57b6ca','efab47','617880','ad8457','c7a576','10161a','bdc9cb','485457','ea5325','0b684e','8d5b39','d4c695','344149','79c0cc','6f4535','895031','105673','153c4c']
mats=[]
for j,h in enumerate(palette):
 m=b.data.materials.new(['Atlantic blue','Porcelain','Vermilion','Graphite','Glass','Lamp','Brushed steel','Teak','Maple','Rubber','Polished steel','Deck','Port','Starboard','Cedar','Hemp','Slate','Windshield','Leather','Walnut','Marine chart','Speed display'][j])
 m.diffuse_color=[(x/255)**2.2 for x in bytes.fromhex(h)]+[1]
 m.metallic=.8 if j in (6,10) else .08
 m.roughness=.12 if j==4 else .41
 bs=m.node_tree.nodes.get('Principled BSDF')
 bs.inputs['Base Color'].default_value=m.diffuse_color if j!=4 else (.015,.12,.19,1)
 bs.inputs['Metallic'].default_value=m.metallic
 bs.inputs['Roughness'].default_value=m.roughness
 if j in (5,12,13):
  bs.inputs['Emission Color'].default_value=((1,.45,.09,1) if j==5 else m.diffuse_color)
  bs.inputs['Emission Strength'].default_value=3
 if j==17:
  bs.inputs['Transmission Weight'].default_value=.85
  bs.inputs['Roughness'].default_value=.07
  m.diffuse_color=(.25,.5,.61,.18)
 mats.append(m)
parts={}
def mesh(v,f,c):
 vs,fs,cs=parts.setdefault(group,([],[],[]))
 base=len(vs)
 vs.extend(v)
 for face in f:
  fs.append([i+base for i in face]);cs.append(c)
def band(a,b,c,cap=True):
 n=len(a)
 f=[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
 if cap:f.extend([list(reversed(range(n))),list(range(n,2*n))])
 mesh(a+b,f,c)
def box(x,y,z,a,d,h,c,t=1,shift=0):
 # half extents, base elevation
 def rim(r,k,dx):
  u=min(a,d)*.15
  return [(x+dx+i*r,y+j*r,k) for i,j in [(a-u,d),(-a+u,d),(-a,d-u),(-a,u-d),(u-a,-d),(a-u,-d),(a,u-d),(a,d-u)]]
 if min(a,d,h)>6 and c!=4:
  cut=min(2.4,h*.18,a*.09,d*.09)
  def lip(r,k,dx):
   return [(x+dx+(X-x-dx)*(1-cut/a),y+(Y-y)*(1-cut/d),Z) for X,Y,Z in rim(r,k,dx)]
  lo,hi=lip(1,z,0),lip(t,z+h,shift)
  l,u=rim(1,z+cut,0),rim(t,z+h-cut,shift)
  for A,B in [(lo,l),(l,u),(u,hi)]:band(A,B,c,False)
  mesh(lo,[list(reversed(range(8)))],c);mesh(hi,[list(range(8))],c)
 else:band(rim(1,z,0),rim(t,z+h,shift),c)
# Split the aft edge for a walk-through companionway.
def opening(A,B,col,edge):
 for i in range(len(A)):
  j=(i+1)%len(A)
  if i!=edge:
   mesh([A[i],A[j],B[j],B[i]],[(0,1,2,3)],col)
  else:
   for n,y in [(i,42),(j,-42)]:
    v=[A[n],(A[n][0],y,A[n][2]),(B[n][0],y,B[n][2]),B[n]]
    mesh(v,[(0,1,2,3) if n==i else (3,2,1,0)],col)
def coaming(x,z,a,d,h,c,cut0,cut1,w,t=1,shift=0):
 # Horizontal annulus around the sunken wheelhouse sole.
 def rect(l,r,breadth,Z):return [(l,-breadth,Z),(r,-breadth,Z),(r,breadth,Z),(l,breadth,Z)]
 outer=rect(x-a,x+a,d,z);upper=rect(x+shift-a*t,x+shift+a*t,d*t,z+h)
 inner=rect(cut0,cut1,w,z);lip=rect(cut0,cut1,w,z+h)
 for A,B,col in [(outer,upper,c),(upper,lip,c),(lip,inner,19),(inner,outer,c)]:
  opening(A,B,col,3)
 for y in (-42,42):
  mesh([(ring[0][0],y,ring[0][2]) for ring in [outer,upper,lip,inner]],[(0,1,2,3) if y<0 else (3,2,1,0)],19)
def pipe(a,b,r,c=6,n=8,r2=None):
 A=Vector(a);B=Vector(b);w=(B-A).normalized()
 u=w.orthogonal().normalized();v=w.cross(u)
 ring=[u*cos(tau*i/n)+v*sin(tau*i/n) for i in range(n)]
 band([A+r*p for p in ring],[B+(r if r2 is None else r2)*p for p in ring],c)
def post(x,y,z,h,r,c=6,n=16,r2=None):pipe((x,y,z),(x,y,z+h),r,c,n,r2)
def life(x,y,z):
 def rim(i):
  a=i*tau/32
  return [(x+(30+7*cos(k*tau/10))*cos(a),y+7*sin(k*tau/10),z+(30+7*cos(k*tau/10))*sin(a)) for k in range(10)]
 for i in range(32):band(rim(i),rim(i+1),1 if i%8<2 else 2,False)
def fair(points):
 out=[]
 for j,((x,y),(X,Y)) in enumerate(zip(points,points[1:])):
  p,q=points[max(0,j-1)],points[min(len(points)-1,j+2)]
  a=(Y-p[1])/(X-p[0])*(X-x);b1=(q[1]-y)/(q[0]-x)*(X-x)
  if j and (y-p[1])*(Y-y)<=0:a=0
  if (q[1]-Y)*(Y-y)<=0:b1=0
  if j==len(points)-2:b1=Y-y
  for k in range(5):
   t=k/5
   out.append((x+(X-x)*t,y+(Y-y)*t*t*(3-2*t)+t*(1-t)*(a*(1-t)-b1*t)))
 return out+[points[-1]]
group='01 Hull'
vessel='Vega'
deck=135
stations=[(-720,148),(-665,171),(-420,181),(170,181),(360,169),(510,144),(640,103),(755,49),(822,4)]
curves=fair(stations)
def edge(z,s):
 return [(x*(.96+.04*s),y*q*s,z) for q in (-1,1) for x,y in (curves if q==-1 else curves[::-1])]
layers=[(-109,.42),(-50,.78),(-2,.91),(31,.96),(38,.97),(102,1),(114,1.008),(126,1.008),(135,1)]
for i,c in enumerate([3,2,2,1,0,2,3,1]):
 band(edge(*layers[i]),edge(*layers[i+1]),c,False)
skin_faces=len(parts[group][1])
mesh(edge(-109,.42),[(2*len(curves)-1-j,2*len(curves)-2-j,j+1,j) for j in range(len(curves)-1)],3)
mesh(edge(135,1),[(j,j+1,2*len(curves)-2-j,2*len(curves)-1-j) for j in range(len(curves)-1)],6)
for s in [-1,1]:
 for (x,y),(X,Y) in zip(stations,stations[1:]):
  pipe((x,s*y,121),(X,s*Y,121),6,3)
 for x in range(-380,151,66):
  pipe((x,s*174,74),(x,s*181,74),15,6,20)
  pipe((x,s*181,74),(x,s*182,74),11,4,20)
 for x in [-575,-547,240,268]:
  pipe((x,s*178,42),(x+34,s*181,103),8,2,6)
group='02 Deck and rails'

for s in [-1,1]:
 pts=[(-693,140),(-600,158),(-475,166),(-355,166),(-240,166),(-120,166),(0,166),(120,166),(240,160),(360,153),(470,134),(590,106),(690,68),(781,12)]
 for x,y in pts:post(x,s*y,135,68,2.4,1)
 for z in [167,202]:
  for (x,y),(X,Y) in zip(pts,pts[1:]):pipe((x,s*y,z),(X,s*Y,z),2 if z<200 else 3,1)
 for x in [502]:
  y=s*(118 if x<0 else 83)
  box(x,y,136,35,14,5,3)
  for dx in [-17,17]:
   post(x+dx,y,141,25,8);post(x+dx,y,166,4,11,1)
 for x in [-385,335]:
  pipe((x,s*165,201),(x,s*194,116),1.6,1)
  post(x,s*194,52,65,11,3,12)
  for z in [56,103]:post(x,s*194,z,6,11.5,1)
group='03 Wheelhouse'
box(20,0,136,300,133,21,0,.98)
box(20,0,157,285,126,63,1,.97,5)
coaming(25,220,276,122,41,1,-121,221,94,.98,4)
coaming(29,261,274,122,12,2,-121,221,94)
coaming(31,273,268,119,14,3,-121,221,94)
coaming(50,287,194,111,12,6,-121,221,94)

box(57,0,372,208,122,9,3)
box(57,0,381,215,128,9,1,.99)
box(57,0,390,207,122,6,2,.98)
for s in [-1,1]:
 for x in range(-130,231,60):
  pipe((x,s*105,298),(x*1.085+3,s*115,373),4,3)
 for y in [-102,-59,59,102]:pipe((50+s*183,y,299),(57+s*199,y*1.085,373),4,3)
 for x in [-185,-70,45,160,262]:
  box(x,s*124,200,34,4,44,3);box(x,s*129,204,30,2,36,4)
 for z in [179,251]:pipe((-250,s*127,z),(301,s*127,z),2,6)
 life(-240,s*142,210)
 box(60,s*133,380,23,18,13,3)
 post(60,s*141,393,12,8,12 if s<0 else 13)
 post(60,s*141,405,3,9,3)
 # stern vents
 for z in range(179,241,9):box(-264,s*79,z,6,26,5,0)
 box(-267,s*79,248,4,23,6,5)
group='04 Mast and lights'
for s in [-1,1]:
 pipe((-72,s*66,396),(-120,s*24,540),9,1)
 pipe((-142,s*66,396),(-120,s*24,540),7,6)
 pipe((-110,s*46,462),(-104,s*46,632),2,3)
 post(-104,s*46,632,5,2,1)
 post(157,s*67,396,12,17,0)
 post(157,s*67,408,25,16,1,20,12)
 pipe((157,s*68,421),(176,s*68,421),11,3,16)
 pipe((176,s*68,421),(178,s*68,421),9,5,16)
box(-115,0,535,25,92,9,6)
post(-115,0,544,13,14,3)
box(-115,0,557,12,79,13,1)
post(-115,0,570,35,3,6)
post(-115,0,605,11,6,5)
post(43,0,396,15,37,0)
post(43,0,411,32,33,1,24,29)
post(43,0,443,11,29,1,24,19)
post(43,0,454,4,19,1,24,3)
group='05 Stern'
for s in [-1,1]:
 box(-455,s*88,136,105,47,51,0)
 box(-455,s*88,187,110,49,9,1)
 for x in [-525,-385]:
  box(x,s*88,196,5,49,2,2)
  box(x,s*136,145,5,2,49,2)
 for y in [70,132]:post(-695,s*y,136,67,2.4,1)
 for z in [167,202]:pipe((-695,s*35,z),(-695,s*140,z),2,1)
 for z in [39,63,87]:
  pipe((-721,s*117,z),(-721,s*82,z),4,6)
 pipe((-699,s*29,136),(-699,s*29,202),3,1)
 pipe((-699,s*29,202),(-742,s*29,172),3,1)
 pipe((-742,s*29,172),(-742,s*29,9),3,1)
 for y in [55,125]:box(-724,s*y,104,4,11,6,5)
for z in range(23,173,27):pipe((-742,-29,z),(-742,29,z),3,6)
for s in [-1,1]:
 # winch drums
 box(-601,s*63,136,32,34,8,3)
 for y in [36,91]:
  box(-601,s*y,144,14,4,30,6)
  pipe((-601,s*y,168),(-601,s*(y+4),168),24,2,20)
 for y in range(41,90,4):pipe((-601,s*y,168),(-601,s*(y+4),168),18,1,16)
for x in [447,584]:
 box(x,0,136,51,48,9,3)
 box(x,0,145,47,44,6,1)
 for y in [-27,27]:box(x,y,151,35,3,3,6)
# Painted vessel number on roof
group='06 Pennant 07'
for j,rows in enumerate([['111','101','101','101','111'],['111','001','001','010','010']]):
 for i,line in enumerate(rows):
  for k,ch in enumerate(line):
   if ch=='1':box(204-i*21,(-63+j*84)+k*21,396,10.6,10.6,1,1)
exec((path/'Refit.py').read_text(encoding='utf-8-sig'))
exec((path/'Bridge.py').read_text(encoding='utf-8-sig'))
# Coordinates in game centimeters. Reverse Y in Blender for a right-handed scene.
with open(path/'Content/Models/Vega.bin','wb') as f:
 for name,(vs,fs,cs) in parts.items():
  m=b.data.meshes.new(name)
  m.from_pydata([shape(x,y,z) for x,y,z in vs],[],[face[::-1] for face in fs])
  for mat in mats:m.materials.append(mat)
  for face,index in zip(m.polygons,cs):face.material_index=index
  m.update();m.calc_loop_triangles()
  obj=b.data.objects.new(name,m);scene.collection.objects.link(obj)
  # Upper bits route moving parts to their own Unreal components.
  part={'18 Helm':1,'19 Port lever':2,'20 Starboard lever':3,'23 Port door':4,'24 Starboard door':5}.get(name,0)
  for tri in m.loop_triangles:
   tag=6 if name=="01 Hull" and tri.polygon_index<skin_faces else part
   nx,ny,nz=tri.normal
   for i in tri.vertices:
    x,y,z=m.vertices[i].co
    f.write(struct.pack('<6fI',x,-y,z,nx,-ny,nz,tri.material_index|(tag<<8)))
  print(name,len(m.loop_triangles))
for screen in b.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   space=area.spaces.active
   space.clip_end=20000;space.region_3d.view_distance=2150
   space.shading.color_type='MATERIAL'
   space.overlay.show_overlays=False
b.context.preferences.filepaths.save_version=0
b.ops.wm.save_as_mainfile(filepath=str(path/'Vega.blend'))
