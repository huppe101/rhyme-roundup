RAYLIB  := vendor/raylib/src
CFLAGS  := -O2 -Wall -std=c99 -I$(RAYLIB)
SRC     := src/main.c src/game.c src/world.c src/scene.c src/render.c src/draw.c

UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
LIBS := -framework Cocoa -framework IOKit -framework CoreVideo -framework OpenGL -framework CoreAudio -framework AudioToolbox
else
LIBS := -lGL -lm -lpthread -ldl -lrt -lX11
endif

rhyme: $(SRC) src/game.h $(RAYLIB)/libraylib.a
	$(CC) $(CFLAGS) -o $@ $(SRC) $(RAYLIB)/libraylib.a $(LIBS)

# raylib is not committed; fetch and build it on first use
$(RAYLIB)/libraylib.a:
	mkdir -p vendor
	test -d vendor/raylib || git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git vendor/raylib
	$(MAKE) -C $(RAYLIB) PLATFORM=PLATFORM_DESKTOP

run: rhyme
	./rhyme

test: rhyme
	./rhyme --selftest

# 1024px master icon, rendered by the game from its own models (committed; delete to regenerate)
assets/icon.png: | rhyme
	mkdir -p assets
	./rhyme --icon $@

# macOS app bundles: `make build macos:silicon` and `make build macos:intel`, each in its own
# folder under dist/ and built for the oldest macOS that kind of Mac runs (packaging/make_app.sh).
# raylib is linked statically; only system frameworks stay dynamic.
build:
ifeq ($(filter macos:%,$(MAKECMDGOALS)),)
	@echo "usage: make build macos:silicon | make build macos:intel"; exit 2
endif

macos\:silicon macos\:intel: rhyme assets/icon.png
	./packaging/make_app.sh $(subst macos:,,$@)

clean:
	rm -rf rhyme dist

.PHONY: run test build macos\:silicon macos\:intel clean
