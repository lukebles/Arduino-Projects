from pathlib import Path
from shapely.geometry import LineString
from shapely.ops import unary_union
import math,json,sys
full="--full" in sys.argv
p=Path(__file__).resolve().parents[1]; d=p/'data'
# CE-150.asm A000-A28A: vector table and strokes transcribed from annotated ROM.
rows='''C0 02 51 12 D3 14 01 52 02 F2 01 56 02 76 52 41
64 12 C4 12 79 42 49 59 62 59 49 42 79 1A F6 A8
00 01 05 0A 13 7F 8B 94 95 99 9D A4 A8 AE B0 B6
B8 BF C4 CA D3 D8 DF E6 E9 F5 FD 07 12 15 19 1C
25 30 36 3D 43 47 4D 52 5C 61 67 6D 72 75 79 7E
84 89 90 96 9E A2 A7 AC B3 BA C1 C7 CB D4 DB E0
E1 E2 E9 F0 F7 FF 05 0D 14 1A 1E 25 2B 2D 35 3B
41 47 4E 52 5C 62 68 6D 76 79 80 84 85 86 87 11
4C 24 51 41 71 61 3C 61 71 41 D1 04 5C 51 A1 79
6B 71 81 CA C0 03 5A 52 CA 01 4A 52 DA 02 56 21
29 7C 14 EC 13 44 1A F4 31 49 52 61 71 C1 13 C4
01 41 51 61 71 C1 11 CC 11 79 42 84 82 84 CC 01
42 61 56 E9 4C 51 82 69 35 C4 11 79 42 81 82 42
81 82 E9 03 56 6B 71 C4 11 79 42 82 83 52 C4 13
A2 A2 A2 A4 A2 F9 4C 52 E4 01 42 81 82 42 81 82
81 79 69 71 F9 11 79 42 84 82 81 82 C9 09 41 51
61 71 13 41 51 61 F1 39 49 52 61 71 41 13 51 61
71 C1 03 5B CB 12 44 12 E4 01 4B DB 02 51 11 51
41 81 82 69 F1 04 63 A4 A2 A4 59 52 61 81 81 C9
54 4A 7A 74 52 E4 43 81 83 43 81 83 F6 0C 11 82
84 82 C9 43 84 83 F6 44 16 64 76 53 C3 56 44 33
21 E3 0A 11 42 73 51 69 62 A4 A2 F9 56 73 44 53
F6 01 42 61 56 41 E2 11 79 41 85 41 E2 56 04 6C
49 FB 44 64 D6 56 7A 4A F6 56 71 7C 71 D6 11 54
A2 A4 A2 D9 56 43 A1 69 E3 0A 7A 55 82 84 82 C9
56 43 A1 A3 41 FB 11 79 42 81 82 A1 A2 F9 02 56
42 E4 16 75 82 49 D5 16 74 7A 4A D4 16 76 4A 51
71 7A D6 51 4C 51 36 51 5C D1 02 53 5A 51 04 71
EA 04 64 51 4C 51 E4 12 7A 56 C2 02 54 5A 04 6A
62 44 32 E4 49 55 61 44 61 75 F9 12 51 4A 7A F1
C0 C0 04 59 53 62 82 81 C9 56 74 4A 41 A2 69 E3
0B 01 59 62 82 82 C9 13 72 83 56 74 5A 61 E9 03
62 A2 A1 A1 E3 02 53 41 62 41 52 49 F9 31 42 83
81 81 81 C9 56 73 49 41 79 F3 02 53 12 D1 79 41
49 54 61 12 C1 56 01 3A 6B 49 FA 02 D6 53 49 79
73 53 49 79 F3 54 72 4A 41 79 F3 01 42 82 82 82
F9 31 55 43 A1 69 E3 03 39 55 63 81 79 C3 54 72
4A FA 11 79 41 49 59 61 59 49 41 F9 14 42 19 74
79 C9 14 73 81 4A 52 F4 14 72 7A 4A D2 14 73 79
49 53 73 79 49 D3 4C 24 FC 39 42 84 72 A2 59 D2
14 44 6C C4 C0 C0 C0 13 49 7A C9'''
rom=bytes.fromhex(rows); assert len(rom)==0x28b
D=[(1,0),(1,1),(0,1),(-1,1),(-1,0),(-1,-1),(0,-1),(1,-1)]
def glyph(c):
 if c==32:return []
 pos=rom[c]+(0 if c<0x3b else 256 if c<0x66 else 512); x=y=0; direction=0; segments=[]
 def step(di,n,draw):
  nonlocal x,y,direction
  a,b=D[di]; xx,yy=x+a*n,y+b*n
  if draw and n:segments.append(LineString([(x,y),(xx,yy)]))
  x,y,direction=xx,yy,di
 for v in rom[pos:]:
  k=v>>6; di=(v>>3)&7; n=v&7
  if v==0xc0:break
  if k==2:
   t=-1 if v&32 else 1
   step((direction+t)%8,1,True);step((direction+t)%8,n,True)
  else:step(di,n,k!=0)
  if k==3:break
 return segments
