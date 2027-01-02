# Strykore SDL3: Linux and Windows builds.
#
#   make            build/strykore
#   make windows SDL3_DIR=DIR   cross-compile build/windows/: strykore.exe and SDL3.dll
#   make test DATA=DIR   run tests/run.sh with the game data in DIR
#   make install    install to $(PREFIX)/bin
#   make clean      remove the Linux and Windows builds

CC      ?= gcc
CFLAGS  ?= -O2 -g
PREFIX  ?= /usr/local
B       ?= build

# Cross-compiling for Windows: the toolchain's prefix (add its directory if it is not on
# the PATH), and x86_64-w64-mingw32/ of SDL3-devel-*-mingw.tar.gz from SDL's releases.
CROSS    ?= x86_64-w64-mingw32-
SDL3_DIR ?=

ifeq ($(TARGET),windows)
override CC := $(CROSS)gcc
EXE        := .exe
SDL_CFLAGS := -I$(SDL3_DIR)/include
SDL_LIBS   := -L$(SDL3_DIR)/lib -lSDL3
LINK_FLAGS := -mwindows -static-libgcc
else ifeq ($(OS),Windows_NT)
EXE        := .exe
CROSS      :=
TARGET     := windows
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)
LINK_FLAGS := -mwindows
else
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)
endif
ifeq ($(SDL_LIBS),)
# "make windows" uses SDL3_DIR instead, and "make clean" needs no SDL3.
ifneq ($(filter-out windows clean,$(or $(MAKECMDGOALS),all)),)
$(error SDL3 development files not found (pkg-config sdl3))
endif
endif

# The game assumes unsigned chars (Turbo C's -K), and that integers wrap.
GAME_FLAGS := -std=gnu17 -funsigned-char -fwrapv -fno-strict-aliasing \
              -Wall -Wextra -Wno-unused-parameter -Wno-unused-but-set-variable \
              -Wno-unused-but-set-parameter -Wno-sign-compare -Wno-parentheses \
              -Wno-char-subscripts -Wno-misleading-indentation -Wno-pointer-sign \
              -Wno-missing-braces -Wno-return-type -Wno-implicit-fallthrough -Wno-unused-variable $(SDL_CFLAGS) $(EXTRA)

# unit1-3.c each #include the topic files.
SRCS := src/unit1.c src/unit2.c src/unit3.c src/spawn.c src/music.c src/digisnd.c \
        src/sdl/bss.c src/sdl/dosrtl.c src/sdl/ega.c src/sdl/scene.c src/sdl/quicksave.c src/sdl/sdl_main.c \
        src/sdl/sdl_sound.c src/sdl/recordings.c src/sdl/soloist.c src/sdl/nowplaying.c \
        third_party/nukedopl/nukedopl.c third_party/stb/stb_image.c
ifneq ($(findstring TRACE,$(EXTRA)),)
SRCS += src/trace.c
endif
OBJS := $(patsubst %.c,$(B)/obj/%.o,$(SRCS))

ifeq ($(TARGET),windows)
OBJS += $(B)/obj/windows.o $(B)/obj/src/sdl/mfdecode.o
SDL_LIBS += -lole32
endif

all: $(B)/strykore$(EXE)

$(B)/strykore$(EXE): $(OBJS)
	$(CC) $(CFLAGS) $(EXTRA) $(LINK_FLAGS) -o $@ $^ $(SDL_LIBS) -lm

$(B)/obj/windows.o: src/sdl/windows.rc src/sdl/windows.manifest
	@mkdir -p $(@D)
	$(CROSS)windres -I src/sdl -o $@ $<

windows:
	@[ -f "$(SDL3_DIR)/bin/SDL3.dll" ] || { echo "Set SDL3_DIR to the x86_64-w64-mingw32 directory of SDL3-devel-*-mingw.tar.gz" >&2; exit 1; }
	$(MAKE) TARGET=windows B=build/windows CFLAGS="-O2 $(WINDOWS_CFLAGS)" all
	cp "$(SDL3_DIR)/bin/SDL3.dll" build/windows/

$(B)/obj/src/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(GAME_FLAGS) -MMD -MP -c -o $@ $<

$(B)/obj/third_party/%.o: third_party/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

install: $(B)/strykore
	install -Dm755 $(B)/strykore $(DESTDIR)$(PREFIX)/bin/strykore

test:
	tests/run.sh $(DATA)

clean:
	rm -rf $(B)/obj $(B)/strykore $(B)/windows

.PHONY: all windows install clean test
-include $(OBJS:.o=.d)
