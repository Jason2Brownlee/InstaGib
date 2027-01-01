VERSION = 0.1.6

include local.mk.example
-include local.mk

.PHONY: build install run play assets release dist snapshot clean

# Q302 covers unused variables in the original QuakeC sources.
build:
	mkdir -p build
	rm -f build/progs.dat
	cd src && "$(QCC)" -Wno-Q302 -o ../build/progs.dat
	test -s build/progs.dat

# Install only the development copy. Release defaults live in autoexec.cfg.
GAME = $(QUAKE_DIR)/instagib-dev
install: build
	test -d "$(QUAKE_DIR)/id1"
	mkdir -p "$(GAME)/sound/instagib" "$(GAME)/progs"
	cp build/progs.dat "$(GAME)/"
	cp progs/beam.mdl progs/v_rail.mdl progs/w_rail.mdl progs/igflash.spr progs/igmark.spr "$(GAME)/progs/"
	cp sound/instagib/*.wav "$(GAME)/sound/instagib/"
	sed -e 's/^skill .*/skill $(SKILL)/' -e 's/^scratch1 .*/scratch1 $(BOTS)/' \
	    -e 's/^fraglimit .*/fraglimit $(FRAGLIMIT)/' -e 's/^timelimit .*/timelimit $(TIMELIMIT)/' \
	    -e 's/^host_maxfps .*/host_maxfps $(FPS)/' -e 's/^map .*/map $(MAP)/' \
	    autoexec.cfg > "$(GAME)/autoexec.cfg"

# The QuakeSpasm macOS launcher parses arguments a second time.
ifneq ($(filter %.app,$(QUAKE)),)
ENGINE = $(QUAKE)/Contents/MacOS/$(shell /usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$(QUAKE)/Contents/Info.plist")
BASEDIR = '"$(QUAKE_DIR)"'
else
ENGINE = $(QUAKE)
BASEDIR = "$(QUAKE_DIR)"
endif

LAUNCH = "$(ENGINE)" -nolauncher -basedir $(BASEDIR) -game instagib-dev -listen 16 -nolan -protocol 666
run: install
	$(LAUNCH) -window -width $(word 1,$(subst x, ,$(RUN_RES))) -height $(word 2,$(subst x, ,$(RUN_RES)))

play: install
	$(LAUNCH) $(if $(filter fullscreen,$(PLAY_MODE)),-fullscreen,-window) \
	    -width $(word 1,$(subst x, ,$(PLAY_RES))) -height $(word 2,$(subst x, ,$(PLAY_RES)))

# Build a local compiler if fteqcc is missing from PATH.
ifeq ($(strip $(QCC)),)
QCC = $(CURDIR)/.tools/fteqcc
build: .tools/fteqcc
endif

.tools/fteqcc:
	mkdir -p .tools
	curl -fL https://deb.debian.org/debian/pool/main/f/fteqcc/fteqcc_20251105.orig.tar.gz -o .tools/fteqcc.tar.gz
	echo "9a2fdbd732ea251ee744a734aec546512fc13b98f83640d2d4f64760d40809f6  .tools/fteqcc.tar.gz" | shasum -a 256 -c -
	tar -xzf .tools/fteqcc.tar.gz -C .tools
	$(MAKE) -C .tools/fteqcc-20251105 qcc BASE_LDFLAGS=-lz
	cp .tools/fteqcc-20251105/fteqcc.bin $@

# Optional. Rebuild the generated models, sprites and rail sounds.
assets:
	mkdir -p build
	cc -std=c99 src/rail.c -lm -o build/ig-rail && build/ig-rail
	cc -std=c99 src/launcher.c -lm -o build/ig-gun && build/ig-gun
	cc -std=c99 src/vwep.c -lm -o build/ig-vwep && build/ig-vwep "$(QUAKE_DIR)/id1/pak0.pak"
	cc -std=c99 src/sound.c -lm -o build/ig-sound && build/ig-sound

# Both ZIPs have a single top-level folder, independent of the checkout name.
.PHONY: stage
stage:
	rm -rf build/instagib
	mkdir -p build/instagib/src/frikbot build/instagib/src/waypoints build/instagib/src/audio build/instagib/sound/instagib build/instagib/progs dist
	cp src/*.qc src/*.c src/progs.src build/instagib/src/
	cp src/audio/*.wav build/instagib/src/audio/
	cp src/frikbot/*.qc build/instagib/src/frikbot/
	cp src/waypoints/*.qc build/instagib/src/waypoints/
	cp sound/instagib/*.wav build/instagib/sound/instagib/
	cp progs/beam.mdl progs/v_rail.mdl progs/w_rail.mdl progs/igflash.spr progs/igmark.spr build/instagib/progs/
	cp autoexec.cfg build/instagib/
	sed '1s/.*/INSTAGIB $(VERSION)/' readme.txt > build/instagib/readme.txt

COMMON = instagib/src instagib/progs instagib/sound instagib/autoexec.cfg instagib/readme.txt
dist: release
release: build stage
	cp build/progs.dat build/instagib/
	cd build && zip -qr - $(COMMON) instagib/progs.dat > ../dist/instagib-$(VERSION).zip

snapshot: stage
	mkdir -p build/instagib/images
	cp images/*.png images/*.jpg build/instagib/images/
	cp Makefile local.mk.example .gitignore README.md build/instagib/
	cd build && zip -qr - $(COMMON) instagib/images instagib/Makefile instagib/local.mk.example \
	    instagib/.gitignore instagib/README.md > ../dist/instagib-project-$(VERSION).zip

clean:
	rm -rf build dist
