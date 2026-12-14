#include "fixed_point.h"

/*
 * Bit-accurate vector normalisation.
 *
 * Divides each element by the sum of all elements so that the new sum = 1.0
 * (i.e. FIXED_SCALE in fixed-point).
 *
 * Uses integer arithmetic:  kernel[i] = kernel[i] * FIXED_SCALE / sum
 * with proper rounding.
 */
void normalizeVector(int32_t* kernel, int size) {
    int64_t sum = 0;

    for (int i = 0; i < size; ++i) {
        sum += (int64_t)kernel[i];
    }

    if (sum > 0) {
        for (int i = 0; i < size; ++i) {
            /* kernel[i] / sum  →  (kernel[i] * FIXED_SCALE) / sum  */
            int64_t num = (int64_t)kernel[i] * (int64_t)FIXED_SCALE;
            kernel[i] = (int32_t)((num + sum / 2) / sum);
        }
    }
}
