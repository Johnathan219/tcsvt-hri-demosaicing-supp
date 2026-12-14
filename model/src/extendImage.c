#include "fixed_point.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define IDX(h, w, W) ((h) * (W) + (w))

/*
 * Bit-accurate image extension: uint8 Bayer -> int32_t Q20.12, with a
 * mirror-reflected border of width n.  Mirrors extendImage() from the float
 * RI_MSG_combine model exactly (same reflection indices), but emits the
 * captured samples already scaled to fixed-point (px * FIXED_SCALE).
 *
 * Border n must be even so Bayer GRBG parity is preserved between original
 * (i,j) and extended (i+n, j+n).
 */
void extendImage(const uint8_t *restrict im, int height, int width, int n,
                 int32_t *restrict out_im3) {
    int out_width = width + 2 * n;

    if ((size_t)n > (size_t)width || (size_t)n > (size_t)height) {
        fprintf(stderr,
                "extendImage: border %d exceeds image dimensions %dx%d\n",
                n, height, width);
        return;
    }

    /* Central region: uint8 -> Q12 */
    for (int h = 0; h < height; ++h) {
        const uint8_t *src = &im[IDX(h, 0, width)];
        int32_t *dst       = &out_im3[IDX(h + n, n, out_width)];
        for (int j = 0; j < width; ++j) {
            dst[j] = (int32_t)src[j] * FIXED_SCALE;
        }
    }

    /* Reflect left / right borders */
    for (int h = 0; h < height; ++h) {
        int32_t *row = &out_im3[IDX(h + n, 0, out_width)];
        for (int i = 0; i < n; ++i) {
            row[n - i - 1]     = row[n + i];
            row[n + width + i] = row[n + width - i - 2];
        }
    }

    /* Reflect top / bottom borders */
    for (int i = 0; i < n; ++i) {
        const int32_t *src_top = &out_im3[IDX(n + i, 0, out_width)];
        const int32_t *src_bot = &out_im3[IDX(height + n - i - 2, 0, out_width)];
        int32_t *dst_top       = &out_im3[IDX(n - i - 1, 0, out_width)];
        int32_t *dst_bot       = &out_im3[IDX(height + n + i, 0, out_width)];
        memcpy(dst_top, src_top, (size_t)out_width * sizeof(int32_t));
        memcpy(dst_bot, src_bot, (size_t)out_width * sizeof(int32_t));
    }
}
