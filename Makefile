RAYLIB  := vendor/raylib/src
CFLAGS  := -O2 -Wall -std=c99 -I$(RAYLIB)
SRC     := src/main.c src/game.c src/draw.c

UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
LIBS := -framework Cocoa -framework IOKit -framework CoreVideo -framework OpenGL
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

clean:
	rm -f rhyme

.PHONY: run test clean
