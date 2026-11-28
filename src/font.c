// SPDX-License-Identifier: MPL-2.0
/* font.c */
#include "font.h"
#include "display.h"
#include "rtc.h"

#include <stddef.h>
#include <stdint.h>

#define GLYPH_WIDTH 5u
#define GLYPH_HEIGHT 7u
#define GLYPH_MAX_SCALE 3u
#define GLYPH_BUFFER_MAX_SIZE                                                  \
    (GLYPH_WIDTH * GLYPH_HEIGHT * GLYPH_MAX_SCALE * GLYPH_MAX_SCALE * 2u)

// big ass character struct
static const uint8_t font_5x7[26][7] = {
    // A
    {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},
    // B
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110},
    // C
    {0b01111, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b01111},
    // D
    {0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110},
    // E
    {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111},
    // F
    {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000},
    // G
    {0b01111, 0b10000, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111},
    // H
    {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},
    // I
    {0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
    // J
    {0b00111, 0b00010, 0b00010, 0b00010, 0b10010, 0b10010, 0b01100},
    // K
    {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001},
    // L
    {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111},
    // M
    {0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001},
    // N
    {0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001},
    // O
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
    // P
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000},
    // Q
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101},
    // R
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001},
    // S
    {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110},
    // T
    {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100},
    // U
    {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
    // V
    {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100},
    // W
    {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b10101, 0b01010},
    // X
    {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001},
    // Y
    {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100},
    // Z
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111},
};

// numerals 0-9
static const uint8_t font_digits_5x7[10][7] = {
    // 0
    {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110},

    // 1
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},

    // 2
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},

    // 3
    {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110},

    // 4
    {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},

    // 5
    {0b11111, 0b10000, 0b10000, 0b11110, 0b00001, 0b00001, 0b11110},

    // 6
    {0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},

    // 7
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000},

    // 8
    {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},

    // 9
    {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110},
};

// :
static const uint8_t font_colon_5x7[7] = {
    0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000,
};

// !
static const uint8_t font_exclamation_5x7[7] = {
    0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100,
};

static void text_putc(TextCursor *cursor, char c) {
    font_draw_char((uint16_t)cursor->x, (uint16_t)cursor->y, c, cursor->color,
                   cursor->b_color, cursor->scale);

    cursor->x += 6u * cursor->scale;
}

static void printdec(TextCursor *cursor, uint32_t number) {
    char digits[10];
    uint8_t count = 0;

    if (number == 0u) {
        text_putc(cursor, '0');
        return;
    }

    while (number > 0u) {
        digits[count++] = (char)('0' + (number % 10u));
        number /= 10u;
    }

    while (count > 0u) {
        text_putc(cursor, digits[--count]);
    }
}

// static void text_puts(TextCursor *cursor, const char *string) {
//     while (*string != '\0') {
//         text_putc(cursor, *string);
//         string++;
//     }
// }

void font_draw_uint(uint16_t x, uint16_t y, uint32_t number, uint16_t color,
                    uint16_t b_color, uint8_t scale) {
    if (scale == 0u) {
        return;
    }

    TextCursor cursor = {
        .x = x,
        .y = y,
        .start_x = x,
        .color = color,
        .b_color = b_color,
        .scale = scale,
    };

    printdec(&cursor, number);
}

void font_draw_two_digits(uint16_t x, uint16_t y, uint8_t value, uint16_t color,
                          uint16_t b_color, uint8_t scale) {
    font_draw_char(x, y, '0' + (value / 10u), color, b_color, scale);
    font_draw_char(x + 6u * scale, y, '0' + (value % 10u), color, b_color,
                   scale);
}

void font_draw_time(ClockTime *time, uint16_t x, uint16_t y, uint16_t color,
                    uint16_t b_color, uint8_t scale) {
    if (scale == 0u) {
        return;
    }
    font_draw_two_digits(x, y, time->hours, color, b_color, scale);
    font_draw_char(x + 12u * scale, y, ':', color, b_color, scale);
    font_draw_two_digits(x + 18u * scale, y, time->minutes, color, b_color,
                         scale);
    font_draw_char(x + 30u * scale, y, ':', color, b_color, scale);
    font_draw_two_digits(x + 36u * scale, y, time->seconds, color, b_color,
                         scale);
}

void font_draw_char(uint16_t x, uint16_t y, char character, uint16_t color,
                    uint16_t b_color, uint8_t scale) {
    if (scale == 0 || scale > GLYPH_MAX_SCALE) {
        return;
    }

    const uint8_t *glyph = NULL;

    if (character >= 'A' && character <= 'Z') {
        glyph = font_5x7[character - 'A'];
    } else if (character >= '0' && character <= '9') {
        glyph = font_digits_5x7[character - '0'];
    } else if (character == ':') {
        glyph = font_colon_5x7;
    } else if (character == '!') {
        glyph = font_exclamation_5x7;
    } else {
        return;
    }

    uint8_t scaled_width = GLYPH_WIDTH * scale;
    uint8_t scaled_height = GLYPH_HEIGHT * scale;
    uint8_t glyph_buffer[GLYPH_BUFFER_MAX_SIZE];

    for (uint8_t row = 0; row < 7; row++) {
        for (uint8_t column = 0; column < 5; column++) {
            uint8_t mask = (uint8_t)(1u << (4u - column));

            uint16_t pixel_color = (glyph[row] & mask) ? color : b_color;
            for (uint8_t sy = 0; sy < scale; sy++) {
                for (uint8_t sx = 0; sx < scale; sx++) {
                    uint16_t px = column * scale + sx;
                    uint16_t py = row * scale + sy;
                    uint32_t offset = (py * scaled_width + px) * 2u;

                    glyph_buffer[offset] =
                        (uint8_t)(pixel_color >> 8); // high byte
                    glyph_buffer[offset + 1u] =
                        (uint8_t)(pixel_color & 0xFFu); // low byte
                }
            }
        }
    }

    display_blit(x, y, scaled_width, scaled_height, glyph_buffer);
}

void font_draw_string(uint16_t x, uint16_t y, const char *string,
                      uint16_t color, uint16_t b_color, uint8_t scale) {
    if (scale == 0) {
        return;
    }
    size_t index = 0u;
    uint32_t adv = 0u;

    while (string[index] != '\0') {
        uint32_t char_x = (uint32_t)x + adv;
        uint32_t char_width = 6u * scale;

        if (char_x + char_width > DISPLAY_WIDTH) {
            return;
        }
        if ((uint32_t)y + 7u * scale > DISPLAY_HEIGHT) {
            return;
        }

        font_draw_char(x + adv, y, string[index], color, b_color, scale);
        adv += 6u * scale;
        index++;
    }
}
