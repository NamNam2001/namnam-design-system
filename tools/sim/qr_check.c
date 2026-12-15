/*
 * Reference side of tools/sim/qr-check.mjs: encodes each input line with Project Nayuki's qrcodegen (the encoder
 * inside LVGL's lv_qrcode) and prints the matrix, so the web encoder (NN.qrEncode) can be compared module for module.
 * Input lines:  <ecc L|M|Q|H> <hex bytes>
 * Output lines: <version> <size> <row bits, one string of 0/1 per row, separated by spaces>   ("-" when it does not fit)
 * Byte mode, versions 1..40, automatic mask, boosted error correction: the same choices as NN.qrEncode.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qrcodegen.h"

static int hexval(char c)
{
    return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
}

int main(void)
{
    static char line[16384];
    static uint8_t data[qrcodegen_BUFFER_LEN_MAX];
    static uint8_t qr[qrcodegen_BUFFER_LEN_MAX];
    while(fgets(line, sizeof line, stdin)) {
        char ecc = line[0];
        enum qrcodegen_Ecc ecl = ecc == 'L' ? qrcodegen_Ecc_LOW : ecc == 'Q' ? qrcodegen_Ecc_QUARTILE :
                                 ecc == 'H' ? qrcodegen_Ecc_HIGH : qrcodegen_Ecc_MEDIUM;
        size_t len = 0;
        for(const char * p = line + 2; p[0] && p[0] != '\n' && p[0] != '\r' && p[1]; p += 2)
            data[len++] = (uint8_t)(hexval(p[0]) << 4 | hexval(p[1]));
        if(!qrcodegen_encodeBinary(data, len, qr, ecl, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX,
                                   qrcodegen_Mask_AUTO, true)) {
            puts("-");
            continue;
        }
        int size = qrcodegen_getSize(qr);
        printf("%d %d", (size - 17) / 4, size);
        for(int y = 0; y < size; y++) {
            putchar(' ');
            for(int x = 0; x < size; x++) putchar(qrcodegen_getModule(qr, x, y) ? '1' : '0');
        }
        putchar('\n');
    }
    return 0;
}
