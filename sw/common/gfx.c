/*
 * gfx.c -- Fungsi gambar, teks bitmap 1-bit (identik di PC & FPGA), dan keyboard.
 * Menggunakan font 3x5 (font.h) tanpa antialiasing agar tajam dan tidak pecah
 * saat diperbesar 4x (640x480) di proyektor VGA.
 */
#include "hal.h"
#include "hal_internal.h"
#include "font.h"

/* ---- Gambar ---------------------------------------------------------------- */

void fb_clear(uint8_t c)
{
#ifdef HAL_PC
    hal_text_reset();
#endif
    uint32_t v = c * 0x01010101u;
    volatile uint32_t *p = (volatile uint32_t *)hal_fb;
    for (int i = 0; i < SCREEN_W * SCREEN_H / 4; i++)
        p[i] = v;
}

void fb_pixel(int x, int y, uint8_t c)
{
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H)
        hal_fb[y * SCREEN_W + x] = c;
}

uint8_t fb_get(int x, int y)
{
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H)
        return hal_fb[y * SCREEN_W + x];
    return 0;
}

void fb_rect(int x, int y, int w, int h, uint8_t c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;
    volatile uint8_t *row = hal_fb + y * SCREEN_W + x;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++)
            row[i] = c;
        row += SCREEN_W;
    }
}

void fb_frame(int x, int y, int w, int h, uint8_t c)
{
    fb_rect(x, y, w, 1, c);
    fb_rect(x, y + h - 1, w, 1, c);
    fb_rect(x, y, 1, h, c);
    fb_rect(x + w - 1, y, 1, h, c);
}

void fb_sprite(int x, int y, const uint8_t *rows, int w, int h, uint8_t c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            if (rows[j] & (0x80 >> i))
                fb_pixel(x + i, y + j, c);
}

/* ---- Teks Bitmap 3x5 (Tajam & Anti-Dempet untuk Proyektor) ----------------- */

#define CHAR_ADVANCE   4  /* 3 px glyph + 1 px jarak antar-huruf */
#define SPACE_ADVANCE  5  /* spasi antar-kata lega (total jeda 6 px visual) */

static int draw_glyph_3x5(int x, int y, char ch, uint8_t color, int scale)
{
    uint16_t bits;

    if (ch == ' ')
        return SPACE_ADVANCE;

    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if ((unsigned char)ch < FONT_FIRST || (unsigned char)ch > FONT_LAST)
        ch = '?';

    bits = font3x5[(unsigned char)ch - FONT_FIRST];

    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (bits & (1u << (row * 3 + (2 - col)))) {
                if (scale == 1) {
                    fb_pixel(x + col, y + row, color);
                } else {
                    fb_rect(x + col * scale, y + row * scale,
                            scale, scale, color);
                }
            }
        }
    }
    return CHAR_ADVANCE;
}

void fb_text_big(int x, int y, const char *s, uint8_t c, int scale)
{
    int x0 = x;
    if (scale < 1) scale = 1;
    for (; *s; s++) {
        if (*s == '\n') {
            x = x0;
            y += 7 * scale;
            continue;
        }
        x += draw_glyph_3x5(x, y, *s, c, scale) * scale;
    }
}

void fb_text(int x, int y, const char *s, uint8_t c)
{
    fb_text_big(x, y, s, c, 1);
}

int fb_text_width(const char *s, int scale)
{
    int max_w = 0;
    int cur_w = 0;
    char last = 0;

    if (scale < 1) scale = 1;
    while (*s) {
        if (*s == '\n') {
            if (cur_w > 0 && last != ' ') cur_w--;
            if (cur_w > max_w) max_w = cur_w;
            cur_w = 0;
            last = 0;
            s++;
            continue;
        }
        cur_w += (*s == ' ') ? SPACE_ADVANCE : CHAR_ADVANCE;
        last = *s++;
    }
    if (cur_w > 0 && last != ' ') cur_w--;
    if (cur_w > max_w) max_w = cur_w;
    return max_w * scale;
}

void fb_number(int x, int y, int n, uint8_t c)
{
    char buf[12];
    int i = 11;
    unsigned u = n < 0 ? (unsigned)(-n) : (unsigned)n;
    buf[i] = 0;
    do { buf[--i] = (char)('0' + (u % 10)); u /= 10; } while (u);
    if (n < 0) buf[--i] = '-';
    fb_text(x, y, &buf[i], c);
}

void fb_hex(int x, int y, uint32_t v, int digits, uint8_t c)
{
    char buf[9];
    if (digits < 1) digits = 1;
    if (digits > 8) digits = 8;
    for (int i = digits - 1; i >= 0; i--) {
        int d = (int)(v & 0xFu);
        buf[i] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        v >>= 4;
    }
    buf[digits] = 0;
    fb_text(x, y, buf, c);
}

/* ---- Keyboard ----------------------------------------------------------------- */

uint32_t hal_keys_now[8];
uint32_t hal_keys_prev[8];

int key_down(int key)
{
    key &= 0xFF;
    return (int)((hal_keys_now[key >> 5] >> (key & 31)) & 1u);
}

int key_pressed(int key)
{
    key &= 0xFF;
    return (int)(((hal_keys_now[key >> 5] & ~hal_keys_prev[key >> 5]) >> (key & 31)) & 1u);
}

/* Tandai tombol board sebagai tombol keyboard (dipanggil oleh HAL platform) */
void hal_merge_buttons(uint32_t btn)
{
    static const uint8_t map[5] = { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER };
    for (int i = 0; i < 5; i++)
        if (btn & (1u << i))
            hal_keys_now[map[i] >> 5] |= 1u << (map[i] & 31);
    if (btn & 0x10)
        hal_keys_now[KEY_SPACE >> 5] |= 1u << (KEY_SPACE & 31);
}

/* ---- 7-segment ------------------------------------------------------------------ */

void score_show(int a, int b)
{
    if (a < 0) a = 0;
    if (a > 99) a = 99;
    if (b < 0) b = 0;
    if (b > 99) b = 99;
    seg7_hex((uint16_t)(((a / 10) << 12) | ((a % 10) << 8) | ((b / 10) << 4) | (b % 10)));
}