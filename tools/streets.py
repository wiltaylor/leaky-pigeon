"""Texture atlases for the three PS1 districts and the moving vehicles."""
import random
import sys
from pixels import Surface, OUT, output_page, INK, WHITE

rng=random.Random(4793)
# Each district has four shop fronts with a matching upper storey and roof.
# Colors are masonry, trim, sign, window frame, glass, reflection and awning.
STYLES=[
[(0xe8a16e,0xffddb1,0xc43543,0x502e4a,0x345578,0x58aed0,0xff6251),
 (0x83adba,0xfff6cb,0x157064,0x28355c,0x3f77a3,0x8ce2e9,0x1ebc99),
 (0xae6470,0xffc897,0x34519b,0x37305e,0x314678,0x6884c1,0x517ff2),
 (0xffdb9f,0xfff9ca,0x9b3559,0x50416b,0x476290,0x87bdee,0xf1a834)],
[(0xdf7979,0xffc89f,0xc43856,0x5c2753,0x654087,0xf2789d,0xff5957),
 (0xedaa78,0xffebac,0x196e84,0x452858,0x463c86,0xb37dc0,0x35cdb0),
 (0xb3618a,0xffaba5,0x812d63,0x392859,0x56467c,0xe68684,0xf5689f),
 (0xffc65e,0xffecbc,0xc44338,0x77365b,0x5d4089,0xffa893,0xe87838)],
[(0x413264,0x8462c7,0xc71960,0x251639,0x352268,0xef5d9e,0xef40a0),
 (0x252757,0x4870b0,0x046298,0x121238,0x1a245c,0x4cbadf,0x03d7c9),
 (0x40317a,0x9362bd,0xd14543,0x2d1344,0x421052,0xe56a73,0xff933e),
 (0x223569,0x5995bc,0x5337b3,0x151440,0x0e2864,0x8988ed,0x56cfff)]]
SIGNS=[['BAGELS','THE DAILY','BOOKS','CAFE'],['HOT CHIPS','SURF SHOP','THE PIER','GELATO'],
       ['DISCO','ARCADE','NOODLES','LIVE TV']]
LIGHTS=[0xffdd8a,0xffb56e,0x73fff8,0xff609f]

def shade(c,k):
    return sum(min(255,int((c>>v&255)*k))<<v for v in (0,8,16))

def block(level,index):
    wall,trim,sign,edge,glass,glint,awning=STYLES[level][index]
    lit=LIGHTS[index]
    s=Surface(64,256,wall)
    dark,bright=shade(wall,.8),shade(wall,1.09)
    for y in range(0,256,4):
        for x in range((y%8)*2-14,64,16):
            s.rect(x,y,rng.randint(3,12),1,rng.choice([wall,dark,bright]))
    for i in [0,60]:
        s.rect(i,0,4,256,dark)
        s.rect(i+1,0,2,256,trim)
        for y in range(2,256,8): s.rect(i,y,4,1,wall)
    # Ground floor, two plate glass windows and a recessed glass door.
    s.rect(0,0,64,3,edge)
    s.rect(0,2,64,2,trim)
    s.rect(3,24,58,40,edge)
    for i in [5,40]:
        s.rect(i,25,19,28,glass)
        s.poly(glint,(i,25),(i+18,25),(i,47))
        s.line(glass,(i+5,25),(i,32))
        s.rect(i+9,25,1,28,edge)
        s.rect(i,44,19,1,edge)
        s.rect(i,54,19,2,trim)
        for u in range(3): s.rect(i+u*6,58,5,4,dark)
    s.rect(26,26,12,36,trim)
    s.rect(27,28,10,32,glass)
    s.rect(28,30,8,12,glint)
    s.rect(31,44,1,16,edge)
    s.rect(33,47,3,1,WHITE)
    s.rect(25,62,14,2,shade(trim,.74))
    # Store lettering and the striped valance. A second copy at the bottom
    # of the page can be mapped onto a projecting 3D awning.
    s.rect(1,4,62,17,edge)
    s.rect(2,5,60,14,sign)
    s.rect(2,5,60,1,glint)
    name=SIGNS[level][index]
    s.letters(32-len(name)*3,9,name,edge)
    s.letters(32-len(name)*3,8,name,WHITE if level!=2 else 0xffef8a)
    for i in range(12):
        c=awning if i%2 else trim
        s.rect(2+i*5,20,5,5,c)
        s.rect(2+i*5,25,5,2,shade(c,.75))
        s.rect(2+i*5,27,5,1,edge)
    for y0 in [64,128,192]:
        # Two floors of windows per module, with sills, shutters, flowerpots.
        for row in range(2):
            y=y0+row*32
            s.rect(0,y,64,3,trim)
            s.rect(1,y+3,62,2,edge)
            for j in range(3):
                x=7+j*18
                s.rect(x-1,y+8,14,19,edge)
                s.rect(x,y+7,12,2,trim)
                on=level==2 and rng.random()<.49
                s.rect(x,y+10,12,15,lit if on else glass)
                s.poly(glint if not on else 0xfff6a9,(x,y+10),(x+11,y+10),(x,y+22))
                s.rect(x+5,y+10,2,15,edge)
                s.rect(x,y+16,12,1,edge)
                s.rect(x-2,y+25,16,2,trim)
                s.rect(x-2,y+27,16,1,dark)
                if j==1 and level==0 and row and index%2:
                    s.rect(x,y+22,12,4,0x466556)
                    for t in range(8): s.rect(x+rng.randrange(11),y+rng.randrange(20,24),2,2,0xff7379)
        if level==2:
            s.rect(1,y0+1,62,1,awning)
            s.rect(2,y0+3,60,1,WHITE)
            s.rect(1,y0+4,1,60,awning)
    if level==2:
        s.rect(0,3,64,2,awning)
        s.rect(0,5,64,1,WHITE)
        s.rect(0,19,64,1,awning)
        for i in range(0,60,4): s.rect(i+2,22,2,1,WHITE)
    return s