# 0.62 unit radius, chamfered joins, square-ish cap made with bevel buffer union.
# Merge consecutive pen-down segments into polylines before buffering to avoid gaps.
from shapely.ops import linemerge
shapes={}; rings={}
for c in range(32,127 if full else 91):
 seg=glyph(c)
 if not seg: rings[c]=[];continue
 merged=linemerge(seg)
 paths=[merged] if merged.geom_type=="LineString" else list(merged.geoms)
 shape=unary_union([l.buffer(.62,cap_style=2,join_style=2,mitre_limit=1.7) for l in paths]).simplify(.09,preserve_topology=True)
 shapes[c]=shape
 polys=[shape] if shape.geom_type=='Polygon' else list(shape.geoms)
 rr=[]
 for poly in polys:
  for ring in [poly.exterior,*poly.interiors]:
   points=[]
   for x,y in ring.coords:
    xy=(round((x+1.25)*8),round((y+2.25)*8))
    if not points or points[-1]!=xy: points.append(xy)
   if len(points)<4:continue
   if points[0]!=points[-1]:points.append(points[0])
   assert all(0<=v<=78 for pt in points for v in pt),(c,points)
   rr.append(points)
 rings[c]=rr
print('bounds',min(x.bounds[0] for x in shapes.values()),max(x.bounds[2] for x in shapes.values()),min(x.bounds[1] for x in shapes.values()),max(x.bounds[3] for x in shapes.values()))
print('max points',max(sum(len(r)+1 for r in rr) for rr in rings.values()),'max ring chars',max(2*len(r) for rr in rings.values() for r in rr))
maxcross=0
for rr in rings.values():
 for x in [v/20+.0001 for v in range(1041)]:
  n=sum(min(a,c)<=x<max(a,c) for ring in rr for (a,b),(c,d1) in zip(ring,ring[1:]))
  assert n%2==0
  maxcross=max(maxcross,n)
