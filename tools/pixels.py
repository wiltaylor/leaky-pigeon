"""Deterministic 8bpp PlayStation sprite compiler. Coordinates are in texels."""
import math
import struct
import subprocess
from pathlib import Path

OUT = Path("build/art")
INK = 0x15132f
WHITE = 0xfff9ec

def psx(color):
    if color is None:
        return 0
    return ((color >> 19) | ((color >> 6) & 992) | ((color & 248) << 7)) or 1

def output_page(name, w, h, pixels, preview=False):
    assert w == 256 and h <= 256 and not h % 2
    palette = {0: 0}
    raw = bytearray()
    for c in pixels:
        v = psx(c)
        raw.append(palette.setdefault(v, len(palette)))
    clut = list(palette) + [0]*(256-len(palette))
    (OUT / f"{name}.bin").write_bytes(struct.pack("<256H",*clut) + raw)
    if preview:
        rgb = bytearray()
        for c in pixels:
            rgb.extend((c if c is not None else 0x9088b0).to_bytes(3,'big'))
        subprocess.run(["magick","-size",f"{w}x{h}","-depth","8","rgb:-","-scale","300%",
                        str(OUT / f"{name}.png")],input=rgb,check=True)

class Surface:
    def __init__(self, w, h, color=None):
        self.w, self.h = w, h
        self.data = [color] * (w*h)

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.data[x + y*self.w]

    def dot(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.data[x + y*self.w] = c

    def rect(self, x, y, w, h, c):
        lo, hi = max(0, x), min(self.w, x+w)
        if hi <= lo: return
        for row in range(max(0,y),min(self.h,y+h)):
            at = row*self.w
            self.data[at+lo:at+hi] = [c]*(hi-lo)

    def oval(self, x, y, rx, ry, c):
        for dy in range(-ry,ry+1):
            r = round(rx * math.sqrt(1-(dy/(ry+0.18))**2))
            self.rect(x-r,y+dy,2*r+1,1,c)

    def line(self, c, *points, size=1):
        for (x,y),(u,v) in zip(points,points[1:]):
            n = max(1,abs(u-x),abs(v-y))
            for i in range(n+1):
                a,b = round(x+(u-x)*i/n),round(y+(v-y)*i/n)
                self.rect(a-size//2,b-size//2,size,size,c)

    def poly(self, c, *points):
        # Even-odd fill, including endpoints for very thin feathers and spokes.
        loop = points + points[:1]
        for y in range(min(t[1] for t in points),max(t[1] for t in points)+1):
            hits=[]
            for (x1,y1),(x2,y2) in zip(loop,loop[1:]):
                if min(y1,y2) <= y < max(y1,y2):
                    hits.append(x1 + (x2-x1)*(y-y1)/(y2-y1))
            hits.sort()
            for left,right in zip(hits[::2],hits[1::2]):
                self.rect(round(left),y,round(right)-round(left)+1,1,c)
        self.line(c,*loop)

    def paste(self, other, x=0, y=0, flip=False):
        for v in range(other.h):
            for u in range(other.w):
                c = other.get(u,v)
                if c is not None:
                    self.dot(x + (other.w-1-u if flip else u),y+v,c)

    def outlined(self,c=INK):
        out = Surface(self.w,self.h)
        for y in range(self.h):
            for x in range(self.w):
                v = self.get(x,y)
                if v is None and any(self.get(x+a,y+b) is not None
                                     for a,b in ((0,1),(1,0),(-1,0),(0,-1))):
                    v = c
                out.dot(x,y,v)
        return out

    def letters(self, x, y, name, color, bold=False, scale=1):
        from lettering import rows
        for ch in name:
            for dy,line in enumerate(bytes.fromhex(rows.get(ch,"00"*7))):
                for dx in range(5):
                    if line & (16 >> dx):
                        self.rect(x+dx*scale,y+dy*scale,scale+int(bold),scale,color)
            x += scale*6 + int(bold)

class Bank:
    def __init__(self):
        self.pages = []
        self.sprites = []
        self.rows = []
        self.names = {}

    def add(self, name, image):
        if name: self.names[name] = len(self.sprites)
        w,h = image.w,image.h
        # First-fit scan lines with height classes.
        row = next((r for r in self.rows if r[1]+w < 256 and h <= r[3] < h+10),None)
        if not row:
            start = 0 if not self.rows else self.rows[-1][2] + self.rows[-1][3]
            if start+h>=256 or not self.pages:
                self.pages.append(Surface(256,256))
                start = 0
            row = [len(self.pages)-1,0,start,h]
            self.rows.append(row)
        page,x,y,_ = row
        self.pages[page].paste(image,x,y)
        row[1]+=w
        self.sprites.append((page+1,x,y,w,h))

    def save(self, preview=False):
        assert len(self.pages)<=4
        with (OUT/"cast.bin").open("wb") as dest:
            for i,page in enumerate(self.pages):
                output_page(f"atlas{i}",256,256,page.data,preview)
                dest.write((OUT/f"atlas{i}.bin").read_bytes())
        with (OUT/"cast.h").open("w") as f:
            print("#pragma once\n#include <stdint.h>",file=f)
            print(f"#define CAST_PAGES {len(self.pages)}",file=f)
            print("enum SpriteId {",file=f)
            for name,idx in self.names.items(): print(f"    {name} = {idx},",file=f)
            print("};",file=f)
            print("typedef struct { uint8_t page,u,v,w,h; } Sprite;",file=f)
            print("static const Sprite sprites[] = {",file=f)
            for r in self.sprites: print("    {%d,%d,%d,%d,%d},"%r,file=f)
            print("};",file=f)
