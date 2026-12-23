"""Build the three distant planes as pairs of PS1 indexed textures."""
import struct
import subprocess
from pixels import OUT

with (OUT / "skies.bin").open("wb") as dest:
    for level in range(3):
        # Conversion target is two contiguous PS1 texture pages, 256x176 each.
        raw = subprocess.check_output([
            "magick","assets/skies.png","-crop",f"1254x414+0+{418*level+2}",
            "+repage","-filter","Lanczos","-resize","512x176!",
            "+dither","-colors","245","-depth","8","rgb:-"
        ])
        for chunk in range(2):
            palette = {}
            pixels = bytearray()
            for y in range(176):
                off = y*512*3 + chunk*256*3
                for r,g,b in zip(*[iter(raw[off:off+768])]*3):
                    c = (r>>3)|((g>>3)<<5)|((b>>3)<<10)
                    pixels.append(palette.setdefault(c or 1,len(palette)))
            dest.write(struct.pack("<256H",*(list(palette)+[0]*(256-len(palette)))) + pixels)
