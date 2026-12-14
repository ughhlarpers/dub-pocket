"""Author and pack original native-resolution sprites for the Night Orchid stage.
Run with Python 3 to rebuild orchid_pixels.inc. No source photography or fonts.
The contours use pixel coordinates. The packer emits vertical spans for the LCD.
"""
from math import sin, cos, pi, floor, ceil
from pathlib import Path

COLOURS = {
    'edge':0x372d40,'deep':0x67445e,'violet':0x956178,'rose':0xc58494,
    'blush':0xe1a3a5,'shell':0xefbfba,'cream':0xffdcca,'light':0xffeed5,
    'damson':0x592c53,'berry':0x973764,'carmine':0xc55072,'coral':0xe97586,
    'gold':0xffbc63,'pollen':0xffe59c,'root1':0x728681,'root2':0xb5bba3,
    'pine':0x163d3c,'forest':0x23534b,'jade':0x346d5e,'moss':0x4f8770,
    'sage':0x76a187,'vein':0xa0baa0,'clay':0x91594b,'umber':0x613b40,
    'rust':0xb36c50,'ochre':0xd59864,'glaze':0x6caca2,'shadowglaze':0x417779,
    'paleglaze':0xa7cbb4,'brown':0x553a35,'goldmoss':0xb2a773,'patina':0x747b52,
}
INDEX={k:i+1 for i,k in enumerate(COLOURS)}
class Art:
    def __init__(self, inks=None):
        self.pixels={}
        self.inks=INDEX if inks is None else inks
    def line(self,col,*pts):
        for (x,y),(ex,ey) in zip(pts,pts[1:]):
            dx,dy=abs(ex-x),-abs(ey-y);sx=1 if x<ex else -1;sy=1 if y<ey else -1;err=dx+dy
            while True:
                self.pixels[x,y]=self.inks[col]
                if (x,y)==(ex,ey):break
                e=err*2
                if e>=dy:err+=dy;x+=sx
                if e<=dx:err+=dx;y+=sy
    def poly(self,col,*pts):
        edges=list(zip(pts,pts[1:]+pts[:1]))
        for y in range(min(p[1] for p in pts),max(p[1] for p in pts)+1):
            ys=y+.5;cross=sorted(x+(ys-y1)*(x2-x)/(y2-y1) for (x,y1),(x2,y2) in edges if min(y1,y2)<=ys<max(y1,y2))
            for left,right in zip(cross[::2],cross[1::2]):
                for x in range(ceil(left),ceil(right)):self.pixels[x,y]=self.inks[col]
        self.line(col,*pts,pts[0])
    def spot(self,col,*pts):
        for p in pts:self.pixels[p]=self.inks[col]

def sepal(a,omit):
    # Dorsal sepal, then the two lower sepals behind the cheeks.
    shapes=[
      [(-4,1),(-9,-12),(-9,-20),(-5,-25),(-1,-27),(3,-25),(7,-17),(7,-9),(3,2)],
      [(-2,0),(-11,3),(-20,8),(-25,16),(-24,19),(-18,20),(-11,17),(-3,11),(1,4)],
      [(3,0),(13,2),(22,8),(26,15),(23,18),(17,18),(10,14),(2,6)]]
    for i,shape in enumerate(shapes):
        if i==2 and omit:continue
        a.poly('deep',*shape)
        if i==0:
            a.poly('rose',(-4,-23),(-1,-26),(2,-24),(5,-18),(5,-10),(1,-3),(-5,-11),(-8,-18))
            a.poly('blush',(-4,-23),(-1,-25),(2,-22),(3,-15),(0,-8),(-4,-13))
            a.line('shell',(-4,-23),(-1,-25),(1,-24))
            a.line('rose',(-1,-23),(0,-18),(0,-13))
        elif i==1:
            a.poly('rose',(-20,10),(-11,5),(-3,4),(-9,14),(-17,18),(-23,18))
            a.poly('shell',(-21,15),(-17,11),(-10,8),(-8,8),(-15,14),(-21,17))
            a.line('violet',(-23,18),(-17,16),(-10,12),(-7,9))
        else:
            a.poly('rose',(5,3),(13,4),(21,9),(24,14),(22,17),(16,15),(9,10))
            a.poly('blush',(11,6),(17,8),(21,12),(23,15),(19,14),(14,11))
            a.line('violet',(7,6),(16,13),(22,16))

