#include "fixed_point.h"

/*
 * Bit-accurate 2-D box (mean/sum) filter using integral images.
 *
 * Input / output are int32_t Q20.12 fixed-point arrays.
 * The filter computes a SUM over the box window (not a mean).
 *
 * h = horizontal radius,  v = vertical radius.
 * Window size = (2h+1) × (2v+1).
 *
 * The cumulative-sum algorithm uses int64_t internally to avoid overflow
 * on large windows, but stores back to int32_t since single-pixel values
 * fit comfortably in 32 bits.
 */
void boxFilter(const int32_t* imSrc, int32_t* imDst,
               int h, int v, int height, int width) {
    /* Temporary cumulative-sum buffer */
    int64_t* imCum = (int64_t*)malloc((size_t)height * (size_t)width * sizeof(int64_t));
    if (!imCum) return;

    /* ── Vertical cumulative sum ─────────────────────────────── */
    for (int j = 0; j < width; ++j) {
        imCum[j] = (int64_t)imSrc[j];
        for (int i = 1; i < height; ++i) {
            imCum[i * width + j] = imCum[(i - 1) * width + j]
                                 + (int64_t)imSrc[i * width + j];
        }
    }

    /* ── Vertical box-filter via difference ──────────────────── */
    for (int i = 0; i < height; ++i) {
        int top = clampi(i - v - 1, 0, height - 1);
        int bot = clampi(i + v,     0, height - 1);
        for (int j = 0; j < width; ++j) {
            int64_t sum = imCum[bot * width + j];
            if (i > v) sum -= imCum[top * width + j];
            imDst[i * width + j] = (int32_t)sum;
        }
    }

    /* ── Horizontal cumulative sum ───────────────────────────── */
    /* Reuse imCum: copy imDst row-wise cumulatives into imCum    */
    for (int i = 0; i < height; ++i) {
        imCum[i * width] = (int64_t)imDst[i * width];
        for (int j = 1; j < width; ++j) {
            imCum[i * width + j] = imCum[i * width + j - 1]
                                 + (int64_t)imDst[i * width + j];
        }
    }

    /* ── Horizontal box-filter via difference ────────────────── */
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            int left  = clampi(j - h - 1, 0, width - 1);
            int right = clampi(j + h,     0, width - 1);
            int64_t sum = imCum[i * width + right];
            if (j > h) sum -= imCum[i * width + left];
            imDst[i * width + j] = (int32_t)sum;
        }
    }

    free(imCum);
}
