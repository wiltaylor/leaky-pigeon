"""Check the disc format, boot parameters, downloadable files and WebAssembly sources."""
import base64
import hashlib
import io
import re
import struct
import tarfile
from pathlib import Path
from zipfile import ZipFile
import pycdlib

release=Path('release')
web=Path('web')
image=release/'LeakyPigeon.iso'
disc=image.read_bytes()
assert disc==(web/image.name).read_bytes()
assert not len(disc)%2048 and len(disc)%2352
assert disc[32768:32775]==b'\x01CD001\x01'
assert disc[32776:32808].strip()==b'PLAYSTATION'
assert disc[32808:32840].strip()==b'LEAKY_PIGEON'
assert struct.unpack_from('<I',disc,32768+80)[0]*2048==len(disc)
cd=pycdlib.PyCdlib()
cd.open(str(image))

def read(name):
    fh=io.BytesIO()
    cd.get_file_from_iso_fp(fh,iso_path='/'+name+';1')
    return fh.getvalue()

cnf=read("SYSTEM.CNF")
assert cnf==Path('disc/system.cnf').read_bytes()
assert cnf.startswith(b'BOOT = cdrom:\\PIGEON.EXE;1\r\n')
assert read("README.TXT")==Path('disc/readme.txt').read_bytes()
exe=read("PIGEON.EXE")
cd.close()
assert exe[:8]==b'PS-X EXE'
assert exe==Path('build/psx/pigeon.exe').read_bytes()
pc,_,load,length=struct.unpack_from('<4I',exe,0x10)
assert len(exe)==length+2048
assert 0x80010000<=load<=pc<load+length<0x801ffff0
with ZipFile(release/'LeakyPigeon-bin-cue.zip') as archive:
    cue=archive.read('LeakyPigeon.cue')
    raw=archive.read('LeakyPigeon.bin')
    assert b'FILE "LeakyPigeon.bin" BINARY' in cue and b'MODE2/2352' in cue
    assert len(raw)//2352==len(disc)//2048
    for i in range(len(raw)//2352):
        sector=raw[i*2352:(i+1)*2352]
        assert sector[15]==2 and sector[24:2072]==disc[i*2048:(i+1)*2048]

with ZipFile(release/'LeakyPigeon-web.zip') as archive:
    assert 'index.html' in archive.namelist()
    for item in web.rglob('*'):
        if item.is_file():
            assert archive.read(str(item.relative_to(web)))==item.read_bytes()

offline=(release/'LeakyPigeon.html').read_bytes()
for label,asset in (('iso',image.name),('wasm','emu/psx.wasm'),('source','emu/source.tar.gz')):
    at=offline.index(('id="'+label+'-bytes"').encode())
    blob=offline[offline.index(b'>',at)+1:offline.index(b'</script>',at)]
    assert base64.b64decode(blob,validate=True)==(web/asset).read_bytes(), label
assert not re.search(b'(src|href)="(https?:|//)',offline)

with tarfile.open(web/'emu/source.tar.gz') as archive:
    for source in ('emulator/bridge.c','emulator/build.sh','player/index.html',
                   'player/player.mjs','player/console.mjs','player/player.css','player/symbols.svg'):
        assert archive.extractfile('./'+source).read()==Path(source.replace('player/','web/')).read_bytes()
    for source in ('pcsx/Makefile.libretro','pcsx/frontend/libpicofe/input.c','ports/zlib.4.tar.gz'):
        assert archive.getmember('./'+source).size>0

for line in (release/'SHA256SUMS').read_text().splitlines():
    sha,filename=line.split('  ')
    assert sha==hashlib.sha256((release/filename).read_bytes()).hexdigest()

print(f'PS-X EXE entry 0x{pc:08X}, {length:,} bytes at 0x{load:08X}. All disc copies match.')