def flower(omit=False):
    a=Art();sepal(a,omit)
    left=[(1,0),(-4,-7),(-10,-13),(-17,-17),(-22,-17),(-27,-14),(-30,-9),(-30,-4),(-28,1),(-24,5),(-16,8),(-10,8),(-4,5)]
    right=[(-1,0),(4,-8),(10,-16),(16,-20),(22,-20),(27,-17),(29,-13),(29,-7),(27,-2),(25,2),(18,6),(10,7),(4,5)]
    a.poly('violet',*left)
    a.poly('shell',(-2,1),(-9,-10),(-16,-15),(-22,-16),(-27,-13),(-29,-8),(-27,-1),(-23,3),(-14,6),(-8,6))
    a.poly('cream',(-7,-4),(-14,-11),(-20,-14),(-24,-13),(-27,-10),(-27,-6),(-24,-3),(-18,1),(-13,1))
    a.poly('blush',(-3,2),(-10,-4),(-17,-6),(-23,-6),(-18,-4),(-11,-1),(-5,4))
    a.line('light',(-27,-10),(-24,-13),(-20,-15),(-17,-14))
    a.line('rose',(-19,4),(-15,3),(-11,3),(-6,2));a.line('cream',(-22,1),(-17,2),(-13,2))
    a.line('rose',(-14,-9),(-9,-7),(-4,-2));a.line('light',(-25,-6),(-23,-4))
    a.poly('deep',*right)
    a.poly('rose',(1,1),(7,-9),(14,-17),(20,-19),(25,-17),(28,-13),(28,-7),(25,-2),(19,3),(12,5),(6,4))
    a.poly('cream',(3,-1),(9,-10),(16,-16),(21,-18),(25,-16),(27,-12),(26,-7),(23,-3),(16,0),(10,1))
    a.poly('light',(10,-10),(16,-16),(20,-18),(24,-16),(25,-14),(21,-14),(14,-10))
    a.poly('shell',(5,1),(11,-5),(19,-10),(25,-11),(24,-8),(18,-6),(11,-1))
    a.line('rose',(8,2),(14,-1),(19,-3));a.line('blush',(5,-1),(10,-7),(16,-11))
    # Arched column and recurved, three-lobed lip: the visual centre.
    a.poly('berry',(-8,0),(-5,-3),(-1,-4),(4,-3),(8,0),(9,5),(6,9),(6,13),(3,18),(0,19),(-3,17),(-5,13),(-6,8),(-9,5))
    a.poly('coral',(-8,1),(-5,-1),(-2,1),(1,4),(1,7),(-3,9),(-7,5))
    a.poly('blush',(2,2),(6,-1),(8,1),(7,5),(4,8),(2,8))
    a.poly('gold',(-4,0),(-2,-2),(2,-2),(5,1),(4,4),(1,6),(-2,5),(-4,3))
    a.line('pollen',(-3,0),(-1,-2),(2,-2),(4,0));a.line('damson',(-2,2),(-1,4),(1,4))
    a.poly('carmine',(-3,8),(0,6),(3,8),(4,13),(2,17),(-1,17),(-3,14))
    a.line('coral',(-2,10),(-1,14),(1,17));a.line('gold',(-1,6),(1,7),(2,8))
    a.spot('berry',(-8,-2),(-11,-3),(-11,0),(-14,-1),(8,-3),(12,-5),(9,-1),(14,-4),(7,3))
    a.spot('pollen',(1,0),(2,1),(-5,3))
    return a

