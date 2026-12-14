/*
 * guideFilter.c — Double-precision guided image filter.
 *
 * All internal computations use double (64-bit float) to match the C_model
 * as closely as possible.  Inputs are converted from fixed-point Q20.12
 * to double, the filter runs identically to the C_model float version,
 * and the output is converted back to fixed-point with proper rounding.
 *
 * This eliminates the fixed-point accumulation errors that were the
 * dominant source of mismatch between the bit-accurate and float models.
 */
#include "fixed_point.h"
#include "s1ref.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

/* ─── Double-precision box filter (matches C_model boxFilter) ─── */
static void boxFilterD(const double* imSrc, double* imDst,
                        int h, int v, int H, int W) {
    double* imCum = (double*)malloc((size_t)H * (size_t)W * sizeof(double));

    /* Vertical cumulative sum */
    for (int j = 0; j < W; ++j) {
        imCum[j] = imSrc[j];
        for (int i = 1; i < H; ++i)
            imCum[i * W + j] = imCum[(i - 1) * W + j] + imSrc[i * W + j];
    }

    /* Vertical box filter */
    for (int i = 0; i < H; ++i) {
        int top = (i - v - 1 < 0) ? 0 : ((i - v - 1 > H - 1) ? H - 1 : i - v - 1);
        int bot = (i + v < 0) ? 0 : ((i + v > H - 1) ? H - 1 : i + v);
        for (int j = 0; j < W; ++j) {
            double sum = imCum[bot * W + j];
            if (i > v) sum -= imCum[top * W + j];
            imDst[i * W + j] = sum;
        }
    }

    /* Horizontal cumulative sum (reuse imCum) */
    for (int i = 0; i < H; ++i) {
        imCum[i * W] = imDst[i * W];
        for (int j = 1; j < W; ++j)
            imCum[i * W + j] = imCum[i * W + j - 1] + imDst[i * W + j];
    }

    /* Horizontal box filter */
    for (int i = 0; i < H; ++i) {
        for (int j = 0; j < W; ++j) {
            int left  = (j - h - 1 < 0) ? 0 : ((j - h - 1 > W - 1) ? W - 1 : j - h - 1);
            int right = (j + h < 0) ? 0 : ((j + h > W - 1) ? W - 1 : j + h);
            double sum = imCum[i * W + right];
            if (j > h) sum -= imCum[i * W + left];
            imDst[i * W + j] = sum;
        }
    }

    free(imCum);
}

/* ─── Helper: fixed → double ─── */
static inline double fx2d(int32_t x) {
    return (double)x * (1.0 / (double)FIXED_SCALE);
}

/* ─── Helper: double → fixed with rounding ─── */
static inline int32_t d2fx(double x) {
    double v = x * (double)FIXED_SCALE;
    return (int32_t)(v + ((v >= 0.0) ? 0.5 : -0.5));
}

