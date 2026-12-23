import hashlib
from pathlib import Path

out=Path("release")
with (out/"SHA256SUMS").open("w") as f:
    for file in sorted(out.glob("LeakyPigeon*")):
        if file.is_file():
            print(hashlib.sha256(file.read_bytes()).hexdigest(),file.name,sep="  ",file=f)
