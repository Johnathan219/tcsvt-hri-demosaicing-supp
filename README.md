# Supplementary package: streaming FPGA architecture for hybrid residual interpolation demosaicing

This package is the complete supplementary material of the manuscript. It contains
`supplement.pdf` (Tables S1-S7, Algorithms S1-S2, Fig. S1, and Notes S1-S2 cited
in the paper) and the files behind the measured results.
Paths are relative to this folder. The RTL, the FPGA build scripts, and the
bitstreams are not included. The results can be checked against these files,
but synthesis cannot be repeated.

## What is included

| Folder | Contents |
|---|---|
| `supplement.pdf` | Supplementary Tables S1-S7, Algorithms S1-S2, Fig. S1, and Notes S1-S2. |
| `test_vectors/` | Input mosaics: `kodak24/*.raw` (24 images, 768x512 or 512x768) and `imax18/*.raw` (18 images, 500x500). Each is 8-bit GRBG, row-major, without a header. |
| `ground_truth/` | The RGB images the mosaics were sampled from. |
| `outputs/<design>/` | Output images of every design as lossless PNG, read back from the board (`kodak24/`, `imax18/`). |
| `outputs/ours_fixed_point_model/` | Output of the fixed-point C model in `model/`. |
| `metrics/` | Per-image CPSNR, SSIM (`<design>/quality_*.json`), and S-CIELAB (`<design>/scielab_*.csv`), with the scripts that compute them. |
| `model/` | Fixed-point C model of the proposed design and a build-and-run script. |
| `reports/<design>/` | Vivado 2025.1 post-route reports. |
| `board_records/<design>/` | Cycle counts, output signatures, and run-to-run comparisons recorded on the board. |
| `sim/` | Simulation results (text only): Green Blend vectors, the full-frame comparison of the final RTL, the 42-image RTL-vs-model check, and the corner-pattern test. |
| `ablation/` | Out-of-context resource and timing results of the Green Tentative configurations A to F. |
| `board_scripts/` | Host scripts used for the board tests: load over Ethernet, DDR3 replay, JTAG readout, decoding; `run_board.sh` runs one design. |
| `baselines_reference/` | Download list with SHA-256 checksums of the authors' reference code, and the MATLAB wrappers used. |

## Map from the paper to the files

| Paper item | Files |
|---|---|
| Table VII: CPSNR, SSIM, and S-CIELAB of the ten hardware configurations | `outputs/<design>/`; `metrics/<design>/`; `metrics/evaluate.py`; `metrics/scielab/` |
| Tables VII and VIII: RI with sigma = 1 | `outputs/ri2013_sigma1/`, `metrics/ri2013_sigma1/` |
| Table IX: throughput and frame completion time | `board_records/<design>/records_1080p.jsonl` (`cycles`, `core_hz`, `outpix`, `sig` per frame and run) |
| Back-to-back frames, initiation interval (Fig. 9) | `board_records/ours_back_to_back/video.txt` |
| Tables IX and X: resources of the core | `reports/<design>/core_hierarchy_route.rpt` (core row `u_demosaic`); `util_route.rpt`, `timing_route.rpt`, `power_route.rpt` |
| Table III: Green Tentative configurations | `ablation/*.util`, `ablation/*.timing` |
| Tables S1-S7, Algorithms S1-S2, Notes S1-S2 | `supplement.pdf` |
| Table S6: range ledger | `model/` (the `LTRK` lines printed at the end of each run give the observed minimum and maximum of each traced quantity) |
| Green Blend width (44-bit denominator) | `sim/green_blend_vectors/` |
| Final RTL against the board, 42 images | `outputs/ours/` (board) equals the final RTL simulation byte for byte; `sim/final_rtl_full_frame/` |

## Designs

| Folder | Design |
|---|---|
| `bilinear` | Bilinear |
| `ap` | Alternating projections (Gunturk et al.) |
| `baranov` | Baranov and Ivanov |
| `lien` | Lien et al. |
| `ri2013` | RI (Kiku et al.), sigma = 10^8 (Table VII) |
| `ri2013_sigma1` | RI with the default sigma = 1 (Tables VII and VIII) |
| `mlri` | MLRI (Kiku et al.) |
| `gbtf` | GBTF |
| `msg` | MSG |
| `ours` | Proposed design, alpha = 0.5 |

