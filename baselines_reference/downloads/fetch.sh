#!/bin/bash
# Resumable fetch of the official Okutomi-Tanaka Lab MATLAB code (slow host).
cd "$(dirname "$0")"
for z in RI.zip MLRI.zip ARI.zip; do
  for try in $(seq 1 400); do
    curl -s -L -C - -m 600 -o $z http://www.ok.sc.e.titech.ac.jp/res/DM/$z
    unzip -tq $z >/dev/null 2>&1 && { echo "$z OK $(date)"; break; }
    sleep 5
  done
done
sha256sum *.zip > ../downloads_sha256.txt; echo DONE
