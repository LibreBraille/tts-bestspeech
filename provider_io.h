/* SPDX-License-Identifier: MIT
 * Bounded UTF-8 input and little-endian PCM WAV output for legacy engines. */
#ifndef BREAD_PROVIDER_IO_H
#define BREAD_PROVIDER_IO_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int provider_rate(const char *text, int *rate) {
    if (!*text) return -1;
    int value = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        if (*p < '0' || *p > '9' || value > 450) return -1;
        value = value * 10 + *p - '0';
    }
    if (value < 80 || value > 450) return -1;
    *rate = value; return 0;
}

static int provider_text(char *output, size_t capacity, int bst_commands) {
    unsigned char raw[4097];
    size_t size = fread(raw, 1, sizeof raw, stdin), used = 0;
    if (ferror(stdin) || size > 4096) return -1;
    for (size_t i = 0; i < size; ) {
        uint32_t point; unsigned count, follow;
        unsigned char first = raw[i++];
        if (first < 128) { point = first; count = 0; }
        else if (first >= 0xc2 && first <= 0xdf) { point = first & 31U; count = 1; }
        else if (first >= 0xe0 && first <= 0xef) { point = first & 15U; count = 2; }
        else if (first >= 0xf0 && first <= 0xf4) { point = first & 7U; count = 3; }
        else return -1;
        for (follow = 0; follow < count; ++follow) {
            if (i == size || (raw[i] & 0xc0) != 0x80) return -1;
            point = (point << 6) | (raw[i++] & 63U);
        }
        if (!point || (count == 1 && point < 128) || (count == 2 && point < 2048) ||
            (count == 3 && point < 65536) || (point >= 0xd800 && point <= 0xdfff) || point > 0x10ffff) return -1;
        const char *replacement = NULL; char letter[2] = {' ', 0};
        if (point >= 32 && point < 127) {
            letter[0] = (char)point;
            if (bst_commands && point == '~') replacement = " tilde ";
            if (bst_commands && (point == '{' || point == '}')) letter[0] = ' ';
        } else if (point >= 0xc0 && point <= 0xc5) letter[0] = 'A';
        else if (point >= 0xe0 && point <= 0xe5) letter[0] = 'a';
        else if (point == 0xc7 || point == 0xe7) letter[0] = point == 0xc7 ? 'C' : 'c';
        else if (point >= 0xc8 && point <= 0xcb) letter[0] = 'E';
        else if (point >= 0xe8 && point <= 0xeb) letter[0] = 'e';
        else if (point >= 0xcc && point <= 0xcf) letter[0] = 'I';
        else if (point >= 0xec && point <= 0xef) letter[0] = 'i';
        else if (point == 0xd1 || point == 0xf1) letter[0] = point == 0xd1 ? 'N' : 'n';
        else if (point >= 0xd2 && point <= 0xd6) letter[0] = 'O';
        else if (point >= 0xf2 && point <= 0xf6) letter[0] = 'o';
        else if (point >= 0xd9 && point <= 0xdc) letter[0] = 'U';
        else if (point >= 0xf9 && point <= 0xfc) letter[0] = 'u';
        else if (point == 0xdf) replacement = "ss";
        else if (point == 0x2018 || point == 0x2019) letter[0] = '\'';
        else if (point == 0x201c || point == 0x201d) letter[0] = '"';
        else if (point == 0x2013 || point == 0x2014) letter[0] = '-';
        if (!replacement) replacement = letter;
        size_t length = strlen(replacement);
        if (used + length >= capacity) return -1;
        memcpy(output + used, replacement, length); used += length;
    }
    output[used] = 0; return 0;
}

static int provider_wav(const int16_t *pcm, size_t count, int rate) {
    if (count > (UINT32_MAX - 36) / 2 || rate <= 0) return -1;
    unsigned char header[44] = "RIFF\0\0\0\0WAVEfmt \20\0\0\0\1\0\1\0";
    uint32_t values[] = {(uint32_t)(count * 2 + 36), (uint32_t)rate,
                         (uint32_t)rate * 2, (uint32_t)count * 2};
    const unsigned offsets[] = {4, 24, 28, 40};
    for (unsigned i = 0; i < 4; ++i) for (unsigned j = 0; j < 4; ++j)
        header[offsets[i] + j] = (unsigned char)(values[i] >> (8 * j));
    header[32] = 2; header[34] = 16; memcpy(header + 36, "data", 4);
    if (fwrite(header, 1, sizeof header, stdout) != sizeof header) return -1;
    unsigned char bytes[8192]; size_t used = 0;
    for (size_t i = 0; i < count; ++i) {
        bytes[used++] = (unsigned char)pcm[i]; bytes[used++] = (unsigned char)((uint16_t)pcm[i] >> 8);
        if (used == sizeof bytes) { if (fwrite(bytes, 1, used, stdout) != used) return -1; used = 0; }
    }
    if (used && fwrite(bytes, 1, used, stdout) != used) return -1;
    return fflush(stdout) == 0 ? 0 : -1;
}
#endif