assert maxcross<=17
print('max intersections',maxcross)
print('coordinate range',min(v[0] for rr in rings.values() for r in rr for v in r),max(v[0] for rr in rings.values() for r in rr for v in r),min(v[1] for rr in rings.values() for r in rr for v in r),max(v[1] for rr in rings.values() for r in rr for v in r))
# Encode coordinate pairs as ASCII 40..118; all strings quoted. use fixed glyph envelope
# with y=0 corresponding to -2.25, x=0 to -1.25; 8.5 units tall overall.
lines='''10 REM BANNER - CE150 VECTOR FONT
20 CLEAR :DIM T$(0)*80:DIM D$(0)*80
30 DIM A(36),B(36),E(8)
40 TEXT :CSIZE 1:WAIT 0
50 INPUT "TESTO";T$(0)
60 IF LEN T$(0)=0 THEN 50
70 INPUT "ALTEZZA MM 5-40";H
80 IF H<5 OR H>40 THEN 70
90 H=H*5/(O-G)
100 INPUT "LARGHEZZA % 50-150";W
110 IF W<50 OR W>150 THEN 100
120 W=H*W/100
125 WAIT 100
130 PRINT "1 VUOTO SOTTILE"
140 PRINT "2 VUOTO SPESSO"
150 PRINT "3 PIENO SOTTILE"
160 PRINT "4 PIENO SPESSO"
165 WAIT 0
170 INPUT "STILE 1-4";S
180 IF S<1 OR S>4 OR S<>INT S THEN 170
190 P=3:F=0
200 IF S<3 THEN 240
210 INPUT "PASSO 1-10";P
220 IF P<1 OR P>10 OR P<>INT P THEN 210
230 INPUT "PENNA INTERNO 0-3";F:IF F<0 OR F>3 OR F<>INT F THEN 230
240 INPUT "PENNA BORDO 0-3";C
250 IF C<0 OR C>3 OR C<>INT C THEN 240
260 INPUT "STAMPA 1=SI";Z:IF Z<>1 THEN END
270 LF 2:GRAPH :GLCURSOR (0,0):SORGN
280 FOR I=1 TO LEN T$(0)
290 K=ASC MID$(T$(0),I,1)
300 IF K<32 OR K>126 THEN K=63
310 RESTORE 2000:N=0
320 FOR J=32 TO K
330 READ R:IF R=0 THEN 390
340 FOR Q=1 TO R:READ D$(0)
350 IF J<>K THEN 380
360 FOR L=1 TO LEN D$(0) STEP 2
365 A(N)=(ASC MID$(D$(0),L,1)-40)*W+2
370 B(N)=(ASC MID$(D$(0),L+1,1)-40-G)*H+4:N=N+1:NEXT L
375 A(N)=-1:B(N)=0:N=N+1
380 NEXT Q
390 NEXT J
400 IF N=0 THEN 790
410 IF S<3 THEN 610
420 COLOR F
430 FOR U=2 TO INT (52*W+2) STEP P
440 M=0:V=U+.001
450 FOR J=0 TO N-2
460 IF A(J)<0 OR A(J+1)<0 THEN 510
470 X=A(J):Y=A(J+1)
480 IF V<X AND V<Y THEN 510
490 IF V>=X AND V>=Y THEN 510
500 E(M)=B(J)+(V-X)*(B(J+1)-B(J))/(Y-X):M=M+1
510 NEXT J
520 IF M<2 THEN 600
530 FOR J=0 TO M-2:FOR K=J+1 TO M-1
540 IF E(J)>E(K) THEN Z=E(J):E(J)=E(K):E(K)=Z
550 NEXT K:NEXT J
560 IF INT ((U-2)/P)-2*INT ((U-2)/P/2)=1 THEN 585
570 FOR J=0 TO M-2 STEP 2:GOSUB 900:NEXT J:GOTO 600
585 FOR J=M-2 TO 0 STEP -2:GOSUB 920:NEXT J
600 NEXT U
610 COLOR C
620 X=0:Y=0:GOSUB 950
630 IF S=1 OR S=3 THEN 790
640 X=1:Y=0:GOSUB 950
650 X=-1:Y=0:GOSUB 950
660 X=0:Y=1:GOSUB 950
670 X=0:Y=-1:GOSUB 950
790 GLCURSOR (0,-INT (52*W+4.5)):SORGN
800 NEXT I
810 GLCURSOR (0,-10):TEXT :COLOR 0:CSIZE 1:LF 2:BEEP 1:END
900 LINE (INT (E(J)+.5),-U)-(INT (E(J+1)+.5),-U),0,F:RETURN
920 LINE (INT (E(J+1)+.5),-U)-(INT (E(J)+.5),-U),0,F:RETURN
950 FOR J=0 TO N-2
960 IF A(J)<0 OR A(J+1)<0 THEN 980
970 LINE (INT (B(J)+X+.5),-INT (A(J)+Y+.5))-(INT (B(J+1)+X+.5),-INT (A(J+1)+Y+.5)),0,C
980 NEXT J:RETURN
'''
# Shape height nominal 68 grid ticks; use actual max quantized Y later check
# Each glyph: count followed by ring strings, one data line per ring.
# Calculate nominal cap-height bounds, extending only for characters that exceed them.
def metric(c,mode):
 pts=[v[1] for ring in rings[c] for v in ring]
 return (min(pts) if mode=='min' else max(pts)) if pts else (13 if mode=='min' else 71)
