#!/usr/bin/env bash
# Fixed-point C model of the proposed design: green stage with the integer-sum
# guided filters and the reciprocal Green Blend, MSG red/blue stage.
#
# usage: model/build_and_run.sh <dir>
#   <dir>/raw/*.raw  8-bit GRBG mosaics, row-major (e.g. a copy of test_vectors/kodak24)
# Writes <dir>/Demosaic_Image/*.png. The image size is taken from the file size
# (768x512, 512x768, 500x500, 1920x1080). Requires gcc with __int128 (x86-64 or arm64 Linux).
#
# GB_MODE=2 selects the reciprocal Green Blend of the final design and ALPHA=0.5
# the implemented fusion weight; other values reproduce the design studies.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
gcc -O2 -w -o "$HERE/demosaic_model" "$HERE"/src/*.c -lm
cd "$1" && GB_MODE=2 ALPHA=0.5 "$HERE/demosaic_model"
