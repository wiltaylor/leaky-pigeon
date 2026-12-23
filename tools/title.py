"""Encode the cover artwork as PS1 15-bit BGR texture data."""
from pathlib import Path
import struct
import subprocess

rgb = subprocess.check_output(["magick", "assets/title.png", "-filter", "Lanczos",
                               "-resize", "320x240!", "-depth", "8", "rgb:-"])
with Path("build/art/title.bin").open("wb") as f:
    for r,g,b in zip(*[iter(rgb)]*3):
        c = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
        f.write(struct.pack("<H", c or 1))
