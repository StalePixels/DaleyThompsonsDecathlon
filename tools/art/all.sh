#!/bin/sh
# Paints every picture, and makes and checks the palettes and the masks.
set -e
cd "$(dirname "$0")/../.."
for program in palette athlete things layer2 loading; do
    python3 -B tools/art/$program.py
done
python3 -B tools/masks.py palette loading art/loading/screen.png
python3 -B tools/masks.py make loading
python3 -B tools/masks.py check loading
python3 -B tools/poses.py make
python3 -B tools/poses.py check
