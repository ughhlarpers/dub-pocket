"""Original Tide Pool pixel art for the 400 x 121 theatre window.

All contours and sprite poses are drawn at native pixel resolution. Run from any
directory to regenerate tidepool_pixels.inc. Requires only Python 3.
"""
from math import sin, cos, pi, sqrt, floor, ceil
from pathlib import Path
from random import Random

# Shared materials keep the twilight water, mineral shelves, foliage and animal
# bodies readable at 1:1. Zero is sprite transparency.
COLORS = (
    0x000000, 0x19233a, 0x203447, 0x254957, 0x295b64, 0x337176, 0x458987,
    0x63a39a, 0x88bab0, 0xb5cdb2, 0xe2dfba, 0xffe0a2, 0x434356,
    0x57566a, 0x726a75, 0x8d7c7a, 0xac9689, 0xccb69d, 0x464353, 0x555748,
    0x637458, 0x8d995e, 0xb4b174, 0x314d50, 0x41685c, 0x588265, 0x80a774,
    0xb3b584, 0x613f59, 0x814b63, 0xa85867, 0xc56c71, 0xe38a79, 0xf6aa85,
    0xffc89e, 0xf3d6b1, 0x955d55, 0xac7056, 0xca8d5d, 0xe2a96a,
    0x435066, 0x596c7a, 0x81939b, 0xafbdba, 0xe1e2cb,
)

class Canvas:
    def __init__(self,w,h):
        self.w,self.h=w,h
        self.rows=[bytearray(w) for _ in range(h)]
    def pix(self,x,y,c):
        x,y=round(x),round(y)
        if 0<=x<self.w and 0<=y<self.h:self.rows[y][x]=c
    def span(self,x0,x1,y,c):
        x0,x1,y=round(x0),round(x1),round(y)
        if not 0<=y<self.h:return
        x0=max(0,x0);x1=min(self.w-1,x1)
        if x1>=x0:self.rows[y][x0:x1+1]=bytes([c])*(x1-x0+1)
    def line(self,pts,c):
        for (x,y),(ex,ey) in zip(pts,pts[1:]):
            dx,dy=ex-x,ey-y;n=max(1,ceil(max(abs(dx),abs(dy))))
            for i in range(n+1):self.pix(x+dx*i/n,y+dy*i/n,c)
    def poly(self,pts,c):
        for y in range(ceil(min(a[1] for a in pts)),1+floor(max(a[1] for a in pts))):
            edges=[]
            for (x0,y0),(x1,y1) in zip(pts,pts[1:]+pts[:1]):
                if min(y0,y1)<=y+.05<max(y0,y1):
                    edges.append(x0+(x1-x0)*(y+.05-y0)/(y1-y0))
            edges.sort()
            for left,right in zip(edges[::2],edges[1::2]):self.span(ceil(left),floor(right),y,c)
        self.line(pts+[pts[0]],c)
    def oval(self,x,y,rx,ry,c):
        if rx<=0 or ry<=0:return
        for dy in range(-ry,ry+1):
            d=floor(rx*sqrt(max(0.,1-(dy/ry)**2)))
            self.span(x-d,x+d,y+dy,c)
    def paste(self,img,x,y):
        for dy,row in enumerate(img.rows):
            for dx,v in enumerate(row):
                if v:self.pix(x+dx,y+dy,v)

def rock(c,x,y,w,h,tones,seed):
    """Flat sedimentary cap, lit broken flank, dark seam and thin strata."""
    a,b,d,e,f=tones;r=Random(seed)
    pts=[(.02,.58),(.09,.32),(.27,.20),(.36,.04),(.59,.04),(.67,.12),
         (.78,.11),(.96,.37),(1,.69),(.86,.91),(.58,1),(.18,.93),(0,.72)]
    def path(points):return [(x+u*w,y+v*h) for u,v in points]
    c.poly(path(pts),a)
    c.poly(path([(.02,.58),(.10,.34),(.29,.23),(.37,.07),(.58,.07),(.65,.14),
                 (.78,.13),(.92,.36),(.78,.45),(.46,.45),(.28,.60),(.11,.62)]),d)
    c.poly(path([(.03,.60),(.28,.62),(.48,.47),(.78,.48),(.89,.44),(.82,.66),
                 (.56,.73),(.28,.85),(.08,.78)]),b)
    c.poly(path([(.11,.35),(.29,.24),(.38,.09),(.52,.09),(.49,.18),(.36,.21),(.27,.33)]),e)
    c.line(path([(.11,.35),(.26,.27),(.33,.25)]),f)
    c.line(path([(.25,.73),(.43,.63),(.59,.61),(.70,.55)]),d)
    c.line(path([(.60,.26),(.57,.33),(.49,.35),(.45,.44),(.39,.46)]),b)
    for _ in range(int(w*h/126)):
        px,py=round(x+w*r.uniform(.16,.82)),round(y+h*r.uniform(.19,.7))
        if 0<=px<c.w and 0<=py<c.h and c.rows[py][px] in (b,d):
            c.span(px,px+r.randrange(1,4),py,e if r.random()<.38 else b)

