"""Shared shipyard details. Coordinates are in centimetres, +X towards bow."""
fast=vessel=='Strizh'
tug=vessel=='Nord'
vega=vessel=='Vega'
def shape(x,y,z):
 rise=(44 if tug else 33 if fast else 37)*max(0,(x-390)/410)**2
 return x,-y,z+rise*min(1,max(0,(z+120)/(deck+105)))
def width(x):
 for (a,w),(c,v) in zip(curves,curves[1:]):
  if a<=x<=c:return w+(v-w)*(x-a)/(c-a)
 return 0
def cable(points,r,c=10,n=8):
 for start,end in zip(points,points[1:]):pipe(start,end,r,c,n)
def coil(x,y,z,r):
 pts=[]
 for j in range(129):
  a=tau*j/32;d=r*(.42+.58*j/128)
  pts.append((x+d*cos(a),y+d*sin(a),z+1.6))
 cable(pts,1.55,15,5)
def ladder(x,y,z,h,w):
 for s in (-1,1):
  post(x,y+s*w,z,h+24,2.4,10,8)
  for k in (6,h-5):pipe((x,y+s*w,z+k),(x+18,y+s*w,z+k),2,6)
 for k in range(14,h,26):pipe((x,y-w,z+k),(x,y+w,z+k),2.1,10)
def ventilator(x,y,z):
 post(x,y,z,6,14,3)
 post(x,y,z+6,21,10,10)
 post(x,y,z+27,5,17,1,20,13)
def looprail(x,X,y,z,h):
 for a in (x,X):
  post(a,y,z,h,2,10,10)
  post(a,y,z,3,5,3,10)
 pipe((x,y,z+h),(X,y,z+h),2,10)
def hatch(x,y,z,a,d):
 box(x,y,z,a,d,5,9)
 box(x,y,z+5,a-2,d-2,3,10)
 box(x,y,z+8,a-5,d-5,1,4)
 for s in (-1,1):box(x+s*a*.6,y-d,z+6,6,3,4,6)
 looprail(x-7,x+7,y+d-5,z+8,4)
group='10 Planking and rubbing strakes'
# Plank seams follow the narrowing foredeck.
for j in range(-14,15):
 y=j*12
 for (x,w),(X,W) in zip(curves,curves[1:]):
  if min(W,w)<abs(y)+13:continue
  if -385<x<300 and abs(y)<115:continue
  if not tug and -350<x<265 and abs(y)<126:continue
  points=[(x,y-5.7,deck+1.2),(X,y-5.7,deck+1.2),(X,y+5.7,deck+1.2),(x,y+5.7,deck+1.2)]
  mesh(points,[(0,1,2,3)],11 if tug else (8,7,7,14,7,8,7)[j%7])
for s in (-1,1):
 for dz,r,col in [(-12,5 if not tug else 11,9),(-4,1.6,10),(-27,1.6,10)]:
  cable([(x,s*(w+1),deck+dz) for x,w in curves],r,col)
 for x,w in stations[1:-1]:
  post(x,s*w*.92,deck,5,5,10,10)
 # Foredeck fairleads
 for x in (565,):
  y=s*(width(x)-26)
  box(x,y,deck+1,23,10,4,3)
  for a in (-12,12):post(x+a,y,deck+5,14,5,10)
  pipe((x-17,y,deck+19),(x+17,y,deck+19),3,10)
 # Enamel draft marks below the bow
 for j in range(5):
  x=630;z=24+j*9
  if vega:factor=.945+.00063*(z-24)
  else:factor=.92+.075*(z-9)/(deck-58)
  def mark(p):return (p,s*(width(p/(.96+.04*factor))*factor+1.8),z)
  pipe(mark(x),mark(x+(13 if j%2==0 else 7)),1.35,1 if not fast else 3,6)
group='11 Marine hardware'
if fast:
 hatch(-264,0,257,52,55)
 hatch(287,0,138,41,46)
 coil(-580,0,100,26)
 ladder(-776,0,7,96,20)
 box(-747,0,95,34,29,6,7)
 for s in (-1,1):
  # Trim around the swept side glazing and roof rails
  for a,b1,z,w in [(-338,198,161,114),(-318,68,239,83)]:
   pipe((a,s*w,z),(b1,s*w,z),2.7,10)
  looprail(-318,56,s*79,257,9)
  post(-467,s*86,314,13,7,12 if s<0 else 13)
  post(-467,s*86,327,3,8,3)
  pipe((-467,s*57,314),(-490,s*67,441),1.6,10)
  box(-743,s*70,110,34,34,29,1,.76,-4)
  for z in range(117,134,5):box(-775,s*70,z,3,19,2,9)
  for x in [-601,-570]:box(x,s*70,132,2,41,2,10)
  for x in range(-336,-235,12):
   box(x,s*121,112,3,4,18,3,.9,6)
  # Forward wipers
  pipe((218,s*53,162),(109,s*26,228),1.8,9)
  pipe((146,s*26,206),(92,s*26,237),2,9)
  cable([(-705,s*119,100),(-656,s*143,39),(-627,s*151,42)],2,15)
  post(-628,s*155,32,49,10,9,16)
  for z in (36,72):post(-628,s*155,z,4,10.5,10)
