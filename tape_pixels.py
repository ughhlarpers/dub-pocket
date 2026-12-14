"""Draw the original Tape Works field recorder at native LCD resolution.
The backdrop is indexed by color and packed in vertical runs for the rotated LCD.
"""
from math import sin, cos, pi, ceil
from pathlib import Path
from random import Random

W,H=400,121
colors=[]; index={}
def color(rgb):
    if rgb not in index:
        index[rgb]=len(colors);colors.append(rgb)
    return index[rgb]
grid=[[0]*W for _ in range(H)]
def put(x,y,c):
    if 0<=x<W and 0<=y<H:grid[y][x]=color(c)
def box(x,y,w,h,c):
    v=color(c)
    for j in range(max(y,0),min(y+h,H)):
        a,b=max(x,0),min(x+w,W)
        if b>a:grid[j][a:b]=[v]*(b-a)
def line(c,*points):
    for (x,y),(a,b) in zip(points,points[1:]):
        dx,dy=abs(a-x),-abs(b-y);sx=1 if x<a else -1;sy=1 if y<b else -1;err=dx+dy
        while True:
            put(x,y,c)
            if x==a and y==b:break
            e=err*2
            if e>=dy:err+=dy;x+=sx
            if e<=dx:err+=dx;y+=sy
def poly(c,*pts):
    for y in range(min(p[1] for p in pts),max(p[1] for p in pts)+1):
        crossings=sorted(a+(y+.5-b)*(e-a)/(f-b) for (a,b),(e,f) in zip(pts,pts[1:]+pts[:1]) if min(b,f)<=y+.5<max(b,f))
        for a,b in zip(crossings[::2],crossings[1::2]):box(ceil(a),y,ceil(b)-ceil(a),1,c)
    line(c,*pts,pts[0])
def oval(x,y,rx,ry,c):
    for a in range(-ry,ry+1):
        dx=round(rx*max(0,1-(a/max(1,ry))**2)**.5)
        box(x-dx,y+a,dx*2+1,1,c)
def outline(x,y,w,h,r,c):
    poly(c,(x+r,y),(x+w-r-1,y),(x+w-1,y+r),(x+w-1,y+h-r-1),(x+w-r-1,y+h-1),(x+r,y+h-1),(x,y+h-r-1),(x,y+r))
def screw(x,y):
    oval(x,y+1,2,2,0x273c3e);oval(x,y,2,2,0xafa58a);line(0x575f5b,(x-1,y+1),(x+1,y-1))
rng=Random(8119)
# A worn walnut desk with a cable coiled around the recorder's carry strap.
box(0,0,W,H,0x49323a)
for y in range(0,H,4):
    pts=[];p=rng.random()*6
    for x in range(-5,412,12):
        pts.append((x,y+round(2*sin(x/33+p)+sin(x/19+p))))
    line(rng.choice([0x593b3c,0x513638,0x65413c,0x402d35]),*pts)
for x,y,k in [(14,43,10),(384,89,17),(9,108,9)]:
    for j in range(3):
        pts=[(round(x+(k-j*3)*cos(t*pi/16)),round(y+(k-j*3)*.37*sin(t*pi/16))) for t in range(33)]
        line(0x755041,*pts)
cord=[(374,100),(389,106),(397,102),(399,96),(396,87),(384,83),(378,76),(378,71),(385,68),(398,70)]
for off,c in [(2,0x2b232c),(1,0x20242a),(0,0x8a6b58)]:
    line(c,*[(x,y+off) for x,y in cord])
# Leather case, hand-stitched sidewalls, and the raised enamel face.
outline(18,8,367,111,8,0x30252c);outline(15,4,366,112,8,0x593933)
outline(16,3,361,109,7,0x98634b);outline(19,5,355,105,6,0x6d453a)
for x in range(24,367,7):box(x,6,3,1,0xcd9f74);box(x,108,3,1,0xbc8866)
for x in [18,372]:
    for y in range(13,106,6):box(x,y,1,3,0xb98363)
outline(24,9,341,96,5,0x33393d);outline(25,8,339,95,4,0xb3ac93)
outline(27,10,335,91,3,0x6c827a);outline(28,11,331,88,2,0x94a194)
# Cool brushed sheet with abrasions, fasteners and the inset motor plate.
for _ in range(125):
    x=rng.randrange(32,354);y=rng.randrange(13,97)
    box(x,y,rng.randrange(1,6),1,rng.choice([0x9eaa9b,0x8c998d]))
outline(35,14,208,83,5,0xb1b6a0);outline(36,15,206,80,4,0x5f7975);outline(38,16,202,76,3,0x819790)
for x,y in [(30,13),(356,14),(30,97),(355,97),(41,20),(236,20)]:screw(x,y)
# A mechanical footage counter, set into the cast transport bridge.
outline(121,34,32,17,3,0x58726d);outline(122,34,30,15,2,0xb1b8a1)
box(124,36,26,10,0x344a4b)
for i in range(3):
    box(126+8*i,37,6,8,0x536260);box(126+8*i,38,6,1,0x65726a)
