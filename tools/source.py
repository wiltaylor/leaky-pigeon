"""Collect only redistributable project inputs. Never bundle a local toolchain."""
from pathlib import Path
from archive import pack

files=[Path(name) for name in ('.gitignore','.gitattributes','justfile','README.md','CMakeLists.txt','Makefile')]
for dirname in ('assets','src','disc','tools','tests','emulator','web','docs'):
    for path in Path(dirname).rglob('*'):
        if path.is_file() and '__pycache__' not in path.parts and (path.name=='.nojekyll' or not path.name.startswith('.')):
            files.append(path)
pack('release/LeakyPigeon-source.zip',[(Path('LeakyPigeon')/file,file) for file in files])
