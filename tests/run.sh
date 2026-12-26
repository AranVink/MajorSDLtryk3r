#!/bin/bash
# Tests for the Linux build. Takes about a minute; needs the data of all three
# episodes, but no display or sound card.
#
#   1. menus: a scripted run with AddressSanitizer and UBSan: title, menu, new
#      game, save a game, play on, quit.
#   2. aspect: the "Aspect Ratio" option changes the picture's shape and is saved.
#   3. volume: the "Volume" menu changes both volumes and saves them.
#   4. music: --music plays files with the right names, with and without --metal.
#   5. nowplaying: --soloist shows the cover, in the corner or beside the picture, and
#      a click on it opens the song. Uses stand-ins for Soloist, curl and xdg-open.
#   6. traces: play all 12 demos and all 36 levels, and compare every frame's game
#      state and video memory with what the DOS build did (dos-trace.sha256; see
#      src/trace.c).
#
# usage: tests/run.sh DATA_DIR
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DATA=$(cd "${1:-${STRYKORE_DATA:-.}}" && pwd) || exit 1
OUT=$ROOT/build/tests/$(date +%Y%m%d-%H%M%S)
JOBS=${JOBS:-$(nproc)}
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
mkdir -p "$OUT"
failed=0

ls "$DATA" | grep -qi '^volume3b.ms3$' || { echo "usage: $0 DATA_DIR (with all three episodes)" >&2; exit 1; }
make -s -C "$ROOT" -j"$JOBS" B=build/asan EXTRA="-DTESTING -fsanitize=address,undefined -w" || exit 1
make -s -C "$ROOT" -j"$JOBS" B=build/trace EXTRA="-DTRACE -w" || exit 1

# SDL turns SIGTERM into a quit event, so a hung run needs SIGKILL.
menus() {
    mkdir -p "$OUT/menus/save"; cd "$OUT/menus" || return 1
    ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/menus.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR' out.txt && [ -s game.bmp ] && [ -s save/config.ms ] &&
        grep -q '^2 abc' save/SRN.ms && [ "$(wc -c < save/SRc.ms)" -eq 21 ]
}

aspect() {
    mkdir -p "$OUT/aspect/save"; cd "$OUT/aspect" || return 1
    ASAN_OPTIONS=detect_leaks=0 SDL_RENDER_DRIVER=software STRYKORE_SCRIPT=$ROOT/tests/aspect.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR' out.txt && grep -q '^aspect_correction 0' save/display.ms &&
        [ "$(python3 "$ROOT/tests/picture-area.py" on.bmp)" = 960x720+160+0 ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" off.bmp)" = 960x600+160+60 ]
}

volume() {
    mkdir -p "$OUT/volume/save"; cd "$OUT/volume" || return 1
    ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/volume.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR' out.txt &&
        [ "$(tr -d '\r' < save/volume.ms)" = $'music_volume 7\nsound_volume 9' ]
}

music() {
    mkdir -p "$OUT/music/save" "$OUT/music/files/Bobby Prince/Album"; cd "$OUT/music" || return 1
    command -v ffmpeg > /dev/null || { echo "skip music (no ffmpeg)"; return 0; }
    ffmpeg -v error -f lavfi -i sine=1000:duration=3 "files/Bobby Prince/Album/01 Rock-it In Space.m4a" &&
        ffmpeg -v error -f lavfi -i sine=2000:duration=3 "files/Major Stryker Medley.mp3" || return 1
    ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/music.txt STRYKORE_AUDIO=album.raw \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save --music files > out.txt 2>&1 || return 1
    ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/music.txt STRYKORE_AUDIO=metal.raw \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save --music files --metal >> out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR' out.txt &&
        python3 "$ROOT/tests/tone.py" album.raw 1000 && python3 "$ROOT/tests/tone.py" metal.raw 2000 && rm -f ./*.raw
}

nowplaying() {
    mkdir -p "$OUT/nowplaying/save" "$OUT/nowplaying/bin"; cd "$OUT/nowplaying" || return 1
    command -v ffmpeg > /dev/null || { echo "skip nowplaying (no ffmpeg)"; return 0; }
    cp "$ROOT/tests/fake-soloist.sh" bin/soloist && cp "$ROOT/tests/fake-curl.sh" bin/curl &&
        printf '#!/bin/sh\necho "$1" >> "$STRYKORE_SOLOIST_DIR/opened"\n' > bin/xdg-open && chmod +x bin/xdg-open &&
        ffmpeg -v error -f lavfi -i color=lime:size=720x197 -frames:v 1 spotify-logo.png &&
        ffmpeg -v error -f lavfi -i color=magenta:size=300x300 -frames:v 1 cover.jpg || return 1
    DBUS_SESSION_BUS_ADDRESS=disabled: PATH=$PWD/bin:$PATH FAKE_COVER=$PWD/cover.jpg STRYKORE_SOLOIST_DIR=$PWD SDL_RENDER_DRIVER=software \
        ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/nowplaying.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save --soloist > out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR|cannot' out.txt &&
        [ "$(python3 "$ROOT/tests/cover.py" corner.bmp)" = 128x128+40+40 ] &&
        [ "$(python3 "$ROOT/tests/cover.py" side.bmp)" = 140x140+1130+10 ] &&
        [ "$(python3 "$ROOT/tests/cover.py" later.bmp)" = none ] &&
        [ "$(cat opened)" = https://open.spotify.com/track/3EBeTJHe2kifSAqXLbkgHS ]
}

trace() {   # EXPECTED_SHA256 NAME
    mkdir -p "$OUT/$2/save"; cd "$OUT/$2" || return 1
    TRACE=$2 timeout -s KILL 60 "$ROOT/build/trace/strykore" --data "$DATA" --save save > out.txt 2>&1
    if [ "$(sha256sum < TRACE.BIN | cut -d' ' -f1)" = "$1" ]; then echo "ok   trace $2"
    else echo "FAIL trace $2 ($OUT/$2/TRACE.BIN)"; return 1; fi
}
export -f trace; export ROOT DATA OUT

(menus) & menus=$!
(aspect) & aspect=$!
(volume) & volume=$!
(music) & music=$!
(nowplaying) & nowplaying=$!
if wait $menus; then echo "ok   menus"; else echo "FAIL menus ($OUT/menus/out.txt)"; failed=1; fi
if wait $aspect; then echo "ok   aspect"; else echo "FAIL aspect ($OUT/aspect/out.txt)"; failed=1; fi
if wait $music; then echo "ok   music"; else echo "FAIL music ($OUT/music/out.txt)"; failed=1; fi
if wait $nowplaying; then echo "ok   nowplaying"; else echo "FAIL nowplaying ($OUT/nowplaying/out.txt)"; failed=1; fi
if wait $volume; then echo "ok   volume"; else echo "FAIL volume ($OUT/volume/out.txt)"; failed=1; fi
xargs -P "$JOBS" -n 2 bash -c 'trace "$0" "$1"' < "$ROOT/tests/dos-trace.sha256" || failed=1
[ $failed -eq 0 ] && echo "all tests passed"
exit $failed