def limpet(c,x,y,scale=1):
    c.poly([(x-4*scale,y),(x-3*scale,y-2*scale),(x,y-4*scale),(x+3*scale,y-2*scale),(x+5*scale,y)],12)
    c.poly([(x-3*scale,y-1),(x,y-3*scale),(x+3*scale,y-1)],17)
    c.line([(x-1,y-2*scale),(x-2*scale,y-1)],15)
    c.pix(x,y-3*scale,10)

def fan_shell(c,x,y,size):
    # Convex fluted fan shell, hinge tucked into the silt.
    points=[]
    for i in range(33):
        a=pi*(.10+.80*i/32)
        r=size*(.93+.065*cos(20*a))
        points.append((x+r*cos(a),y-r*sin(a)))
    c.poly([(x-3,y+1),*points,(x+3,y+1)],36)
    c.poly([(x-2,y),*[(x+(xx-x)*.93, yy+.6) for xx,yy in points],(x+2,y)],38)
    for i in range(1,10):
        a=pi*(.1+.08*i)
        c.line([(x,y),(x+size*.84*cos(a),y-size*.84*sin(a))],37)
        c.line([(x+size*.3*cos(a)+1,y-size*.3*sin(a)),(x+size*.82*cos(a)+1,y-size*.82*sin(a))],39)
    c.line([(x-3,y+1),(x+1,y+2),(x+4,y)],17)

def star(c,x,y,r,angle):
    pts=[]
    for i in range(10):
        a=angle+pi*i/5
        reach=r if i%2==0 else r*.39
        pts.append((x+cos(a)*reach,y+.61*sin(a)*reach))
    c.poly([(u+1,v+2) for u,v in pts],18);c.poly(pts,36)
    c.poly([(x+(u-x)*.88,y+(v-y)*.84-.5) for u,v in pts],38)
    for i in range(0,10,2):
        u,v=pts[i];c.line([(x,y),(x+(u-x)*.72,y+(v-y)*.72)],39)
        for k in (3,6):c.pix(x+(u-x)*k/10,y+(v-y)*k/10-1,17)

def grass(swing,mini=False):
    c=Canvas(74,74)
    specs=[(34,60,-26,41,6),(34,62,-19,46,7),(34,66,-9,59,6),
           (34,66,1,49,6),(34,65,17,61,6),(34,69,24,49,7),(36,67,28,32,5),(34,68,-23,24,6)]
    for j,(x,y,dx,h,w) in enumerate(specs):
        curve=[];lhs=[];rhs=[]
        for i in range(28):
            t=i/27
            width=(sin(pi*t)**.67)*w*.55
            xx=x+dx*t+sin(2*pi*t+j*.77)*4*t+swing*t*t*1.65
            yy=y-h*t+sin(t*pi)*abs(dx)*.16
            curve.append((xx,yy));lhs.append((xx-width,yy));rhs.append((xx+width,yy))
        c.poly(lhs+rhs[::-1],23 if j%3==0 else 24)
        c.poly(curve+rhs[::-1],24 if j%3==0 else 25)
        c.line(lhs[6:22],25 if j%3==0 else 26)
        if j%2:c.line(curve[14:24],26)
    # A sprig of bladder wrack breaks the broad-leaf silhouette.
    for rootx,rooty,dx,dy in ((26,68,-15,-37),(30,68,6,-29)):
        bend=swing*1.25
        def stem(t):return (rootx+dx*t+bend*t*t+sin(t*5)*2,rooty+dy*t)
        c.line([stem(i/12) for i in range(13)],24)
        for j in range(2,7):
            t=j/8;xx,yy=stem(t);sign=-1 if j%2 else 1
            bx=round(xx+sign*(5-j*.33));by=round(yy-3)
            c.line([(xx,yy),(bx,by)],25);c.oval(bx,by,2,3,25);c.pix(bx-1,by-1,27)
    return c

