"""Original notebook masthead. Run with Pillow from the repository root."""
from PIL import Image, ImageDraw
from math import sin, pi

paper, ink, red, sky, blue = '#fff9e8', '#162039', '#fc4934', '#99e0ef', '#2970de'
glyph = dict(D=[30,27,27,27,27,27,30], U=[27]*6+[14],
             B=[30,27,27,30,27,27,30], P=[30,27,27,30,24,24,24],
             O=[14,27,27,27,27,27,14], C=[15,24,24,24,24,24,15],
             K=[27,27,30,28,30,27,27], E=[31,24,24,30,24,24,31],
             T=[31,31,12,12,12,12,12])
frames = []
for t in range(16):
    im = Image.new('RGB', (480, 122), paper)
    d = ImageDraw.Draw(im)
    def box(x,y,w,h,c):
        d.rectangle((x,y,x+w-1,y+h-1),c)
    def shell(x,y,w,h,r,c):
        d.rounded_rectangle((x,y,x+w-1,y+h-1),r,c)
    for x in range(0,480,10):
        box(x,0,1,122,'#e3e8dc')
        box(0,x,480,1,'#e3e8dc')
    box(21,0,1,122,'#ffbba8')
    for y in range(11,122,20):
        shell(6,y,8,8,4,ink)
        shell(7,y+2,6,6,3,'#b1c3cd')
    for off,extra,color in [(3,3,paper),(3,1,red),(0,1,paper),(0,0,ink)]:
        x=36
        for ch in 'DUB POCKET':
            if ch==' ':
                x+=10
                continue
            for row,bits in enumerate(glyph[ch]):
                for i in range(5):
                    if bits & (16>>i):
                        box(x+6-row+5*i+off-extra,41+row*5+off-extra,
                            5+2*extra,5+2*extra,color)
            x+=30
    for i in range(237):
        y=88-round(5*sin(pi*i/289))
        box(49+i,y,1,1+int(3*sin(pi*i/237)),blue)
    for x,y,phase in [(58,20,1),(196,27,0),(305,95,3),(457,35,7),(328,57,9),(87,100,2)]:
        r=2+abs((phase+t)%8-4)
        box(x-r,y,2*r+1,1,red)
        box(x,y-r,1,2*r+1,red)
        if r>3: box(x-1,y-1,3,3,red)
    for x,y,c in [(108,22,ink),(277,19,blue),(446,70,ink)]:
        y+=round(3*sin((t+x)*pi/8))
        shell(x,y,7,5,2,c)
        box(x+5,y-9,2,11,c)
        box(x+7,y-8,4,3,c)
        box(x+10,y-6,2,3,c)
    # Hinged sampler, red casing and cream buttons.
    for y,h in [(9,51),(61,53)]:
        shell(348,y+3,93,h,7,blue)
        shell(345,y,93,h,7,ink)
        shell(347,y+2,89,h-4,5,red)
        box(353,y+2,77,1,'#ffbaa1')
    shell(364,14,55,40,3,ink)
    box(367,17,49,34,sky)
    for x in range(49):
        n=round((5+4*sin(t*pi/4))*sin(x*.31+t*pi/8)+3*sin(x*.66-t*pi/4))
        box(367+x,34+min(n,0),1,abs(n)+1,blue)
        box(367+x,33+n,1,3,ink)
    for x in [352,424]:
        for j in range(6): box(x+4*(j%2),29+j//2*4,2,2,ink)
        shell(x,57,9,7,2,ink)
        box(x+1,59,7,3,paper)
    box(368,68,47,39,ink)
    for j,mask in enumerate([0x88,0x25,0x92,0x49]):
        for i in range(8):
            lit=mask & (128>>i)
            box(372+i*5,72+j*8,4,7,(red if lit else sky) if t//2==i else (paper if lit else blue))
    shell(351,71,12,12,6,ink)
    shell(353,72,8,8,4,paper)
    box(355,89,4,12,ink)
    box(351,93,12,4,ink)
    for x,y in [(425,76),(420,82),(430,82),(425,88)]:
        shell(x-2,y-2,6,6,3,ink)
        shell(x-1,y-1,4,4,2,paper)
    x,y=373+5*(t//2),94-round(2*sin(t*pi/4))
    for i in range(39):
        box(x+i,y+i//2,5,3 if i<5 else 6,ink)
        if 5<i<36: box(x+i,y+i//2+1,2,2,paper)
    frames.append(im.resize((960,244),Image.Resampling.NEAREST))
frames[0].save('docs/pocket.gif',save_all=True,append_images=frames[1:],duration=70,loop=0)
