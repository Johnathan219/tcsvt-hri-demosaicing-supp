#include "fixed_point.h"

/*
 * Bit-accurate fixed-point port of compute_vhmap.
 *
 * Directional gradient maps (MSG) computed on the raw extended green/Bayer
 * buffer.  Float reference used the 2-tap form:
 *
 *   v = wv1*(g[i-1,j] - g[i+1,j]) + wv2*(g[i+2,j] - g[i-2,j])
 *   h = wh1*(g[i,j-1] - g[i,j+1]) + wh2*(g[i,j+2] - g[i,j-2])
 *   vmap = |v|,  hmap = |h|
 *
 * Weights:  wh1 = wv1 = 1/2,  wh2 = wv2 = 1/3.5
 *
 * All values are Q20.12.  g[] differences are Q12; multiplying by the Q12
 * weight constants gives Q24, accumulated in int64, then rounded back to Q12.
 * A single pixel difference is at most ±255·4096 ≈ ±1.04e6; the weighted
 * Q24 accumulator stays well within int64.
 */

/* Q12 weight constants (compile-time, no runtime float). */
#define WH1  F2F(1.0f / 2.0f)    /* 2048 */
#define WH2  F2F(1.0f / 3.5f)    /* 1170 */
#define WV1  WH1
#define WV2  WH2

void compute_vhmap(int M, int N, const int32_t* restrict g,
                   int32_t* restrict vmap, int32_t* restrict hmap) {
    /* Border region is outside the final crop; keep it deterministic. */
    for (int i = 0; i < M * N; ++i) { vmap[i] = 0; hmap[i] = 0; }

    for (int i = 7; i < M - 8; ++i) {
        int row_im2 = (i - 2) * N;
        int row_im1 = (i - 1) * N;
        int row_i   =  i      * N;
        int row_ip1 = (i + 1) * N;
        int row_ip2 = (i + 2) * N;

        for (int j = 7; j < N - 8; ++j) {
            /* Vertical gradient: Q12 diffs × Q12 weights → Q24 accumulator. */
            int64_t v_q24 =
                  (int64_t)WV1 * (int64_t)(g[row_im1 + j] - g[row_ip1 + j])
                + (int64_t)WV2 * (int64_t)(g[row_ip2 + j] - g[row_im2 + j]);
            int32_t v = (int32_t)((v_q24 + (int64_t)FIXED_HALF) >> FIXED_FRAC_BITS);
            vmap[row_i + j] = (v < 0) ? -v : v;

            /* Horizontal gradient. */
            int64_t h_q24 =
                  (int64_t)WH1 * (int64_t)(g[row_i + j - 1] - g[row_i + j + 1])
                + (int64_t)WH2 * (int64_t)(g[row_i + j + 2] - g[row_i + j - 2]);
            int32_t h = (int32_t)((h_q24 + (int64_t)FIXED_HALF) >> FIXED_FRAC_BITS);
            hmap[row_i + j] = (h < 0) ? -h : h;
        }
    }
}