def background():
    c=Canvas(400,121);r=Random(66144)
    # Narrow, pale band of sunset seen through a break in the outcrop.
    for x in range(400):
        wav=sin(x*.024)+.65*sin(x*.046)
        boundaries=(3,6,10,15+wav,22+wav*2,33+wav*2.5,51+wav*3.1,77+wav*1.8)
        for y in range(121):c.pix(x,y,9-sum(y>=lim for lim in boundaries))
    c.poly([(-2,13),(14,7),(32,7),(41,5),(51,5),(55,4),(96,4),(110,6),
            (135,6),(150,11),(192,11),(207,12),(249,12),(277,10),(303,10),(328,5),(341,4),(362,3),(399,3),(401,14)],7)
    c.line([(62,10),(139,10),(147,11),(185,11),(188,12),(233,12)],9)
    c.span(245,274,9,9);c.span(283,300,8,10)
    # Disconnected surface crests and quiet, soft-edged shafts of transmitted light.
    for top,w,deep in [(108,13,42),(133,2,26),(211,18,36),(271,5,47),(306,9,27)]:
        for y in range(13,deep):
            x=top-(y-13)*.62;span=max(1,w*(deep-y)/(deep-13))
            for i in range(round(x),round(x+span)):
                old=c.rows[y][i]
                if old in (3,4,5) and (y%3 or i%3):c.pix(i,y,old+1)
    for i in range(52):
        x=r.randint(44,355);y=r.randint(12,37);w=r.randint(2,15)
        c.span(x,x+w,y,6 if y>21 else 7 if i%5 else 8)
    # Brief bright caustics form branching loops under the shallow surface.
    for x,y,w in ((71,19,33),(113,21,37),(184,18,41),(215,25,30),(268,18,22),(322,22,24)):
        c.line([(x,y),(x+w*.3,y+2),(x+w*.5,y+1),(x+w*.7,y+1),(x+w,y-1)],6)
        c.line([(x+w*.33,y+2),(x+w*.45,y+5),(x+w*.58,y+6)],5)
        c.span(x+3,x+w*.26,y+1,7)
    # Far reef. Shallow slopes at left and right make a vignetting cradle.
    for x in range(400):
        ridge=round(74+7*sin(x*.036)+5*sin(x*.077)+4*sin(x*.17))
        c.span(x,x,ridge,3)
        for y in range(ridge+1,110):c.pix(x,y,2 if y>ridge+7 else 3)
    for i in range(32):
        x=r.randrange(399);y=r.randrange(59,80)
        c.line([(x,y+7),(x-2,y+3),(x-1,y)],3)
    for x in range(400):
        bed=round(90+6*sin(x*.026)+3*sin(x*.080))
        for y in range(bed,121):
            c.pix(x,y,3 if y<bed+2 else 4 if y<bed+4 else 3 if y<bed+9 else 2)
    for _ in range(380):
        x=r.randrange(400);y=r.randrange(86,121)
        if c.rows[y][x] in (2,3,4):c.span(x,x+r.randrange(1,5),y,4 if r.random()<.62 else 5)
    # Kelp in the back is cooler and smaller than the foreground fan.
    g=grass(-1)
    for x,y,fac in ((68,63,.54),(279,57,.62),(190,69,.44)):
        for oy in range(round(g.h*fac)):
            for ox in range(round(g.w*fac)):
                col=g.rows[min(g.h-1,int(oy/fac))][min(g.w-1,int(ox/fac))]
                if col:c.pix(x+ox,y+oy,3 if col<25 else 4)
    # Angular fractured seaward ledges, built in overlapping courses.
    reef=(1,2,3,4,5);stone=(18,12,13,14,15);lit=(12,13,14,15,16)
    for v in ((-50,21,111,48),(11,47,75,39),(-29,67,90,38),(345,17,89,60),(317,52,95,36),(352,71,85,34)):
        rock(c,*v,reef,r.randrange(10000))
    for v in ((-55,0,130,39),(15,1,62,22),(-33,25,75,38),(-7,49,43,32),
              (342,-9,94,38),(372,10,66,50),(-21,91,91,44),(14,110,95,32),
              (354,80,83,42),(327,102,91,34)):
        rock(c,*v,stone if v[1]>16 else lit,r.randrange(10000))
    # Weathered seams, shore moss and scattered limpet colonies on sunlit rock.
    for x,y,w in ((0,15,39),(12,13,26),(28,7,27),(361,6,39),(370,11,28),(4,102,24),(349,108,34)):
        for i in range(w):
            h=r.randrange(1,4);yy=y+round(1.1*sin(i*.32))
            c.span(x+i,x+i,yy,20)
            if i%4<2:c.pix(x+i,yy-1,21)
            if h==3:c.pix(x+i,yy+1,19)
    for x,y in ((11,33),(19,30),(27,32),(42,18),(51,16),(60,17),(362,19),(370,22),(379,20),(20,109)):
        limpet(c,x,y)
    # Palm-sized stones anchor the life at the floor, with low cast shadows.
    for i in range(29):
        x=r.randint(18,375);y=r.randint(89,119);w=r.randint(5,20);h=r.randint(3,8)
        rock(c,x,y,w,h,(1,2,3,4,5),i+611)
    rock(c,136,93,95,26,(1,2,3,5,6),48)
    rock(c,163,92,57,18,(1,3,4,5,6),72)
    rock(c,278,100,64,19,(1,2,3,4,5),91)
    # A small violet urchin wedged into the fissure beneath the right shelf.
    ux,uy=362,92
    for j in range(45):
        a=tau*j/45;length=9+(j*17%7)
        c.line([(ux+cos(a)*4,uy+sin(a)*3),(ux+length*cos(a),uy+length*.63*sin(a))],28 if j%3 else 14)
    c.oval(ux,uy,8,5,28);c.oval(ux-2,uy-1,5,3,29)
    for j in range(15):
        a=j*2.39;c.pix(ux+cos(a)*(j%6),uy+sin(a)*(j%4),14)
    fan_shell(c,111,106,11);fan_shell(c,263,98,8)
    star(c,89,113,16,-.4);star(c,246,115,10,.34)
    return c

