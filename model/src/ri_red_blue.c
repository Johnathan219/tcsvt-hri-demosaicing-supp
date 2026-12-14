#include <stdlib.h>
#include "fixed_point.h"
/* Written from official ICIP2013_RI_code red_interpolation.m / demosaick.m:
 * guided upsampling (h = v = 5, eps = 0), residual at measured sites, residual
 * filtered by [1/4 1/2 1/4; 1/2 1 1/2; 1/4 1/2 1/4], added to the tentative. */
void conv2(const int32_t* restrict A, int H, int W,
           const int32_t* restrict K, int Kh, int Kw,
           int32_t* restrict Out);
void guidedFilter(const int32_t* I, const int32_t* p, const int32_t* M,
                  int32_t* q, int h, int v, float eps,
                  int height, int width);
void ri_channel(const int32_t* G, const int32_t* P, const int32_t* mask,
                int32_t* out, int rows, int cols) {
    int size = rows * cols;
    int32_t* tent = malloc((size_t)size * sizeof(int32_t));
    int32_t* rt   = malloc((size_t)size * sizeof(int32_t));
    int32_t* r    = malloc((size_t)size * sizeof(int32_t));
    int32_t H[3][3] = {
        { F2F(0.25f), F2F(0.5f), F2F(0.25f) },
        { F2F(0.5f),  F2F(1.0f), F2F(0.5f)  },
        { F2F(0.25f), F2F(0.5f), F2F(0.25f) }
    };
    guidedFilter(G, P, mask, tent, 5, 5, 0.0f, rows, cols);
    for (int i = 0; i < size; ++i) rt[i] = mask[i] ? (P[i] - tent[i]) : 0;
    conv2(rt, rows, cols, (const int32_t*)H, 3, 3, r);
    for (int i = 0; i < size; ++i) out[i] = r[i] + tent[i];
    free(tent); free(rt); free(r);
}
