#!/bin/sh
# time.sh LOG [SECONDS]: how many frames each pass of the original takes, in MAME's 128K
# Spectrum, and what it writes to the AY. PINESY is the emulator.
: "${PINESY:?set PINESY: the emulator, MAME with a 128K Spectrum}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
RICK_LOG=$1 RICK_DSK="$here/../../original/Rick Dangerous.dsk" SDL_VIDEODRIVER=dummy \
timeout -k 5 55 "$PINESY" -- spec128 -video none -sound none -nothrottle -seconds_to_run "${2:-60}" \
 -skip_gameinfo -noplugins -autoboot_script "$here/time.lua" -autoboot_delay 0 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "$w" > "$w/out" 2>&1
tail -4 "$w/out"; rm -r "$w"