def anemone(opening):
    c=Canvas(113,73);cx,cy=55,42
    # The attach point is a pleated red column, with the lighter edge facing
    # the surface. The oral disc sits above it, visible between the tentacles.
    c.oval(cx+2,66,24,5,1)
    c.poly([(34,42),(76,43),(72,51),(70,59),(76,63),(71,67),(59,69),
            (45,69),(34,66),(30,64),(37,59),(38,53)],28)
    c.poly([(35,43),(72,43),(69,55),(65,61),(70,64),(60,66),(45,66),
            (35,64),(40,59),(41,50)],30)
    for j in range(7):
        x=38+j*4
        c.line([(x,48),(x+1,53),(x-1,60),(x-3,64)],31 if j%2 else 29)
    c.line([(36,65),(44,67),(56,68),(66,66)],32)
    # Individually curved, rounded fleshy lobes. Not a symmetric sunburst.
    def arm(base,control,tip,radius,face):
        x,y=base;u,v=control;a,b=tip
        a+=opening*(a-cx)*.035; b-=opening*(1.35 if face<2 else .65)
        pts=[]
        for j in range(18):
            t=j/17
            px=(1-t)**2*x+2*t*(1-t)*u+t*t*a
            py=(1-t)**2*y+2*t*(1-t)*v+t*t*b
            rr=radius*(1-.60*t)+.65*t*t
            pts.append((px,py,rr))
        ramps=((28,29,31,32),(29,30,32,33),(30,31,33,34),(28,30,32,34))
        shadow,body,light,spark=ramps[face]
        for extra,col in ((.9,shadow),(0,body)):
            lhs=[];rhs=[]
            for j,(px,py,rr) in enumerate(pts):
                a=pts[max(j-1,0)];b=pts[min(j+1,len(pts)-1)]
                dx,dy=b[0]-a[0],b[1]-a[1];den=max(.01,sqrt(dx*dx+dy*dy))
                nx,ny=dy/den,-dx/den;w=rr+extra
                lhs.append((px+nx*w,py+ny*w));rhs.append((px-nx*w,py-ny*w))
            c.poly(lhs+rhs[::-1],col)
            px,py,rr=pts[-1];c.oval(round(px),round(py),max(1,round(rr+extra)),max(1,round(rr+extra)),col)
        c.line([(x-.65*r,y-1) for x,y,r in pts[6:15]],light)
        px,py,rr=pts[-1];px,py,rr=round(px),round(py),max(1,round(rr))
        c.oval(px,py,rr,rr,light);c.span(px-1,px,py-1,spark)
    back=[(-17,0,-36,-18,-32,-27,3),(-12,0,-15,-16,-22,-30,3),
          (-6,0,-9,-20,-5,-34,3),(0,0,4,-18,1,-28,3),(7,0,18,-19,14,-32,3),
          (13,0,18,-11,25,-24,3),(17,1,35,-10,33,-21,3),
          (-18,2,-34,-4,-43,-16,3),(21,2,38,-1,44,-13,3)]
    for i,(x,y,u,v,a,b,rr) in enumerate(back):
        arm((cx+x,cy+y),(cx+u,cy+v),(cx+a,cy+b),rr,(i%3==1))
    for i,(x,y,u,v,a,b) in enumerate(((-15,-2,-25,-7,-24,-18),(-5,-3,-13,-8,-12,-23),
                                       (4,-4,10,-9,9,-18),(15,-2,26,-5,29,-14))):
        arm((cx+x,cy+y),(cx+u,cy+v),(cx+a,cy+b),3,1 if i%2 else 2)
    c.oval(cx,cy,29,10,28);c.oval(cx-1,cy-1,27,8,32);c.oval(cx-2,cy-2,22,6,33)
    for j in range(16):
        angle=j*tau/16
        c.line([(cx+11*cos(angle),cy+3*sin(angle)),(cx+22*cos(angle),cy+6*sin(angle))],31)
    c.oval(cx,cy-1,8,3,30);c.oval(cx+1,cy-1,6,1,28)
    c.span(cx-6,cx,cy-3,34)
    front=[(-22,0,-34,-3,-46,-7,3),(-23,2,-38,5,-47,2,3),
           (-18,6,-29,13,-37,9,4),(-13,7,-17,21,-25,16,3),
           (-6,8,-4,19,-10,23,3),(2,8,7,20,3,22,3),
           (10,7,21,14,18,20,3),(16,6,30,12,32,7,4),
           (22,3,39,8,44,0,3),(25,0,37,-2,44,-7,3)]
    for i,(x,y,u,v,a,b,rr) in enumerate(front):
        arm((cx+x,cy+y),(cx+u,cy+v),(cx+a,cy+b),rr,2 if i%3 else 3)
    return c

