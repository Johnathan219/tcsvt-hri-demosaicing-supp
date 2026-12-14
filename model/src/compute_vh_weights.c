#include "fixed_point.h"

/*
 * Bit-accurate fixed-point port of compute_vh_weights.
 *
 * The float model computes, for a (2*half+1) x (2*half+1) window:
 *      S  = sum_{di,dj} dist(di,dj) * map[i+di][j+dj]
 *      out = S^3 + 0.01
 * where dist = sqrt(di^2 + dj^2).
 *
 * window_size is fixed at 3 (half_window = 1), so the distance kernel has
 * only THREE distinct values and is a compile-time constant:
 *      dist(0,0)            = 0
 *      dist(0,1)=dist(1,0)  = 1
 *      dist(1,1)            = sqrt(2) = 1.41421356...
 * No runtime sqrt is needed (this is the key hardware simplification).
 *
 * Dynamic range note (this is what sizes the RTL datapath):
 *   vmap/hmap are Q12 gradient magnitudes, real value up to ~255.
 *   S (3x3 distance-weighted sum) real value up to ~ (4*1 + 4*1.414)*255
 *   ~= 2400, and S^3 ~= 1.4e10. In Q12 that is ~5.6e13, which overflows
 *   int32 — so vv/hh MUST be int64 Q12. The cube is computed in int64.
 */

/* Q12 distance kernel for the 3x3 window, indexed by (di+1, dj+1). */
#define D0   FIXED_ZERO                 /* dist 0           -> 0      */
#define D1   FIXED_ONE                  /* dist 1           -> 4096   */
#define DR2  F2F(1.41421356237f)        /* dist sqrt(2)     -> 5793   */

void compute_vh_weights(int M, int N, int window_size,
                        const int32_t* restrict vmap,
                        const int32_t* restrict hmap,
                        int64_t* restrict vv,
                        int64_t* restrict hh) {
    int half_window = window_size / 2;   /* = 1 for window_size = 3 */

    /* Flattened 3x3 distance kernel (Q12). Built so a generic window still
     * works, but the constants above cover the window_size == 3 case. */
    static const int32_t dist3[3][3] = {
        { DR2, D1, DR2 },
        { D1,  D0, D1  },
        { DR2, D1, DR2 },
    };

    const int64_t cst = (int64_t)F2F(0.01f);  /* +0.01 in Q12 */

    for (int i = half_window; i < M - half_window - 1; ++i) {
        int row_i = i * N;
        for (int j = half_window; j < N - half_window - 1; ++j) {
            int idx = row_i + j;

            /* Distance-weighted sums in Q24 (Q12 map * Q12 dist). */
            int64_t accV = 0;
            int64_t accH = 0;
            for (int di = -half_window; di <= half_window; ++di) {
                int row_off = (i + di) * N;
                for (int dj = -half_window; dj <= half_window; ++dj) {
                    int32_t d = dist3[di + 1][dj + 1];
                    if (d == 0) continue;          /* center contributes 0 */
                    accV += (int64_t)vmap[row_off + j + dj] * (int64_t)d;
                    accH += (int64_t)hmap[row_off + j + dj] * (int64_t)d;
                }
            }
            /* Q24 -> Q12 (round). These sums are non-negative. */
            int64_t sV = (accV + FIXED_HALF) >> FIXED_FRAC_BITS;
            int64_t sH = (accH + FIXED_HALF) >> FIXED_FRAC_BITS;

            /* cube: (Q12)^3 -> Q36, shift back to Q12 in two stages to keep
             * the intermediate inside int64. sV up to ~1e7 (Q12), sV*sV up
             * to ~1e14 (Q24) — fits int64; >>12 -> Q12; *sV -> Q24; >>12. */
            int64_t sqV = (sV * sV + FIXED_HALF) >> FIXED_FRAC_BITS;   /* Q12 */
            int64_t cubeV = (sqV * sV + FIXED_HALF) >> FIXED_FRAC_BITS; /* Q12 */
            int64_t sqH = (sH * sH + FIXED_HALF) >> FIXED_FRAC_BITS;
            int64_t cubeH = (sqH * sH + FIXED_HALF) >> FIXED_FRAC_BITS;

            vv[idx] = cubeV + cst;
            hh[idx] = cubeH + cst;
        }
    }
}
