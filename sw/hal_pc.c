/*
 * hal_pc.c -- Implementasi HAL untuk laptop (x86) memakai SDL2
 *
 * Game yang sama berjalan di jendela SDL2 berskala dari framebuffer 160x120.
 * F11 atau Alt+Enter mengubah mode jendela/fullscreen desktop.
 *
 * Variabel lingkungan (opsional):
 *   HAL_FRAMES=N         keluar otomatis setelah N frame
 *   HAL_SCREENSHOT=f.ppm simpan isi layar saat keluar (format PPM)
 *   HAL_FULLSCREEN=1     mulai langsung dalam fullscreen desktop
 * Tombol F12 menyimpan tangkapan layar ke screenshot.ppm (untuk laporan).
 */
#define SDL_MAIN_HANDLED          /* main() milik program sendiri, bukan SDL_main */
#include <SDL.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hal.h"
#include "hal_internal.h"

static uint8_t fb_buf[SCREEN_W * SCREEN_H] __attribute__((aligned(4)));
volatile uint8_t *const hal_fb = fb_buf;

static SDL_Window   *win;
static SDL_Renderer *ren;
static SDL_Texture  *tex;
static uint32_t frames, max_frames, next_tick;
static uint32_t last_evt;
static int is_fullscreen;

#define HAL_TEXT_MAX       40
#define HAL_TEXT_CAP       64
#define FONT_CACHE_SLOTS   8
#define FONT_BASE_SIZE     8  /* Samakan tinggi logis dengan glyph sans-serif FPGA (8 px). */

typedef struct {
    int x, y, scale;
    uint8_t color;
    char text[HAL_TEXT_CAP];
    SDL_Texture *texture;
    SDL_Rect source;
    int dirty;
} hal_text_command;

typedef struct {
    int size;
    TTF_Font *font;
} font_cache_entry;

static hal_text_command text_commands[HAL_TEXT_MAX];
static unsigned text_count;
static TTF_Font *font_measure;
static font_cache_entry font_cache[FONT_CACHE_SLOTS];
static unsigned font_cache_next;
static char font_path[260];
static int last_font_zoom_q;

static void update_window_title(void)
{
    char title[80];
    /* Tampilan 7-segment hanya ada pada perangkat Basys 3 fisik.
       Jendela PC tidak menampilkan nilai diagnostik keyboard atau skor 7-seg. */
    snprintf(title, sizeof title, "SNAKE EVOLUTION  |  F11: %s",
             is_fullscreen ? "WINDOWED" : "FULLSCREEN");
    SDL_SetWindowTitle(win, title);
}