tau=2*pi

def hermit(pose):
    c=Canvas(52,34)
    c.oval(26,30,20,2,1)
    for i,(x,j) in enumerate(((20,0),(23,2),(25,0),(29,2))):
        c.line([(x,22),(x+2+j,25),(x-2+j+(pose+i)%3,29)],28)
        c.line([(x,23),(x+2+j,25),(x-1+j+(pose+i)%3,28)],37)
    d=min(2,pose)
    c.oval(30+d,21,7,4,36)
    c.line([(32+d,20),(34+d,16),(34+d,14)],38)
    c.line([(35+d,20),(38+d,17),(39+d,15)],38)
    c.oval(34+d,14,1,1,1);c.pix(34+d,13,10)
    c.oval(39+d,15,1,1,1);c.pix(39+d,14,10)
    c.line([(33+d,21),(41+d,18),(47+d,18-pose)],37)
    c.line([(32+d,22),(39+d,19),(45+d,20)],39)
    # Large cheliped with a dark notch between the upper and lower finger.
    clawY=26-pose
    c.line([(31,23),(35,clawY),(39,clawY-1)],37)
    c.poly([(37,clawY),(39,clawY-3),(42,clawY-3),(46,clawY-5),(45,clawY-2),
            (42,clawY),(47,clawY-2),(45,clawY+1),(40,clawY+2)],36)
    c.line([(38,clawY),(40,clawY-2),(43,clawY-2),(46,clawY-4)],33)
    # Striped periwinkle. A low, offset coiling apex, soft growth bands and
    # the dark lip keep the shell legible even in the idle pose.
    c.poly([(6,20),(6,15),(9,12),(11,10),(12,7),(17,6),(20,5),(25,8),(28,9),
            (30,13),(32,16),(32,21),(29,24),(23,25),(14,25),(9,23)],18)
    c.poly([(7,19),(8,15),(12,12),(13,8),(19,7),(24,9),(27,11),(29,14),
            (30,20),(26,23),(18,24),(11,22)],37)
    c.poly([(9,16),(14,12),(14,9),(18,7),(23,9),(27,13),(27,16),(23,18),(16,20),(10,20)],39)
    c.line([(11,16),(16,13),(15,10),(18,8),(22,9),(23,12),(19,15),(16,15),(16,13),(19,12)],36)
    c.line([(11,15),(14,14),(16,12),(16,10),(18,9)],17)
    c.line([(10,20),(16,21),(22,18),(28,16)],36)
    c.line([(11,21),(16,22),(23,19),(28,17)],17)
    c.line([(25,22),(28,21),(30,18),(31,19),(30,22),(28,24)],28)
    c.line([(26,21),(29,18),(30,16)],34)
    return c

