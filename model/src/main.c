/*
 * main.c — Bit-accurate fixed-point RI+MSG combined demosaic pipeline.
 *
 * Green channel : RI_2013 / GBTF residual interpolation (alpha = 0.7).
 * Red / Blue    : MSG directional interpolation.
 *
 * This is the fixed-point (Q20.12) golden reference for the RTL port of
 * RI_MSG_combine. The algorithm matches the float RI_MSG_combine model;
 * all inter-stage data is stored as int32_t Q12, with int64_t accumulators
 * where the dynamic range requires it (notably the cube in compute_vh_weights
 * and the divisions in inter_red_blue).
 *
 * Like the float combine model, every stage works in extended
 * (extHeight x extWidth) coordinates. The border (10) is even, so Bayer
 * parity is preserved between original and extended coordinates.
 */

#define STB_IMAGE_WRITE_IMPLEMENTATION

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>

#include "stb_image_write.h"
#include "fixed_point.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* ── Function prototypes ────────────────────────────────────────── */
void extendImage(const unsigned char* im, int height, int width, int n,
                 int32_t* out_im3);

void extractBayerChannels(const int32_t* bayer,
                          int32_t* R, int32_t* G, int32_t* B,
                          int32_t* mask_R, int32_t* mask_G, int32_t* mask_B,
                          int32_t* mask_Gr, int32_t* mask_Gb,
                          int rows, int cols);

void compute_vhmap(int M, int N, const int32_t* g,
                   int32_t* vmap, int32_t* hmap);

void greenInterpolation(int32_t* R, int32_t* G, int32_t* B,
                        int32_t* mask_R, int32_t* mask_G, int32_t* mask_B,
                        int32_t* mask_Gr, int32_t* mask_Gb,
                        int32_t* interpolate_G, int rows, int cols);

void compute_vh_weights(int M, int N, int window_size,
                        const int32_t* vmap, const int32_t* hmap,
                        int64_t* vv, int64_t* hh);

void inter_red_blue(int M, int N, int32_t* R, const int32_t* G, int32_t* B,
                    const int64_t* vv, const int64_t* hh);

/* ── File-info table ────────────────────────────────────────────── */
typedef struct {
    const char* filename;
    int width;
    int height;
} BinFileInfo;

static BinFileInfo bin_files[] = {
    {"kodim01.raw", 768, 512}, {"kodim02.raw", 768, 512},
    {"kodim03.raw", 768, 512}, {"kodim04.raw", 512, 768},
    {"kodim05.raw", 768, 512}, {"kodim06.raw", 768, 512},
    {"kodim07.raw", 768, 512}, {"kodim08.raw", 768, 512},
    {"kodim09.raw", 512, 768}, {"kodim10.raw", 512, 768},
    {"kodim11.raw", 768, 512}, {"kodim12.raw", 768, 512},
    {"kodim13.raw", 768, 512}, {"kodim14.raw", 768, 512},
    {"kodim15.raw", 768, 512}, {"kodim16.raw", 768, 512},
    {"kodim17.raw", 512, 768}, {"kodim18.raw", 512, 768},
    {"kodim19.raw", 512, 768}, {"kodim20.raw", 768, 512},
    {"kodim21.raw", 768, 512}, {"kodim22.raw", 768, 512},
    {"kodim23.raw", 768, 512}, {"kodim24.raw", 768, 512}
};

static int get_dimensions(const char* name, int* width, int* height) {
    int n = (int)(sizeof(bin_files) / sizeof(BinFileInfo));
    for (int i = 0; i < n; ++i) {
        if (strcmp(name, bin_files[i].filename) == 0) {
            *width  = bin_files[i].width;
            *height = bin_files[i].height;
            return 1;
        }
    }
    if (strncmp(name, "mcm", 3) == 0) { *width = 500; *height = 500; return 1; }
    return 0;
}