/* Pemetaan kode PS/2 (keys.h) <-> SDL_Scancode */
static const struct { uint8_t key; SDL_Scancode sc; } keymap[] = {
    {KEY_A, SDL_SCANCODE_A}, {KEY_B, SDL_SCANCODE_B}, {KEY_C, SDL_SCANCODE_C},
    {KEY_D, SDL_SCANCODE_D}, {KEY_E, SDL_SCANCODE_E}, {KEY_F, SDL_SCANCODE_F},
    {KEY_G, SDL_SCANCODE_G}, {KEY_H, SDL_SCANCODE_H}, {KEY_I, SDL_SCANCODE_I},
    {KEY_J, SDL_SCANCODE_J}, {KEY_K, SDL_SCANCODE_K}, {KEY_L, SDL_SCANCODE_L},
    {KEY_M, SDL_SCANCODE_M}, {KEY_N, SDL_SCANCODE_N}, {KEY_O, SDL_SCANCODE_O},
    {KEY_P, SDL_SCANCODE_P}, {KEY_Q, SDL_SCANCODE_Q}, {KEY_R, SDL_SCANCODE_R},
    {KEY_S, SDL_SCANCODE_S}, {KEY_T, SDL_SCANCODE_T}, {KEY_U, SDL_SCANCODE_U},
    {KEY_V, SDL_SCANCODE_V}, {KEY_W, SDL_SCANCODE_W}, {KEY_X, SDL_SCANCODE_X},
    {KEY_Y, SDL_SCANCODE_Y}, {KEY_Z, SDL_SCANCODE_Z},
    {KEY_0, SDL_SCANCODE_0}, {KEY_1, SDL_SCANCODE_1}, {KEY_2, SDL_SCANCODE_2},
    {KEY_3, SDL_SCANCODE_3}, {KEY_4, SDL_SCANCODE_4}, {KEY_5, SDL_SCANCODE_5},
    {KEY_6, SDL_SCANCODE_6}, {KEY_7, SDL_SCANCODE_7}, {KEY_8, SDL_SCANCODE_8},
    {KEY_9, SDL_SCANCODE_9},
    {KEY_SPACE, SDL_SCANCODE_SPACE}, {KEY_ENTER, SDL_SCANCODE_RETURN},
    {KEY_ESC, SDL_SCANCODE_ESCAPE}, {KEY_BACKSPACE, SDL_SCANCODE_BACKSPACE},
    {KEY_TAB, SDL_SCANCODE_TAB}, {KEY_LSHIFT, SDL_SCANCODE_LSHIFT},
    {KEY_RSHIFT, SDL_SCANCODE_RSHIFT}, {KEY_LCTRL, SDL_SCANCODE_LCTRL},
    {KEY_LALT, SDL_SCANCODE_LALT}, {KEY_MINUS, SDL_SCANCODE_MINUS},
    {KEY_EQUAL, SDL_SCANCODE_EQUALS}, {KEY_COMMA, SDL_SCANCODE_COMMA},
    {KEY_PERIOD, SDL_SCANCODE_PERIOD}, {KEY_SLASH, SDL_SCANCODE_SLASH},
    {KEY_F1, SDL_SCANCODE_F1}, {KEY_F2, SDL_SCANCODE_F2},
    {KEY_F3, SDL_SCANCODE_F3}, {KEY_F4, SDL_SCANCODE_F4},
    {KEY_UP, SDL_SCANCODE_UP}, {KEY_DOWN, SDL_SCANCODE_DOWN},
    {KEY_LEFT, SDL_SCANCODE_LEFT}, {KEY_RIGHT, SDL_SCANCODE_RIGHT},
    {KEY_RCTRL, SDL_SCANCODE_RCTRL}, {KEY_RALT, SDL_SCANCODE_RALT},
    {KEY_HOME, SDL_SCANCODE_HOME}, {KEY_END, SDL_SCANCODE_END},
    {KEY_PGUP, SDL_SCANCODE_PAGEUP}, {KEY_PGDN, SDL_SCANCODE_PAGEDOWN},
    {KEY_DELETE, SDL_SCANCODE_DELETE},
    {KEY_KP8, SDL_SCANCODE_KP_8}, {KEY_KP2, SDL_SCANCODE_KP_2},
    {KEY_KP4, SDL_SCANCODE_KP_4}, {KEY_KP6, SDL_SCANCODE_KP_6},
};

static void draw_composite(void);

/* Samakan format KEYEVT PC dengan key_state.vhd di FPGA. */
static void record_key_event(SDL_Scancode scancode, int released)
{
    for (size_t i = 0; i < sizeof keymap / sizeof keymap[0]; i++) {
        if (keymap[i].sc == scancode) {
            uint32_t count = (last_evt >> 16) + 1u;
            uint32_t code = (uint32_t)(keymap[i].key & 0x7Fu);

            if (keymap[i].key & 0x80u) code |= 0x100u; /* extended: E0 */
            if (released) code |= 0x200u;              /* release: F0 */
            last_evt = (count << 16) | code;
            return;
        }
    }
}

static void save_ppm(const char *path)
{
    int width = SCREEN_W, height = SCREEN_H;
    uint8_t *pixels = NULL;
    FILE *f;
    int pitch;

    /* Render ulang ke backbuffer, lalu baca sebelum SDL_RenderPresent. */
    if (ren) draw_composite();
    if (ren && SDL_GetRendererOutputSize(ren, &width, &height) == 0) {
        pitch = width * 3;
        pixels = (uint8_t *)malloc((size_t)pitch * (size_t)height);
        if (pixels && SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_RGB24,
                                           pixels, pitch) != 0) {
            free(pixels);
            pixels = NULL;
        }
    }

    f = fopen(path, "wb");
    if (!f) {
        free(pixels);
        return;
    }

    if (pixels) {
        fprintf(f, "P6\n%d %d\n255\n", width, height);
        fwrite(pixels, 1, (size_t)width * (size_t)height * 3u, f);
        free(pixels);
    } else {
        /* Fallback bila pembacaan renderer gagal. */
        fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
            uint8_t p = fb_buf[i];
            uint8_t rgb[3] = {
                (uint8_t)(((p >> 5) & 7) * 255 / 7),
                (uint8_t)(((p >> 2) & 7) * 255 / 7),
                (uint8_t)((p & 3) * 255 / 3)
            };
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
    if (ren) SDL_RenderPresent(ren);
    printf("tangkapan layar disimpan: %s\n", path);
}

