"""Layered 8-bit street sets for the day, dusk and night runs."""
import random
import sys
from pixels import Surface, OUT, output_page

# Lighting ramps, near-black through sunlit edges with two accent colours.
RAMPS = [
    (0x363666,0x464984,0x5861a0,0x8d9fd1,0xabc9ec,0xffdcab,0xb96669,0xf6937b,
     0xfbd67f,0x54cece,0xa9e5ed,0x2d5571,0x337782,0x5bb274,0x9cda77),
    (0x392456,0x5a416a,0x7b4777,0xb1718e,0xf2988c,0xffd292,0xb95168,0xf78171,
     0xffb55c,0xee98a9,0xffd8b3,0x513161,0x67446e,0xb36a73,0xfa987a),
    (0x18193f,0x262360,0x353880,0x434694,0x6c65bb,0xffcbbf,0x7b397d,0xfd5dac,
     0xffc064,0x4ddadd,0xa1edff,0x22224f,0x26336d,0x285182,0x4b79a2)
]

def scene(level):
    rng = random.Random(237+level)
    pick = rng.choice
    r = rng.randrange
    ink,deep,dark,mid,light,cream,brick,red,gold,blue,glass,l1,l2,l3,l4 = RAMPS[level]
    night = level==2
    s=Surface(1024,112)
    # The ground edge is at 112. Keep a generous band of negative space for flight.
    def tree(x,h=41):
        y=112-h
        s.rect(x-3,y+3,6,h-3,ink)
        s.rect(x-1,y+6,2,h-6,l2)
        s.line(ink,(x-8,y+16),(x,y+27),(x+9,y+15),size=2)
        for dx,dy,w in ((-9,9,11),(10,10,12),(0,1,13),(1,13,11)):
            s.oval(x+dx,y+dy,w,w-2,l1)
            s.oval(x+dx-1,y+dy-3,w-1,w-4,l2)
            for i in range(14):
                xx = x+dx+r(-w+4,w-3)
                yy = y+dy+r(-w+3,-1)
                s.oval(xx,yy,r(2,6),r(1,4),l3)
                if i%2==0: s.rect(xx-2,yy-2,r(2,5),2,l4)
        s.rect(x-5,109,10,3,ink)

    def shop(x,w,h,name,awning,sign,body,tower=0):
        y=112-h
        if tower:
            rx=x+w*2//3
            s.rect(rx,y-8,2,8,ink)
            s.rect(rx+13,y-8,2,8,ink)
            s.line(ink,(rx,y-1),(rx+14,y-13))
            s.line(ink,(rx,y-13),(rx+14,y-1))
            s.rect(rx-2,y-22,19,15,deep)
            s.rect(rx,y-22,5,13,dark)
            s.rect(rx-3,y-11,20,2,ink)
            s.poly(ink,(rx-4,y-22),(rx+6,y-28),(rx+18,y-22))
        s.rect(x+8,y-7,13,7,deep)
        s.rect(x+9,y-6,8,3,mid)
        s.rect(x,y,w,h,body)
        s.rect(x,y,3,h,ink); s.rect(x+3,y,w-3,3,deep)
        s.rect(x,y-2,w,3,mid)
        s.rect(x,y-2,w,1,light)
        for _ in range(15):
            s.rect(x+r(2,w-5),y+r(4,h-1),4,1,deep)
        # Upper storeys.
        for cy in range(y+6,112-45,15):
            for cx in range(x+6,x+w-9,14):
                s.rect(cx,cy,9,11,deep)
                s.rect(cx+1,cy+1,7,8,pick([mid,mid,light,brick,cream if night else glass]))
                s.rect(cx+4,cy+2,1,8,dark)
                s.rect(cx,cy+4,9,1,dark)
                s.rect(cx-1,cy+10,10,1,mid)
        s.rect(x+3,82,w-6,30,ink)
        for cx in range(x+6,x+w-13,15):
            s.rect(cx,89,12,18,deep)
            s.rect(cx,90,11,11,mid if night else dark)
            s.poly(blue if night else mid,(cx,90),(cx+6,90),(cx,96))
            s.rect(cx+2,93,2,6,light)
            s.rect(cx+2,104,6,2,dark)
        s.rect(x+w-19,89,13,23,deep);s.rect(x+w-17,90,9,12,dark)
        s.rect(x+w-17,103,2,2,cream)
        s.rect(x+1,68,w-2,16,ink)
        s.rect(x+2,69,w-4,14,sign)
        s.rect(x+3,70,w-6,1,awning)
        s.letters(x+(w-(6*len(name)))//2,73,name,cream if not night else awning)
        if night:
            s.rect(x+1,83,w-2,2,awning)
            s.rect(x+4,86,w-8,1,sign)
            s.rect(x+2,88,2,24,sign)
            s.rect(x+w-4,88,2,24,sign)
            s.rect(x+7,91,w//3,3,awning)
        else:
            for i,cx in enumerate(range(x+2,x+w-5,6)):
                s.rect(cx,83,6,6,awning if i%2 else light)
                s.rect(cx,88,6,2,brick if i%2 else mid)
        s.rect(x,110,w,2,deep)

    def lightpost(x):
        s.rect(x-1,52,3,60,ink)
        s.rect(x-2,103,5,9,deep)
        s.rect(x-1,55,1,50,mid)
        s.line(deep,(x-1,54),(x+4,49),(x+12,49),size=2)
        s.rect(x+7,48,12,4,deep)
        s.rect(x+8,51,10,2,cream if night else light)
        if night:
            s.rect(x+8,53,10,1,gold)
            s.rect(x+10,54,6,1,brick)
        s.rect(x-4,65,9,9,ink)
        s.rect(x-3,66,7,7,brick)
        s.rect(x-2,69,5,1,cream)

    def kiosk(x):
        s.rect(x,82,19,30,ink)
        s.rect(x+2,84,15,25,red)
        s.rect(x-1,82,21,3,brick)
        s.rect(x+3,86,13,14,deep)
        s.rect(x+4,87,11,10,light)
        s.rect(x+5,88,9,2,ink)
        s.rect(x+6,92,3,4,dark)
        s.rect(x+10,92,4,1,deep)
        s.rect(x+10,94,4,1,deep)
        s.rect(x+4,102,10,2,brick)

    def fence(x,w):
        s.rect(x,92,w,3,deep)
        s.rect(x,92,w,1,light)
        s.rect(x,106,w,3,deep)
        for p in range(x,x+w,9):
            s.rect(p,94,2,18,deep)
            s.rect(p,94,1,18,mid)
        for p in range(x,x+w,54):
            s.rect(p-1,90,5,22,ink)
            s.rect(p-1,90,2,22,dark)
            s.rect(p-2,89,7,3,mid)
            s.rect(p-2,89,7,1,light)

    def palm(x,h):
        for i in range(h):
            dx=x-int(7*(i/h)**2)
            s.rect(dx-2,111-i,5,1,ink if i%5==0 else l1)
            s.rect(dx-2,111-i,1,1,l3)
        for f in (-1,1):
            for i,j in [(24,6),(19,-6),(13,13),(7,-12)]:
                k=x-7
                y=112-h
                b=k+f*i
                s.poly(l1,(k,y),(k+f*i//2,y+j-8),(b,y+j),(b+2*f,y+j+6),
                       (b-3*f,y+j+2),(b-3*f,y+j+5),(k+f*i//2,y+j-1))
                s.line(l2,(k,y),(k+f*i//2,y+j-7),(b,y+j))
                s.line(l3,(k+f*2,y-3),(k+f*i//2,y+j-8),(b,y+j-1))

    if level==0:
        for x in range(0,1024,24):
            s.oval(x,108,19,13,l1)
            s.oval(x-2,102,15,10,l2)
        fence(0,1024)
        for x in (6,75,125,204,267,398,485,530,604,666,720,896,989):
            tree(x,r(28,65))
        shop(279,79,62,"BAGELS",red,brick,dark)
        shop(359,86,77,"THE DAILY",blue,deep,brick,1)
        shop(761,88,62,"CRUMB CO.",gold,deep,dark,1)
        for x in [87,537,925]: kiosk(x)
        for x in [30,234,458,615,880]: lightpost(x)
    elif level==1:
        s.rect(0,93,1024,19,dark)
        for i in range(400):
            s.rect(r(1024),r(93,111),r(1,13),1,pick([mid,light,brick,gold]))
        for x in [118,381,755,948]:
            s.poly(deep,(x,93),(x+46,93),(x+39,99),(x+7,99))
            s.rect(x+21,55,2,40,ink)
            s.poly(light,(x+19,58),(x+2,89),(x+19,89))
            s.poly(red,(x+25,65),(x+25,89),(x+40,89))
            s.rect(x+22,56,6,2,gold)
        fence(0,1024)
        for x,h in ((35,48),(75,69),(200,53),(307,42),(457,70),(514,49),
                    (569,63),(715,53),(813,47),(881,61),(995,48)):
            palm(x,h)
        shop(229,70,46,"CHIPS",red,brick,mid)
        shop(606,87,58,"THE PIER",blue,deep,brick)
        for x in [193,367,735,942]: lightpost(x)
    else:
        for x in range(0,1024,28):
            h=r(32,61)
            s.rect(x,112-h,28,h,deep)
            for yy in range(116-h,105,8):
                for xx in range(x+4,x+24,6):
                    s.rect(xx,yy,4,4,pick([dark,mid,brick,ink]))
        fence(0,1024)
        shop(11,68,61,"NOODLES",red,brick,dark)
        shop(80,98,75,"ARCADE",blue,dark,deep,1)
        shop(304,81,63,"LIVE TV",gold,brick,deep)
        shop(386,71,46,"MOTEL",red,dark,brick)
        shop(505,83,88,"THE COO",blue,dark,brick,1)
        shop(696,98,62,"DISCO",red,brick,dark)
        shop(794,99,49,"HOT WINGS",gold,dark,deep)
        for x in [198,255,488,623,661,932,984]: tree(x,r(27,53))
        for x in [190,411,643,956]: lightpost(x)
        for x in (44,268,482,938): kiosk(x)
        for x,y,label,color in ((100,16,"PLAY",red),(413,28,"ZZZ",blue),(731,15,"COO",red)):
            s.rect(x,y,15,51,ink)
            s.rect(x+1,y+1,13,49,brick)
            s.rect(x+2,y+2,11,47,deep)
            for u,ch in enumerate(label): s.letters(x+5,y+5+u*11,ch,color,True)
    # Road and pavement, a separate, faster-moving layer.
    road=Surface(256,64,deep)
    road.rect(0,0,256,8,mid)
    road.rect(0,0,256,1,light)
    road.rect(0,6,256,1,light)
    road.rect(0,8,256,3,ink)
    for x in range(0,256,32):
        road.line(dark,(x,1),(x-2,6))
        road.rect(x,7,15,2,cream if x%64 else gold)
    for _ in range(40):
        road.rect(r(256),r(12,56),r(1,8),1,pick([ink,dark]))
    for x in range(0,256,64):
        road.rect(x,28,34,2,mid)
        road.rect(x,28,34,1,light)
        road.rect(x+20,52,34,2,mid)
    road.rect(0,58,256,1,ink)
    road.rect(0,59,256,2,gold)
    road.rect(0,62,256,2,ink)
    if night:
        for _ in range(35):
            road.rect(r(256),r(13,56),r(6,21),1,pick([brick,dark,mid]))
    return s,road

if __name__=="__main__":
    with (OUT/"streets.bin").open("wb") as dest:
        for level in range(3):
            s,road = scene(level)
            for i in range(3):
                target=Surface(256,224)
                if i<2:
                    target.paste(s,-i*512,0)
                    target.paste(s,-i*512-256,112)
                else:
                    target=road
                output_page("layer",256,target.h,target.data,"--preview" in sys.argv)
                dest.write((OUT/"layer.bin").read_bytes())
