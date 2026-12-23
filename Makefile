SHELL := /bin/bash
SDK ?= $(CURDIR)/.tools/sdk
PY ?= $(if $(wildcard .tools/venv/bin/python),.tools/venv/bin/python,python3)
PORT ?= 8077
CORE := $(CURDIR)/build/core/pcsx
export PLAYWRIGHT_BROWSERS_PATH ?= $(CURDIR)/.tools/browsers

.PHONY: all disc trial serve release source emulator native clean test test-web test-redux test-duck rules campaign
all: disc

build/art:
	mkdir -p $@

build/art/title.bin: tools/title.py assets/title.png | build/art
	$(PY) tools/title.py

build/art/ui.bin: tools/lettering.py tools/pixels.py | build/art
	$(PY) tools/lettering.py

build/art/cast.bin build/art/cast.h &: tools/cast.py tools/pixels.py tools/lettering.py | build/art
	$(PY) tools/cast.py

build/art/skies.bin: tools/skies.py assets/skies.png tools/pixels.py | build/art
	$(PY) tools/skies.py

build/art/streets.bin: tools/streets.py tools/pixels.py tools/lettering.py | build/art
	$(PY) tools/streets.py

build/art/sounds.bin build/art/samples.h &: tools/audio.py | build/art
	$(PY) tools/audio.py

build/psx/build.ninja: CMakeLists.txt disc/iso.xml
	cmake -G Ninja -S . -B build/psx -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib \
		-DHOST_PYTHON="$(if $(findstring /,$(PY)),$(abspath $(PY)),$(PY))" \
		-DCMAKE_TOOLCHAIN_FILE="$(SDK)/lib/libpsn00b/cmake/sdk.cmake"

build/art/models.h build/art/meshes.h &: tools/models.py | build/art
	$(PY) tools/models.py

disc trial: build/art/sounds.bin build/art/samples.h build/art/cast.bin build/art/cast.h \
      build/art/skies.bin build/art/streets.bin build/art/models.h build/art/meshes.h \
      build/art/title.bin build/art/ui.bin build/psx/build.ninja
	cmake --build build/psx
	$(PY) tools/disc.py $(if $(filter trial,$@),--trial)

web/pigeon.png: tools/mark.py tools/cast.py tools/pixels.py
	$(PY) tools/mark.py

web/emu/source.tar.gz: emulator/build.sh emulator/bridge.c emulator/README.md emulator/source.sh \
    web/index.html web/player.css web/player.mjs web/console.mjs web/pigeon.png web/symbols.svg web/fonts/*
	./emulator/source.sh

release: disc web/emu/source.tar.gz
	$(PY) tools/player.py
	$(PY) tools/checksums.py

source: release
	$(PY) tools/source.py
	$(PY) tools/checksums.py

serve:
	$(PY) -m http.server $(PORT) --bind 127.0.0.1 --directory web

# Use the exact same pinned upstream sources as the distributed browser core.
build/core/extracted: web/emu/source.tar.gz
	mkdir -p build/core
	tar -C build/core -xzf $< ./pcsx ./ports
	touch $@

emulator: build/core/extracted
	CORE="$(CORE)" ./emulator/build.sh
	chmod 644 web/emu/psx.wasm

native: build/native.so

build/core/pcsx/pcsx_rearmed_libretro.so: build/core/extracted
	$(MAKE) -C "$(CORE)" -f Makefile.libretro -j8 platform=unix HAVE_CHD=0 > build/native-build.log

build/native.so: emulator/bridge.c build/core/pcsx/pcsx_rearmed_libretro.so
	$(CC) -std=c11 -O2 -Wall -Wextra -shared -fPIC -I"$(CORE)/deps/libretro-common/include" $^ -o $@

build/rules: tests/rules.c src/game.c src/game.h
	mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -Werror -O2 $(SANITIZE) -Isrc -idirafter "$(SDK)/include/libpsn00b" \
		tests/rules.c src/game.c -o $@

rules: build/rules
	./build/rules

campaign: disc native
	$(PY) tests/campaign.py

test: release rules campaign
	$(PY) tests/disc.py
	$(PY) tests/browser.py
	$(PY) tests/browser.py "file://$(CURDIR)/release/LeakyPigeon.html"
	$(PY) tests/wasm.py

test-web: release
	$(PY) tests/layout.py
	$(PY) tests/browser.py local firefox
	$(PY) tests/browser.py local webkit

test-redux: disc
	./tests/redux.sh release/LeakyPigeon.iso
	./tests/redux.sh build/psx/LeakyPigeon.cue

test-duck: disc
	$(PY) tests/duckstation.py release/LeakyPigeon.iso

clean:
	rm -rf build
