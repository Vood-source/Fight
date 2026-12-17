"""Wheelhouse in ship coordinates. Origin at the helm, Z=0 at sill level."""
hx,z0,hgt,cx,a,d,ratio,offset,depth={
 'Vega':(153,299,73,50,183,105,1.085,7,79),
 'Strizh':(54,160,80,-69,287,114,.72,-57,61),
 'Nord':(243,375,84,174,151,121,1.08,0,59)
}[vessel]
def pt(x,y,z):return (hx+x,y,z0+z)
def block(x,y,z,L,W,H,col,t=1,shift=0):box(hx+x,y,z0+z,L/2,W/2,H,col,t,shift)
def rod(A,B,r,col=10,n=10):pipe(pt(*A),pt(*B),r,col,n)
def disc(x,y,z,r,col,thick=1,n=24):rod((x,y,z),(x+thick,y,z),r,col,n)
def circle(x,y,z,r,thick,col,steps=40):
 def point(i):return (x,y+r*cos(i*tau/steps),z+r*sin(i*tau/steps))
 for i in range(steps):rod(point(i),point(i+1),thick,col,8)
group='13 Panoramic glazing'
def perimeter(k,Z,off):
 return [(cx+off+x*k,y*k,Z) for x,y in [(a-13,d),(-a+13,d),(-a,d-13),(-a,13-d),(13-a,-d),(a-13,-d),(a,13-d),(a,d-13)]]
lo=perimeter(1,z0,0);hi=perimeter(ratio,z0+hgt,offset)
opening(lo,hi,17,2)
for j in range(8):
 pipe(lo[j],hi[j],2.35,9)
 for ring in [lo,hi]:
  if j!=2 or ring is hi:pipe(ring[j],ring[(j+1)%8],2.2,9)
  else:
   for s in (-1,1):pipe(ring[2 if s>0 else 3],(ring[2][0],s*42,z0),2.2,9)
group='22 Companionway'
doorX=9 if tug else -368 if fast else -147
sole=z0-depth
rear=36 if tug else -329 if fast else -119
for s in (-1,1):
 x=lo[2][0];X=hi[2][0]
 pipe((x,s*44,z0),(X,s*44,z0+hgt),4,3,12)
 pipe((x-2,s*44,z0),(X-2,s*44,z0+hgt),2,10,12)
 pipe((x,s*44,sole),(x,s*44,z0),4,3,12)
box(hi[2][0],0,z0+hgt-5,5,46,5,3)
box(hi[2][0]-2,0,z0+hgt-5.5,2,22,1,5)
if not fast:
 start,count=(-410,8) if tug else (-325,5)
 tread=20 if tug else 16
 end=start+tread*count
 for i in range(count):
  h=(sole-deck)*(i+1)/count
  box(start+tread*(i+.5),0,deck,tread/2,36,h,19)
  box(start+tread*(i+.5),0,deck+h,tread/2,36,1.5,7)
  box(start+1+tread*i,0,deck+h+1.5,1,35,.6,10)
  for y in [-31,31]:box(start+tread*i-0.5,y,deck+h-7,.6,2,3,5)
 for s in (-1,1):
  y=s*37
  for x,z in [(start,deck),(end,sole)]:post(x,y,z,78,2,10)
  pipe((start,y,deck+78),(end,y,sole+78),3,10)
  pipe((end,y,sole+78),(doorX-12,y,sole+78),3,10)
 for x in range(end,rear,12):
  box(x+6,0,sole,5.8,41,2,7)
else:
 for x in range(-426,rear,12):box(x+6,0,sole+1,5.8,41,1,11)
# A pair of glazed leaves suspended from a common rail.
top=z0+hgt-5
box(doorX,0,top,5,90,5,3)
box(doorX-5,0,top+1,1,89,2,10)
box(doorX,0,sole+2,4,89,1,6)
for s in (-1,1):
 box(doorX,s*87,sole+3,4,2,top-sole-3,3)
 box(doorX,s*44,top-2,4,3,2,5)
