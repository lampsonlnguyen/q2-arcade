Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -pedantic
Q2_CFLAGS ?= -Oz -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 \
	-mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector \
	-fno-unwind-tables -fno-asynchronous-unwind-tables
DIAMOND = src/diamond/diamond.c
DIAMOND_HEADERS = $(wildcard src/diamond/*.h)
MAHJONG_DIR = games/mahjong
SAY = src/say.c src/q2_lang.c
MAHJONG = $(addprefix $(MAHJONG_DIR)/src/,game.c input.c screen.c)
MAHJONG_HEADERS = $(wildcard $(MAHJONG_DIR)/src/*.h)
CRUSH_DIR = games/diamond-crush
CRUSH = $(addprefix $(CRUSH_DIR)/src/,app.c game.c render.c)
CRUSH_HEADERS = $(wildcard $(CRUSH_DIR)/src/*.h)
CRUSH_SPRITES = $(wildcard $(CRUSH_DIR)/assets/sprites/*.png)
CRUSH_SOUNDS = $(wildcard $(CRUSH_DIR)/assets/sounds/*.wav)
CRUSH_PACKAGED_SOUNDS = $(patsubst $(CRUSH_DIR)/assets/sounds/%,$(CARD)/diamond-crush/sounds/%,$(CRUSH_SOUNDS))
SYSROOT ?= $(HOME)/.cache/q2/sysroot
CRUSH_AUDIO_FLAGS = --target=mipsel-linux-gnu --sysroot=$(SYSROOT) -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -fno-strict-aliasing
CRUSH_AUDIO_OBJECTS = $(addprefix build/crush-audio/,audio.o crt-q2.o audio-worker.o)
SOURCES = src/app.c src/render.c $(SAY) src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c core/orbit_core.c core/tempest_core.c core/asteroids_core.c core/oni_core.c $(DIAMOND) $(CRUSH) $(MAHJONG)
OBJECTS = $(addprefix build/q2/,$(SOURCES:.c=.o) src/platform_q2.o src/browse.o src/menu_service.o)
CARD = dist/.arcade
PYTHON ?= python3
ART = icon-128.png icon.png icon-40.png pane.png
ART_FILES = $(addprefix $(CARD)/,$(ART))

LANGS = $(wildcard lang/*.q2l lang/*.menu)

all: dist/q2-arcade.zip

$(CARD)/lang/%: lang/%
	mkdir -p $(@D)
	cp $< $@

build/crush/sprites.inc: $(CRUSH_DIR)/tools/pack_sprites.py $(CRUSH_SPRITES)
	mkdir -p $(@D)
	$(PYTHON) $< $@

$(addprefix build/q2/,$(CRUSH:.c=.o)): build/crush/sprites.inc $(CRUSH_HEADERS)
build/q2/%.o: %.c $(DIAMOND_HEADERS) $(CRUSH_HEADERS) $(MAHJONG_HEADERS) src/app.h src/say.h src/q2_lang.h src/browse.h src/font.h src/theme.h core/arcade_core.h core/breakout_core.h core/mini_games.h core/game_framework.h core/original_games.h core/pool_core.h core/orbit_core.h core/tempest_core.h core/asteroids_core.h core/oni_core.h
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) $(Q2_CFLAGS) -std=c11 -Isrc -Icore -Ibuild/crush -c $< -o $@

$(CARD)/q2-arcade: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^

$(CARD)/q2app: q2app
	mkdir -p $(@D)
	tr -d '\r' < $< > $@

$(CARD)/LICENSE.txt: LICENSE
	mkdir -p $(@D)
	cp $< $@

# Grouped target: generate the complete set once, including under parallel make.
$(ART_FILES) &: tools/icons.py
	$(PYTHON) tools/icons.py --output $(CARD)

# Committed JPEG covers; the build only maps filenames for the native firmware.
build/covers.stamp: tools/game_covers.py src/browse.c $(wildcard assets/covers/*.jpg)
	mkdir -p $(@D)
	$(PYTHON) tools/game_covers.py --package $(CARD)/covers
	touch $@

$(CARD)/run: run
	mkdir -p $(@D)
	tr -d '\r' < $< > $@
	chmod 755 $@

build/crush-audio/%.o: $(CRUSH_DIR)/src/%.c $(CRUSH_DIR)/src/audio.h
	mkdir -p $(@D)
	$(Q2_CC) $(CRUSH_AUDIO_FLAGS) -O2 -Wall -Wextra -Werror -std=gnu11 -I$(CRUSH_DIR)/src -c $< -o $@

$(CARD)/diamond-crush/audio-worker: $(CRUSH_AUDIO_OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack --hash-style=sysv --build-id=none -s -o $@ $^ $(SYSROOT)/lib/libc.so.6 $(SYSROOT)/lib/libpthread.so.0 $(SYSROOT)/lib/libasound.so.2 $(SYSROOT)/lib/libgcc_s.so.1 $(SYSROOT)/lib/ld-linux-mipsn8.so.1

$(CARD)/diamond-crush/sounds/%: $(CRUSH_DIR)/assets/sounds/%
	mkdir -p $(@D)
	cp $< $@

$(CARD)/diamond-crush/LICENSE: $(CRUSH_DIR)/LICENSE
	mkdir -p $(@D)
	cp $< $@

$(CARD)/mahjong/LICENSE.txt: $(MAHJONG_DIR)/LICENSE.txt
	mkdir -p $(@D)
	cp $< $@

dist/q2-arcade.zip: $(CARD)/mahjong/LICENSE.txt $(CARD)/run $(CARD)/q2-arcade $(CARD)/q2app $(CARD)/LICENSE.txt $(ART_FILES) $(CARD)/diamond-crush/audio-worker $(CARD)/diamond-crush/LICENSE $(CRUSH_PACKAGED_SOUNDS) $(addprefix $(CARD)/,$(LANGS)) build/covers.stamp
	cd dist && rm -f q2-arcade.zip && zip -q q2-arcade.zip $(patsubst dist/%,%,$(filter-out build/covers.stamp,$^)) .arcade/covers/*.jpg
	$(PYTHON) tools/game_covers.py --check $@

build/app-test build/menu-theme-test build/browse-test: $(DIAMOND) $(DIAMOND_HEADERS) $(CRUSH) $(CRUSH_HEADERS) $(MAHJONG) $(MAHJONG_HEADERS) build/crush/sprites.inc

build/app-test: tests/app_test.c src/app.c src/theme.c $(wildcard core/*.c) src/app.h src/theme.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -Ibuild/crush -o $@ tests/app_test.c $(DIAMOND) src/app.c src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c core/orbit_core.c core/tempest_core.c core/asteroids_core.c core/oni_core.c $(CRUSH) $(MAHJONG) $(SAY)

build/menu-theme-test: tests/menu_theme_test.c src/app.c src/render.c $(SAY) src/theme.c core/arcade_core.c core/breakout_core.c core/game_framework.c core/original_games.c core/pool_core.c core/orbit_core.c core/tempest_core.c core/asteroids_core.c core/oni_core.c core/original_games.h core/pool_core.h core/orbit_core.h core/tempest_core.h core/asteroids_core.h core/oni_core.h src/app.h src/font.h src/theme.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -Ibuild/crush -o $@ tests/menu_theme_test.c src/app.c src/render.c $(SAY) src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c core/orbit_core.c core/tempest_core.c core/asteroids_core.c core/oni_core.c $(DIAMOND) $(CRUSH) $(MAHJONG)

build/theme-test: tests/theme_test.c src/theme.c src/theme.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -o $@ tests/theme_test.c src/theme.c

# Build each portable C test directly. No .sh wrappers (Windows CRLF safe).
build/arcade-core-test: tests/arcade_core_test.c core/arcade_core.c core/arcade_core.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -o $@ core/arcade_core.c tests/arcade_core_test.c

build/breakout-core-test: tests/breakout_core_test.c core/breakout_core.c core/breakout_core.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -o $@ core/breakout_core.c tests/breakout_core_test.c

build/game-framework-test: tests/game_framework_test.c core/game_framework.c core/game_framework.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -o $@ core/game_framework.c tests/game_framework_test.c

build/mini-game-test: tests/mini_game_test.c core/mini_games.c core/mini_games.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Icore -o $@ core/mini_games.c tests/mini_game_test.c

build/browse-test: tests/browse_test.c src/browse.c src/browse.h src/app.h $(wildcard core/*.c) src/app.c src/theme.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -Ibuild/crush -o $@ tests/browse_test.c src/browse.c src/app.c src/theme.c $(DIAMOND) $(wildcard core/*.c) $(CRUSH) $(MAHJONG) $(SAY)

build/pool-test: tests/pool_core_test.c core/pool_core.c core/pool_core.h core/original_games.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Icore -o $@ tests/pool_core_test.c core/pool_core.c core/original_games.c

build/diamond-test: tests/diamond_test.c $(DIAMOND) $(DIAMOND_HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -o $@ tests/diamond_test.c $(DIAMOND) $(SAY)

build/crush-test: $(CRUSH_DIR)/tests/test.c $(CRUSH) $(CRUSH_HEADERS) build/crush/sprites.inc
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -I$(CRUSH_DIR)/src -Ibuild/crush -o $@ $(CRUSH_DIR)/tests/test.c $(CRUSH) $(SAY)

build/mahjong-test: $(MAHJONG_DIR)/tests/check.c $(MAHJONG) $(MAHJONG_HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -I$(MAHJONG_DIR)/src -o $@ $(MAHJONG_DIR)/tests/check.c $(MAHJONG) $(SAY)

build/lang-check: tests/lang_check.c src/q2_lang.c src/q2_lang.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined -Isrc -o $@ tests/lang_check.c src/q2_lang.c

check: build/lang-check build/mahjong-test build/crush-test build/diamond-test build/pool-test build/browse-test build/mini-game-test build/app-test build/theme-test build/menu-theme-test build/arcade-core-test build/breakout-core-test build/game-framework-test
	$(PYTHON) tools/langpack.py check
	./build/lang-check lang
	./build/mahjong-test
	./build/crush-test
	./build/diamond-test
	./build/pool-test
	./build/browse-test
	sh -n run
	./build/mini-game-test
	./build/app-test
	./build/theme-test
	./build/menu-theme-test
	./build/arcade-core-test
	./build/breakout-core-test
	./build/game-framework-test

clean:
	rm -rf build dist

.PHONY: all check clean
