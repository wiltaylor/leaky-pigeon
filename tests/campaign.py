"""Exercise an unmodified PS1 release through the emulator's first joypad.

The steering logic only *observes* positions in emulated RAM using the map
from the matching build. No memory or timing patches are applied to the ISO.
"""
import ctypes
import sys
import wave
from pathlib import Path
from console import Console, START, SELECT, CROSS, CIRCLE, RIGHT, UP, DOWN, LEFT
import json

TITLE, INTRO, FLIGHT, PAUSE, GUIDE, PAPER, DEFEAT, SCOOP = range(8)
class Integers(ctypes.LittleEndianStructure):
    pass
def fields(names):
    return [(k, ctypes.c_int32) for k in names.split()]
class Pickup(Integers):
    _fields_ = fields("x y z delay age")
class Van(Integers):
    _fields_ = fields("x z delay age leaving")
class Rider(Integers):
    _fields_ = fields("x z vx speed kind age hit quip id yaw")
class Foe(Integers):
    _fields_ = fields("x y z base speed kind age hit")
class State(Integers):
    _fields_ = (fields("""
        screen previous age tick level endless boss mayor_hp
        score best base_score bonus record time leaks splats chain combo health pause_item
        x y vx vy invincible reload rush kick shake carrying
        next_rider next_foe serial file_count notice_age notice news news_age focus
        van_near stage_time seed
    """)+[("folder",Pickup),("bread",Pickup),("van",Van)] +
        fields("parcel_x parcel_y parcel_z parcel_age parcel_sx parcel_sy")+
        [("bike",Rider*4),("foes",Foe*3)])

def offset(symbol):
    for line in Path("build/psx/pigeon.map").read_text().splitlines():
        if line.split()[:1]==[symbol]:
            return int(line.split()[2],16) & 0x1fffff
    raise ValueError(symbol)

def steer(g):
    x,y=g.x//16,g.y//16
    tx,ty=0,360
    if g.boss:
        tx=g.bike[0].x//16
    elif g.carrying:
        tx=g.van.x//16 if g.van.age and not g.van.leaving else 0
    elif g.folder.age:
        tx,ty=g.folder.x//16,g.folder.y//16
    elif g.bread.age and g.health<3:
        tx,ty=g.bread.x//16,g.bread.y//16
    else:
        for rider in g.bike:
            if rider.id and not rider.hit and 745<rider.z//16<1930:
                tx=(rider.x+3*rider.vx)//16
                break
    for foe in g.foes:
        if (foe.age and not foe.hit and 510<foe.z//16<1450 and
                abs(foe.x//16-x)<175 and abs(foe.y//16-ty)<105):
            ty=254 if foe.y//16>369 else 484
    # Only use the ordinary pad. The game does the aiming and collecting.
    pad=CIRCLE if g.van_near else 0
    if g.focus>=0 or g.tick%172<32: pad|=CROSS
    if x+g.vx//8<tx-21: pad|=RIGHT
    if x+g.vx//8>tx+21: pad|=LEFT
    if y+g.vy//8<ty-12: pad|=UP
    if y+g.vy//8>ty+12: pad|=DOWN
    return pad

def test(disc="web/LeakyPigeon.iso"):
    c=Console(disc)
    path=Path("build/campaign")
    path.mkdir(exist_ok=True)
    out=wave.open(str(path/"campaign.wav"),"wb")
    out.setparams((2,2,44100,0,'NONE','NONE'))
    sequence=[]
    def frames(n,pad=0):
        c.step(n,pad,out)
        if sequence and sequence[-1][0]==pad:
            sequence[-1][1]+=n
        else:
            sequence.append([pad,n])
    def tap(button):
        frames(5,button)
        frames(8)
    shots={}
    def save(name):
        if name not in shots:
            shots[name]=c.frames
            c.snap(f"campaign/{name}")
    frames(102)
    ram=c.core.memory()
    g=State.from_address(ram+offset("game"))
    peak=ctypes.c_uint.from_address(ram+offset("peak_bytes"))
    overflows=ctypes.c_uint.from_address(ram+offset("overflows"))
    triangles=ctypes.c_uint.from_address(ram+offset("triangles"))
    most_triangles=0
    fields=missed=0
    assert g.screen==TITLE and g.age>0, (g.screen,g.age)
    save("title")
    tap(SELECT)
    assert g.screen==GUIDE
    save("guide")
    tap(START)
    assert g.screen==TITLE
    tap(START)
    frames(42)
    assert g.screen==INTRO
    save("intro")
    frames(90)
    assert g.screen==FLIGHT
    tap(START)
    assert g.screen==PAUSE
    t=g.time
    frames(30)
    save("pause")
    tap(DOWN); tap(CROSS)
    assert g.screen==GUIDE
    tap(CIRCLE)
    assert g.screen==PAUSE and g.time==t
    tap(START)
    assert g.screen==FLIGHT
    for level in range(3):
        assert g.level==level
        while g.screen==INTRO: frames(1)
        while g.screen in (FLIGHT,SCOOP) and c.frames<25000:
            if g.tick==46: save(f"route{level+1}")
            if g.tick==172: save(f"street{level+1}")
            if g.leaks==1 and g.news_age==163: save(f"leak{level+1}")
            if any(r.hit==22 for r in g.bike): save(f"splat{level+1}")
            if g.van.age==60: save(f"van{level+1}")
            if g.focus>=0 and not g.reload: save("locked")
            if g.folder.age==97: save(f"file{level+1}")
            if any(f.age==68 for f in g.foes): save(f"hazard{level+1}")
            if g.bread.age==90: save(f"toast{level+1}")
            if g.van_near: save("target")
            if g.parcel_age==13: save("delivery")
            if g.boss and g.stage_time==106: save("boss")
            if g.boss and g.mayor_hp==1: save("boss_hit")
            if g.boss and g.bike[0].hit==100: save("umbrella")
            if g.screen==SCOOP and g.age==36: save("final" if g.boss else f"scoop{level+1}")
            before=g.tick
            active=g.screen==FLIGHT
            frames(1,steer(g))
            if active and g.screen==FLIGHT:
                fields+=1
                missed+=g.tick==before
                most_triangles=max(most_triangles,triangles.value)
        print(f"Route {level+1} / ticks {g.tick}, files {g.leaks}, splats {g.splats}, hearts {g.health}, score {g.score}")
        frames(85)
        save(f"paper{level+1}")
        assert g.screen==PAPER and g.leaks>=2 and g.splats>=4
        if level==2: assert g.boss and not g.mayor_hp
        tap(START)
    assert g.endless
    frames(330)
    save("endless")
    assert g.screen==FLIGHT
    while g.screen==FLIGHT and c.frames<25000: frames(10)
    frames(60)
    assert g.screen==DEFEAT, (g.health, g.time, g.screen)
    save("gameover")
    tap(START)
    assert g.screen==INTRO and g.endless
    frames(125)
    tap(START);tap(UP);tap(CROSS)
    assert g.screen==TITLE and g.best>0
    frames(40)
    save("return")
    print(f"Peak display list {peak.value} of 65536 bytes")
    print(f'Peak 3D model triangle count {most_triangles}. {fields-missed} updates in {fields} flight fields.')
    assert 0 < peak.value < 65536 and not overflows.value
    assert most_triangles>500
    (path/"run.json").write_text(json.dumps({"inputs": sequence,"at":shots}))
    out.close()
    c.close()

if __name__=="__main__":
    test(*sys.argv[1:2])
