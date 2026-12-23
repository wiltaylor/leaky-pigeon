"""Original low-poly mesh library for the PlayStation Geometry Transformation Engine.

All dimensions are centimetres. The game projects indexed vertices in triples.
Positions, smooth joint motion and depth order are calculated on the console.
"""
from math import sin,cos,pi,sqrt
from pathlib import Path

OUT=Path('build/art')
BLACK=0x17132e
DARK=0x2e2c58
NAVY=0x3a3e73
SLATE=0x6067a2
LILAC=0x979ed6
SILVER=0xb9c4ea
ICE=0xe3eeff
WHITE=0xfff9df
GOLD=0xffc426
LEMON=0xffed74
ORANGE=0xff8328
RED=0xff4244
SCARLET=0xc31f45
ROSE=0xff7f9b
GREEN=0x1dd68e
MINT=0x62ffdf
TEAL=0x08a5a6
PINK=0xf747af
VIOLET=0x933dc6
BLUE=0x236ad5
AQUA=0x44dffa
STYLES=[]

def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mean(points): return tuple(sum(q)/len(q) for q in zip(*points))
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def cross(a,b):
    x,y,z=a
    i,j,k=b
    return y*k-z*j,z*i-x*k,x*j-y*i
def normalize(a): return tuple(v/(sqrt(dot(a,a)) or 1) for v in a)
def scale(c,m):
    return sum(min(255,max(0,round((c>>i&255)*m)))<<i for i in (0,8,16))

class Mesh:
    def __init__(self,name):
        self.name=name
        self.xyz={}
        self.faces=[]
        STYLES.append(self)

    def face(self,c,*points,center=None,normal=None,both=False,lit=True):
        # Remove duplicated corners at a pointed tip.
        p=list(dict.fromkeys(tuple(round(x) for x in pt) for pt in points))
        if len(p)<3: return
        n=normalize(cross(sub(p[1],p[0]),sub(p[2],p[0])))
        if center is not None: normal=sub(mean(p),center)
        if normal is not None and dot(normal,n)<0:
            p.reverse()
            n=tuple(-q for q in n)
        if lit:
            light=dot(n,(-.42,.76,-.49))
            c=scale(c,.70+.40*max(0,light)+.08*n[1])
            if n[1]<0: c+=5
        # PS1 GPU color is red in the low byte. Bit 31 is CPU-only.
        c=(c&255)<<16|(c&0xff00)|(c>>16)
        ids=[self.xyz.setdefault(v,len(self.xyz)) for v in p]
        if len(ids)==3: ids.append(255)
        assert len(ids)==4
        self.faces.append((ids,c|(0x80000000 if both else 0)))

    def loft(self,sections,colors,n=8,axis=1,cap=True,angle=0):
        # Each section gives a centre and its two radii perpendicular to axis.
        rings=[]
        for (x,y,z),rx,ry in sections:
            ring=[]
            for i in range(n):
                a=2*pi*(i+angle)/n
                u,v=rx*sin(a),ry*cos(a)
                ring.append([(x,y+u,z+v),(x+u,y,z+v),(x+u,y+v,z)][axis])
            rings.append(ring)
        if isinstance(colors,int): colors=[colors]*(len(rings)-1)
        for k,(a,b) in enumerate(zip(rings,rings[1:])):
            center=mean((sections[k][0],sections[k+1][0]))
            for i in range(n):
                c=colors[k]
                if isinstance(c,list): c=c[i%len(c)]
                self.face(c,a[i-1],a[i],b[i],b[i-1],center=center)
        if cap:
            for k,j in [(0,1),(-1,-2)]:
                if not sections[k][1]: continue
                c=colors[k]
                if isinstance(c,list): c=c[0]
                ring=rings[k]
                for i in range(1,n-1):
                    self.face(c,ring[0],ring[i],ring[i+1],center=sections[j][0])
    def orb(self,c,pt,r,n=6):
        x,y,z=pt
        a,b,d=r
        self.loft([((x,y-b,z),0,0),((x,y-b*.36,z),a,d),
                   ((x,y+b*.40,z),a*.96,d*.95),((x,y+b,z),0,0)],c,n)
    def block(self,c,start,end):
        x,y,z=start
        u,v,w=end
        a=[(x,y,z),(u,y,z),(u,v,z),(x,v,z)]
        b=[(x,y,w),(u,y,w),(u,v,w),(x,v,w)]
        mid=mean([start,end])
        self.face(c,*a,center=mid)
        self.face(c,*b,center=mid)
        for i in range(4):
            self.face(c,a[i-1],a[i],b[i],b[i-1],center=mid)

    def rod(self,c,a,b,r,t=None,n=4,cap=False):
        if t is None: t=r
        f=normalize(sub(b,a))
        right=normalize(cross(f,(1,0,0) if abs(f[0])<.9 else (0,0,1)))
        up=cross(right,f)
        rings=[]
        for p,radius in ((a,r),(b,t)):
            ring=[]
            for i in range(n):
                q=2*pi*(i+.5)/n
                ring.append(tuple(v+radius*(s*sin(q)+j*cos(q)) for v,s,j in zip(p,right,up)))
            rings.append(ring)
        la,lb=rings
        for i in range(n):
            self.face(c,la[i-1],la[i],lb[i],lb[i-1],center=mean([a,b]))
        if cap:
            for ring,point in ((la,b),(lb,a)):
                for i in range(1,n-1):
                    self.face(c,ring[0],ring[i],ring[i+1],center=point)

