/*
 * fixed_point.h — Bit-accurate fixed-point arithmetic for demosaic pipeline.
 *
 * All pixel values are stored as Q20.12 fixed-point (12 fractional bits).
 *   scale  = 1 << 12 = 4096
 *   range  = [-524288, 524287] in int32_t (covers 0..255·4096 = 0..1044480)
 *
 * Accumulators (convolution sums, box-filter cumulatives) use int64_t
 * to avoid overflow with large kernels / wide windows.
 */

#ifndef FIXED_POINT_H
#define FIXED_POINT_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ─── Fixed-point constants ───────────────────────────────────────── */

#define FIXED_FRAC_BITS   12
#define FIXED_SCALE       (1 << FIXED_FRAC_BITS)       /* 4096       */
#define FIXED_HALF        (FIXED_SCALE >> 1)            /* 2048       */
#define FIXED_SCALE_SQ    (FIXED_SCALE * FIXED_SCALE)   /* 16777216   */
#define FIXED_ONE         FIXED_SCALE
#define FIXED_ZERO        0

/* Convert a compile-time float literal to fixed-point.
 * Example:  F2F(0.299f) → 1225
 *           F2F(0.5f)   → 2048
 * NOTE: only for compile-time constants — the conversion happens in the
 * compiler, NOT at runtime (no floating-point emitted). */
#define F2F(x)  ((int32_t)((x) * (float)FIXED_SCALE + 0.5f))

/* ─── Inline helpers (always inlined → zero call overhead) ──────── */

/* Multiply two fixed-point values → fixed-point, with rounding. */
static inline int32_t fixed_mul(int32_t a, int32_t b) {
    return (int32_t)(((int64_t)a * (int64_t)b + (int64_t)FIXED_HALF) >> FIXED_FRAC_BITS);
}

/* Multiply two fixed-point values → int64_t intermediate (no rounding shift).
 * Caller is responsible for the final shift. */
static inline int64_t fixed_mul64(int32_t a, int32_t b) {
    return (int64_t)a * (int64_t)b;
}

/* Divide numerator (S-scaled) by denominator (S-scaled), yielding S-scaled.
 * Equivalent to:  (a / b)  in float,  where both are at the same scale. */
static inline int32_t fixed_div(int32_t a, int32_t b) {
    if (b == 0) return 0;
    return (int32_t)((((int64_t)a << FIXED_FRAC_BITS) + ((int64_t)b >> 1)) / (int64_t)b);
}

/* Divide numerator (S²-scaled) by denominator (S-scaled), yielding S-scaled.
 * This handles mean_II / N type operations where the numerator carries an
 * extra S factor from squaring. */
static inline int32_t fixed_div_s2_by_s(int64_t a_s2, int32_t b_s) {
    if (b_s == 0) return 0;
    return (int32_t)((a_s2 + ((int64_t)b_s >> 1)) / (int64_t)b_s);
}

/* Absolute value of a fixed-point number. */
static inline int32_t fixed_abs(int32_t x) {
    return (x < 0) ? -x : x;
}

/* Clamp and round fixed-point → uint8_t [0, 255]. */
static inline uint8_t fixed_to_u8(int32_t x) {
    int32_t v = (x + FIXED_HALF) >> FIXED_FRAC_BITS;
    if (v < 0)   return 0;
    if (v > 255) return 255;
    return (uint8_t)v;
}

/* Round fixed-point to nearest integer (still in fixed-point, but integral). */
static inline int32_t fixed_round_int(int32_t x) {
    return ((x + FIXED_HALF) >> FIXED_FRAC_BITS) << FIXED_FRAC_BITS;
}

/* ─── Clamp helpers ───────────────────────────────────────────────── */

static inline int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int clampi(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline uint8_t clamp_u8(int v) {
    if (v < 0)   return 0;
    if (v > 255) return 255;
    return (uint8_t)v;
}

#ifdef __cplusplus
}
#endif

#endif /* FIXED_POINT_H */