def blade(length, rise, drop, thick, folded=False):
    a=Art();upper=[];lower=[];rib=[]
    for i in range(length+1):
        t=i/length;bulge=sin(pi*t)**.68
        mid=int(-rise*sin(t*pi/1.65)+drop*t*t)
        rib.append((i,mid));upper.append((i,mid-round(thick*.8*bulge)))
        lower.append((i,mid+round(thick*bulge)))
    a.poly('pine',*(upper+lower[::-1]))
    a.poly('forest',*(upper+rib[::-1]))
    a.poly('jade',*([ (x,y+1) for x,y in upper[5:-5]] + rib[-6:4:-1]))
    if not folded:a.poly('moss',*(upper[length//3:2*length//3]+[(x,(y+rib[x][1])//2) for x,y in upper[length//3:2*length//3][::-1]]))
    a.poly('forest',*(rib[4:-4]+[(x,(y+rib[x][1])//2) for x,y in lower[4:-4][::-1]]))
    a.line('sage',*rib[2:-4]);a.line('vein',*rib[length//3:length//2])
    for i in range(10,length-8,10):
        a.line('moss',(i,rib[i][1]+1),(i+3,rib[i+3][1]+2),(i+6,(rib[i+6][1]+lower[i+6][1])//2))
    return a

def pot():
    a=Art()
    a.poly('umber',(-25,-19),(-23,-25),(-16,-28),(16,-28),(25,-25),(26,-21),(23,-8),(18,0),(11,3),(-11,3),(-19,0),(-23,-9))
    a.poly('rust',(-22,-22),(22,-22),(21,-12),(18,-3),(10,1),(-10,1),(-18,-2),(-21,-9))
    a.poly('clay',(-20,-13),(17,-9),(14,-1),(7,1),(-10,1),(-18,-3))
    a.poly('ochre',(-23,-22),(-18,-24),(-11,-23),(-13,-12),(-17,-6),(-20,-9))
    a.poly('shadowglaze',(-24,-23),(-15,-26),(13,-26),(24,-23),(21,-14),(17,-15),(15,-11),(12,-10),(10,-12),(6,-12),(4,-8),(2,-9),(1,-14),(-4,-13),(-8,-17),(-13,-14),(-18,-15),(-21,-12))
    a.poly('glaze',(-22,-23),(-11,-26),(16,-25),(22,-22),(20,-19),(14,-18),(12,-14),(10,-15),(6,-17),(3,-12),(1,-13),(-1,-17),(-5,-16),(-10,-19),(-19,-16),(-21,-15))
    a.line('paleglaze',(-20,-20),(-16,-22),(-8,-23),(0,-23));a.spot('paleglaze',(-13,-17),(-14,-18),(-8,-20),(3,-14))
    a.poly('brown',(-24,-24),(-17,-28),(-5,-29),(13,-28),(23,-25),(20,-23),(8,-21),(-9,-21))
    a.line('goldmoss',(-23,-24),(-14,-27),(-5,-28));a.line('rust',(-19,-23),(-10,-21),(7,-21),(17,-23))
    for x,y in [(-16,-25),(-11,-26),(-2,-25),(10,-26),(13,-24),(17,-25),(-6,-24)]:
        a.line('patina',(x,y),(x+3,y-1));a.spot('goldmoss',(x+2,y-1))
    a.line('root1',(4,-27),(10,-26),(13,-23),(13,-20),(15,-18),(20,-18),(24,-15),(25,-10),(27,-9))
    a.line('root2',(13,-22),(14,-20),(16,-19));a.line('sage',(24,-13),(25,-10),(27,-9))
    a.line('root1',(-4,-26),(-10,-24),(-17,-24),(-21,-22),(-21,-18),(-23,-15))
    return a
def bud():
    a=Art();a.poly('forest',(-6,2),(-5,-2),(-2,-4),(1,-5),(5,-4),(7,-1),(7,2),(4,4),(0,5),(-4,4))
    a.poly('moss',(-4,1),(-1,-3),(3,-4),(6,-1),(5,2),(2,4),(-1,4))
    a.poly('rose',(0,-1),(2,-3),(5,-2),(6,0),(4,2),(1,3))
    a.line('blush',(2,-2),(4,-2),(5,-1));a.spot('sage',(-2,0),(-3,1));return a
def transform(art,scale=1,angle=0,flip=False,squash=1):
    a=Art();t=angle*pi/180;co=cos(t);si=sin(t);pts=list(art.pixels)
    changed=[(((-x if flip else x)*squash*co-y*si)*scale,(((-x if flip else x)*squash*si+y*co))*scale) for x,y in pts]
    for x in range(floor(min(i for i,_ in changed))-1,ceil(max(i for i,_ in changed))+2):
        for y in range(floor(min(j for _,j in changed))-1,ceil(max(j for _,j in changed))+2):
            ox=round((co*x+si*y)/scale/squash)*(-1 if flip else 1);oy=round((-si*x+co*y)/scale)
            if (ox,oy) in art.pixels:a.pixels[x,y]=art.pixels[ox,oy]
    return a
def pack(name,art):
    pixels=art.pixels;spans=[]
    for x in sorted({p[0] for p in pixels}):
        ys=sorted(y for px,y in pixels if px==x)
        y0=ys[0];prev=y0;tone=pixels[x,y0]
        for y in ys[1:]:
            c=pixels[x,y]
            if c!=tone or y!=prev+1:spans.append((x,y0,prev-y0+1,tone));y0=y;tone=c
            prev=y
        spans.append((x,y0,prev-y0+1,tone))
    return 'static const ArtSpan '+name+'[]={\n'+',\n'.join(','.join('{'+','.join(map(str,j))+'}' for j in spans[i:i+8]) for i in range(0,len(spans),8))+'\n};\n'
if __name__=='__main__':
    text='/* Generated from the hand-drawn contours in orchid_pixels.py. */\n'
    text+='typedef struct {signed char x,y;unsigned char length,ink;} ArtSpan;\n'
    text+='static const int orchidInk[]={0,'+','.join(f'0x{c:06x}' for c in COLOURS.values())+'};\n'
    for i,(scale,angle,flip,depth) in enumerate([(.65,-24,True,.8),(1,-13,False,.98),(.88,9,True,1),(.72,16,False,.87),(.58,22,True,.79)]):
        full=transform(flower(),scale,angle,flip,depth)
        bare=transform(flower(True),scale,angle,flip,depth)
        text+=pack(f'flower{i}_0',full)+pack(f'flower{i}_1',bare)
        cx,cy=[(-5,11),(19,8),(-16,8),(8,11),(-10,4)][i]
        piece=Art()
        # Only exposed pixels from the lateral sepal actually leave the flower.
        for (x,y),c in full.pixels.items():
            if bare.pixels.get((x,y))!=c:piece.pixels[x-cx,y-cy]=c
        for phase,(ang,depth) in enumerate([(0,1),(16,.78),(39,.26),(20,-.56)]):
            text+=pack(f'loose{i}_{phase}',transform(piece,1,ang,depth<0,abs(depth)))
    for i,(length,rise,drop,thick,left) in enumerate([(66,24,9,10,True),(55,32,-6,8,True),(76,19,15,11,False),(52,32,-4,8,False)]):
        text+=pack('blade'+str(i),transform(blade(length,rise,drop,thick,i%2==1),flip=left))
    text+=pack('orchidPot',pot())+pack('orchidBud',bud())
    Path(__file__).with_suffix('.inc').write_text(text,encoding='ascii')
