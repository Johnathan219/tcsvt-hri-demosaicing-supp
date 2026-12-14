#include <stdlib.h>
#include "fixed_point.h"

void conv2(const int32_t* restrict A, int H, int W,
           const int32_t* restrict K, int Kh, int Kw,
           int32_t* restrict Out);
void guidedFilter(const int32_t* I, const int32_t* p, const int32_t* M,
                  int32_t* q, int h, int v, float eps,
                  int height, int width);
void normalizeVector(int32_t* kernel, int size);

void greenInterpolation(
    int32_t* R, int32_t* G, int32_t* B,
    int32_t* mask_R, int32_t* mask_G, int32_t* mask_B,
    int32_t* mask_Gr, int32_t* mask_Gb,
    int32_t* interpolate_G, int rows, int cols
) {
    int32_t S = FIXED_SCALE;
    int size = rows * cols;

    int32_t *guide_GH = malloc(size * sizeof(int32_t));
    int32_t *guide_GV = malloc(size * sizeof(int32_t));
    int32_t *guide_RH = malloc(size * sizeof(int32_t));
    int32_t *guide_RV = malloc(size * sizeof(int32_t));
    int32_t *guide_BH = malloc(size * sizeof(int32_t));
    int32_t *guide_BV = malloc(size * sizeof(int32_t));
    int32_t *interpolate_G_temp = malloc(size * sizeof(int32_t));
    int32_t *Hr_mosaic = malloc(size * sizeof(int32_t));
    int32_t *Hg_mosaic = malloc(size * sizeof(int32_t));
    int32_t *Hb_mosaic = malloc(size * sizeof(int32_t));
    int32_t *Vr_mosaic = malloc(size * sizeof(int32_t));
    int32_t *Vg_mosaic = malloc(size * sizeof(int32_t));
    int32_t *Vb_mosaic = malloc(size * sizeof(int32_t));
    int32_t *tentative_Rh  = malloc(size * sizeof(int32_t));
    int32_t *tentative_Grh = malloc(size * sizeof(int32_t));
    int32_t *tentative_Gbh = malloc(size * sizeof(int32_t));
    int32_t *tentative_Bh  = malloc(size * sizeof(int32_t));
    int32_t *tentative_Rv  = malloc(size * sizeof(int32_t));
    int32_t *tentative_Grv = malloc(size * sizeof(int32_t));
    int32_t *tentative_Gbv = malloc(size * sizeof(int32_t));
    int32_t *tentative_Bv  = malloc(size * sizeof(int32_t));
    int32_t *residual_Grh_temp = malloc(size * sizeof(int32_t));
    int32_t *residual_Grv_temp = malloc(size * sizeof(int32_t));
    int32_t *residual_Gbh_temp = malloc(size * sizeof(int32_t));
    int32_t *residual_Gbv_temp = malloc(size * sizeof(int32_t));
    int32_t *residual_Rh_temp  = malloc(size * sizeof(int32_t));
    int32_t *residual_Rv_temp  = malloc(size * sizeof(int32_t));
    int32_t *residual_Bh_temp  = malloc(size * sizeof(int32_t));
    int32_t *residual_Bv_temp  = malloc(size * sizeof(int32_t));
    int32_t *residual_Grh = malloc(size * sizeof(int32_t));
    int32_t *residual_Grv = malloc(size * sizeof(int32_t));
    int32_t *residual_Gbh = malloc(size * sizeof(int32_t));
    int32_t *residual_Gbv = malloc(size * sizeof(int32_t));
    int32_t *residual_Rh  = malloc(size * sizeof(int32_t));
    int32_t *residual_Rv  = malloc(size * sizeof(int32_t));
    int32_t *residual_Bh  = malloc(size * sizeof(int32_t));
    int32_t *residual_Bv  = malloc(size * sizeof(int32_t));
    int32_t *Grh = malloc(size * sizeof(int32_t));
    int32_t *Grv = malloc(size * sizeof(int32_t));
    int32_t *Gbh = malloc(size * sizeof(int32_t));
    int32_t *Gbv = malloc(size * sizeof(int32_t));
    int32_t *Rh  = malloc(size * sizeof(int32_t));
    int32_t *Rv  = malloc(size * sizeof(int32_t));
    int32_t *Bh  = malloc(size * sizeof(int32_t));
    int32_t *Bv  = malloc(size * sizeof(int32_t));
    int32_t *difh  = malloc(size * sizeof(int32_t));
    int32_t *difv  = malloc(size * sizeof(int32_t));
    int32_t *difh1 = malloc(size * sizeof(int32_t));
    int32_t *difv1 = malloc(size * sizeof(int32_t));
    int32_t *Wh = malloc(size * sizeof(int32_t));
    int32_t *Wv = malloc(size * sizeof(int32_t));
    int32_t *Ww = malloc(size * sizeof(int32_t));
    int32_t *We = malloc(size * sizeof(int32_t));
    int32_t *Wn = malloc(size * sizeof(int32_t));
    int32_t *Ws = malloc(size * sizeof(int32_t));
    int32_t *Pw = malloc(size * sizeof(int32_t));
    int32_t *Pe = malloc(size * sizeof(int32_t));
    int32_t *Pn = malloc(size * sizeof(int32_t));
    int32_t *Ps = malloc(size * sizeof(int32_t));
    int32_t *Pt = malloc(size * sizeof(int32_t));
    int32_t *diff = malloc(size * sizeof(int32_t));

    int32_t Kh[3]  = { F2F(0.5f), 0, F2F(0.5f) };
    int32_t Khd[3] = { F2F(1.0f), 0, F2F(-1.0f) };
    int32_t Kv[3]  = { F2F(0.5f), 0, F2F(0.5f) };
    int32_t Kvd[3] = { F2F(1.0f), 0, F2F(-1.0f) };
    int32_t K[5][5] = {{S,S,S,S,S},{S,S,S,S,S},{S,S,S,S,S},{S,S,S,S,S},{S,S,S,S,S}};
    int32_t Kw[5] = { S, 0, 0, 0, 0 };
    int32_t Ke[5] = { 0, 0, 0, 0, S };
    int32_t Kn[5] = { S, 0, 0, 0, 0 };
    int32_t Ks[5] = { 0, 0, 0, 0, S };
    int32_t Ke_temp[5] = { 0, 0, S, S, S };
    int32_t Kw_temp[5] = { S, S, S, 0, 0 };

    int h = getenv("RAD") ? atoi(getenv("RAD")) : 5, v = 0;
    float eps = 1.0f;

    /* Step 1 */
    conv2(R, rows, cols, Kh, 1, 3, Hr_mosaic);
    conv2(G, rows, cols, Kh, 1, 3, Hg_mosaic);
    conv2(B, rows, cols, Kh, 1, 3, Hb_mosaic);
    conv2(R, rows, cols, Kv, 3, 1, Vr_mosaic);
    conv2(G, rows, cols, Kv, 3, 1, Vg_mosaic);
    conv2(B, rows, cols, Kv, 3, 1, Vb_mosaic);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            int idx = i * cols + j;
            guide_GH[idx] = G[idx] + Hg_mosaic[idx];
            guide_GV[idx] = G[idx] + Vg_mosaic[idx];
            guide_RH[idx] = R[idx] + Hr_mosaic[idx];
            guide_RV[idx] = R[idx] + Vr_mosaic[idx];
            guide_BH[idx] = B[idx] + Hb_mosaic[idx];
            guide_BV[idx] = B[idx] + Vb_mosaic[idx];
        }
    }

    /* Tentative estimates */
    guidedFilter(guide_GH, R, mask_R, tentative_Rh,  h, v, eps, rows, cols);
    guidedFilter(guide_GH, B, mask_B, tentative_Bh,  h, v, eps, rows, cols);
    guidedFilter(guide_RH, G, mask_Gr, tentative_Grh, h, v, eps, rows, cols);
    guidedFilter(guide_BH, G, mask_Gb, tentative_Gbh, h, v, eps, rows, cols);
    guidedFilter(guide_GV, R, mask_R, tentative_Rv,  v, h, eps, rows, cols);
    guidedFilter(guide_GV, B, mask_B, tentative_Bv,  v, h, eps, rows, cols);
    guidedFilter(guide_RV, G, mask_Gb, tentative_Grv, v, h, eps, rows, cols);
    guidedFilter(guide_BV, G, mask_Gr, tentative_Gbv, v, h, eps, rows, cols);

    /* Residual */
    for (int i = 0; i < size; ++i) {
        residual_Grh_temp[i] = G[i] - tentative_Grh[i];
        residual_Gbh_temp[i] = G[i] - tentative_Gbh[i];
        residual_Rh_temp[i]  = R[i] - tentative_Rh[i];
        residual_Bh_temp[i]  = B[i] - tentative_Bh[i];
        residual_Grv_temp[i] = G[i] - tentative_Grv[i];
        residual_Gbv_temp[i] = G[i] - tentative_Gbv[i];
        residual_Rv_temp[i]  = R[i] - tentative_Rv[i];
        residual_Bv_temp[i]  = B[i] - tentative_Bv[i];
    }
    conv2(residual_Grh_temp, rows, cols, Kh, 1, 3, residual_Grh);
    conv2(residual_Gbh_temp, rows, cols, Kh, 1, 3, residual_Gbh);
    conv2(residual_Rh_temp,  rows, cols, Kh, 1, 3, residual_Rh);
    conv2(residual_Bh_temp,  rows, cols, Kh, 1, 3, residual_Bh);
    conv2(residual_Grv_temp, rows, cols, Kv, 3, 1, residual_Grv);
    conv2(residual_Gbv_temp, rows, cols, Kv, 3, 1, residual_Gbv);
    conv2(residual_Rv_temp,  rows, cols, Kv, 3, 1, residual_Rv);
    conv2(residual_Bv_temp,  rows, cols, Kv, 3, 1, residual_Bv);

    /* Add back — mask is 0 or S, use conditional to avoid rounding error
     * from fixed_mul (C_model float multiply by 0/1 is exact). */
    for (int i = 0; i < size; ++i) {
        Grh[i] = mask_R[i]  ? (residual_Grh[i] + tentative_Grh[i]) : 0;
        Gbh[i] = mask_B[i]  ? (residual_Gbh[i] + tentative_Gbh[i]) : 0;
        Rh[i]  = mask_Gr[i] ? (residual_Rh[i]  + tentative_Rh[i])  : 0;
        Bh[i]  = mask_Gb[i] ? (residual_Bh[i]  + tentative_Bh[i])  : 0;
        Grv[i] = mask_R[i]  ? (residual_Grv[i] + tentative_Grv[i]) : 0;
        Gbv[i] = mask_B[i]  ? (residual_Gbv[i] + tentative_Gbv[i]) : 0;
        Rv[i]  = mask_Gb[i] ? (residual_Rv[i]  + tentative_Rv[i])  : 0;
        Bv[i]  = mask_Gr[i] ? (residual_Bv[i]  + tentative_Bv[i])  : 0;
    }

    /* Colour diffs */
    for (int i = 0; i < size; ++i) {
        difh[i] = G[i] + Grh[i] + Gbh[i] - R[i] - B[i] - Rh[i] - Bh[i];
        difv[i] = G[i] + Grv[i] + Gbv[i] - R[i] - B[i] - Rv[i] - Bv[i];
    }

    /* Gradients */
    conv2(difh, rows, cols, Khd, 1, 3, difh1);
    conv2(difv, rows, cols, Kvd, 3, 1, difv1);
    for (int i = 0; i < size; ++i) {
        difh1[i] = (difh1[i] < 0) ? -difh1[i] : difh1[i];
        difv1[i] = (difv1[i] < 0) ? -difv1[i] : difv1[i];
    }

    /* Smooth */
    conv2(difh1, rows, cols, (const int32_t*)K, 5, 5, Wh);
    conv2(difv1, rows, cols, (const int32_t*)K, 5, 5, Wv);
    conv2(Wh,    rows, cols, Kw, 1, 5, Ww);
    conv2(Wh,    rows, cols, Ke, 1, 5, We);
    conv2(Wv,    rows, cols, Kn, 5, 1, Wn);
    conv2(Wv,    rows, cols, Ks, 5, 1, Ws);

    { extern void ltrk(int,const char*,long long);
      for (int i = 0; i < size; ++i) {
        ltrk(0,"tentRh",tentative_Rh[i]); ltrk(0,"tentRh",tentative_Grh[i]); ltrk(0,"tentRh",tentative_Bv[i]); ltrk(0,"tentRh",tentative_Gbv[i]);
        ltrk(1,"corrRBG",Grh[i]); ltrk(1,"corrRBG",Rh[i]); ltrk(1,"corrRBG",Bv[i]); ltrk(1,"corrRBG",Gbv[i]);
        ltrk(2,"difHV",difh[i]); ltrk(2,"difHV",difv[i]);
        ltrk(3,"gradD",difh1[i]); ltrk(3,"gradD",difv1[i]);
        ltrk(4,"Wk",Ww[i]); ltrk(4,"Wk",We[i]); ltrk(4,"Wk",Wn[i]); ltrk(4,"Wk",Ws[i]);
      } }
    /* === MERGED Steps 6-9: Powers + alpha-blended diff in DOUBLE === */
    {
        const double inv_S   = 1.0 / (double)FIXED_SCALE;
        const double scale_d = (double)FIXED_SCALE;
        const double eps_d   = 1.0;
        const double alpha_d = atof(getenv("ALPHA"));   /* used only when GB_MODE != 2; GB_MODE=2 fixes alpha = 0.5 (2048/4096) as in the RTL */
        const double om_alpha_d = 1.0 - alpha_d;
        const int gb_mode = getenv("GB_MODE") ? atoi(getenv("GB_MODE")) : 0;
        const int gb_mb = getenv("GB_MB") ? atoi(getenv("GB_MB")) : 16;

        int32_t Ke_n[5], Kw_n[5], Ks_n[5], Kn_n[5];
        for (int k = 0; k < 5; ++k) { Ke_n[k] = Ke_temp[k]; Kw_n[k] = Kw_temp[k]; }
        normalizeVector(Ke_n, 5); normalizeVector(Kw_n, 5);
        for (int k = 0; k < 5; ++k) { Ks_n[k] = Ke_n[k]; Kn_n[k] = Kw_n[k]; }

        int32_t *dif_w2 = malloc((size_t)size * sizeof(int32_t));
        int32_t *dif_e2 = malloc((size_t)size * sizeof(int32_t));
        int32_t *dif_n2 = malloc((size_t)size * sizeof(int32_t));
        int32_t *dif_s2 = malloc((size_t)size * sizeof(int32_t));
        conv2(difh, rows, cols, Kw_n, 1, 5, dif_w2);
        conv2(difh, rows, cols, Ke_n, 1, 5, dif_e2);
        conv2(difv, rows, cols, Kn_n, 5, 1, dif_n2);
        conv2(difv, rows, cols, Ks_n, 5, 1, dif_s2);
        { extern void ltrk(int,const char*,long long); for (int i = 0; i < size; ++i) { ltrk(5,"dk",dif_w2[i]); ltrk(5,"dk",dif_e2[i]); ltrk(5,"dk",dif_n2[i]); ltrk(5,"dk",dif_s2[i]); } }

        for (int i = 0; i < size; ++i) {
            double x;
            x = (double)Ww[i] * inv_S; double pw = 1.0 / (x*x + eps_d);
            x = (double)We[i] * inv_S; double pe = 1.0 / (x*x + eps_d);
            x = (double)Wn[i] * inv_S; double pn = 1.0 / (x*x + eps_d);
            x = (double)Ws[i] * inv_S; double ps = 1.0 / (x*x + eps_d);
            /* +0.5 for round-to-nearest (all P values are positive) */
            Pw[i] = (int32_t)(pw * scale_d + 0.5);
            Pe[i] = (int32_t)(pe * scale_d + 0.5);
            Pn[i] = (int32_t)(pn * scale_d + 0.5);
            Ps[i] = (int32_t)(ps * scale_d + 0.5);

            double de = (double)dif_e2[i] * inv_S;
            double dw = (double)dif_w2[i] * inv_S;
            double dn = (double)dif_n2[i] * inv_S;
            double ds = (double)dif_s2[i] * inv_S;
            double sum_ew = pe + pw, sum_ns = pn + ps;
            double pt, num;

            if (sum_ew > sum_ns) {
                pt  = sum_ew * alpha_d + sum_ns * om_alpha_d;
                num = pe*de*alpha_d + pw*dw*alpha_d + pn*dn*om_alpha_d + ps*ds*om_alpha_d;
            } else if (sum_ns > sum_ew) {
                pt  = sum_ns * alpha_d + sum_ew * om_alpha_d;
                num = pn*dn*alpha_d + ps*ds*alpha_d + pe*de*om_alpha_d + pw*dw*om_alpha_d;
            } else {
                pt  = pe + pn + ps + pw;
                num = pe*de + pn*dn + ps*ds + pw*dw;
            }
            double diff_d = (pt > 1e-60) ? (num / pt) : 0.0;
            /* Round to nearest (diff_d may be negative) */
            diff[i] = (int32_t)(diff_d * scale_d + (diff_d >= 0.0 ? 0.5 : -0.5));
            if (gb_mode) {   /* integer emulation of GREEN_BLEND (1: Q40 RTL, 2: RI-style reciprocal) */
                typedef __int128 i128;
                int64_t Wk[4] = {We[i], Ww[i], Wn[i], Ws[i]};
                i128 dk[4] = {dif_e2[i], dif_w2[i], dif_n2[i], dif_s2[i]};
                i128 pk[4]; int shk[4]; int64_t den[4];
                for (int k = 0; k < 4; ++k) {
                    int64_t w = Wk[k]; uint64_t sq = (uint64_t)((i128)w * w);
                    den[k] = (int64_t)(sq >> 12) + 4096;
                }
                if (gb_mode == 1) {
                    for (int k = 0; k < 4; ++k) pk[k] = (((i128)4096) << 40) / den[k];
                } else {
                    int smin = 99;
                    for (int k = 0; k < 4; ++k) { int b = 63; while (!((den[k] >> b) & 1)) b--; shk[k] = b; if (b < smin) smin = b; }
                    for (int k = 0; k < 4; ++k) {
                        int64_t m = (shk[k] >= gb_mb) ? (den[k] >> (shk[k] - gb_mb)) : (den[k] << (gb_mb - shk[k]));
                        int64_t r = (int64_t)((((i128)1) << (2*gb_mb + 1)) / m);
                        int dd = shk[k] - smin;
                        pk[k] = (dd > gb_mb + 1) ? 0 : (r >> dd);
                    }
                }
                i128 sew = pk[0] + pk[1], sns = pk[2] + pk[3];
                i128 ew = pk[0]*dk[0] + pk[1]*dk[1], ns = pk[2]*dk[2] + pk[3]*dk[3];
                i128 A, B, NA, NB, ptq, nq;
                if (sns > sew) { A = sns; B = sew; NA = ns; NB = ew; } else { A = sew; B = sns; NA = ew; NB = ns; }
                if (sew == sns) { ptq = A + B; nq = NA + NB; }
                else {
                    i128 t = A*2048 + B*2048; ptq = (t >= 0) ? (t >> 12) : -((-t + 4095) >> 12);
                    i128 u = NA*2048 + NB*2048; nq = (u >= 0) ? (u >> 12) : -((-u + 4095) >> 12);
                }
                diff[i] = ptq ? (int32_t)(nq / ptq) : 0;   /* trunc toward zero */
            }
            Pt[i]   = (int32_t)(pt * scale_d + 0.5);   /* pt always > 0 */
        }
        free(dif_w2); free(dif_e2); free(dif_n2); free(dif_s2);
    }

    /* Step 10: Final G — use conditional for mask (0 or S) to avoid
     * fixed_mul rounding; C_model float multiply by 0/1 is exact. */
    for (int i = 0; i < size; ++i) {
        int32_t g_temp  = R[i] + B[i] + diff[i];
        int32_t rb_mask = mask_R[i] + mask_B[i];
        interpolate_G[i] = (rb_mask ? g_temp : 0)
                         + (mask_G[i] ? G[i] : 0);
    }

    /* Free */
    free(guide_GH); free(guide_GV); free(guide_RH); free(guide_RV);
    free(guide_BH); free(guide_BV); free(interpolate_G_temp);
    free(Hr_mosaic); free(Hg_mosaic); free(Hb_mosaic);
    free(Vr_mosaic); free(Vg_mosaic); free(Vb_mosaic);
    free(tentative_Rh); free(tentative_Grh); free(tentative_Gbh); free(tentative_Bh);
    free(tentative_Rv); free(tentative_Grv); free(tentative_Gbv); free(tentative_Bv);
    free(residual_Grh_temp); free(residual_Grv_temp);
    free(residual_Gbh_temp); free(residual_Gbv_temp);
    free(residual_Rh_temp); free(residual_Rv_temp);
    free(residual_Bh_temp); free(residual_Bv_temp);
    free(residual_Grh); free(residual_Grv); free(residual_Gbh); free(residual_Gbv);
    free(residual_Rh);  free(residual_Rv);  free(residual_Bh);  free(residual_Bv);
    free(Grh); free(Grv); free(Gbh); free(Gbv);
    free(Rh);  free(Rv);  free(Bh);  free(Bv);
    free(difh); free(difv); free(difh1); free(difv1);
    free(Wh); free(Wv); free(Ww); free(We); free(Wn); free(Ws);
    free(Pw); free(Pe); free(Pn); free(Ps); free(Pt); free(diff);
}
