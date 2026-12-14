/*
 * inter_red_blue.c — Bit-accurate fixed-point MSG red/blue interpolation.
 *
 * Port of the float RI_MSG_combine/Src/inter_red_blue.c to Q20.12.
 *
 * All pixel/colour-difference data is int32_t Q12.  The directional weights
 * vv/hh arrive as int64_t Q12 (cube in compute_vh_weights overflows int32).
 * The only non-trivial arithmetic is the ratio vv/(vv+hh) and hh/(vv+hh),
 * done with a 64-bit fixed-point divide that yields a Q12 result in [0,S].
 *
 * Constant weights (compile-time):
 *   Ax=10, Bx=1, Xx=4*Ax-8*Bx=32
 *   fine_R  = Ax/Xx = 0.3125      coarse_R = Bx/Xx = 0.03125
 *   fine_B  = 1.25/4.0 = 0.3125   coarse_B = 0.25/8.0 = 0.03125
 */
#include "fixed_point.h"

/* vv,hh are Q12 in int64.  Return (a/b) as Q12 int32, rounded, in [0,S].
 * a,b >= 0 and a <= b here (each weight <= their sum), so result <= S. */
static inline int32_t fixed_div64_q12(int64_t a_q12, int64_t b_q12) {
    if (b_q12 == 0) return 0;
    /* (a << 12) / b  → Q12.  a_q12 <= ~1.5e14, <<12 stays < 2^63. */
    return (int32_t)(((a_q12 << FIXED_FRAC_BITS) + (b_q12 >> 1)) / b_q12);
}

