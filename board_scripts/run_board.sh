#!/usr/bin/env bash
# run_board.sh <bitfile> <outdir> [<ref_dir>] : DDR3-only bitstream. Program the
# board, run the H self-test, then Kodak24 (768x512/512x768), IMAX 18 (500x500)
# and Kodak 1080p: each image is loaded, replayed from DDR3, read back with its
# record, and replayed twice more.
#   RAW_KODAK, RAW_IMAX, RAW_1080P : folders with the input mosaics
#                                    (default: ../test_vectors/kodak24, ../test_vectors/imax18;
#                                    1080p mosaics are not included, the 1080p step is skipped
#                                    when RAW_1080P is unset)
#   VIVADO                         : path to the vivado executable (hardware manager only)
#   <ref_dir>                      : optional earlier run to byte-compare against
# Output: <outdir>/{kodak24,imax18,1080p}/*.rgb, records_*.jsonl, compare.txt
set -u
BIT=$1; R=$2; P=${3:-}
D=$(cd "$(dirname "$0")" && pwd)
K=${RAW_KODAK:-$D/../test_vectors/kodak24}; M=${RAW_IMAX:-$D/../test_vectors/imax18}; F=${RAW_1080P:-}
V=${VIVADO:-vivado}
mkdir -p "$R"/kodak24 "$R"/imax18 "$R"/1080p; cd "$D"
sha256sum "$BIT" | awk '{print $1"  genesys2_demosaic.bit"}' | tee "$R"/bitstream.sha256
$V -mode batch -nojournal -nolog -source prog_k325t.tcl -tclargs "$BIT" > "$R"/program.log 2>&1
grep -E "DONE_PIN|EOS|DCI" "$R"/program.log
sleep 3
$V -mode batch -nojournal -nolog -source jtag_k325t.tcl -tclargs 0 H Q > "$R"/selftest_jtag.log 2>&1
python3 decode.py < "$R"/selftest_jtag.log | cut -c1-175 | tee "$R"/selftest.txt
J=$(mktemp -d)
for i in $(seq -w 1 24); do n=kodim$i
  case $n in kodim04|kodim09|kodim10|kodim17|kodim18|kodim19) g="512 768";; *) g="768 512";; esac
  echo "$K/$n.raw $g $R/kodak24/$n.rgb" >> "$J"/kodak24.txt
  [ -n "$F" ] && echo "$F/$n.raw 1920 1080 $R/1080p/$n.rgb" >> "$J"/1080p.txt
done
for i in $(seq -w 1 18); do echo "$M/mcm$i.raw 500 500 $R/imax18/mcm$i.rgb" >> "$J"/imax18.txt; done
for s in kodak24 imax18 1080p; do
  [ -s "$J"/$s.txt ] || continue
  python3 ddr_run.py "$J"/$s.txt --replays 2 --log "$R"/records_$s.jsonl ${GAP:+--gap $GAP} 2>&1 | tee "$R"/run_$s.log | tail -1
done
[ -n "$P" ] || exit 0
for s in kodak24 imax18 1080p; do
  n=0; d=0; for f in "$R"/$s/*.rgb; do [ -e "$f" ] || continue; n=$((n+1)); cmp -s "$f" "$P"/$s/$(basename "$f") || { d=$((d+1)); echo "DIFF $s/$(basename "$f")"; }; done
  echo "compare $s: $n images, $d differ from reference run"
done | tee "$R"/compare.txt
