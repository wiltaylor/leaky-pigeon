"""Drive the native PCSX ReARMed shared object via libretro."""
from ctypes import CDLL, c_void_p, string_at
from pathlib import Path
import sys
from PIL import Image

CROSS, SQUARE, SELECT, START, UP, DOWN, LEFT, RIGHT, CIRCLE, TRIANGLE = (1<<n for n in range(10))

class Console:
    def __init__(self, path="web/LeakyPigeon.iso"):
        self.core = c = CDLL("./build/native.so")
        c.frame_pixels.restype = c.frame_audio.restype = c.memory.restype = c_void_p
        assert c.boot(str(Path(path).resolve()).encode()), "The emulator rejected the disc"
        self.frames = 0

    def step(self, n=1, pad=0, audio=None):
        for _ in range(n):
            size = self.core.frame(pad)
            self.frames += 1
            if audio:
                audio.writeframes(string_at(self.core.frame_audio(), size*4))

    def screen(self):
        c = self.core
        w, h = c.frame_width(), c.frame_height()
        pixels = string_at(c.frame_pixels(), w*h*4)
        return Image.frombytes("RGBA", (w,h), pixels).convert("RGB")

    def snap(self, name, scale=2):
        image = self.screen()
        image.resize((320*scale,240*scale), Image.Resampling.NEAREST).save(f"build/{name}.png")
        print(f"Frame {self.frames}, {image.size} -> build/{name}.png")

    def close(self):
        self.core.quit()

if __name__ == "__main__":
    console = Console(*sys.argv[1:2])
    console.step(150)
    console.snap("boot")
    console.step(8, START)
    console.step(150)
    console.snap("started")
    console.close()
