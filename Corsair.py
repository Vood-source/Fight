"""Single solid, stylised pirate deck prop. No moving parts."""
group='21 Corsair'
cx=515 if vega else 492 if fast else 545
base=deck+(17 if vega else 4 if fast else 67)
k=.86 if fast else 1.08 if tug else 1
def local(x,y,z):return (cx+k*x,y*k,base+k*z)
def stroke(a,b,r,c,tip=None,n=18):pipe(local(*a),local(*b),k*r,c,n,None if tip is None else k*tip)
def panel(x,y,z,l,w,h,c,t=1,shift=0):box(*local(x,y,z),k*l,k*w,k*h,c,t,k*shift)
wood=19 if vega else 14 if fast else 7
gold=8
for z in [13,21]:panel(-2,0,z,65,41,7,wood)
for s in [-1,1]:
 for j in range(4):
  panel(7*j-4,33*s,27+8*j,63-9*j,9,7.8,wood)
 for x in [-43,41]:
  stroke((x,39*s,17),(x,53*s,17),17,14,n=24)
  stroke((x,43*s,17),(x,50*s,17),17.6,9,n=24)
  stroke((x,53*s,17),(x,55*s,17),10,19)
  stroke((x,55*s,17),(x,58*s,17),6,gold)
  for a in range(5):stroke((x+12*cos(a*tau/5),53*s,17+12*sin(a*tau/5)),(x+12*cos(a*tau/5),54*s,17+12*sin(a*tau/5)),1.2,9,n=6)
 for x in [-29,36]:
  panel(x,s*42,26,4,1.3,25,9)
  for z in (30,44):stroke((x,s*43,z),(x,s*45,z),2,gold,n=8)
 stroke((0,21*s,59),(0,43*s,59),12,9)
 stroke((0,43*s,59),(0,45*s,59),8,gold)
 stroke((0,45*s,59),(0,47*s,59),5,3)
 for i in range(28):
  def curl(j):return (-49+j*3.4,s*46,41-12*sin(j*3.14159/28))
  stroke(curl(i),curl(i+1),1.7,15,n=6)
def center(x):return (x,0,66+.09*x)
profile=[(-92,2),(-88,9),(-79,10),(-74,6),(-70,16),(-59,25),(-52,27),(-12,25),(28,22),(82,17),(106,17),(120,22),(131,22)]
for (x,r),(X,R) in zip(profile,profile[1:]):stroke(center(x),center(X),r,9,R,36)
for x,r,w in [(-57,28,5),(-47,27,2),(-22,26,3),(10,25,5),(21,24,2),(77,19,3),(105,19,3),(123,23,7)]:
 stroke(center(x),center(x+w),r,gold if x!=21 else 6,n=36)
stroke(center(131),center(132),21,7,n=36)
stroke(center(132),center(133),16,9,n=36)
for side in [-1,1]:
 for j in range(10):
  x=27+j*4.4
  y=side*(21-j*.4)
  stroke((x,y,69+j*.4),(x+3,y,72+j*.4),1.1,gold,n=6)

