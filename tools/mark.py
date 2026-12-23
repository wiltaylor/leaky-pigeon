"""Export the same hand-authored pixel sprite used by the game's title bar."""
import subprocess
from cast import pigeon
from pixels import INK, WHITE

mark = pigeon(1)
silhouette = mark.outlined(WHITE)
data = bytearray()
for c in silhouette.data:
    data.extend(c.to_bytes(3,'big')+b'\xff' if c is not None else bytes(4))
subprocess.run(["magick","-size","52x50","-depth","8","rgba:-","-trim","+repage",
                "-strip","web/pigeon.png"],input=data,check=True)
