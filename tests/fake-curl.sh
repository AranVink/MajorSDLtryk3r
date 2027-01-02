#!/bin/bash
# Stands in for curl in tests/run.sh: "downloads" $FAKE_COVER, if asked for the right size.
[[ ${*: -1} == https://example.invalid/default ]] && cat "$FAKE_COVER"
