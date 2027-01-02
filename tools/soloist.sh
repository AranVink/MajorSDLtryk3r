#!/bin/bash
# IMPORTANT: Spotify's terms do not allow its music in games. Use this at your own risk;
# see docs/music.md.
#
# Install and pair Spotify Soloist for "strykore --soloist" (Linux).
#
# usage: tools/soloist.sh setup      download, logo, key and pair, in that order
#                         download   get the newest build from Spotify (they expire after 90 days)
#                         logo       get Spotify's logo, to show with its songs
#                         key        save your own Soloist API key
#                         pair       log in through the Spotify app
#                         status     show what is installed, and whether it runs
set -eu
umask 077
DIR=${STRYKORE_SOLOIST_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/strykore/soloist}
BIN=$DIR/bin/soloist
DATA=$DIR/data
NAME=Soloist                # as DEVICE_NAME in src/sdl/soloist.c

die() { echo "error: $*" >&2; exit 1; }
need_program() { [ -x "$BIN" ] || die "Soloist is not installed; run: $0 download"; }
need_stopped() {
    if [ -x "$BIN" ] && "$BIN" ctl status --data-dir "$DATA" 2>/dev/null | grep -q '^soloist: running'; then
        die "Soloist is running; quit the game first"
    fi
}

download() {
    local arch tmp
    case $(uname -s)-$(uname -m) in
        Linux-x86_64)  arch=x86_64 ;;
        Linux-aarch64) arch=arm64 ;;
        Linux-armv7l)  arch=arm32 ;;
        *) die "Soloist has no Linux build for $(uname -sm)" ;;
    esac
    need_stopped
    mkdir -p "$DIR/bin"
    tmp=$(mktemp -d "$DIR/download.XXXXXX")
    trap "rm -rf '$tmp'" EXIT
    curl --fail --location --proto =https --proto-redir =https -o "$tmp/soloist.tar.gz" \
        "https://soloist-builds.spotifycdn.com/soloist_release_$arch.tar.gz"
    tar -xzf "$tmp/soloist.tar.gz" -C "$tmp" --no-same-owner
    "$tmp/soloist" --version || die "the downloaded program does not run"
    mv -f "$tmp/soloist" "$tmp/CHANGELOG.md" "$tmp/THIRD_PARTY_LICENSES.txt" "$DIR/bin/"
    echo "Installed in $DIR/bin"
}

# Spotify's rules for it: https://developer.spotify.com/documentation/design
logo() {
    local tmp name=Spotify_Full_Logo_RGB_Green.png
    mkdir -p "$DIR"
    tmp=$(mktemp -d "$DIR/logo.XXXXXX")
    trap "rm -rf '$tmp'" EXIT
    curl --fail --location --proto =https --proto-redir =https -o "$tmp/logo.zip" \
        "https://developer.spotify.com/images/guidelines/design/2024-spotify-full-logo.zip"
    if command -v unzip > /dev/null; then unzip -q "$tmp/logo.zip" "$name" -d "$tmp"
    elif command -v bsdtar > /dev/null; then bsdtar -xf "$tmp/logo.zip" -C "$tmp" "$name"
    elif command -v python3 > /dev/null; then python3 -I -m zipfile -e "$tmp/logo.zip" "$tmp"
    else die "install unzip first"
    fi
    mv -f "$tmp/$name" "$DIR/spotify-logo.png"
    rm -rf "$tmp"
    echo "Saved the logo in $DIR"
}

key() {
    need_program
    need_stopped
    mkdir -p "$DATA"
    echo "Create your own key (needs Spotify Premium): https://developer.spotify.com/dashboard/soloist"
    echo "Paste it below. Soloist hides it, and keeps it in $DATA"
    "$BIN" setup-api-key --data-dir "$DATA"
}

pair() {
    need_program
    need_stopped
    mkdir -p "$DATA"
    echo "In the Spotify app, on the same network, open the device list and select \"$NAME\"."
    echo "This waits until you do. Ctrl+C cancels."
    "$BIN" --device-name "$NAME" --data-dir "$DATA" --cache-dir "$DIR/cache" --pair
    echo "Paired. Start the game with --soloist."
}

status() {
    need_program
    "$BIN" --version
    "$BIN" ctl status --data-dir "$DATA" || true
}

case ${1:-} in
    setup)
        download
        # The music works without it. A new process, so that "set -e" still works in it.
        "$0" logo || echo "warning: no logo; try again later with: $0 logo" >&2
        key
        pair
        ;;
    download|logo|key|pair|status) "$1" ;;
    *) sed -n '5,12s/^# \{0,1\}//p' "$0"; exit 1 ;;
esac