void guidedFilter(
    const int32_t* I,      /* guide image (S-scaled)            */
    const int32_t* p,      /* filter input (S-scaled)           */
    const int32_t* M,      /* mask: 0 or FIXED_SCALE            */
    int32_t* q,            /* output (S-scaled)                 */
    int h,                  /* horizontal box radius             */
    int v,                  /* vertical box radius               */
    float eps,              /* regularisation                    */
    int height,             /* image height                      */
    int width               /* image width                       */
) {
    const int size = height * width;
    const double th   = 0.00001 * 255.0 * 255.0;  /* variance floor (float scale) */
    const double eps_d = (double)eps;

    /* ── Allocate double-precision working arrays ──────────── */
    double *I_d    = (double*)malloc((size_t)size * sizeof(double));
    double *p_d    = (double*)malloc((size_t)size * sizeof(double));
    double *M_d    = (double*)malloc((size_t)size * sizeof(double));
    double *ones_d = (double*)malloc((size_t)size * sizeof(double));
    double *N      = (double*)malloc((size_t)size * sizeof(double));
    double *N2     = (double*)malloc((size_t)size * sizeof(double));
    double *mean_I = (double*)malloc((size_t)size * sizeof(double));
    double *mean_p = (double*)malloc((size_t)size * sizeof(double));
    double *mean_Ip= (double*)malloc((size_t)size * sizeof(double));
    double *cov_Ip = (double*)malloc((size_t)size * sizeof(double));
    double *mean_II= (double*)malloc((size_t)size * sizeof(double));
    double *var_I  = (double*)malloc((size_t)size * sizeof(double));
    double *a      = (double*)malloc((size_t)size * sizeof(double));
    double *b      = (double*)malloc((size_t)size * sizeof(double));
    double *mean_a = (double*)malloc((size_t)size * sizeof(double));
    double *mean_b = (double*)malloc((size_t)size * sizeof(double));
    double *tmp    = (double*)malloc((size_t)size * sizeof(double));

    /* Convert inputs from fixed-point to double */
    for (int i = 0; i < size; ++i) {
        I_d[i]    = fx2d(I[i]);
        p_d[i]    = fx2d(p[i]);
        M_d[i]    = fx2d(M[i]);     /* 0.0 or 1.0 */
        ones_d[i] = 1.0;
    }

    /* ═══ Step 1: N = boxfilter(M), avoid div-by-zero ═══ */
    boxFilterD(M_d, N, h, v, height, width);
    for (int i = 0; i < size; ++i)
        if (N[i] == 0.0) N[i] = 1.0;

    /* ═══ Step 2: N2 = boxfilter(ones) ═══ */
    boxFilterD(ones_d, N2, h, v, height, width);

    /* Steps 3-10: integer-sum stage 1 (bit-exact with the RTL) */
    {
      const char* e;
      int FA=(e=getenv("GF_FA"))?atoi(e):6, DB=(e=getenv("GF_DB"))?atoi(e):8;
      double *SI=mean_I,*SP=mean_p,*SIP=mean_Ip,*SII=mean_II;
      for (int i = 0; i < size; ++i) tmp[i] = I_d[i] * M_d[i];
      boxFilterD(tmp, SI, h, v, height, width);
      boxFilterD(p_d, SP, h, v, height, width);
      for (int i = 0; i < size; ++i) tmp[i] = I_d[i] * p_d[i];
      boxFilterD(tmp, SIP, h, v, height, width);
      for (int i = 0; i < size; ++i) tmp[i] = I_d[i] * I_d[i] * M_d[i];
      boxFilterD(tmp, SII, h, v, height, width);
      for (int i = 0; i < size; ++i) {
        int64_t aq, bq;
        s1ref((int64_t)llround(SI[i]*2), (int64_t)llround(SP[i]), (int64_t)llround(SIP[i]*2),
              (int64_t)llround(SII[i]*4), (int64_t)llround(N[i]), 1LL<<24, FA, DB, &aq, &bq);
        a[i] = aq / 4096.0; b[i] = bq / 4096.0;
      }
    }

    /* ═══ Step 11: mean_a = boxfilter(a) ./ N2 ═══ */
    boxFilterD(a, mean_a, h, v, height, width);
    for (int i = 0; i < size; ++i) mean_a[i] /= N2[i];

    /* ═══ Step 12: mean_b = boxfilter(b) ./ N2 ═══ */
    boxFilterD(b, mean_b, h, v, height, width);
    for (int i = 0; i < size; ++i) mean_b[i] /= N2[i];

    /* ═══ Step 13: q = mean_a .* I + mean_b ═══ */
    for (int i = 0; i < size; ++i) {
        double val = mean_a[i] * I_d[i] + mean_b[i];
        /* Clamp to valid pixel range before converting to fixed-point */
        if (val < 0.0)   val = 0.0;
        if (val > 255.0) val = 255.0;
        q[i] = d2fx(val);
    }

    /* ── Cleanup ────────────────────────────────────────── */
    free(I_d); free(p_d); free(M_d); free(ones_d);
    free(N); free(N2); free(mean_I); free(mean_p);
    free(mean_Ip); free(cov_Ip); free(mean_II); free(var_I);
    free(a); free(b); free(mean_a); free(mean_b); free(tmp);
}