def fish(c,x,y,d,length):
    # The eye is a single contrast pixel on a slim fork-tailed silverside.
    def pts(seq):return [(x+d*px*length/13,y+py*max(.65,length/15)) for px,py in seq]
    c.poly(pts([(0,0),(-3,-2),(-8,-2),(-10,-1),(-13,-3),(-12,0),(-13,2),
                (-9,1),(-4,2)]),40)
    c.line(pts([(-10,0),(-6,-1),(-3,-1),(-1,0)]),43)
    c.line(pts([(-8,1),(-4,1),(-2,0)]),42)
    c.line(pts([(-6,-2),(-5,-3),(-3,-1)]),41)
    c.pix(x-d*2,y,1)
    if length>11:c.pix(x-d*3,y-1,44)

def layer_files():
    bg=background()
    grasses=[grass(i) for i in (-4,-2,0,2,4)]
    crowns=[anemone(i) for i in range(5)]
    crabs=[hermit(i) for i in range(4)]
    fishart=Canvas(51,22)
    fish(fishart,27,6,1,14);fish(fishart,44,12,1,11);fish(fishart,21,17,1,8)
    scene=Canvas(400,121);scene.paste(bg,0,0);scene.paste(grasses[2],282,35)
    scene.paste(crowns[2],133,34);scene.paste(crabs[0],44,72);scene.paste(fishart,230,30)
    thumb=Canvas(148,45)
    for y in range(45):
        for x in range(148):
            # Pick the nearest authored source pixel, retaining hard silhouettes.
            thumb.pix(x,y,scene.rows[y*121//45][x*400//148])
    assets={'PoolBed':bg,'PoolCard':thumb,'Minnows':fishart}
    for key,frames in [('Kelp',grasses),('Crown',crowns),('Hermit',crabs)]:
        for i,im in enumerate(frames):assets[key+str(i)]=im
    return assets,scene

def generate():
    target=Path(__file__).with_name('tidepool_pixels.inc')
    assets,scene=layer_files()
    with target.open('w',encoding='ascii',newline='\n') as f:
        f.write('/* Generated from original native-pixel contours in tidepool_pixels.py. */\n')
        f.write('static const unsigned int tideInk[]={'+','.join(hex(i) for i in COLORS)+'};\n')
        for name,img in assets.items():
            spans=[]
            for x in range(img.w):
                y=0
                while y<img.h:
                    ink=img.rows[y][x];end=y+1
                    while end<img.h and img.rows[end][x]==ink:end+=1
                    if ink:spans.append('{%d,%d,%d,%d}'%(x,y,end-y,ink))
                    y=end
            f.write('static const TideRun tide'+name+'[]={\n')
            for i in range(0,len(spans),8):f.write(','.join(spans[i:i+8])+',\n')
            f.write('};\n')
    return scene

if __name__=='__main__':generate()
