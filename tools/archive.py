"""ZIP writer with stable metadata and Unix executable permissions."""
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def pack(path, files):
    with ZipFile(path,"w") as archive:
        for name, source in sorted(files, key=lambda pair: str(pair[0])):
            entry=ZipInfo(str(name),(2026,12,23,0,0,0))
            entry.create_system=3
            entry.external_attr=(0o100755 if source.suffix=='.sh' else 0o100644)<<16
            archive.writestr(entry,source.read_bytes(),compress_type=ZIP_DEFLATED,compresslevel=9)
