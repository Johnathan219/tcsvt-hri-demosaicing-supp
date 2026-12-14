#include "fixed_point.h"

/*
 * Bit-accurate 2-D convolution (MATLAB-style: kernel is flipped).
 *
 * All arrays are int32_t Q20.12 fixed-point.
 * Accumulation uses int64_t to avoid overflow, then rounded back to int32_t.
 *
 * Kernel values must already be in fixed-point (e.g. 0.5 → F2F(0.5f) = 2048).
 */
void conv2(const int32_t* restrict A, int H, int W,
           const int32_t* restrict K, int Kh, int Kw,
           int32_t* restrict Out) {
    int pad_h = Kh / 2;
    int pad_w = Kw / 2;
    int padded_H = H + 2 * pad_h;
    int padded_W = W + 2 * pad_w;

    /* Allocate and zero-pad A */
    int32_t* Apad = (int32_t*)calloc((size_t)padded_H * (size_t)padded_W,
                                     sizeof(int32_t));
    for (int i = 0; i < H; ++i) {
        memcpy(&Apad[(i + pad_h) * padded_W + pad_w],
               &A[i * W],
               (size_t)W * sizeof(int32_t));
    }

    /* Flip kernel (MATLAB-style convolution) */
    int32_t* Kflip = (int32_t*)malloc((size_t)Kh * (size_t)Kw * sizeof(int32_t));
    for (int i = 0; i < Kh; ++i) {
        for (int j = 0; j < Kw; ++j) {
            Kflip[i * Kw + j] = K[(Kh - 1 - i) * Kw + (Kw - 1 - j)];
        }
    }

    /* Direct convolution with int64_t accumulator */
    for (int i = 0; i < H; ++i) {
        for (int j = 0; j < W; ++j) {
            int64_t sum = 0;
            int Ksz = Kh * Kw;
            for (int k = 0; k < Ksz; ++k) {
                int ki = k / Kw;
                int kj = k % Kw;
                sum += (int64_t)Apad[(i + ki) * padded_W + (j + kj)]
                     * (int64_t)Kflip[k];
            }
            /* Round and shift back: kernel values are S-scaled,
             * so sum is S²-scaled; >> FRAC_BITS leaves S-scaled. */
            Out[i * W + j] = (int32_t)((sum + (int64_t)FIXED_HALF) >> FIXED_FRAC_BITS);
        }
    }

    free(Apad);
    free(Kflip);
}
