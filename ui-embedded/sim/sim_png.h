/**
 * Minimal PNG writer for the simulator: 8-bit RGB, uncompressed deflate. No dependencies.
 */
#ifndef NN_SIM_PNG_H
#define NN_SIM_PNG_H

#include <stdint.h>

/** Writes an RGB565 frame (native byte order, `width` pixels per row) as a PNG. Returns 0 on success. */
int sim_png_write_rgb565(const char * path, const uint16_t * pixels, int width, int height);

#endif /* NN_SIM_PNG_H */
