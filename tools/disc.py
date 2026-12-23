"""Export the data in each Mode 2 Form 1 sector as a standard 2048-byte ISO."""
import hashlib
from pathlib import Path
from archive import pack

build = Path("build/psx")
out = Path("web/LeakyPigeon.iso")
raw = (build / "LeakyPigeon.bin").read_bytes()
assert len(raw) % 2352 == 0
sectors = []
for offset in range(0, len(raw), 2352):
    sector = raw[offset:offset + 2352]
    assert sector[15] == 2
    sectors.append(sector[24:2072])
iso = b"".join(sectors)
assert iso[32768:32775] == b"\x01CD001\x01"
assert b"PS-X EXE" in iso and b"PIGEON.EXE;1" in iso
out.write_bytes(iso)
print(f"{out}   {len(iso):,} bytes   sha256 {hashlib.sha256(iso).hexdigest()}")
release = Path("release")
release.mkdir(exist_ok=True)
(release / out.name).write_bytes(iso)
pack(release / "LeakyPigeon-bin-cue.zip",[(name,build/name) for name in ("LeakyPigeon.cue","LeakyPigeon.bin")])