for s in (-1,1):
 group='23 Port door' if s<0 else '24 Starboard door'
 mid=s*21
 for y in [s*2,s*40]:
  box(doorX,y,sole+3,2,1.9,top-sole-3,3)
 box(doorX,mid,top-6,2,18,6,6)
 box(doorX,mid,sole+3,2,18,z0-sole-3,19 if vega else 16)
 box(doorX,mid,z0,2.4,18,4,10)
 box(doorX,mid,sole+3,2.4,18,6,6)
 mesh([(doorX,s*y,z) for y,z in [(4,z0+4),(38,z0+4),(38,top-6),(4,top-6)]],[(0,1,2,3) if s<0 else (3,2,1,0)],17)
 for side in (-1,1):
  x=doorX+side*2
  box(x,mid,sole+15,.55,13,z0-sole-24,3)
  for z in range(sole+18,z0-11,6):box(x+side*.6,mid,z,.6,12,4,19 if vega else 11)
  for z in (z0-12,z0+16):pipe((x,s*6,z),(x+side*4,s*6,z),1.6,10)
  pipe((x+side*4,s*6,z0-12),(x+side*4,s*6,z0+16),1.5,10,12)
  for z in (sole+6,top-3):
   for y in (7,35):pipe((x,s*y,z),(x+side,s*y,z),.9,10)
group='14 Trim and seating'
w=108 if tug else 92
for y in range(-w+6,w,12):
 box((rear+hx+46)/2,y,z0-depth+1,(hx+46-rear)/2,5.75,1,7 if not fast else 11)
for s in (-1,1):
 block(-72,s*(w+1),-13,175,8,14,19)
 block(-72,s*(w+1),1,175,8,1,10)
 block(-48,s*61,hgt-3,106,9,3,16)
 block(-48,s*61,hgt-3.4,91,3,.6,5)
# Separate bolsters with piping and suspended headrests.
for x,y in ([(-178,62),(-178,-62),(-300,62),(-300,-62)] if fast else [(-145,62),(-145,-62)]):
 color=16 if fast else 18
 rod((x,y,2-depth),(x,y,-25),6,10,16)
 rod((x,y,2-depth),(x,y,5-depth),18,9,20)
 block(x,y,-27,46,48,12,color)
 block(x-21,y,-19,11,45,46,color,.92,-6)
 for z in range(-11,24,7):block(x-15-(z+19)*.13,y,z,3,34,5,color)
 for s in (-1,1):
  rod((x-25,y+s*10,26),(x-25,y+s*10,35),1.2)
  rod((x-15,y+s*22,-19),(x-12,y+s*22,2),1.6)
  block(x,y+s*22,1,33,7,5,color)
  rod((x-16,y+s*20,-13),(x-22,y+s*19,24),.5,8)
 block(x-25,y,33,13,35,18,color,.93)
group='15 Binnacle'
trim=19 if vega else 16 if tug else 9
block(43,0,1-depth,39,2*w-3,depth+21,trim)
block(42,0,22,48,2*w,4,9)
block(19,0,-6,9,2*w-2,5,trim)
block(17,0,-2,9,2*w-1,1,10)
block(13,0,-15,21,2*w-1,8,trim)
block(12,0,-7,22,2*w-1,1,9)
for s in (-1,1):
 y=45*s
 block(22,y, -4,6,43,28,9)
 block(18.9,y,10-11,1.2,37,22,16)
 # Rear face towards observer, local coordinates drive display pixels.
 mesh([pt(18,y+du,10+dv) for du,dv in [(-18,-11),(-18,11),(18,11),(18,-11)]],[(0,1,2,3)],20 if s<0 else 21)
 for j in range(6):
  block(18.5,y+s*19.7,j*3.4,2,1.5,2,10 if j else 13)
 for j in range(7):
  yy=s*(28+j*5.5)
  block(10,yy,-6,6,4,2,16)
  block(9.6,yy,-4,4,2.4,.8,13 if j in (0,3) else 6)
 for j in range(3):
  yy=s*(w-14)
  disc(20,yy,2+8*j,3.8,10,5)
  disc(19,yy,2+8*j,3,9)
  rod((18.8,yy-1,1+8*j),(18.8,yy+1,3+8*j),.28,5)
# Analogue instruments with chrome bezels and separate needles.
for y,z,r,ang in [(-13,12,7,.6),(13,12,7,2.2),(0,15,4,1.3)]:
 disc(19,y,z,r+1,10,6,32)
 disc(18.4,y,z,r,9,.7,32)
 for j in range(17):
  t=-.62+j*.27
  rod((17.8,y+r*.71*cos(t),z+r*.71*sin(t)),(17.8,y+r*.91*cos(t),z+r*.91*sin(t)),.18,1,5)
 rod((18,y,z),(18,y+r*.76*cos(ang),z+r*.76*sin(ang)),.25,12)
 disc(17.5,y,z,.72,10,.5,10)
