VERSION = 0.1.7

include local.mk.example
-include local.mk

.PHONY: build install run play assets sounds release dist snapshot clean

# Only package files used by the mod. Ignore old files in an overlaid checkout.
MODELS = progs/beam.mdl progs/v_rail.mdl progs/w_rail.mdl progs/igflash.spr progs/igmark.spr
SOUNDS = $(addprefix sound/instagib/,blast1.wav blast2.wav blast3.wav rail1.wav rail2.wav rail3.wav \
    getgibs.wav rain.wav hardway.wav capital.wav oneshot.wav lineup.wav welcome.wav crowd.wav \
    ready.wav count.wav multi.wav ultra.wav rampage.wav domination.wav unstoppable.wav \
    godlike.wav carnage.wav ludicrous.wav holycrap.wav dude.wav)
QC_FILES = $(shell awk '$$1 ~ /[.]qc$$/ {print $$1}' src/progs.src)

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
	cp $(MODELS) "$(GAME)/progs/"
	cp $(SOUNDS) "$(GAME)/sound/instagib/"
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
assets: sounds
	mkdir -p progs
	cc -std=c99 src/rail.c -lm -o build/ig-rail && build/ig-rail
	cc -std=c99 src/launcher.c -lm -o build/ig-gun && build/ig-gun
	cc -std=c99 src/vwep.c -lm -o build/ig-vwep && build/ig-vwep "$(QUAKE_DIR)/id1/pak0.pak"

sounds:
	mkdir -p build sound/instagib
	cc -std=c99 src/sound.c -lm -o build/ig-sound && build/ig-sound

# Both ZIPs have a single top-level folder, independent of the checkout name.
.PHONY: stage
stage:
	rm -rf build/instagib
	mkdir -p build/instagib/src/frikbot build/instagib/src/waypoints build/instagib/sound/instagib build/instagib/progs dist
	cp src/progs.src build/instagib/src/
	set -e; for f in $(QC_FILES); do cp "src/$$f" "build/instagib/src/$$f"; done
	cp $(SOUNDS) build/instagib/sound/instagib/
	cp $(MODELS) build/instagib/progs/
	cp autoexec.cfg build/instagib/
	sed '1s/.*/INSTAGIB $(VERSION)/' readme.txt > build/instagib/readme.txt

COMMON = instagib/src instagib/progs instagib/sound instagib/autoexec.cfg instagib/readme.txt
dist: release
release: build stage
	cp build/progs.dat build/instagib/
	cd build && zip -qr - $(COMMON) instagib/progs.dat -x 'instagib/src/*.c' > ../dist/instagib-$(VERSION).zip

snapshot: stage
	mkdir -p build/instagib/images build/instagib/assets/audio
	cp images/InstaGib-Social.jpg build/instagib/images/
	cp $(addprefix assets/audio/,blast1.wav blast2.wav blast3.wav) build/instagib/assets/audio/
	cp src/rail.c src/launcher.c src/sound.c src/vwep.c build/instagib/src/
	cp Makefile local.mk.example .gitignore README.md build/instagib/
	cd build && zip -qr - $(COMMON) instagib/assets instagib/images instagib/Makefile instagib/local.mk.example \
	    instagib/.gitignore instagib/README.md > ../dist/instagib-project-$(VERSION).zip

clean:
	rm -rf build dist