def pigeon():
    m=Mesh('PIGEON')
    # Back, rump, breast, shoulders, and an iridescent neck.
    m.loft([((0,-4,-80),14,10),((0,-1,-38),40,28),((0,2,8),48,36),
            ((0,3,39),37,31),((0,4,55),8,12)],
           [SLATE,0x747db0,SLATE,NAVY],n=10,axis=2)
    m.loft([((0,13,26),38,37),((0,24,32),38,34),((0,31,33),35,32),
            ((0,37,36),34,30),((0,47,40),31,28),((0,59,43),26,26)],
           [DARK,VIOLET,[TEAL,BLUE,VIOLET,PINK,VIOLET,TEAL,TEAL,BLUE],
            [TEAL,TEAL,TEAL,MINT,GREEN,TEAL,TEAL,TEAL],0x135971],n=8,cap=False)
    # Seven distinct dark tail feathers with a lighter transverse band.
    for i in range(-3,4):
        a,b=i*6-4,i*6+4
        x,y=i*10-5,i*10+5
        tip=-129+abs(i)*5
        h=3-abs(i)*2
        for k,(c,z0,z1) in enumerate(((LILAC,-51,-92),(NAVY,-92,-110),(DARK,-110,tip))):
            l=a if k==0 else x
            r=b if k==0 else y
            m.face(c,(l,8 if k==0 else h,z0),(r,8 if k==0 else h,z0),
                   (y,h-1,z1),(x,h-1,z1),normal=(0,1,0),both=True)
    for side in (-1,1):
        m.rod(SCARLET,(side*20,-23,-23),(side*19,-31,-51),6,4)
        m.rod(ROSE,(side*19,-31,-51),(side*29,-32,-68),5,2)
        m.rod(RED,(side*19,-31,-51),(side*14,-31,-69),4,1)
    # Seen from behind during flight, the beak and the fronts of the
    # eyes are occluded. The fly-in keeps the full, rounded head.
    m=Mesh('HEAD_BACK')
    m.loft([((0,-20,0),20,21),((0,-9,1),30,29),((0,9,0),30,31),
            ((0,22,0),22,23),((0,28,-1),7,8)],
           [0x225e7a,0x374477,0x4b5493,SLATE],n=9)
    for s in (-1,1):
        for x,ry,rz,c in [(33,12,12,ORANGE),(37,7,7,BLACK)]:
            m.face(c,(s*x,5-ry,-rz//2),(s*x,5+ry,-rz//2),
                   (s*x,5+ry,rz),(s*x,5-ry,rz),normal=(s,0,0),lit=False)
        m.face(ORANGE,(s*26,5,-8),(s*32,-6,-4),(s*33,15,-4),
               normal=(0,0,-1),lit=False)
    m=Mesh('PIGEON_HEAD')
    m.loft([((0,-20,0),20,21),((0,-9,1),30,29),((0,9,0),30,31),
            ((0,22,0),22,23),((0,28,-1),7,8)],
           [0x225e7a,0x374477,0x4b5493,SLATE],n=9)
    m.loft([((0,0,21),13,10),((0,-1,37),13,9),((0,-9,58),0,0)],
           [LEMON,ORANGE],n=6,axis=2)
    for s in (-1,1):
        m.orb(ORANGE,(s*28,4,5),(8,12,12),6)
        m.orb(BLACK,(s*34,5,6),(5,7,7),5)
        m.face(ICE,(s*39,9,5),(s*39,5,3),(s*39,8,0),both=True,lit=False)
    for which in (-1,1):
        for outer in (False,True):
            part='WINGTIP_' if outer else 'WING_'
            m=Mesh(part+('LEFT' if which==-1 else 'RIGHT'))
            if not outer:
                # x, arch, leading edge, trailing edge.
                ribs=[(0,0,22,-89),(21,10,30,-79),(43,14,33,-74),(68,11,25,-72)]
                panels=[(0,ICE),(.11,SILVER),(.38,LILAC),(.48,NAVY),(.57,LILAC),
                        (.73,DARK),(.83,SLATE),(1,None)]
            else:
                ribs=[(0,0,25,-72),(20,-2,15,-75),(39,-6,0,-75),
                      (58,-8,-22,-72),(77,-13,-55,-68)]
                panels=[(0,SILVER),(.12,LILAC),(.38,SLATE),(.7,NAVY),(1,None)]
            def point(r,val):
                x,h,f,b=r
                return x*which,h-9*val**1.6,f+(b-f)*val
            for k,(near,far) in enumerate(zip(ribs,ribs[1:])):
                for (q,c),(q1,_) in zip(panels,panels[1:]):
                    m.face(scale(c,.94 if k%2 else 1),point(near,q),point(far,q),
                           point(far,q1),point(near,q1),normal=(0,1,0),both=True)
                a,b=point(near,1),point(far,1)
                tip=(b[0]-2*which,b[1]-2,b[2]-(17 if outer else 9))
                m.face(DARK if outer else NAVY,a,b,tip,(a[0]+3*which,a[1]-1,a[2]-9),
                       normal=(0,1,0),both=True)
                if outer:
                    m.face(SLATE,point(near,.4),b,(b[0]-3*which,b[1]+1,b[2]+3),both=True,lit=False)


def cyclists():
    # One rigid frame with two spinning wheels. Spokes run through the hub.
    m=Mesh('WHEEL')
    def tyre(r,i,x):
        a=i*pi/6
        return x,r*sin(a),r*cos(a)
    for i in range(12):
        for s in (-1,1):
            m.face(BLACK,tyre(35,i,0),tyre(35,i+1,0),tyre(28,i+1,s*5),
                   tyre(28,i,s*5),normal=(s,0,0),lit=False)
        m.face(SILVER,tyre(29,i,0),tyre(29,i+1,0),tyre(26,i+1,0),
               tyre(26,i,0),both=True,lit=False)
    for i in range(3):
        m.face(ICE,tyre(28,i*2,0),tyre(28,i*2+.15,0),tyre(28,6+i*2,0),
               tyre(28,6+i*2+.15,0),both=True,lit=False)
    # At a diameter below eleven pixels the separate rim disappears.
    m=Mesh('WHEEL_FAR')
    for i in range(8):
        a,b=1.5*i,1.5*(i+1)
        m.face(BLACK,tyre(36,a,0),tyre(36,b,0),tyre(24,b,0),tyre(24,a,0),
               both=True,lit=False)
    for i in (0,3):
        m.face(SILVER,tyre(24,i,0),tyre(24,i+.23,0),
               tyre(24,i+6,0),tyre(24,i+6.23,0),both=True,lit=False)
    m=Mesh('CYCLE')
    rear=(0,35,-54)
    crank=(0,35,-4)
    seat=(0,87,-20)
    stem=(0,88,41)
    for c,p,q,w in [(AQUA,rear,crank,4),(TEAL,rear,seat,4),(BLUE,seat,crank,6),
                    (AQUA,seat,stem,6),(AQUA,crank,stem,6),(BLUE,stem,(0,35,54),5),
                    (BLACK,stem,(0,101,44),5),(BLACK,(-29,102,44),(29,102,44),5)]:
        m.rod(c,p,q,w)
    m.block(BLACK,(-12,86,-35),(12,92,-7))
    m.block(RED,(-8,78,-39),(8,85,-35))
    m.block(ICE,(-5,82,-39),(5,85,-36))
    # Hip, knee and ankle positions form a hinged chain on the crank.
    for i in range(8):
        m=Mesh(f'PEDAL{i}')
        for s in (-1,1):
            a=pi*i/4
            hip=(s*12,94,-21)
            foot=(s*15,41+s*17*cos(a),s*17*sin(a)-5)
            _,dy,dz=sub(foot,hip)
            k=sqrt(max(0,41**2/(dy*dy+dz*dz)-.25))
            knee=(s*16,(hip[1]+foot[1])/2+dz*k,(hip[2]+foot[2])/2-dy*k)
            m.rod(BLACK,hip,knee,16,10)
            m.rod(0xea9570,knee,foot,10,6)
            m.rod(ICE,(s*15,foot[1],foot[2]-9),(s*15,foot[1]-2,foot[2]+15),9,6,cap=True)
            m.rod(SILVER,crank,foot,4)
    for i,(c,t,skin) in enumerate([(RED,GOLD,0xffb884),(GREEN,LEMON,0xae5b45),
                                    (PINK,MINT,0xf78958),(BLUE,ICE,0xca835e),(VIOLET,GOLD,0xffbe81)]):
        m=Mesh(f'RIDER{i}')
        m.loft([((0,86,-23),20,20),((0,101,-17),24,23),((0,112,-8),23,22),
                ((0,121,0),26,20),((0,137,9),28,19),((0,141,14),16,12)],
               [BLACK,c,t,c,c],n=6)
        for s in (-1,1):
            m.rod(c,(s*22,132,7),(s*30,115,19),12,10)
            m.rod(skin,(s*30,115,19),(s*24,103,44),9,7,cap=True)
        m.loft([((0,132,17),13,14),((0,146,24),18,19),((0,161,23),17,19)],
               [skin,[skin,skin,BLACK,BLACK,BLACK,skin]],n=6)
        if i!=4:
            m.loft([((0,153,24),22,25),((0,159,23),23,27),((0,169,23),18,20),
                    ((0,174,23),7,11)],[DARK,[t,c,c,c,t,c,c,c],t],n=8)
        else:
            m.loft([((0,154,25),27,29),((0,160,25),27,29),((0,160,25),17,18),
                    ((0,169,25),17,18),((0,190,25),21,22)],[BLACK,NAVY,GOLD,BLACK])
            m.face(GOLD,(-22,135,-8),(-10,139,-9),(25,105,-30),(11,103,-38),
                   normal=(0,0,-1),both=True)
    # At the far end of the road a whole bike occupies about 16 scanlines.
    # Keep the same silhouette and kit colours with a simpler frame.
    for i,(c,t) in enumerate([(RED,GOLD),(GREEN,LEMON),(PINK,MINT),(BLUE,ICE)]):
        m=Mesh(f'DISTANT{i}')
        m.rod(AQUA,(0,36,-55),(0,85,26),6,n=3)
        m.rod(TEAL,(0,86,-21),(0,36,54),6,n=3)
        m.rod(BLACK,(0,98,-21),(0,39,1),19,11,n=4)
        m.loft([((0,84,-23),22,20),((0,104,-16),24,21),((0,134,9),34,25),
                ((0,144,18),17,16)],[DARK,c,t],n=5,cap=False)
        m.loft([((0,132,21),15,16),((0,152,22),24,24),((0,163,23),23,24),
                ((0,175,23),5,11)],[0xe8825a,c,t],n=5,cap=False)

    m=Mesh('UMBRELLA')
    m.rod(DARK,(28,102,44),(0,226,6),4)
    m.loft([((0,210,5),102,102),((0,225,5),91,91),((0,244,5),57,57),
            ((0,249,5),0,0)],[[GOLD,RED],[WHITE,RED],[WHITE,RED]],n=12,cap=False)
    m.orb(GOLD,(0,251,5),(6,8,6),5)
    m=Mesh('GUNK')
    m.orb(WHITE,(0,169,22),(27,14,32),7)
    m.rod(WHITE,(-9,172,-2),(-12,129,-17),9,3,cap=True)
    m.rod(WHITE,(16,175,15),(24,143,15),7,3,cap=True)

def newsroom():
    m=Mesh('VAN')
    m.block(DARK,(-87,21,-158),(87,69,161))
    # Back and sides get the broadcast livery from the props texture.
    m.face(ICE,(-99,178,-175),(99,178,-175),(99,178,81),
           (-99,178,81),normal=(0,1,0))
    m.block(BLUE,(-97,30,79),(97,85,178))
    for s in (-1,1):
        x=s*96
        m.face(ICE,(x,177,80),(x,141,128),(x,80,140),(x,80,80),normal=(s,0,0))
        m.face(NAVY,(x+s,164,88),(x+s,139,122),(x+s,99,127),(x+s,99,88),normal=(s,0,0))
        m.block(NAVY,(s*80,97,112),(s*117,119,128))
    m.face(NAVY,(-96,178,80),(96,178,80),(96,85,156),(-96,85,156),normal=(0,1,0))
    m.block(0x4869a9,(-101,21,-183),(101,36,-170))
    m.block(0x19428b,(-72,174,-146),(72,188,-122))
    m.block(SILVER,(-15,175,-50),(15,211,-27))
    m.block(ICE,(-28,174,30),(28,186,59))
    for s in (-1,1):
        for z in (-118,106):
            m.loft([((s*75,34,z),34,34),((s*99,34,z),34,34),((s*101,34,z),15,15)],
                   [BLACK,BLACK],6,axis=0,cap=False)
            m.face(SILVER,(s*102,34,z-16),(s*102,50,z),
                   (s*102,34,z+16),(s*102,18,z),normal=(s,0,0))
    m=Mesh('DISH')
    m.loft([((0,-14,0),5,6),((0,0,0),40,40),((0,16,0),52,52),((0,13,0),47,47),
            ((0,-8,0),0,0)],[SLATE,SILVER,ICE,0xeff6f9],n=6)
    m.rod(NAVY,(0,-6,0),(0,40,0),4)
    m.orb(RED,(0,45,0),(9,9,9),5)
    m=Mesh('FOLDER')
    m.block(ORANGE,(-66,-44,-9),(66,41,10))
    m.block(GOLD,(-65,37,1),(-18,55,9))
    m.block(WHITE,(-62,38,-6),(62,46,3))
    m=Mesh('BREAD')
    m.block(0xde5b27,(-43,-48,-11),(43,39,12))
    m.orb(ORANGE,(0,32,0),(54,30,13),7)
    m.block(0xffd870,(-36,-40,-14),(36,34,-12))
    m.orb(0xffd870,(0,31,-13),(43,23,3),7)
    m.block(LEMON,(-15,-6,-18),(14,14,-14))
    m=Mesh('DROP')
    m.loft([((0,-18,0),0,0),((0,-8,0),17,17),((0,7,0),15,15),((0,30,0),0,0)],
           [SILVER,WHITE,WHITE],n=5)

def hazards():
    m=Mesh('DRONE')
    m.loft([((0,-24,0),19,20),((0,-9,0),36,30),((0,4,0),42,34),
            ((0,19,0),30,25),((0,23,0),20,18)],[BLACK,RED,SCARLET,ORANGE],n=6)
    m.loft([((0,-6,-29),18,18),((0,-6,-38),19,19),((0,-6,-42),12,12),
            ((0,-6,-49),10,10)],[BLACK,SILVER,BLUE],n=8,axis=2)
    m.block(AQUA,(-6,-5,-50),(0,3,-49))
    for s in (-1,1):
        m.rod(DARK,(s*25,0,2),(s*71,8,2),8,7)
        m.block(RED,(s*62,0,-9),(s*80,16,9))
        m.rod(BLACK,(s*12,-16,0),(s*23,-34,0),5,4)
        m.rod(BLACK,(s*23,-34,-24),(s*23,-34,24),5,5)
    m=Mesh('DRONE_FAR')
    m.loft([((0,-28,0),18,18),((0,4,0),47,38),((0,24,0),18,21)],
           [BLACK,RED],n=5)
    m.rod(RED,(-76,5,0),(76,5,0),8,n=3)
    m.block(AQUA,(-10,-15,-43),(10,6,-36))
    for s in (-1,1):
        m.face(BLACK,(s*30,14,0),(s*73,8,20),(s*112,14,0),(s*73,26,-20),both=True)
    m=Mesh('ROTOR')
    m.face(BLACK,(-44,0,7),(-41,0,-8),(44,0,-7),(41,0,8),both=True)
    m.face(SLATE,(7,0,44),(-7,0,44),(-7,0,-44),(7,0,-44),both=True)
    m.orb(GOLD,(0,0,0),(8,8,8),4)
    m=Mesh('GULL')
    m.loft([((0,8,-38),17,17),((0,1,-12),26,25),((0,-3,14),25,22),
            ((0,4,66),5,6)],[WHITE,ICE,SILVER],n=7,axis=2)
    m.rod(ORANGE,(0,1,-33),(0,-2,-69),13,2,n=5)
    for s in (-1,1):
        m.orb(BLACK,(s*13,13,-35),(5,5,5),4)
        m.rod(BLACK,(s*9,17,-40),(s*19,23,-32),4,2)
    for s in (-1,1):
        m=Mesh('GULL_LEFT' if s<0 else 'GULL_RIGHT')
        m.face(ICE,(0,0,-16),(s*51,17,-11),(s*48,17,27),(0,0,25),
               normal=(0,1,0),both=True)
        m.face(NAVY,(s*51,17,-11),(s*102,7,28),(s*48,17,27),
               normal=(0,1,0),both=True)


def streets():
    m=Mesh('TREE')
    m.block(0x81719b,(-63,0,-59),(63,35,59))
    m.block(0xf8dcc0,(-68,34,-65),(68,49,65))
    m.rod(0x8b5058,(0,44,0),(0,280,0),24,16,n=5)
    m.rod(0x83454a,(0,116,0),(-67,218,27),13,10)
    m.rod(0x87504b,(0,151,0),(72,246,15),14,10)
    m.orb(0x12b67c,(-58,254,15),(95,98,111),5)
    m.orb(0x67d55a,(67,259,-18),(89,90,91),5)
    m.orb(0x8cda41,(2,334,0),(110,113,120),6)
    m=Mesh('PALM')
    m.loft([((0,0,0),36,34),((-17,188,5),24,22),((12,368,10),17,17),
            ((35,448,16),23,20)],[0xa15044,0xd96844,0xdb9252],n=5,cap=False)
    for k in range(9):
        a=k*pi*2/9
        def tip(u,v,y):
            return 35+u*cos(a)+v*sin(a),y,16+u*sin(a)-v*cos(a)
        v=1 if k%2 else 0
        h=482+v*59
        c=0x16aaa0 if v else 0x226c71
        d=0x4fd69c if v else 0x10b199
        m.face(c,tip(0,-16,438),tip(94,-48,h),tip(94,48,h-14),tip(0,16,438),
               normal=(0,1,0),both=True)
        m.face(d,tip(94,-48,h),tip(187,-24,h-72),tip(187,22,h-83),tip(94,48,h-14),
               normal=(0,1,0),both=True)
        m.face(c,tip(187,-24,h-72),tip(236,0,h-178),tip(187,22,h-83),
               normal=(0,1,0),both=True)
    # Reduce the number of fronds drawn on the far end of the pier.
    m=Mesh('PALM_FAR')
    m.rod(0xd8715b,(-6,0,0),(33,446,10),37,24,n=3)
    for i in range(7):
        a=2*pi*i/7
        def point(u,v,y):
            return 35+u*cos(a)+v*sin(a),y,16+u*sin(a)-v*cos(a)
        h=485+(i%2)*56
        c=0x3ec194 if i%2 else 0x147776
        m.face(c,point(0,0,434),point(98,-49,h),point(227,0,h-173),point(98,46,h-11),
               both=True,lit=False)
    m=Mesh('TREE_FAR')
    m.rod(0x8b5058,(0,24,0),(0,280,0),34,23,n=3)
    m.loft([((0,142,0),4,7),((0,226,0),153,121),((0,329,0),125,112),
            ((0,433,0),30,24)],[0x138363,0x37c67c,0x8dd94e],n=5,cap=False)
    m=Mesh('YACHT')
    m.loft([((0,0,0),69,209),((0,25,0),103,270),((0,65,1),144,315)],
           [SCARLET,WHITE],n=6,angle=.25)
    m.block(SILVER,(-64,61,-164),(64,101,122))
    m.block(NAVY,(-60,72,-168),(60,91,140))
    m.rod(WHITE,(0,76,0),(0,646,0),9,5)
    m.face(WHITE,(0,120,-19),(0,593,-18),(0,125,-274),both=True,lit=False)
    m.face(LEMON,(0,115,19),(0,581,17),(0,125,241),both=True,lit=False)
    m.face(RED,(0,621,0),(0,659,0),(0,637,-110),both=True,lit=False)
    m=Mesh('BIN')
    m.block(TEAL,(-33,0,-34),(33,82,34))
    m.block(0x096a7a,(-38,80,-39),(38,91,39))
    m.block(0x05485a,(-18,59,-35),(18,72,-33))
    m=Mesh('HYDRANT')
    m.loft([((0,0,0),19,19),((0,73,0),19,19),((0,77,0),25,25),((0,89,0),9,9)],
           [RED,LEMON,RED],n=6)
    m.rod(SCARLET,(-33,52,0),(33,52,0),13,n=6,cap=True)


def title_badge():
    # Block lettering on a chamfered, extruded enamel plate.
    m=Mesh('BADGE')
    def plaque(w,h,z,r,col,back):
        corners=[(-w+r,h,z),(w-r,h,z),(w,h-r,z),(w,-h+r,z),
                 (w-r,-h,z),(-w+r,-h,z),(-w,-h+r,z),(-w,h-r,z)]
        for i in range(1,7):
            m.face(col,corners[0],corners[i],corners[i+1],normal=(0,0,-1),lit=False)
        if back is not None:
            deep=[(x-4,y-9,z+21) for x,y,z in corners]
            for i in range(8):
                m.face(back,corners[i-1],corners[i],deep[i],deep[i-1],both=True)
    plaque(66,41,0,11,BLACK,0x3e2156)
    plaque(62,37,-8,9,0xff9b21,0xbb2b26)
    plaque(59,34,-13,8,0xf14130,None)
    plaque(55,31,-16,6,0x271642,None)
    def bars(x1,y1,x2,y2,z,c):
        m.face(c,(x1,y1,z),(x1,y2,z),(x2,y2,z),(x2,y1,z),normal=(0,0,-1),lit=False)
    for dz,y in [(-22,-4),(-30,0)]:
        for x1,y1,x2,y2 in [(-47,14,-12,25),(-41,-4,-11,6),(-47,-22,-12,-11),
                             (-19,3,-6,21),(-19,-18,-6,-1),
                             (4,-22,17,25),(14,14,39,25),(14,-22,39,-11),(34,-15,47,18)]:
            c=0xd95910 if y else (0xfffeec if y2>22 else 0xffe137)
            bars(x1,y1+y,x2,y2+y,dz,c)
        for y1,s in [(25,-1),(-22,1)]:
            m.face(0xd95910 if y else 0xffe137,(39,y1+y,dz),(47,y1+7*s+y,dz),
                   (37,y1+11*s+y,dz),normal=(0,0,-1),lit=False)
    m=Mesh('LETTER')
    m.block(ORANGE,(-34,-24,-3),(34,21,3))
    m.block(GOLD,(-33,20,-1),(-7,29,3))


def emit():
    with (OUT/'models.h').open('w') as header,(OUT/'meshes.h').open('w') as code:
        print('#pragma once\nenum ModelId {',file=header)
        print('const int16_t sine[256] = {',file=code)
        for n in range(256): print(round(sin(2*pi*n/256)*4096),end=',',file=code)
        print('};',file=code)
        for i,m in enumerate(STYLES):
            assert len(m.xyz)<=255,(m.name,len(m.xyz))
            print(f'    M_{m.name} = {i},',file=header)
            print(f'static const SVECTOR verts{i}[] __attribute__((aligned(4))) = {{',file=code)
            vertices=list(m.xyz)
            while len(vertices)%3: vertices.append((0,0,0))
            for point in vertices: print('    {%d,%d,%d,0},'%point,file=code)
            print('};',file=code)
            print(f'static const Face faces{i}[] = {{',file=code)
            for ids,col in m.faces:
                print('    {%d,%d,%d,%d,0x%08xu},'%(*ids,col),file=code)
            print('};',file=code)
        print('};',file=header)
        print('static const Mesh meshes[] = {',file=code)
        for i,m in enumerate(STYLES):
            print('    {verts%d,faces%d,%d,%d},'%(i,i,(len(m.xyz)+2)//3,len(m.faces)),file=code)
        print('};',file=code)
    print('%d meshes, %d vertices, %d faces'%(len(STYLES),sum(len(m.xyz) for m in STYLES),sum(len(m.faces) for m in STYLES)))

if __name__=='__main__':
    pigeon()
    cyclists()
    newsroom()
    hazards()
    streets()
    title_badge()
    emit()