void inter_red_blue(int M, int N,
                    int32_t* restrict R,
                    const int32_t* restrict G,
                    int32_t* restrict B,
                    const int64_t* restrict vv,
                    const int64_t* restrict hh) {

    /* Constant weights as Q12 (exact: 0.3125*4096=1280, 0.03125*4096=128). */
    const int32_t FINE_R   = F2F(10.0f / 32.0f);   /* 1280 */
    const int32_t COARSE_R = F2F(1.0f  / 32.0f);   /*  128 */
    const int32_t FINE_B   = F2F(1.25f / 4.0f);    /* 1280 */
    const int32_t COARSE_B = F2F(0.25f / 8.0f);    /*  128 */

    /* ── Pass 1: R at blue-row/blue-col centres (G-R difference plane) ── */
    for (int i = 3; i < M - 4; i += 2) {
        int row_i3  = i * N;
        int row_im1 = row_i3 - N;
        int row_ip1 = row_i3 + N;
        int row_im3 = row_i3 - 3 * N;
        int row_ip3 = row_i3 + 3 * N;

        for (int j = 3; j < N - 4; j += 2) {
            int center3 = row_i3 + j + 1;

            int32_t d_im1_j   = G[row_im1 + j]     - R[row_im1 + j];
            int32_t d_im1_jp2 = G[row_im1 + j + 2] - R[row_im1 + j + 2];
            int32_t d_ip1_j   = G[row_ip1 + j]     - R[row_ip1 + j];
            int32_t d_ip1_jp2 = G[row_ip1 + j + 2] - R[row_ip1 + j + 2];
            int64_t fine_sum  = (int64_t)d_im1_j + d_im1_jp2 + d_ip1_j + d_ip1_jp2;
            int32_t fine = (int32_t)((fine_sum * FINE_R + FIXED_HALF) >> FIXED_FRAC_BITS);

            int32_t d_im3_j   = G[row_im3 + j]     - R[row_im3 + j];
            int32_t d_im1_jm2 = G[row_im1 + j - 2] - R[row_im1 + j - 2];
            int32_t d_im3_jp2 = G[row_im3 + j + 2] - R[row_im3 + j + 2];
            int32_t d_im1_jp4 = G[row_im1 + j + 4] - R[row_im1 + j + 4];
            int32_t d_ip3_j   = G[row_ip3 + j]     - R[row_ip3 + j];
            int32_t d_ip1_jm2 = G[row_ip1 + j - 2] - R[row_ip1 + j - 2];
            int32_t d_ip3_jp2 = G[row_ip3 + j + 2] - R[row_ip3 + j + 2];
            int32_t d_ip1_jp4 = G[row_ip1 + j + 4] - R[row_ip1 + j + 4];
            int64_t coarse_sum = (int64_t)d_im3_j + d_im1_jm2 + d_im3_jp2 + d_im1_jp4
                               + d_ip3_j + d_ip1_jm2 + d_ip3_jp2 + d_ip1_jp4;
            int32_t coarse = (int32_t)((coarse_sum * COARSE_R + FIXED_HALF) >> FIXED_FRAC_BITS);

            R[center3] = G[center3] - fine + coarse;
        }
    }

    /* ── Pass 2: B at red-row/red-col centres (G-B difference plane) ── */
    for (int i = 3; i < M - 4; i += 2) {
        int center_row3 = (i + 1) * N;
        int row_m1 = center_row3 - N;
        int row_p1 = center_row3 + N;
        int row_m3 = center_row3 - 3 * N;
        int row_p3 = center_row3 + 3 * N;
        for (int j = 3; j < N - 4; j += 2) {
            int center3 = center_row3 + j;

            int32_t d_m1_jm1 = G[row_m1 + j - 1] - B[row_m1 + j - 1];
            int32_t d_m1_jp1 = G[row_m1 + j + 1] - B[row_m1 + j + 1];
            int32_t d_p1_jm1 = G[row_p1 + j - 1] - B[row_p1 + j - 1];
            int32_t d_p1_jp1 = G[row_p1 + j + 1] - B[row_p1 + j + 1];
            int64_t fine_sum = (int64_t)d_m1_jm1 + d_m1_jp1 + d_p1_jm1 + d_p1_jp1;
            int32_t fine = (int32_t)((fine_sum * FINE_B + FIXED_HALF) >> FIXED_FRAC_BITS);

            int32_t c_m3_jm1 = G[row_m3 + j - 1] - B[row_m3 + j - 1];
            int32_t c_m1_jm3 = G[row_m1 + j - 3] - B[row_m1 + j - 3];
            int32_t c_m3_jp1 = G[row_m3 + j + 1] - B[row_m3 + j + 1];
            int32_t c_m1_jp3 = G[row_m1 + j + 3] - B[row_m1 + j + 3];
            int32_t c_p3_jm1 = G[row_p3 + j - 1] - B[row_p3 + j - 1];
            int32_t c_p1_jm3 = G[row_p1 + j - 3] - B[row_p1 + j - 3];
            int32_t c_p3_jp1 = G[row_p3 + j + 1] - B[row_p3 + j + 1];
            int32_t c_p1_jp3 = G[row_p1 + j + 3] - B[row_p1 + j + 3];
            int64_t coarse_sum = (int64_t)c_m3_jm1 + c_m1_jm3 + c_m3_jp1 + c_m1_jp3
                               + c_p3_jm1 + c_p1_jm3 + c_p3_jp1 + c_p1_jp3;
            int32_t coarse = (int32_t)((coarse_sum * COARSE_B + FIXED_HALF) >> FIXED_FRAC_BITS);

            B[center3] = G[center3] - fine + coarse;
        }
    }

    /* ── Pass 3: R and B at green centres, directionally weighted ── */
    for (int i = 5; i < M - 6; i += 2) {
        int row_i3    = i * N;
        int row_im13  = row_i3 - N;
        int row_ip1_3 = row_i3 + N;
        int row_ip2_3 = row_i3 + 2 * N;
        int row_i_map = i * N;
        int row_ip1_map = row_i_map + N;

        for (int j = 5; j < N - 6; j += 2) {
            int g3   = row_i3 + j;
            int g2_3 = row_ip1_3 + j + 1;

            int idx = row_i_map + j;
            int64_t s = vv[idx] + hh[idx];
            int32_t vvhhvv = fixed_div64_q12(vv[idx], s);   /* vv/(vv+hh)  Q12 */
            int32_t hhvvhh = fixed_div64_q12(hh[idx], s);   /* hh/(vv+hh)  Q12 */

            int32_t d_i_jm1_b = G[row_i3    + j - 1] - B[row_i3    + j - 1];
            int32_t d_i_jp1_b = G[row_i3    + j + 1] - B[row_i3    + j + 1];
            int32_t d_im1_j_b = G[row_im13  + j]     - B[row_im13  + j];
            int32_t d_ip1_j_b = G[row_ip1_3 + j]     - B[row_ip1_3 + j];
            int64_t b_diff = (int64_t)((int64_t)(d_i_jm1_b + d_i_jp1_b) * vvhhvv
                                     + (int64_t)(d_im1_j_b + d_ip1_j_b) * hhvvhh);
            b_diff = (b_diff + FIXED_HALF) >> FIXED_FRAC_BITS;       /* Q12 */
            B[g3] = G[g3] - (int32_t)(b_diff / 2);

            int32_t d_i_jm1_r = G[row_i3    + j - 1] - R[row_i3    + j - 1];
            int32_t d_i_jp1_r = G[row_i3    + j + 1] - R[row_i3    + j + 1];
            int32_t d_im1_j_r = G[row_im13  + j]     - R[row_im13  + j];
            int32_t d_ip1_j_r = G[row_ip1_3 + j]     - R[row_ip1_3 + j];
            int64_t r_diff = (int64_t)((int64_t)(d_i_jm1_r + d_i_jp1_r) * vvhhvv
                                     + (int64_t)(d_im1_j_r + d_ip1_j_r) * hhvvhh);
            r_diff = (r_diff + FIXED_HALF) >> FIXED_FRAC_BITS;
            R[g3] = G[g3] - (int32_t)(r_diff / 2);

            idx = row_ip1_map + j + 1;
            s = vv[idx] + hh[idx];
            vvhhvv = fixed_div64_q12(vv[idx], s);
            hhvvhh = fixed_div64_q12(hh[idx], s);

            int32_t d_i_jp1_b2   = G[row_i3    + j + 1] - B[row_i3    + j + 1];
            int32_t d_ip2_jp1_b2 = G[row_ip2_3 + j + 1] - B[row_ip2_3 + j + 1];
            int32_t d_ip1_j_b2   = G[row_ip1_3 + j]     - B[row_ip1_3 + j];
            int32_t d_ip1_jp2_b2 = G[row_ip1_3 + j + 2] - B[row_ip1_3 + j + 2];
            int64_t b2_diff = (int64_t)((int64_t)(d_i_jp1_b2 + d_ip2_jp1_b2) * hhvvhh
                                      + (int64_t)(d_ip1_j_b2 + d_ip1_jp2_b2) * vvhhvv);
            b2_diff = (b2_diff + FIXED_HALF) >> FIXED_FRAC_BITS;
            B[g2_3] = G[g2_3] - (int32_t)(b2_diff / 2);

            int32_t d_i_jp1_r2   = G[row_i3    + j + 1] - R[row_i3    + j + 1];
            int32_t d_ip2_jp1_r2 = G[row_ip2_3 + j + 1] - R[row_ip2_3 + j + 1];
            int32_t d_ip1_j_r2   = G[row_ip1_3 + j]     - R[row_ip1_3 + j];
            int32_t d_ip1_jp2_r2 = G[row_ip1_3 + j + 2] - R[row_ip1_3 + j + 2];
            int64_t r2_diff = (int64_t)((int64_t)(d_i_jp1_r2 + d_ip2_jp1_r2) * hhvvhh
                                      + (int64_t)(d_ip1_j_r2 + d_ip1_jp2_r2) * vvhhvv);
            r2_diff = (r2_diff + FIXED_HALF) >> FIXED_FRAC_BITS;
            R[g2_3] = G[g2_3] - (int32_t)(r2_diff / 2);
        }
    }
}
