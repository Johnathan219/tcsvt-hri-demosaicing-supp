#include "fixed_point.h"

/*
 * Bit-accurate extractBayerChannels for the extended-buffer combine pipeline.
 *
 * Input is the border-extended Q20.12 buffer from extendImage(), so rows/cols
 * are the EXTENDED dimensions and parity is taken from extended coordinates
 * (border = 10 is even, so extended parity == original parity for interior
 * pixels). This matches the float RI_MSG_combine extractBayerChannels, which
 * also labels the mirrored border by raw parity.
 *
 * Bayer pattern GRBG:
 *   even row, even col -> G (Gr)
 *   even row, odd  col -> R
 *   odd  row, even col -> B
 *   odd  row, odd  col -> G (Gb)
 *
 * Masks are 0 or FIXED_SCALE.
 */
void extractBayerChannels(
    const int32_t* bayer,   /* Input: extended Q12 Bayer buffer (GRBG) */
    int32_t* R, int32_t* G, int32_t* B,
    int32_t* mask_R, int32_t* mask_G, int32_t* mask_B,
    int32_t* mask_Gr, int32_t* mask_Gb,
    int rows,               /* extended height */
    int cols                /* extended width  */
) {
    const int32_t s = FIXED_SCALE;
    const int32_t z = FIXED_ZERO;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            int idx = i * cols + j;
            int32_t px = bayer[idx];

            if ((i & 1) == 0) {              /* Green / Red row */
                if ((j & 1) == 0) {          /* Gr */
                    G[idx] = px;  R[idx] = z;  B[idx] = z;
                    mask_G[idx] = s; mask_Gr[idx] = s; mask_Gb[idx] = z;
                    mask_R[idx] = z; mask_B[idx] = z;
                } else {                     /* R */
                    R[idx] = px;  G[idx] = z;  B[idx] = z;
                    mask_G[idx] = z; mask_Gr[idx] = z; mask_Gb[idx] = z;
                    mask_R[idx] = s; mask_B[idx] = z;
                }
            } else {                         /* Blue / Green row */
                if ((j & 1) == 0) {          /* B */
                    B[idx] = px;  R[idx] = z;  G[idx] = z;
                    mask_G[idx] = z; mask_Gr[idx] = z; mask_Gb[idx] = z;
                    mask_R[idx] = z; mask_B[idx] = s;
                } else {                     /* Gb */
                    G[idx] = px;  R[idx] = z;  B[idx] = z;
                    mask_G[idx] = s; mask_Gr[idx] = z; mask_Gb[idx] = s;
                    mask_R[idx] = z; mask_B[idx] = z;
                }
            }
        }
    }
}
