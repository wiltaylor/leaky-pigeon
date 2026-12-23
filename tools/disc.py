"""Export the data in each Mode 2 Form 1 sector as a standard 2048-byte ISO."""
import hashlib
import sys
from tempfile import NamedTemporaryFile
from pathlib import Path
from archive import pack

build = Path("build/psx")
trial = "--trial" in sys.argv
out = Path("build/trial.iso" if trial else "web/LeakyPigeon.iso")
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
# The LAN player might be reading this path while we build the disc.
# A player should see either complete image throughout the replacement.
if not out.exists() or out.read_bytes()!=iso:
    with NamedTemporaryFile(dir=out.parent, delete=False) as f:
        f.write(iso)
        new=Path(f.name)
    new.chmod(0o644)
    new.replace(out)
print(f"{out}   {len(iso):,} bytes   sha256 {hashlib.sha256(iso).hexdigest()}")
if trial:
    raise SystemExit(0)
release = Path("release")
release.mkdir(exist_ok=True)
(release / out.name).write_bytes(iso)
pack(release / "LeakyPigeon-bin-cue.zip",[(name,build/name) for name in ("LeakyPigeon.cue","LeakyPigeon.bin")])
