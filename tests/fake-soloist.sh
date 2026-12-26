#!/bin/bash
# Stands in for Spotify's program in tests/run.sh: always logged in, and plays at once.
# usage: soloist ctl --data-dir DIR COMMAND [ARGUMENT]
state=$(dirname "$0")/playing
case ${4:-} in
    status) printf 'soloist: running (pid 1)\n  logged in: yes\n' ;;
    play)   [ -z "${5:-}" ] || echo "$5" > "$state" ;;
    now)
        cat <<JSON
{"type": "playback_state", "status": "playing", "item": {"uri": "$(cat "$state")", "entity_type": "track",
 "decorations": {"identity": {"name": "A \"Quoted\", {Long} Title With Caf\u00e9"},
  "visual_identity": {"cover": [{"url": "https://example.invalid/small", "size": "small"},
   {"url": "https://example.invalid/default", "size": "default"}, {"url": "https://example.invalid/large", "size": "large"}]},
  "parent": {"entity": {"uri": "spotify:album:1", "decorations": {"identity": {"name": "The Album"}}}},
  "creators": [{"entity": {"decorations": {"identity": {"name": "First Artist"}}}},
   {"entity": {"decorations": {"identity": {"name": "Second Artist"}}}}]}},
 "position": {"position_ms": 0, "timestamp_ms": 0, "speed": 1}, "volume": 80}
JSON
        ;;
esac
