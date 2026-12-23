"""Pixel animations for the bird, cyclists, rooftop patrol and PRESS van."""
import math
import sys
from pixels import Bank, Surface, INK, WHITE

# Ink, slate, lavender and a warm rim light tie all moving objects together.
DARK, NAVY, BLUE = 0x282052, 0x3b3874, 0x52589e
DIM, LILAC, LIGHT = 0x7c84ca, 0xa5b4ec, 0xe2e6ff
TEAL, GREEN, SEA = 0x165586, 0x04bcac, 0x71ffdf
VIOLET, MAUVE, PINK = 0x613898, 0xb450d9, 0xff88c3
WINE, RED, CORAL = 0x941d4c, 0xf53348, 0xff8167
RUST, ORANGE, GOLD, LEMON = 0xac431d, 0xf47b19, 0xffc32b, 0xfff584

def wing(frame, far):
    # Leading edge, wrist, tip of each primary feather, and shoulder.
    key = [
        [(24,23),(20,12),(5,1),(6,6),(5,9),(9,13),(9,15),(14,19),(22,26)],
        [(24,23),(18,15),(2,5),(5,10),(2,12),(7,15),(7,18),(13,20),(22,27)],
        [(25,24),(15,20),(1,15),(3,18),(2,20),(8,22),(7,24),(12,26),(23,28)],
        [(25,25),(16,27),(1,32),(6,34),(4,37),(10,36),(10,39),(16,36),(24,30)],
        [(26,25),(20,34),(10,46),(16,44),(16,46),(21,41),(22,42),(25,36),(28,27)],
        [(26,24),(19,29),(8,39),(14,38),(13,40),(18,37),(20,37),(23,33),(27,28)],
        [(25,24),(14,23),(1,24),(5,26),(4,28),(10,29),(10,31),(17,31),(24,29)],
        [(25,24),(19,16),(4,7),(6,12),(4,14),(9,16),(9,19),(15,21),(22,27)],
    ][frame]
    if far:
        key = [(x+9 + (24-x)//3, min(44,y+2)) for x,y in key]
    s = Surface(52,50)
    a,b,c,d,e,f,g,h,i = key
    def mix(a,b,k): return (round(a[0]+(b[0]-a[0])*k), round(a[1]+(b[1]-a[1])*k))
    s.poly(NAVY if far else BLUE,*key)
    s.poly(DARK if far else NAVY,c,d,e,f,g,h,mix(h,b,.25),mix(c,b,.8))
    for p,q in ((c,d),(e,f),(g,h)):
        s.line(BLUE if far else DIM,p,mix(p,b,.8))
        s.line(INK,q,mix(q,b,.55))
    s.poly(DIM if far else LILAC, a,b,mix(b,c,.4),mix(g,i,.47),h,i)
    s.line(NAVY,mix(b,c,.28),mix(g,i,.48),size=2)
    s.line(BLUE,mix(a,b,.68),mix(h,i,.43),size=2)
    s.poly(BLUE if far else LIGHT,a,mix(a,b,.56),mix(h,i,.65),i)
    s.line(LILAC if far else WHITE,c,b,a)
    return s.outlined()

def pigeon(frame):
    s = Surface(52,50)
    s.paste(wing(frame,True))
    # Pink claws and trailing fan.
    s.line(WINE,(23,30),(15,35),(13,34),size=3)
    s.line(PINK,(22,30),(16,34),(12,32))
    s.line(RED,(25,31),(20,35),(16,36),size=2)
    s.line(PINK,(23,32),(20,34),(16,35))
    s.poly(DARK,(4,23),(24,25),(22,32),(5,30))
    s.poly(DIM,(4,22),(24,24),(19,29),(6,27))
    s.line(NAVY,(8,23),(10,29),size=2)
    s.line(LIGHT,(4,22),(19,24))
    s.oval(26,26,12,7,NAVY)
    s.oval(26,25,12,6,LILAC)
    s.oval(26,25,10,5,LIGHT)
    s.oval(30,27,6,3,WHITE)
    # Neck changes from teal to purple.
    s.oval(34,24,7,7,VIOLET)
    s.oval(34,22,7,6,TEAL)
    s.poly(MAUVE,(28,24),(31,24),(34,28),(38,28),(34,30),(30,28))
    s.line(PINK,(29,25),(32,28),(33,28))
    s.poly(GREEN,(28,22),(30,18),(35,22),(40,22),(40,25),(34,26))
    s.line(SEA,(30,20),(33,23),(36,24))
    s.dot(31,24,SEA); s.dot(37,25,SEA)
    s.oval(36,17,7,6,NAVY)
    s.oval(36,16,7,5,BLUE)
    s.poly(DIM,(29,17),(31,12),(36,10),(40,12),(36,12),(31,16))
    s.line(LIGHT,(31,13),(33,11),(37,11))
    s.oval(38,17,4,3,INK)
    s.oval(38,17,3,2,ORANGE)
    s.oval(38,17,2,2,GOLD)
    s.rect(39,16,2,3,INK); s.dot(38,16,WHITE)
    s.line(INK,(33,13),(39,15),(42,14),size=2)
    s.poly(INK,(41,18),(44,18),(49,22),(43,22),(40,20))
    s.line(NAVY,(44,20),(47,21))
    s.oval(43,18,2,1,WHITE)
    s.dot(44,19,LILAC)
    s.line(DARK,(38,21),(41,20))
    s = s.outlined()
    s.paste(wing(frame,False))
    return s

def folder():
    s = Surface(25,20)
    s.poly(RUST,(2,4),(12,4),(13,2),(21,2),(24,15),(5,18))
    s.poly(WHITE,(3,5),(20,2),(21,6),(4,8))
    s.line(LILAC,(5,5),(20,3))
    s.poly(ORANGE,(1,8),(21,5),(23,16),(4,18))
    s.poly(GOLD,(1,7),(21,4),(22,14),(4,16))
    s.line(LEMON,(1,7),(21,4))
    s.line(LEMON,(2,8),(4,15))
    s.poly(RED,(5,10),(19,7),(20,12),(6,15))
    for x in range(7,19,3):
        y=11-(x-7)//4
        s.line(WHITE,(x,y-1),(x+1,y+1))
        s.dot(x+1,y-1,LEMON)
    return s.outlined()

def bread():
    s = Surface(22,20)
    s.poly(RUST,(3,8),(16,5),(20,15),(8,18))
    s.oval(9,7,8,5,RUST)
    s.oval(9,6,8,5,ORANGE)
    s.poly(ORANGE,(4,8),(16,5),(19,14),(8,17))
    s.oval(9,6,6,3,LEMON)
    s.poly(LEMON,(5,7),(15,5),(17,13),(9,15))
    s.line(WHITE,(4,6),(6,4),(12,3))
    s.dot(9,8,GOLD); s.dot(12,11,GOLD); s.dot(13,9,ORANGE)
    return s.outlined()

def poop():
    s = Surface(12,15)
    s.poly(WHITE,(5,1),(8,4),(8,7),(10,10),(8,13),(3,13),(1,10),(3,7),(5,6))
    s.oval(6,10,4,3,LILAC)
    s.oval(5,9,4,3,WHITE)
    s.oval(6,9,2,2,0x916038)
    s.line(0xc9974e,(4,9),(6,7))
    s.dot(5,8,WHITE)
    return s.outlined()

def splat():
    s = Surface(28,16)
    s.oval(13,10,10,4,DIM)
    s.oval(13,9,10,4,WHITE)
    s.oval(6,11,3,3,WHITE)
    s.oval(21,11,2,3,WHITE)
    s.poly(WHITE,(1,3),(10,8),(11,2),(15,7),(24,1),(19,9),(24,8),(26,12),(6,11))
    s.oval(13,8,4,2,0xc59965)
    s.line(WHITE,(10,7),(16,7))
    s.dot(25,5,WHITE);s.dot(15,1,WHITE)
    return s.outlined()

def heart():
    s=Surface(13,12)
    s.poly(WINE,(1,3),(3,1),(5,1),(6,3),(8,1),(10,1),(11,3),(11,6),(6,10),(1,6))
    s.poly(RED,(1,3),(3,1),(5,1),(6,3),(8,1),(10,1),(11,3),(10,5),(6,8),(1,5))
    s.rect(3,2,2,1,WHITE); s.dot(2,3,CORAL)
    return s.outlined()

def drone(frame):
    s=Surface(38,24)
    # Spinning rotor blades, brackets, central camera and red warning light.
    for x in [7,30]:
        s.rect(x-4,6,9,4,DARK)
        s.rect(x-2,3,5,5,BLUE)
        s.rect(x-2,4,5,2,RED)
        s.line(NAVY,(x,8),(18,13),size=3)
        s.rect(x-1,1,3,4,INK)
        r=[6,3,6,2][frame]
        s.rect(x-r,2,r*2+1,2,DARK)
        s.rect(x-r,2,r*2,1,DIM)
    s.poly(INK,(11,18),(8,22),(11,22),(14,19),(24,19),(27,22),(30,22),(26,16))
    s.oval(18,13,10,7,DARK)
    s.oval(18,11,10,6,RED)
    s.rect(12,6,12,2,CORAL)
    s.rect(10,9,5,1,WHITE)
    s.oval(16,14,6,5,INK)
    s.oval(16,14,4,4,NAVY)
    s.oval(15,14,3,3,WINE)
    s.oval(15,14,2,2,RED if frame!=2 else WHITE)
    s.rect(14,12,2,2,LEMON)
    s.rect(23,11,4,2,INK)
    s.dot(25,11,GOLD)
    s.line(INK,(9,8),(16,11),(22,8),size=2)
    return s.outlined()

def gull(frame):
    s=Surface(40,32)
    y=[1,6,15,26,21,10][frame]
    s.poly(DIM,(17,17),(27,16),(36,y),(31,min(28,y+8)),(24,19))
    s.poly(BLUE,(18,15),(38,12),(36,18),(25,20))
    s.oval(21,17,10,5,LILAC)
    s.oval(20,16,10,4,WHITE)
    s.oval(12,14,5,5,LIGHT)
    s.oval(12,13,5,4,WHITE)
    s.poly(ORANGE,(9,14),(1,16),(1,18),(9,17))
    s.line(GOLD,(1,16),(7,14))
    s.oval(11,14,2,1,INK)
    s.line(INK,(9,13),(14,11))
    s.dot(10,14,RED)
    s.poly(NAVY,(16,16),(21,15),(34,y),(32,y+4),(34,y+5),(28,y+7),(22,20))
    s.poly(LILAC,(16,16),(22,14),(31,(y+3)),(28,y+6),(22,19))
    s.line(WHITE,(16,16),(22,14),(31,y+3))
    return s.outlined()

def basics(bank):
    def sequence(name,fn,n):
        for frame in range(n): bank.add(name if not frame else "",fn(frame))
    sequence("BIRD",pigeon,8)
    sequence("DRONE",drone,4)
    sequence("GULL",gull,6)
    for name,fn in (("FILE_ICON",folder),("TOAST",bread),("DROP",poop),
                    ("SPLAT",splat),("HEART",heart)):
        bank.add(name,fn())

def wheel(s, x, y, phase, radius=9):
    # A narrow double rim, rotating pairs of spokes and a small reflector.
    for offset in range(0,180,45):
        t=math.radians(offset + phase*15)
        dx,dy=round((radius-1)*math.cos(t)),round((radius-1)*math.sin(t))
        s.line(DIM if offset%90 else LIGHT,(x+dx,y+dy),(x-dx,y-dy))
    for r,thick,color in ((radius,3,INK),(radius-1,1,LILAC)):
        path=[(x+round(r*math.cos(t*math.pi/24)),y+round(r*math.sin(t*math.pi/24))) for t in range(49)]
        s.line(color,*path,size=thick)
    t=phase*math.pi/3
    s.rect(x+round(7*math.cos(t)),y+round(7*math.sin(t)),2,1,GOLD)
    s.oval(x,y,2,2,NAVY); s.dot(x,y,LIGHT)

JERSEYS = [
    (WINE,RED,CORAL, 0xc96846,0xffb370,0xffda9c),
    (TEAL,0x03b8e8,0x79fbff, 0x713332,0xb55b42,0xf79b66),
    (RUST,GOLD,LEMON, 0x9f503a,0xe08651,0xffba7d),
    (VIOLET,MAUVE,PINK, 0xc66959,0xffab7c,0xffdeae),
    (DARK,BLUE,DIM, 0xb05045,0xec955c,0xffc192)
]

def cyclist(kind,phase):
    s = Surface(54,54)
    shade,jersey,rim,skin_shadow,skin,cheek = JERSEYS[kind]
    mayor = kind==4
    x0,y0 = 12,42
    x1 = 41
    wheel(s,x0,y0,phase)
    wheel(s,x1,y0,phase)
    # Pedals run opposite each other on the crank. Knees track a fixed-length shin.
    crank = (25,42)
    dx = round(math.cos(phase*math.pi/3)*5)
    dy = round(math.sin(phase*math.pi/3)*5)
    bob = [0,1,0,0,1,0][phase]
    hip = (18,24+bob)
    def leg(side):
        pedal = (25+side*dx,41+side*dy)
        knee = (30+side*dx//2,31+bob+side*dy)
        s.line(INK,hip,knee,pedal,size=5)
        s.line(skin_shadow if side<0 else skin,knee,pedal,size=3)
        s.line(DARK,hip,knee,size=4)
        if side>0:
            s.line(cheek,knee,(knee[0]-1,knee[1]+3))
            s.line(BLUE,(17,hip[1]-1),(knee[0],knee[1]-1),size=2)
            s.line(jersey,(knee[0]-3,knee[1]-3),(knee[0]-5,knee[1]+1),size=2)
        s.rect(pedal[0]-3,pedal[1]-1,10,4,INK)
        s.rect(pedal[0]-2,pedal[1],7,1,WHITE)
    leg(-1)
    # Frame and drop handlebars.
    frame=[(12,42),(19,29),(35,27),(25,42),(12,42)]
    fork=[(41,42),(35,27),(35,23),(41,23),(42,26),(39,28)]
    paint = GOLD if mayor else jersey
    for path in (frame,[(17,25),(25,42)],fork):
        s.line(INK,*path,size=3)
        s.line(paint,*path)
    s.rect(12,25,10,3,INK)
    s.line(0xb7daf8,(13,43),(25,43))
    s.oval(25,42,3,3,DARK)
    s.oval(25,42,2,2,DIM)
    s.line(INK,(25-dx,42-dy),(25+dx,42+dy),size=2)
    leg(1)
    # Seated torso, exposed mid-arm and fingerless cycling glove.
    rider=Surface(54,54)
    if mayor:
        a=math.floor(2*math.sin(math.pi*phase/3))
        rider.poly(WINE,(29,12),(4,18+a),(1,23+a),(20,26),(29,20))
        rider.poly(RED,(29,12),(7,16+a),(3,20+a),(19,21),(29,18))
        rider.line(GOLD,(4,20+a),(14,18+a),(24,17))
    rider.oval(18,22,6,4,DARK)
    rider.poly(shade,(13,19),(21,12),(29,11),(32,16),(23,24),(16,23))
    rider.poly(jersey,(13,19),(22,12),(29,11),(30,14),(21,22))
    rider.line(rim,(15,18),(22,12),(27,12),size=2)
    rider.line(LEMON if mayor else WHITE,(15,17),(22,22),size=2)
    rider.line(shade,(15,20),(19,22))
    rider.line(INK,(27,16),(32,23),(39,24),size=6)
    rider.line(skin_shadow,(28,16),(32,23),(40,23),size=4)
    rider.line(skin,(28,15),(32,21),(40,22),size=3)
    rider.line(cheek,(32,20),(37,21))
    rider.oval(27,15,4,4,shade)
    rider.oval(27,14,3,3,jersey)
    rider.line(WHITE,(27,18),(31,15))
    rider.rect(38,21,5,4,DARK); rider.dot(41,21,WHITE)
    # Distinct noses, hair and helmets. The last cyclist is Mayor Crumb.
    rider.oval(33,11,6,6,skin_shadow)
    rider.oval(34,11,6,5,skin)
    rider.rect(39,11,3,2,cheek)
    rider.rect(34,14,5,1,INK)
    rider.rect(35,15,3,1,cheek)
    rider.oval(28,9,3,5,DARK)
    rider.rect(29,11,2,2,skin)
    if kind==2:
        rider.line(RUST,(28,9),(21,8),(15,6),(11,7),size=4)
        rider.line(ORANGE,(27,8),(20,7),(15,5),(11,6))
        rider.rect(23,6,2,4,RED)
    if mayor:
        rider.rect(27,6,13,3,WHITE)
        rider.rect(29,1,10,6,INK)
        rider.rect(30,1,8,6,NAVY)
        rider.rect(30,2,1,3,LILAC)
        rider.rect(29,5,10,2,GOLD)
        rider.rect(26,7,16,2,DARK)
        rider.rect(36,9,3,3,WHITE); rider.dot(38,11,INK)
        rider.line(DARK,(34,10),(38,9))
        rider.line(DARK,(32,13),(34,14),(38,12),(41,14),(43,13),size=2)
    else:
        rider.rect(32,9,9,2,INK)
        rider.rect(35,10,5,3,DARK)
        rider.line(SEA,(36,11),(39,10))
        rider.rect(31,10,1,4,DARK)
        rider.poly(shade,(23,8),(27,4),(32,2),(38,3),(41,6),(41,9),(33,8),(29,10))
        rider.poly(jersey,(23,8),(28,4),(32,2),(38,3),(41,7),(32,6),(28,8))
        rider.line(rim,(26,6),(31,3),(36,3),size=2)
        rider.line(WHITE,(33,3),(36,6),size=2)
        rider.line(INK,(27,7),(30,6))
        rider.line(INK,(31,6),(33,6))
        rider.line(INK,(37,4),(39,6))
    s.paste(rider.outlined(),0,bob)
    return s

def van():
    s=Surface(94,59)
    for x in (18,74):
        s.oval(x,50,7,7,INK)
        s.oval(x,50,5,5,NAVY)
        s.oval(x,50,4,4,LILAC)
        s.oval(x,50,2,2,DARK)
        s.dot(x-1,49,WHITE)
    # Satellite receiver on roof
    s.line(DARK,(29,18),(26,9),size=4)
    s.poly(LILAC,(15,10),(32,1),(32,8),(29,12),(23,14),(19,13))
    s.line(NAVY,(16,11),(26,13),(30,10))
    s.line(WHITE,(15,10),(32,1),size=2)
    s.line(DARK,(24,11),(19,3),size=2)
    s.oval(19,3,2,2,RED)
    s.rect(18,2,2,1,WHITE)
    # Body
    s.poly(BLUE,(2,18),(57,18),(73,21),(82,35),(90,38),(91,50),(82,51),
           (78,44),(70,44),(65,51),(26,51),(22,44),(14,44),(10,51),(2,51))
    s.poly(LILAC,(2,18),(57,18),(73,21),(82,35),(89,38),(89,43),(2,43))
    s.poly(WHITE,(3,18),(57,18),(73,21),(81,35),(88,38),(88,40),(3,40))
    s.rect(4,16,54,4,WHITE)
    s.rect(6,14,7,2,BLUE)
    s.rect(39,14,6,2,BLUE)
    s.rect(48,13,8,3,WINE)
    s.rect(49,13,5,2,RED)
    s.rect(2,41,87,3,RED)
    s.rect(3,22,54,17,0x17519e)
    s.rect(5,23,50,1,0x2879be)
    s.letters(9,28,"PRESS",WHITE,True)
    s.poly(DARK,(60,22),(71,22),(80,35),(60,35))
    s.poly(TEAL,(61,23),(69,23),(75,32),(61,32))
    s.poly(0x5cc6e8,(61,23),(69,23),(65,28),(61,28))
    s.line(LIGHT,(70,24),(76,33))
    s.rect(61,37,6,2,NAVY)
    s.rect(78,36,2,3,BLUE)
    s.rect(87,38,4,3,GOLD)
    s.rect(88,38,2,2,WHITE)
    s.rect(2,43,3,6,WINE)
    s.rect(1,44,3,3,CORAL)
    s.rect(2,49,8,3,DARK)
    s.rect(83,48,9,3,DARK)
    s.rect(30,50,32,2,INK)
    s.line(BLUE,(58,21),(58,48))
    for x in (16,72):
        s.line(NAVY,(x-6,49),(x-3,44),(x+6,44),(x+10,49))
    return s.outlined()

def umbrella():
    s=Surface(60,25)
    s.rect(28,1,4,7,DARK)
    s.rect(29,1,2,4,GOLD)
    s.poly(WINE,(1,22),(5,15),(11,10),(18,7),(29,5),(40,6),(49,11),(55,16),
           (58,22),(50,21),(44,23),(30,21),(17,23),(10,21))
    s.poly(RED,(2,20),(6,14),(12,10),(23,6),(31,5),(43,8),(50,11),
           (56,18),(46,16),(40,17),(30,15),(17,18),(11,17))
    s.poly(LILAC,(12,21),(17,14),(23,9),(29,5),(26,12),(24,22),(18,22))
    s.poly(WHITE,(14,17),(20,10),(29,5),(25,11),(24,16),(19,18))
    s.poly(LILAC,(35,22),(34,14),(30,5),(38,9),(44,15),(47,21),(43,22))
    s.poly(WHITE,(35,16),(33,10),(30,5),(37,9),(43,15),(44,17))
    s.line(CORAL,(4,17),(11,11),(18,9))
    s.line(GOLD,(2,21),(9,20),(17,22),(29,20),(44,22),(50,20),(57,21))
    return s.outlined()

if __name__=="__main__":
    bank = Bank()
    basics(bank)
    bank.add("PRESS",van())
    for kind in range(len(JERSEYS)):
        for frame in range(6):
            bank.add("RIDER" if kind==0 and frame==0 else "",cyclist(kind,frame))
    bank.add("UMBRELLA",umbrella())
    bank.save("--preview" in sys.argv)
