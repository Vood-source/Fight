"""Blender 5.3. Reuse Vega's mesh helper functions and binary exporter."""
from pathlib import Path
src=Path(__file__).with_name('Ship.py').read_text(encoding='utf-8-sig')
prefix=src.split("group='01 Hull'")[0]
export=src[src.index('# Coordinates in game'):]
for vessel in ['Strizh','Nord']:
 fast=vessel=='Strizh'
 scheme=['f1f3ea','112f44','10b4a1'] if fast else ['1d3841','f1d799','d96c23']
 exec(prefix.replace("'233549','e6e9df','cc4423'",','.join(repr(x) for x in scheme)))
 group='01 Hull'
 stations=[(-720,134),(-610,157),(-230,164),(105,156),(422,124),(620,80),(805,3)] if fast else [(-746,139),(-653,193),(-450,200),(350,200),(578,178),(711,123),(774,48)]
 curves=fair(stations)
 def rim(z,a):
  return [(x*(.96+.04*a),s*y*a,z) for s in (-1,1) for x,y in (curves if s==-1 else curves[::-1])]
 deck=99 if fast else 162
 rings=[(-128,.46),(-54,.81),(9,.92),(deck-49,.995),(deck-35,1),(deck-21,1),(deck-11,1.016),(deck,1)]
 for i,c in enumerate([3,3,0,2,0,3,6]):band(rim(*rings[i]),rim(*rings[i+1]),c,False)
 skin_faces=len(parts[group][1])
 mesh(rim(deck,1),[(j,j+1,2*len(curves)-2-j,2*len(curves)-1-j) for j in range(len(curves)-1)],6)
 mesh(rim(-128,.46),[(2*len(curves)-1-j,2*len(curves)-2-j,j+1,j) for j in range(len(curves)-1)],3)
 for s in [-1,1]:
  for (x,y),(xx,yy) in zip(stations,stations[1:]):
   pipe((x,s*y,deck-15),(xx,s*yy,deck-15),6 if fast else 13,3)
   for z in ([39] if fast else [38,73]):
    pipe((x,s*y*.92,deck+z),(xx,s*yy*.92,deck+z),2.3,6 if fast else 1)
   for i in range(3):
    f=i/3
    post(x+(xx-x)*f,s*.92*(y+(yy-y)*f),deck,z,2.1,6 if fast else 1)
  for x in [-573,491]:
   for i in [-1,1]:
    post(x+i*18,s*87,deck,19,6,3)
    post(x+i*18,s*87,deck+19,3,9,6)
  for y in [55,105]:box(-724 if fast else -749,s*y,deck-31,5,11,6,5)
 if fast:
  group='02 Swept cockpit'
  coaming(-38,99,388,124,39,0,-332,187,94,.94,7)
  coaming(-59,138,301,115,22,2,-332,187,94,.97,-10)
  
  box(-129,0,240,226,91,9,1,.97)
  box(-132,0,249,222,90,8,0,.96)
  for s in [-1,1]:
   for x in [-346,-208,-88,48,202]:
    pipe((x,s*114,160),(-126+(x+69)*.72,s*83,240),5,1)
   for x in [-89,-10,69]:box(x,s*120,107,30,4,19,1)
   pipe((-389,s*118,140),(-467,s*92,304),8,0)
   pipe((-501,s*119,99),(-467,s*92,304),7,1)
   box(-587,s*70,99,85,54,30,1,.9)
   for x in range(-635,-544,12):box(x,s*70,129,3,38,3,6)
   box(-738,s*70,8,31,37,96,9,.8,-9)
   box(-744,s*70,104,28,30,12,2)
   for x in ([447,517,587] if s<0 else []):
    box(x,0,100,19,55,3,0)
   for x in [-500,-457,-414]:pipe((x,s*158,19),(x+50,s*164,79),9,2)
  box(-467,0,302,17,101,12,1)
  post(-467,0,314,34,21,0,16,15)
  post(-467,0,348,59,3,6)
  post(-467,0,407,10,5,5)
  for y in [-65,65]:
   pipe((215,y,159),(78,y*.72,240),4,1)
  box(-91,0,257,93,62,3,1)
  for s in [-1,1]:box(-91,s*67,257,132,5,3,2)
 else:
  group='02 Bridge'
  box(76,0,162,326,154,26,2)
  box(76,0,188,298,148,128,1,.93,6)
  coaming(82,316,323,160,16,2,34,311,110)
  coaming(174,332,153,128,43,0,34,311,110)
  
  box(174,0,459,183,148,15,2)
  box(174,0,474,180,146,7,1)
  for s in [-1,1]:
   for x in range(-160,350,79):
    box(x,s*145,231,28,5,50,0)
    box(x,s*151,236,23,3,40,4)
   for x in range(25,338,60):
    pipe((x,s*121,375),(174+(x-174)*1.08,s*131,459),5,0)
   for y in [-112,-65,65,112]:
    pipe((174+s*151,y,375),(174+s*164,y*1.08,459),5,0)
   post(-113,s*100,332,87,52,2,32)
   post(-113,s*100,419,25,53,1,32)
   post(-113,s*100,444,45,54,9,32)
   for x in [-548,-259,30,319,535]:
    y=213 if x<500 else 194
    pipe((x,s*(y-24),deck+60),(x,s*y,deck-15),3,6)
    for i in range(20):
     def tyre(k):return (x+45*cos(tau*k/20),s*y,94+45*sin(tau*k/20))
     pipe(tyre(i),tyre(i+1),14,9)
   life(-317,s*187,218)
   box(-568,s*84,162,94,58,66,11)
   box(-568,s*84,228,99,61,9,0)
   post(222,s*87,481,31,20,0)
   post(222,s*87,512,15,18,1)
  group='03 Navigation'
  post(93,0,481,152,13,6,12,6)
  for z,w in [(540,105),(596,64),(627,46)]:box(93,0,z,9,w,6,1)
  post(93,0,633,39,4,3)
  post(93,0,672,12,6,5)
  for s in [-1,1]:
   pipe((93,s*82,481),(93,0,596),4,6)
   post(93,s*91,546,61,2,3)
   for x in [-285,-330,-375]:box(x,s*94,162,15,40,46,6)
  post(545,0,162,16,62,3)
  post(545,0,178,42,44,2)
  post(545,0,220,10,50,6)
 exec((path/'Refit.py').read_text(encoding='utf-8-sig'))
 exec((path/'Bridge.py').read_text(encoding='utf-8-sig'))
 exec(export.replace("Vega.",vessel+"."))
