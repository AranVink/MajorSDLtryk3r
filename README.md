# Strykore SDL3

_Major Stryker_ (Apogee Software, 1993) for Linux and Windows. It is a port of
[Strykore](https://github.com/AranVink/MajorStrykore), the reconstruction of the original game's
source code. It uses [SDL3](https://www.libsdl.org/) for the window, input, gamepad and sound,
and Nuked OPL3 to play the AdLib music.

No game data is included. You need the `VOLUMExy.MSx` files of at least one episode. Apogee
re-released the game as freeware in March 2006, with all three episodes. The official downloads
from 3D Realms are no longer available, so look for the freeware release in online archives.

## Download

[Latest build](https://github.com/AranVink/MajorSDLtryk3r/releases/tag/latest) has the newest
Linux and Windows versions, built from `main`. Tagged versions are under
[Releases](https://github.com/AranVink/MajorSDLtryk3r/releases). SDL3 is included. Unpack the
archive, put the `VOLUMExy.MSx` files next to the program, and start `strykore` or
`strykore.exe`. The Linux build is for x86-64 with glibc 2.39 (Ubuntu 24.04, Debian 13) or later.

## Building and playing on Linux

You need GCC or Clang, GNU make, pkg-config and SDL3 with its development files.

    make
    build/strykore --data /path/to/major-stryker

Without `--data`, the game looks in `$STRYKORE_DATA`, the current directory, the
program's directory, and `data/` next to the program.

| Option         | Meaning                                                      |
|----------------|--------------------------------------------------------------|
| `--data DIR`   | directory with the `VOLUMExy.MSx` files; only ever read      |
| `--save DIR`   | directory for high scores, saved games and settings          |
| `--fullscreen` | start in full screen                                         |
| `--scale N`    | window height, N x 240 (default 3)                           |
| `--music [DIR]`| [music from your own files](docs/music.md#music-from-your-own-files)      |
| `--soloist`    | [music from Spotify](docs/music.md#music-from-spotify) |
| `--metal`      | metal title song and fanfare; add it to `--music`, or else it uses Spotify |

High scores, saved games and settings go to `~/.local/share/strykore/` unless `--save`
says otherwise. They have the DOS game's format. To continue DOS saves, copy
`SR?.MS`, `HS.MS?` and `CONFIG.MS` there.

### Controls

| Keyboard      | Gamepad                   | Action               |
|---------------|---------------------------|----------------------|
| Arrow keys    | Left stick or D-pad       | Move                 |
| Ctrl          | A, X or right shoulder    | Fire                 |
| Space         | B, Y or left shoulder     | Bomb                 |
| F1            |                           | Help menu, save game |
| F5            |                           | Quick save           |
| F9            |                           | Quick load, also in the main menu |
| Esc           | Back                      | Quit, go back        |
| Enter         | Start                     | Select               |
| P, S, M       |                           | Pause, sound, music  |
| Alt+Enter     |                           | Full screen on / off |

Fire was Alt in the DOS game. Here it starts out as Ctrl, because many desktops take
Alt+Space (fire and bomb) for themselves. Change the keys under Game Options.

### Quick saves

F5 saves the game at that moment, in the middle of a level, and F9 goes back to it. There is one
quick save, `quick.ms` in the save directory, apart from the saved games of the Help menu, which
start at the beginning of a level. It keeps working after you leave the game. It does not work
while the ship explodes or at the end of a level.

### Widescreen

Levels can fill a wide window. This is off by default: *Widescreen* under Game Options turns it on
and off. Levels are only as wide as the original screen, so the parts on both sides are the edges of
the level, mirrored and darker. They are only for show: the ship and its enemies fly no further than
they did. The menus and the story keep their shape.

### Smooth motion

The game moves everything about 13 times per second. With smooth motion, levels are drawn as often
as your display shows a picture, with everything on its way between those positions. The speed of the
game and its rules stay the same. The ship is drawn a bit ahead, so that it follows the keys without
extra delay; everything else is shown up to one step (80 ms) late. *Smooth Motion* under Game
Options turns it off and on.

### Aspect ratio

The game's 320x200 picture filled a 4:3 monitor, so its pixels were taller than they were
wide. The picture is corrected for that by default, with the same rules as
[RigelEngine](https://github.com/lethal-guitar/RigelEngine). *Aspect Ratio* under Game
Options switches to square pixels at a whole scale, and back.

### Volume

*Volume* under Game Options sets the volume of the music and of the sound effects. Choose with
up and down, and change with left and right.

## Building for Windows

From Linux, you need [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) or your
distribution's MinGW-w64, and `SDL3-devel-*-mingw.tar.gz` from
[SDL's releases](https://github.com/libsdl-org/SDL/releases):

    PATH=/path/to/llvm-mingw/bin:$PATH make windows SDL3_DIR=/path/to/SDL3-*/x86_64-w64-mingw32

This writes `strykore.exe` and `SDL3.dll` to `build/windows/`. Copy both to the directory with
the `VOLUMExy.MSx` files, and start `strykore.exe`. It needs Windows 10 (1903) or later.
On Windows itself, plain `make` in an MSYS2 UCRT64 shell with GCC, pkgconf and SDL3 installed
should work too.

Saved games and settings go to `%APPDATA%\strykore\`. The closing text screen is not shown.

## Recorded music

The game can play recordings of its songs instead of the AdLib music: from audio files you bought, with
`--music`, or from Spotify, with `--soloist`. `--metal` adds metal versions of the title song and the
fanfare. [Recorded music](docs/music.md) explains where to buy the songs, where to put them, and how to
set up Spotify.

Using Spotify to create games is against its developer policy, so `--soloist` is at your own risk. Read
[the notes on its terms](docs/music.md#music-from-spotify) first.

## How it is put together

The game code is Strykore's. [src/platform.h](src/platform.h) defines `PLATFORM_LINUX` or
`PLATFORM_WINDOWS` from what the compiler predefines, and `PLATFORM_SDL` for both. The original
code for interrupts, inline assembly and hardware access is still there, in `PLATFORM_DOS`
blocks that these builds skip.

| Path                  | What it is                                                      |
|-----------------------|-----------------------------------------------------------------|
| `src/*.c`, `src/*.h`  | the game                                                        |
| `src/sdl/ega.c`       | the EGA's planes, latches and write modes, and the drawing routines |
| `src/sdl/scene.c`     | records what a level draws, and draws it again                  |
| `src/sdl/quicksave.c` | quick saves                                                     |
| `src/sdl/sdl_sound.c` | AdLib, Sound Blaster (ADPCM) and PC speaker, mixed into one stream |
| `src/sdl/recordings.c`| recordings instead of the AdLib music, and [`--music`](docs/music.md#music-from-your-own-files) |
| `src/sdl/mfdecode.c`  | decodes audio files on Windows                                  |
| `src/sdl/soloist.c`   | [`--soloist`](docs/music.md#music-from-spotify)                              |
| `src/sdl/nowplaying.c`| the cover and details of the song that Spotify plays            |
| `src/sdl/sdl_main.c`  | window, timing, keyboard, gamepad, options                      |
| `src/sdl/dosrtl.c`    | Turbo C library functions the game relies on: files, `rand()`   |
| `src/sdl/bss.c`       | the game's uninitialised variables                              |
| `src/sdl/prototypes.h`| generated by `tools/gen-prototypes.py`; run it after changing a function's parameters |
| `third_party/nukedopl/` | Nuked OPL3, from AdPlug                                       |

Rules for changing the game code:

* `int` was 16 bits in the original. Use `int16`, `int32`, `byte`, `word` and `dword`, never
  `int` or `long`.
* Every loop that waits for a key or the clock must call `IDLE()`. That is where
  keys, ticks and frames happen, and without it the loop hangs.
* A new variable that a level depends on has to be in the list in `src/sdl/quicksave.c`, too.
* The timer and Sound Blaster interrupt handlers run on SDL's audio thread.
  `disable()` and `enable()` keep them out.

## Tests

    make test DATA=/path/to/major-stryker

This needs all three episodes and takes under a minute. It runs the menus and
quick saves with AddressSanitizer and UBSan. Then it plays all 12 recorded demos and all 36 levels, and
compares every frame with checksums of what the DOS version did: about 300 variables
per frame, and the video memory every 16th frame. It also checks that `scene.c` draws what the
EGA would, and that a level goes on the same way after a quick load.

[GitHub Actions](.github/workflows/build.yml) builds both versions for every push to `main`, tag
and pull request. It has no game data, so it only checks that the programs start. Run
`make test` yourself.

## Differences from the DOS version

* Fire is Ctrl by default.
* Levels move smoothly, unless you turn that off.
* F5 and F9 are for quick saves. The other function keys still open the help menu.
* There is no pause to read the startup messages, and the closing text screen is printed on
  the terminal.
* A gamepad works without calibration.
* Closing the window saves the settings and high scores.
* Without a sound device, the game runs silently.

## License

The game code is under the MIT license; see [LICENSE](LICENSE) and
[AUTHORS.md](AUTHORS.md). Nuked OPL3 is under the GNU LGPL 2.1 or later; see
[third_party/nukedopl/COPYING](third_party/nukedopl/COPYING). It is linked into the
program, so the LGPL's terms apply when you distribute a build. The downloads also contain SDL3,
under the zlib license. _Major Stryker_ and its
data are freeware, but not public domain: they remain copyright Apogee Software.
