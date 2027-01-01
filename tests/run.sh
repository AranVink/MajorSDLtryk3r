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
#   6. widescreen: "Widescreen" is off, changes and is saved, and gives a level more width.
#   7. smooth: "Smooth Motion" is on, changes and is saved, and moves things between two frames.
#   8. quicksave: F9 brings back the moment of F5, from the level and from the main menu.
#   9. traces: play all 12 demos and all 36 levels, and compare every frame's game
#      state and video memory with what the DOS build did (dos-trace.sha256; see
#      src/trace.c). Every 16th frame, scene.c has to draw the same picture as the EGA.
#  10. rewind: play some of these again, going back 40 frames with a quick save every
#      200 frames. The game state must come out the same.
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

widescreen() {
    local i
    mkdir -p "$OUT/widescreen/save" "$OUT/widescreen/level"; cd "$OUT/widescreen" || return 1
    ASAN_OPTIONS=detect_leaks=0 SDL_RENDER_DRIVER=software STRYKORE_SCRIPT=$ROOT/tests/widescreen.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    for i in 0 1 '1 smooth_motion 0'; do
        echo "widescreen $i" > level/display.ms
        ASAN_OPTIONS=detect_leaks=0 SDL_RENDER_DRIVER=software STRYKORE_SCRIPT=$ROOT/tests/level.txt \
            timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save level >> out.txt 2>&1 || return 1
        mv level.bmp "level-$i.bmp"
    done
    ! grep -E 'runtime error|ERROR' out.txt &&
        [ "$(tr -d '\r' < save/display.ms)" = $'aspect_correction 1\nwidescreen 1\nsmooth_motion 1' ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" off.bmp)" = 960x720+0+0 ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" on.bmp)" = 960x720+160+0 ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" level-1.bmp)" = 1600x960+0+40 ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" "level-1 smooth_motion 0.bmp")" = 1600x960+0+40 ] &&
        [ "$(python3 "$ROOT/tests/picture-area.py" level-0.bmp)" = 1333x960+133+40 ]
}

smooth() {
    local i shot
    mkdir -p "$OUT/smooth/save" "$OUT/smooth/level"; cd "$OUT/smooth" || return 1
    ASAN_OPTIONS=detect_leaks=0 SDL_RENDER_DRIVER=software STRYKORE_SCRIPT=$ROOT/tests/smooth.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    for i in 0 1; do
        echo "smooth_motion $i" > level/display.ms
        ASAN_OPTIONS=detect_leaks=0 SDL_RENDER_DRIVER=software STRYKORE_SCRIPT=$ROOT/tests/level.txt \
            timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save level >> out.txt 2>&1 || return 1
        for shot in a b c; do mv $shot.bmp $shot-$i.bmp; done
    done
    ! grep -E 'runtime error|ERROR' out.txt &&
        [ "$(tr -d '\r' < save/display.ms)" = $'aspect_correction 1\nwidescreen 0\nsmooth_motion 0' ] &&
        [ "$(sha256sum [abc]-1.bmp | cut -c1-64 | sort -u | wc -l)" -eq 3 ] &&
        [ "$(sha256sum [abc]-0.bmp | cut -c1-64 | sort -u | wc -l)" -le 2 ]
}

# The save and the load come at different times within a frame: allow for a frame more or less.
is_saved() {
    local i
    for i in 1 2 3; do python3 "$ROOT/tests/same-playfield.py" saved$i.bmp "$1" && return 0; done
    return 1
}

quicksave() {
    mkdir -p "$OUT/quicksave/save"; cd "$OUT/quicksave" || return 1
    ASAN_OPTIONS=detect_leaks=0 STRYKORE_SCRIPT=$ROOT/tests/quicksave.txt \
        timeout -s KILL 60 "$ROOT/build/asan/strykore" --data "$DATA" --save save > out.txt 2>&1 || return 1
    ! grep -E 'runtime error|ERROR' out.txt && [ -s save/quick.ms ] &&
        is_saved loaded.bmp && is_saved frommenu.bmp && ! is_saved later.bmp && ! is_saved menu.bmp
}

trace() {   # EXPECTED_SHA256 NAME
    mkdir -p "$OUT/$2/save"; cd "$OUT/$2" || return 1
    TRACE=$2 TRACE_SCENE=16 timeout -s KILL 60 "$ROOT/build/trace/strykore" --data "$DATA" --save save > out.txt 2>&1
    if [ "$(sha256sum < TRACE.BIN | cut -d' ' -f1)" = "$1" ] && ! grep '^scene' out.txt; then echo "ok   trace $2"
    else echo "FAIL trace $2 ($OUT/$2/TRACE.BIN)"; return 1; fi
}

rewind() {  # NAME
    local mode
    for mode in plain rewind; do
        mkdir -p "$OUT/$1-$mode/save"; cd "$OUT/$1-$mode" || return 1
        [ $mode = plain ] || export TRACE_QUICK=1
        TRACE=$1 TRACE_NO_VIDEO=1 timeout -s KILL 60 "$ROOT/build/trace/strykore" --data "$DATA" --save save > out.txt 2>&1
    done
    if [ -s TRACE.BIN ] && grep -q loaded out.txt && ! grep 'cannot load' out.txt && cmp TRACE.BIN "../$1-plain/TRACE.BIN"; then echo "ok   rewind $1"
    else echo "FAIL rewind $1 ($OUT/$1-rewind)"; return 1; fi
}
export -f trace rewind; export ROOT DATA OUT

(menus) & menus=$!
(aspect) & aspect=$!
(volume) & volume=$!
(music) & music=$!
(nowplaying) & nowplaying=$!
(widescreen) & widescreen=$!
(smooth) & smooth=$!
(quicksave) & quicksave=$!
if wait $menus; then echo "ok   menus"; else echo "FAIL menus ($OUT/menus/out.txt)"; failed=1; fi
if wait $aspect; then echo "ok   aspect"; else echo "FAIL aspect ($OUT/aspect/out.txt)"; failed=1; fi
if wait $music; then echo "ok   music"; else echo "FAIL music ($OUT/music/out.txt)"; failed=1; fi
if wait $nowplaying; then echo "ok   nowplaying"; else echo "FAIL nowplaying ($OUT/nowplaying/out.txt)"; failed=1; fi
if wait $volume; then echo "ok   volume"; else echo "FAIL volume ($OUT/volume/out.txt)"; failed=1; fi
if wait $widescreen; then echo "ok   widescreen"; else echo "FAIL widescreen ($OUT/widescreen/out.txt)"; failed=1; fi
if wait $smooth; then echo "ok   smooth"; else echo "FAIL smooth ($OUT/smooth/out.txt)"; failed=1; fi
if wait $quicksave; then echo "ok   quicksave"; else echo "FAIL quicksave ($OUT/quicksave/out.txt)"; failed=1; fi
xargs -P "$JOBS" -n 2 bash -c 'trace "$0" "$1"' < "$ROOT/tests/dos-trace.sha256" || failed=1
printf '%s\n' D1 L00-02 L09-11 L33-35 | xargs -P "$JOBS" -n 1 bash -c 'rewind "$0"' || failed=1
[ $failed -eq 0 ] && echo "all tests passed"
exit $failed
