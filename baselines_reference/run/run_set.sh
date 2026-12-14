#!/bin/bash
# run_set.sh <ALG> <SET>: demosaick every reference PNG of data/<SET> in parallel.
A=${REF_CODE_DIR:?set REF_CODE_DIR to the folder holding the downloaded reference code}; ALG=$1; SET=$2
OUT=$A/results/$ALG/$SET; mkdir -p "$OUT"
export A ALG OUT SET
ls "$A"/data/"$SET"/*.png | xargs -P 24 -I{} bash -c '
  f=$(basename "{}"); [ -s "$OUT/$f" ] && exit 0
  octave-cli -q --eval "cd(\"$A/run\"); run_one(\"$ALG\", \"{}\", \"$OUT/$f\", \"$SET\")" >/dev/null 2>>"$OUT/err.log"'
echo "$ALG $SET: $(ls "$OUT"/*.png 2>/dev/null | wc -l) outputs"