int main(void) {
    const char* input_folder    = "./raw";
    const char* demosaic_folder = "./Demosaic_Image";
    const char* fcs_folder      = "./Remove_False_Color";

    double sum_time = 0.0;
    int count = 0;

#ifdef _WIN32
    _mkdir(demosaic_folder);
    _mkdir(fcs_folder);
#else
    mkdir(demosaic_folder, 0777);
    mkdir(fcs_folder, 0777);
#endif

    DIR* dir = opendir(input_folder);
    if (!dir) {
        perror("Failed to open input folder");
        return 1;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        const char* ext = strrchr(entry->d_name, '.');
        if (!ext || strcmp(ext, ".raw") != 0) continue;

        char input_path[PATH_MAX];
        snprintf(input_path, sizeof(input_path), "%s/%s",
                 input_folder, entry->d_name);

        FILE* bin_file = fopen(input_path, "rb");
        if (!bin_file) {
            fprintf(stderr, "Failed to open raw file: %s\n", input_path);
            continue;
        }

        fseek(bin_file, 0, SEEK_END);
        long file_size = ftell(bin_file);
        rewind(bin_file);

        int width = 0, height = 0;
        if (!get_dimensions(entry->d_name, &width, &height)) {
            fprintf(stderr, "Unknown dimensions for %s.\n", entry->d_name);
            fclose(bin_file);
            continue;
        }

        long expected_size = (long)(width * height);
        if (file_size != expected_size) {
            fprintf(stderr, "Size mismatch for %s: expected %ld, got %ld\n",
                    entry->d_name, expected_size, file_size);
            fclose(bin_file);
            continue;
        }

        printf("Using resolution %dx%d for %s\n", width, height, entry->d_name);

        unsigned char* bayer = (unsigned char*)malloc((size_t)file_size);
        if (!bayer || fread(bayer, 1, (size_t)file_size, bin_file)
                          != (size_t)file_size) {
            fprintf(stderr, "Failed to read full data from %s\n", input_path);
            fclose(bin_file);
            free(bayer);
            continue;
        }
        fclose(bin_file);

        int imgHeight = height;
        int imgWidth  = width;
        int border    = 10;
        int extHeight = imgHeight + border * 2;
        int extWidth  = imgWidth  + border * 2;
        size_t extSize = (size_t)extHeight * (size_t)extWidth;

        /* All inter-stage buffers are extended-coordinate Q12 fixed-point. */
        int32_t *R        = malloc(extSize * sizeof(int32_t));
        int32_t *G        = malloc(extSize * sizeof(int32_t));
        int32_t *B        = malloc(extSize * sizeof(int32_t));
        int32_t *mask_R   = malloc(extSize * sizeof(int32_t));
        int32_t *mask_G   = malloc(extSize * sizeof(int32_t));
        int32_t *mask_B   = malloc(extSize * sizeof(int32_t));
        int32_t *mask_Gr  = malloc(extSize * sizeof(int32_t));
        int32_t *mask_Gb  = malloc(extSize * sizeof(int32_t));
        int32_t *bayer_fx = malloc(extSize * sizeof(int32_t));
        int64_t *vv       = malloc(extSize * sizeof(int64_t));
        int64_t *hh       = malloc(extSize * sizeof(int64_t));
        int32_t *vmap     = malloc(extSize * sizeof(int32_t));
        int32_t *hmap     = malloc(extSize * sizeof(int32_t));
        int32_t *interpolate_G = malloc(extSize * sizeof(int32_t));
        unsigned char* rgb_image = malloc(3 * (size_t)width * (size_t)height);

        if (!R || !G || !B || !mask_R || !mask_G || !mask_B || !mask_Gr ||
            !mask_Gb || !bayer_fx || !vv || !hh || !vmap || !hmap ||
            !interpolate_G || !rgb_image) {
            fprintf(stderr, "Memory allocation failed\n");
            goto cleanup;
        }

        /* vmap/hmap and weights are only written on the interior; zero the
         * border so unwritten cells are deterministic (they lie outside the
         * final crop anyway). */
        memset(vmap, 0, extSize * sizeof(int32_t));
        memset(hmap, 0, extSize * sizeof(int32_t));
        memset(vv,   0, extSize * sizeof(int64_t));
        memset(hh,   0, extSize * sizeof(int64_t));

        clock_t start = clock();
        /* 1. Bayer (uint8) -> extended Q12, with mirrored border. */
        extendImage(bayer, imgHeight, imgWidth, border, bayer_fx);
        /* 2. Split into sparse R/G/B channels + parity masks. */
        extractBayerChannels(bayer_fx, R, G, B,
                             mask_R, mask_G, mask_B, mask_Gr, mask_Gb,
                             extHeight, extWidth);
        /* 3. Raw-green directional gradient maps (MSG). */
        compute_vhmap(extHeight, extWidth, bayer_fx, vmap, hmap);
        /* 4. Green channel (RI_2013/GBTF residual interpolation). */
        greenInterpolation(R, G, B, mask_R, mask_G, mask_B, mask_Gr, mask_Gb,
                           interpolate_G, extHeight, extWidth);
        /* 5. Directional smoothing weights (MSG), 3x3 window. */
        compute_vh_weights(extHeight, extWidth, 3, vmap, hmap, vv, hh);
        /* 6. Red/blue interpolation (MSG). */
        inter_red_blue(extHeight, extWidth, R, interpolate_G, B, vv, hh);
        clock_t end = clock();

        double elapsed_secs = (double)(end - start) / CLOCKS_PER_SEC;
        printf("%s: Elapsed time: %.6f seconds\n", entry->d_name, elapsed_secs);
        sum_time += elapsed_secs;
        count++;

        /* ── Crop extended -> output, Q12 -> uint8 RGB ───────────── */
        for (int i = border; i < extHeight - border; ++i) {
            for (int j = border; j < extWidth - border; ++j) {
                int dst_idx = ((i - border) * imgWidth + (j - border)) * 3;
                rgb_image[dst_idx + 0] = fixed_to_u8(R[i * extWidth + j]);
                rgb_image[dst_idx + 1] = fixed_to_u8(interpolate_G[i * extWidth + j]);
                rgb_image[dst_idx + 2] = fixed_to_u8(B[i * extWidth + j]);
            }
        }

        /* Restore original Bayer samples (GRBG) at measured locations. */
        for (int i = 0; i < height; ++i) {
            for (int j = 0; j < width; ++j) {
                int idx = i * width + j;
                if ((i & 1) == 0) {
                    if ((j & 1) == 0) rgb_image[3 * idx + 1] = bayer[idx]; /* Gr */
                    else              rgb_image[3 * idx + 0] = bayer[idx]; /* R  */
                } else {
                    if ((j & 1) == 0) rgb_image[3 * idx + 2] = bayer[idx]; /* B  */
                    else              rgb_image[3 * idx + 1] = bayer[idx]; /* Gb */
                }
            }
        }

        /* ── Save PNG ────────────────────────────────────────────── */
        {
            char base_name[PATH_MAX];
            size_t name_len = (size_t)(ext - entry->d_name);
            strncpy(base_name, entry->d_name, name_len);
            base_name[name_len] = '\0';

            char demosaic_output_path[PATH_MAX + 256];
            snprintf(demosaic_output_path, sizeof(demosaic_output_path),
                     "%s/%s.png", demosaic_folder, base_name);
            stbi_write_png(demosaic_output_path, width, height, 3,
                           rgb_image, width * 3);
            printf("Saved demosaiced RGB image to %s\n", demosaic_output_path);

            char fcs_output_path[PATH_MAX + 256];
            snprintf(fcs_output_path, sizeof(fcs_output_path),
                     "%s/%s.png", fcs_folder, base_name);
            stbi_write_png(fcs_output_path, width, height, 3,
                           rgb_image, width * 3);
            printf("Saved false-color-suppressed RGB image to %s\n",
                   fcs_output_path);
        }

    cleanup:
        free(bayer);
        free(R); free(G); free(B);
        free(mask_R); free(mask_G); free(mask_B);
        free(mask_Gr); free(mask_Gb);
        free(bayer_fx); free(vv); free(hh); free(vmap); free(hmap);
        free(interpolate_G); free(rgb_image);
    }

    closedir(dir);

    if (count > 0) {
        double avg_time = sum_time / (double)count;
        printf("Average elapsed time: %.6f seconds over %d images\n",
               avg_time, count);
    }
    return 0;
}