def road():
    a=Surface(256,256,INK)
    for lev,(base,d1,d2,light) in enumerate([
        (0x545777,0x484d6e,0x626588,0x858aa3),
        (0x76547c,0x65436e,0x815e84,0xad7390),
        (0x2d2453,0x231b4b,0x3c3069,0x794095)]):
        s=Surface(128,128,base)
        for x in [0,124]: s.rect(x,0,4,128,d1)
        for i in range(650):
            x,y=rng.randrange(128),rng.randrange(128)
            s.rect(x,y,rng.choice([1,1,1,2,3]),1,rng.choice([base,d1,d2]))
        for x in [11,30,54,73,96,115]:
            for y in range(0,128,3):
                s.rect(x+rng.randrange(-1,2),y,2,3,rng.choice([base,base,d1]))
        if lev==2:
            for k,x in enumerate([0,8,110,121]):
                for j in range(35):
                    y=rng.randrange(128)
                    s.rect(x+rng.randrange(6),y,rng.randint(1,4),rng.randrange(1,5),
                           rng.choice([0x51417e,0x5c356a,0x235382,0x68326c] if k%2 else [light,0x2664a0,0x9b487b]))
        for x,y in [(1,44),(121,97)]:
            s.rect(x,y,6,11,d1)
            for t in range(4): s.rect(x+1,y+2*t+2,4,1,light)
        a.paste(s,(lev%2)*128,(lev//2)*128)
    # Sidewalk, curb and boardwalk shared across the routes.
    for y in range(128,256,32):
        for x in range(128,256,32):
            a.rect(x,y,32,32,0x756e88)
            a.rect(x+1,y+1,31,31,0xe4d4c7)
            a.rect(x+2,y+2,30,30,rng.choice([0xb9b4bf,0xc5c1c9,0xccbfbf]))
            for _ in range(4): a.rect(x+rng.randrange(2,28),y+rng.randrange(2,30),3,1,0xab9fa5)
    return a

def props():
    a=Surface(256,256)
    # News van rear doors, side skin and broadcast livery.
    for x,w in ((0,96),(96,112)):
        a.rect(x,0,w,64,0x8794bc)
        a.rect(x+1,1,w-2,61,WHITE)
        a.rect(x+1,2,w-2,6,0xc9dded)
        a.rect(x+1,8,w-2,36,0x174d99)
        a.rect(x+1,9,w-2,3,0x3283c5)
        a.rect(x+1,46,w-2,6,0xef3947)
        a.rect(x+1,55,w-2,6,0xa9bbd6)
        for i in (x+3,x+w-10):
            a.rect(i,47,7,14,INK)
            a.rect(i+1,48,5,6,0xc71436)
            a.rect(i+1,49,5,2,0xff9a59)
            a.rect(i+1,56,5,3,0xffb532)
        a.letters(x+w//2-33,21,'PRESS',0x0e2857,True,2)
        a.letters(x+w//2-33,19,'PRESS',WHITE,True,2)
        a.rect(x+w//2-11,54,22,7,0x373c67)
        a.rect(x+w//2-8,56,15,3,0xffcf39)
    # Moon above the neon skyline, with a transparent border.
    a.oval(192,150,13,13,0xffce85)
    a.oval(191,149,12,12,0xffebaf)
    a.oval(190,148,11,11,0xffffdb)
    for dx,dy,r in [(3,-5,2),(-6,1,3),(4,6,2),(6,-2,1),(-2,7,1)]:
        a.oval(192+dx,150+dy,r,r,0xffdfa1)
    # The folder, wax stamp and toast have thick polygonal edges in game.
    s=Surface(80,52,0xffbd23)
    s.rect(2,2,76,47,0xffde51)
    s.rect(3,2,74,4,0xfff392)
    s.rect(3,36,74,11,0xffaf27)
    s.rect(5,10,70,33,0x981537)
    s.rect(5,8,70,32,0xf8343d)
    s.rect(7,10,66,28,WHITE)
    s.rect(9,12,62,24,0xef263c)
    s.letters(22,15,'TOP',WHITE,True)
    s.letters(18,26,'SECRET',WHITE,True)
    a.paste(s,0,64)
    for i,(t,c) in enumerate(zip(['CITY HALL','SUNSET PIER','NEON MILE'],[0x18846b,0xcb3441,0x5846a3])):
        y=128+i*38
        a.rect(0,y,160,38,0x262541)
        a.rect(2,y+2,156,34,WHITE)
        a.rect(4,y+4,152,30,c)
        a.letters(80-len(t)*6,y+12,t,WHITE,False,2)
        for p in [15,144]:
            a.line(WHITE,(p,y+11),(p,y+26),size=3)
            a.line(WHITE,(p-5,y+21),(p,y+26),(p+5,y+21),size=3)
    return a

with (OUT/'streets.bin').open('wb') as data:
    def page(name,s):
        output_page(name,256,256,s.data,'--preview' in sys.argv)
        data.write((OUT/(name+'.bin')).read_bytes())
    for lev in range(3):
        surface=Surface(256,256)
        for i in range(4): surface.paste(block(lev,i),64*i,0)
        page('city'+str(lev),surface)
    page('asphalt',road())
    page('objects',props())
