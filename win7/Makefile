# Retro Keyboard Tester - Windows 7-10 frontend (cross build with MinGW-w64)
# Links against msvcrt.dll (present on every Windows), not the UCRT that
# Windows 7/8 lack without an update.
CC      = i686-w64-mingw32-gcc
WINDRES = i686-w64-mingw32-windres

COMMON  = ../common
CFLAGS  = -std=c99 -Os -mcrtdll=msvcrt-os -D__MSVCRT_VERSION__=0x700 -Wall -Wextra -Wno-unused-parameter -municode \
          -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 \
          -I$(COMMON) -Isrc
LDFLAGS = -mwindows -municode -s -static-libgcc -mcrtdll=msvcrt-os
LIBS    = -lwinmm -lshell32 -lcomctl32 -lcomdlg32 -luxtheme -lgdi32 -luser32 -lkernel32

SRC = src/main.c src/kbdview.c src/devices.c src/strings.c src/report.c src/mouseview.c src/settings.c src/sound.c src/adapters.c src/wizard.c src/compare.c \
      $(COMMON)/keycodes.c $(COMMON)/layouts.c $(COMMON)/kbtest.c $(COMMON)/mstest.c $(COMMON)/rollover.c $(COMMON)/scanrate.c $(COMMON)/layoutfile.c
OBJ = $(patsubst %.c,build/%.o,$(notdir $(SRC))) build/app.res.o
OUT = build/RKT7.exe

all: $(OUT)

build:
	mkdir -p build

build/%.o: src/%.c src/app.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: $(COMMON)/%.c $(COMMON)/*.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/app.res.o: res/app.rc res/app.manifest res/rkt.ico | build
	$(WINDRES) -I res res/app.rc -O coff -o $@

$(OUT): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LIBS)

clean:
	rm -rf build

.PHONY: all clean
