#!/bin/sh
# One run of the original in MAME's 48K Spectrum. original.lua has the variables.
# PINESY is the emulator, DECATHLON_ROMS the folder of its ROM sets.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
: "${DECATHLON_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
DECATHLON_LOG=${DECATHLON_LOG:-$w/log} DECATHLON_TAP="$here/../../original/DECATHLN.TAP" SDL_VIDEODRIVER=dummy \
timeout -k 5 "${DECATHLON_TIME:-60}" "$PINESY" -- spectrum -rompath "$DECATHLON_ROMS" -video none -sound none -nothrottle \
 -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 -seconds_to_run 2000 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "${DECATHLON_SNAPDIR:-$w}" > "$w/out" 2>&1
grep -v '^Average' "$w/out" | tail -5; rm -r "$w"
