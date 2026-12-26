#!/bin/sh
# Both programs use the same tree, drawing, letters and radio. Edit them in TinyTreeStick, then run this.
cd "$(dirname "$0")" && for f in tree.h draw.h font.h radio.h; do cp "TinyTreeStick/$f" "PlantBoard/$f"; done