static void quit(void)
{
    const char *shot = getenv("HAL_SCREENSHOT");
    if (shot) save_ppm(shot);

    for (unsigned i = 0; i < text_count; i++) {
        if (text_commands[i].texture)
            SDL_DestroyTexture(text_commands[i].texture);
        text_commands[i].texture = NULL;
    }
    for (unsigned i = 0; i < FONT_CACHE_SLOTS; i++) {
        if (font_cache[i].font)
            TTF_CloseFont(font_cache[i].font);
        font_cache[i].font = NULL;
    }
    if (font_measure) {
        TTF_CloseFont(font_measure);
        font_measure = NULL;
    }
    TTF_Quit();
    SDL_Quit();
    exit(0);
}

static int open_system_font(void)
{
    const char *env_font = getenv("HAL_FONT_FILE");
    static const char *candidates[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        NULL
    };

    if (env_font && *env_font) {
        TTF_Font *font = TTF_OpenFont(env_font, FONT_BASE_SIZE);
        if (font) {
            snprintf(font_path, sizeof font_path, "%s", env_font);
            font_measure = font;
            return 1;
        }
    }

    for (int i = 0; candidates[i]; i++) {
        TTF_Font *font = TTF_OpenFont(candidates[i], FONT_BASE_SIZE);
        if (font) {
            snprintf(font_path, sizeof font_path, "%s", candidates[i]);
            font_measure = font;
            return 1;
        }
    }
    return 0;
}

static TTF_Font *font_for_size(int size)
{
    unsigned slot;

    if (size < 6) size = 6;
    for (unsigned i = 0; i < FONT_CACHE_SLOTS; i++)
        if (font_cache[i].font && font_cache[i].size == size)
            return font_cache[i].font;

    slot = font_cache_next++ % FONT_CACHE_SLOTS;
    if (font_cache[slot].font)
        TTF_CloseFont(font_cache[slot].font);
    font_cache[slot].font = TTF_OpenFont(font_path, size);
    font_cache[slot].size = size;
    if (font_cache[slot].font)
        TTF_SetFontHinting(font_cache[slot].font, TTF_HINTING_NORMAL);
    return font_cache[slot].font;
}

void hal_text_reset(void)
{
    for (unsigned i = 0; i < text_count; i++) {
        if (text_commands[i].texture)
            SDL_DestroyTexture(text_commands[i].texture);
        text_commands[i].texture = NULL;
    }
    text_count = 0;
}

void hal_text_submit(int x, int y, const char *s, uint8_t color, int scale)
{
    unsigned i;
    hal_text_command *cmd = NULL;
    char normalized[HAL_TEXT_CAP];
    size_t n = 0;

    if (!s) return;
    if (scale < 1) scale = 1;

    while (*s && n + 1 < sizeof normalized) {
        char ch = *s++;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        normalized[n++] = ch;
    }
    normalized[n] = 0;

    for (i = 0; i < text_count; i++) {
        if (text_commands[i].x == x && text_commands[i].y == y &&
            text_commands[i].scale == scale) {
            cmd = &text_commands[i];
            break;
        }
    }

    if (!cmd) {
        if (text_count >= HAL_TEXT_MAX)
            return;
        cmd = &text_commands[text_count++];
        memset(cmd, 0, sizeof *cmd);
        cmd->x = x;
        cmd->y = y;
        cmd->scale = scale;
        cmd->dirty = 1;
    }

    if (cmd->color == color && strcmp(cmd->text, normalized) == 0 &&
        cmd->texture && !cmd->dirty)
        return;

    if (cmd->texture) {
        SDL_DestroyTexture(cmd->texture);
        cmd->texture = NULL;
    }
    snprintf(cmd->text, sizeof cmd->text, "%s", normalized);
    cmd->color = color;
    cmd->dirty = 1;
}

int hal_text_measure(const char *s)
{
    char normalized[HAL_TEXT_CAP];
    size_t n = 0;
    int width = 0, height = 0;

    if (!s || !font_measure) return 0;
    while (*s && n + 1 < sizeof normalized) {
        char ch = *s++;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        normalized[n++] = ch;
    }
    normalized[n] = 0;
    if (TTF_SizeUTF8(font_measure, normalized, &width, &height) != 0)
        return 0;
    return width;
}

static SDL_Color rgb332_to_sdl(uint8_t p)
{
    SDL_Color c;
    c.r = (Uint8)(((p >> 5) & 7) * 255 / 7);
    c.g = (Uint8)(((p >> 2) & 7) * 255 / 7);
    c.b = (Uint8)((p & 3) * 255 / 3);
    c.a = 255;
    return c;
}

