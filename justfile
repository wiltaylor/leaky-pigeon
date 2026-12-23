# Start the included PS1 emulator and launch Leaky Pigeon in your browser.
run:
    @python3 tools/lan.py --open --port 8077

# Serve on loopback without opening a browser.
serve port="8077":
    @python3 tools/lan.py --port "{{port}}"

# Share the game with devices on your local network. Auto-detection uses Linux ip.
lan address="auto" port="8765":
    @python3 tools/lan.py "{{address}}" --port "{{port}}"

# Set up the native PS1 build tools and tests on x86-64 Linux.
setup:
    ./tools/setup.sh --tests

# Build the PS-X EXE, ISO and BIN/CUE from the C and art sources.
build:
    make disc

# Play through the native and web builds and check the release files.
test:
    make test

# Package the disc, standalone HTML, static site and source archive.
release:
    make source
