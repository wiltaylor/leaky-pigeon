"""Preserve the original release's ISO directory dates across checkouts."""
from datetime import datetime, timezone
import os
from pathlib import Path
import shutil

disc=Path(__file__).resolve().parent.parent/'disc'
track=Path('track')
track.mkdir(exist_ok=True)
for src,hour,minute,second in (
    (disc/'system.cnf',6,2,16),
    (disc/'readme.txt',6,2,16),
    (Path('pigeon.exe'),6,51,33),
):
    target=track/src.name.upper()
    shutil.copyfile(src,target)
    stamp=datetime(2026,12,23,hour,minute,second,tzinfo=timezone.utc).timestamp()
    os.utime(target,(stamp,stamp))