All designs were built with Vivado 2025.1 for the XC7K325T-2FFG900 at a
150 MHz core clock and were run on a Genesys 2 board.

## Provenance of the proposed design's results

- All results of the proposed design come from the final build (44-bit Green
  Blend denominator): post-route reports in `reports/ours/`, board outputs in
  `outputs/ours/`, and board records in `board_records/ours*/`
  (bitstream SHA-256 in `board_records/ours/bitstream.sha256`).
- The 42 board outputs equal the full-frame simulation of the final RTL byte for
  byte.
- Board timing: 2,174,757 cycles for one 1920x1080 frame in all 72 runs
  (`records_1080p.jsonl`), and 17,179,957 cycles for eight back-to-back frames
  (`board_records/ours_back_to_back/video.txt`).
- Images are loaded and read back over Gigabit Ethernet. In the final-build
  runs, the Ethernet link shared a lab network, and some read-back packets were
  lost or reordered. The board-computed signature and cycle count of every
  image were the same in every run.
  - `records_kodak24_run1.jsonl` and `records_imax18_run1.jsonl` hold the first
    pass.
  - `records_retry_run2.jsonl` and `records_retry_run3.jsonl` hold the
    read-backs repeated for the nine images whose first read-back was damaged;
    run 3 used a longer gap between packets.
  - The 1080p read-backs are not used; only their cycle counts are.
- `sim/final_rtl_full_frame/` compares the final RTL with an earlier build whose
  denominator was 40 bits. That build differs in 0.005% of the Kodak24 samples
  and 0.008% of the IMAX samples, all by one level, and its frame takes 21
  cycles more.
- The fixed-point model (`outputs/ours_fixed_point_model/`) differs from the
  final-build output by one 8-bit level in 0.035% of the Kodak24 samples and
  0.066% of the IMAX samples.
  - The model is bit-exact with the RTL for the quantities listed in
    Table S6 of `supplement.pdf`, not for every output sample.
- `reports/*/` cover the complete build: the core plus Ethernet, DDR3, and test
  logic. The paper reports the core alone, taken from `core_hierarchy_route.rpt`.

## Reproducing the quality numbers

```
python3 metrics/evaluate.py                     # CPSNR and SSIM, all designs (numpy, scipy, Pillow)
SCIELAB_DIR=/path/to/scielab1-1-1 octave -q metrics/scielab/scielab_eval.m
```

- The first command prints the per-design means of Table VII and Table VIII.
- The S-CIELAB toolbox of Zhang and Wandell is not redistributed.
  `metrics/scielab/scielab_results.txt` holds the output of the second command
  for the ten board designs.

## Running the fixed-point model

```
mkdir -p run/raw && cp test_vectors/kodak24/*.raw run/raw/
model/build_and_run.sh run                      # writes run/Demosaic_Image/*.png
```

The output equals `outputs/ours_fixed_point_model/kodak24/`. The script needs
gcc with `__int128` support (Linux x86-64 or arm64).

## Notes

- `power_route.rpt` holds Vivado vectorless estimates; power is not reported in the paper, and board power was not measured.
- The ablation variants without narrowing or without the external guide were
  synthesized only, not simulated. Their numbers are resource estimates.
- The third-party baseline MATLAB code is not redistributed. The download list
  and checksums identify the exact versions used.
- In `board_records/ours_back_to_back/video.txt`, the `cmd=V` records cover
  eight back-to-back frames, and `cycles` and `outpix` are totals over those
  frames.
  - The total is 17,179,957 cycles over eight frames.
  - The host script computes the printed cyc/px and MPix/s from the pixel count
    of one frame, so those two printed values do not apply to `cmd=V` records.
- Report headers and records show file names only; build paths and the host name were removed.
- `board_scripts/*.tcl` drive the Vivado hardware manager (programming and JTAG
  readout); they are not build scripts.

## Size, platform, and contact

- Size: about 300 MB uncompressed; most of it is the board output images in `outputs/`.
- Platform: the scripts run on Linux or macOS with Python 3 (numpy, scipy, Pillow),
  GNU Octave for S-CIELAB, and gcc for the fixed-point model. The board scripts
  need a Genesys 2 board and Vivado 2025.1 hardware manager.
- Contact: the corresponding author given in the paper.
