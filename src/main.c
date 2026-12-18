/* main.c - UW2 port window on SDL3 (C11).
 *
 * Features of this step:
 *   --dat FILE --index N     frame from GRAPH.DAT with its own decoder (uw2_img.c)
 *   --frame FILE.bmp         frame from BMP (debugging)
 *   --text FILE --text-width W --text-kind K --record N
 *                            text from the bank (uw2_text.c), drawn with the built-in
 *                            SDL3 font; space/arrow keys page through records
 *   --dump FILE.bmp          write the frame to BMP
 *   --frames N               exit after N frames (for automated runs)
 *   --no-window              no window (dump only)
 *
 * The port is deliberately in C (the original is C, MSC 6.00A), no STL.
 */
#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uw2_common.h"
#include "uw2_arch.h"
#include "uw2_font.h"
#include "uw2_img.h"
#include "uw2_kao.h"
#include "uw2_item.h"
#include "uw2_building.h"
#include "uw2_bldact.h"
#include "uw2_seamap.h"
#include "uw2_kbd.h"
#include "uw2_palette.h"
#include "uw2_platform.h"
#include "uw2_menu.h"
#include "uw2_yesno.h"
#include "uw2_newgame.h"
#include "uw2_nameentry.h"
#include "uw2_world.h"
#include "uw2_newparty.h"
#include "uw2_portmap.h"
#include "uw2_save.h"
#include "uw2_savegame.h"
#include "uw2_fleetinfo.h"
#include "uw2_shipinfo.h"
#include "uw2_matecard.h"
#include "uw2_heroinfo.h"
#include "uw2_crewlist.h"
#include "uw2_scrap.h"
#include "uw2_transfer.h"
#include "uw2_list.h"
#include "uw2_journal.h"
#include "uw2_info.h"
#include "uw2_portpanel.h"
#include "uw2_loadsave.h"
#include "uw2_portmenu.h"
#include "uw2_char.h"
#include "uw2_citizen.h"
#include "uw2_splash.h"
#include "uw2_text.h"
#include "uw2_dialog.h"
#include "uw2_panel.h"
#include "uw2_select.h"
#include "uw2_vm.h"

typedef struct {
    int width;
    int height;
    uint8_t *rgb;     /* RGB24 */
} frame_rgb;

static void frame_rgb_free(frame_rgb *f) {
    free(f->rgb);
    f->rgb = NULL;
    f->width = 0;
    f->height = 0;
}

/* Game font from the MAIN.EXE image (see uw2_font.h: DS:8659, 8x16 glyph). */
static int load_game_font(const char *exe_path, size_t image_offset, uw2_font *font,
                          uw2_err *err) {
    uw2_buf file = {0};
    if (!uw2_read_file(exe_path, &file, err)) return 0;
    if (file.size < UW2_IMAGE_OFFSET) {
        uw2_err_set(err, "%s: file shorter than image", exe_path);
        uw2_buf_free(&file);
        return 0;
    }
    const int ok = uw2_font_load(file.data + UW2_IMAGE_OFFSET, file.size - UW2_IMAGE_OFFSET,
                                 image_offset, font, err);
    uw2_buf_free(&file);
    return ok;
}

/* Read a decimal number from the control code ESC X nn. */
static unsigned read_code_number(const char *text, uint32_t len, uint32_t *pos,
                                 unsigned fallback) {
    unsigned value = 0;
    int digits = 0;
    while (*pos < len && text[*pos] >= '0' && text[*pos] <= '9' && digits < 3) {
        value = value * 10u + (unsigned)(text[*pos] - '0');
        ++*pos;
        ++digits;
    }
    return digits ? value : fallback;
}

/* Substitutions in game text (JohanLi, dialog-system/scripts/REVERSE_ENGINEERING.md):
     $n      - player's first name, $s - last name;
     $dNN    - script variable NN (two digits) as a decimal number;
     $rNN    - string referenced by variable NN;
     |Label|\n at the beginning - speaker metadata, not output into the body.
   Expand into a buffer, copy ESC sequences as is. */
static const char *g_player_first = "";
static const char *g_player_last = "";
static const char *g_var_str[100];
static const char *g_var_num[100];

static void expand_text(const char *src, uint32_t len, char *dst, size_t cap) {
    size_t out = 0;
    uint32_t pos = 0;

    if (len > 1 && src[0] == '|') {
        uint32_t close = 1;
        while (close < len && src[close] != '|') ++close;
        if (close < len) {
            pos = close + 1;
            if (pos < len && src[pos] == '\n') ++pos;
        }
    }

    while (pos < len && out + 1 < cap) {
        const unsigned char ch = (unsigned char)src[pos];
        if (ch == '$' && pos + 1 < len) {
            const char code = src[pos + 1];
            if (code == 'n' || code == 's') {
                const char *rep = (code == 'n') ? g_player_first : g_player_last;
                for (const char *q = rep; *q && out + 1 < cap; ++q) dst[out++] = *q;
                pos += 2;
                continue;
            }
            if ((code == 'd' || code == 'r') && pos + 3 < len
                && src[pos + 2] >= '0' && src[pos + 2] <= '9'
                && src[pos + 3] >= '0' && src[pos + 3] <= '9') {
                const int index = (src[pos + 2] - '0') * 10 + (src[pos + 3] - '0');
                const char *rep = (code == 'd') ? g_var_num[index] : g_var_str[index];
                if (rep) {
                    for (const char *q = rep; *q && out + 1 < cap; ++q) dst[out++] = *q;
                    pos += 4;
                    continue;
                }
            }
        }
        dst[out++] = (char)ch;
        ++pos;
    }
    dst[out] = 0;
}

/* Draw a text bank record in the game font.
   Game control codes supported (JohanLi, ports.md §Text and font):
   ESC C n — color (palette index), ESC F n — style (1 bold, 4 shadow),
   other ESC sequences are skipped. Default style is bold.
   pal == NULL: all text white, no color changes. */
static void draw_bank_record(const uw2_font *font, frame_rgb *f, const uw2_text_bank *bank,
                             size_t record, const uint8_t (*pal)[3], int left, int top) {
    if (!bank || record >= bank->rec_count || !f->rgb) return;
    const uw2_text_record *rec = &bank->recs[record];
    int cx = left;
    int cy = top;

    for (uint32_t k = 0; k < rec->count; ++k) {
        const char *raw = uw2_text_at(bank, record, k);
        const uint32_t raw_len = bank->strs[rec->first + k].len;
        char expanded[512];
        expand_text(raw, raw_len, expanded, sizeof expanded);
        const char *text = expanded;
        const uint32_t len = (uint32_t)strlen(expanded);
        unsigned color = 7;                       /* as in the game: text in color 7 */
        int style = UW2_TEXT_STYLE_BOLD;          /* DS:0x8801 = 1 at start */

        for (uint32_t pos = 0; pos < len;) {
            const unsigned char ch = (unsigned char)text[pos];
            if (ch == 0x1B) {                     /* ESC C n / ESC F n */
                ++pos;
                if (pos >= len) break;
                const char code = text[pos++];
                if (code == 'C') {
                    color = read_code_number(text, len, &pos, color);
                } else if (code == 'F') {
                    style = (int)read_code_number(text, len, &pos, (unsigned)style);
                } else {
                    (void)read_code_number(text, len, &pos, 0);
                }
                continue;
            }
            if (ch == '\n') {
                cx = left;
                cy += UW2_TEXT_LINE_HEIGHT;
                ++pos;
                if (cy + UW2_FONT_H > f->height) return;
                continue;
            }
            ++pos;
            if (ch < 0x20 || ch >= 0x7F) continue;     /* other control codes — skip */
            if (cx + UW2_FONT_W > f->width) {          /* wrap by width */
                cx = left;
                cy += UW2_TEXT_LINE_HEIGHT;
                if (cy + UW2_FONT_H > f->height) return;
            }
            uint8_t r = 255, g = 255, b = 255;
            if (pal) {
                const uint8_t index = (uint8_t)(color & 0x0F);
                r = pal[index][0];
                g = pal[index][1];
                b = pal[index][2];
            }
            uw2_font_draw_char_styled(font, f->rgb, f->width, f->height, cx, cy, ch,
                                      r, g, b, style);
            cx += UW2_FONT_W;
        }
    }
}

/* Sea palette from the MAIN.EXE image (DS:0xA892 + 0x30*n) -> 16 x RGB table.
   If pal == NULL, the frame is drawn in grayscale (handy for checking indices). */
static int load_game_palette(const char *exe_path, int which, uint8_t (*rgb)[3],
                             uw2_err *err) {
    static uint8_t sets[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES];
    uw2_buf file = {0};
    if (!uw2_read_file(exe_path, &file, err)) return 0;
    if (file.size < UW2_IMAGE_OFFSET) {
        uw2_err_set(err, "%s: file shorter than image", exe_path);
        uw2_buf_free(&file);
        return 0;
    }
    const int ok = uw2_palette_load(file.data + UW2_IMAGE_OFFSET,
                                    file.size - UW2_IMAGE_OFFSET,
                                    UW2_PALETTE_IMAGE, &sets, err);
    uw2_buf_free(&file);
    if (!ok) return 0;
    uw2_palette_to_rgb(&sets, which, rgb);
    return 1;
}

/* Frame from the GRAPH*.DAT set: indices -> RGB via the palette (or grayscale). */
static int load_dat_frame(const char *path, int index, const uint8_t (*pal)[3],
                          frame_rgb *out, uw2_err *err) {
    uw2_buf data = {0};
    if (!uw2_read_file(path, &data, err)) return 0;
    uw2_frame image;
    if (!uw2_export_frame(data.data, data.size, index, &image, err)) {
        uw2_buf_free(&data);
        return 0;
    }
    const size_t pixels = (size_t)image.width * (size_t)image.height;
    out->width = image.width;
    out->height = image.height;
    out->rgb = (uint8_t *)malloc(pixels * 3);
    if (!out->rgb) {
        uw2_err_set(err, "not enough memory for frame");
        uw2_frame_free(&image);
        uw2_buf_free(&data);
        return 0;
    }
    for (size_t i = 0; i < pixels; ++i) {
        const uint8_t value = image.pixels[i] & 0x0F;
        if (pal) {
            out->rgb[i * 3 + 0] = pal[value][0];
            out->rgb[i * 3 + 1] = pal[value][1];
            out->rgb[i * 3 + 2] = pal[value][2];
        } else {
            const uint8_t level = (uint8_t)(value * 17);
            out->rgb[i * 3 + 0] = level;
            out->rgb[i * 3 + 1] = level;
            out->rgb[i * 3 + 2] = level;
        }
    }
    uw2_frame_free(&image);
    uw2_buf_free(&data);
    return 1;
}

/* Simple BMP (8-bit indexed) -> RGB24. */
static int load_bmp(const char *path, frame_rgb *out, uw2_err *err) {
    uw2_buf data = {0};
    if (!uw2_read_file(path, &data, err)) return 0;
    if (data.size < 54 || memcmp(data.data, "BM", 2) != 0) {
        uw2_err_set(err, "%s: not a BMP", path);
        uw2_buf_free(&data);
        return 0;
    }
    const uint8_t *h = data.data;
    const uint32_t pixel_offset = (uint32_t)h[10] | ((uint32_t)h[11] << 8)
                                  | ((uint32_t)h[12] << 16) | ((uint32_t)h[13] << 24);
    const int32_t width = (int32_t)((uint32_t)h[18] | ((uint32_t)h[19] << 8)
                                    | ((uint32_t)h[20] << 16) | ((uint32_t)h[21] << 24));
    const int32_t height = (int32_t)((uint32_t)h[22] | ((uint32_t)h[23] << 8)
                                     | ((uint32_t)h[24] << 16) | ((uint32_t)h[25] << 24));
    const uint16_t bpp = (uint16_t)(h[28] | (h[29] << 8));
    const uint32_t colors = (uint32_t)h[46] | ((uint32_t)h[47] << 8)
                            | ((uint32_t)h[48] << 16) | ((uint32_t)h[49] << 24);
    if (bpp != 8 || width <= 0 || height == 0) {
        uw2_err_set(err, "%s: 8-bit indexed BMP required", path);
        uw2_buf_free(&data);
        return 0;
    }
    const uint32_t palette_count = colors ? colors : 256;
    const uint8_t *palette = h + 54;
    if (54 + palette_count * 4 > data.size || pixel_offset > data.size) {
        uw2_err_set(err, "%s: truncated BMP", path);
        uw2_buf_free(&data);
        return 0;
    }
    const int top_down = height < 0;
    const int rows = top_down ? -height : height;
    const size_t stride = (size_t)((width + 3) / 4) * 4;
    if (pixel_offset + stride * (size_t)rows > data.size) {
        uw2_err_set(err, "%s: truncated pixel data", path);
        uw2_buf_free(&data);
        return 0;
    }
    out->width = width;
    out->height = rows;
    out->rgb = (uint8_t *)malloc((size_t)width * (size_t)rows * 3);
    if (!out->rgb) {
        uw2_err_set(err, "not enough memory for BMP");
        uw2_buf_free(&data);
        return 0;
    }
    for (int y = 0; y < rows; ++y) {
        const int src_y = top_down ? y : (rows - 1 - y);
        const uint8_t *line = data.data + pixel_offset + (size_t)src_y * stride;
        uint8_t *dst = out->rgb + (size_t)y * (size_t)width * 3;
        for (int x = 0; x < width; ++x) {
            const uint8_t index = line[x];
            if (index >= palette_count) {
                uw2_err_set(err, "%s: index out of palette range", path);
                uw2_buf_free(&data);
                frame_rgb_free(out);
                return 0;
            }
            const uint8_t *entry = palette + (size_t)index * 4;
            dst[x * 3 + 0] = entry[2];
            dst[x * 3 + 1] = entry[1];
            dst[x * 3 + 2] = entry[0];
        }
    }
    uw2_buf_free(&data);
    return 1;
}

/* Write frame to a 24-bit BMP. */
static int write_bmp24(const char *path, const frame_rgb *f, uw2_err *err) {
    uw2_buf out = {0};
    const size_t stride = (size_t)((f->width * 3 + 3) / 4) * 4;
    const uint32_t payload = (uint32_t)(stride * (size_t)f->height);
    uint8_t header[54] = {'B', 'M'};
    const uint32_t file_size = 54u + payload;
    header[2] = (uint8_t)file_size; header[3] = (uint8_t)(file_size >> 8);
    header[4] = (uint8_t)(file_size >> 16); header[5] = (uint8_t)(file_size >> 24);
    header[10] = 54;
    header[14] = 40;
    header[18] = (uint8_t)f->width; header[19] = (uint8_t)(f->width >> 8);
    header[20] = (uint8_t)(f->width >> 16); header[21] = (uint8_t)(f->width >> 24);
    header[22] = (uint8_t)f->height; header[23] = (uint8_t)(f->height >> 8);
    header[24] = (uint8_t)(f->height >> 16); header[25] = (uint8_t)(f->height >> 24);
    header[26] = 1;
    header[28] = 24;
    header[34] = (uint8_t)payload; header[35] = (uint8_t)(payload >> 8);
    header[36] = (uint8_t)(payload >> 16); header[37] = (uint8_t)(payload >> 24);

    int ok = uw2_buf_push(&out, header, sizeof header) != 0;
    uint8_t pad[3] = {0, 0, 0};
    for (int y = f->height - 1; ok && y >= 0; --y) {
        const uint8_t *src = f->rgb + (size_t)y * (size_t)f->width * 3;
        for (int x = 0; ok && x < f->width; ++x) {
            uint8_t bgr[3] = {src[x * 3 + 2], src[x * 3 + 1], src[x * 3 + 0]};
            ok = uw2_buf_push(&out, bgr, 3) != 0;
        }
        if (ok && stride > (size_t)f->width * 3) {
            ok = uw2_buf_push(&out, pad, stride - (size_t)f->width * 3) != 0;
        }
    }
    if (ok) ok = uw2_write_file(path, out.data, out.size, err);
    uw2_buf_free(&out);
    return ok;
}


/* ------------------------------------------------------------------ */
/* Intro: OPGRAPH.LZW (see uw2_splash.h).                         */
/* ------------------------------------------------------------------ */
static int splash_palette_named(const char *name, const char *exe_path,
                                uint8_t brg[UW2_PALETTE_BYTES], uw2_err *err)
{
    static const struct { const char *name; uint16_t ds; } known[] = {
        {"night", 0xA892u}, {"dawn", 0xA8C2u}, {"day", 0xA8F2u}, {"dusk", 0xA922u},
        {"fog", 0xA952u},   {"title", 0xA680u}, {"info", 0xAB6Eu}, {"panel", 0xAB3Eu},
        {"battle", 0xA0F0u},
    };

    if (strcmp(name, "intro") == 0) {
        uw2_splash_palette_intro(brg);
        return 1;
    }
    /* "open:N" — table N (0..13) from the palette array of OPEN.EXE itself
     * (DS:0x00F8 + N*0x30). N=13 is the one used in the port by
     * default; the others can be compared visually (see splash-intro.md §3). */
    if (strncmp(name, "open:", 5) == 0) {
        uw2_buf exe;
        char alt[512];
        const char *use = exe_path;
        int entry = atoi(name + 5);
        int ok;

        memset(&exe, 0, sizeof(exe));
        /* if MAIN.EXE is given — take OPEN.EXE from the same folder */
        {
            const size_t len = strlen(exe_path);
            if (len >= 8 && strcmp(exe_path + len - 8, "MAIN.EXE") == 0) {
                memcpy(alt, exe_path, len - 8);
                alt[len - 8] = '\0';
                strncat(alt, "OPEN.EXE", sizeof(alt) - strlen(alt) - 1);
                use = alt;
            }
        }
        if (!uw2_read_file(use, &exe, err)) {
            return 0;
        }
        if (exe.size < 0x200) {
            uw2_err_set(err, "%s: image too short", use);
            uw2_buf_free(&exe);
            return 0;
        }
        ok = uw2_splash_palette_from_open(exe.data + 0x200, exe.size - 0x200, entry,
                                          brg, err);
        uw2_buf_free(&exe);
        if (ok) {
            printf("palette: OPEN.EXE record %d (DS:%04X, image %#x) from %s\n", entry,
                   (unsigned)(UW2_OPEN_PALETTE_DS
                              + (unsigned)entry * UW2_PALETTE_BYTES),
                   (unsigned)(UW2_OPEN_DS_OFFSET + UW2_OPEN_PALETTE_DS
                              + (unsigned)entry * UW2_PALETTE_BYTES), use);
        }
        return ok;
    }
    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); ++i) {
        if (strcmp(name, known[i].name) == 0) {
            uw2_buf exe;
            int ok;
            memset(&exe, 0, sizeof(exe));
            if (!uw2_read_file(exe_path, &exe, err)) {
                return 0;
            }
            if (exe.size < 0x5600) {
                uw2_err_set(err, "%s: image too short", exe_path);
                uw2_buf_free(&exe);
                return 0;
            }
            ok = uw2_splash_palette_from_image(exe.data + 0x5600, exe.size - 0x5600,
                                               0x36570u, known[i].ds, brg, err);
            uw2_buf_free(&exe);
            return ok;
        }
    }
    uw2_err_set(err, "unknown intro palette: %s", name);
    return 0;
}

/* Apply the current DAC (16 colors, 0..60) to the frame indices. */
static void splash_render_dac(const uint8_t *canvas, int w, int h,
                              const uint8_t dac[UW2_PALETTE_COLORS][3], uint8_t *rgb)
{
    for (int i = 0; i < w * h; ++i) {
        uint8_t out[3];
        uw2_palette_dac_to_rgb(dac[canvas[i] & 0x0F], out);
        rgb[i * 3 + 0] = out[0];
        rgb[i * 3 + 1] = out[1];
        rgb[i * 3 + 2] = out[2];
    }
}

/* Intro and title — one sequence, as in the game.
 *
 * The order is taken from the `OPEN.EXE` code (`notes/findings/open-intro.md` §2a): procedure
 * `0x7FC9` plays scenes 0..11 from the `DS:0x0774` table, then scene 12 (title) and
 * repeats everything until a key is pressed (`DS:0x49C`). The title says
 * "Hit Any Button" — that is, the title is the wait screen.
 *
 * The port does the same but without an infinite loop: scenes 0..11 advance on their own (each —
 * a fade-in in steps, hold, fade-out), any key jumps
 * straight to the title, the title waits for any key or `title_wait_ms` (so that an automated
 * run without a human reaches the menu), then the screen goes black and control passes to the menu.
 */
static int play_splash(const char *path, const char *pal_name, const char *exe_path,
                       int hold, int pace_ms, int scale, int title_wait_ms)
{
    uw2_err err = {{0}};
    uw2_buf file;
    uw2_splash_playlist pl;
    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t brg_cur[UW2_PALETTE_BYTES];   /* palette currently active (stream) */
    uint8_t canvas[UW2_SCREEN_W * UW2_SCREEN_H];
    uint8_t *rgb = NULL;
    uw2_palette_fade fade;
    uint8_t dac[UW2_PALETTE_COLORS][3];
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    int rc = 1;
    int skip = 0;                       /* end of show (window closed) */
    int want_title = 0;                 /* key: go to the title */
    int scene = 0;
    const int title_scene = UW2_SPLASH_SCENES - 1;

    memset(&file, 0, sizeof(file));
    memset(&pl, 0, sizeof(pl));

    if (!splash_palette_named(pal_name, exe_path, brg, &err)) {
        fprintf(stderr, "palette: %s\n", err.text);
        return 1;
    }
    if (!uw2_read_file(path, &file, &err)) {
        fprintf(stderr, "intro: %s\n", err.text);
        return 1;
    }
    if (!uw2_splash_load(file.data, file.size, &pl, &err)) {
        fprintf(stderr, "intro parse: %s\n", err.text);
        uw2_buf_free(&file);
        return 1;
    }
    printf("intro: %s, frames %lu, scenes %d (0..%d and title %d), palette %s, "
           "hold %d frames\n",
           path, (unsigned long)pl.count, UW2_SPLASH_SCENES, title_scene, title_scene,
           pal_name, hold);
    fflush(stdout);   /* otherwise, when redirected, the log is empty until the process exits */

    rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * UW2_SCREEN_H * 3u);
    if (rgb == NULL) {
        uw2_splash_free(&pl);
        uw2_buf_free(&file);
        return 1;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        free(rgb);
        uw2_splash_free(&pl);
        uw2_buf_free(&file);
        return 1;
    }
    window = SDL_CreateWindow("Uncharted Waters: New Horizons - intro",
                              UW2_SCREEN_W * scale, UW2_SCREEN_H * scale,
                              SDL_WINDOW_RESIZABLE);
    renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                          SDL_TEXTUREACCESS_STATIC, UW2_SCREEN_W,
                                          UW2_SCREEN_H)
                       : NULL;
    if (!window || !renderer || !texture) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        goto cleanup;
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    /* Initial palette of the show — what --splash-palette set; after that it
     * changes by the event stream from the code (`call 0x4BE8` = fade step). */
    memcpy(brg_cur, brg, sizeof brg_cur);

    while (scene < UW2_SPLASH_SCENES && !skip) {
        size_t count;
        int step_ms = 0;
        int end_ms = 0;
        const int is_title = (scene == title_scene);

        if (want_title) {
            /* key on scene 0..11: straight to the title, like «Hit Any Button» */
            scene = title_scene;
            want_title = 0;
        }
        /* Scene timings — from the code: step pause and hold at the end
         * (`mov ax,N; call 0x4608`). Unit multiplier is --splash-pace
         * (40 ms by default), because the timer unit's value has not been
         * measured (splash-intro.md §10); --splash-hold N sets the step pause
         * explicitly, in 30 ms frames. The STEP pace is now taken from the pause of the
         * `WAIT` event itself (there are 1228 of them in the script), and these values are
         * fallback (for a scene without events) and for the hold at the end. */
        {
            int step_unit = 0;
            int end_unit = 0;

            uw2_splash_scene_timing(scene, &step_unit, &end_unit);
            step_ms = step_unit * pace_ms;
            if (step_ms < 100) {
                step_ms = 100;
            }
            if (step_ms > 800) {
                step_ms = 800;
            }
            end_ms = end_unit * pace_ms;
            if (end_ms < 800) {
                end_ms = 800;
            }
            if (end_ms > 4000) {
                end_ms = 4000;
            }
            if (hold >= 0) {
                step_ms = hold * 30;
            }
            if (is_title) {
                end_ms = 0;          /* the title has its own key wait */
            }
        }
        /* Palette, order and rendering method — FROM THE SCENE SCRIPT: each
         * event carries its own path (0x3CE / 0x5063 / 0x28BB / 0x273D /
         * erase), and THE SCENE LOOPS ARE UNROLLED, so sprites move along
         * trajectories and blink as in the game. The script is obtained by EXECUTING
         * the scene code: `& $PY tools\openanim.py --emit-events
         * port\uw2_splash_events.c`; parsing — splash-sprites.md §1-2, §7-8.
         * The former palette-change table (uw2_splash_scene_pal_event) remains
         * for reference — it is checked by splashtest. */
        {
            size_t nev = 0;
            const uw2_splash_event *evs = uw2_splash_scene_events(scene, &nev);
            size_t drawn = 0;
            int pause_unit = 0;
            int presented = 0;

            count = nev;
            memset(canvas, 0, sizeof canvas);   /* the scene starts black */
            for (size_t ei = 0; ei < nev && !skip && !want_title; ++ei) {
                const uw2_splash_event *evt = &evs[ei];
                int present_now = 0;
                int fade_in = 0;
                int delay_ms = 0;

                switch (evt->kind) {
                case UW2_SPLASH_EV_PAUSE:
                    /* `mov ax,N; call 0x4608` — timer target, not drawing */
                    pause_unit = (int)evt->w;
                    break;
                case UW2_SPLASH_EV_WAIT:
                    /* `call 0x4DC7` — end of step: show the screen, wait for the pause.
                     * ONE display and ONE pause per step: previously a step was shown
                     * `step_frames` times AND the pause was multiplied by the same — the scene
                     * stretched into minutes (session 9). */
                    present_now = 1;
                    delay_ms = (hold >= 0) ? (hold * 30) : (pause_unit * pace_ms);
                    if (delay_ms < 8) {
                        delay_ms = 8;
                    }
                    if (delay_ms > 400) {
                        delay_ms = 400;   /* animation step pace */
                    }
                    break;
                case UW2_SPLASH_EV_PALETTE: {
                    char palbuf[32];
                    uint8_t brg_new[UW2_PALETTE_BYTES];

                    (void)snprintf(palbuf, sizeof palbuf, "open:%d",
                                   (int)evt->mode);
                    if (splash_palette_named(palbuf, exe_path, brg_new, &err)) {
                        /* Identical palette (scene 1 calls `0x4BE8` with the same
                         * table in the "flicker" loop) — don't waste fade steps
                         * on it: the picture won't change. */
                        if (memcmp(brg_new, brg_cur, sizeof brg_cur) == 0) {
                            break;
                        }
                        memcpy(brg_cur, brg_new, sizeof brg_cur);
                        printf("  scene %2d: palette -> open:%d (after %u "
                               "frames)\n", scene, (int)evt->mode,
                               (unsigned)drawn);
                        fflush(stdout);
                        present_now = 1;
                        fade_in = 1;      /* palette change manifests in steps */
                    }
                    break;
                }
                default:
                    if (!uw2_splash_draw_event(canvas, UW2_SCREEN_W, UW2_SCREEN_H,
                                              evt, &pl)) {
                        break;
                    }
                    if (evt->kind == UW2_SPLASH_EV_CLEAR
                        || evt->kind == UW2_SPLASH_EV_GRAB
                        || evt->kind == UW2_SPLASH_EV_RESTORE) {
                        break;            /* part of the same step, without pause */
                    }
                    drawn++;
                    if (drawn == 1u) {
                        present_now = 1;
                        fade_in = 1;
                    }
                    break;
                }
                if (!present_now) {
                    continue;
                }
                presented = 1;
                if (fade_in) {
                    /* manifest the frame in fade steps f_097D7 (in the game
                     * `call 0x4BE8` is called in a loop until it finishes) */
                    uw2_palette_fade_init(&fade, brg_cur, NULL);
                    memset(fade.shown, 0, sizeof(fade.shown));
                    for (int k = 0; k <= UW2_PALETTE_FADE_MAX && !skip; ++k) {
                        SDL_Event ev;

                        while (SDL_PollEvent(&ev)) {
                            if (ev.type == SDL_EVENT_QUIT) {
                                skip = 1;
                            } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                                want_title = 1;
                            }
                        }
                        if (want_title) {
                            break;
                        }
                        if (k < UW2_PALETTE_FADE_MAX) {
                            (void)uw2_palette_fade_step(&fade, dac);
                        } else {
                            uw2_palette_write_dac(brg_cur, 0, dac);
                        }
                        splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac,
                                          rgb);
                        SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
                        SDL_RenderClear(renderer);
                        SDL_RenderTexture(renderer, texture, NULL, NULL);
                        SDL_RenderPresent(renderer);
                        SDL_Delay(45);
                    }
                    continue;
                }
                uw2_palette_write_dac(brg_cur, 0, dac);
                splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, rgb);
                SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                {
                    SDL_Event ev;

                    while (SDL_PollEvent(&ev)) {
                        if (ev.type == SDL_EVENT_QUIT) {
                            skip = 1;
                        } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                            if (is_title) {
                                skip = 1;
                            } else {
                                want_title = 1;
                            }
                        }
                    }
                    if (!skip && !want_title) {
                        SDL_Delay((Uint32)((delay_ms > 0) ? delay_ms
                                        : (step_ms > 0 ? step_ms : 30)));
                    }
                }
            }
            /* scene without waits (0, 12): still show the picture */
            if (!presented && drawn > 0u && !skip && !want_title) {
                uw2_palette_write_dac(brg_cur, 0, dac);
                splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, rgb);
                SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                SDL_Delay((Uint32)((step_ms > 0) ? step_ms : 60));
            }
        }
        if (!skip && !want_title) {
            printf("  scene %2d/%d%s: events %lu, palette %s, step %d ms, "
                   "hold %d ms\n",
                   scene, title_scene, is_title ? " (title)" : "",
                   (unsigned long)count, "(code script)", step_ms, end_ms);
            fflush(stdout);
        }
        /* "Curtain" 0x2B26 (scenes 2 and 11): the scene frames are already on screen, then the game
         * SHIFTS the region (0,100) 640x200 by 8 pixels to the left and inserts a new
         * column from picture 4:0 / 14:0 — but the insertion lands in the byte
         * "row + w8" (equal to the first byte of the next row) and is overwritten by
         * its own shift, so there is NO visible new content (splash-intro.md
         * §13, check work/slide_sim.py). The port repeats only the visible part:
         * shift + palette dimming on the last steps (field fade_from). */
        if (!skip && !want_title) {
            size_t nscrolls = 0;
            const uw2_splash_scroll *scrolls = uw2_splash_scrolls(&nscrolls);

            for (size_t si = 0; si < nscrolls && !skip && !want_title; ++si) {
                const uw2_splash_scroll *sc = &scrolls[si];
                int faded = 0;

                if (sc->scene != (uint8_t)scene) {
                    continue;
                }
                for (unsigned step = 0; step < sc->steps && !skip && !want_title;
                     ++step) {
                    SDL_Event ev;

                    uw2_splash_scroll_left(canvas, UW2_SCREEN_W, UW2_SCREEN_H,
                                           sc->x, sc->y, sc->w, sc->h);
                    if (!faded && step >= (unsigned)sc->fade_from) {
                        char palbuf[32];

                        (void)snprintf(palbuf, sizeof palbuf, "open:%d",
                                       (int)sc->fade_palette);
                        if (splash_palette_named(palbuf, exe_path, brg_cur, &err)) {
                            printf("  scene %2d: palette -> open:%d (curtain step %u)\n",
                                   scene, (int)sc->fade_palette, step);
                            fflush(stdout);
                        }
                        faded = 1;
                    }
                    uw2_palette_write_dac(brg_cur, 0, dac);
                    splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, rgb);
                    SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
                    SDL_RenderClear(renderer);
                    SDL_RenderTexture(renderer, texture, NULL, NULL);
                    SDL_RenderPresent(renderer);
                    {
                        const int frame_ms = (step_ms > 0) ? step_ms : 60;

                        SDL_Delay((Uint32)frame_ms);
                    }
                    while (SDL_PollEvent(&ev)) {
                        if (ev.type == SDL_EVENT_QUIT) {
                            skip = 1;
                        } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                            want_title = 1;
                        }
                    }
                }
                if (!skip && !want_title) {
                    printf("  scene %2d: curtain %u shifts of 8 pixels, "
                           "region %d,%d %dx%d\n",
                           scene, (unsigned)sc->steps, (int)sc->x, (int)sc->y,
                           (int)sc->w, (int)sc->h);
                    fflush(stdout);
                }
            }
        }
        /* Scenes 4..11 call helper `0x51E6` at the end — "fade to black and
         * clear the screen" (8 call sites: 0x5DBC, 0x62F2, 0x673D, 0x6B1A,
         * 0x6F82, 0x7410, 0x786E, 0x7AA2). The next scene then starts from
         * black and manifests with its first palette event. */
        if (!skip && !want_title && uw2_splash_scene_ends_black(scene)) {
            uint8_t black[UW2_PALETTE_BYTES];

            memset(black, 0, sizeof black);
            uw2_palette_fade_init(&fade, black, NULL);
            for (int k = 0; k < UW2_PALETTE_FADE_MAX && !skip; ++k) {
                SDL_Event ev;

                (void)uw2_palette_fade_step(&fade, dac);
                splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, rgb);
                SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                SDL_Delay(18);
                while (SDL_PollEvent(&ev)) {
                    if (ev.type == SDL_EVENT_QUIT) {
                        skip = 1;
                    } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                        if (!is_title) {
                            want_title = 1;
                        }
                    }
                }
            }
            memcpy(brg_cur, black, sizeof brg_cur);   /* then — from black */
        }
        /* scene hold at the end — also from the code (large scene pause) */
        if (!skip && !want_title && end_ms > 0) {
            const Uint64 started = SDL_GetTicks();

            while (!skip && !want_title
                   && SDL_GetTicks() - started < (Uint64)end_ms) {
                SDL_Event ev;

                while (SDL_PollEvent(&ev)) {
                    if (ev.type == SDL_EVENT_QUIT) {
                        skip = 1;
                    } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                        if (is_title) {
                            skip = 1;
                        } else {
                            want_title = 1;
                        }
                    }
                }
                if (want_title || skip) {
                    break;
                }
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                SDL_Delay(30);
            }
        }
        if (is_title && !skip) {
            /* hold the title: wait for a key or timeout, picture on screen */
            const Uint64 started = SDL_GetTicks();

            while (!skip && SDL_GetTicks() - started < (Uint64)title_wait_ms) {
                SDL_Event ev;

                while (SDL_PollEvent(&ev)) {
                    if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_KEY_DOWN) {
                        skip = 1;
                    }
                }
                if (!skip) {
                    SDL_RenderClear(renderer);
                    SDL_RenderTexture(renderer, texture, NULL, NULL);
                    SDL_RenderPresent(renderer);
                    SDL_Delay(30);
                }
            }
        }
        /* dim the scene to black before the next one (in the game this is record 11) */
        for (int k = 0; k < UW2_PALETTE_FADE_MAX && !skip; ++k) {
            SDL_Event ev;

            (void)uw2_palette_fade_to_black(&fade, dac, 1u);
            splash_render_dac(canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, rgb);
            SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
            SDL_RenderClear(renderer);
            SDL_RenderTexture(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_EVENT_QUIT) {
                    skip = 1;
                }
            }
            SDL_Delay(45);
        }
        ++scene;
    }
    rc = 0;

cleanup:
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(rgb);
    uw2_splash_free(&pl);
    uw2_buf_free(&file);
    return rc;
}



/* ------------------------------------------------------------------ */
/* Start menu: game frame + items in the game font (uw2_menu — logic). */
/* ------------------------------------------------------------------ */

/* Draw a string in the font into an INDEXED canvas (color = palette index). */
static void font_text_index(const uw2_font *font, uint8_t *canvas, int w, int h,
                            int x0, int y0, const char *text, uint8_t index)
{
    int x = x0;
    for (const char *p = text; *p != '\0'; ++p) {
        const unsigned char ch = (unsigned char)*p;
        for (int gy = 0; gy < 16; ++gy) {
            for (int gx = 0; gx < 8; ++gx) {
                if (uw2_font_pixel(font, ch, gx, gy)) {
                    const int px = x + gx;
                    const int py = y0 + gy;
                    if (px >= 0 && px < w && py >= 0 && py < h) {
                        canvas[(size_t)py * (size_t)w + (size_t)px] = index;
                    }
                }
            }
        }
        x += 8;
    }
}

/* Menu in indices: background BLACK (in the game the menu is shown on an empty screen:
 * `GRAPH2.DAT` record 1 — the HERO SELECTION screen, it is drawn only there, while
 * `GRAPH2` is opened in the menu only to take record 0 — the YES/NO frame),
 * frame — made of panel tiles (`f_0707B`, like the dialog), items — at coordinates
 * from the code (uw2_menu.h). Text — palette indices (0 on the light field of the frame,
 * 7 — on the selected highlight). This way DAC fading dims both the frame and the text. */
static void draw_menu_indices(const uw2_menu *menu, const uw2_font *font,
                              const uw2_panel_tiles *tiles, uint8_t *canvas,
                              int w, int h, int use_font)
{
    const char *labels[UW2_MENU_MAX_ITEMS];
    const int rows = uw2_menu_rows(menu, labels, UW2_MENU_MAX_ITEMS);
    const int cursor = uw2_menu_cursor(menu);
    uw2_dlg_rect box;
    int max_px = 0;

    /* background: in the game it is an empty (black) screen */
    memset(canvas, 0, (size_t)w * (size_t)h);
    /* menu frame — exactly per the record from the code (x, y, w, h in columns/rows) */
    box.x = (uint8_t)UW2_MENU_ANCHOR_X;
    box.y = (uint8_t)UW2_MENU_ANCHOR_Y;
    box.w = (uint8_t)UW2_MENU_BOX_W8;
    box.h = (uint8_t)UW2_MENU_BOX_H;
    if (tiles != NULL) {
        (void)uw2_panel_draw(canvas, w, h, tiles, &box);
    }
    if (!use_font) {
        return;
    }
    for (int i = 0; i < rows; ++i) {
        const int len = (int)strlen(labels[i]);

        if (len * 8 > max_px) {
            max_px = len * 8;
        }
    }
    for (int i = 0; i < rows; ++i) {
        const int selected = (i == cursor);
        const int len = (int)strlen(labels[i]);
        const int y = UW2_MENU_ITEM_Y0 + i * UW2_MENU_ITEM_STEP;
        /* text is centered on the longest line, like `0x13706`
         * (`(max - len)/2` is added to the left edge of the text) */
        const int x = (UW2_MENU_ANCHOR_X + UW2_MENU_TEXT_DX8) * 8
                      + (max_px - len * 8) / 2;

        if (selected) {
            for (int yy = y - 2; yy < y + UW2_MENU_ITEM_H - 2; ++yy) {
                for (int xx = x - 2; xx < x + max_px + 2; ++xx) {
                    if (yy >= 0 && yy < h && xx >= 0 && xx < w) {
                        canvas[(size_t)yy * (size_t)w + (size_t)xx] = 0u;
                    }
                }
            }
        }
        font_text_index(font, canvas, w, h, x, y, labels[i], selected ? 7 : 0);
    }
    /* honest line about the stubs — on a black background, hence color 7 */
    font_text_index(font, canvas, w, h, 24, h - 28, uw2_menu_status(menu), 7);
}

/* ------------------------------------------------------------------ */
/* `--auto-keys`: SYNTHETIC key presses for an end-to-end run in the window.  */
/* ------------------------------------------------------------------ */
/* Needed only by automated runs (gate/check): an SDL timer puts into the queue
 * the same SDL_EVENT_KEY_DOWN that come from the keyboard, at an interval
 * `--auto-keys-ms`, and after the last key, after `--auto-keys-quit` ms
 * sends SDL_EVENT_QUIT. Window logic doesn't change — it sees regular
 * events. `--auto-keys "DOWN,ENTER,2,ENTER,ENTER,ENTER,ENTER,ENTER"`. */
static SDL_Keycode ak_keys[32];
static int ak_n = 0;
static int ak_i = 0;
static Uint32 ak_delay = 500;
static Uint32 ak_quit_ms = 3000;
static int ak_armed = 0;

static int ak_from_name(const char *s, SDL_Keycode *out)
{
    if (strcmp(s, "ENTER") == 0) {
        *out = SDLK_RETURN;
    } else if (strcmp(s, "ESC") == 0) {
        *out = SDLK_ESCAPE;
    } else if (strcmp(s, "DOWN") == 0) {
        *out = SDLK_DOWN;
    } else if (strcmp(s, "UP") == 0) {
        *out = SDLK_UP;
    } else if (strcmp(s, "LEFT") == 0) {
        *out = SDLK_LEFT;
    } else if (strcmp(s, "RIGHT") == 0) {
        *out = SDLK_RIGHT;
    } else if (strcmp(s, "SPACE") == 0) {
        *out = SDLK_SPACE;
    } else if (s[0] >= '0' && s[0] <= '9' && s[1] == '\0') {
        *out = (SDL_Keycode)((uint32_t)SDLK_0 + (uint32_t)(s[0] - '0'));
    } else {
        return 0;
    }
    return 1;
}

static Uint32 SDLCALL auto_keys_cb(void *userdata, SDL_TimerID id, Uint32 interval)
{
    SDL_Event ev;

    (void)userdata;
    (void)id;
    (void)interval;
    memset(&ev, 0, sizeof ev);
    if (ak_i < ak_n) {
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.key = ak_keys[ak_i++];
        ev.key.down = true;
        (void)SDL_PushEvent(&ev);
        return (ak_i < ak_n) ? ak_delay : ak_quit_ms;
    }
    ev.type = SDL_EVENT_QUIT;
    (void)SDL_PushEvent(&ev);
    return 0;
}

static void auto_keys_arm(void)
{
    if (ak_armed || ak_n == 0) {
        return;
    }
    ak_armed = 1;
    ak_i = 0;
    printf("auto keys: %d presses at %u ms intervals, exit %u ms after "
           "the last one\n", ak_n, (unsigned)ak_delay, (unsigned)ak_quit_ms);
    fflush(stdout);
    (void)SDL_AddTimer(ak_delay, auto_keys_cb, NULL);
}

/* SDL key -> question YES/NO key (left/right/Enter/Esc/0). */
static uw2_yesno_key yesno_key_from_sdl(SDL_Keycode key)
{
    switch (key) {
    case SDLK_LEFT:
    case SDLK_KP_4:
    case SDLK_4:
        return UW2_YESNO_KEY_LEFT;
    case SDLK_RIGHT:
    case SDLK_KP_6:
    case SDLK_6:
        return UW2_YESNO_KEY_RIGHT;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        return UW2_YESNO_KEY_ENTER;
    case SDLK_ESCAPE:
        return UW2_YESNO_KEY_ESCAPE;
    case SDLK_0:
    case SDLK_KP_0:
        return UW2_YESNO_KEY_NO_KEY;
    default:
        return UW2_YESNO_KEY_NONE;
    }
}

/* SDL key -> logical menu key. */
static uw2_menu_key menu_key_from_sdl(SDL_Keycode key)
{
    switch (key) {
    case SDLK_UP: return UW2_MENU_KEY_UP;
    case SDLK_DOWN: return UW2_MENU_KEY_DOWN;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return UW2_MENU_KEY_ENTER;
    case SDLK_ESCAPE: return UW2_MENU_KEY_ESCAPE;
    default: return UW2_MENU_KEY_NONE;
    }
}

/* ------------------------------------------------------------------ */
/* Character selection screen: "New Game" from the start menu (uw2_select.h). */
/* ------------------------------------------------------------------ */
/* Everything from the game (notes/findings/start-menu.md §6.2):
 *   background   — GRAPH2.DAT record 1, at (0,0)  (`bx=1; ax=dx=0; lcall 0:0x58B7`)
 *   portraits    — KAO records 0..5, positions from DS:0xA710  (`call 0x16073`)
 *   palette      — DS:0xA680                    (`lea bx,[0xA680]; lcall 0:0x988D`)
 *   descriptions — MESSAGE.DAT 50..55           (per hero)
 *   script       — SNR(hero+1).DAT/.MES
 */

/* Path to a file next to MAIN.EXE: "uw2_orig\MAIN.EXE" + "KAO.LZW" -> "uw2_orig\KAO.LZW". */
static const char *sibling_path(const char *exe_path, const char *base_name,
                                const char *want, char *out, size_t out_size)
{
    const size_t len = strlen(exe_path);
    const size_t blen = strlen(base_name);

    if (len >= blen && strcmp(exe_path + len - blen, base_name) == 0 &&
        len - blen + strlen(want) + 1u <= out_size) {
        memcpy(out, exe_path, len - blen);
        out[len - blen] = '\0';
        strncat(out, want, out_size - strlen(out) - 1u);
        return out;
    }
    return NULL;
}

static int load_kao_portraits(const char *kao_path,
                              uint8_t *portraits[UW2_SELECT_HEROES], uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    int loaded = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    if (!uw2_read_file(kao_path, &file, err)) {
        return 0;
    }
    if (!uw2_archive_open(file.data, file.size, &arch, err)) {
        uw2_buf_free(&file);
        return 0;
    }
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        uw2_buf rec;
        int w = 0;
        int h = 0;

        memset(&rec, 0, sizeof rec);
        portraits[i] = (uint8_t *)malloc((size_t)UW2_SELECT_PORTRAIT_W *
                                         (size_t)UW2_SELECT_PORTRAIT_H);
        if (portraits[i] == NULL) {
            break;
        }
        if (!uw2_archive_extract(file.data, file.size, &arch, (int)i, &rec, err) ||
            !uw2_kao_decode(rec.data, rec.size, portraits[i], &w, &h, err) ||
            w != UW2_SELECT_PORTRAIT_W || h != UW2_SELECT_PORTRAIT_H) {
            free(portraits[i]);
            portraits[i] = NULL;
            uw2_buf_free(&rec);
            break;
        }
        uw2_buf_free(&rec);
        loaded++;
    }
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return loaded == (int)UW2_SELECT_HEROES;
}

/* Frame from the set (GRAPH2.DAT) -> indices; returns buffer ownership. */
static uint8_t *load_frame_indices(const char *path, int index, int *w, int *h, uw2_err *err)
{
    uw2_buf dat;
    uw2_slice *slices = NULL;
    size_t count = 0;
    uint8_t *pixels = NULL;

    memset(&dat, 0, sizeof dat);
    if (!uw2_read_file(path, &dat, err)) {
        return NULL;
    }
    if (!uw2_image_slices(dat.data, dat.size, &slices, &count, err) ||
        (size_t)index >= count) {
        free(slices);
        uw2_buf_free(&dat);
        return NULL;
    }
    {
        uw2_frame frame;
        const uint32_t begin = slices[index].begin;
        const uint32_t end = slices[index].end;

        memset(&frame, 0, sizeof frame);
        if (uw2_decode_frame(dat.data + begin, end - begin, &frame, err)) {
            pixels = frame.pixels;
            *w = frame.width;
            *h = frame.height;
            frame.pixels = NULL;
            uw2_frame_free(&frame);
        }
    }
    free(slices);
    uw2_buf_free(&dat);
    return pixels;
}

/* Hero description: MESSAGE.DAT, record UW2_SELECT_DESC_FIRST + hero. */
static void print_hero_description(const char *exe_path, int hero)
{
    char path[512];
    uw2_buf mes;
    uw2_text_bank bank;
    uw2_err err = {{0}};

    memset(&mes, 0, sizeof mes);
    memset(&bank, 0, sizeof bank);
    if (sibling_path(exe_path, "MAIN.EXE", "MESSAGE.DAT", path, sizeof path) == NULL) {
        return;
    }
    if (!uw2_read_file(path, &mes, &err)) {
        return;
    }
    if (uw2_text_read(mes.data, mes.size, 2, UW2_TEXT_MESSAGE, &bank, &err)) {
        const unsigned rec = UW2_SELECT_DESC_FIRST + (unsigned)hero;

        if (rec < bank.rec_count) {
            const char *s = uw2_text_at(&bank, rec, 0u);

            if (s != NULL) {
                printf("  hero %d, description (MESSAGE.DAT %u):\n    %s\n", hero, rec, s);
            }
        }
        uw2_text_free(&bank);
    }
    uw2_buf_free(&mes);
}

/* Hero selection dialog (defined below): 0..5 or -1 (cancel). */
static int select_hero_dialog(const char *art_path, int art_record, const char *exe_path,
                              const char *kao_path, int scale, int own_sdl);

static int run_select(const char *art_path, int art_record, const char *exe_path,
                      const char *kao_path, int hero, int scale, int want_window,
                      const char *dump_path)
{
    uw2_err err = {{0}};
    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t dac[UW2_PALETTE_COLORS][3];
    uint8_t *portraits[UW2_SELECT_HEROES];
    uint8_t *bg = NULL;
    uint8_t *canvas = NULL;
    uint8_t *rgb = NULL;
    char path[512];
    int bw = 0;
    int bh = 0;
    int rc = 1;

    memset(portraits, 0, sizeof portraits);

    /* Selection palette — DS:0xA680 (`lea bx,[0xA680]; lcall 0:0x988D`). */
    if (!splash_palette_named("title", exe_path, brg, &err)) {
        fprintf(stderr, "selection palette: %s\n", err.text);
        return 1;
    }
    uw2_palette_write_dac(brg, 0, dac);

    bg = load_frame_indices(art_path, art_record, &bw, &bh, &err);
    if (bg == NULL || bw != 640 || bh != 400) {
        fprintf(stderr, "selection background: %s (frame %d of %s, %dx%d)\n",
                bg ? "not 640x400" : err.text, art_record, art_path, bw, bh);
        free(bg);
        return 1;
    }
    if (kao_path == NULL) {
        if (sibling_path(exe_path, "MAIN.EXE", "KAO.LZW", path, sizeof path) == NULL) {
            fprintf(stderr, "portraits: KAO.LZW not found next to %s (--kao)\n", exe_path);
            free(bg);
            return 1;
        }
        kao_path = path;
    }
    if (!load_kao_portraits(kao_path, portraits, &err)) {
        fprintf(stderr, "portraits: %s\n", err.text);
        goto done;
    }
    canvas = (uint8_t *)malloc((size_t)640 * 400);
    rgb = (uint8_t *)malloc((size_t)640 * 400 * 3);
    if (canvas == NULL || rgb == NULL) {
        fprintf(stderr, "no memory for selection screen\n");
        goto done;
    }
    if (!uw2_select_draw(canvas, 640, 400, bg,
                         (const uint8_t *const *)portraits)) {
        fprintf(stderr, "selection screen: canvas did not accept 640x400\n");
        goto done;
    }
    if (hero >= 0 && hero < (int)UW2_SELECT_HEROES) {
        uw2_select_mark(canvas, 640, 400, hero);
    }
    printf("selection screen: %s record %d, KAO portraits %d..%d %s, palette DS:0x%04X\n",
           art_path, art_record, (int)0, (int)(UW2_SELECT_HEROES - 1u),
           kao_path, (unsigned)UW2_SELECT_PALETTE_DS);
    if (hero >= 0 && hero < (int)UW2_SELECT_HEROES) {
        const uw2_select_slot *slots = uw2_select_slots();

        printf("  selected hero %d: portrait at (%u,%u) %dx%d, script SNR%d\n", hero,
               (unsigned)slots[hero].x, (unsigned)slots[hero].y,
               UW2_SELECT_PORTRAIT_W, UW2_SELECT_PORTRAIT_H,
               hero + (int)UW2_SELECT_SNR_FIRST);
        print_hero_description(exe_path, hero);
    }
    fflush(stdout);

    if (dump_path != NULL) {
        frame_rgb dump_frame = {640, 400, rgb};

        splash_render_dac(canvas, 640, 400, dac, rgb);
        if (!write_bmp24(dump_path, &dump_frame, &err)) {
            fprintf(stderr, "selection dump: %s\n", err.text);
            goto done;
        }
        printf("selection screen dump: %s\n", dump_path);
    }
    if (!want_window) {
        rc = 0;
        goto done;
    }

    /* Window: the same dialog opened by the "New Game" menu item. */
    {
        const int chosen = select_hero_dialog(art_path, art_record, exe_path, kao_path,
                                              scale, 1);

        if (chosen >= 0) {
            printf("selected hero %d, script SNR%d\n", chosen,
                   chosen + (int)UW2_SELECT_SNR_FIRST);
            print_hero_description(exe_path, chosen);
            fflush(stdout);
            rc = 0;
        }
    }

done:
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        free(portraits[i]);
    }
    free(rgb);
    free(canvas);
    free(bg);
    return rc;
}

/* Hero selection dialog in its own window. Returns 0..5 or -1 (cancel/no window).
 * This is the "New Game" from the game: the menu item handler (image 0x16A9C)
 * calls the selection screen (`call 0x160A5`, ax=0), on returning -1 stays in the menu,
 * otherwise performs party initialization (`call 0x16496`) and leaves the menu.
 * own_sdl = 1 — initialize SDL itself (--select mode); 0 — SDL is already
 * initialized by the caller (menu), then SDL_Quit is not called. */
static int select_hero_dialog(const char *art_path, int art_record, const char *exe_path,
                              const char *kao_path, int scale, int own_sdl)
{
    uw2_err err = {{0}};
    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t dac[UW2_PALETTE_COLORS][3];
    uint8_t *portraits[UW2_SELECT_HEROES];
    uint8_t *bg = NULL;
    uint8_t *canvas = NULL;
    uint8_t *rgb = NULL;
    char path[512];
    int bw = 0;
    int bh = 0;
    int chosen = -1;
    int cur = 0;

    memset(portraits, 0, sizeof portraits);
    if (!splash_palette_named("title", exe_path, brg, &err)) {
        fprintf(stderr, "hero selection: palette: %s\n", err.text);
        return -1;
    }
    uw2_palette_write_dac(brg, 0, dac);
    bg = load_frame_indices(art_path, art_record, &bw, &bh, &err);
    if (bg == NULL || bw != 640 || bh != 400) {
        fprintf(stderr, "hero selection: background: %s\n", bg ? "not 640x400" : err.text);
        free(bg);
        return -1;
    }
    if (kao_path == NULL) {
        if (sibling_path(exe_path, "MAIN.EXE", "KAO.LZW", path, sizeof path) == NULL) {
            free(bg);
            return -1;
        }
        kao_path = path;
    }
    if (!load_kao_portraits(kao_path, portraits, &err)) {
        fprintf(stderr, "hero selection: portraits: %s\n", err.text);
        goto done;
    }
    canvas = (uint8_t *)malloc((size_t)640 * 400);
    rgb = (uint8_t *)malloc((size_t)640 * 400 * 3);
    if (canvas == NULL || rgb == NULL) {
        goto done;
    }
    if (own_sdl && !SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "hero selection: SDL_Init: %s\n", SDL_GetError());
        goto done;
    }
    {
        SDL_Window *window = SDL_CreateWindow("Uncharted Waters: NH - hero selection",
                                              640 * scale, 400 * scale,
                                              SDL_WINDOW_RESIZABLE);
        SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
        SDL_Texture *texture = renderer
            ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STATIC,
                                640, 400)
            : NULL;
        int running = (window && renderer && texture) ? 1 : 0;

        if (!running) {
            fprintf(stderr, "hero selection: SDL: %s\n", SDL_GetError());
        } else {
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
            printf("hero selection: arrows, Enter - confirm, Esc - back to menu; "
                   "hero script SNR%d..SNR%d\n",
                   (int)UW2_SELECT_SNR_FIRST,
                   (int)(UW2_SELECT_SNR_FIRST + UW2_SELECT_HEROES - 1u));
            fflush(stdout);
        }
        while (running) {
            (void)uw2_select_draw(canvas, 640, 400, bg, (const uint8_t *const *)portraits);
            uw2_select_mark(canvas, 640, 400, cur);
            splash_render_dac(canvas, 640, 400, dac, rgb);
            SDL_UpdateTexture(texture, NULL, rgb, 640 * 3);
            SDL_RenderClear(renderer);
            SDL_RenderTexture(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            {
                SDL_Event ev;

                if (!SDL_PollEvent(&ev)) {
                    SDL_Delay(30);
                    continue;
                }
                if (ev.type == SDL_EVENT_QUIT) {
                    running = 0;
                } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                    const SDL_Keycode k = ev.key.key;

                    if (k == SDLK_ESCAPE) {
                        running = 0;                 /* -1: back to the menu */
                    } else if (k == SDLK_LEFT) {
                        cur = (cur + (int)UW2_SELECT_HEROES - 1) % (int)UW2_SELECT_HEROES;
                    } else if (k == SDLK_RIGHT) {
                        cur = (cur + 1) % (int)UW2_SELECT_HEROES;
                    } else if (k >= SDLK_1 && k <= SDLK_6) {
                        cur = (int)(k - SDLK_1);
                    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                        chosen = cur;
                        running = 0;
                    }
                }
            }
        }
        if (texture != NULL) {
            SDL_DestroyTexture(texture);
        }
        if (renderer != NULL) {
            SDL_DestroyRenderer(renderer);
        }
        if (window != NULL) {
            SDL_DestroyWindow(window);
        }
    }
    if (own_sdl) {
        SDL_Quit();
    }

done:
    for (unsigned i = 0u; i < UW2_SELECT_HEROES; i++) {
        free(portraits[i]);
    }
    free(rgb);
    free(canvas);
    free(bg);
    return chosen;
}

static int load_panel_tiles(const char *dat_path, const char *exe_path,
                            uw2_panel_tiles *out, uw2_err *err);

/* Load a frame set record (e.g. `GRAPH.DAT` record 0 — the YES/NO frame)
 * into INDICES, as the port sees them. The caller frees the memory. */
static int load_graph_record_idx(const char *dat_path, int index, uint8_t **idx,
                                 int *out_w, int *out_h, uw2_err *err)
{
    uw2_buf dat;
    uw2_slice *slices = NULL;
    size_t count = 0;
    uw2_frame frame;
    int ok = 0;

    memset(&dat, 0, sizeof dat);
    memset(&frame, 0, sizeof frame);
    if (!uw2_read_file(dat_path, &dat, err)) {
        return 0;
    }
    if (!uw2_image_slices(dat.data, dat.size, &slices, &count, err)
        || (size_t)index >= count) {
        if (err->text[0] == '\0') {
            uw2_err_set(err, "%s: no frame %d", dat_path, index);
        }
        free(slices);
        uw2_buf_free(&dat);
        return 0;
    }
    {
        const uint32_t begin = slices[index].begin;
        const uint32_t end = slices[index].end;

        if (uw2_decode_frame(dat.data + begin, end - begin, &frame, err)) {
            *idx = frame.pixels;
            *out_w = frame.width;
            *out_h = frame.height;
            frame.pixels = NULL;
            ok = 1;
        }
    }
    uw2_frame_free(&frame);
    free(slices);
    uw2_buf_free(&dat);
    return ok;
}

/* Text bank next to MAIN.EXE (`MESSAGE.DAT`): by the same rule that
 * `load_panel_tiles` looks for `DATA1.LZW`. */
static int load_message_bank_near(const char *exe_path, uw2_text_bank *bank,
                                  uw2_err *err)
{
    uw2_buf file;
    char path[512];
    const size_t len = strlen(exe_path);
    const char *base = "MAIN.EXE";
    int ok;

    memset(&file, 0, sizeof file);
    if (len >= strlen(base) && strcmp(exe_path + len - strlen(base), base) == 0) {
        memcpy(path, exe_path, len - strlen(base));
        path[len - strlen(base)] = '\0';
        strncat(path, "MESSAGE.DAT", sizeof(path) - strlen(path) - 1);
    } else {
        (void)snprintf(path, sizeof path, "uw2_orig\\MESSAGE.DAT");
    }
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    ok = uw2_text_read(file.data, file.size, 2, UW2_TEXT_MESSAGE, bank, err);
    uw2_buf_free(&file);
    return ok;
}

/* Text bank record into an INDEXED canvas: `ESC C n` — color, other
 * ESC sequences are skipped, `\n` — line break. */
static void draw_bank_record_index(const uw2_font *font, uint8_t *canvas, int w,
                                   int h, const uw2_text_bank *bank, size_t record,
                                   int left, int top, unsigned color0)
{
    const uw2_text_record *rec;
    int cy = top;

    if (bank == NULL || record >= bank->rec_count || font == NULL) {
        return;
    }
    rec = &bank->recs[record];
    for (uint32_t k = 0; k < rec->count; ++k) {
        const char *raw = uw2_text_at(bank, record, k);
        const uint32_t raw_len = bank->strs[rec->first + k].len;
        char line[512];
        size_t n = 0;
        unsigned color = color0;
        int cx = left;

        for (uint32_t pos = 0; pos < raw_len && n + 1 < sizeof line;) {
            const unsigned char ch = (unsigned char)raw[pos];

            if (ch == 0x1B) {
                char code = 0;
                unsigned num = 0;

                ++pos;
                if (pos >= raw_len) {
                    break;
                }
                code = raw[pos++];
                while (pos < raw_len && raw[pos] >= '0' && raw[pos] <= '9') {
                    num = num * 10u + (unsigned)(raw[pos] - '0');
                    ++pos;
                }
                if (code == 'C') {
                    color = num & 0x0Fu;
                }
                continue;
            }
            ++pos;
            if (ch == '\n') {
                if (n > 0) {
                    line[n] = '\0';
                    font_text_index(font, canvas, w, h, cx, cy, line, (uint8_t)color);
                    n = 0;
                    cy += UW2_TEXT_LINE_HEIGHT;
                }
                continue;
            }
            if (ch < 0x20 || ch >= 0x7F) {
                continue;
            }
            line[n++] = (char)ch;
        }
        if (n > 0) {
            line[n] = '\0';
            font_text_index(font, canvas, w, h, cx, cy, line, (uint8_t)color);
            cy += UW2_TEXT_LINE_HEIGHT;
        }
    }
}

/* ------------------------------------------------------------------ */
/* "New Game": hero confirmation frame (0x15DD0) and name entry.      */
/* ------------------------------------------------------------------ */
/* Order — from f_160A5 (image 0x160A5), analysis: notes/findings/new-game.md §1:
 *
 *   16145  call 0x15DD0   frame: tiles style 1, KAO portrait 64x80 at (184,48),
 *                         name (934), skill labels (935..938), values
 *                         (`%3d` from +0x14…+0x1A and +0x22), profession, biography
 *   16149  call 0x15D79   sub-frame "Is this OK?" (947) + YES/NO (`0x14169`)
 *   1614E  on YES: 0x15FF4 name entry (window 0x30DDA: keyboard 66 items),
 *          then the frame and question AGAIN
 *   16171  on repeated YES: hero selected -> 0x16496 (party initialization)
 *
 * Hero records lie in the image itself (DS:0x143A), so starting skills
 * are taken from there (port/uw2_newgame.c) — the former blocker "values come from
 * DATA1.015, which is absent from the dump" is removed by the data.
 * C:USERNAME.DAT the game only READS (`open 0:0x1C` + `read 0:0x44`) to
 * prefill names; the port does the same if the file exists. */

typedef struct {
    uw2_panel_tiles tiles;
    uw2_font        font;
    uw2_text_bank   messages;
    uw2_text_bank   menu;
    uint8_t        *yn_art;
    int             yn_w;
    int             yn_h;
    uint8_t         portrait[UW2_NG_PORTRAIT_W * UW2_NG_PORTRAIT_H];
    uint8_t        *canvas;
    uint8_t         dac[UW2_PALETTE_COLORS][3];
} ng_assets;

static void ng_assets_free(ng_assets *a)
{
    if (a == NULL) {
        return;
    }
    uw2_text_free(&a->messages);
    uw2_text_free(&a->menu);
    free(a->yn_art);
    free(a->canvas);
    memset(a, 0, sizeof(*a));
}

/* Tiles of the required STYLE: the confirmation frame and the name-entry window
 * use `push 1` (`0x15DD5`, `0x30DED`), dialog panels use style 0. */
static int ng_load_tiles(const char *exe_path, unsigned style, uw2_panel_tiles *out,
                         uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_buf rec;
    char path[512];
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    if (sibling_path(exe_path, "MAIN.EXE", "DATA1.LZW", path, sizeof path) == NULL) {
        (void)snprintf(path, sizeof path, "uw2_orig/DATA1.LZW");
    }
    if (!uw2_read_file(path, &file, err)) {
        return 0;
    }
    if (!uw2_archive_open(file.data, file.size, &arch, err)) {
        uw2_buf_free(&file);
        return 0;
    }
    if ((size_t)UW2_PANEL_ARCH_RECORD < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)UW2_PANEL_ARCH_RECORD,
                            &rec, err)) {
        ok = uw2_panel_load(rec.data, rec.size, style, out, err);
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

/* Hero KAO record (0..5) in 64x80 indices. */
static int ng_load_portrait(const char *exe_path, int hero, uint8_t *out, uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_buf rec;
    char path[512];
    int w = 0;
    int h = 0;
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    if (sibling_path(exe_path, "MAIN.EXE", "KAO.LZW", path, sizeof path) == NULL) {
        (void)snprintf(path, sizeof path, "uw2_orig/KAO.LZW");
    }
    if (uw2_read_file(path, &file, err) &&
        uw2_archive_open(file.data, file.size, &arch, err) &&
        uw2_archive_extract(file.data, file.size, &arch, hero, &rec, err)) {
        ok = uw2_kao_decode(rec.data, rec.size, out, &w, &h, err) &&
             w == UW2_NG_PORTRAIT_W && h == UW2_NG_PORTRAIT_H;
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

static int ng_load_text_bank(const char *exe_path, const char *name, uw2_text_kind kind,
                             uw2_text_bank *out, uw2_err *err)
{
    char path[512];
    uw2_buf file;
    int ok = 0;

    memset(&file, 0, sizeof file);
    if (sibling_path(exe_path, "MAIN.EXE", name, path, sizeof path) == NULL) {
        (void)snprintf(path, sizeof path, "uw2_orig/%s", name);
    }
    if (uw2_read_file(path, &file, err)) {
        ok = uw2_text_read(file.data, file.size, 2, kind, out, err);
    }
    uw2_buf_free(&file);
    return ok;
}

static int ng_assets_load(ng_assets *a, const char *exe_path, int hero, uw2_err *err)
{
    uw2_buf exe;
    char path[512];

    memset(a, 0, sizeof(*a));
    memset(&exe, 0, sizeof exe);
    if (!uw2_read_file(exe_path, &exe, err) || exe.size < UW2_IMAGE_OFFSET) {
        fprintf(stderr, "new game: image: %s\n", err->text);
        uw2_buf_free(&exe);
        return 0;
    }
    {
        uw2_err ferr = {{0}};

        (void)uw2_font_load(exe.data + UW2_IMAGE_OFFSET, exe.size - UW2_IMAGE_OFFSET,
                            UW2_FONT_IMAGE, &a->font, &ferr);
    }
    uw2_buf_free(&exe);
    {
        uint8_t brg[UW2_PALETTE_BYTES];

        if (!splash_palette_named("title", exe_path, brg, err)) {
            fprintf(stderr, "new game: palette: %s\n", err->text);
            return 0;
        }
        uw2_palette_write_dac(brg, 0, a->dac);
    }
    if (!ng_load_tiles(exe_path, UW2_NG_FRAME_STYLE, &a->tiles, err)) {
        fprintf(stderr, "new game: style tiles %u: %s\n", UW2_NG_FRAME_STYLE, err->text);
        return 0;
    }
    if (!ng_load_text_bank(exe_path, "MESSAGE.DAT", UW2_TEXT_MESSAGE, &a->messages, err)) {
        fprintf(stderr, "new game: MESSAGE.DAT: %s\n", err->text);
        return 0;
    }
    if (!ng_load_text_bank(exe_path, "MENU.DAT", UW2_TEXT_MENU, &a->menu, err)) {
        fprintf(stderr, "new game: MENU.DAT: %s (keyboard without labels)\n", err->text);
    }
    if (sibling_path(exe_path, "MAIN.EXE", "GRAPH.DAT", path, sizeof path) != NULL) {
        (void)load_graph_record_idx(path, 0, &a->yn_art, &a->yn_w, &a->yn_h, err);
    }
    if (!ng_load_portrait(exe_path, hero, a->portrait, err)) {
        fprintf(stderr, "new game: KAO portrait %d: %s\n", hero, err->text);
    }
    a->canvas = (uint8_t *)malloc((size_t)UW2_SCREEN_W * UW2_SCREEN_H);
    if (a->canvas == NULL) {
        uw2_err_set(err, "no memory for frame screen");
        return 0;
    }
    return 1;
}

/* Frame into canvas (text state is needed for the question sub-frame). */
static void ng_render(const ng_assets *a, const uw2_ng_hero *hero,
                      uw2_ng_text_state *state)
{
    memset(a->canvas, 0, (size_t)UW2_SCREEN_W * UW2_SCREEN_H);
    (void)uw2_ng_draw(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &a->tiles, a->portrait,
                      &a->font, &a->messages, hero, state);
}

/* Question sub-frame (0x15D79) + message 947 + YES/NO window over the frame. */
static void ng_render_question(const ng_assets *a, const uw2_ng_text_state *state,
                               uw2_yesno *ask)
{
    uw2_dlg_rect box;

    memset(&box, 0, sizeof box);
    if (!uw2_ng_question_rect(state, &box)) {
        box.x = 0x23u;
        box.y = 0xC8u;
        box.w = (uint16_t)UW2_NG_ASK_W8;
        box.h = (uint16_t)UW2_NG_ASK_H;
    }
    (void)uw2_panel_draw(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &a->tiles, &box);
    {
        uw2_text_cursor cur;

        uw2_text_cursor_init(&cur, (int)box.x + 1, (int)box.x + (int)box.w - 2,
                             (int)UW2_NG_LINE_STEP, (int)box.x + 1, (int)box.y + 8);
        (void)uw2_ng_draw_message(&a->font, a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &cur,
                                  &a->messages, UW2_NG_MSG_IS_IT_OK);
    }
    uw2_yesno_place_default(ask, (int)box.x + 1, (int)box.x + (int)box.w - 2,
                            (int)box.y + 8 + (int)UW2_NG_LINE_STEP);
    if (a->yn_art != NULL) {
        (void)uw2_yesno_draw(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, a->yn_art, a->yn_w,
                             a->yn_h, ask);
    }
}

/* Name entry screen: frame (0x28,0x30,0x28,0x60) + message 940 + keyboard. */
static void ng_render_name_entry(const ng_assets *a, const uw2_ne_entry *e,
                                 unsigned field)
{
    uw2_dlg_rect box;
    uw2_text_cursor cur;

    memset(a->canvas, 0, (size_t)UW2_SCREEN_W * UW2_SCREEN_H);
    box.x = (uint16_t)UW2_NG_NAME_FRAME_X;
    box.y = (uint16_t)UW2_NG_NAME_FRAME_Y;
    box.w = (uint16_t)UW2_NG_NAME_FRAME_W8;
    box.h = (uint16_t)UW2_NG_NAME_FRAME_H;
    (void)uw2_panel_draw(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &a->tiles, &box);
    uw2_text_cursor_init(&cur, (int)box.x + 1, (int)box.x + (int)box.w - 2,
                         (int)UW2_NG_LINE_STEP, (int)box.x + 1, (int)box.y + 8);
    (void)uw2_ng_draw_message(&a->font, a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &cur,
                              &a->messages, UW2_NG_MSG_ENTER_NAME);
    (void)uw2_ne_draw(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, &a->tiles, &a->font,
                      a->menu.rec_count > 0u ? &a->menu : NULL, e, field);
}

/* Show the canvas (indices -> DAC -> RGB24) in the window. */
static void ng_present(SDL_Renderer *renderer, SDL_Texture *texture, const ng_assets *a,
                       uint8_t *rgb)
{
    splash_render_dac(a->canvas, UW2_SCREEN_W, UW2_SCREEN_H, a->dac, rgb);
    SDL_UpdateTexture(texture, NULL, rgb, UW2_SCREEN_W * 3);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

/* Window coordinates -> 640x400 canvas coordinates (the window may be scaled). */
static void ng_mouse_xy(SDL_Window *window, float wx, float wy, int *mx, int *my)
{
    int win_w = UW2_SCREEN_W;
    int win_h = UW2_SCREEN_H;

    SDL_GetWindowSize(window, &win_w, &win_h);
    if (win_w <= 0) {
        win_w = UW2_SCREEN_W;
    }
    if (win_h <= 0) {
        win_h = UW2_SCREEN_H;
    }
    if (mx != NULL) {
        *mx = (int)(wx * (float)UW2_SCREEN_W / (float)win_w);
    }
    if (my != NULL) {
        *my = (int)(wy * (float)UW2_SCREEN_H / (float)win_h);
    }
}

/* One step of "question + wait": returns 1 (YES), 0 (NO), -1 (window closed). */
static int ng_ask_ok(SDL_Window *window, SDL_Renderer *renderer, SDL_Texture *texture,
                     ng_assets *a, const uw2_ng_hero *hero, uint8_t *rgb)
{
    uw2_ng_text_state state;
    uw2_yesno ask;

    memset(&state, 0, sizeof state);
    uw2_yesno_init(&ask, 0, 0);
    for (;;) {
        SDL_Event ev;
        int mx = 0;
        int my = 0;

        ng_render(a, hero, &state);
        ng_render_question(a, &state, &ask);
        ng_present(renderer, texture, a, rgb);
        if (!SDL_WaitEvent(&ev)) {
            return -1;
        }
        if (ev.type == SDL_EVENT_QUIT) {
            return -1;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN) {
            const int answer = uw2_yesno_keypress(&ask, yesno_key_from_sdl(ev.key.key));

            if (answer >= 0) {
                return answer;
            }
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN
                   && ev.button.button == SDL_BUTTON_LEFT) {
            ng_mouse_xy(window, ev.button.x, ev.button.y, &mx, &my);
            uw2_yesno_press(&ask, mx, my);
        } else if (ev.type == SDL_EVENT_MOUSE_MOTION && ask.dragging) {
            ng_mouse_xy(window, ev.motion.x, ev.motion.y, &mx, &my);
            (void)uw2_yesno_move(&ask, mx, my);
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP
                   && ev.button.button == SDL_BUTTON_LEFT) {
            int answer;

            ng_mouse_xy(window, ev.button.x, ev.button.y, &mx, &my);
            answer = uw2_yesno_release(&ask, mx, my);
            if (answer >= 0) {
                return answer;
            }
        }
    }
}

/* Entry of one name field (`0x30DCE` -> `0x30DDA`). Returns -1 if the window is closed,
 * otherwise 1. Enter with a non-empty string copies the text into the hero record field
 * (`0x30EFF`: `lcall 0:4AF0h`), Esc or an empty string leaves the default name. */
static int ng_name_field(const ng_assets *a, uw2_ng_hero *hero, unsigned field,
                         SDL_Window *window, SDL_Renderer *renderer,
                         SDL_Texture *texture, uint8_t *rgb)
{
    uw2_ne_entry e;
    int done = 0;
    char *dst = (field == UW2_NG_OFS_NAME) ? hero->name : hero->surname;
    const size_t dst_cap = (field == UW2_NG_OFS_NAME) ? sizeof(hero->name)
                                                      : sizeof(hero->surname);
    const unsigned which = (field == UW2_NG_OFS_NAME) ? 0u : 1u;

    uw2_ne_init(&e, UW2_NG_NAME_MAX);
    printf("new game: input %s (prompt \"%s\", up to %d characters); "
           "Enter — accept, Esc — default\n",
           (which == 0u) ? "name" : "surname", uw2_ne_prompt_text(which),
           UW2_NG_NAME_MAX);
    fflush(stdout);
    while (!done) {
        SDL_Event ev;

        ng_render_name_entry(a, &e, which);
        ng_present(renderer, texture, a, rgb);
        if (!SDL_WaitEvent(&ev)) {
            return -1;
        }
        if (ev.type == SDL_EVENT_QUIT) {
            return -1;
        }
        if (ev.type == SDL_EVENT_TEXT_INPUT) {
            for (const char *p = ev.text.text; *p != '\0'; ++p) {
                uw2_ne_key k;

                k.ch = (unsigned char)*p;
                k.kind = (k.ch == ' ') ? UW2_NE_KEY_SPACE : UW2_NE_KEY_CHAR;
                if (k.kind == UW2_NE_KEY_CHAR && uw2_ne_item_for_char(k.ch) < 0) {
                    continue;
                }
                (void)uw2_ne_apply(&e, &k);
            }
        } else if (ev.type == SDL_EVENT_KEY_DOWN) {
            uw2_ne_key k;
            uw2_ne_result r;

            k.ch = 0;
            switch (ev.key.key) {
            case SDLK_ESCAPE:    k.kind = UW2_NE_KEY_ESC; break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER:  k.kind = UW2_NE_KEY_ENTER; break;
            case SDLK_BACKSPACE:
            case SDLK_DELETE:    k.kind = UW2_NE_KEY_DEL; break;
            case SDLK_SPACE:     k.kind = UW2_NE_KEY_SPACE; break;
            default:             k.kind = UW2_NE_KEY_NONE; break;
            }
            if (k.kind == UW2_NE_KEY_NONE) {
                continue;
            }
            r = uw2_ne_apply(&e, &k);
            if (r == UW2_NE_RESULT_ACCEPT || r == UW2_NE_RESULT_CANCEL) {
                done = 1;
            }
        } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN
                   && ev.button.button == SDL_BUTTON_LEFT) {
            int mx = 0;
            int my = 0;

            ng_mouse_xy(window, ev.button.x, ev.button.y, &mx, &my);
            for (unsigned item = 0; item < UW2_NE_ITEMS; ++item) {
                int ix = 0;
                int iy = 0;
                int iw = 0;
                int ih = 0;
                uw2_ne_key k;
                uw2_ne_result r;

                uw2_ne_item_rect(item, &ix, &iy, &iw, &ih);
                if (mx < ix || mx >= ix + iw || my < iy || my >= iy + ih) {
                    continue;
                }
                k.ch = uw2_ne_char_for_item(item);
                if (item == UW2_NE_ITEM_ESC) {
                    k.kind = UW2_NE_KEY_ESC;
                } else if (item == UW2_NE_ITEM_ENTER) {
                    k.kind = UW2_NE_KEY_ENTER;
                } else if (item == UW2_NE_ITEM_DEL) {
                    k.kind = UW2_NE_KEY_DEL;
                } else if (item == UW2_NE_ITEM_SPACE) {
                    k.kind = UW2_NE_KEY_SPACE;
                } else {
                    k.kind = UW2_NE_KEY_CHAR;
                }
                r = uw2_ne_apply(&e, &k);
                if (r == UW2_NE_RESULT_ACCEPT || r == UW2_NE_RESULT_CANCEL) {
                    done = 1;
                }
                break;
            }
        }
    }
    if (!e.cancelled && e.len > 0) {
        size_t n = strlen(e.text);

        if (n + 1u > dst_cap) {
            n = dst_cap - 1u;
        }
        memcpy(dst, e.text, n);
        dst[n] = '\0';
        memcpy(hero->rec + field, dst, n + 1u);
        printf("new game: %s = \"%s\"\n", (which == 0u) ? "name" : "surname", dst);
    } else {
        printf("new game: %s — default (\"%s\")\n",
               (which == 0u) ? "name" : "surname", dst);
    }
    fflush(stdout);
    return 1;
}

/* The whole hero confirmation flow. Returns 1 (agreed, hero selected),
 * 0 (changed mind — back to hero selection), -1 (no data or window closed). */
static int hero_confirm_dialog(int hero, const char *exe_path, int scale, int own_sdl,
                               uw2_ng_hero *hero_out)
{
    ng_assets a;
    uw2_err err = {{0}};
    uw2_ng_hero h;
    uw2_buf exe;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    uint8_t *rgb = NULL;
    int rc = -1;

    if (hero_out != NULL) {
        memset(hero_out, 0, sizeof(*hero_out));
    }
    if (!ng_assets_load(&a, exe_path, hero, &err)) {
        ng_assets_free(&a);
        return -1;
    }
    memset(&exe, 0, sizeof exe);
    if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET ||
        !uw2_ng_hero_load(exe.data + UW2_IMAGE_OFFSET, exe.size - UW2_IMAGE_OFFSET,
                          (unsigned)hero, &h, &err)) {
        fprintf(stderr, "new game: hero record %d: %s\n", hero, err.text);
        uw2_buf_free(&exe);
        ng_assets_free(&a);
        return -1;
    }
    uw2_buf_free(&exe);
    printf("new game: hero %d (%s %s), age %u, profession \"%s\", biography "
           "MESSAGE.DAT %u\n",
           hero, h.name, h.surname, (unsigned)h.rec[UW2_NG_OFS_AGE], h.profession,
           h.bio_message);
    /* New Game handler (0x16A9C) reads C:USERNAME.DAT before starting the party */
    if (uw2_ng_username_read("USERNAME.DAT", &h, &err)) {
        printf("new game: names prefilled from USERNAME.DAT — \"%s\" \"%s\"\n",
               h.name, h.surname);
    }
    fflush(stdout);
    rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * UW2_SCREEN_H * 3u);
    if (rgb == NULL) {
        ng_assets_free(&a);
        return -1;
    }
    if (own_sdl && !SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "new game: SDL_Init: %s\n", SDL_GetError());
        free(rgb);
        ng_assets_free(&a);
        return -1;
    }
    window = SDL_CreateWindow("Uncharted Waters: NH - new game",
                              UW2_SCREEN_W * scale, UW2_SCREEN_H * scale,
                              SDL_WINDOW_RESIZABLE);
    renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                           SDL_TEXTUREACCESS_STATIC, UW2_SCREEN_W,
                                           UW2_SCREEN_H)
                       : NULL;
    if (texture == NULL) {
        fprintf(stderr, "new game: SDL: %s\n", SDL_GetError());
    } else {
        int answer;

        SDL_StartTextInput(window);
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        printf("new game: «Is this OK?» — arrows change the selection, Enter presses it, "
               "Esc — no; mouse works (window drags by its top)\n");
        fflush(stdout);
        answer = ng_ask_ok(window, renderer, texture, &a, &h, rgb);
        if (answer < 0) {
            rc = -1;
        } else if (answer == 0) {
            rc = 0;
        } else if (ng_name_field(&a, &h, UW2_NG_OFS_NAME, window, renderer, texture,
                                 rgb) < 0 ||
                   ng_name_field(&a, &h, UW2_NG_OFS_SURNAME, window, renderer, texture,
                                 rgb) < 0) {
            rc = -1;
        } else {
            /* frame and question again (0x16152 → 0x15DD0, 0x15D79) */
            answer = ng_ask_ok(window, renderer, texture, &a, &h, rgb);
            rc = (answer > 0) ? 1 : (answer == 0 ? 0 : -1);
        }
        SDL_StopTextInput(window);
    }
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    if (own_sdl) SDL_Quit();
    free(rgb);
    if (rc == 1 && hero_out != NULL) {
        *hero_out = h;
    }
    ng_assets_free(&a);
    return rc;
}

/* Windowless report (for scripts and gates): frame is drawn to BMP, data — to the log. */
static int new_game_report(int hero, const char *exe_path, const char *dump_path)
{
    ng_assets a;
    uw2_err err = {{0}};
    uw2_ng_hero h;
    uw2_buf exe;
    uw2_ng_text_state state;
    uw2_dlg_rect qbox;
    uw2_yesno ask;
    frame_rgb out;
    uint8_t *rgb = NULL;
    int rc = 1;

    memset(&a, 0, sizeof a);
    memset(&h, 0, sizeof h);
    memset(&exe, 0, sizeof exe);
    memset(&state, 0, sizeof state);
    memset(&ask, 0, sizeof ask);
    if (!ng_assets_load(&a, exe_path, hero, &err)) {
        ng_assets_free(&a);
        return 1;
    }
    if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET ||
        !uw2_ng_hero_load(exe.data + UW2_IMAGE_OFFSET, exe.size - UW2_IMAGE_OFFSET,
                          (unsigned)hero, &h, &err)) {
        fprintf(stderr, "new game: hero record: %s\n", err.text);
        uw2_buf_free(&exe);
        ng_assets_free(&a);
        return 1;
    }
    uw2_buf_free(&exe);
    if (uw2_ng_username_read("USERNAME.DAT", &h, &err)) {
        printf("new game: names prefilled from USERNAME.DAT — \"%s\" \"%s\"\n",
               h.name, h.surname);
    }
    ng_render(&a, &h, &state);
    printf("new game: hero %d — \"%s %s\", age %u, profession \"%s\" (%u)\n", hero,
           h.name, h.surname, (unsigned)h.rec[UW2_NG_OFS_AGE], h.profession,
           h.profession_index);
    printf("  skills: Leadership %u Seamanship %u Knowledge %u Intuition %u "
           "Courage %u Swordplay %u Charm %u Luck %u\n",
           (unsigned)h.rec[UW2_NG_ATTR_LEADERSHIP], (unsigned)h.rec[UW2_NG_ATTR_SEAMANSHIP],
           (unsigned)h.rec[UW2_NG_ATTR_KNOWLEDGE], (unsigned)h.rec[UW2_NG_ATTR_INTUITION],
           (unsigned)h.rec[UW2_NG_ATTR_COURAGE], (unsigned)h.rec[UW2_NG_ATTR_SWORDPLAY],
           (unsigned)h.rec[UW2_NG_ATTR_CHARM], (unsigned)h.rec[UW2_NG_ATTR_LUCK]);
    printf("  biography (MESSAGE.DAT %u): %s\n", h.bio_message,
           uw2_text_at(&a.messages, h.bio_message, 0u));
    /* World of a new party: record 15 of the DATA1.LZW archive (this is `DATA1.015`).
     * `0x16496` takes the starting port from the hero's fleet record (`+0x26`) and marks
     * it known/visited — in the template it is already visited. */
    {
        uw2_world world;
        uw2_err werr = {{0}};
        char adat[512];
        unsigned home = 0;

        memset(&world, 0, sizeof world);
        (void)snprintf(adat, sizeof adat, "uw2_orig/DATA1.LZW");
        {
            const size_t len = strlen(exe_path);
            const char *base = "MAIN.EXE";

            if (len >= strlen(base) &&
                strcmp(exe_path + len - strlen(base), base) == 0) {
                memcpy(adat, exe_path, len - strlen(base));
                adat[len - strlen(base)] = '\0';
                strncat(adat, "DATA1.LZW", sizeof(adat) - strlen(adat) - 1);
            }
        }
        if (uw2_world_load(adat, &world, &werr)) {
            const uint8_t *image = NULL;
            uw2_buf exe2;
            uint8_t flags = 0;

            memset(&exe2, 0, sizeof exe2);
            if (uw2_read_file(exe_path, &exe2, &werr) && exe2.size > UW2_IMAGE_OFFSET) {
                image = exe2.data + UW2_IMAGE_OFFSET;
                (void)uw2_world_start_port(image, exe2.size - UW2_IMAGE_OFFSET,
                                           (unsigned)hero, &home, &werr);
            }
            printf("  world: DATA1.LZW record %u = %lu B, Scroll Range %u, "
                   "known ports %u, visited %u\n",
                   UW2_WORLD_ARCH_RECORD, (unsigned long)world.size,
                   uw2_world_scroll_range(&world),
                   uw2_world_port_count(&world, UW2_WORLD_PORT_KNOWN),
                   uw2_world_port_count(&world, UW2_WORLD_PORT_VISITED));
            if (uw2_world_port_flags(&world, home, &flags)) {
                printf("  hero %d starting port: %u, flags 0x%02X (%s), "
                       "10 events in template\n", hero, home, flags,
                       ((flags & UW2_WORLD_PORT_VISITED) != 0u) ? "visited"
                                                                : "not visited");
            }
            uw2_buf_free(&exe2);
        } else {
            fprintf(stderr, "  world: %s\n", werr.text);
        }
        uw2_world_free(&world);
    }
    if (uw2_ng_question_rect(&state, &qbox)) {
        printf("  question subframe: x=%u (%u px), y=%u, %ux%u\n", qbox.x,
               (unsigned)qbox.x * 8u, qbox.y, qbox.w, qbox.h);
    }
    if (dump_path != NULL) {
        rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * UW2_SCREEN_H * 3u);
        if (rgb != NULL) {
            /* frame — the frame together with the question sub-frame and the YES/NO window */
            uw2_yesno_init(&ask, 0, 0);
            ng_render_question(&a, &state, &ask);
            splash_render_dac(a.canvas, UW2_SCREEN_W, UW2_SCREEN_H, a.dac, rgb);
            out.width = UW2_SCREEN_W;
            out.height = UW2_SCREEN_H;
            out.rgb = rgb;
            if (write_bmp24(dump_path, &out, &err)) {
                printf("  dump: %s\n", dump_path);
                rc = 0;
            } else {
                fprintf(stderr, "dump: %s\n", err.text);
            }
            free(rgb);
        }
    } else {
        rc = 0;
    }
    fflush(stdout);
    ng_assets_free(&a);
    return rc;
}


/* ------------------------------------------------------------------ */
/* Port screen frame: background, view, panel, player marker.          */
/* ------------------------------------------------------------------ */
/* The same order is needed in three places (first frame, after `--walk`,
 * frame in the window), so it is factored out: otherwise it is easy to get a "with panel" frame and
 * a "without panel" frame in one run. */
typedef struct {
    uint8_t *canvas;
    const uint8_t *bg;
    int bg_w, bg_h;
    const uw2_portmap *pm;
    const uw2_pm_player *player;
    const uw2_font *font;                   /* NULL — panel without text */
    const uw2_portpanel_assets *ppa;
    const uw2_pp_layout *pplay;
    int panel;

    /* Panel district line — MESSAGE.DAT message (385 + market ID). */
    const uw2_text_bank *msg_bank;

    /* Building entry (session 12): if the player stands at the entrance of a CLOSED building,
     * the game draws window `0x1B203` with message 765 "It's closed...". */
    int                            closed_window;
    const uw2_panel_tiles         *tiles;
    const char                    *closed_text;

    /* Panel tab menu (session 12): Fleet/Crew/Info/Navigation. */
    const uw2_portmenu            *pmenu;
    const uw2_text_bank           *pmenu_bank;
    int                            pmenu_cursor;
    unsigned                       pmenu_mask;   /* `DS:0xA554`: bit i = item i unavailable */

    /* Player sprite `CHAR.LZW` (session 12); NULL — old XOR marker. */
    const uw2_char                *chr;
    unsigned                       chr_frame;

    /* TOWNSFOLK (session 13): a group of eight from record 6 of `CHAR.LZW` — drawn AFTER
     * the player (`0x5E1D` is called before `0x5FA6`), in frame list order:
     * first stationary 4..7, then walking 0..3. */
    const uw2_citizens            *citizens;
    const uw2_char                *town_chr;

    /* TOWNSFOLK LINE (`0xB800`): window `0xCB6C` — column 16, y 160, 36
     * columns x 128, style 0; text starts at column 18 to 49 (wrap at 32 characters),
     * first line 16 px below the top of the window. */
    const char                    *talk_text;
} city_frame;

static const char *city_message_text(void *ctx, unsigned number)
{
    const city_frame *f = (const city_frame *)ctx;

    if (f == NULL || f->msg_bank == NULL) {
        return NULL;
    }
    return uw2_text_at(f->msg_bank, number, 0);
}

/* ------------------------------------------------------------------ */
/* Building entry (dispatcher `0x1B330`, search `0x5D7E`).                */
/* ------------------------------------------------------------------ */
/* After EVERY step the game calls the dispatcher: it looks for an entrance from ZA_DAT on the
 * player's cell (`0x5D7E`), and if the building is CLOSED per the schedule of its type
 * (`cmp byte [737h],N` in the stubs of table `0x1B372`), it shows window
 * `0x1B203` with message 765 "It's closed..." and leaves the player in place.
 * Open buildings open their menus — not yet PORTED. */
static void city_building_check(const uw2_portmap_za *za, unsigned za_port,
                                const uw2_pm_player *p, unsigned tick,
                                int *closed_out, int *building_out)
{
    unsigned mx = 0;
    unsigned my = 0;
    int b;

    if (closed_out != NULL) {
        *closed_out = 0;
    }
    if (building_out != NULL) {
        *building_out = -1;
    }
    if (za == NULL || p == NULL) {
        return;
    }
    uw2_pm_player_map(p, &mx, &my);
    b = uw2_portmap_building_at(za, za_port, mx, my);
    if (building_out != NULL) {
        *building_out = b;
    }
    if (b < 0) {
        return;
    }
    if (closed_out != NULL && !uw2_portmap_building_open((unsigned)b, tick)) {
        *closed_out = 1;        /* FLAG: number 0 — valid building (Market) */
    }
}

/* Hero sprite frame: direction is taken from the player (0 up, 1 right,
 * 2 down, 3 left — `0x6700`..`0x671D`), phase — `DS:0x8EEA` (`0x5E1D`:
 * `xor word [0x8EEA],0x280`). Offset in the CHAR.LZW record = direction*0x500 +
 * phase*0x280, i.e. frame number = direction*2 + phase. */
static unsigned city_hero_frame(const uw2_pm_player *p, unsigned phase)
{
    return uw2_char_hero_frame((p != NULL) ? p->facing : 0u, phase);
}

static void city_render_frame(const city_frame *f)
{
    unsigned px0;
    unsigned py0;

    if (f->bg != NULL && f->bg_w == 640 && f->bg_h == 400) {
        memcpy(f->canvas, f->bg, (size_t)640 * 400);
    } else {
        memset(f->canvas, 0, (size_t)640 * 400);
    }
    /* 0x5CBE: view 23x23 at (96,8) */
    (void)uw2_portmap_draw_view(f->canvas, 640, 400, f->pm, f->player->left,
                                f->player->top);
    /* 0xD9DC: panel — text color 0 on background 7 */
    if (f->panel && f->ppa != NULL && f->pplay != NULL) {
        (void)uw2_portpanel_draw(f->font, f->ppa, f->canvas, 640, 400, f->pplay);
    }
    /* Tab menu (`0x20CAE` -> `0x13E31`): frame (74−width, y) width
     * width+4 and height (items+1)*24, items at step 24. */
    if (f->pmenu != NULL && f->pmenu_bank != NULL && f->pmenu->items > 0u) {
        (void)uw2_portmenu_draw(f->font, f->tiles, f->canvas, 640, 400,
                                f->pmenu_bank, f->pmenu, f->pmenu_cursor,
                                f->pmenu_mask);
    }
    /* `0x1B203`: "closed" window — frame (28, 48) 20 columns x 48 style 0
     * with `DATA1.LZW` tiles and message 765 at (30, 64). */
    if (f->closed_window && f->tiles != NULL) {
        uw2_dlg_rect box;
        uint16_t left = 0;
        uint16_t right = 0;
        uint16_t top = 0;

        box.x = (int16_t)UW2_PM_CLOSED_COL;
        box.y = (int16_t)UW2_PM_CLOSED_Y;
        box.w = (int16_t)UW2_PM_CLOSED_W;
        box.h = (int16_t)UW2_PM_CLOSED_H;
        (void)uw2_panel_draw(f->canvas, 640, 400, f->tiles, &box);
        uw2_panel_text_bounds(&box, &left, &right, &top);
        (void)left;
        (void)right;
        (void)top;
        if (f->closed_text != NULL && f->font != NULL) {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, (int)UW2_PM_CLOSED_TEXT_COL,
                                 (int)right, UW2_TEXT_LINE_HEIGHT,
                                 (int)UW2_PM_CLOSED_TEXT_COL,
                                 (int)UW2_PM_CLOSED_TEXT_Y);
            (void)uw2_font_draw_text_index(f->font, f->canvas, 640, 400, &cur,
                                           f->closed_text);
        }
    }
    /* Player: `CHAR.LZW` sprite (frame 640 = 4 blocks of 160: 128 image +
     * 32 mask, see `port/uw2_char.h`), placed on the map tiles — exactly how
     * `0x5CBE` places it. If there is no sprite (no archive) — old 32x32 frame
     * by XOR, so the frame isn't left without the player. */
    if (f->chr != NULL) {
        (void)uw2_char_blit(f->chr, f->chr_frame, f->pm, f->player->left,
                            f->player->top, f->player->x, f->player->y,
                            f->canvas, 640, 400);
    } else {
        px0 = UW2_PM_VIEW_X + f->player->x * 16u;
        py0 = UW2_PM_VIEW_Y + f->player->y * 16u;
        for (int k = 0; k < 32; k++) {
            const int xs[2] = { (int)px0 + k, (int)px0 + k };
            const int ys[2] = { (int)py0, (int)py0 + 31 };

            for (int s = 0; s < 2; s++) {
                const int x = xs[s];
                const int y = ys[s];

                if (x >= 0 && x < 640 && y >= 0 && y < 400) {
                    f->canvas[(size_t)y * 640 + (size_t)x] =
                        (uint8_t)(f->canvas[(size_t)y * 640 + (size_t)x] ^ 7u);
                }
            }
            for (int s = 0; s < 2; s++) {
                const int x = (s == 0) ? (int)px0 : (int)px0 + 31;
                const int y = (int)py0 + k;

                if (x >= 0 && x < 640 && y >= 0 && y < 400) {
                    f->canvas[(size_t)y * 640 + (size_t)x] =
                        (uint8_t)(f->canvas[(size_t)y * 640 + (size_t)x] ^ 7u);
                }
            }
        }
    }
    /* TOWNSFOLK: `0x5FA6` draws them AFTER the player (`0x5E1D`), stationary 4..7
     * before walking 0..3. Positions are map cells, the 32x32 sprite is drawn with the same
     * `0x5CBE` as the player's. */
    if (f->citizens != NULL && f->town_chr != NULL) {
        for (unsigned k = 0; k < f->citizens->drawn; k++) {
            const uw2_cit_sprite *s = &f->citizens->draw[k];
            const unsigned vx = s->x - f->player->left;
            const unsigned vy = s->y - f->player->top;

            if (s->x < f->player->left || s->y < f->player->top ||
                vx >= UW2_PM_VIEW_TILES || vy >= UW2_PM_VIEW_TILES) {
                continue;
            }
            (void)uw2_char_blit(f->town_chr, s->frame, f->pm, f->player->left,
                                f->player->top, vx, vy, f->canvas, 640, 400);
        }
    }
    /* LINE (`0xCB6C` = `call 0x756C` with ax=0x10, dx=0xA0, bx=0x24, height
     * 0x80, style 0): window (16, 160) 36 columns x 128, text from column 18 to 49
     * (wrap at 32 characters), first line 16 px below the top of the window. */
    if (f->talk_text != NULL && f->tiles != NULL) {
        uw2_dlg_rect box;

        box.x = (int16_t)UW2_CIT_TALK_COL;
        box.y = (int16_t)UW2_CIT_TALK_Y;
        box.w = (int16_t)UW2_CIT_TALK_W8;
        box.h = (int16_t)UW2_CIT_TALK_H;
        (void)uw2_panel_draw(f->canvas, 640, 400, f->tiles, &box);
        if (f->font != NULL) {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, (int)UW2_CIT_TALK_TEXT_COL,
                                 (int)UW2_CIT_TALK_TEXT_RIGHT,
                                 (int)UW2_CIT_TALK_STEP, (int)UW2_CIT_TALK_TEXT_COL,
                                 (int)UW2_CIT_TALK_TEXT_Y);
            (void)uw2_font_draw_text_index(f->font, f->canvas, 640, 400, &cur,
                                           f->talk_text);
        }
    }
}

/* Show the indexed canvas in the window (the same path in three places). */
static void city_present(const uint8_t *canvas, uint8_t dac[][3], uint8_t *rgb,
                         SDL_Texture *texture, SDL_Renderer *renderer)
{
    splash_render_dac(canvas, 640, 400, dac, rgb);
    SDL_UpdateTexture(texture, NULL, rgb, 640 * 3);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

/* ------------------------------------------------------------------ */
/* Townsfolk on the player's path (`0xB9E8`): "someone nearby" via `0x5EAF`.  */
/* ------------------------------------------------------------------ */
typedef struct {
    const uw2_citizens *citizens;
    unsigned            tick;
} city_near_ctx;

/* `0x5EAF` with `self = -1`: the player is not in the table, so only
 * townsfolk are checked (none at night). */
static unsigned city_near_cb(void *ctx, unsigned x, unsigned y)
{
    const city_near_ctx *n = (const city_near_ctx *)ctx;

    if (n == NULL || n->citizens == NULL) {
        return 0u;
    }
    return uw2_cit_near(n->citizens, NULL, -1, x, y, n->tick);
}

/* Substitute up to two `%s` into a message string (578 — port, 617 — commodity and are/is,
 * 640 — ship; argument order as in the game: first %s — first argument). */
static void city_message_fill(const char *src, const char *a1, const char *a2,
                              char *out, size_t n)
{
    size_t o = 0;
    const char *args[2] = { a1, a2 };
    unsigned next = 0;

    if (out == NULL || n == 0u) {
        return;
    }
    out[0] = '\0';
    if (src == NULL) {
        return;
    }
    for (const char *p = src; *p != '\0' && o + 1u < n; p++) {
        if (p[0] == '%' && p[1] == 's' && next < 2u && args[next] != NULL) {
            for (const char *a = args[next]; *a != '\0' && o + 1u < n; a++) {
                out[o++] = *a;
            }
            next++;
            p++;
            continue;
        }
        out[o++] = *p;
    }
    out[o] = '\0';
}

/* Line text by message number (`0xB800`). Indices 0..999 — `MESSAGE.DAT`,
 * 1000+ — `MESSAGE2.DAT` minus 1000. */
static const char *city_talk_text(const uw2_text_bank *msg, const uw2_text_bank *msg2,
                                 unsigned number)
{
    if (number >= 1000u) {
        return (msg2 != NULL) ? uw2_text_at(msg2, number - 1000u, 0) : NULL;
    }
    return (msg != NULL) ? uw2_text_at(msg, number, 0) : NULL;
}

/* A townsfolk line in full: message number (`0xB800`), text with substitutions
 * and the old man's SECOND line (`0x634E`: first 616, then 617 with commodity and
 * "are/is", or 618). `oldman_seen` — "the old man has already greeted": 0 — show
 * 616, 1 — show 617/618.
 * Returns the text (or NULL), writes the message number to `msgno_out`. */
static const char *city_talk_resolve(const uw2_text_bank *msg,
                                     const uw2_text_bank *msg2,
                                     const uint8_t *image, size_t image_size,
                                     const uw2_cit_talk_ctx *base, unsigned who,
                                     int *oldman_seen, char *out, size_t out_n,
                                     unsigned *msgno_out)
{
    char a1[64];
    char a2[8];
    unsigned no;

    a1[0] = '\0';
    a2[0] = '\0';
    no = uw2_cit_talk_message(base, who);
    if (who == 8u) {
        if (oldman_seen != NULL && *oldman_seen == 0) {
            if (oldman_seen != NULL) {
                *oldman_seen = 1;
            }
        } else {
            no = uw2_cit_talk_followup(base);
        }
    } else if (oldman_seen != NULL) {
        *oldman_seen = 0;
    }
    (void)uw2_cit_talk_args(image, image_size, base, who, a1, sizeof a1, a2,
                            sizeof a2);
    if (msgno_out != NULL) {
        *msgno_out = no;
    }
    {
        const char *txt = city_talk_text(msg, msg2, no);

        city_message_fill(txt, (a1[0] != '\0') ? a1 : NULL,
                          (a2[0] != '\0') ? a2 : NULL, out, out_n);
        return (txt != NULL) ? out : NULL;
    }
}

/* ------------------------------------------------------------------ */
/* "Fleet Info" form (`0x22461`): sea, ships in formation, panel.       */
/* ------------------------------------------------------------------ */
/* `GRAPH.DAT` frame is placed WITHOUT transparency: both the city background (`0x58B7` in
 * `0x8BF6`) and the ship type image go the same path `0x0F88` → writer
 * `0x0EDA` writes all four planes (color 0 too; verified from the body —
 * `notes/findings/port-screen.md` §17.1). The former skip of zero left holes in the type
 * image: its background is the same dithered grid, not "empty". */
static void fi_blit_ship(uint8_t *canvas, int w, int h, const uw2_frame *fr, int x0,
                         int y0)
{
    if (canvas == NULL || fr == NULL || fr->pixels == NULL) {
        return;
    }
    for (int y = 0; y < fr->height; y++) {
        for (int x = 0; x < fr->width; x++) {
            const uint8_t v = fr->pixels[(size_t)y * (size_t)fr->width + (size_t)x];
            const int px = x0 + x;
            const int py = y0 + y;

            if (px >= 0 && px < w && py >= 0 && py < h) {
                canvas[(size_t)py * (size_t)w + (size_t)px] = v;
            }
        }
    }
}

/* `KAO` portrait by archive record number — 64x80 WITHOUT transparency (`0x79FE`
 * via `0x55E`: `push 0; push 0x50; push 8; push y; push x`). */
/* `KAO.LZW` record into the frame: both the large portrait (64×80) and the small image
 * (48×48). `pw`/`ph` (if not NULL) — size of what was drawn. */
static int kao_blit_any(uint8_t *canvas, int w, int h, const char *dir,
                        unsigned index, int x0, int y0, int *pw_out,
                        int *ph_out)
{
    uw2_buf file;
    uw2_buf rec;
    uw2_archive arch;
    uw2_err err = {{0}};
    uint8_t pix[UW2_KAO_WIDE_W * UW2_KAO_WIDE_H];
    char path[512];
    int pw = 0;
    int ph = 0;
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&rec, 0, sizeof rec);
    memset(&arch, 0, sizeof arch);
    (void)snprintf(path, sizeof path, "%s/KAO.LZW", dir);
    if (uw2_read_file(path, &file, &err) &&
        uw2_archive_open(file.data, file.size, &arch, &err) &&
        (size_t)index < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)index, &rec, &err) &&
        uw2_kao_decode(rec.data, rec.size, pix, &pw, &ph, &err)) {
        for (int row = 0; row < ph; row++) {
            for (int col = 0; col < pw; col++) {
                const int px = x0 + col;
                const int py = y0 + row;

                if (px >= 0 && px < w && py >= 0 && py < h) {
                    canvas[(size_t)py * (size_t)w + (size_t)px] =
                        (uint8_t)(pix[row * pw + col] & 0x07u);
                }
            }
        }
        ok = 1;
    }
    if (pw_out != NULL) {
        *pw_out = pw;
    }
    if (ph_out != NULL) {
        *ph_out = ph;
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

static int kao_blit_record(uint8_t *canvas, int w, int h, const char *dir,
                           unsigned index, int x0, int y0)
{
    int pw = 0;
    int ph = 0;

    if (!kao_blit_any(canvas, w, h, dir, index, x0, y0, &pw, &ph)) {
        return 0;
    }
    return (pw == UW2_KAO_WIDE_W && ph == UW2_KAO_WIDE_H) ? 1 : 0;
}

/* Message string with one `%s` (919 "Commodore %s"). */
static void fi_str(const uw2_font *font, uint8_t *canvas, int x, int y,
                   const uw2_text_bank *msg, unsigned number, const char *arg)
{
    const char *tpl;

    if (font == NULL || msg == NULL) {
        return;
    }
    tpl = uw2_text_at(msg, number, 0);
    if (tpl == NULL) {
        return;
    }
    {
        char buf[128];
        const char *pct = strchr(tpl, '%');
        size_t head = (pct != NULL) ? (size_t)(pct - tpl) : strlen(tpl);

        if (head > sizeof buf - 32u) {
            head = sizeof buf - 32u;
        }
        memcpy(buf, tpl, head);
        (void)snprintf(buf + head, sizeof buf - head, "%s",
                       (arg != NULL) ? arg : "");
        {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, x / 8, 639 / 8, UW2_TEXT_LINE_HEIGHT, x / 8, y);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, buf);
        }
    }
}

/* Bare string (`%s` from `DS:0xAC51`) in color `colour` — like the "last name" after 919. */
static void fi_str_ink(const uw2_font *font, uint8_t *canvas, int x, int y,
                       const char *arg, int colour)
{
    char buf[64];
    uw2_text_cursor cur;

    if (font == NULL) {
        return;
    }
    (void)snprintf(buf, sizeof buf, "\x1b" "C%d%s", colour & 0x0F,
                   (arg != NULL) ? arg : "");
    uw2_text_cursor_init(&cur, x / 8, 639 / 8, UW2_TEXT_LINE_HEIGHT, x / 8, y);
    (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, buf);
}

/* Message string with one `%d`. */
static void fi_line(const uw2_font *font, uint8_t *canvas, int x, int y,
                    const uw2_text_bank *msg, unsigned number, int value)
{
    const char *tpl;

    if (font == NULL || msg == NULL) {
        return;
    }
    tpl = uw2_text_at(msg, number, 0);
    if (tpl == NULL) {
        return;
    }
    {
        char buf[96];
        const char *pct = strchr(tpl, '%');
        size_t head = (pct != NULL) ? (size_t)(pct - tpl) : strlen(tpl);

        if (head > sizeof buf - 16u) {
            head = sizeof buf - 16u;
        }
        memcpy(buf, tpl, head);
        buf[head] = '\0';
        (void)snprintf(buf + head, sizeof buf - head, "%d",
                       value);
        {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, x / 8, 639 / 8, UW2_TEXT_LINE_HEIGHT, x / 8, y);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, buf);
        }
    }
}

/* Two numbers in one string (922/923/924). */
static void fi_pair(const uw2_font *font, uint8_t *canvas, int x, int y,
                    const uw2_text_bank *msg, unsigned number, int a, int b)
{
    const char *tpl;

    if (font == NULL || msg == NULL) {
        return;
    }
    tpl = uw2_text_at(msg, number, 0);
    if (tpl == NULL) {
        return;
    }
    {
        char buf[128];
        size_t o = 0;
        int done = 0;

        for (const char *p = tpl; *p != '\0' && o + 24u < sizeof buf; p++) {
            if (p[0] == '%' && (p[1] == '3' || p[1] == '4' || p[1] == '5')) {
                o += (size_t)snprintf(buf + o, sizeof buf - o, "%d",
                                      (done == 0) ? a : b);
                done++;
                p += 3;                     /* skip "%3d"/"%4d"/"%5d" */
                continue;
            }
            buf[o++] = *p;
        }
        buf[o] = '\0';
        {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, x / 8, 639 / 8, UW2_TEXT_LINE_HEIGHT, x / 8, y);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, buf);
        }
    }
}

/* Draw the form in full. Returns 1 if drawn. */
static int city_fleet_info_draw(uint8_t *canvas, const char *art_path,
                                const char *dir, const uint8_t *image,
                                size_t image_size, const uw2_fi_info *fi,
                                const uw2_panel_tiles *tiles,
                                const uw2_font *font, const uw2_text_bank *msg)
{
    uw2_buf art;
    int ok = 0;

    memset(&art, 0, sizeof art);
    if (canvas == NULL || fi == NULL || tiles == NULL) {
        return 0;
    }
    /* sea: tile `DATA1.014 0x2BA0` — take raw record 14 */
    {
        uw2_buf dfile;
        uw2_archive arch;
        uw2_buf rec;
        uw2_err err = {{0}};

        memset(&dfile, 0, sizeof dfile);
        memset(&arch, 0, sizeof arch);
        memset(&rec, 0, sizeof rec);
        {
            char p2[512];

            (void)snprintf(p2, sizeof p2, "%s/DATA1.LZW", dir);
            if (uw2_read_file(p2, &dfile, &err) &&
                uw2_archive_open(dfile.data, dfile.size, &arch, &err) &&
                uw2_archive_extract(dfile.data, dfile.size, &arch, 14, &rec, &err)) {
                uw2_fi_draw_sea(canvas, 640, 400, rec.data, rec.size);
                ok = 1;
            }
        }
        uw2_buf_free(&rec);
        uw2_buf_free(&dfile);
    }
    if (!ok) {
        memset(canvas, 0, (size_t)640 * 400);
    }
    /* ships: type image (`GRAPH.DAT` record 28 + type) at the formation point */
    if (uw2_read_file(art_path, &art, &(uw2_err){{0}})) {
        for (unsigned k = 0; k < fi->ships && k < UW2_FI_POSITIONS; k++) {
            uw2_frame fr;
            int x = 0;
            int y = 0;
            uw2_err ferr = {{0}};

            memset(&fr, 0, sizeof fr);
            uw2_fi_position(image, image_size, k, &x, &y);
            if (uw2_export_frame(art.data, art.size,
                                 (int)(UW2_FI_SHIP_REC + fi->type[k]), &fr, &ferr)) {
                fi_blit_ship(canvas, 640, 400, &fr, x, y);
                uw2_frame_free(&fr);
            }
        }
        uw2_buf_free(&art);
    }
    (void)uw2_fi_draw_panel(canvas, 640, 400, fi->ships == 0u);
    if (fi->ships == 0u) {
        fi_line(font, canvas, 88, 314, msg, UW2_FI_E_NO_SHIP, 0);
        return 1;
    }
    /* Commodore: black square 64x80 at (8, 312) (`0x906(x=1, y=0x138, w=8,
     * h=0x50, color 0)`), `KAO` portrait (`0x7A5A` → `0x79FE`), lines
     * 919 "Commodore %s" (88, 314), last name (168, 330), 920 "Navigation
     * Level %3d" (88, 356), 921 "Battle Level %3d" (88, 378). */
    if (fi->has_commodore) {
        for (int yy = 0; yy < UW2_FI_PORTRAIT_H; yy++) {
            for (int xx = 0; xx < UW2_FI_PORTRAIT_W; xx++) {
                const int px = UW2_FI_PORTRAIT_X + xx;
                const int py = UW2_FI_PORTRAIT_Y + yy;

                if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                    canvas[(size_t)py * 640u + (size_t)px] = 0u;
                }
            }
        }
        if (!fi->portrait_special) {
            (void)kao_blit_record(canvas, 640, 400, dir, fi->portrait,
                                  UW2_FI_PORTRAIT_X, UW2_FI_PORTRAIT_Y);
        }
        fi_str(font, canvas, UW2_FI_COMMODORE_X, UW2_FI_COMMODORE_Y, msg,
               UW2_FI_E_COMMODORE, fi->comm_first);
        fi_str_ink(font, canvas, UW2_FI_LASTNAME_X, UW2_FI_LASTNAME_Y,
                   fi->comm_last, 6);
        fi_line(font, canvas, UW2_FI_NAV_X, UW2_FI_NAV_Y, msg, UW2_FI_E_NAV,
                (int)fi->nav_level);
        fi_line(font, canvas, UW2_FI_BATTLE_X, UW2_FI_BATTLE_Y, msg, UW2_FI_E_BATTLE,
                (int)fi->battle_level);
    }
    fi_pair(font, canvas, 272, 320, msg, UW2_FI_E_TACKCREW, (int)fi->tacking,
            (int)fi->crew);
    fi_pair(font, canvas, 272, 344, msg, UW2_FI_E_POWGUNS, (int)fi->power,
            (int)fi->guns);
    fi_pair(font, canvas, 272, 368, msg, UW2_FI_E_DURBAT, (int)fi->durability,
            (int)fi->battles);
    return 1;
}

/* ------------------------------------------------------------------ */
/* "Ship Info" form (`0x21415` = image `0x1BE15`): ship card.   */
/* ------------------------------------------------------------------ */
/* Card line: template (message or image string), arguments, position.
 * `col` — text column (x = col*8), `right` — wrap boundary. */
static void si_text(const uw2_font *font, uint8_t *canvas, int col, int right,
                    int y, const char *tpl, const uw2_si_arg *args,
                    unsigned nargs)
{
    char buf[256];
    uw2_text_cursor cur;

    if (font == NULL || tpl == NULL) {
        return;
    }
    uw2_si_fmt(buf, sizeof buf, tpl, args, nargs);
    uw2_text_cursor_init(&cur, col, right, UW2_SI_LINE_STEP, col, y);
    (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, buf);
}

/* Draw the card over the current canvas (in the game it is laid over the city
 * screen). Order — exactly as in `0x1BE15`: window, type image, figure,
 * icons with numbers, bar, left column, seven right lines with bars. */
static int city_ship_info_draw(uint8_t *canvas, const char *art_path,
                               const char *dir, const uint8_t *image,
                               size_t image_size, const uw2_si_card *c,
                               const uw2_panel_tiles *tiles,
                               const uw2_font *font, const uw2_text_bank *msg,
                               const uw2_text_bank *menu)
{
    uw2_si_layout lay;
    uw2_dlg_rect box;
    const char *tpl;
    unsigned i;

    if (canvas == NULL || c == NULL || tiles == NULL || !c->valid) {
        return 0;
    }
    (void)image;
    (void)image_size;
    uw2_si_layout_get(UW2_SI_PANEL_COL, &lay);
    /* 1. window: `0x707B(15, 32, 43, style 0, h=336)` — tile frame and field 7 */
    box.x = (uint16_t)UW2_SI_PANEL_COL;
    box.y = (uint16_t)UW2_SI_PANEL_Y;
    box.w = (uint16_t)UW2_SI_PANEL_W;
    box.h = (uint16_t)UW2_SI_PANEL_H;
    if (!uw2_panel_draw(canvas, 640, 400, tiles, &box)) {
        return 0;
    }
    /* 2. SHIP TYPE image: `0x7DE5(col+2, 48, type)` → `GRAPH.DAT`
     * record 28+type, 128x96, without transparency */
    {
        uw2_buf art;
        uw2_err aerr = {{0}};

        memset(&art, 0, sizeof art);
        if (art_path != NULL && uw2_read_file(art_path, &art, &aerr)) {
            uw2_frame fr;
            uw2_err ferr = {{0}};

            memset(&fr, 0, sizeof fr);
            if (uw2_export_frame(art.data, art.size,
                                 (int)(UW2_SI_SHIP_REC + c->type), &fr, &ferr)) {
                fi_blit_ship(canvas, 640, 400, &fr, lay.ship_x, lay.ship_y);
                uw2_frame_free(&fr);
            }
        }
        uw2_buf_free(&art);
    }
    /* 3. figure (`supplies+0x1D != 0`): `0x3D2(col+19, 48, 6, 48, 0, 0)` from
     * `C:TRANSIT.DAT` at `0x1980 + 0x480*n` */
    if (c->figurehead > 0u && c->figurehead < UW2_SI_TRANSIT_COUNT) {
        uw2_buf tr;
        char path[512];
        uw2_err terr = {{0}};
        const size_t at = UW2_SI_TRANSIT_OFS + (size_t)c->figurehead * 0x480u;

        memset(&tr, 0, sizeof tr);
        (void)snprintf(path, sizeof path, "%s/TRANSIT.DAT", dir);
        if (uw2_read_file(path, &tr, &terr) && at + UW2_SI_FIG_BYTES <= tr.size) {
            uw2_si_draw_planar4(canvas, 640, 400, tr.data + at, lay.fig_x,
                                lay.fig_y, UW2_SI_FIG_W, UW2_SI_FIG_H);
        }
        uw2_buf_free(&tr);
    }
    /* 4. four icons (`DATA1.014 0x20D0 + 0x100*n`) and `%4d` numbers under them */
    {
        uw2_buf d14;
        uw2_archive arch;
        uw2_buf rec;
        uw2_err derr = {{0}};
        unsigned nums[4];

        memset(&d14, 0, sizeof d14);
        memset(&arch, 0, sizeof arch);
        memset(&rec, 0, sizeof rec);
        nums[0] = c->water;
        nums[1] = c->food;
        nums[2] = c->lumber;
        nums[3] = c->shot;
        {
            char path[512];

            (void)snprintf(path, sizeof path, "%s/DATA1.LZW", dir);
            if (uw2_read_file(path, &d14, &derr) &&
                uw2_archive_open(d14.data, d14.size, &arch, &derr) &&
                uw2_archive_extract(d14.data, d14.size, &arch, 14, &rec, &derr)) {
                for (i = 0; i < 4u; i++) {
                    const size_t at = UW2_SI_ICON_OFS + (size_t)i * UW2_SI_ICON_BYTES;

                    if (at + UW2_SI_ICON_BYTES <= rec.size) {
                        uw2_si_draw_planar4(canvas, 640, 400, rec.data + at,
                                            lay.icon_x[i], lay.icon_y[i],
                                            UW2_SI_ICON_W, UW2_SI_ICON_H);
                    }
                }
            }
        }
        uw2_buf_free(&rec);
        uw2_archive_free(&arch);
        uw2_buf_free(&d14);
        if (font != NULL && image != NULL &&
            UW2_SI_DS_OFFSET + UW2_SI_DS_INT4 < image_size) {
            const char *fmt = (const char *)(image + UW2_SI_DS_OFFSET +
                                             UW2_SI_DS_INT4);

            for (i = 0; i < 4u; i++) {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)nums[i]) };

                si_text(font, canvas, lay.num_x[i] / 8, lay.text_right,
                        lay.num_y[i], fmt, a, 1u);
            }
        }
    }
    /* 5. red bar `0x906(col+21, 128, 1, 224, color 2)` */
    for (int row = 0; row < lay.strip_h; row++) {
        for (int xx = 0; xx < lay.strip_w; xx++) {
            const int px = lay.strip_x + xx;
            const int py = lay.strip_y + row;

            if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                canvas[(size_t)py * 640u + (size_t)px] = (uint8_t)UW2_SI_STRIP_INK;
            }
        }
    }
    /* 6. left column */
    if (font != NULL && msg != NULL) {
        /* ship name (884) — centered at x 200 (`col = 25 − len/2`) */
        const size_t nl = strlen(c->name);
        const int ncol = (int)UW2_SI_NAME_CENTRE - (int)(nl / 2u);

        tpl = uw2_text_at(msg, UW2_SI_E_NAME, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_STR(c->name) };

            si_text(font, canvas, ncol, lay.text_right, lay.name_y, tpl, a, 1u);
        }
        /* model name: `0x4977(DS:0xABB5 "%s", type record)` */
        tpl = (image != NULL && UW2_SI_DS_OFFSET + UW2_SI_DS_MODEL < image_size)
                  ? (const char *)(image + UW2_SI_DS_OFFSET + UW2_SI_DS_MODEL)
                  : "%s";
        {
            const uw2_si_arg a[1] = { UW2_SI_STR(c->model) };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.model_y, tpl,
                    a, 1u);
        }
        /* "Captain   %s" (885) and last name `0x4977(DS:0xABB8, +9)` */
        tpl = uw2_text_at(msg, UW2_SI_E_CAPTAIN, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_STR(c->captain_first) };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.captain_y,
                    tpl, a, 1u);
        }
        tpl = (image != NULL && UW2_SI_DS_OFFSET + UW2_SI_DS_LASTNAME < image_size)
                  ? (const char *)(image + UW2_SI_DS_OFFSET + UW2_SI_DS_LASTNAME)
                  : "%s";
        {
            const uw2_si_arg a[1] = { UW2_SI_STR(c->captain_last) };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.last_y, tpl,
                    a, 1u);
        }
        /* "Guns %13s" (887) with the gun type name (table `DS:0x09CE`) */
        tpl = uw2_text_at(msg, UW2_SI_E_GUNS, 0);
        {
            const char *gn = uw2_si_gun_name(image, image_size, c->gun_type);
            const uw2_si_arg a[1] = { UW2_SI_STR((gn != NULL) ? gn : "?") };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.guns_y, tpl,
                    a, 1u);
        }
        /* "%3d/%3d" (888) — only if gun type (`status & 7`) is not 0 */
        if (c->gun_type != 0u) {
            const uw2_si_arg a[2] = { UW2_SI_INT((int)c->guns),
                                      UW2_SI_INT((int)c->gun_spaces) };

            tpl = uw2_text_at(msg, UW2_SI_E_GUNSP, 0);
            si_text(font, canvas, lay.gunsp_col, lay.text_right, lay.gunsp_y, tpl,
                    a, 2u);
        }
        /* «Minimum Crew   %3d» (891) */
        tpl = uw2_text_at(msg, UW2_SI_E_MINCREW, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_INT((int)c->min_crew) };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.mincrew_y,
                    tpl, a, 1u);
        }
        /* crew shares — image strings (`DS:0xABBB/0xABD4/0xABED`) */
        {
            const uint16_t dss[3] = { UW2_SI_DS_NAV, UW2_SI_DS_LOOK,
                                      UW2_SI_DS_COMBAT };
            const unsigned vals[3] = { c->nav, c->look, c->combat };
            const int ys[3] = { lay.nav_y, lay.look_y, lay.combat_y };

            for (i = 0; i < 3u; i++) {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)vals[i]) };

                if (image == NULL ||
                    UW2_SI_DS_OFFSET + (size_t)dss[i] >= image_size) {
                    continue;
                }
                tpl = (const char *)(image + UW2_SI_DS_OFFSET + dss[i]);
                si_text(font, canvas, lay.text_left, lay.text_right, ys[i], tpl,
                        a, 1u);
            }
        }
        /* "Load          " (892) + "%3d%%" (893) — on one line */
        {
            char buf[128];
            char pct[32];
            const char *a892 = uw2_text_at(msg, UW2_SI_E_LOAD, 0);
            const char *a893 = uw2_text_at(msg, UW2_SI_E_LOADPCT, 0);
            const uw2_si_arg a[1] = { UW2_SI_INT((int)c->load_pct) };

            if (a892 != NULL && a893 != NULL) {
                uw2_si_fmt(pct, sizeof pct, a893, a, 1u);
                (void)snprintf(buf, sizeof buf, "%s%s", a892, pct);
                si_text(font, canvas, lay.text_left, lay.text_right, lay.load_y,
                        buf, NULL, 0u);
            }
        }
        /* «Speed … %3dKT» (894) */
        tpl = uw2_text_at(msg, UW2_SI_E_SPEED, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_INT((int)c->speed) };

            si_text(font, canvas, lay.text_left, lay.text_right, lay.speed_y, tpl,
                    a, 1u);
        }
    }
    /* 7. seven right lines: label from record 41 of `MENU.DAT`, "%-10s%4d/%3d"
     * (895) and bar `0x8F89`+`0x906A` */
    if (font != NULL && msg != NULL) {
        tpl = uw2_text_at(msg, UW2_SI_E_ROW, 0);
        for (i = 0; i < UW2_SI_ROWS; i++) {
            const char *label = (menu != NULL) ? uw2_text_at(menu, 41u, i) : NULL;
            const uw2_si_arg a[3] = { UW2_SI_STR((label != NULL) ? label : "?"),
                                      UW2_SI_INT((int)c->row_value[i]),
                                      UW2_SI_INT((int)c->row_max[i]) };

            si_text(font, canvas, lay.row_x / 8, lay.text_right, lay.row_y[i], tpl,
                    a, 3u);
            uw2_si_draw_bar(canvas, 640, 400, lay.bar_x[i], lay.bar_y[i],
                            uw2_si_row_percent(c, i), UW2_SI_BAR_RED,
                            UW2_SI_BAR_BLUE);
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Crew ship list (`0x23BF6` = image `0x1E5F6`) and panel        */
/* "Assign Crew" (`0x24897` = image `0x1F297`).                          */
/* ------------------------------------------------------------------ */
/* Frame tiles are needed with STYLE 1 (`push 1` before `0x707B` in the list), while
 * the city set is loaded with style 0 — so take record 14 again. */
static int cl_load_tiles(const char *dir, unsigned style, uw2_panel_tiles *out)
{
    uw2_buf d14;
    uw2_archive arch;
    uw2_buf rec;
    uw2_err err = {{0}};
    char path[512];
    int ok = 0;

    memset(&d14, 0, sizeof d14);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    (void)snprintf(path, sizeof path, "%s/DATA1.LZW", dir);
    if (uw2_read_file(path, &d14, &err) &&
        uw2_archive_open(d14.data, d14.size, &arch, &err) &&
        uw2_archive_extract(d14.data, d14.size, &arch, 14, &rec, &err)) {
        ok = uw2_panel_load(rec.data, rec.size, style, out, &err);
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&d14);
    return ok;
}

/* String from the image by DS offset (or fallback text). */
static const char *cl_ds(const uint8_t *image, size_t image_size, uint16_t ds,
                         const char *fallback)
{
    if (image != NULL && UW2_CL_DS_OFFSET + (size_t)ds < image_size) {
        return (const char *)(image + UW2_CL_DS_OFFSET + ds);
    }
    return fallback;
}

/* Ship list (`0x1E5F6`): window style 1, heading, rows. */
static int city_crew_list_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_cl_list *cl,
                               const uw2_font *font, const uw2_text_bank *msg)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;
    const int right = (int)UW2_CL_PANEL_COL + (int)UW2_CL_PANEL_W - 2;

    if (canvas == NULL || cl == NULL || font == NULL || msg == NULL || !cl->valid) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, UW2_CL_STYLE, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)UW2_CL_PANEL_COL;
    box.y = (uint16_t)UW2_CL_PANEL_Y;
    box.w = (uint16_t)UW2_CL_PANEL_W;
    box.h = (uint16_t)uw2_cl_height(cl->rows);
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    /* heading `DS:0xAD38` at (26, 48) */
    si_text(font, canvas, (int)UW2_CL_HEADER_COL, right, (int)UW2_CL_HEADER_Y,
            cl_ds(image, image_size, UW2_CL_DS_HEADER,
                  "\x1b" "C1Nav. Look Cmbat Load Spd\x1b" "C0"),
            NULL, 0u);
    for (unsigned r = 0; r < cl->rows; r++) {
        const uw2_cl_row *row = &cl->row[r];
        const int y = (int)UW2_CL_ROW_Y0 + (int)UW2_CL_ROW_H * (int)r;

        /* ship name in column 15 (`DS:0xAD58` "%s") */
        si_text(font, canvas, (int)UW2_CL_NAME_COL, right, y,
                cl_ds(image, image_size, UW2_CL_DS_NAME, "%s"),
                (const uw2_si_arg[1]){ UW2_SI_STR(row->name) }, 1u);
        /* from column 27 — either "Scrapped" or five numbers */
        if (row->scrapped) {
            si_text(font, canvas, (int)UW2_CL_NUM_COL, right, y,
                    cl_ds(image, image_size, UW2_CL_DS_SCRAPPED,
                          "\x1b" "C2Scrapped\x1b" "C0"),
                    NULL, 0u);
        } else {
            const uw2_si_arg a[5] = { UW2_SI_INT((int)row->nav),
                                      UW2_SI_INT((int)row->look),
                                      UW2_SI_INT((int)row->combat),
                                      UW2_SI_INT((int)row->load_pct),
                                      UW2_SI_INT((int)row->speed) };

            si_text(font, canvas, (int)UW2_CL_NUM_COL, right, y,
                    cl_ds(image, image_size, UW2_CL_DS_NUMBERS,
                          "%3d  %3d  %3d  %3d%% %3d"),
                    a, 5u);
        }
    }
    return 1;
}

/* "Assign Crew" panel (`0x1F297` → `0x1F17C` + `0x1F071`). */
static int city_assign_crew_draw(uint8_t *canvas, const char *dir,
                                 const uint8_t *image, size_t image_size,
                                 const uint8_t shares[3], unsigned crew,
                                 const uw2_font *font, const uw2_text_bank *msg)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;
    uw2_buf d14;
    uw2_archive arch;
    uw2_buf rec;
    uw2_err err = {{0}};
    char path[512];
    const int right = (int)UW2_AC_PANEL_COL + (int)UW2_AC_PANEL_W - 2;
    static const uint16_t labels[3] = { UW2_AC_DS_LABELS, UW2_AC_DS_LABELS + 0x0B,
                                        UW2_AC_DS_LABELS + 0x13 };
    unsigned r;

    if (canvas == NULL || shares == NULL || font == NULL || msg == NULL) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, UW2_AC_STYLE, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)UW2_AC_PANEL_COL;
    box.y = (uint16_t)UW2_AC_PANEL_Y;
    box.w = (uint16_t)UW2_AC_PANEL_W;
    box.h = (uint16_t)UW2_AC_PANEL_H;
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    /* `0x41C7(DS:0xAE2D)` — "ESC C0 ESC B7" (background 7) before the labels */
    si_text(font, canvas, (int)UW2_AC_LABEL_COL, right, (int)UW2_AC_ROW_Y0,
            cl_ds(image, image_size, UW2_AC_DS_OPAQUE, ""), NULL, 0u);
    /* three lines: label, percentage bar, "%4d :%3d%%" */
    for (r = 0; r < UW2_AC_ROWS; r++) {
        const int y = (int)UW2_AC_ROW_Y0 + (int)UW2_AC_ROW_DY * (int)r;
        const unsigned share_pct = shares[r];
        const unsigned people = (crew * share_pct) / 100u;
        const uw2_si_arg a[2] = { UW2_SI_INT((int)people),
                                  UW2_SI_INT((int)share_pct) };
        static const char *const fallback[3] = { "Navigation", "Lookout",
                                                 "Combat" };

        si_text(font, canvas, (int)UW2_AC_LABEL_COL, right, y,
                cl_ds(image, image_size, labels[r], fallback[r]), NULL, 0u);
        uw2_mc_draw_short_bar(canvas, 640, 400, (int)UW2_AC_BAR_COL,
                              y + UW2_AC_BAR_Y_ADD, share_pct, UW2_MC_BAR_RED,
                              UW2_MC_BAR_BLUE);
        si_text(font, canvas, (int)UW2_AC_VALUE_COL, right,
                y + UW2_AC_VALUE_Y_ADD,
                cl_ds(image, image_size, UW2_AC_DS_VALUE, "%4d :%3d%%"), a, 2u);
    }
    /* arrows: `DATA1.014` `0x390` (left, column 63) and `0x410` (right, 74),
     * 2 bytes × 16 rows, four planes one byte each (`0x3D2`) */
    memset(&d14, 0, sizeof d14);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    (void)snprintf(path, sizeof path, "%s/DATA1.LZW", dir);
    if (uw2_read_file(path, &d14, &err) &&
        uw2_archive_open(d14.data, d14.size, &arch, &err) &&
        uw2_archive_extract(d14.data, d14.size, &arch, 14, &rec, &err)) {
        for (r = 0; r < UW2_AC_ROWS; r++) {
            const int y = (int)UW2_AC_ROW_Y0 + (int)UW2_AC_ROW_DY * (int)r;
            const size_t at_l = UW2_AC_ARROW_L_OFS;
            const size_t at_r = UW2_AC_ARROW_R_OFS;

            if (at_l + UW2_AC_ARROW_BYTES <= rec.size) {
                uw2_si_draw_planar4(canvas, 640, 400, rec.data + at_l,
                                    (int)UW2_AC_LEFT_COL * 8, y, UW2_AC_ARROW_W,
                                    UW2_AC_ARROW_H);
            }
            if (at_r + UW2_AC_ARROW_BYTES <= rec.size) {
                uw2_si_draw_planar4(canvas, 640, 400, rec.data + at_r,
                                    (int)UW2_AC_RIGHT_COL * 8, y, UW2_AC_ARROW_W,
                                    UW2_AC_ARROW_H);
            }
        }
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&d14);
    return 1;
}

/* ------------------------------------------------------------------ */
/* "Scrap" (Fleet tab, item 3; `0x20E28` → list `0x1E5F6` +      */
/* `0x1F512`): question window `0x1F3D6` (128,160) 36 × 128, style 1.     */
/* ------------------------------------------------------------------ */
/* Message text from `MESSAGE.DAT` (or fallback, as in the game database). */
static const char *sc_msg_text(const uw2_text_bank *msg, unsigned number)
{
    const char *t = (msg != NULL) ? uw2_text_at(msg, number, 0) : NULL;

    if (t != NULL) {
        return t;
    }
    if (number == UW2_SC_E_ONE_SHIP) {
        return "We only have one ship.";
    }
    if (number == UW2_SC_E_FLAGSHIP) {
        return "You can't get rid of your flagship. Transfer your Commodore "
               "to another ship.";
    }
    if (number == UW2_SC_E_CONFIRM) {
        return "Is it OK to get rid of %s?";
    }
    return "";
}

/* "Scrap" question window: `0x1F3D6` (`0x756C(16, 36, 160, style 1, 128)`) —
 * (128, 160) 288 × 128, text at (18, 176) with bounds 18..49 (`0x749C`:
 * `[0x87F8] = col+2`, `[0x87FA] = col+w-3`, `0x44CE(col+2, y+0x10)`).
 * `arg` is substituted into `%s`; `with_yesno` draws the YES/NO frame (`0xFC4:0x4529`)
 * 24 px below the message line (`0x141C1`: `y + 0x18`). */
static int city_scrap_draw(uint8_t *canvas, const char *dir,
                           const char *art_path, const uw2_font *font,
                           const uw2_text_bank *msg, unsigned number,
                           const char *arg, int with_yesno)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;
    const int left = (int)UW2_SC_WIN_COL + (int)UW2_SC_TEXT_DX;
    const int right = (int)UW2_SC_WIN_COL + (int)UW2_SC_WIN_W -
                      (int)UW2_SC_TEXT_RDX;
    const int y = (int)UW2_SC_WIN_Y + (int)UW2_SC_TEXT_DY;

    if (canvas == NULL) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, UW2_SC_WIN_STYLE, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)UW2_SC_WIN_COL;
    box.y = (uint16_t)UW2_SC_WIN_Y;
    box.w = (uint16_t)UW2_SC_WIN_W;
    box.h = (uint16_t)UW2_SC_WIN_H;
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    if (font != NULL) {
        const char *tpl = sc_msg_text(msg, number);
        const uw2_si_arg a[1] = { UW2_SI_STR(arg) };

        si_text(font, canvas, left, right, y, tpl, a,
                (strchr(tpl, '%') != NULL) ? 1u : 0u);
    }
    if (with_yesno) {
        uw2_yesno ask;
        uint8_t *art = NULL;
        int aw = 0;
        int ah = 0;
        uw2_err err = {{0}};

        memset(&ask, 0, sizeof ask);
        uw2_yesno_init(&ask, 0, 0);
        uw2_yesno_place_default(&ask, left, right,
                                y + (int)UW2_SC_LINE_STEP);
        if (art_path != NULL &&
            load_graph_record_idx(art_path, 0, &art, &aw, &ah, &err) &&
            art != NULL) {
            (void)uw2_yesno_draw(canvas, 640, 400, art, aw, ah, &ask);
        }
        free(art);
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fleet/Crew tab forms over the ship list (session 15):         */
/*   Transfer Cargo (Fleet 6, `0x1FCFE`), Change Captain (`0x1EA0D`),   */
/*   Change Job Duty (`0x1ED01`), Transfer Crew (`0x1EF73`).            */
/* ------------------------------------------------------------------ */
/* Rectangle fill specified in 8-pixel COLUMNS (`0:0x906`
 * takes a column, y, width in columns, height in pixels and a color). */
static void xf_fill_cols(uint8_t *canvas, int col, int y, int wcols, int h,
                         uint8_t color)
{
    for (int row = 0; row < h; row++) {
        for (int i = 0; i < wcols * 8; i++) {
            const int px = col * 8 + i;
            const int py = y + row;

            if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                canvas[(size_t)py * 640u + (size_t)px] = color;
            }
        }
    }
}

/* Cargo row item name: supply (`DS:0xAE66`, 4 pointer words) or
 * commodity (`DS:0x92A`). Returns NULL if the id is outside the tables. */
static const char *xf_item_name(const uint8_t *image, size_t image_size,
                                unsigned id, char *buf, size_t buf_n)
{
    if ((id & UW2_TC_ID_WATER) != 0u) {
        const unsigned k = id & 0x7Fu;
        const size_t at = UW2_TC_DS_SUP_NAMES + 2u * (size_t)k;

        if (k < 4u && image != NULL &&
            UW2_CL_DS_OFFSET + at + 2u <= image_size) {
            const unsigned ptr = (unsigned)image[UW2_CL_DS_OFFSET + at] |
                                 ((unsigned)image[UW2_CL_DS_OFFSET + at + 1] << 8);

            return cl_ds(image, image_size, (uint16_t)ptr, "?");
        }
        return NULL;
    }
    if (uw2_cit_good_name(image, image_size, id, buf, buf_n)) {
        return buf;
    }
    return NULL;
}

/* Form window with style 1 (`0:0x756C(col, y, w, style, h)`) + its field
 * (`0x906(col+2, y+0x30, 0x12, 0x90, 7)`). */
static int xf_window(uint8_t *canvas, const char *dir, unsigned col,
                     unsigned y, unsigned w, unsigned h)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;

    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, 1u, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)col;
    box.y = (uint16_t)y;
    box.w = (uint16_t)w;
    box.h = (uint16_t)h;
    return uw2_panel_draw(canvas, 640, 400, &tiles, &box);
}

/* Form window with its own style (for the journal — style 0: `0x1E083`
 * `0x756C(0x0F, 0x20, 0x2A, style 0, 0x140)`). */
static int city_window_style(uint8_t *canvas, const char *dir, unsigned col,
                             unsigned y, unsigned w, unsigned h,
                             unsigned style)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;

    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, style, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)col;
    box.y = (uint16_t)y;
    box.w = (uint16_t)w;
    box.h = (uint16_t)h;
    return uw2_panel_draw(canvas, 640, 400, &tiles, &box);
}

/* Cargo rows in the window field: name in column `name_col`, number `%4d` in
 * column `name_col + 0x0E`, y = `0x70 + 16 r`. */
static void xf_cargo_rows(uint8_t *canvas, const uint8_t *image,
                         size_t image_size, const uw2_tc_list *l,
                         int name_col, int right, const uw2_font *font)
{
    char buf[64];

    if (font == NULL || l == NULL) {
        return;
    }
    for (unsigned r = 0; r < l->rows && r < UW2_TC_ROWS; r++) {
        const uw2_tc_item *it = &l->item[r];
        const int y = (int)UW2_TC_ROW_Y0 + (int)UW2_TC_ROW_H * (int)r;
        const char *nm;

        if (it->id == UW2_TC_EMPTY) {
            continue;
        }
        nm = xf_item_name(image, image_size, it->id, buf, sizeof buf);
        if (nm == NULL) {
            continue;
        }
        si_text(font, canvas, name_col, right, y, "%s", 
                (const uw2_si_arg[1]){ UW2_SI_STR(nm) }, 1u);
        si_text(font, canvas, name_col + (int)UW2_TC_NUM_DX, right, y,
                cl_ds(image, image_size, UW2_TC_DS_FMT_NUM, "%4d"),
                (const uw2_si_arg[1]){ UW2_SI_INT((int)it->amount) }, 1u);
    }
}

/* "Transfer Cargo" (`0x1FCFE`): unload area window (440,64) 176 x 208 and,
 * if a ship is selected, the ship window (176,64) 176 x 208 (`0x1F6B9`).
 * `ship` — SHIP SLOT number, -1 — area only. */
static int city_cargo_draw(uint8_t *canvas, const char *dir,
                           const uint8_t *image, size_t image_size,
                           const uw2_tc_list *area, const uw2_tc_list *shipc,
                           const char *ship_name, const uw2_font *font,
                           const uw2_text_bank *msg)
{
    const int area_col = (int)UW2_TC_AREA_COL + (int)UW2_TC_FIELD_DX;
    const int ship_col = (int)UW2_TC_SHIP_COL + (int)UW2_TC_FIELD_DX;
    const int area_y = (int)UW2_TC_AREA_Y + (int)UW2_TC_FIELD_DY;
    const int ship_y = (int)UW2_TC_SHIP_Y + (int)UW2_TC_FIELD_DY;

    if (canvas == NULL || area == NULL) {
        return 0;
    }
    if (!xf_window(canvas, dir, UW2_TC_AREA_COL, UW2_TC_AREA_Y, UW2_TC_WIN_W,
                   UW2_TC_WIN_H)) {
        return 0;
    }
    xf_fill_cols(canvas, area_col, area_y, (int)UW2_TC_FIELD_W,
                 (int)UW2_TC_FIELD_H, (uint8_t)UW2_TC_FIELD_COLOR);
    if (font != NULL) {
        const char *t = (msg != NULL) ? uw2_text_at(msg, UW2_TC_DS_TITLE, 0)
                                      : NULL;

        si_text(font, canvas, (int)UW2_TC_AREA_COL + (int)UW2_TC_TITLE_DX,
                (int)UW2_TC_RIGHT_AREA, (int)UW2_TC_AREA_Y + (int)UW2_TC_TITLE_DY,
                (t != NULL) ? t : "\x1b" "C1Remaining Cargo\x1b" "C0", NULL, 0u);
    }
    xf_cargo_rows(canvas, image, image_size, area, area_col,
                  (int)UW2_TC_RIGHT_AREA, font);
    if (shipc == NULL) {
        return 1;
    }
    if (!xf_window(canvas, dir, UW2_TC_SHIP_COL, UW2_TC_SHIP_Y, UW2_TC_WIN_W,
                   UW2_TC_WIN_H)) {
        return 0;
    }
    xf_fill_cols(canvas, ship_col, ship_y, (int)UW2_TC_FIELD_W,
                 (int)UW2_TC_FIELD_H, (uint8_t)UW2_TC_FIELD_COLOR);
    if (font != NULL && ship_name != NULL) {
        /* ship name `DS:0xAE72` "C1%s C0" in column `32 − len/2`, y 80 */
        const size_t nl = strlen(ship_name);
        const int ncol = (int)UW2_TC_NAME_CENTER - (int)(nl / 2u);

        si_text(font, canvas, ncol, (int)UW2_TC_RIGHT_SHIP,
                (int)UW2_TC_SHIP_Y + (int)UW2_TC_TITLE_DY,
                cl_ds(image, image_size, UW2_TC_DS_FMT_NAME,
                      "\x1b" "C1%s\x1b" "C0"),
                (const uw2_si_arg[1]){ UW2_SI_STR(ship_name) }, 1u);
    }
    xf_cargo_rows(canvas, image, image_size, shipc, ship_col,
                  (int)UW2_TC_RIGHT_SHIP, font);
    return 1;
}

/* "Change Job Duty" (`0x1ED01` → `0x1EA6D` + `0x1EAB5`): window (144,96) 280 x 96
 * with three labels in column 20 (x 160), y 112/136/160, and holders in
 * column 39 (x 312). */
static int city_duty_draw(uint8_t *canvas, const char *dir,
                          const uint8_t *image, size_t image_size,
                          const uint8_t holders[UW2_JD_ROWS],
                          const char *const *names, const uw2_font *font)
{
    static const uint16_t lbl[UW2_JD_ROWS] = {
        UW2_JD_DS_LABELS, UW2_JD_DS_LABELS + UW2_JD_LABEL_STEP,
        UW2_JD_DS_LABELS + 2u * UW2_JD_LABEL_STEP
    };
    static const char *const fb[UW2_JD_ROWS] = {
        "\x1b" "C1First Mate      \x1b" "C0",
        "\x1b" "C1Bookkeeper      \x1b" "C0",
        "\x1b" "C1Chief Navigator \x1b" "C0"
    };

    if (canvas == NULL || holders == NULL) {
        return 0;
    }
    if (!xf_window(canvas, dir, UW2_JD_WIN_COL, UW2_JD_WIN_Y, UW2_JD_WIN_W,
                   UW2_JD_WIN_H)) {
        return 0;
    }
    if (font == NULL) {
        return 1;
    }
    for (unsigned r = 0; r < UW2_JD_ROWS; r++) {
        const int y = (int)UW2_JD_ROW_Y0 + (int)UW2_JD_ROW_DY * (int)r;
        const char *held = (names != NULL) ? names[r] : NULL;
        size_t len = 0;

        si_text(font, canvas, (int)UW2_JD_LABEL_COL, (int)UW2_JD_RIGHT, y,
                cl_ds(image, image_size, lbl[r], fb[r]), NULL, 0u);
        /* holder: name or spaces up to 12 columns (`DS:0xADCC`) */
        if (held != NULL) {
            len = strlen(held);
            si_text(font, canvas, (int)UW2_JD_HOLDER_COL, (int)UW2_JD_RIGHT, y,
                    "%s", (const uw2_si_arg[1]){ UW2_SI_STR(held) }, 1u);
        }
        for (size_t k = len; k < UW2_JD_PAD_COLS; k++) {
            si_text(font, canvas, (int)UW2_JD_HOLDER_COL +
                    (int)k, (int)UW2_JD_RIGHT, y,
                    cl_ds(image, image_size, UW2_JD_DS_SPACE, " "), NULL, 0u);
        }
    }
    return 1;
}

/* "Transfer Crew" (`0x1EF73` → `0x1ED60` + `0x1EDA0`): pool window (480,16)
 * 112 x 96, heading and number `%5d` at (496, 72). */
static int city_pool_draw(uint8_t *canvas, const char *dir,
                          const uint8_t *image, size_t image_size,
                          const uw2_tw_pool *p, const uw2_font *font)
{
    if (canvas == NULL || p == NULL) {
        return 0;
    }
    if (!xf_window(canvas, dir, UW2_TW_WIN_COL, UW2_TW_WIN_Y, UW2_TW_WIN_W,
                   UW2_TW_WIN_H)) {
        return 0;
    }
    if (font == NULL) {
        return 1;
    }
    /* `0x1ED76`: `DS:0xADD2` (background 7) + `DS:0xADD9` "C1Remaining Crew C0" */
    si_text(font, canvas, (int)UW2_TW_TITLE_COL, (int)UW2_TW_RIGHT,
            (int)UW2_TW_WIN_Y + (int)UW2_TC_TITLE_DY,
            cl_ds(image, image_size, UW2_TW_DS_OPAQUE, "\x1b" "C0\x1b" "B7"),
            NULL, 0u);
    si_text(font, canvas, (int)UW2_TW_TITLE_COL, (int)UW2_TW_RIGHT,
            (int)UW2_TW_WIN_Y + (int)UW2_TC_TITLE_DY,
            cl_ds(image, image_size, UW2_TW_DS_TITLE,
                  "\x1b" "C1Remaining Crew\x1b" "C0"), NULL, 0u);
    /* `0x1EDA0`: `[0x87F8] = 0x3E`, `[0x87FA] = 0x47`, cursor (62, 72) */
    si_text(font, canvas, (int)UW2_TW_TITLE_COL, (int)UW2_TW_RIGHT,
            (int)UW2_TW_COUNT_Y,
            cl_ds(image, image_size, UW2_TW_DS_OPAQUE, "\x1b" "C0\x1b" "B7"),
            NULL, 0u);
    si_text(font, canvas, (int)UW2_TW_TITLE_COL, (int)UW2_TW_RIGHT,
            (int)UW2_TW_COUNT_Y,
            cl_ds(image, image_size, UW2_TW_DS_COUNT, "%5d"),
            (const uw2_si_arg[1]){ UW2_SI_INT((int)p->count) }, 1u);
    return 1;
}

/* ------------------------------------------------------------------ */
/* "Hero Info" form (`0x21EE3` = image `0x1C8E3`): gold, fame,  */
/* friendship with six nations.                                             */
/* ------------------------------------------------------------------ */
static int city_hero_info_draw(uint8_t *canvas, const uint8_t *image,
                               size_t image_size, const uw2_hi_card *c,
                               const uw2_panel_tiles *tiles,
                               const uw2_font *font, const uw2_text_bank *msg,
                               const uw2_text_bank *menu)
{
    uw2_hi_layout lay;
    uw2_dlg_rect box;
    const char *tpl;
    unsigned i;

    if (canvas == NULL || c == NULL || tiles == NULL || !c->valid) {
        return 0;
    }
    uw2_hi_layout_get(UW2_HI_PANEL_COL, &lay);
    box.x = (uint16_t)UW2_HI_PANEL_COL;
    box.y = (uint16_t)UW2_HI_PANEL_Y;
    box.w = (uint16_t)UW2_HI_PANEL_W;
    box.h = (uint16_t)UW2_HI_PANEL_H;
    if (!uw2_panel_draw(canvas, 640, 400, tiles, &box)) {
        return 0;
    }
    if (font == NULL || msg == NULL) {
        return 1;
    }
    {
        const int col = lay.text_x / 8;
        const int coln = lay.nation_x / 8;
        const int right = (int)UW2_HI_PANEL_COL + (int)UW2_HI_PANEL_W - 2;

        /* 910 "Gold               Friendship" (color 1) */
        tpl = uw2_text_at(msg, UW2_HI_E_TITLE, 0);
        si_text(font, canvas, col, right, lay.title_y, tpl, NULL, 0u);
        /* 911 "Gold Coins  %5d" = gold % 10000 */
        tpl = uw2_text_at(msg, UW2_HI_E_COINS, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_INT((int)c->coins) };

            si_text(font, canvas, col, right, lay.coins_y, tpl, a, 1u);
        }
        /* 912 "Gold Ingots %5u" = gold / 10000 */
        tpl = uw2_text_at(msg, UW2_HI_E_INGOTS, 0);
        {
            const uw2_si_arg a[1] = { UW2_SI_INT((int)c->ingots) };

            si_text(font, canvas, col, right, lay.ingots_y, tpl, a, 1u);
        }
        /* 913 «Fame» */
        tpl = uw2_text_at(msg, UW2_HI_E_FAME, 0);
        si_text(font, canvas, col, right, lay.fame_title_y, tpl, NULL, 0u);
        /* three lines 914 "%-11s %5u": name from record 42 MENU.DAT and fame
         * word (`+2*i` of record `0x5942`) */
        tpl = uw2_text_at(msg, UW2_HI_E_FAMEROW, 0);
        for (i = 0; i < UW2_HI_FAME_N; i++) {
            const char *nm = (menu != NULL) ? uw2_text_at(menu, 42u, i) : NULL;
            const uw2_si_arg a[2] = { UW2_SI_STR((nm != NULL) ? nm : "?"),
                                      UW2_SI_INT((int)c->fame[i]) };

            si_text(font, canvas, col, right, lay.fame_row_y[i], tpl, a, 2u);
        }
        /* six nations 915 "%-12s" and the friendship line after them */
        tpl = uw2_text_at(msg, UW2_HI_E_NATION, 0);
        for (i = 0; i < UW2_HI_NATIONS; i++) {
            const char *nm = uw2_hi_nation(image, image_size, i);
            const uw2_si_arg a[1] = { UW2_SI_STR((nm != NULL) ? nm : "?") };
            char fbuf[16];
            int neg = 0;

            si_text(font, canvas, coln, right, lay.nation_y[i], tpl, a, 1u);
            (void)uw2_hi_friend_text(image, image_size, c->friendship[i], fbuf,
                                     sizeof fbuf, &neg);
            if (neg) {
                const char *c2 = uw2_text_at(msg, UW2_HI_E_COLOR2, 0);

                if (c2 != NULL) {
                    si_text(font, canvas, lay.friend_col[i], right,
                            lay.nation_y[i], c2, NULL, 0u);
                }
            }
            si_text(font, canvas, lay.friend_col[i], right, lay.nation_y[i],
                    "%s", (const uw2_si_arg[1]){ UW2_SI_STR(fbuf) }, 1u);
        }
    }
    return 1;
}

/* Declaration: definition below (city_open_form calls the card drawing). */
static int city_mate_info_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_mc_card *c,
                               const uw2_panel_tiles *tiles,
                               const uw2_font *font, const uw2_text_bank *msg);

/* "Rations" (Crew 5, `0x20C7B` → `0x20A45`): window (456,224) 176 × 96 with two
 * labels (Water/Food), short bars `0x91C0`, "%3d%%" and arrows
 * `DATA1.014` `0x390`/`0x410` in columns 64 and 75, y 240 + 32r. */
static int city_rations_draw(uint8_t *canvas, const char *dir,
                             const uint8_t *image, size_t image_size,
                             const uint8_t shares[2], const uw2_font *font)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;
    uw2_buf d14;
    uw2_archive arch;
    uw2_buf rec;
    uw2_err err = {{0}};
    char path[512];
    static const uint16_t lbl[UW2_RT_ROWS] = {
        UW2_RT_DS_LABELS, UW2_RT_DS_LABELS + UW2_RT_LABEL_STEP
    };
    static const char *const fb[UW2_RT_ROWS] = { "Water", "Food" };
    int have_rec = 0;

    if (canvas == NULL || shares == NULL) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, UW2_RT_WIN_STYLE, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)UW2_RT_WIN_COL;
    box.y = (uint16_t)UW2_RT_WIN_Y;
    box.w = (uint16_t)UW2_RT_WIN_W;
    box.h = (uint16_t)UW2_RT_WIN_H;
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    if (font != NULL) {
        /* `DS:0xAEE4` (C0 B7) before the labels — background 7 */
        si_text(font, canvas, (int)UW2_RT_TEXT_COL, (int)UW2_RT_RIGHT,
                (int)UW2_RT_LABEL_Y0,
                cl_ds(image, image_size, UW2_RT_DS_OPAQUE, "\x1b" "C0\x1b" "B7"),
                NULL, 0u);
        for (unsigned r = 0; r < UW2_RT_ROWS; r++) {
            const int y = (int)UW2_RT_LABEL_Y0 + (int)UW2_RT_ROW_DY * (int)r;

            si_text(font, canvas, (int)UW2_RT_TEXT_COL, (int)UW2_RT_RIGHT, y,
                    cl_ds(image, image_size, lbl[r], fb[r]), NULL, 0u);
            si_text(font, canvas, (int)UW2_RT_TEXT_COL + (int)UW2_RT_VALUE_DX,
                    (int)UW2_RT_RIGHT, y + (int)UW2_RT_VALUE_DY,
                    cl_ds(image, image_size, UW2_RT_DS_VALUE, "%3d%%"),
                    (const uw2_si_arg[1]){ UW2_SI_INT((int)shares[r]) }, 1u);
            uw2_mc_draw_short_bar(canvas, 640, 400,
                                  (int)UW2_RT_TEXT_COL + (int)UW2_RT_BAR_DX,
                                  y + (int)UW2_RT_BAR_DY, shares[r],
                                  UW2_MC_BAR_RED, UW2_MC_BAR_BLUE);
        }
    }
    /* arrows: 2 columns × 16 rows, four planes one byte each (`0x3D2`) */
    memset(&d14, 0, sizeof d14);
    memset(&arch, 0, sizeof arch);
    memset(&rec, 0, sizeof rec);
    (void)snprintf(path, sizeof path, "%s/DATA1.LZW", dir);
    if (uw2_read_file(path, &d14, &err) &&
        uw2_archive_open(d14.data, d14.size, &arch, &err) &&
        uw2_archive_extract(d14.data, d14.size, &arch, 14, &rec, &err)) {
        have_rec = 1;
    }
    for (unsigned r = 0; r < UW2_RT_ROWS; r++) {
        const int y = (int)UW2_RT_LABEL_Y0 + (int)UW2_RT_ROW_DY * (int)r;

        if (!have_rec) {
            break;
        }
        if (UW2_RT_ARROW_L_OFS + UW2_RT_ARROW_BYTES <= rec.size) {
            uw2_si_draw_planar4(canvas, 640, 400,
                                rec.data + UW2_RT_ARROW_L_OFS,
                                (int)(UW2_RT_TEXT_COL + UW2_RT_ARROW_L_DX) * 8, y,
                                UW2_RT_ARROW_W, UW2_RT_ARROW_H);
        }
        if (UW2_RT_ARROW_R_OFS + UW2_RT_ARROW_BYTES <= rec.size) {
            uw2_si_draw_planar4(canvas, 640, 400,
                                rec.data + UW2_RT_ARROW_R_OFS,
                                (int)(UW2_RT_TEXT_COL + UW2_RT_ARROW_R_DX) * 8, y,
                                UW2_RT_ARROW_W, UW2_RT_ARROW_H);
        }
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&d14);
    return 1;
}

/* "Rearrange" (Fleet 2, `0x20C76` → `0x206F5`): with one ship —
 * message 217 in window (160,128) 240 × 96 style 0; otherwise the new order panel
 * `0x20412(n)` (176,144) 192 × (n+2)·16 with numbers "%2d:" and the question window
 * (160,64) 240 × 72 with message 218. */
static int city_rearrange_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_rg_state *st, const uw2_font *font,
                               const uw2_text_bank *msg)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;

    if (canvas == NULL || st == NULL) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (st->mode == UW2_RG_MODE_ONE) {
        if (!cl_load_tiles(dir, UW2_RG_ONE_STYLE, &tiles)) {
            return 0;
        }
        box.x = (uint16_t)UW2_RG_ONE_COL;
        box.y = (uint16_t)UW2_RG_ONE_Y;
        box.w = (uint16_t)UW2_RG_ONE_W;
        box.h = (uint16_t)UW2_RG_ONE_H;
        if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
            return 0;
        }
        if (font != NULL) {
            const char *t = (msg != NULL)
                                ? uw2_text_at(msg, UW2_RG_E_ONE_SHIP, 0)
                                : NULL;

            si_text(font, canvas, (int)UW2_RG_ONE_COL + 2,
                    (int)UW2_RG_ONE_COL + (int)UW2_RG_ONE_W - 3,
                    (int)UW2_RG_ONE_Y + 16,
                    (t != NULL) ? t : "We only have one ship.", NULL, 0u);
        }
        return 1;
    }
    if (st->mode != UW2_RG_MODE_ORDER) {
        return 1;                       /* ships 0 — the form exits immediately */
    }
    if (!cl_load_tiles(dir, UW2_RG_PANEL_STYLE, &tiles)) {
        return 0;
    }
    /* new order panel `0x20412(n)` */
    box.x = (uint16_t)UW2_RG_PANEL_COL;
    box.y = (uint16_t)UW2_RG_PANEL_Y;
    box.w = (uint16_t)UW2_RG_PANEL_W;
    box.h = (uint16_t)((st->rows + UW2_RG_PANEL_H_ADD) * UW2_RG_PANEL_ROW_H);
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    if (font != NULL) {
        for (unsigned i = 0; i < st->rows; i++) {
            const int y = (int)UW2_RG_NUM_Y0 + (int)UW2_RG_PANEL_ROW_H * (int)i;

            si_text(font, canvas, (int)UW2_RG_NUM_COL, (int)UW2_RG_RIGHT, y,
                    cl_ds(image, image_size, UW2_RG_DS_NUMBER, "%2d:"),
                    (const uw2_si_arg[1]){ UW2_SI_INT((int)i) }, 1u);
            /* `0x20463`: rows are still empty — `DS:0xAED3` (spaces) */
            si_text(font, canvas, (int)(UW2_RG_NUM_COL + UW2_RG_NAME_DX),
                    (int)UW2_RG_RIGHT, y,
                    cl_ds(image, image_size, UW2_RG_DS_BLANK, "          "),
                    NULL, 0u);
        }
    }
    /* question window `0x756C(0x14, 0x40, 0x1E, 0, 0x48)` + message 218 */
    box.x = (uint16_t)UW2_RG_ASK_COL;
    box.y = (uint16_t)UW2_RG_ASK_Y;
    box.w = (uint16_t)UW2_RG_ASK_W;
    box.h = (uint16_t)UW2_RG_ASK_H;
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    if (font != NULL) {
        const char *t = (msg != NULL)
                            ? uw2_text_at(msg, UW2_RG_E_QUESTION, 0)
                            : NULL;

        si_text(font, canvas, (int)UW2_RG_ASK_COL + 2,
                (int)UW2_RG_ASK_COL + (int)UW2_RG_ASK_W - 3,
                (int)UW2_RG_ASK_TEXT_Y,
                (t != NULL) ? t : "Which ship will be the ship #%d?",
                (const uw2_si_arg[1]){ UW2_SI_INT(0) }, 1u);
    }
    return 1;
}

/* "Cargo Info" (Fleet 4, `0x1CAB4`): window (120,32) 200 × 144 style 0, instance
 * name (884) at (192, 40) and commodity rows (917 "%-14s %5d") in column
 * 17 (x 136) with y 80 step 16. With no commodities the card is NOT drawn. */
static int city_cargo_info_draw(uint8_t *canvas, const char *dir,
                                const uint8_t *image, size_t image_size,
                                const uw2_ci_card *c, const uw2_font *font,
                                const uw2_text_bank *msg)
{
    uw2_panel_tiles tiles;
    uw2_dlg_rect box;
    char buf[64];

    if (canvas == NULL || c == NULL || !c->valid) {
        return 0;
    }
    if (!c->has_goods) {
        return 1;                        /* `0x1CAE8`: no card at all */
    }
    memset(&tiles, 0, sizeof tiles);
    if (!cl_load_tiles(dir, UW2_CI_WIN_STYLE, &tiles)) {
        return 0;
    }
    box.x = (uint16_t)UW2_CI_WIN_COL;
    box.y = (uint16_t)UW2_CI_WIN_Y;
    box.w = (uint16_t)UW2_CI_WIN_W;
    box.h = (uint16_t)UW2_CI_WIN_H;
    if (!uw2_panel_draw(canvas, 640, 400, &tiles, &box)) {
        return 0;
    }
    if (font == NULL) {
        return 1;
    }
    {
        const int right = (int)UW2_CI_WIN_COL + (int)UW2_CI_WIN_W - 3;
        const char *t = (msg != NULL) ? uw2_text_at(msg, UW2_CI_E_NAME, 0)
                                      : NULL;

        si_text(font, canvas, (int)UW2_CI_NAME_COL, right, (int)UW2_CI_NAME_Y,
                (t != NULL) ? t : "\x1b" "C1%s\x1b" "C0",
                (const uw2_si_arg[1]){ UW2_SI_STR(c->name) }, 1u);
        t = (msg != NULL) ? uw2_text_at(msg, UW2_CI_E_ROW, 0) : NULL;
        for (unsigned r = 0; r < c->rows; r++) {
            const int y = (int)UW2_CI_ROW_Y0 + (int)UW2_CI_ROW_DY * (int)r;
            const int have = uw2_cit_good_name(image, image_size, c->good[r],
                                               buf, sizeof buf);
            const uw2_si_arg a[2] = { UW2_SI_STR(have ? buf : "?"),
                                      UW2_SI_INT((int)c->qty[r]) };

            si_text(font, canvas, (int)UW2_CI_ROW_COL, right, y,
                    (t != NULL) ? t : "%-14s %5d", a, 2u);
        }
    }
    return 1;
}

/* List row whose ship to show in "Transfer Cargo" (`--transfer-cargo N`);
 * -1 — unload area only (as in the game BEFORE selecting a ship). */
static int xfer_ship_row = -1;

/* Common body of the four forms that reuse the ship list:
 *   which 7 — Transfer Cargo (Fleet 6, `0x1FCFE`), `ship_row` — the row
 *             of the list whose ship to show (-1 — unload area only);
 *   which 8 — Change Captain (Crew 0, `0x1EA0D`): list only (the form
 *             draws the ships and asks for a sailor — `0x1EA0D`);
 *   which 9 — Change Job Duty (Crew 1, `0x1ED01`): list + window (144,96);
 *   which 10 — Transfer Crew (Crew 2, `0x1EF73`): list + pool window.
 * Returns 1 if drawn. */
static int city_xfer_form(int which, uint8_t *canvas, const char *dir,
                          const uint8_t *image, size_t image_size,
                          const uw2_save *save, unsigned slot,
                          const uw2_font *font, const uw2_text_bank *msg,
                          int ship_row)
{
    uw2_cl_list cl;
    unsigned hero = 0;

    if (canvas == NULL || save == NULL) {
        return 0;
    }
    memset(&cl, 0, sizeof cl);
    (void)uw2_save_protagonist(save, slot, &hero);
    if (!uw2_cl_read(save, slot, hero, image, image_size, &cl)) {
        return 0;
    }
    (void)city_crew_list_draw(canvas, dir, image, image_size, &cl, font, msg);
    if (which == 7) {
        uw2_tc_list area;
        uw2_tc_list shipc;
        const uw2_cl_row *row = NULL;
        const uint8_t *b = save->data + UW2_SAVE_HEADER +
                           (size_t)slot * UW2_SAVE_SLOT_SIZE;

        uw2_tc_area_clear(&area);
        memset(&shipc, 0, sizeof shipc);
        if (ship_row >= 0 && (unsigned)ship_row < cl.rows) {
            row = &cl.row[ship_row];
            if (!uw2_tc_ship_read(save, slot, row->slot, &shipc)) {
                row = NULL;
            }
        }
        (void)city_cargo_draw(canvas, dir, image, image_size, &area,
                              (row != NULL) ? &shipc : NULL,
                              (row != NULL) ? row->name : NULL, font, msg);
        printf("xfer cargo: list=%u area=%u ship=%u leave=%u\n", cl.rows,
               area.rows, (row != NULL) ? row->slot : 99u,
               uw2_tc_leave_msg(&area));
        if (row != NULL) {
            const uint8_t *prov = b + UW2_SAVE_OFS_PROVISIONS +
                                  (size_t)row->slot * UW2_SAVE_PROVISION_SIZE;

            for (unsigned k = 0; k < shipc.rows; k++) {
                printf("cargo item: %u|%u|%u\n", k, shipc.item[k].id,
                       shipc.item[k].amount);
            }
            printf("cargo load: %u|%u\n",
                   uw2_tc_load_5b05(save, slot, row->slot, image, image_size),
                   (unsigned)prov[UW2_TC_PROV_LOAD] |
                       ((unsigned)prov[UW2_TC_PROV_LOAD + 1u] << 8));
        }
        fflush(stdout);
        return 1;
    }
    if (which == 8) {
        uint8_t mates[UW2_XF_MATES_MAX];

        memset(mates, 0, sizeof mates);
        {
            const unsigned n = uw2_xf_mates(save, slot, hero, 1, mates);

            printf("xfer captain: list=%u mates=%u can_leave=%d\n", cl.rows, n,
                   uw2_cc_can_leave(save, slot, hero));
            printf("xfer mates:");
            for (unsigned k = 0; k < n; k++) {
                printf(" %u", mates[k]);
            }
            printf("\n");
        }
        fflush(stdout);
        return 1;
    }
    if (which == 9) {
        uint8_t holders[UW2_JD_ROWS];
        uint8_t mates[UW2_XF_MATES_MAX];
        const char *names[UW2_JD_ROWS] = { NULL, NULL, NULL };
        char buf[3][16];
        const uint8_t *b = save->data + UW2_SAVE_HEADER +
                           (size_t)slot * UW2_SAVE_SLOT_SIZE;

        memset(holders, 0xFF, sizeof holders);
        uw2_jd_holders(save, slot, holders);
        for (unsigned k = 0; k < UW2_JD_ROWS; k++) {
            if (holders[k] == UW2_TC_EMPTY || holders[k] >= UW2_SAVE_SAILORS) {
                continue;
            }
            {
                const uint8_t *sl = b + UW2_SAVE_OFS_SAILORS +
                                    (size_t)holders[k] * UW2_SAVE_SAILOR_SIZE;
                size_t i = 0;

                for (; i + 1u < 9u && sl[i] != 0u; i++) {
                    buf[k][i] = (char)sl[i];
                }
                buf[k][i] = '\0';
                names[k] = buf[k];
            }
        }
        (void)city_duty_draw(canvas, dir, image, image_size, holders, names,
                             font);
        printf("xfer duty: list=%u mates=%u holders=%u|%u|%u names=%s|%s|%s\n",
               cl.rows, uw2_xf_mates(save, slot, hero, 0, mates), holders[0],
               holders[1], holders[2], (names[0] != NULL) ? names[0] : "",
               (names[1] != NULL) ? names[1] : "",
               (names[2] != NULL) ? names[2] : "");
        {
            int r[UW2_JD_ROWS + 1][4];
            const unsigned n = uw2_jd_hitboxes(r);

            for (unsigned k = 0; k < n; k++) {
                printf("duty rect: %u|%d|%d|%d|%d\n", k, r[k][0], r[k][1],
                       r[k][2], r[k][3]);
            }
        }
        fflush(stdout);
        return 1;
    }
    if (which == 10) {
        uw2_tw_pool pool;
        unsigned ship = (cl.rows > 0u) ? cl.row[0].slot : 0u;

        uw2_tw_pool_clear(&pool);
        (void)city_pool_draw(canvas, dir, image, image_size, &pool, font);
        printf("xfer pool: list=%u count=%u health=%u max=%u leave=%u\n",
               cl.rows, pool.count, pool.health,
               (cl.rows > 0u) ? uw2_tw_max(save, slot, ship, &pool) : 0u,
               uw2_tw_leave_msg(&pool));
        fflush(stdout);
        return 1;
    }
    return 0;
}

/* --- COMMON LIST interaction (`0x1541A`) -----------------------------------
 * The state (window cursor `[0xA568]` + first visible row v4) lives between
 * drawing calls, like the game's near data. The `--list-keys` key drives a
 * key sequence in script mode, the SDL window — by keystrokes.
 * Number entry (`0x5742`) is state too: digit buffer and cancel flag. */
static uw2_lst_sel city_lsel = { 0u, 0u };
static unsigned city_lsel_keys[16];
static unsigned city_lsel_nkeys;
static int city_lsel_diag;
static int city_lsel_has_num;
static unsigned long city_lsel_num;
static int city_lsel_num_cancel;
static unsigned city_journal_page;   /* --journal [N] / interaction: page */
static int city_journal_diag;        /* --journal-diag: print the contents */
static unsigned city_journal_sel;    /* [0xA568] — selected page button */

/* --- list mouse (session 19) -----------------------------------------------
 * The live type table `DS:0x122C` — window dragging (`0x14EC3`)
 * and scrolling modify it, so the window of the next opening of the same type stays where
 * it was left. Grab state (window by its title bar, scrollbar thumb) lives
 * between SDL events, like the game's near data. */
static uw2_lst_live city_lst_live;
static int city_lst_live_ready;
static int city_drag_on;             /* drag the window by its title bar (`0x14EC3`) */
static uw2_lst_drag city_drag_off;   /* grab offset (`14F3B`) */
static int city_drag_col;            /* candidate: window column */
static int city_drag_y;              /* candidate: window y */
static int city_thumb_on;            /* drag the thumb (`0x151A8`) */
static int city_thumb_grab;          /* `si` — thumb grab gap */
static uw2_lst_geom city_drag_geom;  /* type geometry at grab time */
static const char *city_list_outline;/* --list-outline "col,y": outline 0x14E7A */
static unsigned city_disc_rec;       /* --discovery N: COLONY.DAT record       */
static int city_disc_diag;           /* --discovery-diag: print the parse       */
static int city_chart_mapoff = -1;   /* --chart-mapoff N: map shift [0x8D7]   */
static const char *city_chart_seen;  /* --chart-seen "r,c;…": revealed cells  */
static const char *city_chart_at;    /* --chart-at "fx,fy": fleet coordinates   */
static const char *city_chart_cell_arg; /* --chart-cell "r,c": picker cell
                                         * of the 90×45 screen grid (`0xA568`)       */
static int city_chart_pick_active;   /* Chart picker open (state exists)  */
static int city_chart_pick_cell;     /* cursor-picker cell `0xA568`       */
static int city_chart_pick_fixed;    /* accepted cell (`0x1D810: [bp-0xC]`)   */
static int city_chart_pick_valid;    /* `[0xA558]` — cell taken by mouse         */
static int city_portmap_qx = -1;     /* --portmap-at "qx,qy": map quadrant   */
static int city_portmap_qy = -1;
static const char *city_ui_script;   /* --ui-script "click X,Y;…": window events */
static const char *city_ui_idx;      /* --ui-idx PATH: frame indices (256 000 B) */
static int city_item_num = -1;       /* --item-card N: item number (card) */
static int city_item_do = -1;        /* --item-do 0|1: menu branch (Equip/Use)   */
static int city_item_cursor;         /* Equip/Use menu cursor (0/1)             */
static int city_item_diag;           /* --item-diag: print the parse             */
static unsigned city_item_msg;       /* message shown in form 23        */
static int city_item_is_clock;       /* 1 — form 23 shows the clock, not a message     */
static char city_item_clock[24];     /* clock line `%2u:%02u %s`              */
static const char *city_ui_dac;      /* --ui-dac PATH: screen DAC (48 B) */

/* --- BUILDINGS (`0x1B330` → handlers `DS:0xA9F8`, form 30) --------------- */
static int city_bld_want = -1;       /* --building N: enter building immediately     */
static int city_bld_diag;            /* --building-diag: print the parse        */
static int city_bld_form;            /* greeting+menu open (form 30)    */
static unsigned city_bld_num;        /* building number 0..11                     */
static uw2_bld_state city_bld_st;
static char city_bld_first[10];      /* hero name (from the slot sailor record)    */
static char city_bld_last[10];       /* hero surname                          */
static char city_bld_title[10];      /* title `DS:0xC710 + 9·rank`              */
static char city_bld_text[512];      /* greeting text                      */
static uw2_portmenu city_bld_menu;   /* main menu (MENU.DAT record)         */
static int city_bld_cursor;          /* menu cursor                            */
static unsigned city_bld_mask;       /* unavailable items (`DS:0xA554`)        */
static uw2_ba_state city_bld_ba;     /* item/entry action (`uw2_bldact`)    */
static uw2_ba_ctx city_bld_ba_ctx;   /* slot+texts+PRNG for actions           */
static int city_bld_phase;           /* 0 — entry message, 1 — greeting+menu */
static int city_bld_item_want = -1;  /* --building-item K: select item K      */
static int city_bld_run;             /* --building-run: run the steps to the end     */
static int city_bld_amount_set;      /* --building-amount N given                */
static unsigned long city_bld_amount;/* value for numeric input            */
static unsigned long city_bld_num_val;  /* number being typed in the building             */
static unsigned city_bld_num_len;       /* how many digits typed                  */
static int city_bld_entry;            /* entry check outcome (0/1/2)            */
static int city_bld_yn_choice;        /* 0 — YES, 1 — NO on a YES/NO question       */
static int city_bld_yn_auto = -1;     /* --building-yes/--building-no (run)   */
static int city_bld_choice_cursor;    /* submenu cursor (Guild: 6 nations)         */
static unsigned city_bld_choice_seen;  /* choice_epoch of the last menu shown */
static int city_bld_choice_auto = -1; /* --building-choice N (auto-run)        */
static int city_bld_list_auto = -1;   /* --building-list N (auto-run of the list)   */
static int city_bld_list_auto_used;   /* list choice already made in the run    */
static uw2_buf city_market_buf;       /* [D] record 15 DATA1.LZW: markets          */
static int city_market_loaded;        /* load attempt made                */

/* Window pixels → frame pixels 640x400 (the window is the frame stretched to its
 * size). The game gets mouse coordinates from INT 33h function 3 (`0x4CCE`) — exactly
 * its screen pixels, so list dragging and clicks are computed from them. */
static void city_mouse_canvas(SDL_Window *window, float wx, float wy, int *cx,
                              int *cy)
{
    int ww = 640;
    int wh = 400;

    if (window != NULL) {
        (void)SDL_GetWindowSize(window, &ww, &wh);
    }
    if (cx != NULL) {
        *cx = (ww > 0) ? (int)(wx * 640.0f / (float)ww) : (int)wx;
    }
    if (cy != NULL) {
        *cy = (wh > 0) ? (int)(wy * 400.0f / (float)wh) : (int)wy;
    }
}
/* number entry `0x5742` in the Wages form (`0x20AC9`) */
static int city_num_active;          /* wage entry in progress */
static unsigned long city_num_val;   /* number typed */
static unsigned city_num_len;        /* how many digits typed */

/* --- WINDOW EVENT SCRIPT (`--ui-script`, session 20) ----------------------
 * The gates need the same path as the live mouse: events go through THE SAME
 * `while (running)` loop as `SDL_PollEvent`, only they come from a string, and there is
 * no window (SDL is not initialized). So the check catches exactly the bugs
 * the player sees — "clicking the side menu closes the form" and "palette
 * after the form" — rather than a retelling of the logic in Python.
 *
 * Grammar (tokens separated by `;`, whitespace free):
 *   click X,Y   LMB press and release at the same point (`--ui-script`)
 *   down X,Y    LMB press only        up X,Y   release only
 *   move X,Y    mouse move             key NAME  left/right/up/down/enter/esc
 *   wait        empty loop pass (redraw and let the townspeople take a step)
 * Coordinates are in 640x400 FRAME PIXELS (there is no window, `city_mouse_canvas`
 * returns them as is). `--ui-idx PATH` writes 256 000 B of palette INDICES
 * (not RGB) — that is how the gate compares frame colors, not shades. */
typedef struct {
    const char *p;        /* where we are in the script string */
    int         pend;     /* 1 — deferred release of a `click` pair */
    int         pend_x;
    int         pend_y;
} city_ui_run;

/* Parse `X,Y`; returns 1 on success. */
static int city_ui_xy(city_ui_run *s, int *x, int *y)
{
    const char *p = s->p;
    int vx = 0;
    int vy = 0;
    int seen = 0;
    int neg = 0;

    while (*p == ' ' || *p == '\t') {
        p++;
    }
    for (int k = 0; k < 2; k++) {
        int value = 0;

        neg = 0;
        if (*p == '-') {
            neg = 1;
            p++;
        }
        seen = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            p++;
            seen = 1;
        }
        if (!seen) {
            return 0;
        }
        if (k == 0) {
            vx = neg ? -value : value;
            if (*p != ',') {
                return 0;
            }
            p++;
        } else {
            vy = neg ? -value : value;
        }
    }
    s->p = p;
    *x = vx;
    *y = vy;
    return 1;
}

/* Next script event: 1 — filled, 0 — end, -1 — empty pass. */
static int city_ui_next(city_ui_run *s, SDL_Event *ev)
{
    memset(ev, 0, sizeof *ev);
    if (s->pend != 0) {
        s->pend = 0;
        ev->type = SDL_EVENT_MOUSE_BUTTON_UP;
        ev->button.button = SDL_BUTTON_LEFT;
        ev->button.clicks = 1;
        ev->button.x = (float)s->pend_x;
        ev->button.y = (float)s->pend_y;
        return 1;
    }
    for (;;) {
        char word[16];
        size_t n = 0;

        while (*s->p == ' ' || *s->p == '\t' || *s->p == ';') {
            s->p++;
        }
        if (*s->p == '\0') {
            return 0;
        }
        while (*s->p != '\0' && *s->p != ' ' && *s->p != '\t' && *s->p != ';' &&
               n + 1u < sizeof word) {
            word[n++] = *s->p++;
        }
        word[n] = '\0';
        if (strcmp(word, "wait") == 0) {
            return -1;
        }
        if (strcmp(word, "pass") == 0) {
            return -2;               /* townspeople tick `0x20D51` */
        }
        if (strcmp(word, "click") == 0 || strcmp(word, "down") == 0 ||
            strcmp(word, "up") == 0 || strcmp(word, "move") == 0) {
            int x = 0;
            int y = 0;

            if (!city_ui_xy(s, &x, &y)) {
                fprintf(stderr, "port: --ui-script: expected X,Y after «%s»\n", word);
                s->p += strlen(s->p);
                return 0;
            }
            if (strcmp(word, "move") == 0) {
                ev->type = SDL_EVENT_MOUSE_MOTION;
                ev->motion.x = (float)x;
                ev->motion.y = (float)y;
            } else {
                ev->type = (strcmp(word, "up") == 0)
                               ? SDL_EVENT_MOUSE_BUTTON_UP
                               : SDL_EVENT_MOUSE_BUTTON_DOWN;
                ev->button.button = SDL_BUTTON_LEFT;
                ev->button.clicks = 1;
                ev->button.x = (float)x;
                ev->button.y = (float)y;
            }
            if (strcmp(word, "click") == 0) {
                s->pend = 1;
                s->pend_x = x;
                s->pend_y = y;
            }
            printf("port: script — %s %d,%d\n", word, x, y);
            fflush(stdout);
            return 1;
        }
        if (strcmp(word, "key") == 0) {
            char name[16];
            size_t m = 0;
            SDL_Keycode kc = SDLK_UNKNOWN;

            while (*s->p == ' ' || *s->p == '\t') {
                s->p++;
            }
            while (*s->p != '\0' && *s->p != ' ' && *s->p != '\t' &&
                   *s->p != ';' && m + 1u < sizeof name) {
                name[m++] = *s->p++;
            }
            name[m] = '\0';
            if (strcmp(name, "left") == 0) kc = SDLK_LEFT;
            else if (strcmp(name, "right") == 0) kc = SDLK_RIGHT;
            else if (strcmp(name, "up") == 0) kc = SDLK_UP;
            else if (strcmp(name, "down") == 0) kc = SDLK_DOWN;
            else if (strcmp(name, "enter") == 0) kc = SDLK_RETURN;
            else if (strcmp(name, "esc") == 0) kc = SDLK_ESCAPE;
            else if (strcmp(name, "backspace") == 0) kc = SDLK_BACKSPACE;
            else if (name[0] >= '0' && name[0] <= '9' && name[1] == '\0')
                kc = (SDL_Keycode)((unsigned)SDLK_0 +
                                   (unsigned)(name[0] - '0'));
            if (kc == SDLK_UNKNOWN) {
                fprintf(stderr, "port: --ui-script: no key «%s»\n", name);
                continue;
            }
            ev->type = SDL_EVENT_KEY_DOWN;
            ev->key.key = kc;
            printf("port: script — key %s\n", name);
            fflush(stdout);
            return 1;
        }
        if (strcmp(word, "text") == 0) {
            static char tbuf[64];
            size_t k = 0u;

            while (*s->p == ' ' || *s->p == '\t') {
                s->p++;
            }
            while (*s->p != '\0' && *s->p != ';' &&
                   k + 1u < sizeof tbuf) {
                tbuf[k++] = *s->p++;
            }
            while (k > 0u && (tbuf[k - 1u] == ' ' ||
                              tbuf[k - 1u] == '\t')) {
                k--;
            }
            tbuf[k] = '\0';
            ev->type = SDL_EVENT_TEXT_INPUT;
            ev->text.text = tbuf;
            printf("port: script — text %s\n", tbuf);
            fflush(stdout);
            return 1;
        }
        fprintf(stderr, "port: --ui-script: unknown word «%s»\n", word);
    }
}

/* DAC (16 x 3 values 0..60) — "which palette is on screen": the gate
 * compares it against the city table (`DS:0xA892 + 0x30*n`) or "Info" (0xAB6E). */
static int city_write_dac(const char *path, const uint8_t dac[][3])
{
    uint8_t raw[UW2_PALETTE_BYTES];
    FILE *f = NULL;

    for (unsigned k = 0; k < UW2_PALETTE_COLORS; k++) {
        raw[k * 3u] = dac[k][0];
        raw[k * 3u + 1u] = dac[k][1];
        raw[k * 3u + 2u] = dac[k][2];
    }
    f = fopen(path, "wb");
    if (f == NULL || fwrite(raw, 1, sizeof raw, f) != sizeof raw) {
        fprintf(stderr, "port: DAC not written: %s\n", path);
        if (f != NULL) {
            fclose(f);
        }
        return 0;
    }
    fclose(f);
    printf("port: screen DAC — %s (%u B)\n", path, (unsigned)sizeof raw);
    fflush(stdout);
    return 1;
}

/* Raw frame INDICES (640x400 bytes) — for pixel comparisons in gates. */
static int city_write_indices(const char *path, const uint8_t *canvas)
{
    FILE *f = fopen(path, "wb");

    if (f == NULL) {
        fprintf(stderr, "port: cannot write frame indices: %s\n", path);
        return 0;
    }
    if (fwrite(canvas, 1, (size_t)640 * 400, f) != (size_t)640 * 400) {
        fclose(f);
        fprintf(stderr, "port: frame indices not fully written\n");
        return 0;
    }
    fclose(f);
    printf("port: frame indices — %s (640x400 B)\n", path);
    fflush(stdout);
    return 1;
}
static unsigned city_num_cur;        /* current wage (lower bound) */
static unsigned city_num_who;        /* sailor whose wage we are changing */

/* Take the type table from the image on first access (initial state
 * of the game's near data). */
static void city_lst_live_get(const uint8_t *image, size_t image_size)
{
    if (city_lst_live_ready == 0) {
        uw2_lst_live_init(&city_lst_live, image, image_size);
        city_lst_live_ready = 1;
    }
}

/* List key codes by name (for `--list-keys`). */
static unsigned city_lst_key_by_name(const char *s)
{
    if (strcmp(s, "up") == 0) return UW2_LST_KEY_UP;
    if (strcmp(s, "up8") == 0) return UW2_LST_KEY_UP_NUM;
    if (strcmp(s, "down") == 0) return UW2_LST_KEY_DOWN;
    if (strcmp(s, "down2") == 0) return UW2_LST_KEY_DOWN_NUM;
    if (strcmp(s, "left") == 0) return UW2_LST_KEY_LEFT;
    if (strcmp(s, "left4") == 0) return UW2_LST_KEY_LEFT_NUM;
    if (strcmp(s, "right") == 0) return UW2_LST_KEY_RIGHT;
    if (strcmp(s, "right6") == 0) return UW2_LST_KEY_RIGHT_NUM;
    if (strcmp(s, "enter") == 0) return UW2_LST_KEY_ENTER;
    if (strcmp(s, "esc") == 0) return UW2_LST_KEY_ESC;
    if (strcmp(s, "esc0") == 0) return UW2_LST_KEY_ESC0;
    if (strcmp(s, "x") == 0) return 0x20u;          /* other key */
    return 0u;
}

/* Read an integer from a string like "a,b,c;d,e" (`--list-drag`/`-click`/
 * `-thumb` keys): numbers separated by commas, groups by `;`. Returns 1 if a number
 * was read (`*out`), 0 — the string ended. `*pp` advances past the number, into
 * `*sep` — the character after it (`,` `;` or `\0`). */
static int city_arg_num(const char **pp, int *out, char *sep)
{
    const char *p = *pp;
    char *end = NULL;
    long v;

    while (*p == ',' || *p == ';' || *p == ' ') {
        p++;
    }
    if (*p == '\0') {
        *pp = p;
        if (sep != NULL) {
            *sep = '\0';
        }
        return 0;
    }
    v = strtol(p, &end, 0);
    if (end == p) {
        *pp = p + 1;
        if (sep != NULL) {
            *sep = *p;
        }
        return 0;
    }
    *pp = end;
    if (out != NULL) {
        *out = (int)v;
    }
    if (sep != NULL) {
        *sep = *end;
    }
    return 1;
}

/* Run the `--list-keys` keys over a list of type `type` with `count` entries.
 * Prints each keystroke step. Returns UW2_LST_STEP_* of the last step
 * (empty list — UW2_LST_STEP_NONE); `*index` — the selected index on SELECT. */
static unsigned city_list_keys_run(unsigned type, unsigned count,
                                   const uint8_t *image, size_t image_size,
                                   uw2_lst_sel *sel, unsigned *index)
{
    uw2_lst_geom g;
    unsigned last = UW2_LST_STEP_NONE;

    *index = 0;
    city_lst_live_get(image, image_size);
    if (!uw2_lst_live_geom(&city_lst_live, type, count, &g)) {
        return UW2_LST_STEP_NONE;
    }
    for (unsigned k = 0; k < city_lsel_nkeys; k++) {
        unsigned idx = 0;
        const unsigned step = uw2_lst_step(city_lsel_keys[k], &g, count, sel,
                                           &idx);

        printf("list key %u: key=0x%X step=%u cursor=%u v4=%u index=%u\n", k,
               city_lsel_keys[k], step, sel->cursor, sel->scroll, idx);
        if (step == UW2_LST_STEP_SELECT) {
            *index = idx;
        }
        last = step;
    }
    return last;
}

/* Load unpacked record 14 of `DATA1.LZW` — list frame tiles
 * (in the game it is held in buffer `[0xE0A]`). Returns 1 on success. */
static int city_list_record_load(const char *dir, uw2_buf *rec)
{
    uw2_buf dfile;
    uw2_archive arch;
    uw2_err err = {{0}};
    int ok = 0;

    memset(&dfile, 0, sizeof dfile);
    memset(&arch, 0, sizeof arch);
    memset(rec, 0, sizeof *rec);
    if (dir == NULL) {
        return 0;
    }
    {
        char p2[512];

        (void)snprintf(p2, sizeof p2, "%s/DATA1.LZW", dir);
        if (uw2_read_file(p2, &dfile, &err) &&
            uw2_archive_open(dfile.data, dfile.size, &arch, &err) &&
            uw2_archive_extract(dfile.data, dfile.size, &arch,
                                (int)UW2_LST_RECORD, rec, &err)) {
            ok = 1;
        }
    }
    uw2_buf_free(&dfile);
    return ok;
}

/* File `COLONY.DAT` (100 records of 0x125 B each) — discovery names for list
 * type 18 (`0x2DFF:0x6D70`). Returns 1 on success. */
static int city_list_colony_load(const char *dir, uw2_buf *buf)
{
    char p2[512];
    uw2_err err = {{0}};

    memset(buf, 0, sizeof *buf);
    if (dir == NULL) {
        return 0;
    }
    (void)snprintf(p2, sizeof p2, "%s/COLONY.DAT", dir);
    return uw2_read_file(p2, buf, &err);
}

/* File from the game directory (`--city-dir`): ITEM.MES and others that the game reads
 * by name (`0xFC4:0x5E4E`, `DS:0xB9A` = "C:ITEM.MES"). */
static int city_read_dir_file(const char *dir, const char *name, uw2_buf *buf)
{
    char p2[512];
    uw2_err err = {{0}};

    memset(buf, 0, sizeof *buf);
    if (dir == NULL || name == NULL) {
        return 0;
    }
    (void)snprintf(p2, sizeof p2, "%s/%s", dir, name);
    return uw2_read_file(p2, buf, &err);
}

/* COMMON LIST (`0x15544(type, count)`): white field `0x906(v0, v1, v2+4,
 * 16·v3 + 0x28, 7)`, HEADER (`0x14E29`: `MENU.DAT` 47, item = type,
 * black on white in column `v0 + (c2−width+2)/2`, y = v1+4), FRAME with
 * tiles from record 14 of `DATA1.LZW` (`0x1496C`, `uw2_lst_frame_draw`), scroll
 * bar (`0x14805`), HIGHLIGHT of the cursor row (`0x13104`: inversion of the
 * hit rectangle) and rows `0x148B6` — cursor `0x44CE(v0+1,
 * v1+0x20+16i)`, type drawer text + padding with spaces to `v2` columns.
 * `sel` — interaction state (window cursor and first visible row v4);
 * when NULL, `first_row` and cursor 0 are taken. `diag` — print the parse. */
static int city_list_draw(uint8_t *canvas, const char *dir,
                          const uint8_t *image, size_t image_size,
                          unsigned type, unsigned count,
                          const uint8_t *records, const uw2_save *save,
                          unsigned slot, unsigned hero,
                          const unsigned *totals, const uw2_font *font,
                          const uw2_text_bank *menu,
                          const uw2_text_bank *msg,
                          const uw2_lst_sel *sel, int diag)
{
    uw2_lst_geom g;
    uw2_lst_sel st;
    uw2_lst_scroll sc;
    uw2_buf rec;
    uw2_buf colony;
    int rects[3][5];
    unsigned nrects = 0;
    char pad[8];
    char title[64];

    city_lst_live_get(image, image_size);
    if (canvas == NULL || records == NULL ||
        !uw2_lst_live_geom(&city_lst_live, type, count, &g)) {
        return 0;
    }
    st.cursor = (sel != NULL) ? sel->cursor : 0u;
    st.scroll = (sel != NULL) ? sel->scroll : g.first_row;
    if (g.rows > 0u && st.cursor + 1u > g.rows) {
        st.cursor = g.rows - 1u;
    }
    g.scroll = st.scroll;
    g.first_row = st.scroll;
    /* 1. white field (`0x906(v0, v1, v2+4, 16·v3+0x28, 7)`) */
    xf_fill_cols(canvas, g.field_col, g.field_y, g.field_w, g.field_h,
                 (uint8_t)UW2_TC_FIELD_COLOR);
    /* 2. frame (`0x1496C`: 18 calls to `0x3D2` with tiles from record 14) */
    memset(&rec, 0, sizeof rec);
    if (city_list_record_load(dir, &rec) &&
        uw2_lst_frame_draw(canvas, 640, 400, rec.data, rec.size, &g) && diag) {
        printf("list frame: type=%u tiles=18 field=%d,%d,%d,%d\n", type,
               g.field_col, g.field_y, g.field_w, g.field_h);
    }
    /* 3. window header (`0x14E29`: `MENU.DAT` 47 → `0x4977(DS:0xA634, …)`) */
    if (uw2_lst_title(menu, type, title, sizeof title) != NULL) {
        const int tcol = uw2_lst_title_col(&g, title);

        if (diag) {
            printf("list title: type=%u text=%s col=%d y=%d\n", type, title,
                   tcol, (int)g.v1 + (int)UW2_LST_TITLE_Y_ADD);
        }
        if (font != NULL) {
            /* `DS:0xA634` = "ESC C0 ESC B7 %s" — black on the white field */
            si_text(font, canvas, tcol, (int)g.text_right,
                    (int)g.v1 + (int)UW2_LST_TITLE_Y_ADD, "%s",
                    (const uw2_si_arg[1]){ UW2_SI_STR(title) }, 1u);
        }
    }
    /* 4. scroll bar (`0x14805`) */
    nrects = uw2_lst_scroll_get(&g, count, st.scroll, &sc, rects);
    (void)uw2_lst_scroll_draw(canvas, 640, 400, &sc, rects, nrects);
    if (diag) {
        printf("list scroll: type=%u rows=%u count=%u track=%u thumb=%u "
               "max=%u v4=%u off=%u rects=%u at=%d..%d y=%d\n",
               type, g.rows, count, sc.track, sc.thumb, sc.max_scroll,
               st.scroll, sc.off, nrects, sc.x1, sc.x2, sc.y);
        for (unsigned k = 0; k < nrects; k++) {
            printf("list scroll rect: %u|%d|%d|%d|%d|%d\n", k, rects[k][0],
                   rects[k][1], rects[k][2], rects[k][3], rects[k][4]);
        }
    }
    /* 5. highlight of the cursor row (`0x13104(0)`: rectangle inversion) —
     * before the rows, as in `0x1541A` (`0x14805` → `0x13104` → `0x148B6`) */
    if (uw2_lst_cursor_draw(canvas, 640, 400, &g, st.cursor) && diag) {
        int box[UW2_LST_WINDOW_MAX][4];
        const unsigned nb = uw2_lst_hitboxes(&g, box);

        if (st.cursor < nb) {
            printf("list cursor: type=%u row=%u rect=%d|%d|%d|%d xor=0x%X\n",
                   type, st.cursor, box[st.cursor][0], box[st.cursor][1],
                   box[st.cursor][2], box[st.cursor][3], UW2_LST_CURSOR_XOR);
        }
    }
    uw2_buf_free(&rec);
    if (font == NULL) {
        return 1;
    }
    /* `COLONY.DAT` is needed only for type 18 (discovery names) */
    memset(&colony, 0, sizeof colony);
    if ((type & UW2_LST_TYPE_MASK) == 18u) {
        (void)city_list_colony_load(dir, &colony);
    }
    for (unsigned i = 0; i < g.rows; i++) {
        uw2_lst_row row;
        const unsigned rec_id = records[st.scroll + i];
        const int y = (int)g.y + (int)UW2_LST_ROW_H * (int)i;
        size_t padn = 0;

        if (st.scroll + i >= count) {
            break;
        }
        memset(&row, 0, sizeof row);
        if (!uw2_lst_row_get(type, rec_id, save, slot, hero, image, image_size,
                             totals, colony.data, colony.size, msg, &row)) {
            continue;
        }
        si_text(font, canvas, (int)g.col, (int)g.text_right, y, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(row.text) }, 1u);
        /* `0x1493C`: pad with spaces `0x4790(' ')` to `v2` columns */
        while (row.len + padn < g.width_cols && padn + 1u < sizeof pad) {
            pad[padn++] = ' ';
        }
        pad[padn] = '\0';
        if (padn > 0u) {
            si_text(font, canvas, (int)g.col + (int)row.len,
                    (int)g.text_right, y, "%s",
                    (const uw2_si_arg[1]){ UW2_SI_STR(pad) }, 1u);
        }
    }
    uw2_buf_free(&colony);
    /* drag outline (`0x14E7A`) on top of everything — the
     * `--list-outline "column,y"` key (the gate compares pixels: XOR color 15) */
    if (city_list_outline != NULL) {
        const char *p = city_list_outline;
        const int col = (int)strtol(p, (char **)&p, 0);
        int oy = 0;

        if (*p == ',') {
            p++;
        }
        oy = (int)strtol(p, (char **)&p, 0);
        if (uw2_lst_drag_outline(canvas, 640, 400, &g, col, oy)) {
            int r[4];

            uw2_lst_drag_rect(&g, col, oy, r);
            printf("list outline: type=%u col=%d y=%d x1=%d y1=%d x2=%d y2=%d "
                   "color=%u xor=1\n", type, col, oy, r[0], r[1], r[2], r[3],
                   UW2_LST_DRAG_COLOR);
        }
    }
    return 1;
}

/* String from the image by DS offset (`DS:offset` = image `0x36570 + offset`). */
static const char *jr_ds_str(const uint8_t *image, size_t image_size,
                             uint16_t ds, const char *fallback)
{
    if (image != NULL && UW2_DS_OFFSET + (size_t)ds + 1u < image_size) {
        const char *s = (const char *)(image + UW2_DS_OFFSET + (size_t)ds);

        if (s[0] != '\0') {
            return s;
        }
    }
    return fallback;
}

/* JOURNAL (Info item 4, `0x21040` → `0xFC4:0xE43A` = image `0x1E07A`):
 * window `0x756C(15, 32, 42, style 0, 320)`; text field 28 / 53, step 16;
 * a page is 4 records of 16 B, record `i` at `y = 40 + 64i`: date
 * "%2d/%2d/%4d " (column 17), then type message (from column 28, wrap
 * at 53); at the bottom (y 328) buttons "Previous Page" (column 17) and "Next Page"
 * (column 32). `page` — page number (0..last). */
static int city_journal_draw(uint8_t *canvas, const char *dir,
                             const uint8_t *image, size_t image_size,
                             const uw2_save *save, unsigned slot,
                             const uw2_font *font, const uw2_text_bank *msg,
                             const uw2_text_bank *msg2,
                             const uw2_text_bank *menu, unsigned page, int diag)
{
    const unsigned count = uw2_jr_count(save, slot);
    const unsigned last = uw2_jr_last_page(count);
    int bcols[2];
    unsigned btns;

    if (canvas == NULL || save == NULL) {
        return 0;
    }
    if (page > last) {
        page = last;
    }
    btns = uw2_jr_buttons(page, last, bcols);
    /* 1. style 0 window (`0x756C(15,32,42,0,320)`) + white field */
    (void)city_window_style(canvas, dir, UW2_JR_WIN_COL, UW2_JR_WIN_Y,
                            UW2_JR_WIN_W, UW2_JR_WIN_H, UW2_JR_WIN_STYLE);
    if (diag) {
        printf("journal: window=%u,%u %ux%u style=%u count=%u page=%u/%u\n",
               UW2_JR_WIN_COL, UW2_JR_WIN_Y, UW2_JR_WIN_W, UW2_JR_WIN_H,
               UW2_JR_WIN_STYLE, count, page, last);
    }
    if (font == NULL) {
        return 1;
    }
    /* 2. up to 4 records of the page (`1E0EE`..`1E527`) */
    for (unsigned i = 0; i < UW2_JR_PER_PAGE; i++) {
        uw2_jr_rec e;
        const unsigned idx = page * UW2_JR_PER_PAGE + i;
        const int y0 = (int)UW2_JR_ROW_Y0 + (int)UW2_JR_ROW_DY * (int)i;

        memset(&e, 0, sizeof e);
        if (idx >= count || !uw2_jr_entry(save, slot, idx, image, image_size,
                                          msg, msg2, menu, &e)) {
            break;                          /* `1E115`: date 0xFFFF — end */
        }
        /* `1E12B`: cursor `0x44CE(0x11, 0x28 + 0x40·i)` → date, then text */
        si_text(font, canvas, (int)UW2_JR_DATE_COL, (int)UW2_JR_RIGHT, y0,
                "%s", (const uw2_si_arg[1]){ UW2_SI_STR(e.date_text) }, 1u);
        printf("journal entry: %u|%u-%02u-%02u|%s|%s\n", idx, e.year, e.month,
               e.day, e.date_text, e.text);
        if (e.text[0] != '\0') {
            /* text from column 28 with wrap at 53 and step 16 */
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, (int)UW2_JR_TEXT_COL, (int)UW2_JR_RIGHT,
                                 (int)UW2_JR_LINE_STEP, (int)UW2_JR_TEXT_COL,
                                 y0);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur,
                                           e.text);
        }
    }
    /* 3. page buttons (`1E52A`..`1E5A1`): "Previous Page" in column 17,
     * "Next Page" in column 32 (X only — `0x44BE`), y 328 */
    {
        const unsigned nbtn = (btns == 3u) ? 2u : ((btns != 0u) ? 1u : 0u);

        printf("journal buttons: flags=%u count=%u prev=%d next=%d y=%u "
               "pick_col=%d size=%ux%u\n", btns, nbtn, bcols[0], bcols[1],
               UW2_JR_BTN_Y, uw2_jr_pick_col(btns), UW2_JR_BTN_W,
               UW2_JR_BTN_H);
    }
    if ((btns & 1u) != 0u) {
        si_text(font, canvas, bcols[0], (int)UW2_JR_WIN_COL + (int)UW2_JR_WIN_W,
                (int)UW2_JR_BTN_Y, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(jr_ds_str(
                    image, image_size, (uint16_t)UW2_JR_DS_PREV,
                    "Previous Page")) }, 1u);
    }
    if ((btns & 2u) != 0u) {
        si_text(font, canvas, bcols[1], (int)UW2_JR_WIN_COL + (int)UW2_JR_WIN_W,
                (int)UW2_JR_BTN_Y, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(jr_ds_str(
                    image, image_size, (uint16_t)UW2_JR_DS_NEXT,
                    "Next Page")) }, 1u);
    }
    return 1;
}

/* --- Info item 3: Discovery (`0x21038` → `0xFC4:0xD839` = `0x1D479`) ------
 * `0x1CDFD`: discovery list (COLONY.DAT record numbers), type `0x92` = 18|0x80;
 * on selection — discovery panel `0x2DFF:0x6EA7` → `0x34E97` → `0x34D7D`.
 * Panel: window `0x721A(0x26,0x20,0x0F,style 0,0x110)`, small KAO picture
 * `0x80 + record[0x19]` at (136, 48), name at (24, 48), type at (24, 72),
 * "Value …" at (24, 88), description from (17, 112) with field 17..50 and step 16,
 * if `record[0x19] == 0x1C` — message 1418 too; then wait for a key. */
static int city_discovery_panel_draw(uint8_t *canvas, const char *dir,
                                     const uint8_t *image, size_t image_size,
                                     const uw2_save *save, unsigned slot,
                                     const uw2_font *font,
                                     const uw2_text_bank *msg2,
                                     const uw2_text_bank *menu, unsigned rec,
                                     int diag)
{
    uw2_buf colony;
    uw2_inf_panel pan;
    int kw = 0;
    int kh = 0;

    if (canvas == NULL) {
        return 0;
    }
    memset(&colony, 0, sizeof colony);
    if (!city_list_colony_load(dir, &colony)) {
        return 0;
    }
    if (!uw2_inf_panel_get(save, slot, colony.data, colony.size, rec, image,
                           image_size, msg2, menu, &pan)) {
        uw2_buf_free(&colony);
        return 0;
    }
    /* 1. style 0 window (`0x721A(0x26, 0x20, 0x0F, 0, 0x110)`) */
    (void)city_window_style(canvas, dir, pan.win_col, pan.win_y, pan.win_w,
                            pan.win_h, pan.win_style);
    /* 2. small KAO picture (`0x7A6D(0x11, 0x30, record[0x19])`) */
    (void)kao_blit_any(canvas, 640, 400, dir, pan.kao_rec, pan.kao_x, pan.kao_y,
                       &kw, &kh);
    if (diag) {
        printf("discovery panel: rec=%u window=%u,%u %ux%u kao=%u at=%d,%d "
               "%dx%d name=%s type=%s value=%s extra=%d\n", rec, pan.win_col,
               pan.win_y, pan.win_w, pan.win_h, pan.kao_rec, pan.kao_x,
               pan.kao_y, kw, kh, pan.name, pan.type, pan.value, pan.extra);
        printf("discovery text: left=%u right=%u step=%u at=%d,%d\n",
               pan.desc_left, pan.desc_right, pan.desc_step, pan.desc_x,
               pan.desc_y);
    }
    if (font == NULL) {
        uw2_buf_free(&colony);
        return 1;
    }
    /* 3. texts: name (`DS:0xBD18` = "ESC C1 %s ESC C0"), type (1383 "%s"),
     * "Value …" (1384) */
    si_text(font, canvas, pan.name_x / 8, 640, pan.name_y, "\x1b" "C1%s\x1b" "C0",
            (const uw2_si_arg[1]){ UW2_SI_STR(pan.name) }, 1u);
    si_text(font, canvas, pan.type_x / 8, 640, pan.type_y, "%s",
            (const uw2_si_arg[1]){ UW2_SI_STR(pan.type) }, 1u);
    si_text(font, canvas, pan.value_x / 8, 640, pan.value_y, "%s",
            (const uw2_si_arg[1]){ UW2_SI_STR(pan.value) }, 1u);
    /* 4. description: field 17..50, step 16 (`[0x87F8]`/`[0x87FA]`/`[0x87F6]`) */
    {
        uw2_text_cursor cur;
        const char *extra = ((pan.extra != 0) && (msg2 != NULL))
                                ? uw2_text_at(msg2,
                                              (size_t)(UW2_INF_E_EXTRA - 1000u),
                                              0u)
                                : NULL;

        uw2_text_cursor_init(&cur, (int)pan.desc_left, (int)pan.desc_right,
                             (int)pan.desc_step, (int)pan.desc_left,
                             pan.desc_y);
        (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, pan.desc);
        if (extra != NULL && extra[0] != '\0') {
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, extra);
        }
    }
    (void)save;
    (void)slot;
    uw2_buf_free(&colony);
    return 1;
}

/* Discovery list (`0x1CDFD`): slot record numbers → common list of type
 * `0x92` (= 18 | 0x80 — "redraw the screen after selection"). */
static int city_discovery_list_draw(uint8_t *canvas, const char *dir,
                                    const uint8_t *image, size_t image_size,
                                    const uw2_save *save, unsigned slot,
                                    const uw2_font *font,
                                    const uw2_text_bank *menu,
                                    const uw2_text_bank *msg,
                                    const uw2_lst_sel *sel, int diag)
{
    unsigned nums[UW2_INF_DISC_N];
    uint8_t recs[UW2_INF_DISC_N];
    const unsigned n = uw2_inf_disc_list(save, slot, nums, UW2_INF_DISC_N);
    unsigned hero = 0;

    if (n == 0u) {
        return 1;                     /* no discoveries — no window in the game either */
    }
    (void)uw2_save_protagonist(save, slot, &hero);
    for (unsigned k = 0; k < n && k < (unsigned)sizeof recs; k++) {
        recs[k] = (uint8_t)nums[k];
    }
    if (diag) {
        printf("discovery list: type=0x%X count=%u first=%u\n",
               UW2_INF_DISC_LISTTYPE, n, nums[0]);
    }
    return city_list_draw(canvas, dir, image, image_size,
                          UW2_INF_DISC_LISTTYPE, n, recs, save, slot, hero,
                          NULL, font, menu, msg, sel, diag);
}

/* Item list (`0xFC4:0x335C` = image `0x12F9C`, Info item 2): 20 bytes of
 * slot `+0x1DC1` → item numbers → common list of type `0x8D` (13 | 0x80).
 * Next in the game — item card `0x29D47` and a 2-item menu `0x20CAE`
 * (not ported, see `notes/findings/port-screen.md` §30). */
static int city_items_list_draw(uint8_t *canvas, const char *dir,
                                const uint8_t *image, size_t image_size,
                                const uw2_save *save, unsigned slot,
                                const uw2_font *font,
                                const uw2_text_bank *menu,
                                const uw2_text_bank *msg,
                                const uw2_lst_sel *sel, int diag)
{
    unsigned nums[UW2_INF_ITEMS_N];
    uint8_t recs[UW2_INF_ITEMS_N];
    const unsigned n = uw2_inf_item_list(save, slot, nums, UW2_INF_ITEMS_N);
    unsigned hero = 0;

    if (n == 0u) {
        return 1;                     /* no items — no window in the game either */
    }
    (void)uw2_save_protagonist(save, slot, &hero);
    for (unsigned k = 0; k < n && k < (unsigned)sizeof recs; k++) {
        recs[k] = (uint8_t)nums[k];
    }
    if (diag) {
        printf("items list: type=0x%X count=%u first=%u\n",
               UW2_INF_ITEM_LISTTYPE, n, nums[0]);
        for (unsigned k = 0; k < n; k++) {
            printf("items list row: %u|%u\n", k, nums[k]);
        }
    }
    return city_list_draw(canvas, dir, image, image_size,
                          UW2_INF_ITEM_LISTTYPE, n, recs, save, slot, hero,
                          NULL, font, menu, msg, sel, diag);
}

/* --- Info item 2 "Item": item CARD (`0x29D47` + `0x29BE4`) and the menu
 * Equip/Use (`0x20CAE` + `MENU.DAT` 33) — session 21 -----------------------
 * Chain on selection in the list: `0x2A32E call 0x29D47(number, dx=1)` — window
 * `0x721A(ax=0x0C, dx=0x80, bx=0x30, style 1, h=0xB0)` = (96,128) 384×176,
 * line "<name> (<type>)" at (128,144) with field 14..58, "In Use" color 5 when
 * `+0x15 & 0x10`, PICTURE `0x7A6D(0x10, 0xC0, 0x63+[+0x11])` — small KAO
 * `0x80 + 0x63 + byte` at (128,192), rating line (1371 Attack / 1372 Defense)
 * at (128,168), ITEM.MES description from (208,176) with field 26..56 and step 16.
 * Then `0x20CAE(y=0x108, 2, &list)`: column 74 − width, frame
 * (width+4) × 3·24 = 72, items "Equip"/"Use" (`MENU.DAT` 33). */
static const char *ci_mes_text(const uw2_text_bank *msg, unsigned number)
{
    if (number >= 1000u) {
        return NULL;                  /* second bank — see ci_msg_text2 */
    }
    return (msg != NULL) ? uw2_text_at(msg, number, 0) : NULL;
}

/* Message from either bank: < 1000 — MESSAGE.DAT, >= 1000 — MESSAGE2 (number
 * − 1000, rule §2.44). */
static const char *ci_msg_text(const uw2_text_bank *msg,
                               const uw2_text_bank *msg2, unsigned number)
{
    const char *t = ci_mes_text(msg, number);

    if (t != NULL) {
        return t;
    }
    if (msg2 != NULL && number >= 1000u) {
        return uw2_text_at(msg2, (size_t)(number - 1000u), 0);
    }
    return NULL;
}

/* Item card: window, KAO picture, name with type, rating, description.
 * `show_in_use` — `dx` in `0x29D47` (the port calls with 1, like `0x2A32E`). */
static int city_item_card_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_save *save, unsigned slot,
                               const uw2_font *font, const uw2_text_bank *menu,
                               const uw2_text_bank *msg,
                               const uw2_text_bank *msg2, unsigned num,
                               int show_in_use, int diag)
{
    uw2_buf mes;
    uw2_it_card card;
    int kw = 0;
    int kh = 0;

    if (canvas == NULL) {
        return 0;
    }
    memset(&mes, 0, sizeof mes);
    /* `0x29C00`: file `DS:0xB9A` = "C:ITEM.MES" (0xAC B per record) */
    if (!city_read_dir_file(dir, "ITEM.MES", &mes)) {
        return 0;
    }
    if (!uw2_it_card_get(save, slot, num, image, image_size,
                         (const char *)mes.data, mes.size, menu, show_in_use,
                         &card)) {
        uw2_buf_free(&mes);
        return 0;
    }
    /* 1. window (96,128) 384×176 style 1 */
    (void)city_window_style(canvas, dir, card.win_col, card.win_y, card.win_w,
                            card.win_h, card.win_style);
    /* 2. PICTURE: small KAO `0x80 + 0x63 + [+0x11]` at (128,192) */
    (void)kao_blit_any(canvas, 640, 400, dir, card.kao_rec, card.kao_x,
                       card.kao_y, &kw, &kh);
    if (diag) {
        printf("item card: num=%u name=%s type=%s in_use=%d kao=%u at=%d,%d "
               "%dx%d window=%u,%u %ux%u grade=%u/%s\n", num, card.name,
               card.type, card.in_use, card.kao_rec, card.kao_x, card.kao_y, kw,
               kh, card.win_col, card.win_y, card.win_w, card.win_h,
               card.grade_msg, (card.grade != NULL) ? card.grade : "-");
        printf("item desc: text=%s\n", card.desc);
    }
    if (font != NULL) {
        char line[128];
        const char *t = ci_msg_text(msg, msg2, card.grade_msg);

        /* 3. "ESC C1<name>ESC C0 (<type>)" + "ESC C5 In Use ESC C0" — on a single
         * line: in the game `0x4977` prints `DS:0xB676` and the cursor stays
         * right after it, and `0x41C7(DS:0xB684)` appends "In Use". */
        (void)snprintf(line, sizeof line, "\x1b" "C1%s\x1b" "C0 (%s)%s%s%s",
                       card.name, card.type,
                       (card.in_use != 0) ? "\x1b" "C5 In Use\x1b" "C0" : "",
                       "", "");
        si_text(font, canvas, card.name_x / 8, (int)card.name_right,
                card.name_y, "%s", (const uw2_si_arg[1]){ UW2_SI_STR(line) },
                1u);
        /* 4. rating line: message 1371 "Attack  %s" / 1372 "Defense %s" */
        if (card.grade_msg != 0u && t != NULL) {
            char gline[96];

            (void)snprintf(gline, sizeof gline, "%s",
                           (card.grade != NULL) ? card.grade : "");
            {
                const uw2_si_arg ga[1] = { UW2_SI_STR(gline) };

                si_text(font, canvas, card.grade_x / 8, (int)card.name_right,
                        card.grade_y, t, ga, 1u);
            }
        }
        /* 5. ITEM.MES description: field 26..56, step 16, from (208,176) */
        {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, (int)card.desc_left,
                                 (int)card.desc_right, (int)card.desc_step,
                                 (int)card.desc_left, card.desc_y);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur,
                                           card.desc);
        }
    }
    uw2_buf_free(&mes);
    return 1;
}

/* Equip/Use menu (`0x20CAE(y=0x108, 2, &list)` + `0x13E31`): column
 * 74 − width, frame (width+4) × (2+1)·24. Returns 1 if drawn. */
static int city_item_menu_build(const uw2_text_bank *menu, uw2_portmenu *out)
{
    unsigned w = 0;

    if (menu == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof *out);
    for (unsigned i = 0; i < UW2_IT_MENU_ITEMS; i++) {
        const char *s = uw2_text_at(menu, UW2_IT_MENU_REC, i);

        if (s != NULL && strlen(s) > w) {
            w = (unsigned)strlen(s);
        }
    }
    out->tab = UW2_PORTMENU_INFO;
    out->record = UW2_IT_MENU_REC;
    out->y = UW2_IT_MENU_Y;
    out->width = w;
    out->col = (unsigned)uw2_portmenu_col(w);
    out->items = UW2_IT_MENU_ITEMS;
    out->box_h = uw2_portmenu_height(UW2_IT_MENU_ITEMS);
    return 1;
}

static int city_item_menu_draw(uint8_t *canvas, const char *dir,
                               const uw2_font *font,
                               const uw2_text_bank *menu, int cursor, int diag)
{
    uw2_portmenu pm;
    uw2_panel_tiles tiles;
    int ok = 0;

    if (canvas == NULL || !city_item_menu_build(menu, &pm)) {
        return 0;
    }
    memset(&tiles, 0, sizeof tiles);
    if (cl_load_tiles(dir, 0u, &tiles)) {
        ok = (uw2_portmenu_draw(font, &tiles, canvas, 640, 400, menu, &pm,
                                cursor, 0u) > 0u) ? 1 : 0;
    }
    if (diag) {
        printf("item menu: record=%u y=%u col=%u width=%u items=%u box_h=%u "
               "cursor=%d\n", pm.record, pm.y, pm.col, pm.width, pm.items,
               pm.box_h, cursor);
    }
    return ok;
}

/* Equip/Use message window (`0x29D6F`: `0x756C(0x12,0x30,0x1C,style 0,0x60)`
 * = (144,48) 224×96) + the message text (or the clock line). */
static int city_item_msg_draw(uint8_t *canvas, const char *dir,
                              const uw2_font *font, const uw2_text_bank *msg,
                              const uw2_text_bank *msg2, unsigned number,
                              const char *clock_text, int diag)
{
    const int left = (int)UW2_IT_MSG_WIN_COL + 2;
    const int right = (int)UW2_IT_MSG_WIN_COL + (int)UW2_IT_MSG_WIN_W - 2;
    const int y = (int)UW2_IT_MSG_WIN_Y + 0x10;
    const char *t;

    if (canvas == NULL) {
        return 0;
    }
    (void)city_window_style(canvas, dir, UW2_IT_MSG_WIN_COL, UW2_IT_MSG_WIN_Y,
                            UW2_IT_MSG_WIN_W, UW2_IT_MSG_WIN_H,
                            UW2_IT_MSG_WIN_STYLE);
    t = (clock_text != NULL) ? clock_text
                             : ci_msg_text(msg, msg2, number);
    if (diag) {
        printf("item msg: number=%u window=%u,%u %ux%u text=%s\n", number,
               UW2_IT_MSG_WIN_COL, UW2_IT_MSG_WIN_Y, UW2_IT_MSG_WIN_W,
               UW2_IT_MSG_WIN_H, (t != NULL) ? t : "(none)");
    }
    if (font != NULL && t != NULL && t[0] != '\0') {
        si_text(font, canvas, left, right, y, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(t) }, 1u);
    }
    return 1;
}

/* Equip question "Will you put it on?" (378) + YES/NO (`0xFC4:0x4529`) in the same
 * window `0x29D6F` (144,48) 224×96: text at (col+2, y+16), YES/NO frame
 * 24 px lower, centered in the field. */
static int city_item_ask_draw(uint8_t *canvas, const char *dir,
                              const char *art_path, const uw2_font *font,
                              const uw2_text_bank *msg, unsigned number)
{
    const int left = (int)UW2_IT_MSG_WIN_COL + 2;
    const int right = (int)UW2_IT_MSG_WIN_COL + (int)UW2_IT_MSG_WIN_W - 2;
    const int y = (int)UW2_IT_MSG_WIN_Y + 0x10;

    if (canvas == NULL) {
        return 0;
    }
    (void)city_window_style(canvas, dir, UW2_IT_MSG_WIN_COL, UW2_IT_MSG_WIN_Y,
                            UW2_IT_MSG_WIN_W, UW2_IT_MSG_WIN_H,
                            UW2_IT_MSG_WIN_STYLE);
    if (font != NULL) {
        const char *t = ci_msg_text(msg, NULL, number);

        if (t != NULL) {
            si_text(font, canvas, left, right, y, "%s",
                    (const uw2_si_arg[1]){ UW2_SI_STR(t) }, 1u);
        }
    }
    {
        uw2_yesno ask;
        uint8_t *art = NULL;
        int aw = 0;
        int ah = 0;
        uw2_err err = {{0}};

        memset(&ask, 0, sizeof ask);
        uw2_yesno_init(&ask, 0, 0);
        uw2_yesno_place_default(&ask, left, right, y + (int)UW2_SC_LINE_STEP);
        if (art_path != NULL &&
            load_graph_record_idx(art_path, 0, &art, &aw, &ah, &err) &&
            art != NULL) {
            (void)uw2_yesno_draw(canvas, 640, 400, art, aw, ah, &ask);
        }
        free(art);
    }
    printf("item ask: number=%u window=%u,%u %ux%u text=%s yesno=(%d,%d)\n",
           number, UW2_IT_MSG_WIN_COL, UW2_IT_MSG_WIN_Y, UW2_IT_MSG_WIN_W,
           UW2_IT_MSG_WIN_H,
           (ci_msg_text(msg, NULL, number) != NULL)
               ? ci_msg_text(msg, NULL, number)
               : "(none)", left, y + (int)UW2_SC_LINE_STEP);
    return 1;
}

/* Item menu item choice: 0 — Equip (`0x29D85`), 1 — Use (`0x2A2C4`).
 * Returns what to show: 23 — message/clock window (`0x29D6F`), 24 — question
 * 378 with YES/NO (`0xFC4:0x4529`), 0 — nothing (back to the list immediately).
 * `confirm` < 0 — "not answered yet" (then 378 produces the question), 0/1 — the answer. */
static int city_item_choice(const uw2_save *save, unsigned slot,
                            const uint8_t *image, size_t image_size,
                            unsigned num, int choice, int confirm)
{
    if (save == NULL) {
        return 0;
    }
    if (choice == 0) {
        const unsigned m = uw2_it_equip_message(save, slot, num);
        uint8_t fl[UW2_IT_INVENTORY];
        unsigned changed = 0;

        if (m == UW2_IT_MSG_PUT_IT_ON) {
            if (confirm < 0) {
                city_item_msg = m;
                printf("port: item %u «Equip» — question %u («Will you put "
                       "it on?») and YES/NO (`0xFC4:0x4529`)\n", num, m);
                fflush(stdout);
                return 24;
            }
            uw2_it_equip_flags(save, slot, num, confirm, fl);
            for (unsigned i = 0; i < UW2_IT_INVENTORY; i++) {
                if (fl[i] != 2u) {
                    changed++;
                }
            }
            printf("port: item %u Equip — %s, bit 0x10 is changed by %u byte "
                   "of inventory\n", num, (confirm != 0) ? "yes" : "no", changed);
            fflush(stdout);
            return 0;
        }
        city_item_msg = m;
        if (m == UW2_IT_MSG_TAKEN_OFF) {
            uw2_it_equip_flags(save, slot, num, 0, fl);
        }
        printf("port: item %u Equip — message %u%s\n", num, m,
               (m == UW2_IT_MSG_NOT_EQUIPPABLE) ? " («cannot equip»)"
               : (m == UW2_IT_MSG_TAKEN_OFF) ? " («removed»)" : "");
        fflush(stdout);
        return 23;
    }
    {
        uw2_it_use_result res;
        uw2_save_slot_info si;
        unsigned tick = 0;
        unsigned char flags = 0u;
        int at_sea = 0;

        memset(&si, 0, sizeof si);
        if (uw2_save_slot(save, slot, &si)) {
            tick = si.tick;
        }
        /* `DS:0xE37` (rats/scurvy/storm) — from the image, like the other
         * near data of the port: the image has 0x00, i.e. no rats, no scurvy, no
         * storm (they do not occur in port anyway — `0x20FA6`). `DS:0xE32` — the
         * "at sea" flag (0xFF): the port screen = "in port", so 0 (in the image this
         * byte is 0xFF, but that is not party state — see `pm_state.at_sea`
         * in `run_city`: the port always considers itself in port). */
        if (image != NULL && UW2_DS_OFFSET + UW2_IT_DS_FLAGS < image_size) {
            flags = image[UW2_DS_OFFSET + UW2_IT_DS_FLAGS];
        }
        at_sea = 0;
        memset(&res, 0, sizeof res);
        uw2_it_use(save, slot, num, at_sea, flags, tick, &res);
        city_item_msg = res.msg;
        city_item_is_clock = res.clock;
        city_item_clock[0] = '\0';
        if (res.clock != 0) {
            (void)uw2_it_clock_text(tick, city_item_clock,
                                    sizeof city_item_clock);
        }
        printf("port: item %u Use — message %u%s%s%s%s (tick %u, flags "
               "0x%02X, %s)\n", num, res.msg, (res.clock != 0) ? " + clock " : "",
               (res.clock != 0) ? city_item_clock : "",
               (res.consume != 0) ? " + consumed" : "",
               (res.not_ported != 0) ? " + branch not ported" : "", tick,
               flags, (at_sea != 0) ? "at sea" : "in port");
        fflush(stdout);
        if (res.not_ported != 0) {
            return 0;
        }
        return 23;
    }
}

/* --- Chart: data, picker, cursor frame (session 22, §40) --------------- */

/* `DS:0xF6C` = slot +0x144: 540 B of the map (`12 B × 45 rows`) and the NEXT 14 B
 * (DS:0x1188..0x1195 = slot +0x360..+0x36D). The game reads them too: the selection occupies
 * row 45 (`0x1D8AD`: byte 12*45 + col/8), so we take 554 B from the slot —
 * just like the game (no slot — image BSS zeros). Additionally `--chart-seen`
 * (`r,c` — SCREEN grid cells, translated via shift `[0x8D7]`). */
static unsigned city_chart_bmcol(unsigned cell, unsigned map_off)
{
    return ((cell % UW2_SM_CHART_COLS) + UW2_SM_CHART_COLS -
            (map_off % UW2_SM_CHART_COLS)) % UW2_SM_CHART_COLS;
}

/* Map shift `DS:0x8D7` (30 in the image; `--chart-mapoff` overrides). */
static unsigned city_chart_mapoff_get(const uint8_t *image, size_t image_size)
{
    unsigned mo = UW2_SM_CHART_MAPOFF;

    if (image != NULL &&
        (size_t)UW2_DS_OFFSET + UW2_INF_DS_MAPOFF < image_size) {
        mo = image[(size_t)UW2_DS_OFFSET + UW2_INF_DS_MAPOFF];
    }
    if (city_chart_mapoff >= 0) {
        mo = (unsigned)city_chart_mapoff;
    }
    return mo;
}

static void city_chart_seen_fill(uint8_t seen[UW2_SM_CHART_EXT],
                                 const uint8_t *image, size_t image_size,
                                 const uw2_save *save, unsigned slot,
                                 unsigned *map_off)
{
    const unsigned mo = city_chart_mapoff_get(image, image_size);

    memset(seen, 0, UW2_SM_CHART_EXT);
    if (save != NULL && save->data != NULL) {
        const size_t base = (size_t)UW2_SAVE_HEADER +
                            (size_t)slot * UW2_SAVE_SLOT_SIZE + 0x144u;

        if (base + UW2_SM_CHART_EXT <= save->size) {
            memcpy(seen, save->data + base, UW2_SM_CHART_EXT);
        }
    }
    if (city_chart_seen != NULL) {
        const char *p = city_chart_seen;
        char sep = '\0';

        while (1) {
            int r = 0;
            int c = 0;

            if (!city_arg_num(&p, &r, &sep)) {
                break;
            }
            if (!city_arg_num(&p, &c, &sep)) {
                break;
            }
            if (r >= 0 && r < (int)UW2_SM_CHART_ROWS && c >= 0 &&
                c < (int)UW2_SM_CHART_COLS) {
                const unsigned si =
                    ((unsigned)c + UW2_SM_CHART_COLS -
                     (mo % UW2_SM_CHART_COLS)) % UW2_SM_CHART_COLS;

                seen[(size_t)r * UW2_SM_CHART_ROW_BYTES + (si >> 3)] |=
                    (uint8_t)(0x80u >> (si & 7u));
            }
            if (sep != ';') {
                break;
            }
        }
    }
    if (map_off != NULL) {
        *map_off = mo;
    }
}

/* Picker initial cell (`0x1D845`..`0x1D876`): (Y/24)*90 +
 * ((24*[0x8D7] + X) mod 2160)/24; X/Y from `--chart-at`, otherwise 0. `--chart-cell`
 * "r,c" sets the 90×45 SCREEN grid cell explicitly. */
static void city_chart_pick_start(unsigned map_off)
{
    int cell = 0;

    if (city_chart_pick_active) {
        return;
    }
    city_chart_pick_active = 1;
    if (city_chart_cell_arg != NULL) {
        const char *p = city_chart_cell_arg;
        char sep = '\0';
        int r = 0;
        int c = 0;

        if (city_arg_num(&p, &r, &sep) && city_arg_num(&p, &c, &sep) &&
            r >= 0 && r < (int)UW2_SM_CHART_ROWS && c >= 0 &&
            c < (int)UW2_SM_CHART_COLS) {
            cell = r * (int)UW2_SM_CHART_COLS + c;
        }
    } else if (city_chart_at != NULL) {
        const char *p = city_chart_at;
        char sep = '\0';
        int fx = 0;
        int fy = 0;

        if (city_arg_num(&p, &fx, &sep) && city_arg_num(&p, &fy, &sep)) {
            const unsigned v =
                ((unsigned)map_off * 24u + (unsigned)fx) % 2160u;

            cell = (int)(((unsigned)fy / 24u) * UW2_SM_CHART_COLS + v / 24u);
        }
    }
    city_chart_pick_fixed = cell;
    city_chart_pick_cell = cell;
    city_chart_pick_valid = 0;
}

/* 1 px frame in color `color` by XOR (`0x1E5F:0x3924` = image 0x21F14). */
static void city_xor_rect(uint8_t *canvas, int x1, int y1, int x2, int y2,
                          uint8_t color)
{
    if (canvas == NULL) {
        return;
    }
    if (x1 > x2) {
        const int t = x1;

        x1 = x2;
        x2 = t;
    }
    if (y1 > y2) {
        const int t = y1;

        y1 = y2;
        y2 = t;
    }
    for (int x = x1; x <= x2; x++) {
        if (x >= 0 && x < 640) {
            if (y1 >= 0 && y1 < 400) {
                canvas[(size_t)y1 * 640u + (size_t)x] ^= color;
            }
            if (y2 >= 0 && y2 < 400) {
                canvas[(size_t)y2 * 640u + (size_t)x] ^= color;
            }
        }
    }
    for (int y = y1 + 1; y < y2; y++) {
        if (y < 0 || y >= 400) {
            continue;
        }
        if (x1 >= 0 && x1 < 640) {
            canvas[(size_t)y * 640u + (size_t)x1] ^= color;
        }
        if (x2 >= 0 && x2 < 640) {
            canvas[(size_t)y * 640u + (size_t)x2] ^= color;
        }
    }
}

/* --- Info item 5: Chart (`0x21048` → `0xFC4:0xDBD0` = `0x1D810`) ---------
 * `0x1D709`: clear `0x98B1`, frame `GRAPH.DAT` 25 (`0x58B7(0,0,0x19)`), then
 * a 90×45 grid of 6×6 cells in color 13 for UNrevealed ones (`DS:0xF6C`, bit — with
 * shift `[0x8D7]`), then the ship marker — 6 lines in color 11 (`0x1E5F:
 * 0x3861`), finally `0x988D(DS:0xAB3E)`. The cursor-picker frame — 1 px
 * in color 7 XOR over 2×2 cells from the selected one (`0x156A9`..`0x156F0`). */
static int city_chart_draw(uint8_t *canvas, const char *dir,
                           const uint8_t *seen, size_t seen_size,
                           unsigned map_off, int ship_x, int ship_y,
                           int pick_cell, int diag)
{
    unsigned filled = 0;

    if (canvas == NULL) {
        return 0;
    }
    /* 1. frame `GRAPH.DAT` 25 (`1D719: mov bx,0x19`) — if the file is nearby */
    {
        uint8_t *art = NULL;
        int aw = 0;
        int ah = 0;
        uw2_err err = {{0}};
        char path[512];

        (void)snprintf(path, sizeof path, "%s/GRAPH.DAT",
                       (dir != NULL) ? dir : "uw2_orig");
        if (load_graph_record_idx(path, (int)UW2_INF_CHART_FRAME, &art, &aw,
                                  &ah, &err) && art != NULL) {
            for (int y = 0; y < ah && y < 400; y++) {
                for (int x = 0; x < aw && x < 640; x++) {
                    canvas[(size_t)y * 640u + (size_t)x] =
                        art[(size_t)y * (size_t)aw + (size_t)x];
                }
            }
            free(art);
        }
    }
    /* 2. grid: cells whose bit is NOT set (`1D74C`..`1D784`) */
    for (unsigned row = 0; row < UW2_INF_CHART_ROWS; row++) {
        for (unsigned col = 0; col < UW2_INF_CHART_COLS; col++) {
            int r[4];

            if (uw2_inf_chart_seen(seen, seen_size, col, row, map_off)) {
                continue;
            }
            uw2_inf_chart_cell(col, row, r);
            for (int y = r[1]; y <= r[3]; y++) {
                for (int x = r[0]; x <= r[2]; x++) {
                    if (x >= 0 && x < 640 && y >= 0 && y < 400) {
                        canvas[(size_t)y * 640u + (size_t)x] = UW2_INF_CHART_COLOR;
                    }
                }
            }
            filled++;
        }
    }
    /* 3. ship marker (`1D7E5`..`1D7FF`): 6 horizontal lines in color 11 */
    if (ship_x >= 0 && ship_y >= 0) {
        for (unsigned i = 0; i < UW2_INF_CHART_SHIP_N; i++) {
            const int y = ship_y + (int)i;

            for (int x = ship_x; x <= ship_x + 5; x++) {
                if (x >= 0 && x < 640 && y >= 0 && y < 400) {
                    canvas[(size_t)y * 640u + (size_t)x] =
                        UW2_INF_CHART_SHIP_XOR;
                }
            }
        }
    }
    /* 4. cursor-picker frame (`0x156A9`..`0x156F0`): 1 px in color 7 XOR over
     * 2×2 cells from the selected one (12×12 px) and once more 540 px to the left (at the left
     * edge it is visible for the last columns; its x2 is 1 px less — `sub bx,0x21D`
     * versus `sub ax,0x21C`). */
    if (pick_cell >= 0) {
        const int pc = pick_cell % (int)UW2_SM_CHART_COLS;
        const int pr = pick_cell / (int)UW2_SM_CHART_COLS;
        const int px = (int)UW2_SM_CHART_X0 + pc * (int)UW2_SM_CHART_CELL;
        const int py = (int)UW2_SM_CHART_Y0 + pr * (int)UW2_SM_CHART_CELL;
        const int px2 = px + 2 * (int)UW2_SM_CHART_CELL - 1;
        const int py2 = py + 2 * (int)UW2_SM_CHART_CELL - 1;

        city_xor_rect(canvas, px, py, px2, py2, 7);
        city_xor_rect(canvas, px - 540, py, px2 - 541, py2, 7);
    }
    if (diag) {
        printf("chart: grid=%ux%u cell=%d at=%d,%d color=%u filled=%u "
               "map_off=%u ship=%d,%d\n", UW2_INF_CHART_COLS,
               UW2_INF_CHART_ROWS, UW2_INF_CHART_CELL, UW2_INF_CHART_X0,
               UW2_INF_CHART_Y0, UW2_INF_CHART_COLOR, filled, map_off, ship_x,
               ship_y);
        if (pick_cell >= 0) {
            printf("chart pick: cell=%d row=%d col=%d bmcol=%u rect=%d,%d..%d,%d\n",
                   pick_cell, pick_cell / (int)UW2_SM_CHART_COLS,
                   pick_cell % (int)UW2_SM_CHART_COLS,
                   city_chart_bmcol((unsigned)pick_cell, map_off),
                   UW2_SM_CHART_X0 +
                       (pick_cell % (int)UW2_SM_CHART_COLS) *
                           (int)UW2_SM_CHART_CELL,
                   UW2_SM_CHART_Y0 +
                       (pick_cell / (int)UW2_SM_CHART_COLS) *
                           (int)UW2_SM_CHART_CELL,
                   UW2_SM_CHART_X0 +
                       (pick_cell % (int)UW2_SM_CHART_COLS) *
                           (int)UW2_SM_CHART_CELL + 11,
                   UW2_SM_CHART_Y0 +
                       (pick_cell / (int)UW2_SM_CHART_COLS) *
                           (int)UW2_SM_CHART_CELL + 11);
        }
    }
    return 1;
}

/* --- Info item 6: Port Map (`0x21050` → `0xFC4:0xE08F` = `0x1DCCF`) ------
 * Geometry — four windows `0x1D47E` (mode 2) of 24×24 cells 8×8 = 192×192 px
 * at x 96/288, y 8/200; the pixels require tile sheet `0x1D61A` and tile map
 * `[0x5F6]:[0x5F8]` — that near data is absent in the port (see `port-screen.md` §32),
 * so only the model is printed here. Frame: `0x98B1` (clear). */
static int city_portmap_diag(uint8_t *canvas, const uint8_t *image,
                             size_t image_size, int diag)
{
    int r[4][4];
    const char *txt = NULL;

    if (canvas != NULL) {
        memset(canvas, 0, (size_t)640 * 400u);   /* `1DCD8: lcall 0,0x98B1` */
    }
    uw2_inf_portmap_windows(r);
    if (image != NULL &&
        UW2_DS_OFFSET + UW2_INF_PMAP_DS_TEXT + 1u < image_size) {
        txt = (const char *)(image + UW2_DS_OFFSET + UW2_INF_PMAP_DS_TEXT);
    }
    if (diag) {
        printf("portmap: cell=%u tile_px=%u stride=0x%X fill=%u text=%s\n",
               UW2_INF_PMAP_CELLS, UW2_INF_PMAP_CELL_PX,
               UW2_INF_PMAP_ROWSTRIDE, UW2_INF_PMAP_FILL,
               (txt != NULL) ? txt : "?");
        for (int k = 0; k < 4; k++) {
            printf("portmap window: %d %d,%d %dx%d\n", k, r[k][0], r[k][1],
                   r[k][2], r[k][3]);
        }
    }
    return 1;
}

/* Whole `DATA1.LZW` archive record into a buffer. */
static int city_arch_record(const char *dir, unsigned record, uw2_buf *out)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_err err = {{0}};
    char path[512];
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(out, 0, sizeof *out);
    (void)snprintf(path, sizeof path, "%s/DATA1.LZW",
                   (dir != NULL) ? dir : "uw2_orig");
    if (uw2_read_file(path, &file, &err) &&
        uw2_archive_open(file.data, file.size, &arch, &err) &&
        (size_t)record < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)record, out,
                            &err)) {
        ok = 1;
    }
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

/* Archive `dir/name` (e.g. `WORLDMAP.LZW`): record `record` → `out`. */
static int city_arch_name_record(const char *dir, const char *name,
                                 unsigned record, uw2_buf *out)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_err err = {{0}};
    char path[512];
    int ok = 0;

    memset(&file, 0, sizeof file);
    memset(&arch, 0, sizeof arch);
    memset(out, 0, sizeof *out);
    (void)snprintf(path, sizeof path, "%s/%s",
                   (dir != NULL) ? dir : "uw2_orig", name);
    if (uw2_read_file(path, &file, &err) &&
        uw2_archive_open(file.data, file.size, &arch, &err) &&
        (size_t)record < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)record, out,
                            &err)) {
        ok = 1;
    }
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

/* World map data cache for the close-up Chart view (loaded once):
 * DATA1.LZW 10 (coast), 12 (position hash), 18 (big tile table),
 * 11 (32768 B sheet → `0x1D61A(0x80)` = 128 8×8 tiles of 32 B each), WORLDMAP.LZW
 * 0..2 (three parts of 30×45 blocks; slot 0x8CC = part number). */
typedef struct {
    char     dir[512];
    int      loaded;
    uw2_buf  coast;
    uw2_buf  hash;
    uw2_buf  large;
    uw2_buf  sheet;
    uw2_buf  part[UW2_SM_PARTS];
    uint8_t *half;
    size_t   half_size;
} city_sm_cache;

static city_sm_cache city_sm;

static void city_sm_clear(void)
{
    uw2_buf_free(&city_sm.coast);
    uw2_buf_free(&city_sm.hash);
    uw2_buf_free(&city_sm.large);
    uw2_buf_free(&city_sm.sheet);
    for (unsigned i = 0; i < UW2_SM_PARTS; i++) {
        uw2_buf_free(&city_sm.part[i]);
    }
    free(city_sm.half);
    memset(&city_sm, 0, sizeof city_sm);
}

static int city_sm_load(const char *dir)
{
    const char *d = (dir != NULL) ? dir : "uw2_orig";
    int ok = 1;

    if (city_sm.loaded && strcmp(city_sm.dir, d) == 0) {
        return 1;
    }
    city_sm_clear();
    (void)snprintf(city_sm.dir, sizeof city_sm.dir, "%s", d);
    if (!city_arch_record(d, UW2_SM_COAST_REC, &city_sm.coast) ||
        !city_arch_record(d, UW2_SM_HASH_REC, &city_sm.hash) ||
        !city_arch_record(d, UW2_SM_LARGE_REC, &city_sm.large) ||
        !city_arch_record(d, UW2_SM_SHEET_REC, &city_sm.sheet) ||
        city_sm.coast.size < UW2_SM_COAST_SIZE ||
        city_sm.hash.size < UW2_SM_HASH_SIZE ||
        city_sm.large.size < UW2_SM_LARGE_SIZE) {
        ok = 0;
    }
    for (unsigned i = 0; ok && i < UW2_SM_PARTS; i++) {
        if (!city_arch_name_record(d, "WORLDMAP.LZW", i, &city_sm.part[i]) ||
            city_sm.part[i].size < UW2_SM_BLOCK_TABLE) {
            ok = 0;
        }
    }
    if (ok) {
        city_sm.half = (uint8_t *)malloc((size_t)UW2_SM_SMALL_TILES *
                                         UW2_SM_TILE_BYTES);
        if (city_sm.half == NULL) {
            ok = 0;
        } else {
            /* `0x1D61A(0x80, …)`: 128 rows (for 0x80 substrings 3, byte 3 = 0xFF) */
            city_sm.half_size = uw2_inf_map_unpack(
                city_sm.sheet.data, city_sm.sheet.size, UW2_SM_SHEET_ROWS,
                city_sm.half,
                (size_t)UW2_SM_SMALL_TILES * UW2_SM_TILE_BYTES);
            if (city_sm.half_size == 0u) {
                ok = 0;
            }
        }
    }
    if (!ok) {
        city_sm_clear();
        return 0;
    }
    city_sm.loaded = 1;
    return 1;
}

/* --- Info item 5: Chart, CLOSE VIEW (`0x1D47E` mode 0, 2×2 blocks) ------
 * `0x1D810` after cell selection (2×2 in the opened map): `0x98B1`, `0x7F7`,
 * normal screen (in the port `GRAPH.DAT` 3 + panel are already drawn
 * by `city_render_frame`), then four `0x1D47E` — cell, +1 right, +1 down,
 * +1 down-right — at (96,8), (288,8), (96,200), (288,200). 0x1D47E mode 0:
 * bit `DS:0xF6C` NOT set → `0x906(x, y, 0x18, 0xC0, 9)` (box color 9,
 * 24 bytes × 192); set → `0x22EF9` (3×3 block window `WORLDMAP.LZW` + sheet
 * `0x1D61A(0x80)`) and blit 24×24 tiles 8×8 from the view at (startRow,startCol).
 * Palette — `DS:0xAB3E` (`0x988D`), not "Info". */
static int city_chart_open_draw(uint8_t *canvas, const char *dir,
                                const uint8_t *image, size_t image_size,
                                const uw2_save *save, unsigned slot,
                                unsigned cell, int diag)
{
    uint8_t seen[UW2_SM_CHART_EXT];
    const uint8_t *tmpl = NULL;
    size_t tmpl_size = 0;
    const uint8_t *ports = NULL;
    size_t ports_size = 0;
    const uint8_t *disc = NULL;
    size_t disc_size = 0;
    const unsigned map_off = city_chart_mapoff_get(image, image_size);
    const unsigned row = cell / UW2_SM_CHART_COLS;
    const unsigned bmcol = city_chart_bmcol(cell, map_off);
    uint8_t view[UW2_SM_VIEW_SIZE];
    unsigned windows = 0;
    unsigned filled = 0;
    size_t base = 0;

    if (canvas == NULL) {
        return 0;
    }
    if (!city_sm_load(dir)) {
        return 0;
    }
    if (image != NULL &&
        (size_t)UW2_DS_OFFSET + UW2_SM_TEMPLATE_DS + UW2_SM_TEMPLATE_BYTES *
                                     UW2_SM_TEMPLATES <= image_size) {
        tmpl = image + (size_t)UW2_DS_OFFSET + UW2_SM_TEMPLATE_DS;
        tmpl_size = (size_t)UW2_SM_TEMPLATE_BYTES * UW2_SM_TEMPLATES;
    }
    if (save != NULL && save->data != NULL) {
        base = (size_t)UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
        if (base + 0x4F40u + (size_t)UW2_SM_PORT_RECS * UW2_SM_PORT_SIZE <=
            save->size) {
            ports = save->data + base + 0x4F40u;      /* `0x59EE` = 0x5D68 */
            ports_size = (size_t)UW2_SM_PORT_RECS * UW2_SM_PORT_SIZE;
        }
        if (base + 0x6E74u + (size_t)UW2_SM_DISC_RECS * UW2_SM_DISC_SIZE <=
            save->size) {
            disc = save->data + base + 0x6E74u;       /* `0x5A22` = 0x7C9C */
            disc_size = (size_t)UW2_SM_DISC_RECS * UW2_SM_DISC_SIZE;
        }
    }
    /* bits of surveyed cells — `DS:0xF6C` (slot +0x144; +14 B further too,
     * read by line 45); no slot — zeros */
    city_chart_seen_fill(seen, NULL, 0, save, slot, NULL);
    for (unsigned k = 0; k < UW2_SM_CHART_BLOCKS; k++) {
        const unsigned cr = row + (k >> 1);
        const unsigned cc = bmcol + (k & 1u);
        const int bx = (int)(((k & 1u) != 0u) ? UW2_SM_CHART_BX2 * 8u
                                              : UW2_SM_CHART_BX * 8u);
        const int by = (int)(((k >> 1) != 0u) ? UW2_SM_CHART_BY2
                                              : UW2_SM_CHART_BY1);
        uw2_sm_cell_info ci;
        const int charted = uw2_sm_chart_cell(seen, sizeof seen, cr, cc, &ci);
        int drawn = 0;

        if (charted && ci.drawable && tmpl != NULL &&
            uw2_sm_build_window(city_sm.part[ci.part].data,
                                city_sm.part[ci.part].size, ci.part,
                                ci.top_row, ci.top_col, tmpl, tmpl_size,
                                city_sm.large.data, city_sm.large.size,
                                city_sm.coast.data, city_sm.coast.size,
                                city_sm.hash.data, city_sm.hash.size, ports,
                                ports_size, disc, disc_size, view)) {
            windows++;
            for (unsigned cy = 0; cy < UW2_SM_BLOCK_TILES; cy++) {
                for (unsigned cx = 0; cx < UW2_SM_BLOCK_TILES; cx++) {
                    const unsigned tile =
                        view[(ci.start_row + cy) * UW2_SM_VIEW_STRIDE +
                             ci.start_col + cx];
                    const uint8_t *t;

                    if (tile >= UW2_SM_SMALL_TILES) {
                        continue;
                    }
                    t = city_sm.half + (size_t)tile * UW2_SM_TILE_BYTES;
                    for (int py = 0; py < 8; py++) {
                        for (int px = 0; px < 8; px++) {
                            const int bit = 7 - px;
                            uint8_t v = 0;
                            const int sx = bx + (int)cx * 8 + px;
                            const int sy = by + (int)cy * 8 + py;

                            for (int pl = 0; pl < 4; pl++) {
                                v |= (uint8_t)(((t[py * 4 + pl] >> bit) & 1)
                                               << pl);
                            }
                            if (sx >= 0 && sx < 640 && sy >= 0 && sy < 400) {
                                canvas[(size_t)sy * 640u + (size_t)sx] = v;
                            }
                        }
                    }
                }
            }
            drawn = 1;
        } else {
            /* `0x1D4C6`: `0x906(x, y, 0x18, 0xC0, 9)` — 192×192 in color 9 */
            for (int yy = 0; yy < (int)UW2_SM_CHART_BLOCK_PX; yy++) {
                for (int xx = 0; xx < (int)UW2_SM_CHART_BLOCK_PX; xx++) {
                    const int sx = bx + xx;
                    const int sy = by + yy;

                    if (sx >= 0 && sx < 640 && sy >= 0 && sy < 400) {
                        canvas[(size_t)sy * 640u + (size_t)sx] =
                            UW2_SM_CHART_FILL;
                    }
                }
            }
            filled++;
        }
        if (diag) {
            printf("chart open blk %u: row=%u col=%u part=%u top=%u,%u "
                   "start=%u,%u charted=%d drawable=%d drawn=%d at=%d,%d\n",
                   k, ci.row, ci.col, ci.part, ci.top_row, ci.top_col,
                   ci.start_row, ci.start_col, charted, ci.drawable, drawn, bx,
                   by);
        }
    }
    if (diag) {
        printf("chart open: cell=%u row=%u bmcol=%u windows=%u boxes=%u "
               "sheet=%zu half=%zu\n", cell, row, bmcol, windows, filled,
               city_sm.sheet.size, city_sm.half_size);
    }
    return 1;
}

/* --- Info item 6: Port Map, ACTUAL rendering (`0x1DCCF` + `0x1D47E`) ---
 * `0x98B1` → clipping window `0x1E5F:0x3218` at (96..479, 8..391) →
 * `0x1D61A(0x100, …)` = half sheet from `DATA1.LZW` record 11 (32768 B →
 * 8192 B = 256 tiles 8×8) → four windows of 24×24 cells over the map `DATA1.LZW`
 * record 7 (96×96, stride 0x60): cell → tile `map[0x60·row + column]` →
 * `tile<<5` in the sheet → tile 8×8 (planes in sequence: `row·4 + plane`).
 * Quadrants: `24·(qx + (k&1))`, `24·(qy + (k>>1))`. */
static int city_portmap_draw(uint8_t *canvas, const char *dir, unsigned qx,
                             unsigned qy, int diag)
{
    uw2_buf map;
    uw2_buf sheet;
    uint8_t *half = NULL;
    int win[4][4];
    unsigned cell0[4][2];
    size_t used = 0;
    unsigned tiles = 0;

    if (canvas == NULL) {
        return 0;
    }
    memset(&map, 0, sizeof map);
    memset(&sheet, 0, sizeof sheet);
    memset(canvas, 0, (size_t)640 * 400u);        /* `1DCD8: lcall 0,0x98B1` */
    if (!city_arch_record(dir, UW2_INF_WORLD_MAP_REC, &map) ||
        !city_arch_record(dir, UW2_INF_WORLD_SHEET_REC, &sheet)) {
        uw2_buf_free(&map);
        uw2_buf_free(&sheet);
        return 0;
    }
    half = (uint8_t *)malloc((size_t)UW2_INF_SMALL_TILES *
                             UW2_INF_TILE_SMALL_BYTES);
    if (half != NULL) {
        used = uw2_inf_map_unpack(sheet.data, sheet.size,
                                   UW2_INF_WORLD_ROWS, half,
                                   (size_t)UW2_INF_SMALL_TILES *
                                       UW2_INF_TILE_SMALL_BYTES);
    }
    if (used == 0u) {
        free(half);
        uw2_buf_free(&map);
        uw2_buf_free(&sheet);
        return 0;
    }
    uw2_inf_portmap_view(qx, qy, win, cell0);
    for (int k = 0; k < 4; k++) {
        for (unsigned cy = 0; cy < UW2_INF_PMAP_CELLS; cy++) {
            for (unsigned cx = 0; cx < UW2_INF_PMAP_CELLS; cx++) {
                const unsigned col = cell0[k][0] + cx;
                const unsigned row = cell0[k][1] + cy;
                const int tile = uw2_inf_portmap_tile(map.data, map.size, col,
                                                      row);
                const uint8_t *t;
                const int x0 = win[k][0] + (int)cx * (int)UW2_INF_PMAP_CELL_PX;
                const int y0 = win[k][1] + (int)cy * (int)UW2_INF_PMAP_CELL_PX;

                if (tile < 0 || (unsigned)tile >= UW2_INF_SMALL_TILES) {
                    continue;             /* beyond the map — as in the game: garbage */
                }
                t = half + (size_t)tile * UW2_INF_TILE_SMALL_BYTES;
                for (int y = 0; y < 8; y++) {
                    for (int x = 0; x < 8; x++) {
                        const int bit = 7 - x;
                        uint8_t v = 0;
                        const int px = x0 + x;
                        const int py = y0 + y;

                        for (int pl = 0; pl < 4; pl++) {
                            v |= (uint8_t)(((t[y * 4 + pl] >> bit) & 1) << pl);
                        }
                        /* clipping window `0x1E5F:0x3218`: x 96..479, y 8..391 */
                        if (px >= 96 && px <= 479 && py >= 8 && py <= 391 &&
                            px < 640 && py < 400) {
                            canvas[(size_t)py * 640u + (size_t)px] = v;
                        }
                    }
                }
                tiles++;
            }
        }
    }
    if (diag) {
        printf("portmap draw: quarter=%u,%u cells=%u tile_px=%u tiles=%u "
               "sheet_used=%zu clip=96,8..479,391\n", qx, qy,
               UW2_INF_PMAP_CELLS, UW2_INF_PMAP_CELL_PX, tiles, used);
        for (int k = 0; k < 4; k++) {
            printf("portmap cell0: %d %u,%u at=%d,%d\n", k, cell0[k][0],
                   cell0[k][1], win[k][0], win[k][1]);
        }
    }
    free(half);
    uw2_buf_free(&map);
    uw2_buf_free(&sheet);
    return 1;
}

/* "Log of Goods" (Fleet 5, `0x20E5F` → `0x1D474` → `0x1CC4E`): list of fleet
 * goods of type `0x81` (x 440, y 64); on selection — `0x1CB91` and a message about
 * the best port. Here the initial state is drawn (the list) and the
 * breakdown is printed: best port for the first good and message number. */
static int city_log_goods_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_save *save, unsigned slot,
                               unsigned hero, const uw2_font *font,
                               const uw2_text_bank *menu,
                               const uw2_text_bank *msg,
                               const uw2_lst_sel *sel, int diag)
{
    unsigned totals[UW2_LST_GOODS_TOTAL];
    uint8_t ids[UW2_LST_GOODS_TOTAL];
    const unsigned n = uw2_lg_collect(save, slot, hero, totals, ids);

    if (n == 0u) {
        return 1;                    /* `0x1CCEA`: no goods — exit without a window */
    }
    return city_list_draw(canvas, dir, image, image_size, 0x81u, n, ids, save,
                          slot, hero, totals, font, menu, msg, sel, diag);
}

/* "Wages" (Crew 4, `0x20F10` → `0x20C80`): sailor list of type `0x86`
 * (`0x1D3A9` → `0x22BD2`, protagonist first; x 472, y 64). */
static int city_wages_draw(uint8_t *canvas, const char *dir,
                           const uint8_t *image, size_t image_size,
                           const uw2_save *save, unsigned slot, unsigned hero,
                           const uw2_font *font, const uw2_text_bank *menu,
                           const uw2_text_bank *msg,
                           const uw2_lst_sel *sel, int diag)
{
    uint8_t mates[UW2_XF_MATES_MAX];
    const unsigned n = uw2_xf_mates(save, slot, hero, 1, mates);

    if (n == 0u) {
        return 1;
    }
    return city_list_draw(canvas, dir, image, image_size, 0x86u, n, mates, save,
                          slot, hero, NULL, font, menu, msg, sel, diag);
}

/* List of the active party form: Log of Goods — fleet goods (type `0x81`),
 * Wages — sailors (type `0x86`). Returns the number of records; `*type` — the
 * list type, `rec` — their numbers (what is stored in `[0x73A]`). */
static unsigned city_list_form_load(const uw2_save *save, unsigned slot,
                                    unsigned form, unsigned *type, uint8_t *rec,
                                    unsigned rec_n)
{
    unsigned hero = 0;
    unsigned n = 0;

    (void)uw2_save_protagonist(save, slot, &hero);
    if (form == 14) {
        unsigned totals[UW2_LST_GOODS_TOTAL];
        uint8_t ids[UW2_LST_GOODS_TOTAL];

        *type = 0x81u;
        n = uw2_lg_collect(save, slot, hero, totals, ids);
        memcpy(rec, ids, (n <= rec_n) ? n : rec_n);
    } else if (form == 17) {
        /* Info item 3: Discovery — list of discoveries of type `0x92` */
        unsigned nums[UW2_INF_DISC_N];

        *type = UW2_INF_DISC_LISTTYPE;
        n = uw2_inf_disc_list(save, slot, nums, UW2_INF_DISC_N);
        for (unsigned k = 0; k < n && k < rec_n; k++) {
            rec[k] = (uint8_t)nums[k];
        }
    } else if (form == 19) {
        /* Info item 2: items — list of type `0x8D` (`0xFC4:0x335C`) */
        unsigned nums[UW2_INF_ITEMS_N];

        *type = UW2_INF_ITEM_LISTTYPE;
        n = uw2_inf_item_list(save, slot, nums, UW2_INF_ITEMS_N);
        for (unsigned k = 0; k < n && k < rec_n; k++) {
            rec[k] = (uint8_t)nums[k];
        }
    } else {
        *type = 0x86u;
        n = uw2_xf_mates(save, slot, hero, 1, rec);
    }
    return n;
}

/* Selecting a list record (Enter or a row click): Wages → `0x20AC9` (a question
 * about pay and number entry `0x5742`, limit 2000), Log of Goods → `0x1CB91` (best
 * known port). */
static void city_list_select(uw2_save *save, unsigned slot, unsigned form,
                             const uint8_t *image, size_t image_size,
                             unsigned rec)
{
    if (form == 15) {
        unsigned wage = 0;
        const unsigned msg = uw2_wg_ask(save, slot, rec, 4u, &wage);

        printf("port: Wages — sailor %u, message %u, current pay %u\n", rec,
               msg, wage);
        if (msg != UW2_WG_E_NO_WORRY) {
            city_num_active = 1;
            city_num_val = 0u;
            city_num_len = 0u;
            city_num_cur = wage;
            city_num_who = rec;
            printf("port: enter pay (0..%u), Enter — accept, "
                   "Esc — cancel\n", UW2_WG_MAX);
        }
    } else {
        unsigned val = 0;
        const int best = uw2_lg_best_port(save, slot, rec, image, image_size,
                                          &val);

        printf("port: Log of Goods — good %u, best port %d, price %u\n", rec,
               best, val);
    }
    fflush(stdout);
}

/* "Rations" (Crew 5) and "Rearrange" (Fleet 2) — without a ship list:
 * handlers `0x20F17` and `0x20E21` call only their own bodies. */
static int city_standalone_form(int which, uint8_t *canvas, const char *dir,
                                const uint8_t *image, size_t image_size,
                                uw2_save *save, unsigned slot,
                                const uw2_font *font, const uw2_text_bank *msg,
                                const uw2_text_bank *menu)
{
    unsigned hero = 0;

    if (canvas == NULL || save == NULL) {
        return 0;
    }
    (void)uw2_save_protagonist(save, slot, &hero);
    if (which == 11) {
        uint8_t shares[2];
        int r[UW2_RT_ROWS * 2 + 1][4];
        const unsigned n = uw2_rt_hitboxes(r);

        if (!uw2_rt_shares(save, slot, shares)) {
            return 0;
        }
        (void)city_rations_draw(canvas, dir, image, image_size, shares, font);
        printf("xfer rations: water=%u food=%u\n", shares[0], shares[1]);
        for (unsigned k = 0; k < n; k++) {
            printf("rations rect: %u|%d|%d|%d|%d\n", k, r[k][0], r[k][1],
                   r[k][2], r[k][3]);
        }
        fflush(stdout);
        return 1;
    }
    if (which == 12) {
        uw2_rg_state st;

        memset(&st, 0, sizeof st);
        if (!uw2_rg_read(save, slot, hero, &st)) {
            return 0;
        }
        (void)city_rearrange_draw(canvas, dir, image, image_size, &st, font,
                                  msg);
        printf("xfer rearrange: mode=%d rows=%u question=%u confirm=%u\n",
               st.mode, st.rows, st.question_msg, st.confirm_msg);
        printf("rearrange order:");
        for (unsigned k = 0; k < st.rows; k++) {
            printf(" %u", st.slot[k]);
        }
        printf("\n");
        fflush(stdout);
        return 1;
    }
    if (which == 13) {
        uw2_ci_card c;
        unsigned ship = (xfer_ship_row >= 0) ? (unsigned)xfer_ship_row : 0u;

        memset(&c, 0, sizeof c);
        if (!uw2_ci_read(save, slot, ship, &c)) {
            return 0;
        }
        (void)city_cargo_info_draw(canvas, dir, image, image_size, &c, font,
                                   msg);
        printf("xfer cargo info: ship=%u goods=%d rows=%u name=%s\n", ship,
               c.has_goods, c.rows, c.name);
        for (unsigned k = 0; k < c.rows; k++) {
            printf("cargo info row: %u|%u|%u\n", k, c.good[k], c.qty[k]);
        }
        fflush(stdout);
        return 1;
    }
    if (which == 14) {
        unsigned totals[UW2_LST_GOODS_TOTAL];
        uint8_t ids[UW2_LST_GOODS_TOTAL];
        const unsigned n = uw2_lg_collect(save, slot, hero, totals, ids);
        int port = -1;
        unsigned val = 0;
        const unsigned m = uw2_lg_message(save, slot, hero);
        unsigned pick = 0;
        const unsigned last = city_list_keys_run(0x81u, n, image, image_size,
                                                 &city_lsel, &pick);

        (void)city_log_goods_draw(canvas, dir, image, image_size, save, slot,
                                  hero, font, menu, msg, &city_lsel,
                                  city_lsel_diag);
        if (n > 0u) {
            /* `0x1CC4E` → `0x1CB91`: selected good (no keys — the first one) */
            const unsigned good = (last == UW2_LST_STEP_SELECT)
                                      ? ids[pick]
                                      : ids[city_lsel.scroll +
                                            city_lsel.cursor];
            port = uw2_lg_best_port(save, slot, good, image, image_size, &val);
            printf("list select: index=%u record=%u step=%u\n",
                   (last == UW2_LST_STEP_SELECT)
                       ? pick
                       : city_lsel.scroll + city_lsel.cursor,
                   good, last);
        }
        printf("xfer log goods: goods=%u message=%u port=%d price=%u\n", n, m,
               port, val);
        for (unsigned k = 0; k < n; k++) {
            printf("log goods row: %u|%u|%u\n", k, ids[k], totals[k]);
        }
        fflush(stdout);
        return 1;
    }
    if (which == 15) {
        uint8_t mates[UW2_XF_MATES_MAX];
        const unsigned n = uw2_xf_mates(save, slot, hero, 1, mates);
        unsigned pick = 0;
        const unsigned last = city_list_keys_run(0x86u, n, image, image_size,
                                                 &city_lsel, &pick);

        (void)city_wages_draw(canvas, dir, image, image_size, save, slot, hero,
                              font, menu, msg, &city_lsel, city_lsel_diag);
        printf("xfer wages: mates=%u\n", n);
        for (unsigned k = 0; k < n; k++) {
            printf("wages row: %u|%u\n", k, mates[k]);
        }
        /* Sailor selection (Enter) → `0x20AC9` → question and wage entry `0x5742`
         * (limit `0x7D0`). Entry in scripted mode — keys
         * `--list-num`/`--list-num-cancel`. */
        if (last == UW2_LST_STEP_SELECT && pick < n) {
            unsigned wage = 0;
            const unsigned sailor = mates[pick];
            unsigned wmsg;

            printf("list select: index=%u record=%u step=%u\n", pick, sailor,
                   last);
            wmsg = uw2_wg_ask(save, slot, sailor, 4u, &wage);
            printf("wages ask: sailor=%u msg=%u wage=%u max=%u\n", sailor, wmsg,
                   wage, UW2_WG_MAX);
            if (wmsg != UW2_WG_E_NO_WORRY && city_lsel_has_num) {
                unsigned long accepted = 0;
                const unsigned res = uw2_num_accept(wage, UW2_WG_MAX,
                                                    city_lsel_num,
                                                    city_lsel_num_cancel,
                                                    &accepted);

                printf("wages num: value=%lu cur=%u max=%u cancel=%d res=%u\n",
                       city_lsel_num, wage, UW2_WG_MAX, city_lsel_num_cancel,
                       res);
                if (res == UW2_NUM_OK) {
                    const unsigned om = uw2_wg_offer(save, slot, sailor,
                                                     (unsigned)accepted);

                    printf("wages offer: wage=%lu msg=%u\n", accepted, om);
                }
            }
        }
        fflush(stdout);
        return 1;
    }
    return 0;
}

/* Open a form from the party menu (Fleet tab items):
 *   which 0 — Fleet Info (`0x22461`, handler `0x20DC9` → `0xFC4:0xD78C`);
 *   which 1 — Ship Info (`0x21415`, handler `0x20DEC` → `0xFC4:0xD7B6`);
 *   which 16 — Journal (item 4 of the Info tab, `0x21040` → `0xFC4:0xE43A`).
 * `msg2` — the MESSAGE2.DAT bank (numbers 1000+ in the journal).
 * The port draws the form over the city screen and prints what is shown.
 * Returns 1 if the form was drawn. */
static int city_open_form(int which, uint8_t *canvas, const char *art_path,
                          const char *dir, const uint8_t *image,
                          size_t image_size, uw2_save *save,
                          unsigned slot, const uw2_panel_tiles *tiles,
                          const uw2_font *font, const uw2_text_bank *msg,
                          const uw2_text_bank *menu,
                          const uw2_text_bank *msg2)
{
    unsigned hero = 0;

    if (canvas == NULL || save == NULL) {
        return 0;
    }
    (void)uw2_save_protagonist(save, slot, &hero);
    if (which == 16) {
        return city_journal_draw(canvas, dir, image, image_size, save, slot,
                                 font, msg, msg2, menu, city_journal_page,
                                 city_journal_diag);
    }
    if (which == 17) {
        /* Info item 3: Discovery — list of discoveries (type `0x92`) */
        return city_discovery_list_draw(canvas, dir, image, image_size, save,
                                        slot, font, menu, msg, &city_lsel,
                                        city_disc_diag);
    }
    if (which == 18) {
        /* discovery panel (`0x2DFF:0x6EA7` → `0x34D7D`) for a `COLONY.DAT` record */
        return city_discovery_panel_draw(canvas, dir, image, image_size, save,
                                         slot, font, msg2, menu, city_disc_rec,
                                         city_disc_diag);
    }
    if (which == 19) {
        /* Info item 2: items — list of type `0x8D` (`0xFC4:0x335C`) */
        return city_items_list_draw(canvas, dir, image, image_size, save, slot,
                                    font, menu, msg, &city_lsel,
                                    city_disc_diag);
    }
    if (which == 22) {
        /* Info item 2 on selection: item CARD `0x29D47` (`0x29BE4`) and
         * a 2-item menu `0x20CAE` (Equip/Use, `MENU.DAT` 33) */
        const unsigned num = (city_item_num >= 0) ? (unsigned)city_item_num
                                                  : 0u;
        int ok = city_item_card_draw(canvas, dir, image, image_size, save,
                                     slot, font, menu, msg, msg2, num, 1,
                                     city_item_diag);

        (void)city_item_menu_draw(canvas, dir, font, menu, city_item_cursor,
                                  city_item_diag);
        return ok;
    }
    if (which == 23) {
        /* Equip/Use message window (`0x29D6F` = `0x756C(0x12,0x30,0x1C,0,0x60)`)
         * — message 148/339/368/369/370…376/756/1385…1388 or a clock line */
        return city_item_msg_draw(canvas, dir, font, msg, msg2, city_item_msg,
                                  (city_item_is_clock != 0) ? city_item_clock
                                                            : NULL,
                                  city_item_diag);
    }
    if (which == 24) {
        /* Equip question 378 + YES/NO (`0xFC4:0x4529`) */
        return city_item_ask_draw(canvas, dir, art_path, font, msg,
                                  city_item_msg);
    }
    if (which == 20) {
        /* Info item 5: Chart — world grid (`0x1D709`) + cursor-selector
         * (`0x158EB`). The map of surveyed cells is `DS:0xF6C` = slot +0x144
         * (540 B + 14 B further: read by line 45, `0x1D8AD`). */
        uint8_t seen[UW2_SM_CHART_EXT];
        unsigned map_off = 0;
        int sbx = -1;
        int sby = -1;

        city_chart_seen_fill(seen, image, image_size, save, slot, &map_off);
        if (city_chart_at != NULL) {
            const char *p = city_chart_at;
            char sep = '\0';
            int fx = 0;
            int fy = 0;

            if (city_arg_num(&p, &fx, &sep) && city_arg_num(&p, &fy, &sep)) {
                uw2_inf_chart_ship((unsigned)fx, (unsigned)fy, map_off, &sbx,
                                   &sby);
            }
        }
        city_chart_pick_start(map_off);
        return city_chart_draw(canvas, dir, seen, sizeof seen, map_off, sbx,
                               sby, city_chart_pick_cell, city_disc_diag);
    }
    if (which == 25) {
        /* Chart close view (`0x1D47E` mode 0): four 2×2 blocks */
        /* The accepted cell is stored in city_chart_pick_fixed; row/column — from
         * the screen grid, bitmap column — through the shift [0x8D7]. */
        return city_chart_open_draw(canvas, dir, image, image_size, save, slot,
                                    (unsigned)city_chart_pick_fixed,
                                    city_disc_diag);
    }
    if (which == 21) {
        /* Info item 6: Port Map — four map windows (`0x1DCCF` + `0x1D47E`) */
        if (city_portmap_qx >= 0 || city_portmap_qy >= 0) {
            return city_portmap_draw(canvas, dir,
                                     (city_portmap_qx >= 0)
                                         ? (unsigned)city_portmap_qx
                                         : 0u,
                                     (city_portmap_qy >= 0)
                                         ? (unsigned)city_portmap_qy
                                         : 0u,
                                     city_disc_diag);
        }
        return city_portmap_diag(canvas, image, image_size, city_disc_diag);
    }
    if (which >= 7 && which <= 10) {
        return city_xfer_form(which, canvas, dir, image, image_size, save,
                              slot, font, msg, xfer_ship_row);
    }
    if (which >= 11 && which <= 15) {
        return city_standalone_form(which, canvas, dir, image, image_size, save,
                                    slot, font, msg, menu);
    }
    if (which == 0) {
        uw2_fi_info fi;

        memset(&fi, 0, sizeof fi);
        if (!uw2_fi_read(save, slot, hero, &fi)) {
            return 0;
        }
        (void)uw2_fi_fill_speed(&fi, save, slot, hero, image, image_size);
        fi.battles = uw2_fi_battles(save, slot, hero, image, image_size);
        (void)city_fleet_info_draw(canvas, art_path, dir, image, image_size, &fi,
                                   tiles, font, msg);
        printf("port: Fleet Info form from menu — ships %u, crew %u, "
               "condition %u, battles %u, commodore %u «%s» «%s»\n",
               fi.ships, fi.crew, fi.durability, fi.battles, fi.commodore,
               fi.comm_first, fi.comm_last);
        fflush(stdout);
        return 1;
    }
    if (which == 6) {
        /* "Scrap": handler `0x20E28` draws the list (`0x1E5F6`) and calls
         * `0x1F512`; with a single ship — message 217 in the question window. */
        uw2_cl_list cl;
        uw2_sc_pick pick;
        const uint8_t *image2 = image;

        memset(&cl, 0, sizeof cl);
        memset(&pick, 0, sizeof pick);
        if (!uw2_cl_read(save, slot, hero, image2, image_size, &cl) ||
            !uw2_sc_pick_build(save, slot, hero, &pick)) {
            return 0;
        }
        (void)city_crew_list_draw(canvas, dir, image2, image_size, &cl, font,
                                  msg);
        if (pick.rows <= 1u) {
            (void)city_scrap_draw(canvas, dir, art_path, font, msg,
                                  UW2_SC_E_ONE_SHIP, NULL, 0);
            printf("port: Scrap from menu — ships %u, message %u «%s»\n",
                   pick.rows, UW2_SC_E_ONE_SHIP,
                   sc_msg_text(msg, UW2_SC_E_ONE_SHIP));
        } else {
            printf("port: Scrap from menu — ships %u, selectable %u "
                   "(rectangles %u)\n", pick.rows, pick.picks,
                   pick.rects);
        }
        for (unsigned k = 0; k < pick.rects; k++) {
            printf("scrap rect: %u|%d|%d|%d|%d\n", k, pick.rect[k][0],
                   pick.rect[k][1], pick.rect[k][2], pick.rect[k][3]);
        }
        fflush(stdout);
        return 1;
    }
    if (which == 4 || which == 5) {
        uw2_cl_list cl;

        memset(&cl, 0, sizeof cl);
        if (!uw2_cl_read(save, slot, hero, image, image_size, &cl)) {
            return 0;
        }
        if (which == 4) {
            (void)city_crew_list_draw(canvas, dir, image, image_size, &cl, font,
                                      msg);
            printf("port: ship list from menu — rows %u (height %u)\n",
                   cl.rows, uw2_cl_height(cl.rows));
        } else {
            uint8_t shares[3];
            unsigned r0 = (cl.rows > 0u) ? 0u : 0u;

            uw2_ac_shares(save, slot, cl.row[r0].slot, shares);
            (void)city_crew_list_draw(canvas, dir, image, image_size, &cl, font,
                                      msg);
            (void)city_assign_crew_draw(canvas, dir, image, image_size, shares,
                                        cl.row[r0].crew, font, msg);
            printf("port: Assign Crew from menu — ship «%s», crew %u, shares "
                   "%u/%u/%u\n", cl.row[r0].name, cl.row[r0].crew, shares[0],
                   shares[1], shares[2]);
        }
        fflush(stdout);
        return 1;
    }
    if (which == 3) {
        uw2_hi_card hc;

        memset(&hc, 0, sizeof hc);
        if (!uw2_hi_read(save, slot, hero, &hc)) {
            return 0;
        }
        (void)city_hero_info_draw(canvas, image, image_size, &hc, tiles, font,
                                  msg, menu);
        printf("port: Hero Info form from menu — gold %lu (%u coins + %u "
               "ingots), fame %u/%u/%u, friendship %u %u %u %u %u %u\n",
               (unsigned long)hc.gold, hc.coins, hc.ingots, hc.fame[0],
               hc.fame[1], hc.fame[2], hc.friendship[0], hc.friendship[1],
               hc.friendship[2], hc.friendship[3], hc.friendship[4],
               hc.friendship[5]);
        fflush(stdout);
        return 1;
    }
    if (which == 2) {
        uw2_mc_card mc;
        const int sail = uw2_mc_first_sailor(save, slot, hero);

        memset(&mc, 0, sizeof mc);
        if (sail < 0 ||
            !uw2_mc_read(save, slot, (unsigned)sail, 1u, image, image_size,
                         &mc)) {
            return 0;
        }
        (void)city_mate_info_draw(canvas, dir, image, image_size, &mc, tiles,
                                  font, msg);
        printf("port: Mate Info form from menu — sailor %d «%s» «%s», age %u, "
               "portrait %u, nav %u/exp %u, combat %u/exp %u, skills 0x%02X\n",
               sail, mc.first, mc.last, mc.age, mc.portrait, mc.nav_level,
               mc.nav_exp, mc.battle_level, mc.battle_exp, mc.skills);
        fflush(stdout);
        return 1;
    }
    if (which == 1) {
        uw2_si_card sc;
        const int ship = uw2_si_first_ship(save, slot, hero);

        memset(&sc, 0, sizeof sc);
        if (ship < 0 ||
            !uw2_si_read(save, slot, hero, (unsigned)ship, image, image_size,
                         &sc)) {
            return 0;
        }
        (void)city_ship_info_draw(canvas, art_path, dir, image, image_size, &sc,
                                  tiles, font, msg, menu);
        printf("port: Ship Info form from menu — slot %u, «%s» («%s»), crew %u, "
               "condition %u/%u, speed %u\n",
               sc.ship, sc.name, sc.model, sc.crew, sc.durability,
               sc.durability_max, sc.speed);
        fflush(stdout);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* The "Mate Info" form (`0x21B15` = image `0x1C515`): sailor card.   */
/* ------------------------------------------------------------------ */
/* Order — exactly as in `0x1C515`: window, `KAO` portrait, bar, name,
 * duty (mode 1), "Loyal to …" + "Age", seven attributes with short
 * bars, right column (Rank/Wages, levels and experience, skills). */
static int city_mate_info_draw(uint8_t *canvas, const char *dir,
                               const uint8_t *image, size_t image_size,
                               const uw2_mc_card *c,
                               const uw2_panel_tiles *tiles,
                               const uw2_font *font, const uw2_text_bank *msg)
{
    uw2_mc_layout lay;
    uw2_dlg_rect box;
    const char *tpl;
    unsigned i;

    if (canvas == NULL || c == NULL || tiles == NULL || !c->valid) {
        return 0;
    }
    uw2_mc_layout_get(UW2_MC_PANEL_COL, c->mode, &lay);
    box.x = (uint16_t)UW2_MC_PANEL_COL;
    box.y = (uint16_t)UW2_MC_PANEL_Y;
    box.w = (uint16_t)UW2_MC_PANEL_W;
    box.h = (uint16_t)UW2_MC_PANEL_H;
    if (!uw2_panel_draw(canvas, 640, 400, tiles, &box)) {
        return 0;
    }
    /* `KAO` portrait (number — word `sailor+0x12`), without transparency */
    if (!c->portrait_special) {
        (void)kao_blit_record(canvas, 640, 400, dir, c->portrait, lay.portrait_x,
                              lay.portrait_y);
    }
    /* bar `0x906(c+18, 144, 1, 224, color 2)` */
    for (int row = 0; row < lay.strip_h; row++) {
        for (int xx = 0; xx < lay.strip_w; xx++) {
            const int px = lay.strip_x + xx;
            const int py = lay.strip_y + row;

            if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                canvas[(size_t)py * 640u + (size_t)px] = 2u;
            }
        }
    }
    /* text: left boundary `DS:0x87F8` = c+11, right — from the window (c+43-2) */
    {
        const int right = lay.panel_x / 8 + (int)UW2_MC_PANEL_W - 2;
        const int col11 = lay.duty_x / 8;
        const int col15 = lay.name_x / 8;
        const int col2 = lay.attr_x[0] / 8;
        const int col20 = lay.right_x / 8;
        const int col23 = lay.right_x_exp / 8;
        const int col21 = lay.right_x_skill / 8;

        if (font != NULL && msg != NULL) {
            /* name (897 "%8s %-8s", color 1) in column c+15, y 48; before it
             * `DS:0xAC11` = "ESC C0 ESC B7" (background 7) — no visible text */
            tpl = uw2_text_at(msg, UW2_MC_E_NAME, 0);
            {
                const uw2_si_arg a[2] = { UW2_SI_STR(c->first),
                                          UW2_SI_STR(c->last) };

                si_text(font, canvas, col15, right, lay.name_y, tpl, a, 2u);
            }
            /* duty line (mode 1 and ship found): "%s of " + ship
             * name, then "\\n" */
            if (c->mode != 0u && c->has_ship) {
                const char *duty = uw2_mc_table(image, image_size,
                                                UW2_MC_DS_DUTIES, c->duty);
                const char *of = (image != NULL &&
                                  UW2_MC_DS_OFFSET + UW2_MC_DS_OF < image_size)
                                     ? (const char *)(image + UW2_MC_DS_OFFSET +
                                                      UW2_MC_DS_OF)
                                     : "%s";
                const uw2_si_arg a[1] = { UW2_SI_STR((duty != NULL) ? duty : "?") };

                si_text(font, canvas, col11, right, lay.duty_y, of, a, 1u);
                tpl = uw2_text_at(msg, UW2_MC_E_SHIP, 0);
                {
                    const uw2_si_arg b[1] = { UW2_SI_STR(c->ship_name) };

                    si_text(font, canvas, col11 + 16, right, lay.duty_y, tpl, b,
                            1u);
                }
            }
            /* "Loyal to %s" (906) and after 3 columns "Age %3d" (898) — on one
             * line (`add word [0x87F2], 3`) */
            {
                const char *nat = uw2_mc_table(image, image_size,
                                               UW2_MC_DS_NATIONS, c->nation);
                const uw2_si_arg a[1] = { UW2_SI_STR((nat != NULL) ? nat : "?") };

                tpl = uw2_text_at(msg, UW2_MC_E_LOYAL, 0);
                si_text(font, canvas, col11, right, lay.loyal_y, tpl, a, 1u);
                {
                    const char *nt = (nat != NULL) ? nat : "?";
                    const uw2_si_arg b[1] = { UW2_SI_INT((int)c->age) };

                    tpl = uw2_text_at(msg, UW2_MC_E_AGE, 0);
                    si_text(font, canvas, col11 + 9 + (int)strlen(nt) +
                                  lay.age_extra_cols,
                            right, lay.loyal_y, tpl, b, 1u);
                }
            }
            /* seven attributes: "%-12s%3d" (`DS:0xAC21`) and a short bar */
            tpl = (image != NULL && UW2_MC_DS_OFFSET + UW2_MC_DS_ATTRFMT < image_size)
                      ? (const char *)(image + UW2_MC_DS_OFFSET + UW2_MC_DS_ATTRFMT)
                      : "%-12s%3d";
            for (i = 0; i < UW2_MC_ATTRS; i++) {
                const char *nm = uw2_mc_table(image, image_size,
                                              UW2_MC_DS_ATTRNAMES, i);
                const uw2_si_arg a[2] = { UW2_SI_STR((nm != NULL) ? nm : "?"),
                                          UW2_SI_INT((int)c->attr[i]) };

                si_text(font, canvas, col2, right, lay.attr_y[i], tpl, a, 2u);
                uw2_mc_draw_short_bar(canvas, 640, 400, lay.bar_col[i],
                                      lay.bar_y[i], c->attr[i], UW2_MC_BAR_RED,
                                      UW2_MC_BAR_BLUE);
            }
            /* right column */
            if (c->mode != 0u) {
                if (c->is_protagonist) {
                    tpl = uw2_text_at(msg, UW2_MC_E_RANK, 0);
                    si_text(font, canvas, col20, right, lay.right_y[0], tpl, NULL,
                            0u);
                    if (c->rank != 0u) {
                        tpl = (image != NULL &&
                               UW2_MC_DS_OFFSET + UW2_MC_DS_RANKFMT < image_size)
                                  ? (const char *)(image + UW2_MC_DS_OFFSET +
                                                   UW2_MC_DS_RANKFMT)
                                  : "%s";
                        {
                            const char *rn = uw2_mc_table(image, image_size,
                                                          UW2_MC_DS_RANKNAMES,
                                                          c->rank);
                            const uw2_si_arg a[1] = {
                                UW2_SI_STR((rn != NULL) ? rn : "?")
                            };

                            si_text(font, canvas, col20 + 6, right, lay.right_y[0],
                                    tpl, a, 1u);
                        }
                    } else {
                        tpl = uw2_text_at(msg, UW2_MC_E_NONE, 0);
                        si_text(font, canvas, col20 + 6, right, lay.right_y[0], tpl,
                                NULL, 0u);
                    }
                } else {
                    tpl = uw2_text_at(msg, UW2_MC_E_WAGES, 0);
                    {
                        const uw2_si_arg a[1] = { UW2_SI_INT((int)c->wages) };

                        si_text(font, canvas, col20, right, lay.right_y[0], tpl, a,
                                1u);
                    }
                }
            }
            tpl = uw2_text_at(msg, UW2_MC_E_NAVLVL, 0);
            {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)c->nav_level) };

                si_text(font, canvas, col20, right, lay.right_y[1], tpl, a, 1u);
            }
            tpl = uw2_text_at(msg, UW2_MC_E_NAVEXP, 0);
            {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)c->nav_exp) };

                si_text(font, canvas, col23, right, lay.right_y[2], tpl, a, 1u);
            }
            tpl = uw2_text_at(msg, UW2_MC_E_BATLVL, 0);
            {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)c->battle_level) };

                si_text(font, canvas, col20, right, lay.right_y[3], tpl, a, 1u);
            }
            tpl = uw2_text_at(msg, UW2_MC_E_BATEXP, 0);
            {
                const uw2_si_arg a[1] = { UW2_SI_INT((int)c->battle_exp) };

                si_text(font, canvas, col23, right, lay.right_y[4], tpl, a, 1u);
            }
            /* "Skills " (907) and five skills: name in color 6 (908), and if bit
             * `0x10 >> i` of byte `sailor+0x28` is set — color 0 (909) */
            tpl = uw2_text_at(msg, UW2_MC_E_SKILLS, 0);
            si_text(font, canvas, col20, right, lay.right_y[5], tpl, NULL, 0u);
            for (i = 0; i < UW2_MC_SKILLS; i++) {
                const char *nm = uw2_mc_table(image, image_size,
                                              UW2_MC_DS_SKILLNAMES, i);
                const int y = lay.right_y[6] + (int)UW2_MC_LINE_STEP * (int)i;
                const int has = ((c->skills & (0x10u >> i)) != 0u) ? 1 : 0;
                const char *c6 = uw2_text_at(msg, has ? UW2_MC_E_COLOR0
                                                      : UW2_MC_E_COLOR6, 0);

                if (c6 != NULL) {
                    si_text(font, canvas, col21, right, y, c6, NULL, 0u);
                }
                tpl = uw2_text_at(msg, UW2_MC_E_SKILLNAME, 0);
                {
                    const uw2_si_arg a[1] = { UW2_SI_STR((nm != NULL) ? nm : "?") };

                    si_text(font, canvas, col21, right, y, tpl, a, 1u);
                }
            }
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Port screen: entering the city (file 0xE101 = image 0x8B01).             */
/* ------------------------------------------------------------------ */
/* Order — from code 0x8B01 (notes/findings/port-screen.md §1):
 *
 *   0x8B12  call 0x98B1   fade palette to black
 *   0x8B22  call 0x8754   ZA_DAT: clamp port to 100, 24 B record
 *   0x8B2C  view window from the harbor: left = x-12, top = y-13, limit 72
 *   0x8B8F  call 0x89E2   citizens (session 13: `uw2_citizen.c`)
 *   0x8B9D  DATA1.LZW record 6 — window tiles (loaded, not drawn yet)
 *   0x8BD9  call 0x8796   city loader: PORTCHIP + thresholds + PORTMAP
 *   0x8BDE  call 0x98B1   reveal
 *   0x8BE7  call 0x94ED   rendering
 *   0x8BF6  call 0x58B7   GRAPH.DAT record 3 frame (640x400)
 *
 * The 23x23 tile view is placed at (96, 8) — `0x5CCF`/`0x5CFA`.
 * Palette — time of day: `DS:0xA892 + 0x30*n` (0 night, 1 dawn, 2 day,
 * 3 sunset, 4 fog), default 2 (day, as right after entry).
 *
 * Slice 4 — PANEL (`0xD9DC`, image `0x83DC`): date/year/time/fame/gold,
 * port name and district, economy and price index; values — from the SAVE
 * SLOT (`uw2_save`), compass and tab hit tests — `DS:0xA984`. Module —
 * `port/uw2_portpanel.{h,c}`, checks — `work\port\portpaneltest.exe`.
 * `--panel off` leaves only the view (checking "the city screen did not shift"). */
/* --- BUILDINGS: entry, greeting and main menu (`0x1B330`, form 30) -------- */

/* `0x1B413`: `inc word [0x0E3E]` — player one cell down (no scrolling). */
static void city_bld_move_down(uw2_pm_player *p)
{
    if (p != NULL) {
        p->y += UW2_BLD_ENTER_Y_INC;
    }
}

/* Build the building state, greeting and menu (after successful entry).
 * All numbers — from code, see `uw2_building.h`. Returns 1 if the building
 * accepted the hero (greeting+menu), 0 — if a rejection message (reject). */
static int city_bld_setup(unsigned building, const uint8_t *image,
                          size_t image_size, uint8_t *slot, unsigned hero,
                          unsigned port, unsigned tick, unsigned tileset,
                          int have_fleet, int have_crew, int used_ships,
                          const uw2_text_bank *msg, const uw2_text_bank *msg2,
                          const uw2_text_bank *menubank,
                          uint32_t *rng,
                          unsigned *reject_msg, uw2_err *err)
{
    uw2_bld_state *st = &city_bld_st;
    const uint8_t *fame;
    const uint8_t *prot;
    unsigned npc_type = 0;
    int npc_contract = 0;
    int carlotta = 0;
    int other = 0;
    unsigned pub_idx = 0;

    memset(st, 0, sizeof *st);
    memset(city_bld_first, 0, sizeof city_bld_first);
    memset(city_bld_last, 0, sizeof city_bld_last);
    memset(city_bld_title, 0, sizeof city_bld_title);
    city_bld_text[0] = '\0';
    city_bld_mask = 0u;
    city_bld_cursor = 0;
    memset(&city_bld_menu, 0, sizeof city_bld_menu);
    if (reject_msg != NULL) {
        *reject_msg = 0u;
    }
    if (building >= UW2_BLD_COUNT || slot == NULL) {
        return 0;
    }
    city_bld_num = building;
    st->port = port;
    st->tick = tick;
    st->mosque = (tileset == UW2_BLD_MOSQUE_SET) ? 1 : 0;
    st->have_fleet = have_fleet ? 1 : 0;
    st->have_crew = have_crew ? 1 : 0;
    st->used_ships = used_ships;
    st->hero = hero;
    /* Port flags: `[0x13] & 7` — nation (slot +0x4F40 + 20·port). */
    st->port_nation = 0u;
    st->capital = uw2_bld_is_capital(slot, port);
    {
        const uint8_t *prec = slot + 0x4F40u + (size_t)port * 20u;

        st->port_nation = (unsigned)(prec[0x13] & 7u);
    }
    /* Hero-sailor record: slot +0x612 + 0x2A·hero; fame record:
     * slot +0x5B6 + 14·hero (word +0 — trade, byte +0xD — rank). */
    prot = slot + 0x0612u + (size_t)hero * 0x2Au;
    fame = slot + 0x05B6u + (size_t)hero * 0x0Eu;
    st->trade_fame =
        (unsigned)fame[0] | ((unsigned)fame[1] << 8);
    st->rank = (unsigned)fame[0x0Du];
    st->hero_flags28 = (unsigned)prot[0x28];
    st->hero_female = ((prot[0x29] & 0x10u) != 0u) ? 1 : 0;
    st->hero_nation = (unsigned)(prot[0x29] & 0x0Fu);
    /* [D] daily flags `DS:0xE34` = slot +0x0C: bit 0 — Pub "Recruit",
     * bit 1 — shipyard disabled. Cleared at midnight/Check In. */
    st->pub_full = ((slot[0x0Cu] & 0x01u) != 0u) ? 1 : 0;
    st->ban = ((slot[0x0Cu] & 0x02u) != 0u) ? 1 : 0;
    (void)snprintf(city_bld_first, sizeof city_bld_first, "%.9s",
                   (const char *)prot);
    (void)snprintf(city_bld_last, sizeof city_bld_last, "%.9s",
                   (const char *)(prot + 9));
    st->first_name = city_bld_first;
    st->last_name = city_bld_last;
    (void)uw2_bld_title(image, image_size, st->rank, city_bld_title,
                        sizeof city_bld_title);
    st->title = city_bld_title;
    /* Pub: bar specialty — port metarecord (+0x24) → DS:0x9A4 */
    if (port < UW2_SAVE_PORTMETA_COUNT) {
        pub_idx = (unsigned)slot[UW2_SAVE_OFS_PORTMETA +
                                 (size_t)port * UW2_SAVE_PORTMETA_SIZE + 0x24u];
    }
    st->pub_specialty = uw2_bld_pub_specialty(image, image_size, pub_idx);
    (void)uw2_bld_waitress(image, image_size, port, &carlotta, &other);
    st->pub_carlotta = carlotta;
    st->pub_waitress = other;
    st->npc_found = uw2_bld_npc_record(image, image_size, port, &npc_type,
                                       &npc_contract);
    st->npc_type = npc_type;
    st->npc_contract = npc_contract;
    /* Context of item actions and the entry check `0x1B472`..`0x1B4F9`
     * (before the handler: when `random(3)==0` and `random(100) > fame+0x14` —
     * 839/840 and the handler is NOT called). */
    memset(&city_bld_ba_ctx, 0, sizeof city_bld_ba_ctx);
    city_bld_ba_ctx.slot = slot;
    city_bld_ba_ctx.hero = hero;
    city_bld_ba_ctx.building = building;
    city_bld_ba_ctx.port = port;
    city_bld_ba_ctx.mosque = (unsigned)st->mosque;
    city_bld_ba_ctx.port_nation = st->port_nation;
    city_bld_ba_ctx.pray_flag = (building == 10u) ? 1 : 0;
    city_bld_ba_ctx.msg = msg;
    city_bld_ba_ctx.msg2 = msg2;
    city_bld_ba_ctx.image = image;
    city_bld_ba_ctx.image_size = image_size;
    city_bld_ba_ctx.rng = rng;
    city_bld_ba_ctx.menubank = menubank;
    city_bld_ba_ctx.data1_015 = city_market_buf.data;
    city_bld_ba_ctx.data1_015_size = city_market_buf.size;
    uw2_ba_reset(&city_bld_ba);
    city_bld_phase = 1;
    city_bld_entry = UW2_BA_ENTRY_NONE;
    {
        unsigned emsg = 0u;
        const int er = uw2_ba_entry_check(&city_bld_ba_ctx, &emsg);

        if (er != UW2_BA_ENTRY_NONE) {
            city_bld_entry = er;
            city_bld_phase = 0;
            (void)uw2_ba_entry_begin(&city_bld_ba, &city_bld_ba_ctx, er);
        }
    }
    /* rejection (Shipyard 249, Palace 84, NPC 933, Church/Mosque 90/802):
     * the message is shown by the same window `0x8D95`, NO menu, after a key
     * the building closes (`0x2D3D7`, `0x2B466`, `0x2ED21`) */
    {
        const unsigned rej = uw2_bld_reject(building, st);

        if (rej != 0u) {
            const char *tpl = (msg != NULL) ? uw2_text_at(msg, rej, 0) : NULL;
            size_t o = 0;

            if (tpl != NULL) {
                const char *p = tpl;

                if (*p == '|') {
                    const char *cl = strchr(p + 1, '|');

                    if (cl != NULL) {
                        p = cl + 1;
                        if (*p == '\n') {
                            p++;
                        }
                    }
                }
                while (*p != '\0' && o + 1u < sizeof city_bld_text) {
                    city_bld_text[o++] = *p++;
                }
            }
            city_bld_text[o] = '\0';
            if (reject_msg != NULL) {
                *reject_msg = rej;
            }
            city_bld_form = 1;
            return 2;
        }
    }
    /* greeting: text from MESSAGE.DAT with substitutions */
    (void)uw2_bld_greet_text(msg, building, st, city_bld_text,
                             sizeof city_bld_text);
    /* main menu: MENU.DAT record, show no more than `bl` items */
    {
        const unsigned rec = uw2_bld_menu_record(building);
        unsigned items = uw2_bld_menu_items(building);

        if (building == 7u && st->npc_type == 1u) {
            (void)uw2_portmenu_build_record(menubank, 25u, 4u, &city_bld_menu,
                                            err);
        } else if (!uw2_portmenu_build_record(menubank, rec, items,
                                              &city_bld_menu, err)) {
            return 0;
        }
        (void)items;
        city_bld_menu.tab = UW2_PORTMENU_FLEET;
        city_bld_menu.col = UW2_BLD_MENU_COL;
        city_bld_menu.y = UW2_BLD_MENU_Y;
        city_bld_menu.box_h = (city_bld_menu.items + 1u) * UW2_BLD_MENU_ROW;
    }
    city_bld_mask = uw2_bld_mask(building, st);
    city_bld_form = 1;
    return 1;
}

/* How many Used Ship records (slot +0x6E5C, 5 × 8 B) are non-empty (not 0xFF):
 * `0x2D403`..`0x2D42E` — if 0, "Used Ship" is unavailable (mask 2). */
static int city_bld_used_ships(const uint8_t *slot)
{
    int n = 0;

    if (slot == NULL) {
        return 0;
    }
    for (unsigned k = 0; k < 5u; k++) {
        if (slot[UW2_SAVE_OFS_USED_SHIP + k * 8u] != 0xFFu) {
            n++;
        }
    }
    return n;
}

/* Enter the building (after stepping onto the door): build state/text/menu.
 * Returns 1 — greeting+menu, 2 — rejection message (no menu),
 * 0 — failed (no slot/data). */
static int city_bld_enter(unsigned b, const uw2_save *save, unsigned slot,
                          const uint8_t *image, size_t image_size,
                          unsigned port, unsigned tick, unsigned tileset,
                          int have_fleet, int have_crew,
                          const uw2_text_bank *msg, const uw2_text_bank *msg2,
                          const uw2_text_bank *menubank, uint32_t *rng,
                          unsigned *reject_msg, uw2_err *err)
{
    uint8_t *sb;
    unsigned hero_no = 0;
    unsigned rej = 0u;
    int rc;

    if (save == NULL || save->data == NULL || slot >= UW2_SAVE_SLOTS ||
        !uw2_save_protagonist(save, slot, &hero_no)) {
        return 0;
    }
    sb = save->data + UW2_SAVE_HEADER + (size_t)slot * UW2_SAVE_SLOT_SIZE;
    rc = city_bld_setup(b, image, image_size, sb, hero_no, port, tick, tileset,
                        have_fleet, have_crew, city_bld_used_ships(sb), msg,
                        msg2, menubank, rng, &rej, err);
    if (rc == 0) {
        city_bld_form = 0;
        return 0;
    }
    if (reject_msg != NULL) {
        *reject_msg = rej;
    }
    return rc;
}

/* Text with cursor color (column/row — as `0x44CE`+`0x41C7`/`0x4977`). */
static void city_bld_text_at(const uw2_font *font, uint8_t *canvas, int col,
                             int y, uint8_t color, const char *s)
{
    uw2_text_cursor cur;

    if (font == NULL || s == NULL) {
        return;
    }
    uw2_text_cursor_init(&cur, col, 80, 16, col, y);
    cur.color = (int)color;
    (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, s);
}

/* Lodge Port Info (`0x2EA96`): `GRAPH.DAT` 22 card at (104,136)
 * (`0xFC4:0xB592` → `0x207D2`), "Support" at (35,152) in color 1, six lines
 * `%-14s %3d%%` in column 21 with y=(11+i)·16 in color 0, "Ally" in column 46
 * (color 2) for the nation `[port+0x13]&7`. Support — slot metarecord
 * `+0x5968 + 0x25·port + 8 + nation`. */
static int city_bld_port_info_view(uint8_t *canvas, const char *art_path,
                                   const uw2_font *font, int diag)
{
    const uint8_t *image = city_bld_ba_ctx.image;
    const size_t image_size = city_bld_ba_ctx.image_size;
    uint8_t *card = NULL;
    int cw = 0;
    int ch = 0;
    uw2_err err = {{0}};
    unsigned sup[6];
    unsigned i;

    if (canvas == NULL) {
        return 0;
    }
    if (art_path != NULL &&
        load_graph_record_idx(art_path, 22, &card, &cw, &ch, &err) &&
        card != NULL) {
        for (int y = 0; y < ch; y++) {
            for (int x = 0; x < cw; x++) {
                const int px = 104 + x;
                const int py = 136 + y;

                if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                    canvas[(size_t)py * 640u + (size_t)px] =
                        card[(size_t)y * (size_t)cw + (size_t)x];
                }
            }
        }
    }
    for (i = 0u; i < 6u; i++) {
        sup[i] = uw2_ba_lodge_support(city_bld_ba_ctx.slot,
                                      city_bld_ba_ctx.port, i);
    }
    if (font != NULL) {
        const char *label =
            uw2_ba_ds_cstr(image, image_size, UW2_BA_DS_SUPPORT_LABEL);
        const char *fmt =
            uw2_ba_ds_cstr(image, image_size, UW2_BA_DS_SUPPORT_FMT);
        const char *ally =
            uw2_ba_ds_cstr(image, image_size, UW2_BA_DS_ALLY);

        if (label != NULL) {
            city_bld_text_at(font, canvas, 35, 152, 1u, label);
        }
        for (i = 0u; i < 6u; i++) {
            const char *nm = uw2_ba_order_name(image, image_size, i);
            char buf[64];
            const int y = (int)((11u + i) * 16u);

            if (fmt != NULL) {
                (void)snprintf(buf, sizeof buf, fmt,
                               (nm != NULL) ? nm : "", (int)sup[i]);
            } else {
                (void)snprintf(buf, sizeof buf, "%-14s %3d%%",
                               (nm != NULL) ? nm : "", (int)sup[i]);
            }
            city_bld_text_at(font, canvas, 21, y, 0u, buf);
            if (i == (city_bld_ba_ctx.port_nation & 7u) && ally != NULL) {
                city_bld_text_at(font, canvas, 46, y, 2u, ally);
            }
        }
    }
    if (diag) {
        printf("port: Port Info: port %u, nation %u, Support: %u %u %u %u %u %u\n",
               city_bld_ba_ctx.port, city_bld_ba_ctx.port_nation & 7u,
               sup[0], sup[1], sup[2], sup[3], sup[4], sup[5]);
        fflush(stdout);
    }
    free(card);
    return 1;
}

/* Submenu from names (Guild Country Info: 6 nations `DS:0xA2C`, `0xB4A4` with
 * col=60, y=104, bl=6, arg=pointer table). The port draws it with the same
 * `uw2_portmenu_draw` via a temporary bank of six strings. */
static unsigned city_bld_choice_count(void)
{
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_GUILD) {
        return 6u;
    }
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_GOSSIP) {
        return UW2_BA_GOSSIP_ITEMS;
    }
    return city_bld_ba.choice_items;
}

static unsigned city_bld_choice_record(void)
{
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_GOSSIP) {
        return UW2_BA_MENU_GOSSIP;
    }
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_MENU) {
        return city_bld_ba.choice_record;
    }
    return 0u;
}

static const char *city_bld_choice_name(const uw2_text_bank *menubank,
                                        unsigned i)
{
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_GUILD ||
        city_bld_ba.choice_kind == UW2_BA_CHOICE_ORDER) {
        return uw2_ba_order_name(city_bld_ba_ctx.image,
                                 city_bld_ba_ctx.image_size, i);
    }
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_LABELS) {
        return (i < UW2_BA_LIST_LABELS) ? city_bld_ba.list_labels[i] : NULL;
    }
    if (menubank == NULL) {
        return NULL;
    }
    return uw2_text_at(menubank, city_bld_choice_record(), i);
}

static unsigned city_bld_choice_width(const uw2_text_bank *menubank)
{
    const unsigned n = city_bld_choice_count();
    unsigned w = 0u;
    unsigned i;

    for (i = 0u; i < n; i++) {
        const char *nm = city_bld_choice_name(menubank, i);
        const unsigned l = (nm != NULL) ? (unsigned)strlen(nm) : 0u;

        if (l > w) {
            w = l;
        }
    }
    return w;
}

static void city_bld_choice_pm(const uw2_text_bank *menubank,
                               uw2_portmenu *pm)
{
    const unsigned items = city_bld_choice_count();

    memset(pm, 0, sizeof *pm);
    pm->tab = UW2_PORTMENU_FLEET;
    pm->record = city_bld_choice_record();
    pm->y = 104u;
    pm->col = 60u;
    pm->width = city_bld_choice_width(menubank);
    pm->items = items;
    pm->box_h = (items + 1u) * UW2_PORTMENU_ROW_STEP;
}

static int city_bld_choice_draw(uint8_t *canvas, const uw2_font *font,
                                const uw2_panel_tiles *tiles,
                                const uw2_text_bank *menubank, int cursor)
{
    char buf[256];
    size_t off = 0u;
    uw2_text_str strs[12];
    uw2_text_record rec;
    uw2_text_bank bank;
    uw2_portmenu pm;
    unsigned i;
    const unsigned n = city_bld_choice_count();

    if (canvas == NULL) {
        return 0;
    }
    if (city_bld_ba.choice_kind == UW2_BA_CHOICE_GOSSIP ||
        city_bld_ba.choice_kind == UW2_BA_CHOICE_MENU) {
        if (menubank == NULL) {
            return 0;
        }
        city_bld_choice_pm(menubank, &pm);
        return (uw2_portmenu_draw(font, tiles, canvas, 640, 400, menubank,
                                  &pm, cursor, city_bld_ba.choice_mask) > 0u)
                   ? 1
                   : 0;
    }
    memset(&bank, 0, sizeof bank);
    memset(&rec, 0, sizeof rec);
    memset(strs, 0, sizeof strs);
    for (i = 0u; i < n && i < 12u; i++) {
        const char *nm = city_bld_choice_name(menubank, i);
        size_t l = (nm != NULL) ? strlen(nm) : 0u;

        if (off + l + 1u > sizeof buf) {
            l = (sizeof buf > off + 1u) ? (sizeof buf - off - 1u) : 0u;
        }
        if (l != 0u) {
            memcpy(buf + off, nm, l);
        }
        buf[off + l] = '\0';
        strs[i].off = (uint32_t)off;
        strs[i].len = (uint32_t)l;
        off += l + 1u;
    }
    rec.index = 0;
    rec.first = 0u;
    rec.count = n;
    rec.offset = 0u;
    rec.size = (uint32_t)off;
    bank.data.data = (uint8_t *)buf;
    bank.data.size = off;
    bank.data.cap = 0u;
    bank.recs = &rec;
    bank.rec_count = 1u;
    bank.strs = strs;
    bank.str_count = n;
    city_bld_choice_pm(menubank, &pm);
    return (uw2_portmenu_draw(font, tiles, canvas, 640, 400, &bank, &pm,
                              cursor, city_bld_ba.choice_mask) > 0u)
               ? 1
               : 0;
}

/* Screen text with opaque background (in the game `ESC B7`): each 8×16 cell
 * is filled with the background color, then the glyph. */
static void city_bld_screen_text(const uw2_font *font, uint8_t *canvas,
                                 int col, int y, uint8_t fg, uint8_t bg,
                                 const char *s)
{
    if (canvas == NULL || s == NULL) {
        return;
    }
    for (; *s != '\0'; s++, col++) {
        for (int yy = 0; yy < 16; yy++) {
            for (int xx = 0; xx < 8; xx++) {
                const int px = col * 8 + xx;
                const int py = y + yy;

                if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                    canvas[(size_t)py * 640u + (size_t)px] = bg;
                }
            }
        }
        if (font != NULL && (unsigned char)*s > 0x20u &&
            (unsigned char)*s < 0x7Fu) {
            uw2_font_draw_char_index(font, canvas, 640, 400, col * 8, y,
                                     (unsigned char)*s, fg);
        }
    }
}

static void city_bld_blit_graph(uint8_t *canvas, const char *art_path,
                                int record, int x0, int y0)
{
    uint8_t *fr = NULL;
    int w = 0;
    int h = 0;
    uw2_err err = {{0}};

    if (canvas == NULL || art_path == NULL) {
        return;
    }
    if (load_graph_record_idx(art_path, record, &fr, &w, &h, &err) &&
        fr != NULL) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                const int px = x0 + x;
                const int py = y0 + y;

                if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                    canvas[(size_t)py * 640u + (size_t)px] =
                        fr[(size_t)y * (size_t)w + (size_t)x];
                }
            }
        }
    }
    free(fr);
}

/* Guild Country Info, screen `0x2D99D`: GRAPH.DAT 22 card at (104,136),
 * Profit %5d / Friendship (stored − 100, color 1/2/0), Relations (stored
 * − 30) for the five other nations, A (0x20) / B (0x10) in columns 42/51. */
static int city_bld_guild_view(uint8_t *canvas, const char *art_path,
                               const uw2_font *font, int diag)
{
    const uint8_t *slot = city_bld_ba_ctx.slot;
    const unsigned nation = city_bld_ba.nation;
    const int profit = (int)(int16_t)uw2_ba_country_word(slot, nation, 0u);
    const unsigned rep = (slot != NULL)
                             ? uw2_ba_fame_nation(slot, city_bld_ba_ctx.hero,
                                                  nation)
                             : 0u;
    int row = 0;

    if (canvas == NULL || slot == NULL) {
        return 0;
    }
    city_bld_blit_graph(canvas, art_path, 22, 104, 136);
    if (font != NULL) {
        char vbuf[24];
        char namebuf[24];

        city_bld_screen_text(font, canvas, 18, 144, 1u, 7u, "Profit");
        city_bld_screen_text(font, canvas, 24, 144, 0u, 7u, "    ");
        (void)snprintf(vbuf, sizeof vbuf, "%5d", profit);
        city_bld_screen_text(font, canvas, 28, 144, 0u, 7u, vbuf);
        city_bld_screen_text(font, canvas, 33, 144, 0u, 7u, "     ");
        city_bld_screen_text(font, canvas, 38, 144, 1u, 7u, "Friendship");
        if (rep < 100u) {
            const unsigned v = 100u - rep;

            if (v < 10u) {
                (void)snprintf(vbuf, sizeof vbuf, "     -%u", v);
            } else if (v < 100u) {
                (void)snprintf(vbuf, sizeof vbuf, "    -%2u", v);
            } else {
                (void)snprintf(vbuf, sizeof vbuf, "   -%3u", v);
            }
            city_bld_screen_text(font, canvas, 48, 144, 2u, 7u, vbuf);
        } else {
            (void)snprintf(vbuf, sizeof vbuf, "    %3u", rep - 100u);
            city_bld_screen_text(font, canvas, 48, 144, 0u, 7u, vbuf);
        }
        city_bld_screen_text(font, canvas, 27, 176, 1u, 7u, "Relations");
        city_bld_screen_text(font, canvas, 38, 176, 1u, 7u,
                             "Alliance/Blockade");
        for (unsigned i = 0u; i < 6u; i++) {
            const char *nm;
            const int y = 192 + row * 16;
            const unsigned stored =
                uw2_ba_country_byte(slot, nation, 0x0Bu + i);
            const unsigned status =
                uw2_ba_country_byte(slot, nation, 0x12u + i);

            if (i == nation) {
                continue;
            }
            row++;
            nm = uw2_ba_order_name(city_bld_ba_ctx.image,
                                   city_bld_ba_ctx.image_size, i);
            (void)snprintf(namebuf, sizeof namebuf, "%-8s  ",
                           (nm != NULL) ? nm : "");
            city_bld_screen_text(font, canvas, 18, y, 0u, 7u, namebuf);
            if (stored < 30u) {
                const unsigned v = 30u - stored;

                if (v < 10u) {
                    (void)snprintf(vbuf, sizeof vbuf, "   -%u", v);
                } else if (v < 100u) {
                    (void)snprintf(vbuf, sizeof vbuf, "  -%2u", v);
                } else if (v < 1000u) {
                    (void)snprintf(vbuf, sizeof vbuf, " -%3u", v);
                } else {
                    (void)snprintf(vbuf, sizeof vbuf, "-%4u", v);
                }
                city_bld_screen_text(font, canvas, 28, y, 2u, 7u, vbuf);
            } else {
                (void)snprintf(vbuf, sizeof vbuf, " %4u", stored - 30u);
                city_bld_screen_text(font, canvas, 28, y, 0u, 7u, vbuf);
            }
            if ((status & 0x20u) != 0u) {
                city_bld_screen_text(font, canvas, 42, y, 0u, 7u, "A");
            }
            if ((status & 0x10u) != 0u) {
                city_bld_screen_text(font, canvas, 51, y, 0u, 7u, "B");
            }
        }
    }
    if (diag) {
        printf("port: Guild Country Info: nation %u, profit %d, friendship %u "
               "(display %d), target %u, port %u\n",
               nation, profit, rep, (int)rep - 100,
               uw2_ba_country_byte(slot, nation, 2u),
               uw2_ba_country_byte(slot, nation, 4u));
        fflush(stdout);
    }
    return 1;
}

/* Fortune Mates: list of type 9 (`0xFC4:0x5904` with `0x89`, MENU.DAT record 47
 * "Mate"); drawn by the same functions as the general list, but rows are built
 * from the raw slot (`uw2_lst_row_get_slot`). */
static int city_bld_mates_list_draw(uint8_t *canvas, const char *dir,
                                    const uw2_font *font,
                                    const uw2_text_bank *menu, int diag)
{
    const unsigned type = city_bld_ba.list_type;
    const unsigned count = city_bld_ba.list_count;
    const char *label = city_bld_ba.list_labeled
                            ? "Market"
                            : ((type == UW2_BA_LIST_TYPE_MATES) ? "Mates"
                                                                : "Gossip");
    uw2_lst_geom g;
    uw2_lst_sel sel;
    uw2_lst_scroll sc;
    uw2_buf rec;
    int rects[3][5];
    unsigned nrects = 0;
    char title[64];
    char pad[8];

    if (canvas == NULL || count == 0u) {
        return 0;
    }
    city_lst_live_get(city_bld_ba_ctx.image, city_bld_ba_ctx.image_size);
    if (!uw2_lst_live_geom(&city_lst_live, type, count, &g)) {
        return 0;
    }
    sel.cursor = city_bld_ba.list_cursor;
    sel.scroll = city_bld_ba.list_scroll;
    if (g.rows > 0u && sel.cursor + 1u > g.rows) {
        sel.cursor = g.rows - 1u;
    }
    g.scroll = sel.scroll;
    g.first_row = sel.scroll;
    xf_fill_cols(canvas, g.field_col, g.field_y, g.field_w, g.field_h,
                 (uint8_t)UW2_TC_FIELD_COLOR);
    memset(&rec, 0, sizeof rec);
    if (city_list_record_load(dir, &rec) &&
        uw2_lst_frame_draw(canvas, 640, 400, rec.data, rec.size, &g) &&
        diag) {
        printf("port: list %s — frame: type %u field %d,%d,%d,%d\n", label,
               type, g.field_col, g.field_y, g.field_w, g.field_h);
    }
    if (uw2_lst_title(menu, type, title, sizeof title) != NULL && font != NULL) {
        const int tcol = uw2_lst_title_col(&g, title);

        si_text(font, canvas, tcol, (int)g.text_right,
                (int)g.v1 + (int)UW2_LST_TITLE_Y_ADD, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(title) }, 1u);
        if (diag) {
            printf("port: list %s — title «%s» at (%d,%d)\n", label,
                   title, tcol, (int)g.v1 + (int)UW2_LST_TITLE_Y_ADD);
        }
    }
    nrects = uw2_lst_scroll_get(&g, count, sel.scroll, &sc, rects);
    (void)uw2_lst_scroll_draw(canvas, 640, 400, &sc, rects, nrects);
    (void)uw2_lst_cursor_draw(canvas, 640, 400, &g, sel.cursor);
    uw2_buf_free(&rec);
    if (font == NULL) {
        return 1;
    }
    for (unsigned i = 0u; i < g.rows; i++) {
        uw2_lst_row row;
        const int y = (int)g.y + (int)UW2_LST_ROW_H * (int)i;
        size_t padn = 0u;

        if (sel.scroll + i >= count) {
            break;
        }
        if (city_bld_ba.list_labeled) {
            /* [D] market: ready-made row labels (goods/ships/categories) */
            const char *lt =
                city_bld_ba.list_labels[sel.scroll + i];

            si_text(font, canvas, (int)g.col, (int)g.text_right, y, "%s",
                    (const uw2_si_arg[1]){ UW2_SI_STR(lt) }, 1u);
            continue;
        }
        memset(&row, 0, sizeof row);
        if (!uw2_lst_row_get_slot(type,
                                  city_bld_ba.list_ids[sel.scroll + i],
                                  city_bld_ba_ctx.slot,
                                  city_bld_ba_ctx.hero, city_bld_ba_ctx.image,
                                  city_bld_ba_ctx.image_size, &row)) {
            continue;
        }
        si_text(font, canvas, (int)g.col, (int)g.text_right, y, "%s",
                (const uw2_si_arg[1]){ UW2_SI_STR(row.text) }, 1u);
        while (row.len + padn < g.width_cols && padn + 1u < sizeof pad) {
            pad[padn++] = ' ';
        }
        pad[padn] = '\0';
        if (padn > 0u) {
            si_text(font, canvas, (int)g.col + (int)row.len,
                    (int)g.text_right, y, "%s",
                    (const uw2_si_arg[1]){ UW2_SI_STR(pad) }, 1u);
        }
    }
    if (diag) {
        printf("port: list %s — type %u, entries %u, cursor %u, v4 %u, "
               "column %u, y %u, width %u, rows %u\n",
               label, type, count, sel.cursor, sel.scroll, g.col, g.y,
               g.width_cols, g.rows);
    }
    return 1;
}

/* [D] Market table on the `GRAPH.DAT` 22 parchment (104,136) — Market Rate:
 * heading 379 and rows "good / asking / paying". Column geometry and
 * exact y — [G] (functional screen doc-first); data — from uw2_market. */
static void city_bld_market_view(uint8_t *canvas, const char *art_path,
                                 const uw2_font *font, int diag)
{
    const uw2_mk_state *m = &city_bld_ba.mk;
    uint8_t *card = NULL;
    int cw = 0;
    int ch = 0;
    uw2_err err = {{0}};
    unsigned i;

    if (canvas == NULL || !m->view_valid) {
        return;
    }
    if (art_path != NULL &&
        load_graph_record_idx(art_path, 22, &card, &cw, &ch, &err) &&
        card != NULL) {
        for (int y = 0; y < ch; y++) {
            for (int x = 0; x < cw; x++) {
                const int px = 104 + x;
                const int py = 136 + y;

                if (px >= 0 && px < 640 && py >= 0 && py < 400) {
                    canvas[(size_t)py * 640u + (size_t)px] =
                        card[(size_t)y * (size_t)cw + (size_t)x];
                }
            }
        }
    }
    if (font != NULL) {
        if (m->view_header[0] != '\0') {
            city_bld_text_at(font, canvas, 20, 144, 1u, m->view_header);
        }
        for (i = 0u; i < m->view_rows_n && i < UW2_MK_MAX_ROWS; i++) {
            city_bld_text_at(font, canvas, 20, 168 + 24 * (int)i, 0u,
                             m->view_rows[i]);
        }
    }
    if (diag) {
        printf("port: market: category table %u, rows %u, title «%s»\n",
               m->rate_cat, m->view_rows_n, m->view_header);
        fflush(stdout);
    }
    free(card);
}

/* Draw the building: KAO portrait (104,16) (`0x8D4E` → `0x58B7`), greeting
 * window (30,8) 30 columns × 0x80 (`0x8D95` → `0x707B`) with text from
 * column 32 through 56, and main menu (60,104) (`0xFC4:0xB4A4`). */
static void city_bld_draw(uint8_t *canvas, const char *dir,
                          const char *art_path,
                          const uw2_font *font, const uw2_panel_tiles *tiles,
                          const uw2_text_bank *menubank, int diag)
{
    uw2_dlg_rect box;
    const unsigned kao = uw2_bld_vendor_kao(city_bld_num, &city_bld_st);

    if (canvas == NULL || !city_bld_form) {
        return;
    }
    /* portrait: `0x8D4E` → `0x58B7(0x68, 0x10, building+6)` = (104,16) */
    (void)kao_blit_record(canvas, 640, 400, dir, kao, (int)0x68, (int)0x10);
    /* greeting window: `0x8D95` → `0x707B(ax=0x1E, dx=8, bx=0x1E, 0, 0x80)` */
    box.x = 30;
    box.y = 8;
    box.w = 30;
    box.h = 0x80;
    if (tiles != NULL) {
        (void)uw2_panel_draw(canvas, 640, 400, tiles, &box);
    }
    /* text: column 32, boundary 56 (`[0x87F8]`/`[0x87FA]`). While the entry/action
     * step is in progress — the text of that step (`0x8D95` writes into the same window). */
    {
        const char *txt = NULL;

        if (city_bld_ba.active && city_bld_ba.kind != UW2_BA_KIND_VIEW) {
            txt = city_bld_ba.text;
        } else if (city_bld_ba.active &&
                   city_bld_ba.kind == UW2_BA_KIND_VIEW &&
                   city_bld_ba.view == UW2_BA_VIEW_MARKET) {
            txt = city_bld_ba.text;
        } else if (city_bld_phase == 1) {
            txt = city_bld_text;
        }
        if (font != NULL && txt != NULL && txt[0] != '\0') {
            uw2_text_cursor cur;

            uw2_text_cursor_init(&cur, 32, 56, UW2_TEXT_LINE_HEIGHT, 32, 24);
            (void)uw2_font_draw_text_index(font, canvas, 640, 400, &cur, txt);
        }
    }
    /* main menu `0xFC4:0xB4A4` (col 60, y 104): before the handler (phase 0)
     * it does not exist yet */
    if (city_bld_phase == 1 && menubank != NULL && city_bld_menu.items > 0u &&
        !(city_bld_ba.active && city_bld_ba.kind == UW2_BA_KIND_CHOICE)) {
        (void)uw2_portmenu_draw(font, tiles, canvas, 640, 400, menubank,
                                &city_bld_menu, city_bld_cursor, city_bld_mask);
    }
    if (city_bld_phase == 1 && city_bld_ba.active &&
        city_bld_ba.kind == UW2_BA_KIND_CHOICE) {
        (void)city_bld_choice_draw(canvas, font, tiles, menubank,
                                   city_bld_choice_cursor);
    }
    /* [D] market: parchment table (Market Rate) — below the category list
     * and as a standalone VIEW step */
    if (city_bld_phase == 1 && city_bld_ba.mk.active &&
        city_bld_ba.mk.view_valid &&
        (city_bld_ba.kind == UW2_BA_KIND_LIST ||
         city_bld_ba.kind == UW2_BA_KIND_VIEW)) {
        city_bld_market_view(canvas, art_path, font, diag);
    }
    if (city_bld_phase == 1 && city_bld_ba.active &&
        city_bld_ba.kind == UW2_BA_KIND_LIST) {
        (void)city_bld_mates_list_draw(canvas, dir, font, menubank, diag);
    }
    if (city_bld_phase == 1 && city_bld_ba.active &&
        city_bld_ba.kind == UW2_BA_KIND_VIEW &&
        city_bld_ba.view == UW2_BA_VIEW_PORTINFO) {
        (void)city_bld_port_info_view(canvas, art_path, font, diag);
    }
    if (city_bld_phase == 1 && city_bld_ba.active &&
        city_bld_ba.kind == UW2_BA_KIND_VIEW &&
        city_bld_ba.view == UW2_BA_VIEW_GUILD_COUNTRY) {
        (void)city_bld_guild_view(canvas, art_path, font, diag);
    }
    /* YES/NO question (`0xFC4:0x4529`): GRAPH.DAT record 0 frame under the window
     * text (columns 32..56, y = 60 — after two lines of question 299); default
     * choice YES (`0x1978E`). */
    if (city_bld_phase == 1 && city_bld_ba.active &&
        city_bld_ba.kind == UW2_BA_KIND_YN) {
        uw2_yesno ask;
        uint8_t *art = NULL;
        int aw = 0;
        int ah = 0;
        uw2_err err = {{0}};

        uw2_yesno_init(&ask, 312, 60);
        ask.choice = (city_bld_yn_choice == 0) ? UW2_YESNO_HIT_YES
                                               : UW2_YESNO_HIT_NO;
        if (art_path != NULL &&
            load_graph_record_idx(art_path, 0, &art, &aw, &ah, &err) &&
            art != NULL) {
            (void)uw2_yesno_draw(canvas, 640, 400, art, aw, ah, &ask);
        }
        free(art);
    }
    if (diag) {
        printf("building %u «%s»: KAO %u, menu rec %u, items %u, mask 0x%02X, "
               "cursor %d, text «%s»\n",
               city_bld_num, uw2_portmap_building_name(city_bld_num), kao,
               city_bld_menu.record, city_bld_menu.items, city_bld_mask,
               city_bld_cursor, city_bld_text);
        printf("building %u action: phase %d, input %d, mode %d, item %u, step %d, "
               "view %d, message %u, limit %lu, gold %lu, score %ld, luck %u, "
               "text «%s»\n",
               city_bld_num, city_bld_phase, city_bld_entry, city_bld_ba.mode,
               city_bld_ba.item, city_bld_ba.step, city_bld_ba.kind,
               city_bld_ba.msg, (unsigned long)city_bld_ba.input_max,
               (unsigned long)((city_bld_ba_ctx.slot != NULL)
                                   ? uw2_ba_gold(city_bld_ba_ctx.slot)
                                   : 0u),
               (long)((city_bld_ba_ctx.slot != NULL)
                          ? uw2_ba_account(city_bld_ba_ctx.slot)
                          : 0),
               (city_bld_ba_ctx.slot != NULL)
                   ? uw2_ba_luck(city_bld_ba_ctx.slot, city_bld_ba_ctx.hero)
                   : 0u,
               city_bld_ba.active ? city_bld_ba.text : "");
        fflush(stdout);
    }
}

/* Print the current step of the building action (message number, text, view). */
static void city_bld_ba_log(void)
{
    if (!city_bld_ba.active) {
        return;
    }
    printf("port: building %u action: mode %d, item %u, step %d, view %d, "
           "message %u «%s»%s\n",
           city_bld_num, city_bld_ba.mode, city_bld_ba.item, city_bld_ba.step,
           city_bld_ba.kind, city_bld_ba.msg, city_bld_ba.text,
           (city_bld_ba.kind == UW2_BA_KIND_NUM)
               ? " (input)"
               : ((city_bld_ba.kind == UW2_BA_KIND_VIEW)
                      ? " (screen)"
                      : ((city_bld_ba.kind == UW2_BA_KIND_YN)
                              ? " (yes/no)"
                              : ((city_bld_ba.kind == UW2_BA_KIND_CHOICE)
                                     ? " (choice)"
                                     : ((city_bld_ba.kind == UW2_BA_KIND_LIST)
                                            ? " (list)"
                                            : ((city_bld_ba.kind ==
                                                UW2_BA_KIND_TEXT)
                                                   ? " (name entry)"
                                                   : ""))))));
    fflush(stdout);
}

static void city_bld_ba_outcome(int out, int *form_open);

/* Select a building menu item (like Enter/LMB). 1 — action carried over and
 * started, 0 — unavailable or not carried over yet. Check In [D] closes the
 * building immediately (`close_now`), like "Check In leaves the loop". */
static int city_bld_pick(unsigned item, const uw2_text_bank *menubank,
                         int *form_open)
{
    const char *it = NULL;

    if (item >= city_bld_menu.items) {
        return 0;
    }
    if ((city_bld_mask & (1u << item)) != 0u) {
        printf("port: building %u «%s» — item %u unavailable (mask 0x%02X)\n",
               city_bld_num, uw2_portmap_building_name(city_bld_num), item,
               city_bld_mask);
        fflush(stdout);
        return 0;
    }
    if (menubank != NULL) {
        it = uw2_text_at(menubank, city_bld_menu.record, (size_t)item);
    }
    if (uw2_ba_item_begin(&city_bld_ba, &city_bld_ba_ctx, item)) {
        city_bld_yn_choice = 0;
        city_bld_choice_cursor = 0;
        city_bld_list_auto_used = 0;
        printf("port: building %u «%s» — selected item %u «%s»: message %u%s\n",
               city_bld_num, uw2_portmap_building_name(city_bld_num), item,
               (it != NULL) ? it : "?", city_bld_ba.msg,
               (city_bld_ba.kind == UW2_BA_KIND_NUM)
                   ? " (input)"
                   : ((city_bld_ba.kind == UW2_BA_KIND_VIEW)
                          ? " (screen)"
                          : ((city_bld_ba.kind == UW2_BA_KIND_YN)
                                 ? " (yes/no)"
                                 : ((city_bld_ba.kind == UW2_BA_KIND_CHOICE)
                                        ? " (choice)"
                                        : ((city_bld_ba.kind ==
                                             UW2_BA_KIND_LIST)
                                               ? " (list)"
                                               : "")))));
        fflush(stdout);
        city_bld_ba_log();
        if (city_bld_ba.close_now) {
            city_bld_ba.close_now = 0;
            city_bld_ba_outcome(UW2_BA_OUT_CLOSE, form_open);
        }
        return 1;
    }
    printf("port: building %u «%s» — selected item %u «%s» "
           "(item action not ported)\n",
           city_bld_num, uw2_portmap_building_name(city_bld_num), item,
           (it != NULL) ? it : "?");
    fflush(stdout);
    uw2_ba_reset(&city_bld_ba);
    return 0;
}

/* Apply the outcome of the action step (after advance/input/cancel). */
static void city_bld_ba_outcome(int out, int *form_open)
{
    if (city_bld_ba.kind == UW2_BA_KIND_CHOICE &&
        city_bld_ba.choice_epoch != city_bld_choice_seen) {
        city_bld_choice_seen = city_bld_ba.choice_epoch;
        city_bld_choice_cursor = 0;
    }
    if (out == UW2_BA_OUT_GREETING) {
        city_bld_phase = 1;
        printf("port: building %u — warning 838 cleared, greeting+menu\n",
               city_bld_num);
        fflush(stdout);
        return;
    }
    if (out == UW2_BA_OUT_CLOSE) {
        *form_open = 0;
        city_bld_form = 0;
        city_bld_phase = 0;
        printf("port: building %u closed\n", city_bld_num);
        fflush(stdout);
        return;
    }
    if (out == UW2_BA_OUT_DONE) {
        city_bld_phase = 1;
        return;
    }
    (void)city_bld_ba_log();
}

/* Auto-run action steps (--building-run): messages — by key, number —
 * from --building-amount; without an amount, a numeric step stops the run. */
static void city_bld_autorun(int *form_open)
{
    int guard;

    for (guard = 0; guard < 64 && city_bld_ba.active; guard++) {
        int out;

        if (city_bld_ba.kind == UW2_BA_KIND_YN) {
            if (city_bld_yn_auto < 0) {
                break;
            }
            out = uw2_ba_answer(&city_bld_ba, &city_bld_ba_ctx,
                                city_bld_yn_auto);
        } else if (city_bld_ba.kind == UW2_BA_KIND_CHOICE) {
            if (city_bld_choice_auto < 0) {
                break;
            }
            out = uw2_ba_choose(&city_bld_ba, &city_bld_ba_ctx,
                                city_bld_choice_auto);
        } else if (city_bld_ba.kind == UW2_BA_KIND_LIST) {
            if (city_bld_list_auto < 0 || city_bld_list_auto_used) {
                break;
            }
            city_bld_list_auto_used = 1;
            out = uw2_ba_list_select(&city_bld_ba, &city_bld_ba_ctx,
                                     city_bld_list_auto);
        } else if (city_bld_ba.kind == UW2_BA_KIND_NUM) {
            if (!city_bld_amount_set ||
                city_bld_amount > (unsigned long)city_bld_ba.input_max) {
                break;
            }
            out = uw2_ba_input(&city_bld_ba, &city_bld_ba_ctx,
                               (uint32_t)city_bld_amount);
        } else {
            out = uw2_ba_advance(&city_bld_ba, &city_bld_ba_ctx);
        }
        if (out == UW2_BA_OUT_STILL) {
            if (city_bld_ba.active) {
                city_bld_ba_log();
            }
            continue;
        }
        city_bld_ba_outcome(out, form_open);
        break;
    }
}

static int run_city(const char *dir, unsigned port, const char *exe_path,
                    const char *art_path, int art_record, int palette_index,
                    int scale, int want_window, const char *dump_path,
                    const char *walk_script, int want_panel, int save_slot,
                    const char *save_path, int tick_override, int stand_x,
                    int stand_y, int tab_open, int citizens_on, int town_frames,
                    uint32_t rng_seed, int save_write_slot, const char *save_out_path,
                    int want_fleet_info, int want_ship_info, int want_form,
                    int want_mate_info, int want_hero_info, int want_crew_list,
                    int want_assign_crew, int want_scrap,
                    int want_transfer_cargo, int want_change_captain,
                    int want_change_duty, int want_transfer_crew,
                    int want_rations, int want_rearrange, int want_cargo_info,
                    int want_log_goods, int want_wages, int want_journal,
                    int want_journal_page, const char *want_journal_pick,
                    int want_journal_diag, int want_discovery, int want_items,
                    int want_chart, int want_portmap)
{
    uw2_err err = {{0}};
    uw2_portmap pm;
    uw2_portmap_za za;
    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t dac[UW2_PALETTE_COLORS][3];
    uint8_t dac_info[UW2_PALETTE_BYTES];  /* "Info" palette (DS:0xAB6E) */
    uint8_t *canvas = NULL;
    uint8_t *rgb = NULL;
    uint8_t *bg = NULL;
    int bw = 0;
    int bh = 0;
    unsigned harbor_x = 0;
    unsigned harbor_y = 0;
    unsigned left = 0;
    unsigned top = 0;
    /* slice 4: panel — values from the save slot */
    uw2_font font;
    uw2_portpanel_assets ppa;
    uw2_pp_layout pplay;
    uw2_save psave;
    uw2_text_bank pmsg;
    int have_font = 0;
    int have_panel = 0;
    int have_msg = 0;
    uw2_panel_tiles city_tiles;
    int have_city_tiles = 0;
    unsigned city_tick = 0;
    int closed_building = 0;             /* 1 — player at the entrance of a CLOSED building */
    uw2_text_bank menubank;              /* MENU.DAT: the four-tab menu */
    int have_menubank = 0;
    uw2_portmenu pmenu;                  /* the opened tab menu */
    int pmenu_open = 0;
    int pmenu_cursor = 0;
    /* `DS:0xA554` — which menu items are unavailable (`0x20D65`/`0x20E80`/`0x20F2C`/
     * `0x210AC`). We fill in ONLY what can be computed from the slot; the rest
     * we print to the log as "not computed" (we make no guesses, see §15 of the report). */
    uw2_portmenu_state pm_state;
    const char *pm_unknown = NULL;
    uw2_buf char_rec;                    /* CHAR.LZW: hero record */
    uw2_char chr;                        /* player sprites */
    int have_chr = 0;
    /* CITIZENS (session 13): `CHAR.LZW` record 6 (24 frames), state
     * `DS:0x0E40 + 3i`, spawn `0x89E2`, step `0x5FA6`. */
    uw2_buf town_rec;
    uw2_char town_chr;
    int have_town_chr = 0;
    uw2_citizens citizens;
    uw2_cit_guard cit_guard;
    /* citizens on the player's path: talk counter `DS:0x8EE8` and speech window */
    uw2_pm_people city_people;
    city_near_ctx city_near;
    uw2_text_bank msg2bank;
    int have_msg2 = 0;
    char talk_text[512];
    const char *talk_ptr = NULL;
    /* speech parameters (`0xB800`): day and year from the slot, first occupied
     * Used Ship record (`+0x6E5C`), the port's specialty good (metarecord `+0x1A`) */
    unsigned talk_day = 0;
    unsigned talk_year = 0;
    unsigned talk_ship = 0xFFu;
    unsigned talk_specialty = 0xFFu;
    /* speech tables — from the image (goods `DS:0x92A`, "are/is" `0x8EEE/0x8EF2`) */
    uw2_buf talk_exe;
    const uint8_t *talk_image = NULL;
    size_t talk_image_size = 0;
    char talk_ship_name[UW2_SAVE_SHIP_NAME_LEN + 1u];
    int talk_oldman = 0;                 /* 1 — the old man has already shown 616 */
    unsigned char_phase = 0;             /* `DS:0x8EEA` 0/1 — `xor [0x8EEA],0x280` */
    unsigned char_frame = 0;             /* frame number = direction*2 + phase */
    const char *closed_text = NULL;
    int form_open = 0;                   /* 0 none, 1 Fleet Info, 2 Ship Info */
    unsigned panel_slot = 0;
    int have_save = 0;                   /* save slot is open */
    const char *panel_save_path =
        (save_path != NULL) ? save_path : "uw2_orig/KOUKAI2.DAT";

    memset(&font, 0, sizeof font);
    memset(&ppa, 0, sizeof ppa);
    memset(&pplay, 0, sizeof pplay);
    memset(&psave, 0, sizeof psave);
    memset(&pmsg, 0, sizeof pmsg);
    memset(&city_tiles, 0, sizeof city_tiles);
    memset(&menubank, 0, sizeof menubank);
    memset(&pmenu, 0, sizeof pmenu);
    memset(&pm_state, 0, sizeof pm_state);
    /* default "available"; we compute what we know (see below) */
    pm_state.have_fleet = 1;
    pm_state.have_cargo = 1;
    pm_state.have_crew = 1;
    pm_state.have_items = 1;
    pm_state.have_discovery = 1;
    pm_state.have_journal = 1;
    pm_state.have_chart = 1;
    pm_state.at_sea = 0;
    memset(&char_rec, 0, sizeof char_rec);
    memset(&chr, 0, sizeof chr);
    memset(&town_rec, 0, sizeof town_rec);
    memset(&town_chr, 0, sizeof town_chr);
    memset(&citizens, 0, sizeof citizens);
    memset(&cit_guard, 0, sizeof cit_guard);
    memset(&city_people, 0, sizeof city_people);
    memset(&city_near, 0, sizeof city_near);
    memset(&msg2bank, 0, sizeof msg2bank);
    memset(talk_text, 0, sizeof talk_text);
    city_people.talk_counter = UW2_PM_TALK_MAX;   /* `0x8B98`: city entry — 10 */
    uw2_cit_reset(&citizens);
    citizens.rng = rng_seed;
    unsigned za_port = port;
    uw2_pm_player player;
    unsigned player_ink_x = 0;
    unsigned player_ink_y = 0;
    int rc = 1;

    memset(&pm, 0, sizeof pm);
    memset(&za, 0, sizeof za);
    {
        static uint8_t sets[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES];
        uw2_buf exe;

        memset(&exe, 0, sizeof exe);
        if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET) {
            fprintf(stderr, "port: image: %s\n", err.text);
            uw2_buf_free(&exe);
            return 1;
        }
        if (!uw2_palette_load(exe.data + UW2_IMAGE_OFFSET,
                              exe.size - UW2_IMAGE_OFFSET, UW2_PALETTE_IMAGE,
                              &sets, &err)) {
            fprintf(stderr, "port: palette: %s\n", err.text);
            uw2_buf_free(&exe);
            return 1;
        }
        /* font and panel data — from the same image */
        if (want_panel) {
            have_font = uw2_font_load(exe.data + UW2_IMAGE_OFFSET,
                                      exe.size - UW2_IMAGE_OFFSET, UW2_FONT_IMAGE,
                                      &font, &err);
            if (!have_font) {
                fprintf(stderr, "port: panel has no font (%s)\n", err.text);
            }
            have_panel = uw2_portpanel_load(exe.data + UW2_IMAGE_OFFSET,
                                            exe.size - UW2_IMAGE_OFFSET, &ppa, &err);
            if (!have_panel) {
                fprintf(stderr, "port: panel data: %s\n", err.text);
            }
        }
        uw2_buf_free(&exe);
        if (palette_index < 0 || palette_index >= UW2_PALETTE_COUNT) {
            palette_index = 2;              /* day */
        }
        memcpy(brg, sets[palette_index], UW2_PALETTE_BYTES);
    }
    uw2_palette_write_dac(brg, 0, dac);

    /* 0x8754: the port is clamped to 100 (ZA_DAT record 100 — common city) */
    if (za_port >= UW2_PM_SUPPLY_FIRST) {
        za_port = (unsigned)UW2_PM_MAP_SUPPLY;
    }
    if (!uw2_portmap_za_load(dir, &za, &err)) {
        fprintf(stderr, "port: ZA_DAT: %s\n", err.text);
        return 1;
    }
    /* [D] market definitions (DATA1.015 = DATA1.LZW record 15): needed by Market
     * Rate/Buy/Sell; loaded once per process. */
    if (!city_market_loaded) {
        city_market_loaded = 1;
        if (!city_arch_record(dir, 15u, &city_market_buf)) {
            fprintf(stderr, "port: market: record 15 of DATA1.LZW not read\n");
        }
    }
    if (!uw2_portmap_za_point(&za, za_port, UW2_PM_ZA_HARBOR, &harbor_x, &harbor_y)) {
        fprintf(stderr, "port: no ZA_DAT record %u\n", za_port);
        return 1;
    }
    uw2_portmap_view_origin(harbor_x, harbor_y, &left, &top);
    printf("port %u: harbor (%u,%u), view window (%u,%u) %ux%u tiles\n", port,
           harbor_x, harbor_y, left, top, UW2_PM_VIEW_TILES, UW2_PM_VIEW_TILES);

    /* 0x8796: tile set, thresholds and map */
    if (!uw2_portmap_load(dir, port, &pm, &err)) {
        fprintf(stderr, "port: map: %s\n", err.text);
        return 1;
    }
    printf("port %u: tileset %u, map PORTMAP[%u], thresholds %02X %02X %02X %02X, "
           "walkable positions %u\n", port, pm.tileset, pm.map_record,
           pm.thresholds[0], pm.thresholds[1], pm.thresholds[2], pm.thresholds[3],
           uw2_portmap_walkable_count(&pm));
    fflush(stdout);

    canvas = (uint8_t *)malloc((size_t)640 * 400);
    rgb = (uint8_t *)malloc((size_t)640 * 400 * 3u);
    if (canvas == NULL || rgb == NULL) {
        fprintf(stderr, "port: out of memory\n");
        goto done;
    }
    /* 0x58B7 with bx = 3 — static screen frame (without it the background is black) */
    bg = load_frame_indices(art_path, art_record, &bw, &bh, &err);
    if (bg != NULL && bw == 640 && bh == 400) {
        memcpy(canvas, bg, (size_t)640 * 400);
        printf("port: background %s record %d\n", art_path, art_record);
    } else {
        memset(canvas, 0, (size_t)640 * 400);
        printf("port: no background (%s), black screen\n",
               (bg != NULL) ? "frame is not 640x400" : err.text);
    }
    /* `DATA1.LZW` record 14 tiles — we draw window frames with them
     * (`f_0707B`), including the "closed" window from `0x1B203`. */
    {
        uw2_err terr = {{0}};

        if (load_panel_tiles(NULL, exe_path, &city_tiles, &terr)) {
            have_city_tiles = 1;
        } else {
            fprintf(stderr, "port: window tiles without data (%s)\n", terr.text);
        }
    }
    /* Tab menus take records 26/27/28/46 of the MENU.DAT bank. */
    {
        uw2_buf mfile;
        char mpath[512];

        memset(&mfile, 0, sizeof mfile);
        (void)snprintf(mpath, sizeof mpath, "%s/MENU.DAT", dir);
        if (uw2_read_file(mpath, &mfile, &err)) {
            have_menubank = uw2_text_read(mfile.data, mfile.size, 2, UW2_TEXT_MENU,
                                          &menubank, &err);
            uw2_buf_free(&mfile);
        }
        if (!have_menubank) {
            fprintf(stderr, "port: tab menu without MENU.DAT (%s)\n", err.text);
        }
    }
    /* `0x8862`: player sprites — record `[0x1439]` (hero-protagonist) of the
     * `C:CHAR.LZW` archive; we take the hero number from the save slot header. */
    {
        uw2_buf arch_file;
        uw2_archive arch;
        unsigned hero = 0;

        memset(&arch_file, 0, sizeof arch_file);
        memset(&arch, 0, sizeof arch);
        if (have_save) {
            (void)uw2_save_protagonist(&psave, panel_slot, &hero);
        }
        {
            char cpath[512];

            (void)snprintf(cpath, sizeof cpath, "%s/CHAR.LZW", dir);
            if (uw2_read_file(cpath, &arch_file, &err) &&
                uw2_archive_open(arch_file.data, arch_file.size, &arch, &err) &&
                (size_t)hero < arch.count &&
                uw2_archive_extract(arch_file.data, arch_file.size, &arch,
                                    (int)hero, &char_rec, &err)) {
                have_chr = uw2_char_load(char_rec.data, char_rec.size, &chr, &err);
                /* record 6 — citizens: 24 frames (in the game buffer it lies from 0x1400,
                 * i.e. frame numbers in the code are 8 greater — see uw2_citizen.h) */
                if (uw2_archive_extract(arch_file.data, arch_file.size, &arch, 6,
                                        &town_rec, &err)) {
                    have_town_chr =
                        uw2_char_load(town_rec.data, town_rec.size, &town_chr, &err);
                }
            }
        }
        if (!have_chr) {
            fprintf(stderr, "port: player sprite without CHAR.LZW (%s)\n", err.text);
        } else {
            printf("port: player sprite - CHAR.LZW record %u, %u frames (%lu B)\n",
                   hero, chr.frames, (unsigned long)chr.size);
        }
        if (have_town_chr) {
            printf("port: townspeople - CHAR.LZW record 6, %u frames (%lu B)\n",
                   town_chr.frames, (unsigned long)town_chr.size);
        } else {
            fprintf(stderr, "port: no townspeople - CHAR.LZW record 6 (%s)\n", err.text);
        }
        uw2_buf_free(&arch_file);
    }
    /* 0x8B75: player in the window (harbor − window, and +1 in y) */
    uw2_pm_player_init(&player, harbor_x, harbor_y);
    /* `--stand X,Y` — place the player on a specific map cell (a key FOR
     * CHECKS: gives a deterministic position, the window is set the same way as
     * when scrolling `0xBC82`: edge = clamp(coordinate − 12/13, 0, 72)). */
    if (stand_x >= 0 && stand_y >= 0) {
        const unsigned sx = (unsigned)stand_x;
        const unsigned sy = (unsigned)stand_y;

        player.left = (sx > UW2_PM_VIEW_DX) ? sx - UW2_PM_VIEW_DX : 0u;
        player.top = (sy > UW2_PM_VIEW_DY) ? sy - UW2_PM_VIEW_DY : 0u;
        if (player.left > UW2_PM_VIEW_MAX) {
            player.left = UW2_PM_VIEW_MAX;
        }
        if (player.top > UW2_PM_VIEW_MAX) {
            player.top = UW2_PM_VIEW_MAX;
        }
        player.x = sx - player.left;
        player.y = sy - player.top;
        printf("port: player placed on map (%u,%u), window (%u,%u), in window (%u,%u)\n",
               sx, sy, player.left, player.top, player.x, player.y);
    }
    left = player.left;
    top = player.top;

    /* --- slice 4: panel values from the SAVE SLOT ------------------- */
    city_frame frame;

    memset(&frame, 0, sizeof frame);
    frame.canvas = canvas;
    frame.bg = bg;
    frame.bg_w = bw;
    frame.bg_h = bh;
    frame.pm = &pm;
    frame.player = &player;
    frame.font = &font;
    frame.ppa = &ppa;
    frame.pplay = &pplay;

    /* The save slot is needed not only by the panel: time of day (`DS:0x737`) is
     * also taken by citizens (`0x5E9A`) and the building schedule, and the port nation and blockade —
     * by citizen spawning (`0x8A70`). Therefore the file is opened even without the panel. */
    if ((want_panel && have_panel && have_font) || (citizens_on && have_town_chr)) {
        int chosen = -1;

        if (uw2_save_open(panel_save_path, &psave, &err)) {
            have_save = 1;
            /* slot: the specified one or the FIRST occupied one whose port matches --city */
            for (unsigned s = 0; s < UW2_SAVE_SLOTS && chosen < 0; s++) {
                uw2_save_slot_info si;

                memset(&si, 0, sizeof si);
                if (!uw2_save_slot(&psave, s, &si) || !si.occupied) {
                    continue;
                }
                if ((int)si.port == (int)port && (save_slot < 0 || (int)s == save_slot)) {
                    chosen = (int)s;
                }
            }
            if (chosen < 0 && save_slot >= 0 && save_slot < (int)UW2_SAVE_SLOTS) {
                uw2_save_slot_info si;

                memset(&si, 0, sizeof si);
                if (uw2_save_slot(&psave, (unsigned)save_slot, &si) && si.occupied) {
                    chosen = save_slot;     /* explicitly specified slot */
                }
            }
            if (chosen < 0) {
                for (unsigned s = 0; s < UW2_SAVE_SLOTS && chosen < 0; s++) {
                    uw2_save_slot_info si;

                    memset(&si, 0, sizeof si);
                    if (uw2_save_slot(&psave, s, &si) && si.occupied) {
                        chosen = (int)s;
                    }
                }
            }
        } else {
            fprintf(stderr, "port: panel without save (%s)\n", err.text);
        }
        if (chosen >= 0) {
            char mpath[512];
            uw2_buf msgbuf;

            memset(&msgbuf, 0, sizeof msgbuf);
            panel_slot = (unsigned)chosen;
            {   /* time of day — from the slot (needed even without the panel: citizens, buildings) */
                uw2_save_slot_info si;

                memset(&si, 0, sizeof si);
                if (uw2_save_slot(&psave, panel_slot, &si)) {
                    city_tick = si.tick;
                }
            }
            if (want_panel && have_panel && have_font) {
            /* district — by MESSAGE.DAT message (385 + market ID) */
            (void)snprintf(mpath, sizeof mpath, "%s/MESSAGE.DAT", dir);
            if (uw2_read_file(mpath, &msgbuf, &err)) {
                have_msg = uw2_text_read(msgbuf.data, msgbuf.size, 2,
                                         UW2_TEXT_MESSAGE, &pmsg, &err);
                uw2_buf_free(&msgbuf);
            }
            if (!have_msg) {
                fprintf(stderr, "port: district will be the message number (%s)\n",
                        err.text);
            }
            if (have_msg) {
                (void)uw2_portpanel_layout(&ppa, &psave, panel_slot, port,
                                           city_message_text, &frame, &pplay);
            } else {
                (void)uw2_portpanel_layout(&ppa, &psave, panel_slot, port, NULL, &frame,
                                           &pplay);
            }
            {
                printf("port: panel - slot %u, port %u '%s', market %u (L %u), "
                       "price index %u, gold %lu, fame %u\n", panel_slot, port,
                       pplay.port_name, pplay.market_id, pplay.market_len,
                       pplay.price_index, (unsigned long)pplay.gold,
                       pplay.fame_value);
            }
            city_tick = pplay.tick;          /* time of day from the same slot */
            closed_text = have_msg ? uw2_text_at(&pmsg, UW2_PM_CLOSED_MESSAGE, 0)
                                   : NULL;
            }
        } else {
            fprintf(stderr, "port: panel without a save slot\n");
        }
    } else if (want_panel) {
        fprintf(stderr, "port: panel disabled (no image data)\n");
    }
    if (tick_override >= 0) {
        city_tick = (unsigned)tick_override & 0x7Fu;
    }
    printf("port: time of day - tick %u (%u:%02u)\n", city_tick, city_tick / 3u,
           (city_tick % 3u) * 20u);
    /* --- CITIZENS (`0x8B8F` -> `0x89E2`), slice 6 ------------------------ */
    /* Spawn — immediately after the player is placed on the cell under the Harbor
     * (`0x8B75`), exactly as in `0x8B01`: the blockade guard depends on this
     * (`0x8AAA` — the player is exactly under the Harbor entrance). Guard data: port nation
     * from slot flags (`+0x13 & 7`), hero nation from the hero record (`+0x29 & 0xF`)
     * and the blockade bit `0x10` from the slot nation record (`+0x4D6 + nation*0x20 + 0x12`). */
    if (citizens_on && have_town_chr) {
        if (have_save) {
            uw2_buf hexe;
            unsigned hero_no = 0;

            memset(&hexe, 0, sizeof hexe);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_read_file(exe_path, &hexe, &err) &&
                hexe.size > UW2_IMAGE_OFFSET) {
                uw2_ng_hero hrec;
                uw2_err herr = {{0}};

                memset(&hrec, 0, sizeof hrec);
                if (uw2_ng_hero_load(hexe.data + UW2_IMAGE_OFFSET,
                                     hexe.size - UW2_IMAGE_OFFSET, hero_no, &hrec,
                                     &herr)) {
                    uint8_t pflags = 0;
                    uint8_t status = 0;

                    if (uw2_save_port_flags(&psave, panel_slot, port, &pflags)) {
                        cit_guard.port_nation = (unsigned)(pflags & 7u);
                        cit_guard.hero_nation =
                            (unsigned)(hrec.rec[UW2_NG_OFS_NATION] & 0x0Fu);
                        cit_guard.have = 1;
                        if (uw2_save_nation_status(&psave, panel_slot,
                                                   cit_guard.port_nation,
                                                   cit_guard.hero_nation, &status)) {
                            cit_guard.blockade =
                                (status & UW2_SAVE_NATION_BLOCKADE) ? 1u : 0u;
                        }
                    }
                } else {
                    fprintf(stderr, "port: hero record %u (%s)\n", hero_no,
                            herr.text);
                }
            }
            uw2_buf_free(&hexe);
        }
        uw2_cit_spawn(&citizens, &za, za_port, &player, city_tick,
                      cit_guard.have ? &cit_guard : NULL);
        printf("port: townspeople - 8 (4 walking), %s, %d frames, RNG %08lX, "
               "port nation %u, hero nation %u, blockade %u\n",
               uw2_cit_daytime(city_tick) ? "day" : "night (respawn only)",
               town_frames, (unsigned long)citizens.rng,
               cit_guard.have ? cit_guard.port_nation : 99u,
               cit_guard.have ? cit_guard.hero_nation : 99u, cit_guard.blockade);
        for (int pass = 0; pass < town_frames; pass++) {
            (void)uw2_cit_step(&citizens, &pm, &za, za_port, &player, city_tick,
                               cit_guard.have ? &cit_guard : NULL);
        }
        {
            size_t used = 0;
            char line[512];

            for (unsigned slot = 0; slot < UW2_CIT_COUNT; slot++) {
                used += (size_t)snprintf(line + used, sizeof line - used, "%s%u %u,%u,%u",
                                         (slot == 0u) ? "" : " | ", slot,
                                         citizens.actor[slot].x, citizens.actor[slot].y,
                                         citizens.actor[slot].frame);
            }
            printf("townspeople: %s\n", line);
        }
        {
            size_t used = 0;
            char line[512];

            for (unsigned k = 0; k < citizens.drawn; k++) {
                used += (size_t)snprintf(line + used, sizeof line - used,
                                         "%s%u %u,%u frame %u", (k == 0u) ? "" : " | ",
                                         citizens.draw[k].slot, citizens.draw[k].x,
                                         citizens.draw[k].y, citizens.draw[k].frame);
            }
            printf("townspeople sprites: %u%s%s\n", citizens.drawn,
                   (citizens.drawn > 0u) ? " — " : "", (citizens.drawn > 0u) ? line : "");
        }
        /* citizens' speech: 0..999 — `MESSAGE.DAT`, 1000+ — `MESSAGE2.DAT` */
        {
            uw2_buf m2file;
            char m2path[512];

            memset(&m2file, 0, sizeof m2file);
            (void)snprintf(m2path, sizeof m2path, "%s/MESSAGE2.DAT", dir);
            if (uw2_read_file(m2path, &m2file, &err)) {
                have_msg2 = uw2_text_read(m2file.data, m2file.size, 2,
                                          UW2_TEXT_MESSAGE, &msg2bank, &err);
                uw2_buf_free(&m2file);
            }
            if (!have_msg2) {
                fprintf(stderr, "port: dialog lines 1000+ without MESSAGE2.DAT (%s)\n",
                        err.text);
            }
        }
        city_near.citizens = &citizens;
        city_near.tick = city_tick;
        city_people.near = city_near_cb;
        city_people.ctx = &city_near;
        /* menu item availability (`DS:0xA554`): from the slot we compute "are there any
         * items" (20 B table from `+0x1DC1`, empty item — 0xFF) and that
         * we are IN THE PORT (`[0x0E32] != 0xFF`). The game's remaining checks read its
         * near data, which the port does not have yet — they stay "available", and
         * this is honestly printed to the log. */
        if (have_save) {
            const uint8_t *sb = psave.data + UW2_SAVE_HEADER +
                                (size_t)panel_slot * UW2_SAVE_SLOT_SIZE;
            unsigned used_items = 0;
            unsigned hero_no = 0;
            uw2_save_fleet_info fi;

            for (unsigned k = 0; k < UW2_SAVE_ITEMS; k++) {
                if (sb[UW2_SAVE_OFS_ITEMS + k] != 0xFFu) {
                    used_items++;
                }
            }
            pm_state.have_items = (used_items > 0u) ? 1 : 0;
            /* discoveries — slot table `+0x6E74` (100 × 7 B, flags `+6`):
             * condition `0x20F75`..`0x20F99` of the Info tab */
            {
                const unsigned disc =
                    uw2_save_discovery_count(&psave, panel_slot);

                pm_state.have_discovery = (disc > 0u) ? 1 : 0;
                printf("port: openings in slot table %u\n", disc);
            }
            /* hero's fleet: `0x12ACA` (whether there are ships) and `0x20D0C` (whether there is cargo) */
            memset(&fi, 0, sizeof fi);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_save_fleet(&psave, panel_slot, hero_no, &fi)) {
                pm_state.have_fleet = (fi.ships > 0u) ? 1 : 0;
                pm_state.have_cargo = (fi.cargo_ships > 0u) ? 1 : 0;
                pm_state.have_crew = (fi.crew > 0u) ? 1 : 0;
            }
            printf("port: menu items - items %u, fleet %u: ships %u, with cargo "
                   "%u, crew %u, in port (not at sea)%s\n", used_items, fi.fleet_id,
                   fi.ships, fi.cargo_ships, fi.crew,
                   (used_items == 0u) ? ", 'Item' will be unavailable" : "");
            pm_unknown = NULL;   /* all mask checks are now computed:
                                  * items and discoveries — from the slot, journal /
                                  * map / flags — from the image's near data */
        }
        /* speech parameters: day/year (< 1000 — MESSAGE.DAT), used-ship
         * storage (slot `+0x6E5C`, 5 records of 8 B, `0x5A18`) and the port's
         * specialty good (metarecord `+0x1A`, `0x634E`) */
        if (have_save) {
            uw2_save_slot_info si;
            const uint8_t *sb = psave.data + UW2_SAVE_HEADER +
                                (size_t)panel_slot * UW2_SAVE_SLOT_SIZE;

            memset(&si, 0, sizeof si);
            if (uw2_save_slot(&psave, panel_slot, &si)) {
                talk_day = (si.day >= 1u) ? si.day - 1u : 0u;
                talk_year = (si.year >= UW2_SAVE_YEAR_BASE)
                                ? si.year - UW2_SAVE_YEAR_BASE
                                : 0u;
            }
            for (unsigned k = 0; k < 5u; k++) {
                if (sb[UW2_SAVE_OFS_USED_SHIP + k * 8u] != 0xFFu) {
                    talk_ship = sb[UW2_SAVE_OFS_USED_SHIP + k * 8u];
                    break;
                }
            }
            if (port < UW2_SAVE_PORTMETA_COUNT) {
                talk_specialty =
                    sb[UW2_SAVE_OFS_PORTMETA + (size_t)port * UW2_SAVE_PORTMETA_SIZE +
                       UW2_SAVE_PM_SPECIALTY];
            }
            (void)uw2_save_ship_name(&psave, panel_slot, talk_ship, talk_ship_name,
                                     sizeof talk_ship_name);
        }
        /* speech tables (good names and "are/is") — from the same image */
        if (uw2_read_file(exe_path, &talk_exe, &err) &&
            talk_exe.size > UW2_IMAGE_OFFSET) {
            talk_image = talk_exe.data + UW2_IMAGE_OFFSET;
            talk_image_size = talk_exe.size - UW2_IMAGE_OFFSET;
        /* Journal (`0x10`, `0x20FB7`) and map (`0x20`, `0x20FC3`):
         * the journal is read FROM THE SLOT (48 records of 16 B at the end of the slot,
         * `0x79C8`…`0x7CC7`: when writing the slot, the game's block with handle `[0xE12]`
         * is placed there — research `naval-battle.md` §Journal entry), and the tab
         * disables the item while the FIRST record is empty:
         *   20F9E  ax = [0xE12]; lcall 0x2DFF:0x843F    ; block segment
         *   20FB1  cmp word es:[bx], 0xFFFF ; 20FB7 or byte [0xA554], 0x10
         * Map — counter `DS:0x1192` (0 in the image: not mapped). */
        if (talk_image != NULL &&
            UW2_SI_DS_OFFSET + 0x1192u + 2u <= talk_image_size) {
            unsigned journal = 0u;
            unsigned chart =
                (unsigned)talk_image[UW2_SI_DS_OFFSET + 0x1192u] |
                ((unsigned)talk_image[UW2_SI_DS_OFFSET + 0x1193u] << 8);

            /* `DS:0x1189` — state byte: `0x20` in port (the image has it),
             * `0x18` — bits with which the Navigation tab disables items
             * 0..2 (`0x210DD: test byte [0x1189], 0x18`). */
            unsigned st_flags = talk_image[UW2_SI_DS_OFFSET + 0x1189u];

            if (have_save) {
                journal = uw2_save_journal_count(&psave, panel_slot);
                /* CORRECTION (session 20): `DS:0x1192` and `DS:0x1189` are bytes
                 * of the PARTY BLOCK, and in game memory that block IS the slot: `DS:0xE28` =
                 * slot +0, so `0x1192` = slot +0x36A (counter of surveyed
                 * cells, set by `0x1630A`), `0x1189` = slot +0x361.
                 * The image holds a copy of the TEMPLATE (counter 0 there), so a "new
                 * game" with 130 cells looked like an empty map — we read
                 * from the slot, and keep the image as a fallback. */
                uw2_save_slot_info si;

                memset(&si, 0, sizeof si);
                if (uw2_save_slot(&psave, panel_slot, &si)) {
                    const uint8_t *slot = psave.data + UW2_SAVE_HEADER +
                                          (size_t)panel_slot * UW2_SAVE_SLOT_SIZE;

                    chart = (unsigned)slot[UW2_NP_MAPCOUNT_OFF] |
                            ((unsigned)slot[UW2_NP_MAPCOUNT_OFF + 1u] << 8);
                    st_flags = slot[0x361u];
                }
            }
            pm_state.have_journal = (journal > 0u) ? 1 : 0;
            pm_state.have_chart = (chart != 0u) ? 1 : 0;
            pm_state.nav_flag18 = ((st_flags & 0x18u) != 0u) ? 1 : 0;
            printf("port: masks - slot log %u records (bit 0x10 %s), "
                   "map [0x1192] = %u (bit 0x20 %s), "
                   "flags [0x1189] = 0x%02X (bits 0x18 %s)\n",
                   journal, pm_state.have_journal ? "available" : "shaded",
                   chart, pm_state.have_chart ? "available" : "shaded",
                   st_flags, pm_state.nav_flag18 ? "present" : "no");
        }
        }
        fflush(stdout);
    }
    /* after entering the city the player stands NOT at the entrance (one row lower in y),
     * so the "closed" window appears only after stepping onto the door */
    city_building_check(&za, za_port, &player, city_tick, &closed_building, NULL);
    frame.citizens = (citizens_on && have_town_chr) ? &citizens : NULL;
    frame.town_chr = have_town_chr ? &town_chr : NULL;
    frame.talk_text = talk_ptr;
    frame.panel = (want_panel && have_panel);
    frame.msg_bank = have_msg ? &pmsg : NULL;
    frame.tiles = have_city_tiles ? &city_tiles : NULL;
    frame.closed_text = closed_text;
    frame.closed_window = closed_building;
    if (tab_open >= 0 && tab_open < (int)UW2_PORTMENU_TABS && have_menubank) {
        /* `--tab N`: the tab menu opens immediately (for checks and dumps) */
        const uw2_portmenu_tab tab = (uw2_portmenu_tab)tab_open;

        if (uw2_portmenu_build(&menubank, tab, 1, &pmenu, &err)) {
            pmenu_cursor = 0;
            pmenu_open = 1;
            frame.pmenu_mask = uw2_portmenu_mask(tab, &pm_state);
            printf("port: tab %d - MENU.DAT record %u, items %u, column %u, "
                   "y %u, frame %u x %u, mask 0x%02X\n", tab_open, pmenu.record,
                   pmenu.items, pmenu.col, pmenu.y,
                   pmenu.width + UW2_PORTMENU_BOX_W_PAD, pmenu.box_h,
                   frame.pmenu_mask);
            for (unsigned k = 0; k < pmenu.items; k++) {
                const char *s = uw2_text_at(&menubank, pmenu.record, k);

                printf("    %u. %s%s\n", k + 1u, (s != NULL) ? s : "?",
                       ((frame.pmenu_mask >> k) & 1u) ? "   [unavailable]" : "");
            }
            fflush(stdout);
        } else {
            fprintf(stderr, "port: cannot open tab menu %d (%s)\n", tab_open,
                    err.text);
        }
    }
    frame.chr = have_chr ? &chr : NULL;
    frame.chr_frame = city_hero_frame(&player, char_phase);
    char_frame = frame.chr_frame;
    frame.pmenu = &pmenu;
    frame.pmenu_bank = have_menubank ? &menubank : NULL;
    frame.pmenu_cursor = pmenu_cursor;
    if (pm_unknown != NULL) {
        printf("port: item availability - %s\n", pm_unknown);
        fflush(stdout);
    }

    city_render_frame(&frame);
    printf("port: view - tiles %u (expected %u), palette %d (%s), panel %s\n",
           UW2_PM_VIEW_TILES * UW2_PM_VIEW_TILES,
           UW2_PM_VIEW_TILES * UW2_PM_VIEW_TILES, palette_index,
           (palette_index == 2) ? "day" : "see DS:0xA892",
           frame.panel ? "on" : "off");
    fflush(stdout);

    /* Scripted walking (`--walk RRRDDLL`): R right, L left, U up,
     * D down. After each step the window may shift (scrolling `0xBC82`). */
    if (walk_script != NULL && walk_script[0] != '\0') {
        unsigned steps = 0;
        unsigned moved = 0;

        for (const char *w = walk_script; *w != '\0'; ++w) {
            unsigned move_dir = 4u;
            unsigned mx = 0;
            unsigned my = 0;

            switch (*w) {
            case 'R': case 'r': move_dir = 1u; break;
            case 'L': case 'l': move_dir = 3u; break;
            case 'U': case 'u': move_dir = 0u; break;
            case 'D': case 'd': move_dir = 2u; break;
            default: continue;
            }
            steps++;
            /* `0xB9E8` with citizens: someone nearby and counter 10 -> speech */
            {
                const int res = uw2_portmap_step_people(
                    &pm, &player, move_dir,
                    (citizens_on && have_town_chr) ? &city_people : NULL);

                if (res == 2) {
                    uw2_cit_talk_ctx tctx;
                    unsigned msgno = 0;
                    const char *txt;

                    memset(&tctx, 0, sizeof tctx);
                    tctx.port = port;
                    tctx.day = talk_day;
                    tctx.year = talk_year;
                    tctx.ship = talk_ship;
                    tctx.specialty = talk_specialty;
                    tctx.hero_nation = cit_guard.hero_nation;
                    tctx.port_name = pplay.port_name;
                    tctx.ship_name = talk_ship_name;
                    txt = city_talk_resolve(&pmsg, &msg2bank, talk_image,
                                            talk_image_size, &tctx,
                                            city_people.talked_who, &talk_oldman,
                                            talk_text, sizeof talk_text, &msgno);
                    talk_ptr = txt;
                    printf("port: step %u (%c) - townsman %u: message %u '%s'\n",
                           steps, *w, city_people.talked_who, msgno,
                           (txt != NULL) ? talk_text : "no text");
                } else {
                    if (res == 1) {
                        moved++;
                        talk_ptr = NULL;     /* step — the speech window is closed */
                    }
                    /* Hero sprite (`0x5E1D`): direction — by the last
                     * input (also when turning in place), phase `DS:0x8EEA`
                     * toggles on every pass (`xor [0x8EEA],0x280`). */
                    char_phase ^= 1u;
                    char_frame = city_hero_frame(&player, char_phase);
                    frame.chr_frame = char_frame;
                    printf("port: step %u (%c) -> direction %u, phase %u, "
                           "frame %u, offset 0x%lX (moved %s)\n",
                           steps, *w, player.facing, char_phase, char_frame,
                           uw2_char_frame_offset(char_frame),
                           (res == 1) ? "yes" : "no");
                }
            }
            uw2_pm_player_map(&player, &mx, &my);
            {
                int b = -1;
                int shut = 0;

                city_building_check(&za, za_port, &player, city_tick, &shut, &b);
                if (b >= 0) {
                    closed_building = shut ? 1 : 0;
                    if (shut) {
                        printf("port: step %u - at building %d entrance '%s': "
                               "CLOSED (message 765)\n", steps, b,
                               uw2_portmap_building_name((unsigned)b));
                        frame.closed_window = 1;
                    } else {
                        unsigned rej = 0u;
                        int brc;

                        city_bld_move_down(&player);
                        brc = city_bld_enter((unsigned)b, &psave, panel_slot,
                                             talk_image, talk_image_size, port,
                                             city_tick, pm.tileset,
                                             pm_state.have_fleet,
                                             pm_state.have_crew,
                                             have_msg ? &pmsg : NULL,
                                             have_msg2 ? &msg2bank : NULL,
                                             have_menubank ? &menubank : NULL,
                                             &citizens.rng,
                                             &rej, &err);
                        printf("port: step %u - entering building %d '%s': %s%s\n",
                               steps, b,
                               uw2_portmap_building_name((unsigned)b),
                               (brc == 1) ? "greeting+menu"
                                          : (brc == 2) ? "refused" : "did not open",
                               (brc == 2) ? " (message)" : "");
                        if (brc != 0) {
                            form_open = 30;
                            break;
                        }
                        frame.closed_window = 0;
                    }
                }
            }
            if ((steps % 10u) == 0u || *w == walk_script[0]) {
                printf("port: step %u (%c) -> map (%u,%u), window (%u,%u), "
                       "player in window (%u,%u)\n", steps, *w, mx, my, player.left,
                       player.top, player.x, player.y);
            }
        }
        uw2_pm_player_map(&player, &player_ink_x, &player_ink_y);
        printf("port: walking - steps %u, moved %u times, final map (%u,%u), "
               "window (%u,%u)\n", steps, moved, player_ink_x, player_ink_y,
               player.left, player.top);
        /* redraw the frame with the new window and player marker */
        frame.talk_text = talk_ptr;
        city_render_frame(&frame);
        fflush(stdout);
    }

    /* --- SLOT WRITE (Save Game, session 13) ----------------------------- */
    /* The game saves the CURRENT party state: port, date/time, city frame
     * (edge and player position), citizens, gold, fame and port metarecord.
     * Here it is exactly that: the state is read from the source slot (date, gold,
     * fame, 37 B of metarecord, hero's fleet) and overlaid with what
     * changed in the city. Written to a COPY of the file — the game's `KOUKAI2.DAT`
     * is never touched (`uw2_sg_write_file`). */
    if (save_write_slot >= 0) {
        if (!have_save) {
            fprintf(stderr, "port: slot save impossible - no open "
                            "KOUKAI2.DAT (need `--save-slot`)\n");
        } else {
            uw2_sg_state sg;
            uw2_buf sexe;
            uint8_t sg_months[UW2_SG_MONTHS * UW2_SG_MONTH_STRIDE];
            const uint8_t *simg = NULL;
            size_t ssize = 0;
            unsigned mx = 0;
            unsigned my = 0;

            memset(&sg, 0, sizeof sg);
            memset(&sexe, 0, sizeof sexe);
            memset(sg_months, 0, sizeof sg_months);
            if (uw2_read_file(exe_path, &sexe, &err) && sexe.size > UW2_IMAGE_OFFSET) {
                simg = sexe.data + UW2_IMAGE_OFFSET;
                ssize = sexe.size - UW2_IMAGE_OFFSET;
                (void)uw2_sg_months(simg, ssize, sg_months);
            }
            if (uw2_sg_read(&psave, panel_slot, simg, ssize, &sg)) {
                uw2_pm_player_map(&player, &mx, &my);
                sg.port = port;
                sg.tick = city_tick;
                sg.cam_x = left;
                sg.cam_y = top;
                sg.player_x = player.x;
                sg.player_y = player.y;
                (void)uw2_save_protagonist(&psave, panel_slot, &sg.hero);
                if (citizens_on && have_town_chr) {
                    for (unsigned slot = 0; slot < UW2_CIT_COUNT; slot++) {
                        sg.actors[slot * 3u + 0u] = citizens.actor[slot].x;
                        sg.actors[slot * 3u + 1u] = citizens.actor[slot].y;
                        sg.actors[slot * 3u + 2u] = citizens.actor[slot].frame;
                    }
                }
                if (uw2_sg_write_file(panel_save_path, save_out_path,
                                      (unsigned)save_write_slot, &sg, sg_months,
                                      &err)) {
                    printf("port: slot %d written to %s (port %u, tick %u, edge "
                           "(%u,%u), player in window (%u,%u), map (%u,%u))\n",
                           save_write_slot, save_out_path, sg.port, sg.tick,
                           sg.cam_x, sg.cam_y, sg.player_x, sg.player_y, mx, my);
                    printf("slot record: %d %u %u %u | %u,%u,%u | %u,%u,%u | "
                           "%u,%u,%u | %u,%u,%u | %u,%u,%u | %u,%u,%u | %u,%u,%u | "
                           "%u,%u,%u\n",
                           save_write_slot, sg.port, sg.tick, sg.hero,
                           sg.actors[0], sg.actors[1], sg.actors[2], sg.actors[3],
                           sg.actors[4], sg.actors[5], sg.actors[6], sg.actors[7],
                           sg.actors[8], sg.actors[9], sg.actors[10], sg.actors[11],
                           sg.actors[12], sg.actors[13], sg.actors[14],
                           sg.actors[15], sg.actors[16], sg.actors[17],
                           sg.actors[18], sg.actors[19], sg.actors[20],
                           sg.actors[21], sg.actors[22], sg.actors[23]);
                } else {
                    fprintf(stderr, "port: slot record: %s\n", err.text);
                }
            } else {
                fprintf(stderr, "port: cannot read slot %u state\n",
                        panel_slot);
            }
            uw2_buf_free(&sexe);
            fflush(stdout);
        }
    }

    if (dump_path != NULL) {
        frame_rgb dump_frame = {640, 400, rgb};

        /* `--fleet-info`: instead of the city frame — the "Fleet Info" form (`0x22461`) */
        if (want_fleet_info && have_save) {
            uw2_fi_info fi;
            unsigned hero_no = 0;

            memset(&fi, 0, sizeof fi);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_fi_read(&psave, panel_slot, hero_no, &fi)) {
                (void)uw2_fi_fill_speed(&fi, &psave, panel_slot, hero_no, talk_image,
                                        talk_image_size);
                fi.battles = uw2_fi_battles(&psave, panel_slot, hero_no, talk_image,
                                            talk_image_size);
                (void)city_fleet_info_draw(canvas, art_path, dir, talk_image,
                                           talk_image_size, &fi, &city_tiles,
                                           have_font ? &font : NULL,
                                           have_msg ? &pmsg : NULL);
                printf("port: Fleet Info - ships %u, crew %u, guns %u, "
                       "durability %u, battles %u, tacking %u, power %u, commodore %u\n",
                       fi.ships, fi.crew, fi.guns, fi.durability, fi.battles,
                       fi.tacking, fi.power, fi.commodore);
                printf("fleet info: %u %u %u %u %u %u %u %u", fi.ships, fi.crew,
                       fi.guns, fi.durability, fi.battles, fi.tacking, fi.power,
                       fi.commodore);
                for (unsigned k = 0; k < fi.ships && k < UW2_FI_POSITIONS; k++) {
                    printf(" | %u,%u,%u", fi.slot[k], fi.type[k], fi.speed[k]);
                }
                printf("\n");
                printf("fleet commodore: %u|%s|%s|%u|%u|%u|%u\n", fi.commodore,
                       fi.comm_first, fi.comm_last, fi.portrait,
                       fi.portrait_special, fi.nav_level, fi.battle_level);
                fflush(stdout);
            }
        }
        /* `--form N`: the form as the Fleet tab MENU opens it —
         * 0 = Fleet Info (`0x20DC9`), 1 = Ship Info (`0x20DEC`). The same path
         * as interactive Enter in the menu (`city_open_form`). */
        if (want_form >= 0 && have_save) {
            if (talk_image != NULL &&
                UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
            if (!city_open_form(want_form, canvas, art_path, dir, talk_image,
                                talk_image_size, &psave, panel_slot,
                                have_city_tiles ? &city_tiles : NULL,
                                have_font ? &font : NULL,
                                have_msg ? &pmsg : NULL,
                                have_menubank ? &menubank : NULL,
                                have_msg2 ? &msg2bank : NULL)) {
                fprintf(stderr, "port: form %d did not open from menu\n", want_form);
            }
        }
        /* `--building N`: enter building N (0..11) as after stepping onto the door —
         * form 30: greeting `0x8D95` (KAO portrait + window) and main menu
         * `0xFC4:0xB4A4` at (60,104). `--building-diag` prints the breakdown. */
        if (city_bld_want >= 0 && have_save) {
            unsigned rej = 0u;
            const int brc = city_bld_enter((unsigned)city_bld_want, &psave,
                                           panel_slot, talk_image,
                                           talk_image_size, port, city_tick,
                                           pm.tileset, pm_state.have_fleet,
                                           pm_state.have_crew,
                                           have_msg ? &pmsg : NULL,
                                           have_msg2 ? &msg2bank : NULL,
                                           have_menubank ? &menubank : NULL,
                                           &citizens.rng,
                                           &rej, &err);

            if (brc != 0) {
                form_open = 30;
                if (city_bld_num == 2u) {
                    /* Shipyard: `0x2D3B8` → `0x97BC(DS:0xAB6E)` — "Info" palette */
                    (void)uw2_palette_load_table(talk_image, talk_image_size,
                                                 UW2_SI_DS_OFFSET +
                                                     UW2_PALETTE_INFO_DS,
                                                 dac_info, "info", &err);
                    uw2_palette_write_dac(dac_info, 0, dac);
                }
                printf("port: building %d '%s' - %s (message %u, menu rec %u, "
                       "items %u, mask 0x%02X)\n",
                       city_bld_want,
                       uw2_portmap_building_name((unsigned)city_bld_want),
                       (brc == 1) ? "greeting+menu" : "refused",
                       (brc == 2) ? rej
                                   : uw2_bld_greeting((unsigned)city_bld_want,
                                                     &city_bld_st),
                       city_bld_menu.record, city_bld_menu.items, city_bld_mask);
                if (city_bld_ba.active) {
                    printf("port: building %d - entry check: %s\n",
                           city_bld_want,
                           (city_bld_entry == UW2_BA_ENTRY_WARN)
                               ? "warning 838"
                               : "fight 839/840");
                    fflush(stdout);
                    city_bld_ba_log();
                    if (city_bld_run) {
                        city_bld_autorun(&form_open);
                    }
                }
                if (city_bld_run && form_open == 30 && city_bld_phase == 1 &&
                    city_bld_item_want >= 0) {
                    if (city_bld_pick((unsigned)city_bld_item_want,
                                      have_menubank ? &menubank : NULL,
                                      &form_open)) {
                        city_bld_autorun(&form_open);
                    }
                } else if (!city_bld_run && city_bld_phase == 1 &&
                           !city_bld_ba.active && city_bld_item_want >= 0) {
                    (void)city_bld_pick((unsigned)city_bld_item_want,
                                        have_menubank ? &menubank : NULL,
                                        &form_open);
                }
                fflush(stdout);
            }
        }
        if (city_bld_form && form_open == 30 && have_save) {
            city_bld_draw(canvas, dir, art_path, have_font ? &font : NULL,
                          have_city_tiles ? &city_tiles : NULL,
                          have_menubank ? &menubank : NULL, city_bld_diag);
        }
        /* `--journal [N]`: JOURNAL — Info tab, item 4 (`0x21040` →
         * `0xFC4:0xE43A` = image `0x1E07A`). `N` — page (default 0);
         * `--journal-pick "r,…"` runs the page loop (`1E5A9`..`1E5DC`) by
         * button selection results (0 / 1 / 255) without a window; `--journal-diag`
         * adds a window line. Palette — "Info" (`DS:0xAB6E`). */
        if ((want_journal || want_journal_pick != NULL) && have_save) {
            if (talk_image != NULL &&
                UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
            city_journal_diag = want_journal_diag;
            /* `1E0DD`: the form opens on the LAST page */
            city_journal_page =
                uw2_jr_open_page(uw2_jr_count(&psave, panel_slot));
            if (want_journal_pick != NULL) {
                const unsigned last =
                    uw2_jr_last_page(uw2_jr_count(&psave, panel_slot));
                const char *p = want_journal_pick;

                while (*p != '\0') {
                    char *end = NULL;
                    const unsigned r = (unsigned)strtoul(p, &end, 10);
                    int cols[2];
                    const unsigned flags =
                        uw2_jr_buttons(city_journal_page, last, cols);
                    const int moved =
                        uw2_jr_page_step(flags, r, &city_journal_page);

                    printf("journal pick: result=%u flags=%u page=%u moved=%d\n",
                           r, flags, city_journal_page, moved);
                    if (moved == 0) {
                        break;
                    }
                    /* digits were not read (`end == p`) — step one character, otherwise
                     * parsing of the non-numeric tail will loop */
                    if (end != NULL && end != p) {
                        p = end;
                    } else {
                        p++;
                    }
                    while (*p == ',' || *p == ' ') {
                        p++;
                    }
                }
                fflush(stdout);
            }
            if (want_journal_page >= 0) {
                city_journal_page = (unsigned)want_journal_page;
            }
            (void)city_open_form(16, canvas, art_path, dir, talk_image,
                                 talk_image_size, &psave, panel_slot,
                                 have_city_tiles ? &city_tiles : NULL,
                                 have_font ? &font : NULL,
                                 have_msg ? &pmsg : NULL,
                                 have_menubank ? &menubank : NULL,
                                 have_msg2 ? &msg2bank : NULL);
            fflush(stdout);
        }
        /* `--crew-list`: crew ship list (`0x23BF6` = image `0x1E5F6`);
         * `--assign-crew [N]`: the same plus the share panel (`0x24897` = `0x1F297`).
         * Palette — "Info" (`DS:0xAB6E`), like the other forms. */
        if ((want_crew_list || want_assign_crew != -1) && have_save) {
            uw2_cl_list cl;
            unsigned hero_no = 0;
            unsigned ship = 0;

            memset(&cl, 0, sizeof cl);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_cl_read(&psave, panel_slot, hero_no, talk_image,
                            talk_image_size, &cl)) {
                if (want_assign_crew >= 0) {
                    for (unsigned k = 0; k < cl.rows; k++) {
                        if (cl.row[k].slot == (unsigned)want_assign_crew) {
                            ship = k;
                        }
                    }
                }
                (void)city_crew_list_draw(canvas, dir, talk_image, talk_image_size,
                                          &cl, have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL);
                printf("port: ship list - rows %u, window height %u\n",
                       cl.rows, uw2_cl_height(cl.rows));
                for (unsigned k = 0; k < cl.rows; k++) {
                    const uw2_cl_row *r = &cl.row[k];

                    printf("crew row: %u|%u|%s|%d|%u|%u|%u|%u|%u|%u|%u|%u\n", k,
                           r->slot, r->name, r->scrapped, r->crew, r->nav,
                           r->look, r->combat, r->load_pct, r->speed,
                           r->nav_pct, r->look_pct);
                }
                if (want_assign_crew != -1 && cl.rows > 0u) {
                    uint8_t shares[3];

                    uw2_ac_shares(&psave, panel_slot, cl.row[ship].slot, shares);
                    (void)city_assign_crew_draw(canvas, dir, talk_image,
                                                talk_image_size, shares,
                                                cl.row[ship].crew,
                                                have_font ? &font : NULL,
                                                have_msg ? &pmsg : NULL);
                    printf("assign crew: %u|%u|%u|%u|%s\n", shares[0], shares[1],
                           shares[2], cl.row[ship].crew, cl.row[ship].name);
                }
                fflush(stdout);
            } else {
                fprintf(stderr, "port: ship list not read\n");
            }
            if (talk_image != NULL &&
                UW2_CL_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_CL_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        /* `--scrap [N]`: Fleet tab, item 3 (`0x20E28` → list `0x1E5F6`
         * + `0x1F512`). Without a number — only the list and selection table; with a
         * slot number — the question for that ship (233 flagship / 234 + YES/NO).
         * Palette — "Info" (`DS:0xAB6E`), like the other forms. */
        if (want_scrap != -1 && have_save) {
            uw2_cl_list cl;
            uw2_sc_pick pick;
            unsigned hero_no = 0;

            memset(&cl, 0, sizeof cl);
            memset(&pick, 0, sizeof pick);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_cl_read(&psave, panel_slot, hero_no, talk_image,
                            talk_image_size, &cl) &&
                uw2_sc_pick_build(&psave, panel_slot, hero_no, &pick)) {
                (void)city_crew_list_draw(canvas, dir, talk_image,
                                          talk_image_size, &cl,
                                          have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL);
                printf("scrap: %u|%u|%u\n", pick.rows, pick.picks,
                       pick.rects);
                for (unsigned k = 0; k < pick.rows; k++) {
                    printf("scrap row: %u|%u|%d\n", k, pick.row_slot[k],
                           uw2_sc_is_scrapped(&psave, panel_slot,
                                              pick.row_slot[k]));
                }
                for (unsigned k = 0; k < pick.rects; k++) {
                    printf("scrap rect: %u|%d|%d|%d|%d\n", k, pick.rect[k][0],
                           pick.rect[k][1], pick.rect[k][2], pick.rect[k][3]);
                }
                if (pick.rows <= 1u) {
                    (void)city_scrap_draw(canvas, dir, art_path,
                                          have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL,
                                          UW2_SC_E_ONE_SHIP, NULL, 0);
                    printf("scrap ask: %u|%s\n", UW2_SC_E_ONE_SHIP,
                           sc_msg_text(have_msg ? &pmsg : NULL,
                                       UW2_SC_E_ONE_SHIP));
                } else if (want_scrap >= 0) {
                    const unsigned ship = (unsigned)want_scrap;
                    const uw2_sc_ask ask =
                        uw2_sc_ask_of(&psave, panel_slot, ship, hero_no);
                    const char *name = "";
                    unsigned number = UW2_SC_E_FLAGSHIP;

                    for (unsigned k = 0; k < cl.rows; k++) {
                        if (cl.row[k].slot == ship) {
                            name = cl.row[k].name;
                        }
                    }
                    if (ask == UW2_SC_ASK_OK) {
                        number = UW2_SC_E_CONFIRM;
                    }
                    (void)city_scrap_draw(canvas, dir, art_path,
                                          have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL, number,
                                          (number == UW2_SC_E_CONFIRM) ? name
                                                                       : NULL,
                                          (ask == UW2_SC_ASK_OK) ? 1 : 0);
                    printf("scrap ask: %u|%s|%s|%d\n", number, name,
                           sc_msg_text(have_msg ? &pmsg : NULL, number),
                           (ask == UW2_SC_ASK_OK) ? 1 : 0);
                }
                fflush(stdout);
            } else {
                fprintf(stderr, "port: ship list not read\n");
            }
            if (talk_image != NULL &&
                UW2_CL_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_CL_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        /* Four tab forms over the ship list:
         *   `--transfer-cargo [N]` — Fleet 6 (`0x20E66` → `0x1FCFE`), N — the row
         *     of the list whose ship is shown (without N — only the unloading area);
         *   `--change-captain` — Crew 0 (`0x20EE0` → `0x1EA0D`);
         *   `--change-duty`    — Crew 1 (`0x20EEC` → `0x1ED01`);
         *   `--transfer-crew`  — Crew 2 (`0x20EF8` → `0x1EF73`).
         * The path is the same as for a menu item (`city_open_form`). */
        if ((want_transfer_cargo != -1 || want_change_captain ||
             want_change_duty || want_transfer_crew || want_rations ||
             want_rearrange || want_cargo_info != -1 || want_log_goods ||
             want_wages || want_discovery != 0 || want_items || want_chart ||
             want_portmap || city_item_num >= 0) && have_save) {
            xfer_ship_row = (want_transfer_cargo >= 0) ? want_transfer_cargo : -1;
            if (want_transfer_cargo != -1) {
                (void)city_open_form(7, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_change_captain) {
                (void)city_open_form(8, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_change_duty) {
                (void)city_open_form(9, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_transfer_crew) {
                (void)city_open_form(10, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_rations) {
                (void)city_open_form(11, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_rearrange) {
                (void)city_open_form(12, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_log_goods) {
                (void)city_open_form(14, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_wages) {
                (void)city_open_form(15, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_portmap) {
                /* Info item 6: port map (`0x1DCCF`) — model of the windows */
                (void)city_open_form(21, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_chart) {
                /* Info item 5: world map (`0x1D709`) */
                (void)city_open_form(20, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
                /* With `--ui-script` (without a window and without "any key closes
                 * the form") the form must be OPEN — otherwise the Chart selector
                 * (`0x158EB`) will not get keys: form 20 = 0x1D810 entirely. */
                form_open = 20;
            }
            if (want_items) {
                /* Info item 2: item list of type `0x8D` */
                (void)city_open_form(19, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (city_item_num >= 0 && city_item_do < 0) {
                /* `--item-card N`: item card `0x29D47` and the Equip/Use
                 * menu `0x20CAE` (as after selection in the list) */
                (void)city_open_form(22, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (city_item_num >= 0 && city_item_do >= 0) {
                /* `--item-do 0|1`: menu branch (Equip/Use) → window `0x29D6F`
                 * (message or clock) or question 378 with YES/NO */
                const int f = city_item_choice(&psave, panel_slot, talk_image,
                                               talk_image_size,
                                               (unsigned)city_item_num,
                                               city_item_do, -1);

                if (f != 0) {
                    (void)city_open_form(f, canvas, art_path, dir, talk_image,
                                         talk_image_size, &psave, panel_slot,
                                         have_city_tiles ? &city_tiles : NULL,
                                         have_font ? &font : NULL,
                                         have_msg ? &pmsg : NULL,
                                         have_menubank ? &menubank : NULL,
                                         have_msg2 ? &msg2bank : NULL);
                }
            }
            if (want_discovery != 0) {
                /* Info item 3: `--discovery` — list of discoveries (type `0x92`),
                 * `--discovery N` — discovery panel for `COLONY.DAT` record N */
                (void)city_open_form((want_discovery == 2) ? 18 : 17, canvas,
                                     art_path, dir, talk_image, talk_image_size,
                                     &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
            }
            if (want_cargo_info != -1) {
                /* `--cargo-info [N]`: the number is the SHIP SLOT (the list `0x1D375`
                 * is not ported, same as for Ship Info) */
                xfer_ship_row = (want_cargo_info >= 0) ? want_cargo_info : 0;
                (void)city_open_form(13, canvas, art_path, dir, talk_image,
                                     talk_image_size, &psave, panel_slot,
                                     have_city_tiles ? &city_tiles : NULL,
                                     have_font ? &font : NULL,
                                     have_msg ? &pmsg : NULL,
                                     have_menubank ? &menubank : NULL,
                                     have_msg2 ? &msg2bank : NULL);
                xfer_ship_row = -1;
            }
            xfer_ship_row = -1;
            /* "Info" palette (`DS:0xAB6E`) — same as the other forms */
            if (talk_image != NULL &&
                UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        /* `--hero-info`: the "Hero Info" form (`0x21EE3`) over the city screen
         * ("Info" palette, `DS:0xAB6E`). */
        if (want_hero_info && have_save) {
            uw2_hi_card hc;
            unsigned hero_no = 0;

            memset(&hc, 0, sizeof hc);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (uw2_hi_read(&psave, panel_slot, hero_no, &hc)) {
                (void)city_hero_info_draw(canvas, talk_image, talk_image_size, &hc,
                                          &city_tiles, have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL,
                                          have_menubank ? &menubank : NULL);
                printf("port: Hero Info - gold %lu (coins %u, ingots %u), "
                       "fame %u/%u/%u\n", (unsigned long)hc.gold, hc.coins,
                       hc.ingots, hc.fame[0], hc.fame[1], hc.fame[2]);
                printf("hero info: %lu|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u\n",
                       (unsigned long)hc.gold, hc.coins, hc.ingots, hc.fame[0],
                       hc.fame[1], hc.fame[2], hc.friendship[0],
                       hc.friendship[1], hc.friendship[2], hc.friendship[3],
                       hc.friendship[4], hc.friendship[5]);
                fflush(stdout);
            } else {
                fprintf(stderr, "port: Hero Info card not read\n");
            }
            if (talk_image != NULL &&
                UW2_HI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_HI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        /* `--mate-info [N]`: the "Mate Info" form (`0x21B15`) over the city screen.
         * Palette — "Info" (`DS:0xAB6E`), as with the other cards. */
        if (want_mate_info != -1 && have_save) {
            uw2_mc_card mc;
            unsigned hero_no = 0;
            int sail = want_mate_info;

            memset(&mc, 0, sizeof mc);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (sail == -2) {
                sail = uw2_mc_first_sailor(&psave, panel_slot, hero_no);
            }
            if (sail >= 0 &&
                uw2_mc_read(&psave, panel_slot, (unsigned)sail, 1u, talk_image,
                            talk_image_size, &mc)) {
                (void)city_mate_info_draw(canvas, dir, talk_image,
                                          talk_image_size, &mc, &city_tiles,
                                          have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL);
                printf("port: Mate Info — sailor %d «%s» «%s», age %u, "
                       "portrait %u, Duty %u, nation %u, ship «%s» (%d)\n",
                       sail, mc.first, mc.last, mc.age, mc.portrait, mc.duty,
                       mc.nation, mc.ship_name, mc.has_ship);
                printf("mate info: %d|%s|%s|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%s|%u|"
                       "%u|%u|%u|%u\n",
                       sail, mc.first, mc.last, mc.age, mc.portrait,
                       mc.portrait_special, mc.nation, mc.duty,
                       mc.is_protagonist, mc.has_ship, mc.ship_slot, mc.rank,
                       mc.wages, mc.nav_level, mc.ship_name, mc.nav_exp,
                       mc.battle_level, mc.battle_exp, mc.skills, mc.mode);
                printf("mate attrs:");
                for (unsigned k = 0; k < 7u; k++) {
                    printf(" %u", mc.attr[k]);
                }
                printf("\n");
                fflush(stdout);
            } else {
                fprintf(stderr, "port: Mate Info card not read (sailor %d)\n",
                        sail);
            }
            if (talk_image != NULL &&
                UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        /* `--ship-info [N]`: the "Ship Info" form (`0x21415`) over the city screen.
         * Palette — "Info" (`DS:0xAB6E`, `0x97BC` in `0x1D3F6`), so the DAC
         * is rewritten with its table: the card and the background around it are shown
         * in that palette. */
        if (want_ship_info != -1 && have_save) {
            uw2_si_card sc;
            unsigned hero_no = 0;
            int ship = want_ship_info;

            memset(&sc, 0, sizeof sc);
            (void)uw2_save_protagonist(&psave, panel_slot, &hero_no);
            if (ship == -2) {
                /* key without a number: the first occupied ship slot of the active fleet */
                ship = uw2_si_first_ship(&psave, panel_slot, hero_no);
            }
            if (ship >= 0 &&
                uw2_si_read(&psave, panel_slot, hero_no, (unsigned)ship,
                            talk_image, talk_image_size, &sc)) {
                (void)city_ship_info_draw(canvas, art_path, dir, talk_image,
                                          talk_image_size, &sc, &city_tiles,
                                          have_font ? &font : NULL,
                                          have_msg ? &pmsg : NULL,
                                          have_menubank ? &menubank : NULL);
                printf("port: Ship Info — slot %u, type %u «%s», name «%s», "
                       "crew %u, guns %u (type %u), durability %u/%u, "
                       "speed %u, cargo %u, load %u%%\n",
                       sc.ship, sc.type, sc.model, sc.name, sc.crew, sc.guns,
                       sc.gun_type, sc.durability, sc.durability_max, sc.speed,
                       sc.cargo, sc.load_pct);
                printf("ship info: %u|%u|%s|%s|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|"
                       "%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%s|%s|%u|%u\n",
                       sc.ship, sc.type, sc.model, sc.name, sc.crew,
                       sc.durability, sc.durability_max, sc.tacking, sc.power,
                       sc.guns, sc.gun_type, sc.gun_spaces, sc.bunk,
                       sc.inst_capacity, sc.min_crew, sc.model_tacking,
                       sc.model_power, sc.capacity, sc.water, sc.food,
                       sc.lumber, sc.shot, sc.nav, sc.look, sc.combat, sc.cargo,
                       sc.load_all, sc.load_pct, sc.health, sc.captain_first,
                       sc.captain_last, sc.speed, sc.figurehead);
                printf("ship rows:");
                for (unsigned k = 0; k < UW2_SI_ROWS; k++) {
                    printf(" %u/%u", sc.row_value[k], sc.row_max[k]);
                }
                printf("\n");
                printf("ship extra: %u %u %u %u %u %u %u %u %u %u %u\n",
                       sc.captain, sc.nav_level, sc.battle_level, sc.seamanship,
                       sc.portrait, sc.portrait_special, sc.wind, sc.speed_s,
                       sc.nav_pct, sc.look_pct, sc.instance);
                fflush(stdout);
            } else {
                fprintf(stderr, "port: Ship Info card not read (slot %d)\n",
                        ship);
            }
            /* "Info" palette to the dump */
            if (talk_image != NULL &&
                UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS + UW2_PALETTE_BYTES <=
                    talk_image_size &&
                uw2_palette_load_table(talk_image, talk_image_size,
                                       UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS,
                                       dac_info, "info", &err)) {
                uw2_palette_write_dac(dac_info, 0, dac);
            }
        }
        splash_render_dac(canvas, 640, 400, dac, rgb);
        if (!write_bmp24(dump_path, &dump_frame, &err)) {
            fprintf(stderr, "port: dump: %s\n", err.text);
            goto done;
        }
        printf("port: dump %s\n", dump_path);
    }
    if (!want_window && city_ui_script == NULL) {
        rc = 0;
        goto done;
    }
    /* `--ui-script`: the same event loop, but WITHOUT a window and without SDL — events
     * are taken from the scenario string (`city_ui_next`). This is the only way
     * to check through the gate what the player sees: a click on the side menu and the palette
     * after the form. */
    if (city_ui_script == NULL && !SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "port: SDL_Init: %s\n", SDL_GetError());
        goto done;
    }
    {
        SDL_Window *window = NULL;
        SDL_Renderer *renderer = NULL;
        SDL_Texture *texture = NULL;
        int running = 0;

        if (city_ui_script != NULL) {
            running = 1;
            scale = 1;               /* scenario coordinates — frame pixels */
        } else {
            window = SDL_CreateWindow("Uncharted Waters: NH - port",
                                      640 * scale, 400 * scale,
                                      SDL_WINDOW_RESIZABLE);
            renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
            texture = renderer ? SDL_CreateTexture(renderer,
                SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STATIC, 640, 400) : NULL;
            running = (window && renderer && texture) ? 1 : 0;
        }
        if (!running) {
            fprintf(stderr, "port: SDL: %s\n", SDL_GetError());
        } else {
            uw2_palette_fade fade;
            if (window != NULL) {
                SDL_StartTextInput(window);
            }
            if (texture != NULL) {
                SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
            }
            /* reveal: 0x8BDE `call 0x98B1` */
            uw2_palette_fade_init(&fade, brg, NULL);
            memset(fade.shown, 0, sizeof(fade.shown));
            for (int st = 0; st < UW2_PALETTE_FADE_MAX; ++st) {
                (void)uw2_palette_fade_step(&fade, dac);
                if (texture == NULL) {
                    continue;
                }
                splash_render_dac(canvas, 640, 400, dac, rgb);
                SDL_UpdateTexture(texture, NULL, rgb, 640 * 3);
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                SDL_Delay(30);
            }
            printf("port: arrows/8-2-4-6 — go, compass (mouse) — go, "
                   "/ * + = — panel tabs, Esc — form/menu/exit\n");
            fflush(stdout);
            /* City frame on a timer: the game runs the `0x20BDC` loop once every
             * 8 timer units (Graphics Delay; 4 without it), INT 08h runs at
             * 18.2 Hz, so ~440 ms per pass; per pass the citizens take ONE
             * step (`0x5FA6` is called from the pass, 0x20D51). */
            {
                city_ui_run uis;
                Uint64 next_pass = SDL_GetTicks() +
                                   (Uint64)(UW2_CIT_PASS_MS);
                int pending_dir = -1;        /* player step in this frame */
                /* 1 — releasing the button after the click that opened the form
                 * or the side menu is not counted as an event (otherwise the same click
                 * manages to reach the form handler as a "click outside the window"). */
                int mouse_swallow = 0;

                memset(&uis, 0, sizeof uis);
                uis.p = (city_ui_script != NULL) ? city_ui_script : "";
                while (running) {
                    SDL_Event ev;
                    int redraw = 0;
                    int have_ev;
                    int ui_wait = 0;
                    int ui_pass = 0;

                    if (city_ui_script != NULL) {
                        const int r = city_ui_next(&uis, &ev);

                        if (r == 0) {
                            running = 0;     /* scenario ended */
                            break;
                        }
                        ui_wait = (r == -1);
                        ui_pass = (r == -2);
                        have_ev = (r > 0);
                    } else {
                        have_ev = SDL_PollEvent(&ev);
                    }
                    if (!have_ev) {
                        if (city_ui_script == NULL) {
                            SDL_Delay(16);
                        }
                        /* The citizens' pass (`0x20D51`) is a FRAME REDRAW, not
                         * a "frame without a form": the game calls the pass from the same
                         * `0x20BDC` loop where the form is drawn over the screen and
                         * where the DAC is already switched to the "Info" palette (`0x97BC`).
                         * Previously `city_render_frame` + `city_present` stood here
                         * BYPASSING the form — and on a citizen tick the form disappeared, and
                         * the screen remained in the "Info" palette (session 20). */
                        if (ui_pass || (city_ui_script == NULL &&
                                        frame.citizens != NULL &&
                                        SDL_GetTicks() >= next_pass)) {
                            if (city_ui_script == NULL) {
                                next_pass = SDL_GetTicks() +
                                            (Uint64)UW2_CIT_PASS_MS;
                            }
                            (void)uw2_cit_step(&citizens, &pm, &za, za_port,
                                               &player, city_tick,
                                               cit_guard.have ? &cit_guard : NULL);
                            redraw = 1;
                        } else if (ui_wait) {
                            /* `wait` — just redraw the frame */
                            redraw = 1;
                        } else {
                            continue;
                        }
                    }
                /* Esc is the LAST in the state chain (session 21): while a form
                 * or tab menu is open, Esc belongs to them (`0x1541A`
                 * `0x1B` → list closed, menu again; `0x13C8F` → menu
                 * closed), and only when nothing is open is it an exit from
                 * the port. Previously `SDLK_ESCAPE` stood here unconditionally, and
                 * "Esc closes the form" did not work in the window (§36.5). */
                if (ev.type == SDL_EVENT_QUIT ||
                    (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE &&
                     form_open == 0 && pmenu_open == 0)) {
                    if (ev.type == SDL_EVENT_KEY_DOWN) {
                        printf("port: Esc — form and menu closed, exiting game\n");
                        fflush(stdout);
                    }
                    running = 0;
                    continue;
                }
                if (mouse_swallow != 0) {
                    if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                        mouse_swallow = 0;
                        printf("port: button release after click — "
                               "swallowed\n");
                        fflush(stdout);
                        continue;
                    }
                    if (ev.type == SDL_EVENT_KEY_DOWN) {
                        mouse_swallow = 0;
                    }
                }
                if (ev.type == SDL_EVENT_KEY_DOWN && form_open != 0 &&
                    (form_open == 14 || form_open == 15 || form_open == 17 ||
                          form_open == 19)) {
                    /* The COMMON LIST form: keys are handled by the `0x1541A` loop
                     * (arrows/pages — cursor and scrolling, Enter — select,
                     * Esc — exit). For Wages, after selecting a sailor `0x20AC9`
                     * asks for the fee — the number entry `0x5742` (limit 2000). */
                    unsigned ltype = 0;
                    uint8_t lrec[UW2_XF_MATES_MAX];
                    uw2_lst_geom lg;
                    unsigned lcount = 0;
                    unsigned key = 0;

                    lcount = city_list_form_load(&psave, panel_slot,
                                                 (unsigned)form_open, &ltype,
                                                 lrec, sizeof lrec);
                    city_lst_live_get(talk_image, talk_image_size);
                    (void)uw2_lst_live_geom(&city_lst_live, ltype, lcount, &lg);
                    /* the key cancels an unfinished mouse capture */
                    city_drag_on = 0;
                    city_thumb_on = 0;
                    switch (ev.key.key) {
                    case SDLK_UP: key = UW2_LST_KEY_UP; break;
                    case SDLK_DOWN: key = UW2_LST_KEY_DOWN; break;
                    case SDLK_LEFT: key = UW2_LST_KEY_LEFT; break;
                    case SDLK_RIGHT: key = UW2_LST_KEY_RIGHT; break;
                    case SDLK_PAGEUP: key = UW2_LST_KEY_LEFT; break;
                    case SDLK_PAGEDOWN: key = UW2_LST_KEY_RIGHT; break;
                    case SDLK_RETURN: case SDLK_KP_ENTER:
                        key = UW2_LST_KEY_ENTER; break;
                    case SDLK_ESCAPE: key = UW2_LST_KEY_ESC; break;
                    default: key = 0u; break;
                    }
                    if (city_num_active != 0) {
                        /* fee entry `0x5742`: digits, Backspace, Enter, Esc */
                        if (ev.key.key >= SDLK_0 && ev.key.key <= SDLK_9) {
                            if (city_num_len < 6u) {
                                city_num_val = city_num_val * 10u +
                                               (unsigned long)(ev.key.key - SDLK_0);
                                city_num_len++;
                            }
                            redraw = 1;
                        } else if (ev.key.key == SDLK_BACKSPACE) {
                            city_num_val /= 10u;
                            if (city_num_len > 0u) city_num_len--;
                            redraw = 1;
                        } else if (key == UW2_LST_KEY_ENTER) {
                            unsigned long accepted = 0;
                            const unsigned res = uw2_num_accept(city_num_cur,
                                                                UW2_WG_MAX,
                                                                city_num_val, 0,
                                                                &accepted);

                            printf("port: pay %lu — %s\n", city_num_val,
                                   (res == UW2_NUM_OK) ? "accepted"
                                                       : "outside [current, 2000]");
                            if (res == UW2_NUM_OK) {
                                const unsigned om = uw2_wg_offer(&psave,
                                                                 panel_slot,
                                                                 city_num_who,
                                                                 (unsigned)accepted);

                                printf("port: Wages — message %u\n", om);
                                city_num_active = 0;
                            } else {
                                city_num_val = 0u;
                                city_num_len = 0u;
                            }
                            fflush(stdout);
                            redraw = 1;
                        } else if (key == UW2_LST_KEY_ESC) {
                            (void)uw2_num_accept(city_num_cur, UW2_WG_MAX,
                                                 city_num_val, 1, NULL);
                            printf("port: pay offer cancelled ([0x8E9E])\n");
                            fflush(stdout);
                            city_num_active = 0;
                            redraw = 1;
                        }
                    } else if (key == UW2_LST_KEY_ESC) {
                        /* Esc — the form closes, the tab menu opens */
                        form_open = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank,
                                               (ltype == 0x86u)
                                                   ? UW2_PORTMENU_CREW
                                                   : ((ltype ==
                                                       UW2_INF_DISC_LISTTYPE ||
                                                   ltype == UW2_INF_ITEM_LISTTYPE)
                                                          ? UW2_PORTMENU_INFO
                                                          : UW2_PORTMENU_FLEET),
                                               1, &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask =
                                uw2_portmenu_mask(pmenu.tab, &pm_state);
                        }
                        printf("port: list closed (Esc) — tab menu "
                               "opened again\n");
                        fflush(stdout);
                        redraw = 1;
                    } else if (key != 0u) {
                        unsigned idx = 0;
                        const unsigned step = uw2_lst_step(key, &lg, lcount,
                                                            &city_lsel, &idx);

                        printf("port: list — key 0x%X, step %u, cursor %u, "
                               "v4 %u%s\n", key, step, city_lsel.cursor,
                               city_lsel.scroll,
                               (step == UW2_LST_STEP_SELECT) ? " (choice)" : "");
                        if (step == UW2_LST_STEP_SELECT && idx < lcount) {
                            if (form_open == 19) {
                                /* Item (`0x2A32E`): item card
                                 * `0x29D47` + a menu of 2 items `0x20CAE` */
                                city_item_num = (int)lrec[idx];
                                city_item_cursor = 0;
                                form_open = 22;
                                printf("port: item %u selected — card "
                                       "(0x29D47) and Equip/Use menu (0x20CAE)\n",
                                       lrec[idx]);
                            } else if (form_open == 17) {
                                /* Discovery: opening selection → panel (`0x34D7D`) */
                                city_disc_rec = lrec[idx];
                                form_open = 18;
                                printf("port: opening %u selected — panel\n",
                                       city_disc_rec);
                            } else {
                                city_list_select(&psave, panel_slot,
                                                 (unsigned)form_open,
                                                 talk_image, talk_image_size,
                                                 lrec[idx]);
                            }
                        }
                        if (step == UW2_LST_STEP_SCROLL) {
                            /* `15378`: v4 of the scroll — into the live record */
                            (void)uw2_lst_live_scroll(&city_lst_live, ltype,
                                                      city_lsel.scroll);
                        }
                        fflush(stdout);
                        redraw = 1;
                    }
                }
                else if ((ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                          ev.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                          ev.type == SDL_EVENT_MOUSE_MOTION) &&
                         form_open != 0 &&
                         (form_open == 14 || form_open == 15 ||
                          form_open == 17 || form_open == 19)) {
                    /* MOUSE in the list (session 19): `0x14EC3` — dragging the window
                     * by the title bar, `0x150C4` — a click (Esc outside the window, Enter on
                     * a row, scrolling on the bar, dragging the thumb), `0x13200`
                     * — the cursor lands on the row under the mouse. LMB is 0x0D, RMB
                     * — 0x1B (`0x13098` → `0x4E66`). */
                    unsigned ltype = 0;
                    uint8_t lrec[UW2_XF_MATES_MAX];
                    uw2_lst_geom lg;
                    unsigned lcount = 0;
                    int mx = 0;
                    int my = 0;
                    float wxm = 0.0f;
                    float wym = 0.0f;

                    lcount = city_list_form_load(&psave, panel_slot,
                                                 (unsigned)form_open, &ltype,
                                                 lrec, sizeof lrec);
                    city_lst_live_get(talk_image, talk_image_size);
                    (void)uw2_lst_live_geom(&city_lst_live, ltype, lcount, &lg);
                    if (ev.type == SDL_EVENT_MOUSE_MOTION) {
                        wxm = ev.motion.x;
                        wym = ev.motion.y;
                    } else {
                        wxm = ev.button.x;
                        wym = ev.button.y;
                    }
                    city_mouse_canvas(window, wxm, wym, &mx, &my);
                    if (lcount == 0u || city_num_active != 0) {
                        /* list empty / number entry `0x5742` in progress — mouse does not act */
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                               ev.button.button == SDL_BUTTON_LEFT) {
                        if (uw2_lst_drag_hit(&lg, mx, my)) {
                            /* 1. `0x14EC3`: title bar — dragging the window */
                            uw2_lst_drag_begin(&lg, mx, my, &city_drag_off);
                            city_drag_col = (int)lg.v0;
                            city_drag_y = (int)lg.v1;
                            city_drag_geom = lg;
                            city_drag_on = 1;
                            printf("port: list — header capture (mouse %d,%d): "
                                   "offset dcol %d dy %d\n", mx, my,
                                   city_drag_off.dcol, city_drag_off.dy);
                        } else {
                            unsigned step = UW2_LST_STEP_NONE;
                            int grab = -1;
                            const unsigned mkey = uw2_lst_click(
                                &lg, lcount, mx, my, &city_lsel, &step, &grab);

                            printf("port: list — click (mouse %d,%d): key 0x%X, "
                                   "step %u, cursor %u, v4 %u\n", mx, my, mkey,
                                   step, city_lsel.cursor, city_lsel.scroll);
                            if (grab >= 0) {
                                city_thumb_on = 1;
                                city_thumb_grab = grab;
                                printf("port: list — slider grab "
                                       "(gap %d)\n", grab);
                            } else if (mkey == UW2_LST_KEY_ESC) {
                                /* `0x152CC`: click outside the window — Esc, list closed */
                                form_open = 0;
                                uw2_palette_write_dac(brg, 0, dac);
                                if (have_menubank &&
                                    uw2_portmenu_build(&menubank,
                                                       (ltype == 0x86u)
                                                           ? UW2_PORTMENU_CREW
                                                           : ((ltype ==
                                                               UW2_INF_DISC_LISTTYPE ||
                                                               ltype == UW2_INF_ITEM_LISTTYPE)
                                                                  ? UW2_PORTMENU_INFO
                                                                  : UW2_PORTMENU_FLEET),
                                                       1, &pmenu, &err)) {
                                    pmenu_cursor = 0;
                                    pmenu_open = 1;
                                    frame.pmenu = &pmenu;
                                    frame.pmenu_mask = uw2_portmenu_mask(
                                        pmenu.tab, &pm_state);
                                }
                                printf("port: list closed (click outside window) — "
                                       "tab menu opened again\n");
                            } else if (mkey == UW2_LST_KEY_ENTER) {
                                /* `0x153D9`: the cursor lands on the row under the mouse;
                                 * `0x1540D`: a click past a row does not deliver Enter */
                                unsigned cur = 0;

                                if (uw2_lst_hover(&lg, mx, my, &cur)) {
                                    const unsigned idx =
                                        city_lsel.scroll + cur;

                                    city_lsel.cursor = cur;
                                    printf("port: list — cursor under mouse: "
                                           "row %u\n", cur);
                                    if (idx < lcount) {
                                        if (form_open == 19) {
                                            city_item_num = (int)lrec[idx];
                                            city_item_cursor = 0;
                                            form_open = 22;
                                            printf("port: item %u selected "
                                                   "(mouse) — card "
                                                   "(0x29D47) and Equip/Use menu\n",
                                                   lrec[idx]);
                                        } else if (form_open == 17) {
                                            city_disc_rec = lrec[idx];
                                            form_open = 18;
                                            printf("port: opening %u selected "
                                                   "(mouse) — panel\n",
                                                   city_disc_rec);
                                        } else {
                                            city_list_select(&psave, panel_slot,
                                                             (unsigned)form_open,
                                                             talk_image,
                                                             talk_image_size,
                                                             lrec[idx]);
                                        }
                                    }
                                } else {
                                    printf("port: list — click outside row "
                                           "(Enter not passed, [0xA558] = 0)\n");
                                }
                            }
                            if (step == UW2_LST_STEP_SCROLL) {
                                (void)uw2_lst_live_scroll(&city_lst_live, ltype,
                                                          city_lsel.scroll);
                            }
                        }
                        redraw = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_MOTION &&
                               city_drag_on != 0) {
                        /* 2. `0x14F6F`: drag loop — while the button
                         * is held, the outline window follows the mouse */
                        int col = city_drag_col;
                        int oy = city_drag_y;

                        uw2_lst_drag_move(&lg, &city_drag_off, mx, my, &col,
                                          &oy);
                        if (col != city_drag_col || oy != city_drag_y) {
                            city_drag_col = col;
                            city_drag_y = oy;
                            printf("port: list — drag outline: "
                                   "column %d, y %d\n", col, oy);
                            redraw = 1;
                        }
                    } else if (ev.type == SDL_EVENT_MOUSE_MOTION &&
                               city_thumb_on != 0) {
                        /* 3. `0x151B9`: thumb — scroll by mouse */
                        unsigned sc = city_lsel.scroll;

                        if (uw2_lst_thumb_move(&lg, lcount, city_thumb_grab, my,
                                               &sc) != 0) {
                            city_lsel.scroll = sc;
                            (void)uw2_lst_live_scroll(&city_lst_live, ltype,
                                                      sc);
                            printf("port: list — slider: v4 %u\n", sc);
                            redraw = 1;
                        }
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP &&
                               city_drag_on != 0) {
                        /* 4. `0x1503C`: released — shift into the `DS:0x122C` record */
                        int dcol = 0;
                        int dy = 0;

                        city_drag_on = 0;
                        if (uw2_lst_drag_commit(&lg, city_drag_col,
                                                city_drag_y, &dcol,
                                                &dy) != 0) {
                            (void)uw2_lst_live_move(&city_lst_live, ltype,
                                                    (unsigned)city_drag_col,
                                                    (unsigned)city_drag_y);
                            printf("port: list dragged — shift of %d columns, "
                                   "%d pixels; window of type %u now in "
                                   "(%u, %u)\n", dcol, dy, ltype,
                                   (unsigned)city_drag_col,
                                   (unsigned)city_drag_y);
                        } else {
                            printf("port: list — window stayed in place\n");
                        }
                        redraw = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP &&
                               city_thumb_on != 0) {
                        city_thumb_on = 0;
                        printf("port: list — slider released: v4 %u\n",
                               city_lsel.scroll);
                        redraw = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                               ev.button.button == SDL_BUTTON_RIGHT) {
                        /* RMB = 0x1B (`0x13098`: 0x82 → 0x1B) */
                        form_open = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank,
                                               (ltype == 0x86u)
                                                   ? UW2_PORTMENU_CREW
                                                   : ((ltype ==
                                                       UW2_INF_DISC_LISTTYPE ||
                                                   ltype == UW2_INF_ITEM_LISTTYPE)
                                                          ? UW2_PORTMENU_INFO
                                                          : UW2_PORTMENU_FLEET),
                                               1, &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask =
                                uw2_portmenu_mask(pmenu.tab, &pm_state);
                        }
                        printf("port: list closed (RMB = 0x1B) — tab menu "
                               "opened again\n");
                        redraw = 1;
                    }
                    fflush(stdout);
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 16) {
                    /* JOURNAL: page button selection `0xFC4:0x39AE` → `0x1347C`:
                     * "4"/Left and "6"/Right — `[0xA568]`, Enter — confirm,
                     * Esc or "0" — cancel/exit. The page changes via
                     * `1E5A9`..`1E5DC`. (In the port, Esc is intercepted earlier by
                     * the game exit, so in the window the cancel is "0".)
                     * LMB is also key 0x0D (`0x13098`), and `0x13200` before that
                     * sets `[0xA568]` to the button under the mouse. */
                    unsigned key = 0u;
                    unsigned last;
                    int jcols[2];
                    unsigned flags;
                    unsigned res;

                    last = uw2_jr_last_page(uw2_jr_count(&psave, panel_slot));
                    flags = uw2_jr_buttons(city_journal_page, last, jcols);
                    if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        const int jfx =
                            (scale > 0) ? (int)(ev.button.x / (float)scale)
                                        : (int)ev.button.x;
                        const int jfy =
                            (scale > 0) ? (int)(ev.button.y / (float)scale)
                                        : (int)ev.button.y;

                        key = UW2_JR_KEY_ENTER;
                        if (jfy >= (int)UW2_JR_BTN_Y &&
                            jfy < (int)(UW2_JR_BTN_Y + UW2_JR_BTN_H)) {
                            for (unsigned b = 0; b < ((flags == 3u) ? 2u : 1u);
                                 b++) {
                                const int bx = jcols[b] * 8;

                                if (jfx >= bx &&
                                    jfx < bx + (int)(UW2_JR_BTN_W * 8u)) {
                                    city_journal_sel = b;
                                    printf("port: journal — button %u under "
                                           "mouse (%d,%d)\n", b, jfx, jfy);
                                }
                            }
                        }
                        mouse_swallow = 1;
                    } else switch (ev.key.key) {
                    case SDLK_LEFT: case SDLK_4: key = UW2_JR_KEY_LEFT; break;
                    case SDLK_RIGHT: case SDLK_6: key = UW2_JR_KEY_RIGHT; break;
                    case SDLK_RETURN: case SDLK_KP_ENTER:
                        key = UW2_JR_KEY_ENTER; break;
                    case SDLK_ESCAPE: key = UW2_JR_KEY_ESC; break;
                    case SDLK_0: key = UW2_JR_KEY_CANCEL; break;
                    default: key = 0u; break;
                    }
                    if (flags == 0u) {
                        /* `1E569: cmp byte [bp-1],0; je 0x1E5DF` — there are NO page buttons
                         * (the journal is a single page): the game calls `0x23085`
                         * (waits for a key — which is the current event) and
                         * exits `0x7690` without changing the page. In the port below
                         * there was a selection of a single "button", and Enter turned
                         * the page into 0xFFFFFFFF (session 20). */
                        form_open = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, UW2_PORTMENU_INFO, 1,
                                               &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask =
                                uw2_portmenu_mask(UW2_PORTMENU_INFO, &pm_state);
                        }
                        printf("port: journal closed (no page buttons — "
                               "`1E569`, page %u)\n", city_journal_page);
                        fflush(stdout);
                        redraw = 1;
                        continue;
                    }
                    if (key == 0u) {
                        redraw = 1;
                        continue;
                    }
                    res = uw2_jr_pick_step(key,
                                           (flags == 3u) ? 2u : 1u,
                                           &city_journal_sel);
                    if (res == UW2_JR_PICK_NONE) {
                        printf("port: journal — button %u of %u\n",
                               city_journal_sel,
                               (flags == 3u) ? 2u : 1u);
                        fflush(stdout);
                        redraw = 1;
                        continue;
                    }
                    if (uw2_jr_page_step(flags, res, &city_journal_page) == 0) {
                        /* cancel — journal closed, Info tab menu again */
                        form_open = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, UW2_PORTMENU_INFO, 1,
                                               &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask =
                                uw2_portmenu_mask(UW2_PORTMENU_INFO, &pm_state);
                        }
                        printf("port: journal closed (button selection cancelled)\n");
                    } else {
                        printf("port: journal — page %u\n",
                               city_journal_page);
                        city_journal_sel = 0u;
                    }
                    fflush(stdout);
                    redraw = 1;
                }
                else if (ev.type == SDL_EVENT_KEY_DOWN && form_open == 18) {
                    /* Discovery panel: `0x34E82` — waiting for a key
                     * (`0xFC4:0x4638`) and returning to the discovery list (`0x1CE49`) */
                    form_open = 17;
                    printf("port: opening panel closed — openings list "
                           "again\n");
                    fflush(stdout);
                    redraw = 1;
                }
                else if (ev.type == SDL_EVENT_TEXT_INPUT &&
                         city_bld_ba.active &&
                         city_bld_ba.kind == UW2_BA_KIND_TEXT) {
                    const char *p = ev.text.text;

                    while (p != NULL && *p != '\0') {
                        const int out = uw2_ba_text_input(
                            &city_bld_ba, &city_bld_ba_ctx,
                            (unsigned char)*p);

                        city_bld_ba_outcome(out, &form_open);
                        p++;
                    }
                    fflush(stdout);
                    redraw = 1;
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 23) {
                    /* Equip/Use message window (`0x29D6F`): `0xFC4:0x4638` —
                     * wait for a key, `0x7690`, and the list again (`0x2A371`) */
                    printf("port: item window closed — items list "
                           "again\n");
                    fflush(stdout);
                    city_lsel.cursor = 0u;
                    city_lsel.scroll = 0u;
                    form_open = 19;
                    redraw = 1;
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 24) {
                    /* question 378 "Will you put it on?" + YES/NO
                     * (`0xFC4:0x4529`): Enter/LMB — yes, Esc/RMB — no; after
                     * the answer `0xFC4:0x4638` and the list again */
                    int yes = 1;

                    if (ev.type == SDL_EVENT_KEY_DOWN) {
                        yes = (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_N)
                                  ? 0
                                  : 1;
                    } else {
                        mouse_swallow = 1;
                    }
                    (void)city_item_choice(&psave, panel_slot, talk_image,
                                           talk_image_size,
                                           (unsigned)city_item_num, 0, yes);
                    city_lsel.cursor = 0u;
                    city_lsel.scroll = 0u;
                    form_open = 19;
                    redraw = 1;
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 22) {
                    /* Item CARD + Equip/Use menu (`0x20CAE` / `0x13E31`):
                     * arrows — cursor, Enter — select, Esc — back to the list
                     * (`0x2A34A: 0x7690` and the list again). */
                    uw2_portmenu ipm;
                    int key = 0;             /* 0 — no, 1 — Enter, 2 — Esc */

                    memset(&ipm, 0, sizeof ipm);
                    (void)city_item_menu_build(have_menubank ? &menubank : NULL,
                                               &ipm);
                    if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        const int mfx =
                            (scale > 0) ? (int)(ev.button.x / (float)scale)
                                        : (int)ev.button.x;
                        const int mfy =
                            (scale > 0) ? (int)(ev.button.y / (float)scale)
                                        : (int)ev.button.y;
                        const int hit = uw2_portmenu_hit(&ipm, mfx, mfy);

                        mouse_swallow = 1;
                        if (hit >= 0) {
                            city_item_cursor = hit;
                            key = 1;
                        }
                    } else {
                        switch (ev.key.key) {
                        case SDLK_UP: case SDLK_DOWN:
                            city_item_cursor = 1 - (city_item_cursor & 1);
                            break;
                        case SDLK_RETURN: case SDLK_KP_ENTER: key = 1; break;
                        case SDLK_ESCAPE: key = 2; break;
                        default: break;
                        }
                    }
                    if (key == 2) {
                        printf("port: item card closed (Esc) — list "
                               "of items again\n");
                        fflush(stdout);
                        city_lsel.cursor = 0u;
                        city_lsel.scroll = 0u;
                        form_open = 19;
                        redraw = 1;
                    } else if (key == 1) {
                        const int nf = city_item_choice(
                            &psave, panel_slot, talk_image, talk_image_size,
                            (unsigned)city_item_num, city_item_cursor, -1);
                        printf("port: item %u — selected item %d «%s» → form "
                               "%d\n", city_item_num, city_item_cursor,
                               (city_item_cursor == 0) ? "Equip" : "Use", nf);
                        fflush(stdout);
                        if (nf != 0) {
                            form_open = nf;
                        } else {
                            city_lsel.cursor = 0u;
                            city_lsel.scroll = 0u;
                            form_open = 19;
                        }
                        redraw = 1;
                    }
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           (ev.button.button == SDL_BUTTON_LEFT ||
                            ev.button.button == SDL_BUTTON_RIGHT)) ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_UP &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 20) {
                    /* Chart: cell picker `0x158EB` (file `0x1AEEB`).
                     * Arrows/8-2-4-6 move the cell (`0x159C4`..`0x15A36`),
                     * Enter accepts it (`0x15986` → `0x15A74`); the 2×2 bits
                     * at `DS:0xF6C` open → close view (`0x1D8F6`), otherwise
                     * the picker starts at the accepted cell (the game passes
                     * `[bp-0xC]` again). Esc/"0" — exit (`0x15A74`). Mouse:
                     * `0x15787` sets the cell by position (the cell is valid when
                     * 0≤col<90 and 0≤row<44), releasing — accepts. */
                    const unsigned cmap_off =
                        city_chart_mapoff_get(talk_image, talk_image_size);
                    int accept = 0;
                    int exit_form = 0;

                    city_chart_pick_start(cmap_off);
                    if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                        ev.button.button == SDL_BUTTON_RIGHT) {
                        /* RMB = 0x1B (`0x13098`) — exit, like Esc/"0" */
                        exit_form = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        const int mfx =
                            (scale > 0) ? (int)(ev.button.x / (float)scale)
                                        : (int)ev.button.x;
                        const int mfy =
                            (scale > 0) ? (int)(ev.button.y / (float)scale)
                                        : (int)ev.button.y;
                        unsigned mcell = 0;
                        const int ok = uw2_sm_pick_mouse(
                            mfx, mfy, UW2_SM_CHART_COLS, UW2_SM_CHART_ROWS,
                            &mcell);

                        if (ok != 0) {
                            city_chart_pick_cell = (int)mcell;
                            city_chart_pick_valid = 1;
                        } else {
                            city_chart_pick_valid = 0;
                        }
                        printf("port: Chart — mouse (%d,%d) → cell %d (valid %d)\n",
                               mfx, mfy, city_chart_pick_cell,
                               city_chart_pick_valid);
                        fflush(stdout);
                        redraw = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                        if (city_chart_pick_valid == 0) {
                            printf("port: Chart — release without valid cell "
                                   "(`DS:0xA558` = 0) — ignored\n");
                            fflush(stdout);
                        } else {
                            accept = 1;
                        }
                    } else {
                        unsigned code = 0u;

                        switch (ev.key.key) {
                        case SDLK_LEFT: case SDLK_4:
                            code = UW2_SM_PICK_KEY_LEFT; break;
                        case SDLK_RIGHT: case SDLK_6:
                            code = UW2_SM_PICK_KEY_RIGHT; break;
                        case SDLK_UP: case SDLK_8:
                            code = UW2_SM_PICK_KEY_UP; break;
                        case SDLK_DOWN: case SDLK_2:
                            code = UW2_SM_PICK_KEY_DOWN; break;
                        case SDLK_RETURN: case SDLK_KP_ENTER:
                            accept = 1; break;
                        case SDLK_ESCAPE: case SDLK_0:
                            exit_form = 1;
                            break;
                        default:
                            break;
                        }
                        if (code != 0u) {
                            const unsigned old = (unsigned)city_chart_pick_cell;

                            city_chart_pick_cell = (int)uw2_sm_pick_step(
                                old, code, UW2_SM_CHART_COLS, UW2_SM_CHART_ROWS);
                            printf("port: Chart — cursor %u → %d (row %d, col %d)\n",
                                   old, city_chart_pick_cell,
                                   city_chart_pick_cell /
                                       (int)UW2_SM_CHART_COLS,
                                   city_chart_pick_cell %
                                       (int)UW2_SM_CHART_COLS);
                            fflush(stdout);
                            redraw = 1;
                        }
                    }
                    if (exit_form != 0) {
                        /* exit: `0x15A74` → ax = -1; `0x1D9EB`..`0x1DA58` —
                         * the city screen and the Info tab menu again */
                        form_open = 0;
                        city_chart_pick_active = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, UW2_PORTMENU_INFO, 1,
                                               &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask =
                                uw2_portmenu_mask(UW2_PORTMENU_INFO, &pm_state);
                        }
                        printf("port: Chart closed (Esc/«0»/RMB) — menu "
                               "of the Info tab again\n");
                        fflush(stdout);
                        redraw = 1;
                    }
                    if (accept != 0) {
                        uint8_t cseen[UW2_SM_CHART_EXT];
                        unsigned cmo = 0;
                        const unsigned cell = (unsigned)city_chart_pick_cell;
                        const unsigned crow = cell / UW2_SM_CHART_COLS;
                        const unsigned cbm =
                            city_chart_bmcol(cell, cmap_off);
                        int open;

                        city_chart_seen_fill(cseen, talk_image, talk_image_size,
                                             &psave, panel_slot, &cmo);
                        open = uw2_sm_chart_open(cseen, sizeof cseen, crow,
                                                 cbm);
                        if (open != 0) {
                            city_chart_pick_fixed = (int)cell;
                            form_open = 25;
                            printf("port: Chart — cell %u (row %u, bmcol %u) "
                                   "opened (2×2) → close-up view\n", cell, crow,
                                   cbm);
                        } else {
                            city_chart_pick_cell = city_chart_pick_fixed;
                            printf("port: Chart — cell %u (row %u, bmcol %u) "
                                   "NOT opened — selector back at %d\n",
                                   cell, crow, cbm, city_chart_pick_fixed);
                        }
                        fflush(stdout);
                        redraw = 1;
                    }
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 25) {
                    /* Chart close view: any key (`0x1D9B0`: 0x23085 —
                     * waits for a key) → overview again, picker at the accepted
                     * cell (`0x1D9C6`: push [bp-0xC]) */
                    form_open = 20;
                    city_chart_pick_cell = city_chart_pick_fixed;
                    printf("port: Chart — close-up view closed, overview again "
                           "(cell %d)\n", city_chart_pick_cell);
                    fflush(stdout);
                    redraw = 1;
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           (ev.button.button == SDL_BUTTON_LEFT ||
                            ev.button.button == SDL_BUTTON_RIGHT)) ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_UP &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open == 30 && city_bld_form) {
                    /* Building: the main menu `0x13E31` at (60,104). While the menu is absent
                     * (refusals: 249/84/90/802/933) — any key/click closes
                     * the greeting window. Esc/"0"/RMB — exit (`0x13C8F` → 0xFF,
                     * end of the building handler). */
                    int close = 0;
                    int pick = -1;

                    if (city_bld_ba.active) {
                        /* Action step (`uw2_bldact`): a message waits for any
                         * key/click, a numeric step — digits, Enter, Esc. */
                        if (city_bld_ba.kind == UW2_BA_KIND_NUM) {
                            if (ev.type == SDL_EVENT_KEY_DOWN) {
                                if (ev.key.key >= SDLK_0 &&
                                    ev.key.key <= SDLK_9) {
                                    if (city_bld_num_len < 9u) {
                                        city_bld_num_val =
                                            city_bld_num_val * 10u +
                                            (unsigned long)(ev.key.key - SDLK_0);
                                        city_bld_num_len++;
                                    }
                                    redraw = 1;
                                } else if (ev.key.key == SDLK_BACKSPACE) {
                                    city_bld_num_val /= 10u;
                                    if (city_bld_num_len > 0u) {
                                        city_bld_num_len--;
                                    }
                                    redraw = 1;
                                } else if (ev.key.key == SDLK_RETURN ||
                                           ev.key.key == SDLK_KP_ENTER) {
                                    const uint32_t v =
                                        (uint32_t)city_bld_num_val;

                                    if (v > city_bld_ba.input_max) {
                                        printf("port: building %u — number %lu outside "
                                               "0..%lu, retry\n",
                                               city_bld_num, city_bld_num_val,
                                               (unsigned long)
                                                   city_bld_ba.input_max);
                                    } else {
                                        const int out = uw2_ba_input(
                                            &city_bld_ba, &city_bld_ba_ctx, v);

                                        city_bld_ba_outcome(out, &form_open);
                                    }
                                    city_bld_num_val = 0u;
                                    city_bld_num_len = 0u;
                                    fflush(stdout);
                                    redraw = 1;
                                } else if (ev.key.key == SDLK_ESCAPE) {
                                    const int out = uw2_ba_cancel(
                                        &city_bld_ba, &city_bld_ba_ctx);

                                    city_bld_num_val = 0u;
                                    city_bld_num_len = 0u;
                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                }
                            }
                        } else if (city_bld_ba.kind == UW2_BA_KIND_CHOICE) {
                            /* submenu (Guild: 6 nations): arrows/8/2, Enter,
                             * Esc/0 — cancel, LMB on an item. */
                            if (ev.type == SDL_EVENT_KEY_DOWN) {
                                switch (ev.key.key) {
                                case SDLK_UP: case SDLK_8: case SDLK_KP_8:
                                    city_bld_choice_cursor =
                                        (city_bld_choice_cursor +
                                         (int)city_bld_choice_count() - 1) %
                                        (int)city_bld_choice_count();
                                    redraw = 1;
                                    break;
                                case SDLK_DOWN: case SDLK_2: case SDLK_KP_2:
                                    city_bld_choice_cursor =
                                        (city_bld_choice_cursor + 1) %
                                        (int)city_bld_choice_count();
                                    redraw = 1;
                                    break;
                                case SDLK_RETURN: case SDLK_KP_ENTER: {
                                    const int out = uw2_ba_choose(
                                        &city_bld_ba, &city_bld_ba_ctx,
                                        city_bld_choice_cursor);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                    break;
                                }
                                case SDLK_ESCAPE: case SDLK_0: {
                                    const int out = uw2_ba_choose(
                                        &city_bld_ba, &city_bld_ba_ctx, -1);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                    break;
                                }
                                default:
                                    break;
                                }
                            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                                mouse_swallow = 1;
                                if (ev.button.button == SDL_BUTTON_LEFT) {
                                    const int mfx =
                                        (scale > 0)
                                            ? (int)(ev.button.x / (float)scale)
                                            : (int)ev.button.x;
                                    const int mfy =
                                        (scale > 0)
                                            ? (int)(ev.button.y / (float)scale)
                                            : (int)ev.button.y;
                                    uw2_portmenu cpm;
                                    int hit;

                                    city_bld_choice_pm(&menubank, &cpm);
                                    hit = uw2_portmenu_hit(&cpm, mfx, mfy);
                                    if (hit >= 0) {
                                        const int out = uw2_ba_choose(
                                            &city_bld_ba, &city_bld_ba_ctx,
                                            hit);

                                        city_bld_choice_cursor = hit;
                                        city_bld_ba_outcome(out, &form_open);
                                        fflush(stdout);
                                        redraw = 1;
                                    }
                                } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                                    const int out = uw2_ba_choose(
                                        &city_bld_ba, &city_bld_ba_ctx, -1);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                }
                            }
                        } else if (city_bld_ba.kind == UW2_BA_KIND_LIST) {
                            /* Mates list (type 9): keys `0x1541A`, click */
                            uw2_lst_geom lg;
                            const unsigned lcount = city_bld_ba.list_count;
                            unsigned key = 0u;

                            city_lst_live_get(city_bld_ba_ctx.image,
                                              city_bld_ba_ctx.image_size);
                            (void)uw2_lst_live_geom(&city_lst_live,
                                                    city_bld_ba.list_type,
                                                    lcount, &lg);
                            if (ev.type == SDL_EVENT_KEY_DOWN) {
                                switch (ev.key.key) {
                                case SDLK_UP: key = UW2_LST_KEY_UP; break;
                                case SDLK_DOWN: key = UW2_LST_KEY_DOWN; break;
                                case SDLK_LEFT: key = UW2_LST_KEY_LEFT; break;
                                case SDLK_RIGHT: key = UW2_LST_KEY_RIGHT; break;
                                case SDLK_PAGEUP: key = UW2_LST_KEY_LEFT; break;
                                case SDLK_PAGEDOWN: key = UW2_LST_KEY_RIGHT; break;
                                case SDLK_RETURN: case SDLK_KP_ENTER:
                                    key = UW2_LST_KEY_ENTER; break;
                                case SDLK_ESCAPE: key = UW2_LST_KEY_ESC; break;
                                default: key = 0u; break;
                                }
                                if (key != 0u) {
                                    uw2_lst_sel sel;
                                    unsigned idx = 0u;
                                    unsigned step;
                                    int out = UW2_BA_OUT_STILL;

                                    sel.cursor = city_bld_ba.list_cursor;
                                    sel.scroll = city_bld_ba.list_scroll;
                                    step = uw2_lst_step(key, &lg, lcount, &sel,
                                                        &idx);
                                    city_bld_ba.list_cursor = sel.cursor;
                                    city_bld_ba.list_scroll = sel.scroll;
                                    if (step == UW2_LST_STEP_SELECT) {
                                        out = uw2_ba_list_select(
                                            &city_bld_ba, &city_bld_ba_ctx,
                                            (int)idx);
                                    } else if (step == UW2_LST_STEP_CANCEL) {
                                        out = uw2_ba_list_select(
                                            &city_bld_ba, &city_bld_ba_ctx, -1);
                                    }
                                    if (step == UW2_LST_STEP_SELECT ||
                                        step == UW2_LST_STEP_CANCEL) {
                                        city_bld_ba_outcome(out, &form_open);
                                    }
                                    fflush(stdout);
                                    redraw = 1;
                                }
                            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                                mouse_swallow = 1;
                                if (ev.button.button == SDL_BUTTON_LEFT) {
                                    const int mfx =
                                        (scale > 0)
                                            ? (int)(ev.button.x / (float)scale)
                                            : (int)ev.button.x;
                                    const int mfy =
                                        (scale > 0)
                                            ? (int)(ev.button.y / (float)scale)
                                            : (int)ev.button.y;
                                    uw2_lst_sel sel;
                                    unsigned step = UW2_LST_STEP_NONE;
                                    int grab = -1;
                                    unsigned mkey;
                                    int out = UW2_BA_OUT_STILL;

                                    sel.cursor = city_bld_ba.list_cursor;
                                    sel.scroll = city_bld_ba.list_scroll;
                                    mkey = uw2_lst_click(&lg, lcount, mfx, mfy,
                                                         &sel, &step, &grab);
                                    city_bld_ba.list_cursor = sel.cursor;
                                    city_bld_ba.list_scroll = sel.scroll;
                                    if (grab >= 0) {
                                        /* thumb capture not yet performed */
                                    } else if (mkey == UW2_LST_KEY_ESC) {
                                        out = uw2_ba_list_select(
                                            &city_bld_ba, &city_bld_ba_ctx, -1);
                                        city_bld_ba_outcome(out, &form_open);
                                    } else if (mkey == UW2_LST_KEY_ENTER) {
                                        unsigned cur = 0u;

                                        if (uw2_lst_hover(&lg, mfx, mfy,
                                                          &cur)) {
                                            const unsigned idx =
                                                city_bld_ba.list_scroll + cur;

                                            if (idx < lcount) {
                                                city_bld_ba.list_cursor = cur;
                                                out = uw2_ba_list_select(
                                                    &city_bld_ba,
                                                    &city_bld_ba_ctx,
                                                    (int)idx);
                                                city_bld_ba_outcome(
                                                    out, &form_open);
                                            }
                                        }
                                    }
                                    (void)step;
                                    fflush(stdout);
                                    redraw = 1;
                                } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                                    const int out = uw2_ba_list_select(
                                        &city_bld_ba, &city_bld_ba_ctx, -1);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                }
                            }
                        } else if (city_bld_ba.kind == UW2_BA_KIND_YN) {
                            /* YES/NO question (0xFC4:0x4529): ←/→ — selection,
                             * Enter — answer, Esc — "NO"; LMB on the frame. */
                            if (ev.type == SDL_EVENT_KEY_DOWN) {
                                switch (ev.key.key) {
                                case SDLK_LEFT: case SDLK_4: case SDLK_A:
                                case SDLK_Y:
                                    city_bld_yn_choice = 0;
                                    redraw = 1;
                                    break;
                                case SDLK_RIGHT: case SDLK_6: case SDLK_D:
                                case SDLK_N:
                                    city_bld_yn_choice = 1;
                                    redraw = 1;
                                    break;
                                case SDLK_RETURN: case SDLK_KP_ENTER: {
                                    const int out = uw2_ba_answer(
                                        &city_bld_ba, &city_bld_ba_ctx,
                                        city_bld_yn_choice == 0);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                    break;
                                }
                                case SDLK_ESCAPE: {
                                    const int out = uw2_ba_answer(
                                        &city_bld_ba, &city_bld_ba_ctx, 0);

                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                    break;
                                }
                                default:
                                    break;
                                }
                            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                                mouse_swallow = 1;
                                if (ev.button.button == SDL_BUTTON_LEFT) {
                                    const int mfx =
                                        (scale > 0)
                                            ? (int)(ev.button.x / (float)scale)
                                            : (int)ev.button.x;
                                    const int mfy =
                                        (scale > 0)
                                            ? (int)(ev.button.y / (float)scale)
                                            : (int)ev.button.y;
                                    uw2_yesno ask;
                                    int hit;

                                    uw2_yesno_init(&ask, 312, 60);
                                    hit = uw2_yesno_hit(&ask, mfx, mfy);
                                    if (hit == UW2_YESNO_HIT_YES ||
                                        hit == UW2_YESNO_HIT_NO) {
                                        const int out = uw2_ba_answer(
                                            &city_bld_ba, &city_bld_ba_ctx,
                                            hit == UW2_YESNO_HIT_YES);

                                        city_bld_ba_outcome(out, &form_open);
                                        fflush(stdout);
                                        redraw = 1;
                                    }
                                }
                            }
                        } else if (city_bld_ba.kind == UW2_BA_KIND_TEXT) {
                            if (ev.type == SDL_EVENT_KEY_DOWN) {
                                int out = UW2_BA_OUT_STILL;

                                if (ev.key.key == SDLK_BACKSPACE) {
                                    out = uw2_ba_text_backspace(
                                        &city_bld_ba, &city_bld_ba_ctx);
                                } else if (ev.key.key == SDLK_RETURN ||
                                           ev.key.key == SDLK_KP_ENTER) {
                                    out = uw2_ba_text_commit(
                                        &city_bld_ba, &city_bld_ba_ctx);
                                } else if (ev.key.key == SDLK_ESCAPE) {
                                    out = uw2_ba_text_cancel(
                                        &city_bld_ba, &city_bld_ba_ctx);
                                }
                                if (out != UW2_BA_OUT_STILL ||
                                    ev.key.key == SDLK_BACKSPACE ||
                                    ev.key.key == SDLK_RETURN ||
                                    ev.key.key == SDLK_KP_ENTER ||
                                    ev.key.key == SDLK_ESCAPE) {
                                    city_bld_ba_outcome(out, &form_open);
                                    fflush(stdout);
                                    redraw = 1;
                                }
                            }
                        } else if (ev.type == SDL_EVENT_KEY_DOWN ||
                                   ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                            const int out = uw2_ba_advance(&city_bld_ba,
                                                           &city_bld_ba_ctx);

                            if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                                mouse_swallow = 1;
                            }
                            city_bld_ba_outcome(out, &form_open);
                            fflush(stdout);
                            redraw = 1;
                        }
                    } else if (city_bld_menu.items == 0u) {
                        close = 1;
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        const int mfx =
                            (scale > 0) ? (int)(ev.button.x / (float)scale)
                                        : (int)ev.button.x;
                        const int mfy =
                            (scale > 0) ? (int)(ev.button.y / (float)scale)
                                        : (int)ev.button.y;

                        mouse_swallow = 1;
                        if (ev.button.button == SDL_BUTTON_RIGHT) {
                            close = 1;
                        } else {
                            const int hit =
                                uw2_portmenu_hit(&city_bld_menu, mfx, mfy);

                            printf("port: building %u — click (%d,%d) → item %d\n",
                                   city_bld_num, mfx, mfy, hit);
                            if (hit >= 0) {
                                city_bld_cursor = hit;
                                pick = hit;
                            }
                        }
                        fflush(stdout);
                    } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                        /* release after a click — not an event */
                    } else {
                        switch (ev.key.key) {
                        case SDLK_UP: case SDLK_8: case SDLK_KP_8:
                            if (city_bld_menu.items > 0u) {
                                city_bld_cursor =
                                    (city_bld_cursor +
                                     (int)city_bld_menu.items - 1) %
                                    (int)city_bld_menu.items;
                            }
                            redraw = 1;
                            break;
                        case SDLK_DOWN: case SDLK_2: case SDLK_KP_2:
                            if (city_bld_menu.items > 0u) {
                                city_bld_cursor =
                                    (city_bld_cursor + 1) %
                                    (int)city_bld_menu.items;
                            }
                            redraw = 1;
                            break;
                        case SDLK_RETURN: case SDLK_KP_ENTER:
                            pick = city_bld_cursor;
                            break;
                        case SDLK_ESCAPE: case SDLK_0:
                            close = 1;
                            break;
                        default:
                            break;
                        }
                    }
                    if (pick >= 0) {
                        (void)city_bld_pick((unsigned)pick, &menubank,
                                            &form_open);
                        fflush(stdout);
                        redraw = 1;
                    }
                    if (close) {
                        if (city_bld_phase == 1 &&
                            city_bld_menu.items > 0u &&
                            uw2_ba_farewell_begin(&city_bld_ba,
                                                  &city_bld_ba_ctx)) {
                            city_bld_ba_log();
                        } else {
                            form_open = 0;
                            city_bld_form = 0;
                            city_bld_phase = 0;
                            printf("port: building %u closed\n", city_bld_num);
                        }
                        fflush(stdout);
                        redraw = 1;
                    }
                }
                else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                          (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                           ev.button.button == SDL_BUTTON_LEFT)) &&
                         form_open != 0) {
                    /* Form shown: any key closes it, the screen
                     * is redrawn (`0x8B01`) and the Fleet tab menu
                     * opens again (`0x20E70`) — as in the game. LMB is also
                     * a "key": `0x13098` returns 0x0D for it. While the form
                     * is open it is MODAL: the panel and compass are not clickable. */
                    if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        mouse_swallow = 1;
                    }
                    {
                        const uw2_portmenu_tab back =
                            (form_open == 16 ||
                             (form_open >= 3 && form_open <= 4))
                                ? UW2_PORTMENU_INFO
                                : (form_open == 5 || form_open == 11 ||
                                   form_open == 15 ||
                                   (form_open >= 8 && form_open <= 10))
                                      ? UW2_PORTMENU_CREW
                                      : UW2_PORTMENU_FLEET;

                        form_open = 0;
                        uw2_palette_write_dac(brg, 0, dac);
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, back, 1, &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask = uw2_portmenu_mask(back, &pm_state);
                        }
                    }
                    printf("port: form closed — screen redrawn, menu "
                           "of the Fleet tab opened again\n");
                    fflush(stdout);
                    redraw = 1;
                } else if ((ev.type == SDL_EVENT_KEY_DOWN ||
                            (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                             ev.button.button == SDL_BUTTON_LEFT)) && pmenu_open) {
                    /* Tab menu (side menu): arrows — cursor, Enter —
                     * select, Esc — close (`0x13EA9` waits for the choice).
                     * MOUSE: `0x13C1F` reads the key via `0x13098` (LMB = 0x0D),
                     * on LMB the cursor is set to the item under the mouse (`0x13200`), that
                     * is, clicking an item = Enter on that item. In the port this
                     * WAS NOT THERE: the menu opened by clicking the tab, and clicking its
                     * item did nothing (session 20). */
                    SDL_Keycode kk = SDLK_RETURN;

                    if (ev.type == SDL_EVENT_KEY_DOWN) {
                        kk = ev.key.key;
                    } else {
                        const int mfx =
                            (scale > 0) ? (int)(ev.button.x / (float)scale)
                                        : (int)ev.button.x;
                        const int mfy =
                            (scale > 0) ? (int)(ev.button.y / (float)scale)
                                        : (int)ev.button.y;
                        const int hit = uw2_portmenu_hit(&pmenu, mfx, mfy);

                        /* release of the same button — not an event (`--ui-script`
                         * and the live mouse send a down+up pair) */
                        mouse_swallow = 1;
                        if (hit < 0) {
                            printf("port: tab menu — click (%d,%d) missed "
                                   "items (frame %u x %u from (%u,%u))\n",
                                   mfx, mfy,
                                   pmenu.width + UW2_PORTMENU_BOX_W_PAD,
                                   pmenu.box_h, pmenu.col * 8u, pmenu.y);
                            fflush(stdout);
                            continue;
                        }
                        pmenu_cursor = hit;
                        frame.pmenu_cursor = hit;
                        printf("port: tab menu — click (%d,%d) = item %d\n",
                               mfx, mfy, hit);
                        fflush(stdout);
                    }
                    if (kk == SDLK_ESCAPE) {
                        pmenu_open = 0;
                        frame.pmenu = NULL;
                        printf("port: tab menu closed\n");
                    } else if (kk == SDLK_UP || kk == SDLK_DOWN) {
                        const int step = (kk == SDLK_UP) ? -1 : 1;

                        if (pmenu.items > 0u) {
                            pmenu_cursor = (pmenu_cursor + step +
                                            (int)pmenu.items) % (int)pmenu.items;
                            frame.pmenu_cursor = pmenu_cursor;
                        }
                    } else if (kk == SDLK_RETURN || kk == SDLK_KP_ENTER) {
                        const char *item = uw2_text_at(&menubank, pmenu.record,
                                                       (size_t)pmenu_cursor);

                        /* `0x13DCA`: `1 << item` and `test [0xA554], ax` — an unavailable
                         * item is IGNORED by Enter (the menu stays open) */
                        if ((frame.pmenu_mask & (1u << (unsigned)pmenu_cursor)) != 0u) {
                            printf("port: item %d «%s» unavailable (`DS:0xA554` bit %d)\n",
                                   pmenu_cursor, (item != NULL) ? item : "?",
                                   pmenu_cursor);
                            fflush(stdout);
                            continue;
                        }
                        printf("port: tab menu — selected item %d «%s» → "
                               "image handler 0x%X%s\n",
                               pmenu_cursor, (item != NULL) ? item : "?",
                               uw2_portmenu_handler(pmenu.tab,
                                                    (unsigned)pmenu_cursor),
                               uw2_portmenu_closes(pmenu.tab,
                                                   (unsigned)pmenu_cursor)
                                   ? " (closes menu)"
                                   : " (menu opens again)");
                        /* Fleet tab, items 0 and 1 — Fleet Info and
                         * Ship Info forms: they are ported, the rest are not yet. */
                        if (pmenu.tab == UW2_PORTMENU_FLEET &&
                            (pmenu_cursor == 0 || pmenu_cursor == 1) && have_save) {
                            form_open = (pmenu_cursor == 0) ? 1 : 2;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_FLEET &&
                                   pmenu_cursor == 3 && have_save) {
                            form_open = 6;      /* Scrap (`0x20E28`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_FLEET &&
                                   pmenu_cursor == 2 && have_save) {
                            form_open = 12;     /* Rearrange (`0x20C76`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_FLEET &&
                                   pmenu_cursor == 4 && have_save) {
                            form_open = 13;     /* Cargo Info (`0x1D456`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_FLEET &&
                                   pmenu_cursor == 5 && have_save) {
                            form_open = 14;     /* Log of Goods (`0x1D474`) */
                            city_drag_on = 0;
                            city_thumb_on = 0;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_FLEET &&
                                   pmenu_cursor == 6 && have_save) {
                            form_open = 7;      /* Transfer Cargo (`0x20E66`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_CREW &&
                                   pmenu_cursor <= 2 && have_save) {
                            /* Change Captain / Job Duty / Transfer Crew */
                            form_open = 8 + pmenu_cursor;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_CREW &&
                                   pmenu_cursor == 4 && have_save) {
                            form_open = 15;     /* Wages (`0x20C80`) */
                            city_drag_on = 0;
                            city_thumb_on = 0;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_CREW &&
                                   pmenu_cursor == 5 && have_save) {
                            form_open = 11;     /* Rations (`0x20C7B`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_INFO &&
                                   (pmenu_cursor == 0 || pmenu_cursor == 1) &&
                                   have_save) {
                            form_open = (pmenu_cursor == 0) ? 3 : 4;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_INFO &&
                                   pmenu_cursor == 2 && have_save) {
                            /* Item — Info item 2 (`0x21030` → `call 0x2A31B`):
                             * list of items of type `0x8D` (`0xFC4:0x335C`).
                             * Info tab items (`MENU.DAT` 28): 0 Mate Info,
                             * 1 Hero Info, 2 Item, 3 Discovery, 4 Journal,
                             * 5 Chart, 6 Port Map. */
                            city_lsel.cursor = 0u;
                            city_lsel.scroll = 0u;
                            form_open = 19;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_INFO &&
                                   pmenu_cursor == 3 && have_save) {
                            /* Discovery — Info item 3 (`0x21038` →
                             * `0xFC4:0xD839` = `0x1D479` → `0x1CDFD`): list of
                             * discoveries of type `0x92` */
                            city_lsel.cursor = 0u;
                            city_lsel.scroll = 0u;
                            form_open = 17;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_INFO &&
                                   pmenu_cursor == 5 && have_save) {
                            /* Chart — Info item 5 (`0x21048` → `0xFC4:0xDBD0`
                             * = `0x1D810`): world grid */
                            form_open = 20;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_INFO &&
                                   pmenu_cursor == 4 && have_save) {
                            /* Journal — Info item 4 (`0x21040` → `0xFC4:0xE43A`):
                             * opens on the LAST page (`1E0DD`) */
                            city_journal_page =
                                uw2_jr_open_page(uw2_jr_count(&psave,
                                                              panel_slot));
                            city_journal_sel = 0u;
                            form_open = 16;
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (pmenu.tab == UW2_PORTMENU_CREW &&
                                   pmenu_cursor == 3 && have_save) {
                            form_open = 5;      /* Assign Crew (`0x249A0`) */
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        } else if (uw2_portmenu_closes(pmenu.tab,
                                                       (unsigned)pmenu_cursor)) {
                            pmenu_open = 0;
                            frame.pmenu = NULL;
                        }
                    }
                    fflush(stdout);
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                    unsigned char code = 0u;
                    uw2_pp_action act;

                    switch (ev.key.key) {
                    case SDLK_UP: case SDLK_8: case SDLK_KP_8: code = 0x38u; break;
                    case SDLK_RIGHT: case SDLK_6: case SDLK_KP_6: code = 0x36u; break;
                    case SDLK_DOWN: case SDLK_2: case SDLK_KP_2: code = 0x32u; break;
                    case SDLK_LEFT: case SDLK_4: case SDLK_KP_4: code = 0x34u; break;
                    case SDLK_SLASH: code = '/'; break;
                    case SDLK_ASTERISK: code = '*'; break;
                    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS: code = '+'; break;
                    case SDLK_KP_EQUALS: code = '='; break;
                    default: break;
                    }
                    if (code == 0u) {
                        continue;
                    }
                    /* DS:0xA984: key or pointer -> direction/tab */
                    act = uw2_portpanel_hit_test(&ppa, -1, -1, code);
                    if (act >= UW2_PP_ACTION_UP && act <= UW2_PP_ACTION_LEFT) {
                        pending_dir = (int)act - 1;
                        redraw = 1;
                    } else if (act != UW2_PP_ACTION_NONE) {
                        uw2_portmenu_tab tab;

                        switch (act) {
                        case UW2_PP_ACTION_TAB_FLEET:
                            tab = UW2_PORTMENU_FLEET;
                            break;
                        case UW2_PP_ACTION_TAB_CREW:
                            tab = UW2_PORTMENU_CREW;
                            break;
                        case UW2_PP_ACTION_TAB_INFO:
                            tab = UW2_PORTMENU_INFO;
                            break;
                        default:
                            tab = UW2_PORTMENU_NAV;
                            break;
                        }
                        /* `0x20D65`/`0x20E80`/`0x20F2C`/`0x210AC`: a MENU.DAT record,
                         * column 74−width, tab y */
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, tab, 1, &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask = uw2_portmenu_mask(tab, &pm_state);
                            printf("port: %s — record %u of MENU.DAT, items %u, "
                                   "column %u, y %u, frame %u x %u, mask 0x%02X\n",
                                   uw2_portpanel_action_name(act), pmenu.record,
                                   pmenu.items, pmenu.col, pmenu.y,
                                   pmenu.width + UW2_PORTMENU_BOX_W_PAD, pmenu.box_h,
                                   frame.pmenu_mask);
                            for (unsigned k = 0; k < pmenu.items; k++) {
                                const char *s = uw2_text_at(&menubank, pmenu.record, k);

                                printf("    %u. %s%s\n", k + 1u,
                                       (s != NULL) ? s : "?",
                                       ((frame.pmenu_mask >> k) & 1u)
                                           ? "   [unavailable]"
                                           : "");
                            }
                        } else {
                            printf("port: cannot open tab menu (%s)\n", err.text);
                        }
                        fflush(stdout);
                    }
                    redraw = 1;
                }
                if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                    ev.button.button == SDL_BUTTON_LEFT &&
                    form_open == 0) {
                    uw2_pp_action act;
                    /* window = frame × scale, so frame pixels = /scale */
                    const int fx = (scale > 0) ? (int)(ev.button.x / (float)scale)
                                               : (int)ev.button.x;
                    const int fy = (scale > 0) ? (int)(ev.button.y / (float)scale)
                                               : (int)ev.button.y;

                    /* no key (space is not a hit-table code),
                     * so hit testing is only by rectangle, like in
                     * `0x1B53E` */
                    act = uw2_portpanel_hit_test(&ppa, fx, fy, 0x20u);
                    if (act >= UW2_PP_ACTION_UP && act <= UW2_PP_ACTION_LEFT) {
                        pending_dir = (int)act - 1;
                        redraw = 1;
                    } else if (act != UW2_PP_ACTION_NONE) {
                        uw2_portmenu_tab tab;

                        switch (act) {
                        case UW2_PP_ACTION_TAB_FLEET:
                            tab = UW2_PORTMENU_FLEET;
                            break;
                        case UW2_PP_ACTION_TAB_CREW:
                            tab = UW2_PORTMENU_CREW;
                            break;
                        case UW2_PP_ACTION_TAB_INFO:
                            tab = UW2_PORTMENU_INFO;
                            break;
                        default:
                            tab = UW2_PORTMENU_NAV;
                            break;
                        }
                        if (have_menubank &&
                            uw2_portmenu_build(&menubank, tab, 1, &pmenu, &err)) {
                            pmenu_cursor = 0;
                            pmenu_open = 1;
                            /* the menu could have been hidden by the form — return it to the frame,
                             * otherwise the frame is not drawn (`frame.pmenu = NULL`
                             * is set when a form opens) */
                            frame.pmenu = &pmenu;
                            frame.pmenu_mask = uw2_portmenu_mask(tab, &pm_state);
                            printf("port: %s (mouse) — record %u of MENU.DAT, "
                                   "items %u, mask 0x%02X\n",
                                   uw2_portpanel_action_name(act), pmenu.record,
                                   pmenu.items, frame.pmenu_mask);
                            /* release of this button — not an event */
                            mouse_swallow = 1;
                        }
                        redraw = 1;
                        fflush(stdout);
                    }
                }
                if (redraw) {
                    /* `0xB9E8` with citizens: one step per frame */
                    if (pending_dir >= 0) {
                        uw2_cit_talk_ctx tctx;

                        memset(&tctx, 0, sizeof tctx);
                        tctx.port = port;
                        tctx.day = talk_day;
                        tctx.year = talk_year;
                        tctx.ship = talk_ship;
                        tctx.specialty = talk_specialty;
                        tctx.hero_nation = cit_guard.hero_nation;
                        {
                            const int res = uw2_portmap_step_people(
                                &pm, &player, (unsigned)pending_dir,
                                frame.citizens != NULL ? &city_people : NULL);

                            if (res == 2) {
                                unsigned msgno = 0;
                                const char *txt;

                                tctx.port_name = pplay.port_name;
                                tctx.ship_name = talk_ship_name;
                                txt = city_talk_resolve(
                                    &pmsg, &msg2bank, talk_image, talk_image_size,
                                    &tctx, city_people.talked_who, &talk_oldman,
                                    talk_text, sizeof talk_text, &msgno);
                                talk_ptr = txt;
                                printf("port: citizen %u — message %u «%s»\n",
                                       city_people.talked_who, msgno,
                                       (txt != NULL) ? talk_text : "no text");
                            } else {
                                if (res == 1) {
                                    talk_ptr = NULL;
                                }
                                /* `0x5E1D`: frame = direction*2 + phase */
                                char_phase ^= 1u;
                                char_frame =
                                    city_hero_frame(&player, char_phase);
                                frame.chr_frame = char_frame;
                            }
                        }
                        pending_dir = -1;
                        fflush(stdout);
                    }
                    /* `0x1B330`: building dispatcher after the step (`0x1B6FB`).
                     * Closed — window 765; open — entry: the player moves down to
                     * the cell (`0x1B413`), greeting and menu (form 30). */
                    {
                        int b = -1;
                        int shut = 0;

                        city_building_check(&za, za_port, &player, city_tick,
                                            &shut, &b);
                        if (b >= 0) {
                            closed_building = shut ? 1 : 0;
                            frame.closed_window = shut ? 1 : 0;
                            if (!shut) {
                                unsigned rej = 0u;
                                const int brc = city_bld_enter(
                                    (unsigned)b, &psave, panel_slot,
                                    talk_image, talk_image_size, port,
                                    city_tick, pm.tileset,
                                    pm_state.have_fleet, pm_state.have_crew,
                                    have_msg ? &pmsg : NULL,
                                    have_msg2 ? &msg2bank : NULL,
                                    have_menubank ? &menubank : NULL,
                                    &citizens.rng, &rej, &err);

                                city_bld_move_down(&player);
                                printf("port: entering building %d «%s»: %s%s\n",
                                       b,
                                       uw2_portmap_building_name((unsigned)b),
                                       (brc == 1) ? "greeting+menu"
                                                  : (brc == 2) ? "refused"
                                                               : "did not open",
                                       (brc == 2) ? " (message)" : "");
                                if (brc != 0) {
                                    form_open = 30;
                                    if (city_bld_ba.active) {
                                        city_bld_ba_log();
                                    }
                                }
                            } else {
                                printf("port: at entrance to building %d «%s»: "
                                       "CLOSED (message 765)\n", b,
                                       uw2_portmap_building_name(
                                           (unsigned)b));
                            }
                            fflush(stdout);
                        } else {
                            closed_building = 0;
                            frame.closed_window = 0;
                        }
                    }
                    /* [D] Check In changed the date/time in the slot: rebuild
                     * the panel and tick so the city and schedule see the new day. */
                    if (city_bld_ba.time_changed) {
                        uw2_save_slot_info tsi;

                        city_bld_ba.time_changed = 0;
                        memset(&tsi, 0, sizeof tsi);
                        if (have_save &&
                            uw2_save_slot(&psave, panel_slot, &tsi)) {
                            city_tick = tsi.tick;
                            talk_day = (tsi.day >= 1u) ? tsi.day - 1u : 0u;
                            printf("port: [D] time changed: "
                                   "%u-%02u-%02u, tick %u (%u:%02u)\n",
                                   tsi.year, tsi.month, tsi.day, tsi.tick,
                                   tsi.hour, tsi.minute);
                            fflush(stdout);
                        }
                        if (want_panel && have_panel && have_font) {
                            (void)uw2_portpanel_layout(
                                &ppa, &psave, panel_slot, port,
                                have_msg ? city_message_text : NULL, &frame,
                                &pplay);
                            city_tick = pplay.tick;
                        }
                        city_near.tick = city_tick;
                    }
                    frame.pmenu_cursor = pmenu_cursor;
                    frame.talk_text = talk_ptr;
                    city_render_frame(&frame);
                    if (form_open == 30 && city_bld_form) {
                        /* Building: greeting and menu — in the CITY palette
                         * (`0x98B1`/`0x8D95` do not change it); only Shipyard
                         * (`0x2D3B8` → `0x97BC(DS:0xAB6E)`) sets "Info". */
                        city_bld_draw(canvas, dir, art_path,
                                      have_font ? &font : NULL,
                                      have_city_tiles ? &city_tiles : NULL,
                                      have_menubank ? &menubank : NULL,
                                      city_bld_diag);
                        if (city_bld_num == 2u && talk_image != NULL &&
                            UW2_SI_DS_OFFSET + UW2_PALETTE_INFO_DS +
                                    UW2_PALETTE_BYTES <= talk_image_size &&
                            uw2_palette_load_table(talk_image, talk_image_size,
                                                   UW2_SI_DS_OFFSET +
                                                       UW2_PALETTE_INFO_DS,
                                                   dac_info, "info", &err)) {
                            uw2_palette_write_dac(dac_info, 0, dac);
                        } else {
                            uw2_palette_write_dac(brg, 0, dac);
                        }
                    } else if (form_open != 0) {
                        /* Form palette: "Info" (`DS:0xAB6E`, like `0x97BC`), but
                         * Chart (`0x1D709` → `0x988D(DS:0xAB3E)`, `0x1D810`) and its
                         * close view — sepia `DS:0xAB3E` ("panel"). */
                        const int chart_form =
                            (form_open == 20 || form_open == 25);
                        const unsigned pal_ds =
                            chart_form ? UW2_PALETTE_DIALOG_DS
                                       : UW2_PALETTE_INFO_DS;

                        if (talk_image != NULL &&
                            UW2_SI_DS_OFFSET + pal_ds + UW2_PALETTE_BYTES <=
                                talk_image_size &&
                            uw2_palette_load_table(talk_image, talk_image_size,
                                                   UW2_SI_DS_OFFSET + pal_ds,
                                                   dac_info,
                                                   chart_form ? "panel" : "info",
                                                   &err)) {
                            uw2_palette_write_dac(dac_info, 0, dac);
                        }
                        (void)city_open_form((form_open == 1) ? 0
                                             : (form_open == 2) ? 1
                                             : (form_open == 3) ? 2
                                             : (form_open == 4) ? 3
                                             : (form_open == 5) ? 5
                                             : (form_open == 6) ? 6
                                             : (form_open == 7) ? 7
                                             : (form_open == 8) ? 8
                                             : (form_open == 9) ? 9
                                             : (form_open == 10) ? 10
                                             : (form_open == 11) ? 11
                                             : (form_open == 12) ? 12
                                             : (form_open == 13) ? 13
                                             : (form_open == 14) ? 14
                                             : (form_open == 16) ? 16
                                             : (form_open == 17) ? 17
                                             : (form_open == 18) ? 18
                                             : (form_open == 19) ? 19
                                             : (form_open == 20) ? 20
                                             : (form_open == 22) ? 22
                                             : (form_open == 23) ? 23
                                             : (form_open == 24) ? 24
                                             : (form_open == 25) ? 25 : 15,
                                             canvas, art_path, dir, talk_image,
                                             talk_image_size, &psave, panel_slot,
                                             have_city_tiles ? &city_tiles : NULL,
                                             have_font ? &font : NULL,
                                             have_msg ? &pmsg : NULL,
                                             have_menubank ? &menubank : NULL,
                                             have_msg2 ? &msg2bank : NULL);
                        /* drag outline (`0x14E7A`) — over the window,
                         * while the button is held; XOR color 15 (`0x0B33`) */
                        if (city_drag_on != 0 &&
                            (form_open == 14 || form_open == 15 ||
                             form_open == 17 || form_open == 19)) {
                            (void)uw2_lst_drag_outline(canvas, 640, 400,
                                                       &city_drag_geom,
                                                       city_drag_col,
                                                       city_drag_y);
                        }
                    } else {
                        /* The palette is written BY SCREEN STATE, not only at
                         * transitions: without a form — city (`DS:0xA892`).
                         * Previously the DAC was restored only on close paths, and
                         * any missed path (citizen tick `0x20D51`)
                         * left the "Info" palette on screen — tile colors
                         * around the hero looked inverted until the hero's
                         * step redrew the frame (session 20). */
                        uw2_palette_write_dac(brg, 0, dac);
                    }
                    city_present(canvas, dac, rgb, texture, renderer);
                }
            }
            /* `--ui-idx PATH`: raw frame palette indices AFTER the scenario —
             * the gate compares colors by them (not RGB: among the 16 palette colors,
             * "inversion" and "different shade" are distinguishable only by indices). */
            if (city_ui_idx != NULL) {
                (void)city_write_indices(city_ui_idx, canvas);
            }
            /* `--ui-dac PATH`: which palette is on screen at this moment. */
            if (city_ui_dac != NULL) {
                (void)city_write_dac(city_ui_dac, dac);
            }
            }
            rc = 0;
        }
        if (texture) SDL_DestroyTexture(texture);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_StopTextInput(window);
        if (window) SDL_DestroyWindow(window);
    }
    SDL_Quit();
done:
    city_sm_clear();
    uw2_buf_free(&talk_exe);
    uw2_buf_free(&town_rec);
    uw2_buf_free(&char_rec);
    free(bg);
    free(rgb);
    free(canvas);
    return rc;
}

/* ------------------------------------------------------------------ */
/* NEW GAME: initialization (`0x16496`) -> slot -> entry into the city.    */
/* ------------------------------------------------------------------ */
/* Order exactly as in `MAIN.EXE` (notes/findings/new-game.md §14):
 *
 *   16A9C  "New Game" handler: hero selection (`0x160A5` — the confirmation frame,
 *          question and name input are there too) -> `call 0x16496` ->
 *          reading `USERNAME.DAT` -> return 1 (menu closes)
 *   16D25  `[0xE32] != 0xFF` -> `lcall 0,0x8B01` — ENTRY INTO THE CITY
 *
 * The game does NOT write `?:KOUKAI2.DAT` on a NEW game: `0x16BE2` opens it
 * only to check its presence (and if the file is absent — creates it with the current, still
 * empty block), the party state lives in block `DS:0xE28` and goes into the slot on
 * the first "Save Game" (`0x16986`). The port repeats this too: the block is assembled from
 * the world template (`uw2_newparty.h`), materialized into slot 0 of a COPY of the file (the
 * `uw2_orig/KOUKAI2.DAT` itself is never changed), and the city reads that copy. */
static int new_party_start(const char *exe_path, int hero, const char *save_src,
                           const char *save_out, uint32_t rng_seed, int scale,
                           int want_window, const char *dump_path,
                           const char *name, const char *surname)
{
    uw2_err err = {{0}};
    uw2_world world;
    uw2_buf exe;
    static uint8_t slot[UW2_SAVE_SLOT_SIZE];
    uint8_t months[UW2_SG_MONTHS * UW2_SG_MONTH_STRIDE];
    uw2_np_info info;
    uw2_sg_state st;
    uint32_t seed = rng_seed;
    char arch[512];
    char label[16];
    int rc = 1;

    memset(&world, 0, sizeof world);
    memset(&exe, 0, sizeof exe);
    memset(&info, 0, sizeof info);
    memset(&st, 0, sizeof st);
    (void)snprintf(arch, sizeof arch, "%s", "uw2_orig/DATA1.LZW");
    {
        const size_t len = strlen(exe_path);
        const char *base = "MAIN.EXE";

        if (len >= strlen(base) && strcmp(exe_path + len - strlen(base), base) == 0) {
            memcpy(arch, exe_path, len - strlen(base));
            arch[len - strlen(base)] = '\0';
            strncat(arch, "DATA1.LZW", sizeof(arch) - strlen(arch) - 1);
        }
    }
    if (!uw2_world_load(arch, &world, &err)) {
        fprintf(stderr, "new game: world template: %s\n", err.text);
        return 1;
    }
    if (!uw2_np_build(world.data, world.size, (unsigned)hero, &seed, slot, &info,
                      &err)) {
        fprintf(stderr, "new game: %s\n", err.text);
        uw2_world_free(&world);
        return 1;
    }
    /* Name input writes into the HERO RECORD (`0x30EFF`: `lcall 0:4AF0h` = strcpy), and
     * that is slot +0x0612 + hero*0x2A: name field 9 B, surname 9 B (`+9`).
     * An empty string (Enter on an empty field) changes nothing. */
    {
        uint8_t *hr = slot + UW2_SAVE_OFS_SAILORS +
                      (size_t)hero * UW2_SAVE_SAILOR_SIZE;

        if (name != NULL && name[0] != '\0') {
            size_t n = strlen(name);

            if (n > 8u) {
                n = 8u;
            }
            memcpy(hr, name, n);
            hr[n] = 0u;
        }
        if (surname != NULL && surname[0] != '\0') {
            size_t n = strlen(surname);

            if (n > 8u) {
                n = 8u;
            }
            memcpy(hr + 9, surname, n);
            hr[9u + n] = 0u;
        }
    }
    printf("new game: hero %d, fleet %u, port %u (0x164BC), Luck %u, "
           "PRNG %08X -> %08X (%u calls)\n",
           hero, info.fleet_id, info.port, info.luck, (unsigned)rng_seed,
           (unsigned)seed, info.rng_calls);
    printf("  map: %u cells (columns 4..16 x rows 8..17), counter [0x1192] = %u; "
           "sea window (%u,%u); log 0x300 B = 0xFF\n",
           info.cells, info.counter, info.win_x, info.win_y);
    printf("  known ports %u, visited %u; clock %u-%02u-%02u, tick %u "
           "(%u:%02u); Scroll Range %u; differences from template %u B\n",
           info.known_ports, info.visited_ports, info.year, info.month, info.day,
           info.tick, info.tick / 3u, (info.tick % 3u) * 20u, info.scroll,
           info.diff_bytes);
    fflush(stdout);

    /* --- slot into a COPY of the file (we do not touch the game's KOUKAI2.DAT) ---------------- */
    if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET ||
        !uw2_sg_months(exe.data + UW2_IMAGE_OFFSET, exe.size - UW2_IMAGE_OFFSET,
                       months)) {
        fprintf(stderr, "new game: month table: %s\n", err.text);
        uw2_buf_free(&exe);
        uw2_world_free(&world);
        return 1;
    }
    uw2_buf_free(&exe);
    st.year = info.year;
    st.month = info.month;
    st.day = info.day;
    st.tick = info.tick;
    st.port = info.port;
    st.hero = info.hero;
    uw2_sg_label(&st, months, label);
    if (!uw2_sg_write_block_file(save_src, save_out, 0u, slot, &st, months, &err)) {
        fprintf(stderr, "new game: slot record: %s\n", err.text);
        uw2_world_free(&world);
        return 1;
    }
    printf("  slot 0 written to %s (label «%s», port %u, hero %u); "
           "original %s unchanged\n", save_out, label, st.port, st.hero, save_src);
    fflush(stdout);
    uw2_world_free(&world);

    /* --- entry into the city (`0x16D25` -> `lcall 0,0x8B01`) -------------------- */
    rc = run_city("uw2_orig", info.port, exe_path, "uw2_orig/GRAPH.DAT", 3,
                  2,                     /* sea/day palette */
                  scale, want_window, dump_path,
                  NULL,                  /* without --walk */
                  1,                     /* panel on */
                  0,                     /* slot 0 — just written */
                  save_out, -1, -1, -1,  /* tick/stand — from the slot */
                  -1,                    /* tab closed */
                  1,                     /* citizens */
                  1,                     /* city frames */
                  0u,                    /* citizens RNG */
                  -1, NULL,              /* --save-write not needed */
                  0, -1, -1, -1, 0, 0, -1, -1,   /* fleet/ship/form/mate/hero/crew/assign/scrap */
                  -1, 0, 0, 0, 0, 0, -1, 0, 0,    /* xfer, capt, duty, crew, rations, rearr,
                                                   * cargo-info, log-goods, wages */
                  0, -1, NULL, 0, 0, 0, 0, 0);    /* journal, page, pick, diag, discovery,
                                                   * items, chart, portmap */
    return rc;
}

/* ------------------------------------------------------------------ */
/* Run of the "new game" BY FRAMES (without a window) — for the gate.            */
/* ------------------------------------------------------------------ */
/* Each step of the chain produces its own BMP in `dump_dir`:
 *   1_select.bmp    hero selection screen (`0x160A5`: GRAPH2 record 1 + KAO 0..5)
 *   2_confirm.bmp   confirmation frame (`0x15DD0`)
 *   3_ok.bmp        the same frame + sub-frame `Is this OK?` + YES/NO window (`0x15D79`)
 *   4_name.bmp      name input window (`0x15FF4` -> `0x30DDA`)
 *   5_surname.bmp   surname input window
 *   6_confirm2.bmp  the frame again (now with the entered name) + question
 *   7_port.bmp      city (`0x8B01`) for the slot assembled by `0x16496`
 * Default input names are the ones already in the hero record (this is what
 * Enter on an empty string does: `0x30EFF` changes nothing). */
static int new_game_path(const char *exe_path, int hero, const char *save_src,
                         const char *save_out, uint32_t rng_seed,
                         const char *dump_dir, const char *name,
                         const char *surname)
{
    ng_assets a;
    uw2_err err = {{0}};
    uw2_ng_hero h;
    uw2_buf exe;
    uw2_ng_text_state state;
    uw2_yesno ask;
    uw2_ne_entry e;
    frame_rgb out;
    uint8_t *rgb = NULL;
    char path[512];
    char sel[512];
    int rc = 1;

    memset(&a, 0, sizeof a);
    memset(&h, 0, sizeof h);
    memset(&exe, 0, sizeof exe);
    memset(&state, 0, sizeof state);
    memset(&ask, 0, sizeof ask);
    memset(&e, 0, sizeof e);
    memset(&out, 0, sizeof out);

    /* --- 1. hero selection screen ------------------------------------------ */
    (void)snprintf(sel, sizeof sel, "%s/1_select.bmp", dump_dir);
    printf("new game (frame by frame): 1 — hero selection screen\n");
    if (run_select("uw2_orig/GRAPH2.DAT", (int)UW2_SELECT_BG_RECORD, exe_path, NULL,
                   hero, 1, 0, sel) != 0) {
        fprintf(stderr, "new game: selection frame did not run\n");
        return 1;
    }
    /* --- 2..6. frame, question, name, surname, question again ---------------- */
    if (!ng_assets_load(&a, exe_path, hero, &err)) {
        ng_assets_free(&a);
        return 1;
    }
    if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET ||
        !uw2_ng_hero_load(exe.data + UW2_IMAGE_OFFSET, exe.size - UW2_IMAGE_OFFSET,
                          (unsigned)hero, &h, &err)) {
        fprintf(stderr, "new game: hero record: %s\n", err.text);
        uw2_buf_free(&exe);
        ng_assets_free(&a);
        return 1;
    }
    uw2_buf_free(&exe);
    if (uw2_ng_username_read("USERNAME.DAT", &h, &err)) {
        printf("new game: names prefilled from USERNAME.DAT — \"%s\" \"%s\"\n",
               h.name, h.surname);
    }
    rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * UW2_SCREEN_H * 3u);
    if (rgb == NULL) {
        ng_assets_free(&a);
        return 1;
    }
    out.width = UW2_SCREEN_W;
    out.height = UW2_SCREEN_H;
    out.rgb = rgb;
#define NG_PATH_DUMP(name_, tag)                                                 \
    do {                                                                         \
        splash_render_dac(a.canvas, UW2_SCREEN_W, UW2_SCREEN_H, a.dac, rgb);    \
        (void)snprintf(path, sizeof path, "%s/%s", dump_dir, (name_));           \
        if (!write_bmp24(path, &out, &err)) {                                    \
            fprintf(stderr, "new game: dump %s: %s\n", path, err.text);      \
            rc = 1;                                                              \
            goto done;                                                           \
        }                                                                        \
        printf("new game (frame by frame): %s — %s\n", (tag), path);              \
        fflush(stdout);                                                          \
    } while (0)

    printf("new game: hero %d — \"%s %s\", age %u, profession \"%s\"\n",
           hero, h.name, h.surname, (unsigned)h.rec[UW2_NG_OFS_AGE], h.profession);
    ng_render(&a, &h, &state);
    NG_PATH_DUMP("2_confirm.bmp", "2 — confirmation frame (0x15DD0)");
    uw2_yesno_init(&ask, 0, 0);
    ng_render(&a, &h, &state);
    ng_render_question(&a, &state, &ask);
    NG_PATH_DUMP("3_ok.bmp", "3 — «Is this OK?» (0x15D79) and YES/NO window");

    /* Name: we type the string in the `0x30DDA` window with the same steps as the keyboard. */
    {
        static const char *fields[2] = { NULL, NULL };
        const char *want[2];
        char *dst[2];
        size_t cap[2];

        want[0] = (name != NULL) ? name : h.name;
        want[1] = (surname != NULL) ? surname : h.surname;
        dst[0] = h.name;
        dst[1] = h.surname;
        cap[0] = sizeof h.name;
        cap[1] = sizeof h.surname;
        for (unsigned which = 0; which < 2u; which++) {
            unsigned n = 0;

            uw2_ne_init(&e, UW2_NG_NAME_MAX);
            for (const char *p = want[which]; *p != '\0' && n < UW2_NG_NAME_MAX; p++) {
                uw2_ne_key k;
                uw2_ne_result r;

                k.ch = (unsigned char)*p;
                if (k.ch != ' ' && uw2_ne_item_for_char(k.ch) < 0) {
                    continue;
                }
                k.kind = (k.ch == ' ') ? UW2_NE_KEY_SPACE : UW2_NE_KEY_CHAR;
                r = uw2_ne_apply(&e, &k);
                if (r == UW2_NE_RESULT_ACCEPT || r == UW2_NE_RESULT_CANCEL) {
                    break;
                }
                n++;
            }
            ng_render_name_entry(&a, &e, which);
            NG_PATH_DUMP(which == 0u ? "4_name.bmp" : "5_surname.bmp",
                         which == 0u ? "4 — first name input (0x30DDA)"
                                     : "5 — last name input");
            /* Enter: `0x30EFF` copies the string into the hero record */
            {
                uw2_ne_key k;

                k.ch = 0;
                k.kind = UW2_NE_KEY_ENTER;
                (void)uw2_ne_apply(&e, &k);
            }
            if (!e.cancelled && e.len > 0) {
                size_t m = strlen(e.text);

                if (m + 1u > cap[which]) {
                    m = cap[which] - 1u;
                }
                memcpy(dst[which], e.text, m);
                dst[which][m] = '\0';
                memcpy(h.rec + (which == 0u ? UW2_NG_OFS_NAME : UW2_NG_OFS_SURNAME),
                       dst[which], m + 1u);
            }
            printf("new game: %s = \"%s\"\n",
                   which == 0u ? "name" : "surname", dst[which]);
            fflush(stdout);
        }
        (void)fields;
    }
    uw2_yesno_init(&ask, 0, 0);
    ng_render(&a, &h, &state);
    ng_render_question(&a, &state, &ask);
    NG_PATH_DUMP("6_confirm2.bmp", "6 — frame and question again (name already entered)");
#undef NG_PATH_DUMP
    ng_assets_free(&a);
    free(rgb);
    rgb = NULL;

    /* --- 7. party: 0x16496 -> slot -> city ---------------------------- */
    (void)snprintf(path, sizeof path, "%s/7_port.bmp", dump_dir);
    rc = new_party_start(exe_path, hero, save_src, save_out, rng_seed, 1, 0, path,
                         name, surname);
    return rc;

done:
    free(rgb);
    ng_assets_free(&a);
    return rc;
}

static int run_menu(const char *dat_path, int frame_index, const char *exe_path, int scale,
                    int want_window, const char *dump_path, int palette_index,
                    int *chosen_hero, const char *panel_dat, const char *title,
                    uw2_ng_hero *chosen_record)
{
    uw2_err err = {{0}};
    uw2_font font;
    uw2_menu menu;    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t dac[UW2_PALETTE_COLORS][3];
    uint8_t *base = NULL;                 /* background indices 640x400 (may be absent) */
    uint8_t *canvas = NULL;               /* menu indices 640x400 */
    uint8_t *rgb = NULL;
    uw2_panel_tiles tiles;
    int have_tiles = 0;
    /* "exit?" question — YES/NO frame (GRAPH.DAT record 0) + message 958 */
    uw2_yesno ask;
    int asking = 0;
    uint8_t *yn_art = NULL;
    int yn_w = 0;
    int yn_h = 0;
    uw2_text_bank msg;
    int have_msg = 0;
    /* "Load Game": 10 header slots (`0x16661` -> `0x16553`/`0x16508`) */
    uw2_ls_entry ls_entries[UW2_LS_SLOTS];
    int ls_open = 0;
    int ls_cursor = 0;
    int width = 640;
    int height = 400;
    int have_font = 0;
    int have_pal = 0;
    int rc = 0;

    memset(&font, 0, sizeof(font));
    memset(&tiles, 0, sizeof(tiles));
    memset(&ask, 0, sizeof(ask));
    memset(&msg, 0, sizeof(msg));
    memset(ls_entries, 0, sizeof ls_entries);
    uw2_menu_init(&menu);

    /* game palette (sea) — also the fade target */
    {
        static uint8_t sets[UW2_PALETTE_COUNT][UW2_PALETTE_BYTES];
        uw2_buf exe;
        memset(&exe, 0, sizeof(exe));
        if (!uw2_read_file(exe_path, &exe, &err) || exe.size < UW2_IMAGE_OFFSET) {
            fprintf(stderr, "image: %s\n", err.text);
            uw2_buf_free(&exe);
            return 1;
        }
        have_pal = uw2_palette_load(exe.data + UW2_IMAGE_OFFSET,
                                    exe.size - UW2_IMAGE_OFFSET,
                                    UW2_PALETTE_IMAGE, &sets, &err);
        if (have_pal) {
            if (palette_index < 0 || palette_index >= UW2_PALETTE_COUNT) {
                palette_index = 0;
            }
            memcpy(brg, sets[palette_index], UW2_PALETTE_BYTES);
        }
        have_font = uw2_font_load(exe.data + UW2_IMAGE_OFFSET,
                                  exe.size - UW2_IMAGE_OFFSET, UW2_FONT_IMAGE,
                                  &font, &err);
        uw2_buf_free(&exe);
        if (!have_pal) {
            fprintf(stderr, "palette: %s\n", err.text);
            return 1;
        }
        if (!have_font) {
            fprintf(stderr, "font: %s (menu without labels)\n", err.text);
        }
    }

    /* Panel tiles: the menu frame in the game is drawn WITH THEM (`0x721A` → `f_0707B`,
     * record 14 of `DATA1.LZW`). Without them there is no frame — but the menu works. */
    {
        uw2_err perr = {{0}};

        if (load_panel_tiles(panel_dat, exe_path, &tiles, &perr)) {
            have_tiles = 1;
        } else {
            fprintf(stderr, "menu: frame without tiles (%s)\n", perr.text);
        }
    }
    /* "exit?" question: YES/NO frame — `GRAPH.DAT` record 0 (144x56),
     * text — message 958 `Is it OK to exit NEW HORIZONS?` (Quit item handler
     * = `0x16B0A`: frame `0x721A` + message + `call 0x14169`). */
    {
        uw2_err yerr = {{0}};

        if (load_graph_record_idx("uw2_orig/GRAPH.DAT", 0, &yn_art, &yn_w, &yn_h,
                                  &yerr)) {
            printf("menu: YES/NO frame — GRAPH.DAT record 0 (%dx%d)\n", yn_w, yn_h);
        } else {
            fprintf(stderr, "menu: no YES/NO frame (%s)\n", yerr.text);
        }
        uw2_err merr = {{0}};

        if (load_message_bank_near(exe_path, &msg, &merr)) {
            have_msg = 1;
        } else {
            fprintf(stderr, "menu: question text without bank (%s)\n", merr.text);
        }
    }

    /* background frame -> indices (by default there is NO background: in the game the menu is on an empty screen) */
    if (dat_path != NULL) {
        uw2_buf dat;
        uw2_slice *slices = NULL;
        size_t count = 0;
        memset(&dat, 0, sizeof(dat));
        if (!uw2_read_file(dat_path, &dat, &err)) {
            fprintf(stderr, "frame set: %s\n", err.text);
            return 1;
        }
        if (!uw2_image_slices(dat.data, dat.size, &slices, &count, &err)
            || (size_t)frame_index >= count) {
            fprintf(stderr, "frame %d: %s\n", frame_index, err.text);
            free(slices);
            uw2_buf_free(&dat);
            return 1;
        }
        {
            uw2_frame frame;
            const uint32_t begin = slices[frame_index].begin;
            const uint32_t end = slices[frame_index].end;
            memset(&frame, 0, sizeof(frame));
            if (!uw2_decode_frame(dat.data + begin, end - begin, &frame, &err)) {
                fprintf(stderr, "frame decoder: %s\n", err.text);
                free(slices);
                uw2_buf_free(&dat);
                return 1;
            }
            width = frame.width;
            height = frame.height;
            base = frame.pixels;            /* ownership passes to us */
            frame.pixels = NULL;
            uw2_frame_free(&frame);
        }
        free(slices);
        uw2_buf_free(&dat);
    }
    (void)title;
    canvas = (uint8_t *)malloc((size_t)width * (size_t)height);
    rgb = (uint8_t *)malloc((size_t)width * (size_t)height * 3u);
    if (canvas == NULL || rgb == NULL) {
        fprintf(stderr, "no memory for menu frame\n");
        free(base);
        free(canvas);
        free(rgb);
        return 1;
    }
    (void)base;                       /* we do not draw the menu background art: it is from hero selection */
    draw_menu_indices(&menu, &font, have_tiles ? &tiles : NULL, canvas, width,
                      height, have_font);

    if (dump_path != NULL) {
        /* dump — in the full palette (without fade) for composition checking */
        uw2_palette_write_dac(brg, 0, dac);
        splash_render_dac(canvas, width, height, dac, rgb);
        frame_rgb dump_frame = {width, height, rgb};
        if (!write_bmp24(dump_path, &dump_frame, &err)) {
            fprintf(stderr, "menu dump: %s\n", err.text);
            rc = 1;
        } else {
            printf("menu dump: %s (%dx%d)\n", dump_path, width, height);
        }
        if (!want_window) {
            free(base);
            free(canvas);
            free(rgb);
            return rc;
        }
    }
    if (!want_window) {
        free(base);
        free(canvas);
        free(rgb);
        return rc;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        free(base);
        free(canvas);
        free(rgb);
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Uncharted Waters: NH - menu",
                                          width * scale, height * scale,
                                          SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    SDL_Texture *texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                                       SDL_TEXTUREACCESS_STATIC,
                                                       width, height)
                                    : NULL;
    int running = (window && renderer && texture) ? 1 : 0;
    if (!running) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        rc = 1;
    }
    if (running) {
        uw2_palette_fade fade;
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        printf("menu: %d items of record 56, frame (%d,%d,%d,%d) = %d..%d x %d..%d, "
               "background %s, palette %d; arrows/Enter/Esc\n",
               menu.count, UW2_MENU_ANCHOR_X, UW2_MENU_ANCHOR_Y, UW2_MENU_BOX_W8,
               UW2_MENU_BOX_H, UW2_MENU_ANCHOR_X * 8,
               (UW2_MENU_ANCHOR_X + UW2_MENU_BOX_W8) * 8, UW2_MENU_ANCHOR_Y,
               UW2_MENU_ANCHOR_Y + UW2_MENU_BOX_H,
               (dat_path != NULL) ? "art" : "black", palette_index);
        fflush(stdout);

        /* Fade from black into the menu palette — in steps of f_097D7, as in the game. */
        uw2_palette_fade_init(&fade, brg, NULL);
        memset(fade.shown, 0, sizeof(fade.shown));
        for (int st = 0; st < UW2_PALETTE_FADE_MAX; ++st) {
            (void)uw2_palette_fade_step(&fade, dac);
            splash_render_dac(canvas, width, height, dac, rgb);
            SDL_UpdateTexture(texture, NULL, rgb, width * 3);
            SDL_RenderClear(renderer);
            SDL_RenderTexture(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            SDL_Delay(35);
        }
        uw2_palette_write_dac(brg, 0, dac);

        while (running) {
            SDL_Event ev;
            int redraw = 0;
            while (SDL_PollEvent(&ev)) {
                /* mouse coordinates -> 640x400 canvas (the window may be stretched) */
                int win_w = width;
                int win_h = height;
                int mx = 0;
                int my = 0;
                SDL_GetWindowSize(window, &win_w, &win_h);
                if (win_w <= 0) {
                    win_w = width;
                }
                if (win_h <= 0) {
                    win_h = height;
                }
                mx = (int)(ev.button.x * (float)width / (float)win_w);
                my = (int)(ev.button.y * (float)height / (float)win_h);
                if (ev.type == SDL_EVENT_QUIT) {
                    running = 0;
                } else if (ev.type == SDL_EVENT_KEY_DOWN && asking) {
                    /* question open: arrows change the choice, Enter — click */
                    const uw2_yesno_key yk = yesno_key_from_sdl(ev.key.key);
                    const int answer = uw2_yesno_keypress(&ask, yk);

                    if (answer == 1) {
                        running = 0;
                    } else if (answer == 0) {
                        asking = 0;
                    }
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && asking
                           && ev.button.button == SDL_BUTTON_LEFT) {
                    uw2_yesno_press(&ask, mx, my);
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_MOUSE_MOTION && asking
                           && ask.dragging) {
                    (void)uw2_yesno_move(&ask, mx, my);
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP && asking
                           && ev.button.button == SDL_BUTTON_LEFT) {
                    const int answer = uw2_yesno_release(&ask, mx, my);

                    if (answer == 1) {
                        running = 0;
                    } else if (answer == 0) {
                        asking = 0;
                    }
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_KEY_DOWN && ls_open) {
                    /* slot list: arrows move the cursor, Enter — select,
                     * Esc — back to the menu (`0x16661` + YES/NO frame `0x14169`) */
                    if (ev.key.key == SDLK_ESCAPE) {
                        ls_open = 0;
                    } else if (ev.key.key == SDLK_UP || ev.key.key == SDLK_DOWN) {
                        const int step = (ev.key.key == SDLK_UP) ? -1 : 1;
                        int i = ls_cursor;

                        for (int guard = 0; guard < (int)UW2_LS_SLOTS; guard++) {
                            i = (i + step + (int)UW2_LS_SLOTS) % (int)UW2_LS_SLOTS;
                            if (ls_entries[i].occupied) {
                                ls_cursor = i;
                                break;
                            }
                        }
                    } else if (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) {
                        const uw2_ls_entry *e = &ls_entries[ls_cursor];

                        printf("menu: Load Game — slot %d, message %u, «%s», "
                               "port %u, %02u:%02u, gold %lu\n", ls_cursor + 1,
                               uw2_ls_message(e, UW2_LS_MODE_LOAD), e->label, e->port,
                               e->hour, e->minute, (unsigned long)e->gold);
                        printf("menu: loading slot %d — game state in port "
                               "read only for now (city — `--city %u "
                               "--save-slot %d`)\n", ls_cursor + 1, e->port,
                               ls_cursor);
                        fflush(stdout);
                        ls_open = 0;
                    }
                    redraw = 1;
                } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                    const uw2_menu_key k = menu_key_from_sdl(ev.key.key);
                    if (k == UW2_MENU_KEY_NONE) {
                        continue;
                    }
                    const uw2_menu_action a = uw2_menu_key_press(&menu, k);
                    if (a == UW2_MENU_ACT_QUIT) {
                        /* as in the game: ask first (`0x16B0A`) */
                        if (yn_art != NULL) {
                            asking = 1;
                            uw2_yesno_place_default(&ask, 0x18, 0x38, 0x50);
                        } else {
                            running = 0;
                        }
                    } else if (a == UW2_MENU_ACT_NEW_GAME) {
                        /* As in the game: the item handler calls the hero selection
                         * screen (`call 0x160A5`, ax=0); -1 — return to the menu.
                         * After the selection — the confirmation frame (`0x15DD0`), the
                         * "Is this OK?" question (`0x15D79`), name input (`0x15FF4`) and
                         * the question again; only then the party (`0x16496`). */
                        const int hero = select_hero_dialog(
                            "uw2_orig/GRAPH2.DAT", (int)UW2_SELECT_BG_RECORD, exe_path,
                            NULL, 1, 0);

                        if (hero >= 0) {
                            int chosen = 0;
                            uw2_ng_hero confirmed;

                            memset(&confirmed, 0, sizeof confirmed);
                            printf("menu: New Game -> hero %d; confirmation frame\n",
                                   hero);
                            fflush(stdout);
                            chosen = hero_confirm_dialog(hero, exe_path, 1, 0, &confirmed);

                            if (chosen == 1) {
                                printf("menu: New Game -> hero %d (%s %s) — "
                                       "game initialization\n",
                                       hero, confirmed.name, confirmed.surname);
                                fflush(stdout);
                                if (chosen_hero != NULL) {
                                    *chosen_hero = hero;
                                }
                                if (chosen_record != NULL) {
                                    *chosen_record = confirmed;
                                }
                                running = 0;
                            } else {
                                printf("menu: hero frame — back to selection/menu\n");
                                fflush(stdout);
                            }
                        }
                    } else if (a == UW2_MENU_ACT_LOAD_GAME) {
                        /* Handler `0x16A6E`: `lcall 0:1Ch` (open the slot
                         * file) -> `call 0x16661` (slot selection screen) ->
                         * `lcall 0:30h` (close). The screen is 10 header rows
                         * (150 B = 10 x 15), the picker has 10 positions. */
                        uw2_save ls_save;

                        memset(&ls_save, 0, sizeof ls_save);
                        if (!uw2_save_open("uw2_orig/KOUKAI2.DAT", &ls_save, &err)) {
                            printf("menu: Load Game — no save (%s)\n",
                                   err.text);
                            fflush(stdout);
                        } else {
                            const unsigned n = uw2_ls_read(&ls_save, ls_entries);

                            printf("menu: Load Game — «%u» slots of %u "
                                   "(message %u «Select a game slot.»)\n",
                                   n, UW2_LS_SLOTS, UW2_LS_MSG_LIST);
                            for (unsigned i = 0; i < UW2_LS_SLOTS; i++) {
                                if (!ls_entries[i].occupied) {
                                    continue;
                                }
                                printf("  slot %u: «%s», port %u, %02u:%02u, "
                                       "gold %lu, hero %u\n", i + 1u,
                                       ls_entries[i].label, ls_entries[i].port,
                                       ls_entries[i].hour, ls_entries[i].minute,
                                       (unsigned long)ls_entries[i].gold,
                                       ls_entries[i].hero);
                            }
                            uw2_save_free(&ls_save);
                            ls_cursor = 0;
                            while (ls_cursor < (int)UW2_LS_SLOTS &&
                                   !ls_entries[ls_cursor].occupied) {
                                ++ls_cursor;
                            }
                            if (ls_cursor >= (int)UW2_LS_SLOTS) {
                                ls_cursor = 0;
                                printf("menu: Load Game — no free slots "
                                       "(message %u)\n", UW2_LS_MSG_EMPTY);
                            } else {
                                ls_open = 1;
                            }
                            fflush(stdout);
                        }
                    } else if (a != UW2_MENU_ACT_NONE) {
                        printf("menu: selected %s -> stub\n", uw2_menu_status(&menu));
                        fflush(stdout);
                    }
                    redraw = 1;
                }
            }
            if (redraw) {
                draw_menu_indices(&menu, &font, have_tiles ? &tiles : NULL, canvas,
                                  width, height, have_font);
                if (ls_open) {
                    /* list rows: x 168..472, y = (idx+6)*16 (`0x16508`) */
                    (void)uw2_ls_draw(have_font ? &font : NULL,
                                      have_tiles ? &tiles : NULL, canvas, width,
                                      height, ls_entries, ls_cursor, have_font);
                }
                if (asking) {
                    /* question frame: (0x16,0x30,0x24,0x50) — from `0x16B0A` */
                    uw2_dlg_rect qbox;

                    qbox.x = (uint8_t)0x16;
                    qbox.y = (uint8_t)0x30;
                    qbox.w = (uint8_t)0x24;
                    qbox.h = (uint8_t)0x50;
                    if (have_tiles) {
                        (void)uw2_panel_draw(canvas, width, height, &tiles, &qbox);
                    }
                    if (have_msg) {
                        draw_bank_record_index(&font, canvas, width, height, &msg,
                                               958u, qbox.x * 8 + 8, qbox.y + 12, 7u);
                    }
                    if (yn_art != NULL) {
                        (void)uw2_yesno_draw(canvas, width, height, yn_art, yn_w, yn_h,
                                             &ask);
                    }
                }
            }
            if (running) {
                splash_render_dac(canvas, width, height, dac, rgb);
                SDL_UpdateTexture(texture, NULL, rgb, width * 3);
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
            }
            SDL_Delay(16);
        }
        /* fade to black on exit */
        for (int st = 0; st < UW2_PALETTE_FADE_MAX; ++st) {
            (void)uw2_palette_fade_to_black(&fade, dac, 1u);
            splash_render_dac(canvas, width, height, dac, rgb);
            SDL_UpdateTexture(texture, NULL, rgb, width * 3);
            SDL_RenderClear(renderer);
            SDL_RenderTexture(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            SDL_Delay(30);
        }
    }
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(base);
    free(canvas);
    free(rgb);
    return rc;
}

/* ------------------------------------------------------------------ */
/* A scene from SNR*.DAT in the port: VM + panels/dialog + interface palette. */
/* ------------------------------------------------------------------ */
/* First end-to-end link of the layers (§8.0 item 4): the VM executes the route, hooks
 * open panels (`uw2_dlg_panel_open`), load the message text from the scenario bank
 * (.MES) into the dialog model and draw the current page in the game font.
 * Palette — interface (`info`, DS:0xAB6E from MAIN.EXE).
 * Panel graphics (session 7): the panel frame and field are drawn with real
 * tiles from record 14 of the DATA1.LZW archive — `uw2_panel_draw`, a port of
 * SEG0 f_0707B (see port/uw2_panel.h and notes/findings/dialog-layer.md §9).
 * If the archive is not next to MAIN.EXE, the previous frame by the panel record remains. */

typedef struct {
    uw2_dlg_state st;
    const uw2_text_bank *bank;
    const uw2_font *font;
    const uw2_panel_tiles *tiles;   /* panel frame tiles (may be absent) */
    uint8_t *canvas;
    unsigned panels;
    unsigned texts;
    unsigned waits;
    int drawn;              /* 1 — the canvas holds the last drawn frame */
    int stop;
} play_ctx;

/* Message text `mes` from the scenario bank. In SNR*.MES the message number is the
 * RECORD NUMBER (the file has 272 records, one line each; the VM asks for mes=110…123 and
 * so on), not the index of a line inside record 0 — verified with `textdump --list`. */
static int play_message(const play_ctx *c, uint16_t mes, char *buf, size_t cap)
{
    const uw2_text_record *rec;

    if (c->bank == NULL || c->bank->rec_count == 0 || buf == NULL || cap == 0) {
        return 0;
    }
    if (mes >= c->bank->rec_count) {
        return 0;
    }
    rec = &c->bank->recs[mes];
    if (rec->count == 0) {
        return 0;
    }
    {
        const char *raw = uw2_text_at(c->bank, mes, 0);
        const uint32_t len = c->bank->strs[rec->first].len;

        if (raw == NULL) {
            return 0;
        }
        expand_text(raw, len, buf, cap);
    }
    return 1;
}

/* Frame: black background, panel (with DATA1.LZW tiles or a frame by the record),
 * lines of the current text page. */
static void play_draw(play_ctx *c)
{
    int n;

    if (c->canvas == NULL) {
        return;
    }
    memset(c->canvas, 0, (size_t)UW2_SCREEN_W * (size_t)UW2_SCREEN_H);
    for (n = 0; n < (int)UW2_DLG_PANEL_COUNT; ++n) {
        if (uw2_dlg_panel_addr((uint8_t)n) != c->st.cur) {
            continue;
        }
        {
            const uw2_dlg_panel *p = &c->st.panel[n];
            int x0;
            int y0;
            int x1;
            int y1;
            int x;
            int y;
            int painted = 0;

            /* Panel with real tiles: f_0707B (pw = x, ph = y). */
            if (c->tiles != NULL) {
                painted = uw2_panel_draw(c->canvas, UW2_SCREEN_W, UW2_SCREEN_H,
                                         c->tiles, &p->src);
            }
            /* panel field: x,w — 8-pixel columns, y,h — unfolded rows */
            x0 = (int)p->src.x * 8;
            y0 = (int)p->src.y;
            x1 = x0 + (int)p->src.w * 8;
            y1 = y0 + (int)p->src.h;

            if (x1 > UW2_SCREEN_W) {
                x1 = UW2_SCREEN_W;
            }
            if (y1 > UW2_SCREEN_H) {
                y1 = UW2_SCREEN_H;
            }
            if (!painted) {
                /* Fallback (no DATA1.LZW): a frame by the panel record. */
                for (x = x0; x < x1; ++x) {
                    if (x >= 0) {
                        if (y0 >= 0 && y0 < UW2_SCREEN_H) {
                            c->canvas[y0 * UW2_SCREEN_W + x] = 7;
                        }
                        if (y1 > 0 && y1 - 1 < UW2_SCREEN_H) {
                            c->canvas[(y1 - 1) * UW2_SCREEN_W + x] = 7;
                        }
                    }
                }
                for (y = y0; y < y1; ++y) {
                    if (y >= 0 && y < UW2_SCREEN_H) {
                        if (x0 >= 0 && x0 < UW2_SCREEN_W) {
                            c->canvas[y * UW2_SCREEN_W + x0] = 7;
                        }
                        if (x1 > 0 && x1 - 1 < UW2_SCREEN_W) {
                            c->canvas[y * UW2_SCREEN_W + (x1 - 1)] = 7;
                        }
                    }
                }
            }
            /* page text: x — the left edge of the field from the record (DS:0x87F8
             * is set by f_32178: ax = [bx+0x10], that is p->box.x in columns) */
            if (c->font != NULL) {
                uint16_t lines[UW2_DLG_MAX_TEXT_LINES];
                const uint16_t cnt = uw2_dialog_page_lines(&c->st, lines,
                                                           UW2_DLG_MAX_TEXT_LINES);
                const int tx = (int)p->box.x * 8;

                for (uint16_t k = 0; k < cnt; ++k) {
                    const char *s = uw2_dlg_text_line(&c->st.text, lines[k]);
                    const int ty = (int)uw2_dlg_pager_line_y(&c->st, k);

                    if (s != NULL) {
                        font_text_index(c->font, c->canvas, UW2_SCREEN_W,
                                        UW2_SCREEN_H, tx, ty, s, 15);
                        c->drawn = 1;
                    }
                }
            }
        }
        break;
    }
}

/* Panel frame tiles: record 14 of the DATA1.LZW archive (f_16D42: line
 * DS:0x0B64 = "C:DATA1.LZW", `mov ax,0Eh` = record, `mov ax,3EA0h` = size).
 * The archive is searched for next to MAIN.EXE (--exe); the path can be set with --panel-dat. */
static int load_panel_tiles(const char *dat_path, const char *exe_path,
                            uw2_panel_tiles *out, uw2_err *err)
{
    uw2_buf file;
    uw2_archive arch;
    uw2_buf rec;
    char alt[512];
    const char *use = dat_path;
    int ok;

    memset(&file, 0, sizeof(file));
    memset(&arch, 0, sizeof(arch));
    memset(&rec, 0, sizeof(rec));

    if (use == NULL) {
        const size_t len = strlen(exe_path);
        const char *base = "MAIN.EXE";

        if (len >= strlen(base) &&
            strcmp(exe_path + len - strlen(base), base) == 0) {
            memcpy(alt, exe_path, len - strlen(base));
            alt[len - strlen(base)] = '\0';
            strncat(alt, "DATA1.LZW", sizeof(alt) - strlen(alt) - 1);
            use = alt;
        } else {
            use = "uw2_orig\\DATA1.LZW";
        }
    }
    if (!uw2_read_file(use, &file, err)) {
        return 0;
    }
    if (!uw2_archive_open(file.data, file.size, &arch, err)) {
        uw2_buf_free(&file);
        return 0;
    }
    ok = 0;
    if ((size_t)UW2_PANEL_ARCH_RECORD < arch.count &&
        uw2_archive_extract(file.data, file.size, &arch, (int)UW2_PANEL_ARCH_RECORD,
                            &rec, err)) {
        ok = uw2_panel_load(rec.data, rec.size, 0u, out, err);
        printf("panels: %s, record %u = %lu B (code requests %lu B)\n", use,
               (unsigned)UW2_PANEL_ARCH_RECORD, (unsigned long)rec.size,
               (unsigned long)UW2_PANEL_RECORD_SIZE);
    } else if (ok == 0 && err->text[0] == '\0') {
        uw2_err_set(err, "%s: no record %u", use, (unsigned)UW2_PANEL_ARCH_RECORD);
    }
    uw2_buf_free(&rec);
    uw2_archive_free(&arch);
    uw2_buf_free(&file);
    return ok;
}

/* ---- VM hooks ---- */

static void ph_panel_open(void *u, uint8_t panel)
{
    play_ctx *c = (play_ctx *)u;

    c->panels++;
    (void)uw2_dlg_panel_open(&c->st, panel);
    play_draw(c);
}

static void ph_panel_close_last(void *u)
{
    play_ctx *c = (play_ctx *)u;

    (void)uw2_dlg_panel_close(&c->st);
    play_draw(c);
}

static void ph_panel_close_all(void *u)
{
    play_ctx *c = (play_ctx *)u;

    (void)uw2_dlg_panel_close_all(&c->st);
}

static void ph_panel_select(void *u, uint8_t panel)
{
    play_ctx *c = (play_ctx *)u;

    (void)uw2_dlg_panel_select(&c->st, panel);
    play_draw(c);
}

/* Load message `mes` into the dialog model and start the page. */
static void ph_show(void *u, uint16_t mes, int single_line)
{
    play_ctx *c = (play_ctx *)u;
    char message[1024];

    c->texts++;
    if (getenv("UW2_PLAY_DEBUG") != NULL) {
        printf("    show mes=%u (single=%d), records in bank %zu, in record 0 lines %u\n",
               mes, single_line, c->bank->rec_count,
               (c->bank->rec_count > 0) ? c->bank->recs[0].count : 0u);
    }
    if (!play_message(c, mes, message, sizeof message)) {
        play_draw(c);
        return;
    }
    if (uw2_dlg_text_load(&c->st.text, message) == 0) {
        play_draw(c);
        return;
    }
    if (!single_line) {
        (void)uw2_dlg_text_split(&c->st.text);
    }
    (void)uw2_dlg_text_begin(&c->st);
    uw2_dlg_pager_begin(&c->st);
    if (getenv("UW2_PLAY_DEBUG") != NULL) {
        uint16_t lines[UW2_DLG_MAX_TEXT_LINES];
        const uint16_t cnt = uw2_dialog_page_lines(&c->st, lines,
                                                   UW2_DLG_MAX_TEXT_LINES);

        printf("    mes=%u lines %u, on page %u, panel cur=%04X, "
               "top=%u bottom=%u step=%u\n",
               mes, c->st.text.count, cnt, c->st.cur, c->st.area.top,
               c->st.area.bottom, c->st.area.step);
        if (cnt > 0) {
            printf("      \"%s\"\n", uw2_dlg_text_line(&c->st.text, lines[0]));
        }
    }
    play_draw(c);
}

static void ph_show_text(void *u, uint16_t mes) { ph_show(u, mes, 0); }
static void ph_show_line(void *u, uint16_t mes) { ph_show(u, mes, 1); }

static void ph_wait_key(void *u)
{
    play_ctx *c = (play_ctx *)u;

    c->waits++;
    play_draw(c);
    /* in non-window mode just continue: the goal is to run the scene */
    (void)c;
}

static void play_hooks(uw2_vm_hooks *h)
{
    memset(h, 0, sizeof(*h));
    h->panel_open = ph_panel_open;
    h->panel_close_last = ph_panel_close_last;
    h->panel_close_all = ph_panel_close_all;
    h->panel_select = ph_panel_select;
    h->show_text = ph_show_text;
    h->show_line = ph_show_line;
    h->show_line_var = ph_show_line;
    h->wait_key = ph_wait_key;
}

/* Run one route of the SNR*.DAT scene with panel and text rendering.
 * Returns 0 on success. `route_spec` is the route key in hex (e.g. A306),
 * NULL — the first route of section 0, subsection 0 is taken. `panel_dat` — the archive with
 * frame tiles (NULL — search for DATA1.LZW next to MAIN.EXE). */
static int run_play(const char *dat_path, const char *mes_path, const char *exe_path,
                    const char *panel_dat, const char *route_spec, int scale,
                    int want_window, const char *dump_path)
{
    uw2_err err = {{0}};
    uw2_buf datm;
    uw2_buf mes;
    uw2_font font;
    uw2_text_bank bank;
    uw2_vm vm;
    uw2_vm_hooks hooks;
    uw2_panel_tiles tiles;
    play_ctx ctx;
    uint8_t brg[UW2_PALETTE_BYTES];
    uint8_t dac[UW2_PALETTE_COLORS][3];
    uint32_t secs[64];
    size_t nsec;
    unsigned want = 0;
    int rc = 1;
    frame_rgb frame = {0, 0, NULL};
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;

    memset(&datm, 0, sizeof datm);
    memset(&mes, 0, sizeof mes);
    memset(&bank, 0, sizeof bank);
    memset(&vm, 0, sizeof vm);
    memset(&ctx, 0, sizeof ctx);
    memset(&font, 0, sizeof font);
    memset(&tiles, 0, sizeof tiles);

    if (!uw2_read_file(dat_path, &datm, &err)) {
        fprintf(stderr, "scenario: %s\n", err.text);
        return 1;
    }
    if (datm.size < 0x20) {
        fprintf(stderr, "%s: file too short\n", dat_path);
        uw2_buf_free(&datm);
        return 1;
    }
    nsec = uw2_vm_sections(datm.data, datm.size, secs, 64u);
    if (nsec == 0) {
        fprintf(stderr, "%s: section table was not parsed\n", dat_path);
        uw2_buf_free(&datm);
        return 1;
    }
    if (route_spec != NULL) {
        want = (unsigned)strtoul(route_spec, NULL, 16);
    }

    if (!load_game_font(exe_path, UW2_FONT_IMAGE, &font, &err)) {
        fprintf(stderr, "font: %s\n", err.text);
        goto done;
    }
    if (!splash_palette_named("info", exe_path, brg, &err)) {
        fprintf(stderr, "palette: %s\n", err.text);
        goto done;
    }
    uw2_palette_write_dac(brg, 0, dac);

    if (mes_path != NULL && uw2_read_file(mes_path, &mes, &err)) {
        if (!uw2_text_read(mes.data, mes.size, 4, UW2_TEXT_SCENARIO, &bank, &err)) {
            fprintf(stderr, "text: %s\n", err.text);
        } else {
            printf("text: %s, %zu records\n", mes_path, bank.rec_count);
        }
    } else {
        printf("text: not specified (--play-mes), messages will not be printed\n");
    }

    ctx.bank = &bank;
    ctx.font = &font;
    /* Panel frame — with tiles from DATA1.LZW (record 14). If not found — the panel
     * is drawn with the previous frame by the record, and the reason goes to stderr. */
    {
        uw2_err perr = {{0}};

        if (load_panel_tiles(panel_dat, exe_path, &tiles, &perr)) {
            ctx.tiles = &tiles;
        } else {
            fprintf(stderr, "panels: %s (frame will be simplified)\n", perr.text);
        }
    }
    ctx.canvas = (uint8_t *)malloc((size_t)UW2_SCREEN_W * (size_t)UW2_SCREEN_H);
    if (ctx.canvas == NULL) {
        fprintf(stderr, "out of memory for frame\n");
        goto done;
    }
    play_hooks(&hooks);

    /* The route key repeats in different (section, subsection). We run all
     * matches "dry" (canvas disabled) and take the one where the VM shows more:
     * this is how `--play-route 0D08` lands in a meaningful scene, not an empty one. */
    {
        unsigned char *canvas = ctx.canvas;
        int best_sec = -1;
        int best_sub = -1;
        uint32_t best_base = 0;
        unsigned best_score = 0;

        ctx.canvas = NULL;
        for (size_t si = 0; si < nsec; ++si) {
            for (unsigned sub = 0; sub < 16u; ++sub) {
                uw2_vm_route rs2[256];
                uint32_t b2 = 0;
                size_t n2;

                if (!uw2_vm_table_base(datm.data, datm.size, secs[si], sub, &b2)) {
                    break;
                }
                n2 = uw2_vm_routes(datm.data, datm.size, b2, rs2, 256u);
                if (n2 == 0) {
                    break;
                }
                for (size_t r = 0; r < n2; ++r) {
                    uw2_vm dry;
                    uw2_vm_hooks dh;
                    unsigned score;

                    if (route_spec != NULL && rs2[r].key != want) {
                        continue;
                    }
                    memset(&dry, 0, sizeof dry);
                    uw2_dlg_state_init(&ctx.st);
                    ctx.panels = 0;
                    ctx.texts = 0;
                    ctx.waits = 0;
                    play_hooks(&dh);
                    uw2_vm_init(&dry, 0);
                    dry.hooks = dh;
                    dry.hooks.user = &ctx;
                    uw2_vm_set_script(&dry, datm.data, (uint32_t)datm.size, b2,
                                      (uint8_t)si, (uint8_t)sub);
                    if (!uw2_vm_route_match(&dry, (uint8_t)(rs2[r].key >> 8),
                                            (uint8_t)(rs2[r].key & 0xFFu))) {
                        continue;
                    }
                    (void)uw2_vm_run(&dry);
                    score = ctx.texts * 10u + ctx.panels * 5u + ctx.waits;
                    if (score > best_score || best_sec < 0) {
                        best_score = score;
                        best_sec = (int)si;
                        best_sub = (int)sub;
                        best_base = b2;
                        want = rs2[r].key;
                    }
                }
            }
        }
        ctx.canvas = canvas;
        if (best_sec < 0) {
            fprintf(stderr, "route %04X not found in %s\n", want, dat_path);
            goto done;
        }
        uw2_dlg_state_init(&ctx.st);
        ctx.panels = 0;
        ctx.texts = 0;
        ctx.waits = 0;
        {
            uw2_vm_end e;

            memset(&vm, 0, sizeof vm);
            uw2_vm_init(&vm, 0);
            vm.hooks = hooks;
            vm.hooks.user = &ctx;
            uw2_vm_set_script(&vm, datm.data, (uint32_t)datm.size, best_base,
                              (uint8_t)best_sec, (uint8_t)best_sub);
            if (!uw2_vm_route_match(&vm, (uint8_t)(want >> 8),
                                    (uint8_t)(want & 0xFFu))) {
                fprintf(stderr, "route %04X not matched\n", want);
                goto done;
            }
            e = uw2_vm_run(&vm);
            printf("scene %s: section %d subsection %d, route %04X, %u instructions, "
                   "outcome %d; panels %u, messages %u, key waits %u\n",
                   dat_path, best_sec, best_sub, want, (unsigned)vm.steps, (int)e,
                   ctx.panels, ctx.texts, ctx.waits);
            fflush(stdout);
        }
    }
    /* The frame is already drawn by the hooks (the last show_text/panel). If nothing
     * was drawn — redraw so the dump is meaningful. */
    if (!ctx.drawn) {
        play_draw(&ctx);
    }
    if (dump_path != NULL) {
        frame.width = UW2_SCREEN_W;
        frame.height = UW2_SCREEN_H;
        frame.rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * (size_t)UW2_SCREEN_H * 3u);
        if (frame.rgb == NULL) {
            fprintf(stderr, "out of memory for RGB\n");
            goto done;
        }
        splash_render_dac(ctx.canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, frame.rgb);
        if (!write_bmp24(dump_path, &frame, &err)) {
            fprintf(stderr, "dump: %s\n", err.text);
            goto done;
        }
        printf("frame dump: %s\n", dump_path);
    }
    if (want_window) {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
            goto done;
        }
        frame.width = UW2_SCREEN_W;
        frame.height = UW2_SCREEN_H;
        if (frame.rgb == NULL) {
            frame.rgb = (uint8_t *)malloc((size_t)UW2_SCREEN_W * (size_t)UW2_SCREEN_H * 3u);
        }
        if (frame.rgb == NULL) {
            goto done;
        }
        splash_render_dac(ctx.canvas, UW2_SCREEN_W, UW2_SCREEN_H, dac, frame.rgb);
        window = SDL_CreateWindow("Uncharted Waters: New Horizons - scene",
                                  UW2_SCREEN_W * scale, UW2_SCREEN_H * scale,
                                  SDL_WINDOW_RESIZABLE);
        renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
        texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                               SDL_TEXTUREACCESS_STATIC, UW2_SCREEN_W,
                                               UW2_SCREEN_H)
                           : NULL;
        if (window != NULL && renderer != NULL && texture != NULL) {
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
            SDL_UpdateTexture(texture, NULL, frame.rgb, UW2_SCREEN_W * 3);
            for (int f = 0; f < 600 && !ctx.stop; ++f) {
                SDL_Event ev;

                while (SDL_PollEvent(&ev)) {
                    if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_KEY_DOWN) {
                        ctx.stop = 1;
                    }
                }
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
                SDL_Delay(30);
            }
        }
    }
    rc = 0;

done:
    if (texture != NULL) {
        SDL_DestroyTexture(texture);
    }
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
    }
    if (window != NULL) {
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
    frame_rgb_free(&frame);
    free(ctx.canvas);
    uw2_text_free(&bank);
    uw2_buf_free(&mes);
    uw2_buf_free(&datm);
    return rc;
}

/* Walk ALL routes of the scenario and print those where the VM opens panels or
 * shows text. Draws nothing (canvas/font = NULL) — this checks that
 * the VM -> hooks -> dialog link works on a real file. */
static int run_play_scan(const char *dat_path, const char *mes_path)
{
    uw2_err err = {{0}};
    uw2_buf datm;
    uw2_buf mes;
    uw2_text_bank bank;
    play_ctx ctx;
    uint32_t secs[64];
    size_t nsec;
    unsigned total_routes = 0;
    unsigned rich = 0;
    unsigned total_texts = 0;
    unsigned total_panels = 0;
    unsigned total_waits = 0;

    memset(&datm, 0, sizeof datm);
    memset(&mes, 0, sizeof mes);
    memset(&bank, 0, sizeof bank);
    memset(&ctx, 0, sizeof ctx);

    if (!uw2_read_file(dat_path, &datm, &err)) {
        fprintf(stderr, "scenario: %s\n", err.text);
        return 1;
    }
    nsec = uw2_vm_sections(datm.data, datm.size, secs, 64u);
    if (mes_path != NULL && uw2_read_file(mes_path, &mes, &err)) {
        if (uw2_text_read(mes.data, mes.size, 4, UW2_TEXT_SCENARIO, &bank, &err)) {
            printf("text: %s, %zu records\n", mes_path, bank.rec_count);
        } else {
            fprintf(stderr, "text: %s\n", err.text);
        }
    }
    ctx.bank = &bank;

    for (size_t si = 0; si < nsec; ++si) {
        for (unsigned sub = 0; sub < 16u; ++sub) {
            uw2_vm_route rs[256];
            uint32_t base = 0;
            size_t nr;

            if (!uw2_vm_table_base(datm.data, datm.size, secs[si], sub, &base)) {
                break;
            }
            nr = uw2_vm_routes(datm.data, datm.size, base, rs, 256u);
            if (nr == 0) {
                break;
            }
            for (size_t r = 0; r < nr; ++r) {
                uw2_vm vm;
                uw2_vm_hooks hooks;

                memset(&vm, 0, sizeof vm);
                uw2_dlg_state_init(&ctx.st);
                ctx.panels = 0;
                ctx.texts = 0;
                ctx.waits = 0;
                play_hooks(&hooks);
                uw2_vm_init(&vm, 0);
                vm.hooks = hooks;
                vm.hooks.user = &ctx;
                uw2_vm_set_script(&vm, datm.data, (uint32_t)datm.size, base,
                                  (uint8_t)si, (uint8_t)sub);
                if (!uw2_vm_route_match(&vm, (uint8_t)(rs[r].key >> 8),
                                        (uint8_t)(rs[r].key & 0xFFu))) {
                    continue;
                }
                (void)uw2_vm_run(&vm);
                total_routes++;
                total_texts += ctx.texts;
                total_panels += ctx.panels;
                total_waits += ctx.waits;
                if (ctx.texts > 0 || ctx.panels > 0) {
                    rich++;
                    printf("  section %2zu subsection %2u route %04X: %u instructions, "
                           "panels %u, messages %u, waits %u\n",
                           si, sub, rs[r].key, (unsigned)vm.steps, ctx.panels,
                           ctx.texts, ctx.waits);
                }
            }
        }
    }
    printf("scan %s: %u routes, of which with panels/text %u "
           "(panels %u, messages %u, waits %u)\n",
           dat_path, total_routes, rich, total_panels, total_texts, total_waits);
    uw2_text_free(&bank);
    uw2_buf_free(&mes);
    uw2_buf_free(&datm);
    return (rich > 0) ? 0 : 1;
}

int main(int argc, char **argv) {
    const char *dat_path = NULL;
    const char *frame_path = NULL;
    const char *text_path = NULL;
    const char *dump_path = NULL;
    const char *keytest = NULL;
    const char *exe_path = "uw2_orig/MAIN.EXE";
    size_t font_offset = UW2_FONT_IMAGE;
    int palette_index = 2;      /* 2 = Day (as in the game by day and on the port map) */
    int use_gray = 0;           /* 1 = draw indices as grayscale */
    int print_text = 0;         /* 1 = print the expanded text of the record */
    int dat_index = 0;
    int text_width = 0;
    int text_record = 0;
    int record_cursor = 0;
    int frames_to_show = -1;
    int scale = 2;
    int want_window = 1;
    const char *splash_path = NULL;      /* --splash F: intro */
    int want_menu = 0;                   /* --menu: startup menu */
    int menu_frame = 25;                 /* frame of the frame set for the menu */
    int menu_frame_given = 0;            /* --menu-frame given explicitly */
    const char *menu_art = "none";       /* --menu-art none|graph2|graph (default — black background) */
    const char *menu_dump = NULL;        /* --menu-dump out.bmp */
    /* Default intro palette — record 13 of the OPEN.EXE array
     * (DS:0x00F8 + 13*0x30): proven in session 5 (48/48 bytes against OPEN_13.PAL
     * from third-party UWNHTools, see notes/findings/splash-intro.md §3a). */
    const char *splash_pal = "open:13";
    int splash_hold = -1;                /* -1 = step delays from the scene code */
    int splash_pace = 40;                /* ms per unit of the scene timer */
    int title_wait_ms = 8000;            /* how long the title waits for a key */
    const char *play_path = NULL;        /* --play F.dat: scene from SNR*.DAT */
    const char *play_mes = NULL;         /* --play-mes F.mes: scenario text bank */
    const char *play_route = NULL;       /* --play-route A306: route key */
    const char *panel_dat = NULL;        /* --panel-dat F.LZW: archive with tiles */
    int want_select = 0;                 /* --select: character selection screen */
    int select_hero = -1;                /* --hero N: immediately highlight the hero */
    int new_game_hero = -1;              /* --new-game N: full new-game chain */
    int want_new_game_report = 0;        /* --new-game-only: frame and report only */
    /* new game: where the slot is written, what the RNG is seeded with, where to put frames */
    const char *new_game_save_src = "uw2_orig/KOUKAI2.DAT";  /* --new-game-save SRC */
    const char *new_game_save_out = "work/save/newgame.dat";  /* --new-game-save-out F */
    uint32_t new_game_rng = UW2_NP_RNG_DEFAULT;  /* --new-game-rng N */
    const char *new_game_dump_dir = NULL;        /* --new-game-dump-dir DIR: frames per step */
    const char *new_game_name = NULL;            /* --new-game-name TEXT */
    const char *new_game_surname = NULL;         /* --new-game-surname TEXT */
    int city_port = -1;                  /* --city N: port screen */
    const char *city_art = "uw2_orig/GRAPH.DAT";   /* --city-dat F */
    int city_record = 3;                 /* --city-record N: city screen frame */
    const char *walk_script = NULL;      /* --walk RRRUUULL: steps around the city */
    const char *city_dir = "uw2_orig";   /* --city-dir DIR: game files */
    int city_panel = 1;                  /* --panel on|off: panel (slice 4) */
    int city_save_slot = -1;             /* --save-slot N: save slot */
    const char *city_save = NULL;        /* --save F: save file */
    int city_tick_override = -1;         /* --tick N: time of day for checks */
    int stand_x = -1;                    /* --stand X,Y: place the player */
    int stand_y = -1;
    int tab_open = -1;                   /* --tab N: menu tab (0..3) */
    int city_citizens = 1;               /* --citizens on|off: citizens */
    int city_town_frames = 1;            /* --town-frames N: city frames before dump */
    uint32_t city_rng = 0;               /* --rng N: RNG seed (starts at 0 in the game) */
    int city_fleet_info = 0;             /* --fleet-info: Fleet Info form */
    int city_ship_info = -1;             /* --ship-info [N]: ship card */
    int city_mate_info = -1;             /* --mate-info [N]: sailor card */
    int city_hero_info = 0;              /* --hero-info: hero card */
    int city_crew_list = 0;              /* --crew-list: ship list */
    int city_assign_crew = -1;           /* --assign-crew [N]: shares panel */
    int city_scrap = -1;                 /* --scrap [N]: «Scrap» (Fleet 3) */
    int city_transfer_cargo = -1;        /* --transfer-cargo [N]: Fleet 6 */
    int city_change_captain = 0;         /* --change-captain: Crew 0 */
    int city_change_duty = 0;            /* --change-duty: Crew 1 */
    int city_transfer_crew = 0;          /* --transfer-crew: Crew 2 */
    int city_rations = 0;                /* --rations: Crew 5 */
    int city_rearrange = 0;              /* --rearrange: Fleet 2 */
    int city_cargo_info = -1;            /* --cargo-info [N]: Fleet 4 */
    int city_log_goods = 0;              /* --log-goods: Fleet 5 */
    int city_wages = 0;                  /* --wages: Crew 4 */
    int city_list_geom = -1;             /* --list-geom T[,N]: list table */
    const char *city_list_steps = NULL;  /* --list-steps T,N,keys: steps 0x1541A */
    const char *city_list_title = NULL;  /* --list-title T: title (MENU.DAT 47) */
    const char *city_list_row = NULL;    /* --list-row T,R: row of type T, record R */
    const char *city_list_drag = NULL;   /* --list-drag "T,mx,my[;mx,my]": 0x14EC3 */
    const char *city_list_click = NULL;  /* --list-click "T,N,mx,my[;…]": 0x150C4 */
    const char *city_list_thumb = NULL;  /* --list-thumb "T,N,v4,grab,my[,…]": 0x151B9 */
    int city_form = -1;                  /* --form N: form as from menu (0/1) */
    int want_journal = 0;                /* --journal [N]: Journal (Info 4) */
    int want_journal_page = -1;          /* N — journal page */
    const char *want_journal_pick = NULL;/* --journal-pick "r,…": page cycling */
    int want_journal_diag = 0;           /* --journal-diag: window string */
    int want_discovery = 0;              /* --discovery [N]: Info 3 (list/panel) */
    int want_items = 0;                  /* --items: Info 2 (item list) */
    int want_chart = 0;                  /* --chart: Info 5 (world map) */
    int want_portmap = 0;                /* --portmap: Info 6 (port map) */
    int city_save_write = -1;            /* --save-write N: write slot (Save Game) */
    const char *city_save_out = "work/save/saved.dat";  /* --save-out F: where to write */
    const char *select_art = "uw2_orig/GRAPH2.DAT";  /* --select-art F: frame set */
    const char *select_kao = NULL;       /* --kao F.LZW: portraits (default next to MAIN.EXE) */
    const char *select_dump = NULL;      /* --select-dump out.bmp */
    uw2_text_kind text_kind = UW2_TEXT_MESSAGE;

    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        const int has_next = (i + 1 < argc);
        if (strcmp(arg, "--dat") == 0 && has_next) dat_path = argv[++i];
        else if (strcmp(arg, "--index") == 0 && has_next) dat_index = atoi(argv[++i]);
        else if (strcmp(arg, "--frame") == 0 && has_next) frame_path = argv[++i];
        else if (strcmp(arg, "--text") == 0 && has_next) text_path = argv[++i];
        else if (strcmp(arg, "--text-width") == 0 && has_next) text_width = atoi(argv[++i]);
        else if (strcmp(arg, "--text-kind") == 0 && has_next) {
            if (!uw2_text_parse_kind(argv[++i], &text_kind)) {
                fprintf(stderr, "unknown text type\n");
                return 2;
            }
        }
        else if (strcmp(arg, "--record") == 0 && has_next) text_record = atoi(argv[++i]);
        else if (strcmp(arg, "--keytest") == 0 && has_next) keytest = argv[++i];
        else if (strcmp(arg, "--exe") == 0 && has_next) exe_path = argv[++i];
        else if (strcmp(arg, "--font-offset") == 0 && has_next)
            font_offset = (size_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(arg, "--palette") == 0 && has_next) palette_index = atoi(argv[++i]);
        else if (strcmp(arg, "--gray") == 0) use_gray = 1;
        else if (strcmp(arg, "--player-first") == 0 && has_next) g_player_first = argv[++i];
        else if (strcmp(arg, "--player-last") == 0 && has_next) g_player_last = argv[++i];
        else if ((strcmp(arg, "--var") == 0 || strcmp(arg, "--str") == 0) && has_next) {
            const char *spec = argv[++i];
            const char *eq = strchr(spec, '=');
            if (eq) {
                const int index = atoi(spec);
                if (index >= 0 && index < 100) {
                    if (arg[2] == 'v') g_var_num[index] = eq + 1;
                    else g_var_str[index] = eq + 1;
                }
            }
        } else if (strcmp(arg, "--print-text") == 0) print_text = 1;
        else if (strcmp(arg, "--dump") == 0 && has_next) dump_path = argv[++i];
        else if (strcmp(arg, "--frames") == 0 && has_next) frames_to_show = atoi(argv[++i]);
        else if (strcmp(arg, "--scale") == 0 && has_next) scale = atoi(argv[++i]);
        else if (strcmp(arg, "--no-window") == 0) want_window = 0;
        else if (strcmp(arg, "--splash") == 0 && has_next) splash_path = argv[++i];
        else if (strcmp(arg, "--menu") == 0) want_menu = 1;
        else if (strcmp(arg, "--menu-art") == 0 && has_next) menu_art = argv[++i];
        else if (strcmp(arg, "--menu-frame") == 0 && has_next) {
            menu_frame = atoi(argv[++i]);
            menu_frame_given = 1;
        }
        else if (strcmp(arg, "--menu-dump") == 0 && has_next)
            menu_dump = argv[++i];
        else if (strcmp(arg, "--splash-palette") == 0 && has_next)
            splash_pal = argv[++i];
        else if (strcmp(arg, "--splash-hold") == 0 && has_next)
            splash_hold = atoi(argv[++i]);
        else if (strcmp(arg, "--splash-pace") == 0 && has_next)
            splash_pace = atoi(argv[++i]);
        else if (strcmp(arg, "--play") == 0 && has_next) play_path = argv[++i];
        else if (strcmp(arg, "--play-mes") == 0 && has_next) play_mes = argv[++i];
        else if (strcmp(arg, "--play-route") == 0 && has_next) play_route = argv[++i];
        else if (strcmp(arg, "--panel-dat") == 0 && has_next) panel_dat = argv[++i];
        else if (strcmp(arg, "--select") == 0) want_select = 1;
        else if (strcmp(arg, "--hero") == 0 && has_next) select_hero = atoi(argv[++i]);
        else if (strcmp(arg, "--new-game") == 0 && has_next)
            new_game_hero = atoi(argv[++i]);
        else if (strcmp(arg, "--new-game-only") == 0) want_new_game_report = 1;
        else if (strcmp(arg, "--new-game-save") == 0 && has_next)
            new_game_save_src = argv[++i];
        else if (strcmp(arg, "--new-game-save-out") == 0 && has_next)
            new_game_save_out = argv[++i];
        else if (strcmp(arg, "--new-game-rng") == 0 && has_next)
            new_game_rng = (uint32_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(arg, "--new-game-dump-dir") == 0 && has_next)
            new_game_dump_dir = argv[++i];
        else if (strcmp(arg, "--new-game-name") == 0 && has_next)
            new_game_name = argv[++i];
        else if (strcmp(arg, "--new-game-surname") == 0 && has_next)
            new_game_surname = argv[++i];
        else if (strcmp(arg, "--auto-keys") == 0 && has_next) {
            const char *p = argv[++i];

            while (*p != '\0' && ak_n < (int)(sizeof ak_keys / sizeof ak_keys[0])) {
                char tok[16];
                size_t n = 0;
                SDL_Keycode k = 0;

                while (*p == ',' || *p == ' ') {
                    ++p;
                }
                while (*p != '\0' && *p != ',' && n + 1u < sizeof tok) {
                    tok[n++] = *p++;
                }
                tok[n] = '\0';
                if (n == 0u) {
                    break;
                }
                if (!ak_from_name(tok, &k)) {
                    fprintf(stderr, "autokeys: unknown key «%s»\n", tok);
                    return 2;
                }
                ak_keys[ak_n++] = k;
            }
        }
        else if (strcmp(arg, "--auto-keys-ms") == 0 && has_next)
            ak_delay = (Uint32)strtoul(argv[++i], NULL, 10);
        else if (strcmp(arg, "--auto-keys-quit") == 0 && has_next)
            ak_quit_ms = (Uint32)strtoul(argv[++i], NULL, 10);
        else if (strcmp(arg, "--city") == 0 && has_next) city_port = atoi(argv[++i]);
        else if (strcmp(arg, "--city-dat") == 0 && has_next) city_art = argv[++i];
        else if (strcmp(arg, "--city-record") == 0 && has_next) city_record = atoi(argv[++i]);
        else if (strcmp(arg, "--city-dir") == 0 && has_next) city_dir = argv[++i];
        else if (strcmp(arg, "--walk") == 0 && has_next) walk_script = argv[++i];
        else if (strcmp(arg, "--panel") == 0 && has_next) {
            const char *v = argv[++i];

            if (strcmp(v, "on") == 0) {
                city_panel = 1;
            } else if (strcmp(v, "off") == 0) {
                city_panel = 0;
            } else {
                fprintf(stderr, "--panel on|off\n");
                return 2;
            }
        }
        else if (strcmp(arg, "--save-slot") == 0 && has_next)
            city_save_slot = atoi(argv[++i]);
        else if (strcmp(arg, "--save") == 0 && has_next) city_save = argv[++i];
        else if (strcmp(arg, "--tick") == 0 && has_next)
            city_tick_override = atoi(argv[++i]);
        else if (strcmp(arg, "--tab") == 0 && has_next) tab_open = atoi(argv[++i]);
        else if (strcmp(arg, "--citizens") == 0 && has_next) {
            const char *v = argv[++i];

            if (strcmp(v, "on") == 0) {
                city_citizens = 1;
            } else if (strcmp(v, "off") == 0) {
                city_citizens = 0;
            } else {
                fprintf(stderr, "--citizens on|off\n");
                return 2;
            }
        }
        else if (strcmp(arg, "--town-frames") == 0 && has_next)
            city_town_frames = atoi(argv[++i]);
        else if (strcmp(arg, "--rng") == 0 && has_next)
            city_rng = (uint32_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(arg, "--fleet-info") == 0) city_fleet_info = 1;
        else if (strcmp(arg, "--form") == 0 && has_next)
            city_form = atoi(argv[++i]);
        else if (strcmp(arg, "--hero-info") == 0) city_hero_info = 1;
        else if (strcmp(arg, "--crew-list") == 0) city_crew_list = 1;
        else if (strcmp(arg, "--assign-crew") == 0) {
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_assign_crew = atoi(argv[++i]);
            } else {
                city_assign_crew = -2;
            }
        }
        else if (strcmp(arg, "--scrap") == 0) {
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_scrap = atoi(argv[++i]);
            } else {
                city_scrap = -2;
            }
        }
        else if (strcmp(arg, "--transfer-cargo") == 0) {
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_transfer_cargo = atoi(argv[++i]);
            } else {
                city_transfer_cargo = -2;
            }
        }
        else if (strcmp(arg, "--change-captain") == 0) city_change_captain = 1;
        else if (strcmp(arg, "--change-duty") == 0) city_change_duty = 1;
        else if (strcmp(arg, "--transfer-crew") == 0) city_transfer_crew = 1;
        else if (strcmp(arg, "--rations") == 0) city_rations = 1;
        else if (strcmp(arg, "--rearrange") == 0) city_rearrange = 1;
        else if (strcmp(arg, "--log-goods") == 0) city_log_goods = 1;
        else if (strcmp(arg, "--wages") == 0) city_wages = 1;
        else if (strcmp(arg, "--list-geom") == 0 && has_next) {
            city_list_geom = atoi(argv[++i]);
        }
        else if (strcmp(arg, "--list-keys") == 0 && has_next) {
            /* keys for the `0x1541A` loop, comma-separated: up,down,left,right,
             * up8,down2,left4,right6,enter,esc,esc0,x */
            const char *p = argv[++i];

            city_lsel_nkeys = 0;
            while (*p != '\0' && city_lsel_nkeys < 16u) {
                char name[16];
                size_t n = 0;

                while (*p != '\0' && *p != ',' && n + 1u < sizeof name) {
                    name[n++] = *p++;
                }
                name[n] = '\0';
                if (*p == ',') {
                    p++;
                }
                if (n != 0u) {
                    city_lsel_keys[city_lsel_nkeys++] = city_lst_key_by_name(name);
                }
            }
        }
        else if (strcmp(arg, "--list-steps") == 0 && has_next) {
            city_list_steps = argv[++i];
        }
        else if (strcmp(arg, "--list-title") == 0 && has_next) {
            city_list_title = argv[++i];
        }
        else if (strcmp(arg, "--list-row") == 0 && has_next) {
            city_list_row = argv[++i];
        }
        else if (strcmp(arg, "--list-drag") == 0 && has_next) {
            city_list_drag = argv[++i];
        }
        else if (strcmp(arg, "--list-click") == 0 && has_next) {
            city_list_click = argv[++i];
        }
        else if (strcmp(arg, "--list-thumb") == 0 && has_next) {
            city_list_thumb = argv[++i];
        }
        else if (strcmp(arg, "--ui-script") == 0 && has_next) {
            city_ui_script = argv[++i];
        }
        else if (strcmp(arg, "--ui-idx") == 0 && has_next) {
            city_ui_idx = argv[++i];
        }
        else if (strcmp(arg, "--ui-dac") == 0 && has_next) {
            city_ui_dac = argv[++i];
        }
        else if (strcmp(arg, "--list-outline") == 0 && has_next) {
            city_list_outline = argv[++i];
        }
        else if (strcmp(arg, "--list-num") == 0 && has_next) {
            city_lsel_has_num = 1;
            city_lsel_num = strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(arg, "--list-num-cancel") == 0) {
            city_lsel_has_num = 1;
            city_lsel_num_cancel = 1;
        }
        else if (strcmp(arg, "--list-diag") == 0) city_lsel_diag = 1;
        else if (strcmp(arg, "--journal") == 0) {
            want_journal = 1;
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                want_journal_page = atoi(argv[++i]);
            }
        }
        else if (strcmp(arg, "--journal-pick") == 0 && has_next) {
            want_journal = 1;
            want_journal_pick = argv[++i];
        }
        else if (strcmp(arg, "--journal-diag") == 0) want_journal_diag = 1;
        else if (strcmp(arg, "--items") == 0) want_items = 1;
        else if (strcmp(arg, "--item-card") == 0 && has_next)
            city_item_num = atoi(argv[++i]);
        else if (strcmp(arg, "--item-do") == 0 && has_next)
            city_item_do = atoi(argv[++i]);
        else if (strcmp(arg, "--item-cursor") == 0 && has_next)
            city_item_cursor = atoi(argv[++i]);
        else if (strcmp(arg, "--item-diag") == 0) city_item_diag = 1;
        else if (strcmp(arg, "--chart") == 0) want_chart = 1;
        else if (strcmp(arg, "--portmap") == 0) want_portmap = 1;
        else if (strcmp(arg, "--portmap-at") == 0 && has_next) {
            const char *p = argv[++i];
            char sep = '\0';

            (void)city_arg_num(&p, &city_portmap_qx, &sep);
            (void)city_arg_num(&p, &city_portmap_qy, &sep);
        }
        else if (strcmp(arg, "--chart-mapoff") == 0 && has_next) {
            city_chart_mapoff = atoi(argv[++i]);
        }
        else if (strcmp(arg, "--chart-seen") == 0 && has_next) {
            city_chart_seen = argv[++i];
        }
        else if (strcmp(arg, "--chart-cell") == 0 && has_next) {
            city_chart_cell_arg = argv[++i];
        }
        else if (strcmp(arg, "--chart-at") == 0 && has_next) {
            city_chart_at = argv[++i];
        }
        else if (strcmp(arg, "--building") == 0 && has_next) {
            city_bld_want = atoi(argv[++i]);
        }
        else if (strcmp(arg, "--building-diag") == 0) city_bld_diag = 1;
        else if (strcmp(arg, "--building-item") == 0 && has_next)
            city_bld_item_want = atoi(argv[++i]);
        else if (strcmp(arg, "--building-run") == 0) city_bld_run = 1;
        else if (strcmp(arg, "--building-yes") == 0) city_bld_yn_auto = 1;
        else if (strcmp(arg, "--building-no") == 0) city_bld_yn_auto = 0;
        else if (strcmp(arg, "--building-choice") == 0 && has_next)
            city_bld_choice_auto = atoi(argv[++i]);
        else if (strcmp(arg, "--building-list") == 0 && has_next)
            city_bld_list_auto = atoi(argv[++i]);
        else if (strcmp(arg, "--building-amount") == 0 && has_next) {
            city_bld_amount = strtoul(argv[++i], NULL, 0);
            city_bld_amount_set = 1;
        }
        else if (strcmp(arg, "--discovery") == 0) {
            want_discovery = 1;
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_disc_rec = (unsigned)atoi(argv[++i]);
                want_discovery = 2;      /* number given — open panel */
            }
        }
        else if (strcmp(arg, "--discovery-diag") == 0) city_disc_diag = 1;
        else if (strcmp(arg, "--cargo-info") == 0) {
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_cargo_info = atoi(argv[++i]);
            } else {
                city_cargo_info = -2;
            }
        }
        else if (strcmp(arg, "--mate-info") == 0) {
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_mate_info = atoi(argv[++i]);
            } else {
                city_mate_info = -2;
            }
        }
        else if (strcmp(arg, "--ship-info") == 0) {
            /* number is optional: without it, the first occupied slot is used */
            if (has_next && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                city_ship_info = atoi(argv[++i]);
            } else {
                city_ship_info = -2;
            }
        }
        else if (strcmp(arg, "--save-write") == 0 && has_next)
            city_save_write = atoi(argv[++i]);
        else if (strcmp(arg, "--save-out") == 0 && has_next)
            city_save_out = argv[++i];
        else if (strcmp(arg, "--stand") == 0 && has_next) {
            const char *v = argv[++i];
            const char *comma = strchr(v, ',');

            if (comma != NULL) {
                stand_x = atoi(v);
                stand_y = atoi(comma + 1);
            }
        }
        else if (strcmp(arg, "--select-art") == 0 && has_next) select_art = argv[++i];
        else if (strcmp(arg, "--kao") == 0 && has_next) select_kao = argv[++i];
        else if (strcmp(arg, "--select-dump") == 0 && has_next)
            select_dump = argv[++i];
        else if (strcmp(arg, "--title-wait") == 0 && has_next)
            title_wait_ms = atoi(argv[++i]);
        else if (strcmp(arg, "--startup") == 0) {
            /* Entire game startup in one line: intro (scenes 0..11) -> title
               with key wait -> start menu. Art and data come from the game. */
            want_menu = 1;
            if (splash_path == NULL) {
                splash_path = "uw2_orig/OPGRAPH.LZW";
            }
        }
        else {
            fprintf(stderr,
                    "uw2_port [--dat F --index N | --frame F.bmp] [--text F --text-width W "
                    "--text-kind K --record N] [--dump out.bmp] [--frames N] [--scale K] "
                    "[--no-window]\n");
            return 2;
        }
    }

    /* `--list-geom T[,N]`: geometry of the COMMON LIST `0x15544(type, count)` —
     * print only (table `DS:0x122C` is compared with the image in the gate).
     * Argument is type (0..19); `N` is optional (default 1). */
    if (city_list_geom >= 0) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_lst_geom g;

        memset(&exe, 0, sizeof exe);
        if (uw2_read_file(exe_path, &exe, &lerr) && exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        for (unsigned t = 0; t < UW2_LST_TYPES; t++) {
            int box[UW2_LST_WINDOW_MAX][4];
            unsigned n;

            if (!uw2_lst_geom_get(t, 2u, image, image_size, &g)) {
                continue;
            }
            n = uw2_lst_hitboxes(&g, box);
            printf("list geom: %u|%u|%u|%u|%u|%u|%u|%d|%d|%d|%d|%u|%u|%d|%d|%u|"
                   "%d|%d|%d|%d\n",
                   g.type, g.col, g.y, g.width_cols, g.max_rows, g.rows,
                   g.first_row, g.field_col, g.field_y, g.field_w, g.field_h,
                   g.text_col, g.text_right, (g.redraw != 0) ? 1 : 0,
                   (g.map_result != 0) ? 1 : 0, n,
                   (n > 0u) ? box[0][0] : -1, (n > 0u) ? box[0][1] : -1,
                   (n > 0u) ? box[0][2] : -1, (n > 0u) ? box[0][3] : -1);
        }
        fflush(stdout);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-steps T,N,key,…`: steps of the `0x1541A` key loop for a list
     * of type T with N records. The count comes from the argument (not the slot):
     * list `0x15544(type, count)` is parameterized, so both scrolling and paging
     * are tested at any record count. */
    if (city_list_steps != NULL) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_lst_geom g;
        uw2_lst_sel sel;
        const char *p = city_list_steps;
        unsigned type = 0;
        unsigned count = 0;
        unsigned step_no = 0;

        memset(&exe, 0, sizeof exe);
        if (uw2_read_file(exe_path, &exe, &lerr) && exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        type = (unsigned)strtoul(p, (char **)&p, 0);
        if (*p == ',') {
            p++;
        }
        count = (unsigned)strtoul(p, (char **)&p, 0);
        if (*p == ',') {
            p++;
        }
        sel.cursor = 0u;
        sel.scroll = 0u;
        if (uw2_lst_geom_get(type, count, image, image_size, &g)) {
            printf("list steps: type=%u count=%u rows=%u max_scroll=%u "
                   "field=%d,%d,%d,%d\n", type, count, g.rows,
                   (count > g.max_rows) ? (count - g.max_rows) : 0u,
                   g.field_col, g.field_y, g.field_w, g.field_h);
            while (*p != '\0') {
                char name[16];
                size_t n = 0;
                unsigned key;
                unsigned cb;
                unsigned sb;
                unsigned idx = 0;
                unsigned step;

                while (*p != '\0' && *p != ',' && n + 1u < sizeof name) {
                    name[n++] = *p++;
                }
                name[n] = '\0';
                if (*p == ',') {
                    p++;
                }
                if (n == 0u) {
                    break;
                }
                key = city_lst_key_by_name(name);
                cb = sel.cursor;
                sb = sel.scroll;
                step = uw2_lst_step(key, &g, count, &sel, &idx);
                printf("list step: %u|key=0x%X|cursor=%u|scroll=%u|step=%u|"
                       "cursor_after=%u|scroll_after=%u|index=%u\n",
                       step_no, key, cb, sb, step, sel.cursor, sel.scroll, idx);
                step_no++;
            }
        }
        fflush(stdout);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-drag "T,N,mx,my[;mx,my…]"`: dragging the window by its title
     * (`0x14EC3` = file `0x1A4C3`) — a port model without a window and mouse. The first
     * point of a group is "pressed", the rest are motion (the last = release);
     * groups separated by `;` run in sequence over the LIVE type table, so the second
     * starts from the already shifted record `DS:0x122C`. */
    if (city_list_drag != NULL) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_lst_live live;
        uw2_lst_geom g;
        const char *p = city_list_drag;
        char sep = '\0';
        unsigned type = 0;
        unsigned count = 0;
        unsigned gesture = 0;
        int v = 0;
        int mx = 0;
        int my = 0;

        memset(&exe, 0, sizeof exe);
        if (uw2_read_file(exe_path, &exe, &lerr) &&
            exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        uw2_lst_live_init(&live, image, image_size);
        if (city_arg_num(&p, &v, &sep)) {
            type = (unsigned)v;
        }
        if (city_arg_num(&p, &v, &sep)) {
            count = (unsigned)v;
        }
        if (!uw2_lst_live_geom(&live, type, count, &g)) {
            printf("list drag: type %u does not exist\n", type);
        } else {
            printf("list drag: type=%u count=%u v0=%u v1=%u rows=%u\n", g.type,
                   count, g.v0, g.v1, g.rows);
            while (city_arg_num(&p, &mx, &sep)) {
                int px[32];
                int py[32];
                int npt = 1;

                if (!city_arg_num(&p, &my, &sep)) {
                    break;
                }
                px[0] = mx;
                py[0] = my;
                while (sep == ',' && npt < 32) {
                    if (!city_arg_num(&p, &mx, &sep) ||
                        !city_arg_num(&p, &my, &sep)) {
                        break;
                    }
                    px[npt] = mx;
                    py[npt] = my;
                    npt++;
                }
                (void)uw2_lst_live_geom(&live, type, count, &g);
                {
                    const int hit = uw2_lst_drag_hit(&g, px[0], py[0]);

                    printf("list drag hit: gesture=%u mx=%d my=%d hit=%d\n",
                           gesture, px[0], py[0], hit);
                    if (hit != 0) {
                        uw2_lst_drag d;
                        int col = (int)g.v0;
                        int oy = (int)g.v1;
                        int dcol = 0;
                        int dy = 0;
                        int r[4];

                        uw2_lst_drag_begin(&g, px[0], py[0], &d);
                        printf("list drag grab: gesture=%u dcol=%d dy=%d\n",
                               gesture, d.dcol, d.dy);
                        for (int k = 0; k < npt; k++) {
                            int nc = col;
                            int ny = oy;

                            uw2_lst_drag_move(&g, &d, px[k], py[k], &nc, &ny);
                            printf("list drag move: %u|%d|%d|%d|%d|%d\n",
                                   (unsigned)k, px[k], py[k], nc, ny,
                                   (nc != col || ny != oy) ? 1 : 0);
                            col = nc;
                            oy = ny;
                        }
                        uw2_lst_drag_rect(&g, col, oy, r);
                        printf("list drag outline: gesture=%u x1=%d|y1=%d|"
                               "x2=%d|y2=%d\n", gesture, r[0], r[1], r[2],
                               r[3]);
                        {
                            const int moved = uw2_lst_drag_commit(&g, col, oy,
                                                                  &dcol, &dy);

                            if (moved != 0) {
                                (void)uw2_lst_live_move(&live, type,
                                                        (unsigned)col,
                                                        (unsigned)oy);
                            }
                            printf("list drag commit: gesture=%u dcol=%d|dy=%d|"
                                   "moved=%d|v0=%u|v1=%u\n", gesture, dcol, dy,
                                   moved, (unsigned)col, (unsigned)oy);
                        }
                        (void)uw2_lst_live_geom(&live, type, count, &g);
                        printf("list drag geom: gesture=%u col=%u|y=%u|x1=%d|"
                               "sbx=%d\n", gesture, g.v0, g.v1, g.col * 8,
                               (int)(g.v0 + g.width_cols + UW2_LST_C2_ADD) * 8);
                    }
                }
                gesture++;
                if (sep != ';') {
                    break;
                }
            }
        }
        fflush(stdout);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-click "T,N,mx,my[;mx,my…]"`: LMB click in the list window
     * (`0x150C4`): Esc outside window, Enter on the body, scroll on the bar, grab
     * the thumb; `sel->scroll` is the scroll state between clicks. */
    if (city_list_click != NULL) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_lst_live live;
        uw2_lst_geom g;
        uw2_lst_sel sel;
        const char *p = city_list_click;
        char sep = '\0';
        unsigned type = 0;
        unsigned count = 0;
        unsigned index = 0;
        int v = 0;

        memset(&exe, 0, sizeof exe);
        if (uw2_read_file(exe_path, &exe, &lerr) &&
            exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        uw2_lst_live_init(&live, image, image_size);
        if (city_arg_num(&p, &v, &sep)) {
            type = (unsigned)v;
        }
        if (city_arg_num(&p, &v, &sep)) {
            count = (unsigned)v;
        }
        sel.cursor = 0u;
        sel.scroll = 0u;
        if (uw2_lst_live_geom(&live, type, count, &g)) {
            int mx = 0;
            int my = 0;

            printf("list click: type=%u count=%u rows=%u sbx=%d track_y=%d\n",
                   g.type, count, g.rows,
                   (int)(g.v0 + g.width_cols + UW2_LST_C2_ADD) * 8,
                   (int)g.v1 + (int)UW2_LST_SCROLL_Y_ADD);
            while (city_arg_num(&p, &mx, &sep) &&
                   city_arg_num(&p, &my, &sep)) {
                unsigned step = UW2_LST_STEP_NONE;
                int grab = -1;
                const unsigned key = uw2_lst_click(&g, count, mx, my, &sel,
                                                   &step, &grab);

                printf("list click step: %u|mx=%d|my=%d|key=0x%X|step=%u|"
                       "scroll=%u|grab=%d\n", index, mx, my, key, step,
                       sel.scroll, grab);
                index++;
            }
        }
        fflush(stdout);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-thumb "T,N,v4,grab,my[,my…]"`: thumb dragging
     * (`0x151B9`..`0x1523C`) — scrolling by mouse and grab gap. */
    if (city_list_thumb != NULL) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_lst_live live;
        uw2_lst_geom g;
        const char *p = city_list_thumb;
        char sep = '\0';
        unsigned type = 0;
        unsigned count = 0;
        unsigned scroll = 0;
        int grab = 0;
        unsigned index = 0;
        int v = 0;
        int my = 0;

        memset(&exe, 0, sizeof exe);
        if (uw2_read_file(exe_path, &exe, &lerr) &&
            exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        uw2_lst_live_init(&live, image, image_size);
        if (city_arg_num(&p, &v, &sep)) {
            type = (unsigned)v;
        }
        if (city_arg_num(&p, &v, &sep)) {
            count = (unsigned)v;
        }
        if (city_arg_num(&p, &v, &sep)) {
            scroll = (unsigned)v;
        }
        if (city_arg_num(&p, &v, &sep)) {
            grab = v;
        }
        if (uw2_lst_live_geom(&live, type, count, &g)) {
            printf("list thumb: type=%u count=%u v4=%u grab=%d\n", g.type,
                   count, scroll, grab);
            while (city_arg_num(&p, &my, &sep)) {
                const unsigned before = scroll;
                const int moved = uw2_lst_thumb_move(&g, count, grab, my,
                                                     &scroll);

                printf("list thumb step: %u|my=%d|v4=%u|v4_after=%u|moved=%d\n",
                       index, my, before, scroll, moved);
                index++;
            }
        }
        fflush(stdout);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-title T[,T…|all]`: list window title — `MENU.DAT` 47, item
     * with the TYPE number (`0x14E44`..`0x14E6D`), column and y. Prints
     * `list title: type|column|y|text`. */
    if (city_list_title != NULL) {
        uw2_buf exe;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_text_bank menu;
        const char *p = city_list_title;

        memset(&exe, 0, sizeof exe);
        memset(&menu, 0, sizeof menu);
        if (uw2_read_file(exe_path, &exe, &lerr) && exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        if (!ng_load_text_bank(exe_path, "MENU.DAT", UW2_TEXT_MENU, &menu,
                               &lerr)) {
            fprintf(stderr, "list: MENU.DAT: %s\n", lerr.text);
        }
        while (*p != '\0') {
            char tok[16];
            size_t n = 0;
            unsigned t0;
            unsigned t1;

            while (*p != '\0' && *p != ',' && n + 1u < sizeof tok) {
                tok[n++] = *p++;
            }
            tok[n] = '\0';
            if (*p == ',') {
                p++;
            }
            if (n == 0u) {
                break;
            }
            if (strcmp(tok, "all") == 0) {
                t0 = 0u;
                t1 = UW2_LST_TYPES - 1u;
            } else {
                t0 = (unsigned)strtoul(tok, NULL, 0);
                t1 = t0;
            }
            for (unsigned t = t0; t <= t1 && t < UW2_LST_TYPES; t++) {
                uw2_lst_geom g;
                char title[64];
                const char *tt;

                if (!uw2_lst_geom_get(t, 2u, image, image_size, &g)) {
                    continue;
                }
                tt = uw2_lst_title(&menu, t, title, sizeof title);
                printf("list title: %u|%d|%d|%s\n", t,
                       (tt != NULL) ? uw2_lst_title_col(&g, tt) : -1,
                       (int)g.v1 + (int)UW2_LST_TITLE_Y_ADD,
                       (tt != NULL) ? tt : "-");
            }
        }
        fflush(stdout);
        uw2_text_free(&menu);
        uw2_buf_free(&exe);
        return 0;
    }

    /* `--list-row T,R[;R…]`: list row of type T for record R — text (with
     * color codes, as the renderer prints them) and width `ax`. Prints
     * `list row: type|record|width|text`. Slot — `--save-slot N` (by
     * default 2), file — `--save F` (by default `KOUKAI2.DAT`). */
    if (city_list_row != NULL) {
        uw2_buf exe;
        uw2_buf colony;
        uw2_err lerr = {{0}};
        const uint8_t *image = NULL;
        size_t image_size = 0;
        uw2_save save;
        uw2_text_bank msgbank;
        const char *p = city_list_row;
        char tok[16];
        size_t n = 0;
        unsigned type = 0;
        const unsigned slot = (city_save_slot >= 0) ? (unsigned)city_save_slot
                                                    : 2u;
        char spath[512];
        int have_save = 0;

        memset(&exe, 0, sizeof exe);
        memset(&colony, 0, sizeof colony);
        memset(&save, 0, sizeof save);
        memset(&msgbank, 0, sizeof msgbank);
        if (uw2_read_file(exe_path, &exe, &lerr) && exe.size > UW2_IMAGE_OFFSET) {
            image = exe.data + UW2_IMAGE_OFFSET;
            image_size = exe.size - UW2_IMAGE_OFFSET;
        }
        if (city_save != NULL) {
            (void)snprintf(spath, sizeof spath, "%s", city_save);
        } else {
            (void)snprintf(spath, sizeof spath, "%s/KOUKAI2.DAT", city_dir);
        }
        have_save = uw2_save_open(spath, &save, &lerr);
        (void)ng_load_text_bank(exe_path, "MESSAGE.DAT", UW2_TEXT_MESSAGE,
                                &msgbank, &lerr);
        (void)city_list_colony_load(city_dir, &colony);
        while (*p != '\0' && *p != ',' && n + 1u < sizeof tok) {
            tok[n++] = *p++;
        }
        tok[n] = '\0';
        if (*p == ',') {
            p++;
        }
        type = (unsigned)strtoul(tok, NULL, 0);
        while (*p != '\0') {
            char rtok[16];
            size_t rn = 0;
            unsigned rec;
            uw2_lst_row row;

            while (*p != '\0' && *p != ';' && rn + 1u < sizeof rtok) {
                rtok[rn++] = *p++;
            }
            rtok[rn] = '\0';
            if (*p == ';') {
                p++;
            }
            if (rn == 0u) {
                break;
            }
            rec = (unsigned)strtoul(rtok, NULL, 0);
            memset(&row, 0, sizeof row);
            if (have_save &&
                uw2_lst_row_get(type, rec, &save, slot, 0u, image, image_size,
                                NULL, colony.data, colony.size, &msgbank,
                                &row)) {
                printf("list row: %u|%u|%u|%s\n", type, rec, row.len,
                       row.text);
            } else {
                printf("list row: %u|%u|none|\n", type, rec);
            }
        }
        fflush(stdout);
        uw2_save_free(&save);
        uw2_text_free(&msgbank);
        uw2_buf_free(&colony);
        uw2_buf_free(&exe);
        return 0;
    }

    /* Port screen: `--city N` — enter the city as in 0x8B01. */
    if (city_port >= 0) {
        if (city_port > 129) {
            fprintf(stderr, "port: %d, but there are 130 ports\n", city_port);
            return 2;
        }
        return run_city(city_dir, (unsigned)city_port, exe_path, city_art, city_record,
                        palette_index, scale, want_window, dump_path, walk_script,
                        city_panel, city_save_slot, city_save, city_tick_override,
                        stand_x, stand_y, tab_open, city_citizens, city_town_frames,
                        city_rng, city_save_write, city_save_out, city_fleet_info,
                        city_ship_info, city_form, city_mate_info,
                        city_hero_info, city_crew_list, city_assign_crew,
                        city_scrap, city_transfer_cargo, city_change_captain,
                        city_change_duty, city_transfer_crew, city_rations,
                        city_rearrange, city_cargo_info, city_log_goods,
                        city_wages, want_journal, want_journal_page,
                        want_journal_pick, want_journal_diag, want_discovery,
                        want_items, want_chart, want_portmap);
    }

    /* "New Game" without the menu (for scripts and gates) — the SAME chain that
     * the menu item performs (`0x16A9C`): hero selection (`0x160A5`) -> confirmation frame
     * (`0x15DD0`) -> question (`0x15D79`) -> name entry (`0x15FF4`) -> repeated
     * question -> `0x16496` (party initialization) -> slot `KOUKAI2.DAT` ->
     * `0x8B01` (enter the city). `--new-game-only` still shows only the
     * frame (report without a party), `--new-game-dump-dir DIR` saves frames of each
     * step (gate `tools/newgamepathcheck.py`). */
    if (new_game_hero >= 0) {
        if (new_game_hero >= (int)UW2_SELECT_HEROES) {
            fprintf(stderr, "new game: hero %d, but there are only %u\n", new_game_hero,
                    (unsigned)UW2_SELECT_HEROES);
            return 2;
        }
        if (want_new_game_report) {
            return new_game_report(new_game_hero, exe_path,
                                   dump_path != NULL ? dump_path : NULL);
        }
        if (new_game_dump_dir != NULL) {
            return new_game_path(exe_path, new_game_hero, new_game_save_src,
                                 new_game_save_out, new_game_rng, new_game_dump_dir,
                                 new_game_name, new_game_surname);
        }
        if (want_window) {
            int chosen;
            uw2_ng_hero confirmed;

            memset(&confirmed, 0, sizeof confirmed);
            auto_keys_arm();
            chosen = hero_confirm_dialog(new_game_hero, exe_path, scale, 1, &confirmed);
            if (chosen != 1) {
                printf("new game: hero frame not confirmed (%d) — party does not "
                       "start\n", chosen);
                return 0;
            }
            print_hero_description(exe_path, new_game_hero);
            return new_party_start(exe_path, new_game_hero, new_game_save_src,
                                   new_game_save_out, new_game_rng, scale, want_window,
                                   dump_path, confirmed.name, confirmed.surname);
        }
        return new_party_start(exe_path, new_game_hero, new_game_save_src,
                               new_game_save_out, new_game_rng, scale, want_window,
                               dump_path, NULL, NULL);
    }

    /* Character selection screen ("New Game"): GRAPH2 background record 1, KAO 0..5 portraits,
     * palette DS:0xA680 — all from the game (notes/findings/start-menu.md §6.2). */
    if (want_select) {
        return run_select(select_art, (int)UW2_SELECT_BG_RECORD, exe_path, select_kao,
                          select_hero, scale, want_window,
                          select_dump != NULL ? select_dump : dump_path);
    }

    if (play_path != NULL) {
        if (play_route != NULL && strcmp(play_route, "all") == 0) {
            return run_play_scan(play_path, play_mes);
        }
        return run_play(play_path, play_mes, exe_path, panel_dat, play_route, scale,
                        want_window, dump_path);
    }

    /* With no arguments the port launches the whole game: intro (scenes 0..11),
     * title with key wait, and start menu — like KOEI.COM -> OPEN.EXE ->
     * MAIN.EXE. Individual modes are enabled by flags (--dat/--splash/--menu/...). */
    if (argc == 1) {
        want_menu = 1;
        splash_path = "uw2_orig/OPGRAPH.LZW";
    }

    if (splash_path != NULL) {
        const int rc_splash = play_splash(splash_path, splash_pal, exe_path,
                                         splash_hold, splash_pace, scale,
                                         title_wait_ms);
        if (!want_menu) {
            return rc_splash;
        }
    }
    if (want_menu) {
        /* Menu background is BLACK: the 640x400 screen `GRAPH2.DAT` record 1 is the
         * HERO SELECTION screen (drawn by `f_160A5`), while the menu `GRAPH2` opens
         * only to take record 0 (YES/NO frame for Load/Quit). The list itself
         * the game draws IN A FRAME via procedure `0x721A` = `f_0707B` (tiles
         * `DATA1.LZW` record 14) using record `(0x21, 0x30, 0x0D, 0x70)`.
         * `--dat/--index` (or `--menu-art graph2`) still allow
         * supplying frame art for experiments; by default there is no background. */
        const char *dat = dat_path;
        int frame = menu_frame;
        if (dat == NULL && strcmp(menu_art, "none") != 0) {
            const int graph2 = (strcmp(menu_art, "graph") != 0);
            dat = graph2 ? "uw2_orig/GRAPH2.DAT" : "uw2_orig/GRAPH.DAT";
            if (!menu_frame_given) {
                frame = graph2 ? 1 : 25;
            }
        }
        {
            int chosen_hero = -1;
            uw2_ng_hero chosen_rec;

            memset(&chosen_rec, 0, sizeof chosen_rec);
            auto_keys_arm();
            const int rc_menu = run_menu(dat, frame, exe_path, scale, want_window,
                                         menu_dump, palette_index, &chosen_hero,
                                         panel_dat, NULL, &chosen_rec);

            if (rc_menu != 0 || chosen_hero < 0) {
                return rc_menu;
            }
            /* "New Game" confirmed (hero selected, name entered):
             * `0x16496` -> slot -> `0x8B01` (enter the city). The hero scenario
             * (`SNR(h+1)`) in the original is launched not here but by the game plot
             * (`--play` still plays it separately). We take the name from the
             * confirmed record: `0x30EFF` writes it into the hero record. */
            return new_party_start(exe_path, chosen_hero, new_game_save_src,
                                   new_game_save_out, new_game_rng, scale,
                                   want_window, dump_path,
                                   (new_game_name != NULL) ? new_game_name
                                                           : chosen_rec.name,
                                   (new_game_surname != NULL) ? new_game_surname
                                                              : chosen_rec.surname);
        }
    }

    uw2_err err = {{0}};
    frame_rgb frame = {0, 0, NULL};

    /* Sea palette from the same image: frame indices -> actual colors. */
    uint8_t pal_rgb[UW2_PALETTE_COLORS][3];
    const uint8_t (*pal_ptr)[3] = NULL;
    if (use_gray) {
        uw2_palette_gray(pal_rgb);
        pal_ptr = pal_rgb;
        printf("palette: grayscale (index verification mode)\n");
    } else if (load_game_palette(exe_path, palette_index, pal_rgb, &err)) {
        pal_ptr = pal_rgb;
        printf("palette: %s (n=%d) from %s, image %#zx (DS:%04X)\n",
               uw2_palette_name(palette_index), palette_index, exe_path,
               (size_t)UW2_PALETTE_IMAGE, UW2_PALETTE_DS);
    } else {
        uw2_palette_gray(pal_rgb);
        pal_ptr = pal_rgb;
        printf("palette: NOT loaded (%s), grayscale\n", err.text);
    }

    if (dat_path) {
        if (!load_dat_frame(dat_path, dat_index, pal_ptr, &frame, &err)) {
            fprintf(stderr, "frame: %s\n", err.text);
            return 1;
        }
        printf("frame: %s[%d], %dx%d (own decoder, no intermediate BMP)\n",
               dat_path, dat_index, frame.width, frame.height);
    } else if (frame_path) {
        if (!load_bmp(frame_path, &frame, &err)) {
            fprintf(stderr, "frame: %s\n", err.text);
            return 1;
        }
        printf("frame: %s, %dx%d\n", frame_path, frame.width, frame.height);
    } else {
        frame.width = 640;
        frame.height = 400;
        frame.rgb = (uint8_t *)malloc((size_t)frame.width * (size_t)frame.height * 3);
        if (!frame.rgb) return 1;
        for (int y = 0; y < frame.height; ++y) {
            for (int x = 0; x < frame.width; ++x) {
                uint8_t *px = frame.rgb + ((size_t)y * (size_t)frame.width + (size_t)x) * 3;
                const int on = ((x / 32) + (y / 32)) % 2 == 0;
                px[0] = on ? 0x20 : 0x00;
                px[1] = on ? 0x40 : 0x00;
                px[2] = on ? 0x80 : 0x00;
            }
        }
        printf("frame: test checkerboard 640x400\n");
    }

    uw2_text_bank bank;
    memset(&bank, 0, sizeof bank);
    int have_text = 0;
    if (text_path) {
        if (text_width == 0) text_width = 2;
        uw2_buf tdata = {0};
        if (!uw2_read_file(text_path, &tdata, &err)) {
            fprintf(stderr, "text: %s\n", err.text);
            frame_rgb_free(&frame);
            return 1;
        }
        have_text = uw2_text_read(tdata.data, tdata.size, text_width, text_kind, &bank, &err);
        uw2_buf_free(&tdata);
        if (!have_text) {
            fprintf(stderr, "text: %s: %s\n", text_path, err.text);
            frame_rgb_free(&frame);
            return 1;
        }
        printf("text: %s (%s, width %d), %zu records, showing record %d\n",
               text_path, uw2_text_kind_name(text_kind), text_width, bank.rec_count,
               text_record);
    }

    /* Game font from MAIN.EXE: dialogue lines are drawn with it. */
    uw2_font font;
    memset(&font, 0, sizeof font);
    const int have_font = load_game_font(exe_path, font_offset, &font, &err);
    if (have_font) {
        printf("font: %s, image %#zx (DS:%04X), glyph %dx%d, %d codes\n", exe_path,
               font.source_offset, (unsigned)(font.source_offset - UW2_DS_OFFSET),
               UW2_FONT_W, UW2_FONT_H, UW2_FONT_CODES);
    } else {
        printf("font: NOT loaded (%s)\n", err.text);
    }

    if (keytest) {
        /* Input check through the ported kbd layer: AX list, comma-separated.
           Prints the same lines as the original probe (tools/kbdcheck.py):
           in=XXXX r=XXXX d=XX */
        uw2_plat_init();
        const char *p = keytest;
        while (*p) {
            while (*p == ',' || *p == ' ') ++p;
            if (!*p) break;
            const uint16_t ax = (uint16_t)strtoul(p, (char **)&p, 16);
            uw2_plat_push_bios(ax);
            const uint16_t r = uw2_kbd_read_key();
            uw2_plat_push_bios(ax);
            const unsigned char d = uw2_kbd_dispatch_scancode();
            printf("in=%04X r=%04X d=%02X\n", ax, r, d);
        }
        uw2_text_free(&bank);
        frame_rgb_free(&frame);
        return 0;
    }

    if (print_text && have_text && bank.rec_count) {
        const size_t rec_index = (text_record >= 0 && (size_t)text_record < bank.rec_count)
                                     ? (size_t)text_record : 0;
        const uw2_text_record *rec = &bank.recs[rec_index];
        for (uint32_t k = 0; k < rec->count; ++k) {
            const char *raw = uw2_text_at(&bank, rec_index, k);
            const uint32_t raw_len = bank.strs[rec->first + k].len;
            char expanded[512];
            expand_text(raw, raw_len, expanded, sizeof expanded);
            printf("text[%zu.%u]: %s\n", rec_index, k, expanded);
        }
    }

    if (dump_path) {
        if (have_font && have_text && frame.rgb) {
            draw_bank_record(&font, &frame, &bank, (size_t)text_record, pal_ptr, 8, 8);
        }
        if (!write_bmp24(dump_path, &frame, &err)) {
            fprintf(stderr, "dump: %s\n", err.text);
            uw2_text_free(&bank);
            frame_rgb_free(&frame);
            return 1;
        }
        printf("frame dump: %s (%dx%d)\n", dump_path, frame.width, frame.height);
    }

    if (!want_window) {
        uw2_text_free(&bank);
        frame_rgb_free(&frame);
        return 0;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        uw2_text_free(&bank);
        frame_rgb_free(&frame);
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Uncharted Waters: New Horizons - port (skeleton)",
                                          frame.width * scale, frame.height * scale,
                                          SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    SDL_Texture *texture = renderer
                               ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                                   SDL_TEXTUREACCESS_STATIC, frame.width,
                                                   frame.height)
                               : NULL;
    if (!window || !renderer || !texture) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (texture) SDL_DestroyTexture(texture);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
        uw2_text_free(&bank);
        frame_rgb_free(&frame);
        return 1;
    }
    SDL_UpdateTexture(texture, NULL, frame.rgb, frame.width * 3);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    printf("window: %dx%d (scale %d), video driver %s\n", frame.width * scale,
           frame.height * scale, scale, SDL_GetCurrentVideoDriver());

    /* Record change: restore the frame without text and draw the dialogue line in the game font.
       A copy of the clean frame is needed because text is drawn over the pixels. */
    uint8_t *base_rgb = NULL;
    if (have_font && frame.rgb) {
        const size_t bytes = (size_t)frame.width * (size_t)frame.height * 3;
        base_rgb = (uint8_t *)malloc(bytes);
        if (base_rgb) memcpy(base_rgb, frame.rgb, bytes);
    }

    #define UW2_SET_RECORD(idx)                                                        \
        do {                                                                           \
            size_t want = (size_t)(idx);                                               \
            if (have_text && bank.rec_count) {                                         \
                if (want >= bank.rec_count) want = bank.rec_count - 1;                 \
                record_cursor = (int)want;                                             \
            }                                                                          \
            if (have_font && base_rgb) {                                               \
                const size_t bytes = (size_t)frame.width * (size_t)frame.height * 3;   \
                memcpy(frame.rgb, base_rgb, bytes);                                    \
                if (have_text)                                                         \
                    draw_bank_record(&font, &frame, &bank, (size_t)record_cursor,      \
                                     pal_ptr, 8, 8);                                  \
                SDL_UpdateTexture(texture, NULL, frame.rgb, frame.width * 3);          \
            }                                                                          \
        } while (0)

    if (have_text) UW2_SET_RECORD(text_record);

    /* Platform layer: keys go into the BIOS-encoding queue, from where
       the ported kbd layer reads them (port/uw2_kbd.c, verified against the original 511/511). */
    uw2_plat_init();

    int running = 1;
    int shown = 0;
    uint16_t last_ax = 0;
    unsigned char last_code = 0;
    int have_last = 0;
    char status[64];
    snprintf(status, sizeof status, "keys: %d", 0);
    int keys_seen = 0;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) running = 0;
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) running = 0;
                /* record paging - on F5/F6: they are not part of the game table
                   (dispatch will return 0xFF), so they do not interfere with game input */
                else if (have_text && event.key.key == SDLK_F5) {
                    UW2_SET_RECORD(record_cursor + 1);
                } else if (have_text && event.key.key == SDLK_F6) {
                    UW2_SET_RECORD(record_cursor > 0 ? record_cursor - 1 : 0);
                } else {
                    uw2_plat_push_sdl((int)event.key.scancode, (int)event.key.key);
                }
            }
        }
        /* We take keys through the ported layer: this way port input goes exactly
           through the code that was verified against the original. */
        while (uw2_kbd_key_available()) {
            last_ax = uw2_kbd_read_key();
            uw2_plat_push_bios(last_ax);
            last_code = uw2_kbd_dispatch_scancode();
            have_last = 1;
            ++keys_seen;
            printf("key: AX=%04X game code=%02X\n", last_ax, last_code);
        }
        uw2_plat_tick_advance(0.016);
        snprintf(status, sizeof status, "tick %d, keys %d", uw2_plat_tick_count(), keys_seen);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, NULL, NULL);
        SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        SDL_RenderDebugText(renderer, (float)(12 * scale),
                            (float)((frame.height - 20) * scale), status);
        if (have_last) {
            char line[64];
            snprintf(line, sizeof line, "AX=%04X code=%02X", last_ax, last_code);
            SDL_RenderDebugText(renderer, (float)(12 * scale),
                                (float)((frame.height - 32) * scale), line);
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderPresent(renderer);
        ++shown;
        if (frames_to_show > 0 && shown >= frames_to_show) running = 0;
        SDL_Delay(16);
    }

    printf("frames shown: %d\n", shown);
    free(base_rgb);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    uw2_text_free(&bank);
    frame_rgb_free(&frame);
    return 0;
}