elif tug:
 ladder(4,-89,332,147,17)
 for s in (-1,1):
  # Companionway and brows above wheelhouse
  looprail(-215,371,s*150,332,62)
  looprail(-215,371,s*150,332,30)
  for x in range(-125,368,98):post(x,s*150,332,62,2,1,8)
  pipe((15,s*134,459),(329,s*134,459),4,10)
  box(-215,s*80,200,12,39,103,0)
  box(-229,s*80,204,3,34,94,1)
  pipe((-232,s*80,263),(-238,s*80,263),18,10,24)
  pipe((-238,s*80,263),(-239,s*80,263),14,4,24)
  box(-235,s*98,232,3,8,4,10)
  for z in (354,389,445,480):post(-113,s*100,z,4,55,6,32)
  post(-113,s*100,489,3,44,3,32)
  post(-113,s*100,492,1,38,9,32)
  ventilator(-401,s*139,163)
  coil(-553,s*75,237,42)
  for x in (-548,-259,30,319,535):
   y=213 if x<500 else 194
   for d in (-1,1):
    pipe((x+44*d,s*(y-21),209),(x+28*d,s*(y+4),128),2.6,15)
  for x in (-645,-488):
   box(x,s*84,180,4,60,44,6)
  post(173,s*141,481,11,7,12 if s<0 else 13)
  post(173,s*141,492,3,8,9)
  pipe((235,s*90,481),(252,s*100,641),1.7,3)
  cable([(93,s*103,543),(130,s*117,510),(255,s*129,481)],1.2,9)
 for y in range(-90,91,60):
  pipe((327,y,375),(339,y-22,445),2,9)
  pipe((336,y-24,421),(341,y-22,453),2,9)
 box(93,0,599,14,88,11,1)
 box(-736,0,105,24,125,30,9)
 for y in (-51,51):
  post(-675,y,163,63,14,0)
  post(-675,y,226,6,18,10)
 pipe((-675,-78,212),(-675,78,212),8,0)
else:
 ladder(-295,-110,137,146,17)
 hatch(-26,54,396,35,32)
 coil(-453,88,196,32)
 coil(363,0,136,35)
 for s in (-1,1):
  looprail(-126,220,s*112,396,14)
  ventilator(-204,s*71,287)
  for x in (-185,-70,45,160,262):
   box(x,s*133,244,36,6,3,10)
  for z in (165,255):pipe((-238,s*130,z),(291,s*130,z),2,10)
  for x in (-554,-356):box(x,s*87,155,4,48,30,6)
  box(-562,s*88,167,4,14,9,10)
  cable([(-115,s*86,541),(-10,s*100,465),(80,s*110,396)],1.15,3)
  pipe((237,s*71,300),(256,s*44,364),2,9)
  pipe((249,s*46,337),(257,s*44,369),2,9)
  for z in (306,368):pipe((-121,s*113,z),(226,s*113,z),2,6)
  post(-119,s*79,544,13,6,5)

group='12 Hull lettering'
# Project the lettering onto each side of the flared hull.
font=b.data.curves.new('Nameplate','FONT')
font.body={'Vega':'ВЕГА','Strizh':'СТРИЖ','Nord':'НОРД'}[vessel]
typeface=font.font=b.data.fonts.load('C:/Windows/Fonts/arialbd.ttf')
font.align_x='CENTER'
font.space_character=1.16
font.resolution_u=4
label=b.data.objects.new('Lettering',font)
scene.collection.objects.link(label)
b.context.view_layer.update()
letters=label.to_mesh()
letters.calc_loop_triangles()
for s in (-1,1):
 verts=[]
 for vert in letters.vertices:
  u,v,_=vert.co
  x=(384 if fast else 175 if tug else 451)+s*u*(42 if fast else 53)
  z=(23 if fast else 60 if tug else 53)+v*(32 if fast else 48)
  factor=(.97+.03*(z-38)/64) if vega else (.92+.075*(z-9)/(deck-58))
  verts.append((x,s*(width(x/(.96+.04*factor))*factor+1.4),z))
 faces=[list(tri.vertices) for tri in letters.loop_triangles]
 mesh(verts,[face[::-1] for face in faces],1 if vega else 3 if fast else 1)
label.to_mesh_clear()
b.data.objects.remove(label,do_unlink=True)
b.data.curves.remove(font)
b.data.fonts.remove(typeface)
