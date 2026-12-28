#!/bin/sh
# Paints every picture and makes the masks. PYTHON is a Python with Pillow.
set -e
cd "$(dirname "$0")/../.."
for p in tiles cast text; do "${PYTHON:-python3}" -B tools/art/$p.py; done
tools/masks.py palette font art/font/letters.png
tools/masks.py make
tools/masks.py check
