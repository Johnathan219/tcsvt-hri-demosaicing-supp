#!/usr/bin/env python3
"""CPSNR and SSIM of the packaged output images against the ground truth.

usage: python3 metrics/evaluate.py [design ...]      (default: all designs in outputs/)
Reads  outputs/<design>/{kodak24,imax18}/*.png and ground_truth/{kodak24,imax18}/*.png.
Writes metrics/<design>/quality_{kodak24,imax18}.json (per image) and prints the means.

Convention (as in the paper):
  - 8-pixel border cropped on all sides
  - CPSNR = 20 log10(255 / sqrt(mean squared error over all pixels and the three channels))
  - SSIM  = mean over R, G, B of Gaussian-window SSIM (sigma 1.5, K1 0.01, K2 0.03)
Requires numpy, scipy, Pillow.
"""
import json, sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

ROOT = Path(__file__).resolve().parent.parent
CROP = 8

def load(p):
    return np.asarray(Image.open(p).convert("RGB")).astype(np.float64)

def ssim_channel(x, y):
    f = lambda a: gaussian_filter(a, 1.5, truncate=3.5, mode="reflect")
    mx, my = f(x), f(y)
    sxx, syy, sxy = f(x*x) - mx*mx, f(y*y) - my*my, f(x*y) - mx*my
    c1, c2 = (0.01*255)**2, (0.03*255)**2
    s = ((2*mx*my + c1)*(2*sxy + c2)) / ((mx*mx + my*my + c1)*(sxx + syy + c2))
    return s[CROP:-CROP, CROP:-CROP].mean()

def cpsnr(g, o):
    e = g[CROP:-CROP, CROP:-CROP] - o[CROP:-CROP, CROP:-CROP]
    return 20*np.log10(255/np.sqrt(np.mean(e**2)))

def main():
    designs = sys.argv[1:] or sorted(p.name for p in (ROOT/"outputs").iterdir() if p.is_dir())
    for d in designs:
        line = f"{d:14s}"
        for ds in ("kodak24", "imax18"):
            rows = []
            for gp in sorted((ROOT/"ground_truth"/ds).glob("*.png")):
                g, o = load(gp), load(ROOT/"outputs"/d/ds/gp.name)
                rows.append(dict(image=gp.stem, cpsnr=float(cpsnr(g, o)),
                                 ssim=float(np.mean([ssim_channel(g[..., k], o[..., k]) for k in range(3)]))))
            out = dict(design=d, dataset=ds, crop=CROP,
                       mean_cpsnr=float(np.mean([r["cpsnr"] for r in rows])),
                       mean_ssim=float(np.mean([r["ssim"] for r in rows])), images=rows)
            (ROOT/"metrics"/d).mkdir(parents=True, exist_ok=True)
            (ROOT/"metrics"/d/f"quality_{ds}.json").write_text(json.dumps(out, indent=1))
            line += f"  {ds}: CPSNR {out['mean_cpsnr']:.2f}  SSIM {out['mean_ssim']:.4f}"
        print(line)

if __name__ == "__main__":
    main()