def metstr(lo,hi,mode):return ''.join(chr(40+metric(c,mode)) for c in range(lo,hi+1))
pre='81 G=13:O=71:FOR I=1 TO LEN T$(0):K=ASC MID$(T$(0),I,1)\n'
if not full:pre+='82 IF K>=97 AND K<=122 THEN K=K-32\n83 IF K<32 OR K>90 THEN K=63\n'
else:pre+='83 IF K<32 OR K>126 THEN K=63\n84 IF K>90 THEN 87\n'
pre+=f'85 X=ASC MID$("{metstr(32,90,"min")}",K-31,1)-40\n86 Y=ASC MID$("{metstr(32,90,"max")}",K-31,1)-40'
if full:
 pre+=':GOTO 89\n'+f'87 X=ASC MID$("{metstr(91,126,"min")}",K-90,1)-40\n88 Y=ASC MID$("{metstr(91,126,"max")}",K-90,1)-40'
pre+='\n89 IF X<G THEN G=X\n891 IF Y>O THEN O=Y\n892 NEXT I\n'
# Renumber these two lines before line 90 (all subsequent lines moved 1000? Instead use 89 with separate conditions via GOSUB).
pre=pre.replace('89 IF X<G THEN G=X\n891 IF Y>O THEN O=Y\n892 NEXT I\n','89 GOSUB 990:NEXT I\n')
lines=lines.replace('90 H=H*5/(O-G)',pre+'90 H=H*5/(O-G)')
lines+='990 IF X<G THEN G=X\n991 IF Y>O THEN O=Y\n992 RETURN\n'
num=2000
for c,rr in rings.items():
 parts=[str(len(rr))]
 for ring in rr:
  st=''.join(chr(v+40) for pt in ring for v in pt)
  assert len(st)<=80
  parts.append('"'+st+'"')
 lines+=f'{num} DATA '+','.join(parts)+'\n';num+=10
if not full:
 lines=lines.replace('300 IF K<32 OR K>126 THEN K=63','295 IF K>=97 AND K<=122 THEN K=K-32\n300 IF K<32 OR K>90 THEN K=63')
(d/('BANNER-ESTESO.bas' if full else 'BANNER.bas')).write_text(lines)
# Preview file generated independently of BASIC interpreter, using exact quantized polygons.
import matplotlib;matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.path import Path as MP
from matplotlib.patches import PathPatch
from shapely.geometry import Polygon,LineString as LS
fig,ax=plt.subplots(figsize=(12,5));ax.set_aspect('equal'); ax.axis('off')
for i in range(4):
 for j,c in enumerate('SHARP PC-1500A'):
  rr=rings[ord(c)]; verts=[]; codes=[]
  for r in rr:
   verts.extend([(j*6.7+x/8,i*-9+y/8) for x,y in r]); codes.extend([MP.MOVETO]+[MP.LINETO]*(len(r)-2)+[MP.CLOSEPOLY])
  if verts:
   patch=PathPatch(MP(verts,codes),facecolor='none',edgecolor='#252525',linewidth=.65 if i%2==0 else 2.0)
   ax.add_patch(patch)
   if i>=2:
    for u in range(0,53,3):
     x=u+.001; vals=[]
     for r in rr:
      for (a,b),(c1,d1) in zip(r,r[1:]):
       if min(a,c1)<=x<max(a,c1):vals.append(b+(x-a)*(d1-b)/(c1-a))
     vals.sort()
     for lo,hi in zip(vals[::2],vals[1::2]):ax.plot([j*6.7+u/8]*2,[i*-9+lo/8,i*-9+hi/8],color='#255b9b',lw=.55,zorder=.5)
 ax.text(-1.5,i*-9+4,str(i+1),ha='right',va='center',fontsize=12)
ax.autoscale_view();fig.tight_layout();fig.savefig(p/('BANNER-ESTESO_anteprima.png' if full else 'BANNER_anteprima.png'),dpi=180,bbox_inches='tight');plt.close(fig)