for x in (124,150):put(x,48,0x5a6a60)
# Fine etched motor guides and scratches around the removable faceplate.
line(0x6c837b,(122,58),(129,58),(132,55),(145,55))
for x in range(126,151,3):box(x,64,1,1 if x%2 else 3,0x60766d)
line(0xb2b9a2,(45,87),(54,84),(59,84))
# Motor shadows and polished flanges; moving spools cover the dark wells.
for cx,cy in [(85,48),(189,48)]:
    oval(cx+2,cy+3,34,31,0x647a72);oval(cx,cy+1,33,31,0x425b59);oval(cx,cy,32,30,0xd1ccad)
    oval(cx,cy,30,28,0x394d4d)
# VU glasses have slightly barrel-shaped corners, warm paper, printed scale.
for mx,letter in [(250,0),(301,1)]:
    outline(mx,20,49,34,4,0x435854);outline(mx+1,19,47,33,3,0xd3c9a7)
    outline(mx+2,20,45,30,3,0x676b5c);outline(mx+4,22,41,25,2,0xe4d1a2)
    poly(0xf4dfb2,(mx+5,23),(mx+39,23),(mx+34,26),(mx+4,31))
    for j in range(11):
        a=(-137+j*9.4)*pi/180
        x=mx+24;y=47
        line(0xad5f45 if j>7 else 0x625e4b,(round(x+21*cos(a)),round(y+21*sin(a))),(round(x+(18 if j%2==0 else 19)*cos(a)),round(y+(18 if j%2==0 else 19)*sin(a))))
    box(mx+8,46,6,1,0xbaa985)
# Tape head shroud and the transport keys.
outline(108,76,57,16,3,0x495d59);outline(110,76,53,13,2,0xc2c5ad)
box(114,78,44,2,0xdedcc0);box(114,86,45,2,0x8c9f95)
for x in (114,156):screw(x,82)
box(120,80,29,6,0x65776e);box(122,80,24,2,0x9fa99a)
for x in (128,138):box(x,81,2,5,0x454f50)
box(129,81,1,4,0xddd6b7);box(139,81,1,4,0xdad3b7)
for i in range(5):
    x=248+i*20
    outline(x,81,16,13,2,0x4c5c56);box(x+1,82,14,8,0xd5cbb0 if i<4 else 0xb77561)
    box(x+2,82,12,1,0xf1e2c3);box(x+2,90,12,1,0x9c9987)
for k,px in enumerate((255,275,295,315,335)):
    if k==0:box(px-2,85,4,3,0x677268)
    elif k==1:poly(0x557269,(px-2,84),(px+2,86),(px-2,88))
    elif k==2:line(0x617567,(px+2,84),(px-1,86),(px+2,88))
    elif k==3:box(px-2,84,1,4,0x62746c);box(px+1,84,1,4,0x62746c)
    else:oval(px,86,2,2,0x783e3b)
for i in range(8):
    x=250+i*4;box(x,57,2,11,0x637b74);box(x+1,57,1,9,0x415f5b)
# A strip of masking tape with uneven torn deckled ends.
poly(0xafac94,(286,59),(344,56),(349,59),(347,68),(291,72),(287,68))
poly(0xe8dbb3,(285,57),(342,54),(347,57),(345,66),(290,70),(286,67),(288,65),(285,63))
line(0xc9bc9a,(289,68),(318,66),(344,64))
# A cable jack, two strap studs and the brown stitched carry handle on the left.
for x,y in [(18,29),(18,83)]:
    oval(x,y,4,4,0x4a3732);oval(x-1,y-1,3,3,0xd0b48a)
line(0x34282e,(16,29),(9,36),(6,49),(6,65),(11,78),(16,83))
line(0xdfaa75,(14,30),(10,38),(8,50),(8,64),(12,76))
box(377,92,7,6,0xaba78e);box(383,93,7,4,0x444745)
# One vertical run table, decoded only on entry into this visual stage.
runs=[]
for x in range(W):
    y=0
    while y<H:
        c=grid[y][x];end=y+1
        while end<H and grid[end][x]==c:end+=1
        runs.append((x,y,end-y,c));y=end
out=Path(__file__).with_name('tape_pixels.inc')
with out.open('w',encoding='ascii',newline='\n') as f:
    f.write('/* Original Tape Works backdrop, generated by tape_pixels.py. */\nstatic const unsigned tapeInks[]={'+','.join(hex(c) for c in colors)+'};\n')
    f.write('static const struct {unsigned short x;unsigned char y,n,ink;} tapeSpans[]={\n')
    for i in range(0,len(runs),12):f.write(','.join('{%d,%d,%d,%d}'%r for r in runs[i:i+12])+',\n')
    f.write('};\n')
