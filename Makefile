Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -pedantic
Q2_CFLAGS ?= -Oz -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 \
	-mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector \
	-fno-unwind-tables -fno-asynchronous-unwind-tables
SOURCES = src/app.c src/render.c src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c
OBJECTS = $(addprefix build/q2/,$(SOURCES:.c=.o) src/platform_q2.o src/browse.o src/menu_service.o)
CARD = dist/.arcade
PYTHON ?= python3
ART = icon-128.png icon.png icon-40.png pane.png
ART_FILES = $(addprefix $(CARD)/,$(ART))

all: dist/q2-arcade.zip

build/solitaire_font.h: tools/solitaire_font.py assets/fonts/LiberationSans-Bold.ttf assets/fonts/texgyreheros-bold.otf
	mkdir -p $(@D)
	$(PYTHON) tools/solitaire_font.py > $@.tmp
	mv $@.tmp $@

build/q2/src/render.o: build/solitaire_font.h src/solitaire_canvas.inc src/solitaire_paint.inc

build/q2/%.o: %.c src/app.h src/browse.h src/font.h core/arcade_core.h core/breakout_core.h core/mini_games.h core/game_framework.h core/original_games.h core/pool_core.h
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) $(Q2_CFLAGS) -std=c11 -Isrc -Icore -Ibuild -c $< -o $@

$(CARD)/q2-arcade: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^

$(CARD)/q2app: q2app
	mkdir -p $(@D)
	tr -d '\r' < $< > $@

$(CARD)/LICENSE.txt: LICENSE
	mkdir -p $(@D)
	cp $< $@

$(CARD)/%-FONT-LICENSE.txt: assets/fonts/%-FONT-LICENSE.txt
	mkdir -p $(@D)
	cp $< $@

$(CARD)/LiberationSans-OFL.txt: assets/fonts/LiberationSans-OFL.txt
	mkdir -p $(@D)
	cp $< $@

# Grouped target: generate the complete set once, including under parallel make.
$(ART_FILES) &: tools/icons.py
	$(PYTHON) tools/icons.py --output $(CARD)

$(CARD)/run: run
	mkdir -p $(@D)
	tr -d '\r' < $< > $@
	chmod 755 $@

dist/q2-arcade.zip: $(CARD)/run $(CARD)/q2-arcade $(CARD)/q2app $(CARD)/LICENSE.txt $(CARD)/LiberationSans-OFL.txt $(CARD)/GUST-FONT-LICENSE.txt $(ART_FILES)
	cd dist && rm -f q2-arcade.zip && zip -q q2-arcade.zip $(patsubst dist/%,%,$^)

build/app-test: tests/app_test.c src/app.c src/theme.c $(wildcard core/*.c) src/app.h src/theme.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -o $@ tests/app_test.c src/app.c src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c

build/menu-theme-test: build/solitaire_font.h src/solitaire_canvas.inc src/solitaire_paint.inc tests/menu_theme_test.c src/app.c src/render.c src/theme.c core/arcade_core.c core/breakout_core.c core/game_framework.c core/original_games.c core/pool_core.c core/original_games.h core/pool_core.h src/app.h src/theme.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -Ibuild -o $@ tests/menu_theme_test.c src/app.c src/render.c src/theme.c core/arcade_core.c core/breakout_core.c core/mini_games.c core/game_framework.c core/original_games.c core/pool_core.c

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
	$(CC) $(CFLAGS) -std=c11 -Isrc -Icore -o $@ tests/browse_test.c src/browse.c src/app.c src/theme.c $(wildcard core/*.c)

build/pool-test: tests/pool_core_test.c core/pool_core.c core/pool_core.h core/original_games.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Icore -o $@ tests/pool_core_test.c core/pool_core.c core/original_games.c

check: build/pool-test build/browse-test build/mini-game-test build/app-test build/theme-test build/menu-theme-test build/arcade-core-test build/breakout-core-test build/game-framework-test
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