group='16 Wheel and controls'
disc(0,0,1,4,6,25)
group='18 Helm'
# A pale index on the rim makes the neutral position visible.
rod((0,-1.7,21),(0,1.7,21),2.16,8 if vega else 1,16)
circle(0,0,1,20,2.0,19 if vega else 9)
circle(-.4,0,1,18.55,.47,10)
for j in range(3 if fast else 5):
 t=-tau/4+j*tau/(3 if fast else 5)
 rod((0,0,1),(0,20*cos(t),1+20*sin(t)),1.18,10)
disc(-3,0,1,5,10,4)
disc(-3.6,0,1,4,9,.8)
disc(-4,0,1,2,7,.5)
for y in [36,42]:
 group='16 Wheel and controls'
 block(0,y,-19,36,6,12,16)
 block(-6,y,-9,23,5,2,6)
 group='19 Port lever' if y==36 else '20 Starboard lever'
 rod((-8,y,-8),(-8,y,8),1)
 rod((-8,y-2.6,8),(-8,y+2.6,8),2.2,9)
 rod((-8,y-2.4,10),(-8,y+2.4,10),.74,2 if y==36 else 13)
 rod((-9.7,y-2.4,8),(-9.7,y+2.4,8),.6,2 if y==36 else 13)
group='16 Wheel and controls'
if tug:
 for s in (-1,1):
  block(24,62*s,hgt-16,40,69,15,16)
  for j in range(8):
   block(3,s*(40+j*6),hgt-12,3,4,6,9)
   block(1,s*(40+j*6),hgt-10,1,2.2,1.3,10 if j%3 else 13)

group='17 Locker doors and switchboards'
for s in (-1,1):
 y=s*54
 block(22,y,-depth+6,3,53,depth-25,9)
 block(20.3,y,-depth+7,2,51,depth-27,trim)
 if vega:
  for k in range(5):block(19,y,-depth+11+k*4,2,43,2.8,14,.93)
 else:
  for k in range(6):block(19,y,-depth+10+k*2,2,28,.8,9)
 for j in (-1,1):disc(17,y+j*6,-23,.85,10,3,8)
 rod((17,y-6,-23),(17,y+6,-23),.75)
 for j in range(4):disc(17.6,s*(25+j*13),-3,.46,10,2,8)
 block(21,s*(w-5),8,5,5,8,9)
 disc(15,s*(w-5),12,2.1,10,5)
 disc(14,s*(w-5),12,1.6,16,2)
 for j in [-1,1]:
  rod((-38+j*15,s*(w-1),2),(-38+j*15,s*(w-1),9),1)
 rod((-53,s*(w-1),9),(-23,s*(w-1),9),1.25)
 for k in range(8):block(41,s*57+k*1.6,26,13,.85,.25,11)
block(19,0,-36,10,46,15,9)
block(13,0,-34,3,44,11,6)
block(11,0,-33,1.4,42,9,3)
for y in [-19,19]:disc(10,y,-28.5,.6,10,.5,8)
font=b.data.curves.new('Engraving','FONT')
font.font=typeface=b.data.fonts.load('C:/Windows/Fonts/arialbd.ttf')
font.body={'Vega':'ВЕГА   •   07','Nord':'НОРД   •   12','Strizh':'СТРИЖ   •   03'}[vessel]
font.align_x='CENTER';font.resolution_u=3
tag=b.data.objects.new('Name',font);scene.collection.objects.link(tag)
b.context.view_layer.update()
letters=tag.to_mesh();letters.calc_loop_triangles()
mesh([pt(10,v.co.x*4.8,-30.3+v.co.y*4.8) for v in letters.vertices],[list(t.vertices)[::-1] for t in letters.loop_triangles],8 if vega else 1)
tag.to_mesh_clear();b.data.objects.remove(tag,do_unlink=True);b.data.curves.remove(font);b.data.fonts.remove(typeface)
exec((path/'Corsair.py').read_text(encoding='utf-8-sig'))