static void build_text_texture(hal_text_command *cmd, float zoom)
{
    int font_size = (int)(FONT_BASE_SIZE * cmd->scale * zoom + 0.5f);
    TTF_Font *font;
    SDL_Surface *surface;
    SDL_Surface *argb_surface;
    SDL_Color color;
    int min_x, min_y, max_x, max_y;

    if (cmd->texture) {
        SDL_DestroyTexture(cmd->texture);
        cmd->texture = NULL;
    }
    cmd->dirty = 0;

    font = font_for_size(font_size);
    if (!font) {
        fprintf(stderr, "TTF_OpenFont gagal (%d px): %s\n", font_size, TTF_GetError());
        return;
    }

    color = rgb332_to_sdl(cmd->color);
    surface = TTF_RenderUTF8_Blended(font, cmd->text, color);
    if (!surface) {
        fprintf(stderr, "TTF_RenderUTF8_Blended gagal: %s\n", TTF_GetError());
        return;
    }
    argb_surface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(surface);
    surface = argb_surface;
    if (!surface) {
        fprintf(stderr, "Konversi surface font ke ARGB8888 gagal: %s\n", SDL_GetError());
        return;
    }

    min_x = surface->w;
    min_y = surface->h;
    max_x = -1;
    max_y = -1;
    if (SDL_MUSTLOCK(surface)) SDL_LockSurface(surface);
    for (int y = 0; y < surface->h; y++) {
        const Uint32 *row = (const Uint32 *)((const Uint8 *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < surface->w; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(row[x], surface->format, &r, &g, &b, &a);
            if (a > 8) {
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }
    if (SDL_MUSTLOCK(surface)) SDL_UnlockSurface(surface);

    if (max_x >= min_x && max_y >= min_y) {
        cmd->texture = SDL_CreateTextureFromSurface(ren, surface);
        if (cmd->texture) {
            SDL_SetTextureBlendMode(cmd->texture, SDL_BLENDMODE_BLEND);
            cmd->source.x = min_x;
            cmd->source.y = min_y;
            cmd->source.w = max_x - min_x + 1;
            cmd->source.h = max_y - min_y + 1;
        }
    }
    SDL_FreeSurface(surface);
}

static void render_text_commands(const SDL_Rect *viewport, float zoom)
{
    int zoom_q = (int)(zoom * 100.0f + 0.5f);
    if (zoom_q != last_font_zoom_q) {
        for (unsigned i = 0; i < text_count; i++) {
            if (text_commands[i].texture) {
                SDL_DestroyTexture(text_commands[i].texture);
                text_commands[i].texture = NULL;
            }
            text_commands[i].dirty = 1;
        }
        last_font_zoom_q = zoom_q;
    }

    for (unsigned i = 0; i < text_count; i++) {
        hal_text_command *cmd = &text_commands[i];
        SDL_Rect dst;

        if (cmd->dirty || !cmd->texture)
            build_text_texture(cmd, zoom);
        if (!cmd->texture) continue;

        dst.x = viewport->x + (int)(cmd->x * zoom + 0.5f) + cmd->source.x;
        dst.y = viewport->y + (int)(cmd->y * zoom + 0.5f) + cmd->source.y;
        dst.w = cmd->source.w;
        dst.h = cmd->source.h;
        SDL_RenderCopy(ren, cmd->texture, &cmd->source, &dst);
    }
}

void hal_init(void)
{
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init gagal: %s\n", SDL_GetError());
        exit(1);
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "SDL_ttf gagal diinisialisasi: %s\n", TTF_GetError());
        exit(1);
    }
    if (!open_system_font()) {
        fprintf(stderr, "Font Windows tidak ditemukan. Atur HAL_FONT_FILE ke file TTF/OTF yang tersedia.\n");
        exit(1);
    }
    TTF_SetFontHinting(font_measure, TTF_HINTING_NORMAL);

    /* Framebuffer tetap tajam; teks TrueType digambar terpisah pada resolusi jendela. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    win = SDL_CreateWindow("SNAKE EVOLUTION  |  F11: FULLSCREEN",
                           SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           SCREEN_W * 5, SCREEN_H * 5,
                           SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!win) {
        fprintf(stderr, "SDL gagal membuat jendela: %s\n", SDL_GetError());
        exit(1);
    }
    ren = SDL_CreateRenderer(win, -1, 0);
    if (!ren) {
        fprintf(stderr, "SDL gagal membuat renderer: %s\n", SDL_GetError());
        exit(1);
    }
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
    if (!tex) {
        fprintf(stderr, "SDL gagal membuat texture: %s\n", SDL_GetError());
        exit(1);
    }
    {
        const char *fs = getenv("HAL_FULLSCREEN");
        if (fs && atoi(fs) != 0) {
            if (SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP) == 0)
                is_fullscreen = 1;
        }
    }
    update_window_title();
    const char *mf = getenv("HAL_FRAMES");
    max_frames = mf ? (uint32_t)atoi(mf) : 0;
    srand((unsigned)SDL_GetTicks() ^ 0x5EED);
    next_tick = SDL_GetTicks();
}

static void draw_composite(void)
{
    static uint32_t pix[SCREEN_W * SCREEN_H];
    int out_w = SCREEN_W * 5;
    int out_h = SCREEN_H * 5;
    float zoom;
    SDL_Rect viewport;

    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint8_t p = fb_buf[i];
        uint32_t r = ((p >> 5) & 7) * 255 / 7;
        uint32_t g = ((p >> 2) & 7) * 255 / 7;
        uint32_t b = (p & 3) * 255 / 3;
        pix[i] = 0xFF000000u | (r << 16) | (g << 8) | b;
    }
    SDL_UpdateTexture(tex, NULL, pix, SCREEN_W * 4);

    if (SDL_GetRendererOutputSize(ren, &out_w, &out_h) != 0) {
        out_w = SCREEN_W * 5;
        out_h = SCREEN_H * 5;
    }
    zoom = (float)out_w / (float)SCREEN_W;
    if ((float)out_h / (float)SCREEN_H < zoom)
        zoom = (float)out_h / (float)SCREEN_H;

    viewport.w = (int)(SCREEN_W * zoom + 0.5f);
    viewport.h = (int)(SCREEN_H * zoom + 0.5f);
    viewport.x = (out_w - viewport.w) / 2;
    viewport.y = (out_h - viewport.h) / 2;

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, NULL, &viewport);
    render_text_commands(&viewport, zoom);
}

static void present(void)
{
    draw_composite();
    SDL_RenderPresent(ren);
}

void wait_vsync(void)
{
    present();

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) quit();
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            if (e.key.keysym.scancode == SDL_SCANCODE_F12)
                save_ppm("screenshot.ppm");
            if (e.key.keysym.scancode == SDL_SCANCODE_F11 ||
                (e.key.keysym.scancode == SDL_SCANCODE_RETURN &&
                 (e.key.keysym.mod & KMOD_ALT))) {
                Uint32 target = is_fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP;
                if (SDL_SetWindowFullscreen(win, target) == 0) {
                    is_fullscreen = !is_fullscreen;
                    update_window_title();
                } else {
                    fprintf(stderr, "Gagal mengubah fullscreen: %s\n", SDL_GetError());
                }
                continue;
            }
            record_key_event(e.key.keysym.scancode, 0);
        } else if (e.type == SDL_KEYUP) {
            record_key_event(e.key.keysym.scancode, 1);
        }
    }

    /* jaga 60 FPS */
    next_tick += 17;
    uint32_t now = SDL_GetTicks();
    if ((int32_t)(next_tick - now) > 0) SDL_Delay(next_tick - now);
    else next_tick = now;

    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    for (int i = 0; i < 8; i++) {
        hal_keys_prev[i] = hal_keys_now[i];
        hal_keys_now[i] = 0;
    }
    for (size_t i = 0; i < sizeof keymap / sizeof keymap[0]; i++)
        if (ks[keymap[i].sc])
            hal_keys_now[keymap[i].key >> 5] |= 1u << (keymap[i].key & 31);

    frames++;
    if (max_frames && frames >= max_frames) quit();
}

uint32_t frame_count(void) { return frames; }

/* Timer di PC: perkiraan siklus pada 25 MHz dari jam resolusi tinggi (bukan CPU RISC-V). */
static uint64_t cycle_t0;
uint32_t cycle_count(void)
{
    double s = (double)(SDL_GetPerformanceCounter() - cycle_t0) / (double)SDL_GetPerformanceFrequency();
    return (uint32_t)(uint64_t)(s * 25000000.0);
}
void cycle_reset(void) { cycle_t0 = SDL_GetPerformanceCounter(); }
uint16_t rand16(void)      { return (uint16_t)(rand() & 0xFFFF); }
uint32_t key_last_event(void) { return last_evt; }
uint16_t sw_read(void)     { return 0; }

void seg7_hex(uint16_t v)
{
    /* Tidak disimulasikan di judul/jendela PC. Nilai ini hanya dikirim ke
       periferal 7-segment pada HAL RISC-V (hal_rv.c / Basys 3). */
    (void)v;
}

void led_set(uint16_t v) { (void)v; }
