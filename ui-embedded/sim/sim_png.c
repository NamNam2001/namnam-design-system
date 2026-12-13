/**
 * Minimal PNG writer: IHDR + one IDAT holding a zlib stream of stored (uncompressed) deflate blocks + IEND.
 * Files are large (about 1.8 MB for 1024x600) but byte-for-byte deterministic, which suits image diffs.
 */
#include "sim_png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STORED_BLOCK_MAX 65535u

static uint32_t crc_table[256];

static void crc_init(void)
{
    for(uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for(int k = 0; k < 8; k++) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_table[n] = c;
    }
}

static uint32_t crc_update(uint32_t crc, const uint8_t * data, size_t len)
{
    for(size_t i = 0; i < len; i++) crc = crc_table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return crc;
}

static void put_u32(uint8_t * p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int write_chunk(FILE * f, const char * type, const uint8_t * data, uint32_t len)
{
    uint8_t head[8];
    uint8_t tail[4];
    put_u32(head, len);
    memcpy(head + 4, type, 4);
    uint32_t crc = crc_update(0xFFFFFFFFu, (const uint8_t *)type, 4);
    crc = crc_update(crc, data, len) ^ 0xFFFFFFFFu;
    put_u32(tail, crc);
    if(fwrite(head, 1, sizeof(head), f) != sizeof(head)) return -1;
    if(len > 0 && fwrite(data, 1, len, f) != len) return -1;
    if(fwrite(tail, 1, sizeof(tail), f) != sizeof(tail)) return -1;
    return 0;
}

/* 5 and 6 bit channels widened to 8 bits by repeating the high bits (0x1F -> 0xFF, 0 -> 0). */
static uint8_t widen5(uint32_t v)
{
    return (uint8_t)((v << 3) | (v >> 2));
}

static uint8_t widen6(uint32_t v)
{
    return (uint8_t)((v << 2) | (v >> 4));
}

int sim_png_write_rgb565(const char * path, const uint16_t * pixels, int width, int height)
{
    crc_init();

    const size_t row = 1u + (size_t)width * 3u; /* filter byte + RGB */
    const size_t raw_len = row * (size_t)height;
    const size_t blocks = (raw_len + STORED_BLOCK_MAX - 1) / STORED_BLOCK_MAX;
    const size_t zlib_len = 2u + blocks * 5u + raw_len + 4u;

    uint8_t * raw = malloc(raw_len);
    uint8_t * zlib = malloc(zlib_len);
    if(raw == NULL || zlib == NULL) {
        free(raw);
        free(zlib);
        return -1;
    }

    for(int y = 0; y < height; y++) {
        uint8_t * out = raw + (size_t)y * row;
        *out++ = 0; /* filter: none */
        for(int x = 0; x < width; x++) {
            uint32_t p = pixels[(size_t)y * (size_t)width + (size_t)x];
            *out++ = widen5((p >> 11) & 0x1Fu);
            *out++ = widen6((p >> 5) & 0x3Fu);
            *out++ = widen5(p & 0x1Fu);
        }
    }

    /* zlib: header (deflate, 32K window, no preset dictionary), stored blocks, Adler-32 of the raw data. */
    uint8_t * z = zlib;
    *z++ = 0x78;
    *z++ = 0x01;
    uint32_t a = 1, b = 0;
    for(size_t done = 0; done < raw_len;) {
        size_t n = raw_len - done < STORED_BLOCK_MAX ? raw_len - done : STORED_BLOCK_MAX;
        *z++ = (uint8_t)(done + n == raw_len ? 1 : 0); /* BFINAL, BTYPE = stored */
        *z++ = (uint8_t)(n & 0xFFu);
        *z++ = (uint8_t)(n >> 8);
        *z++ = (uint8_t)(~n & 0xFFu);
        *z++ = (uint8_t)((~n >> 8) & 0xFFu);
        memcpy(z, raw + done, n);
        for(size_t i = 0; i < n; i++) {
            a = (a + raw[done + i]) % 65521u;
            b = (b + a) % 65521u;
        }
        z += n;
        done += n;
    }
    put_u32(z, (b << 16) | a);

    uint8_t ihdr[13];
    put_u32(ihdr, (uint32_t)width);
    put_u32(ihdr + 4, (uint32_t)height);
    ihdr[8] = 8;  /* bit depth */
    ihdr[9] = 2;  /* color type: RGB */
    ihdr[10] = 0; /* compression: deflate */
    ihdr[11] = 0; /* filter method */
    ihdr[12] = 0; /* no interlace */

    static const uint8_t signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    int result = -1;
    FILE * f = fopen(path, "wb");
    if(f != NULL) {
        if(fwrite(signature, 1, sizeof(signature), f) == sizeof(signature) &&
           write_chunk(f, "IHDR", ihdr, sizeof(ihdr)) == 0 &&
           write_chunk(f, "IDAT", zlib, (uint32_t)zlib_len) == 0 &&
           write_chunk(f, "IEND", NULL, 0) == 0) {
            result = 0;
        }
        if(fclose(f) != 0) result = -1;
    }
    free(raw);
    free(zlib);
    return result;
}
