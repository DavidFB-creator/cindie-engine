/**
 * @file letters.c
 * @brief Text. Each letter is drawn once, at the size that it is needed, in a texture; from then on it is only copied.
 */
#include "graphics/gfx.h"
#include "graphics/inside.h"
#include "platform/asset.h"
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#undef STB_TRUETYPE_IMPLEMENTATION // borrowed.h only wants its names

#include "graphics/borrowed.h"
#include "graphics/order.h"
#include "graphics/writing.h"

static SDL_GPUTransferBuffer *atlas_upload; ///< the way to the graphics card
static stbtt_fontinfo fonts[2]; ///< the typefaces, in the order of Font
static Uint8 *font_data[2]; ///< their files, which have to stay in memory
static float capital_height[2]; ///< how tall an H is in each one, in its own units
static float em_ratio[2]; ///< for each typeface, from one measure to the other
static Uint8 *atlas; ///< the letters, one byte for each pixel, before they are sent
static int free_x; ///< where the next letter goes in the texture
static int free_y; ///< the same, downwards
static int row_height; ///< the tallest letter of the row that is being filled
static int dirty_top = ATLAS_H; ///< first row that has changed since the texture was sent
static int dirty_bottom = 0; ///< the one after the last that has changed

/** @brief A letter already drawn in the texture. */
typedef struct {
    Uint64 key; ///< which drawing, of which typeface, and at which size
    short x; ///< where it is in the texture
    short y; ///< the same, downwards
    short w; ///< its width there
    short h; ///< its height
    short offset_x; ///< how far to the right of the cursor it starts
    short offset_y; ///< and how far from the line
    float advance; ///< how far the cursor moves
    bool used; ///< this entry of the table is taken
} Glyph;

static Glyph glyphs[4096]; ///< a table: each letter is found by its key
static int glyph_count; ///< how many of them are taken
/** There is hardly any room left: it is emptied before the next picture, and not halfway through one. */
static bool atlas_full;
static float glyph_scale; ///< the pixels_per_unit that they were drawn with: with another one, they are drawn again

/** @brief Empties the texture of letters, for example when the window size changes. */
static void atlas_reset(void) {
    memset(glyphs, 0, sizeof glyphs);
    glyph_count = 0;
    atlas_full = false;
    memset(atlas, 0, ATLAS_W * ATLAS_H);
    for (int y = 0; y < 4; y++) {
        memset(atlas + y * ATLAS_W, 255, 4);
    }
    free_x = 8;
    free_y = 0;
    row_height = 8;
    dirty_top = 0;
    dirty_bottom = ATLAS_H;
}

/**
 * @brief Reads the next letter of a text.
 * @param s text, which moves forward
 * @return the letter
 */
static Uint32 utf8(const char **s) {
    return SDL_StepUTF8(s, NULL);
}

/** @brief How much thicker a borrowed one is made, in pixels: they are never bold. */
static int borrowed_bold(int typeface, Font font, int pixels) {
    return typeface > 1 && font == FONT_BOLD ? SDL_max((pixels + 11) / 22, 1) : 0;
}

/** @brief Does the main typeface have this letter? */
bool text_has_letter(Uint32 letter) {
    bool later;
    return stbtt_FindGlyphIndex(&fonts[0], (int)letter) || borrowed_which(letter, &later) >= 0;
}

/**
 * @brief Finds a drawing of a typeface in the texture, and puts it there if it is missing.
 * @param typeface which one: see Written
 * @param font that of the game with which it goes
 * @param pixels size in pixels
 * @param drawing its number inside the typeface
 * @return where it is
 */
static const Glyph *drawing_at(int typeface, Font font, int pixels, int drawing) {
    Uint64 key = ((Uint64)typeface << 48) | ((Uint64)font << 40) | ((Uint64)pixels << 20) | (Uint64)drawing;
    Uint32 slot = (Uint32)((key * 0x9E3779B97F4A7C15u) >> 52);
    while (glyphs[slot].used && glyphs[slot].key != key) {
        slot = (slot + 1) & 4095;
    }
    Glyph *made = &glyphs[slot];
    if (made->used) {
        return made;
    }
    const stbtt_fontinfo *from = writing_typeface(typeface).info;
    float scale = writing_scale(typeface, font, (float)pixels);
    int advance, left, x0, y0, x1, y1;
    stbtt_GetGlyphHMetrics(from, drawing, &advance, &left);
    stbtt_GetGlyphBitmapBox(from, drawing, scale, scale, &x0, &y0, &x1, &y1);
    int thicker = borrowed_bold(typeface, font, pixels), w = x1 - x0 + thicker, h = y1 - y0;
    w = x1 > x0 ? w : 0;
    if (w + 2 > ATLAS_W || h + 2 > ATLAS_H) { // bigger than all the room that there is: it is not drawn
        w = h = 0;
    }
    if (free_x + w + 2 > ATLAS_W) {
        free_x = 0;
        free_y += row_height + 2;
        row_height = 0;
    }
    if (free_y + h + 2 > ATLAS_H || glyph_count > 3900) {
        atlas_reset();
        return drawing_at(typeface, font, pixels, drawing);
    }
    atlas_full = atlas_full || free_y > ATLAS_H - 800 || // a single new screen, at 4K, can need nearly that
                 glyph_count > 3400;
    glyph_count++;
    *made = (Glyph){key, (short)free_x, (short)free_y, (short)w, (short)h, (short)x0, (short)y0,
        (float)advance * scale + (float)thicker, true};
    if (w > 0 && h > 0) {
        Uint8 *to = atlas + free_y * ATLAS_W + free_x;
        stbtt_MakeGlyphBitmap(from, to, w - thicker, h, ATLAS_W, scale, scale, drawing);
        for (int y = 0; thicker && y < h; y++) { // each one is spread to its right
            Uint8 *row = to + y * ATLAS_W;
            for (int x = w - 1; x >= 0; x--) {
                for (int k = 1; k <= thicker && k <= x; k++) {
                    row[x] = SDL_max(row[x], row[x - k]);
                }
            }
        }
        dirty_top = SDL_min(dirty_top, free_y);
        dirty_bottom = SDL_max(dirty_bottom, free_y + h);
        free_x += w + 2;
        row_height = SDL_max(row_height, h);
    }
    return made;
}

/** @brief Finds a letter: in the typeface of the game, or in one of the system. If nobody has it, a question mark. */
static const Glyph *glyph(Font font, int pixels, Uint32 letter) {
    int drawing = stbtt_FindGlyphIndex(&fonts[font], (int)letter);
    if (drawing || letter <= 0x7F) {
        return drawing_at(font, font, pixels, drawing);
    }
    bool later;
    int from = borrowed_which(letter, &later);
    if (from < 0) {
        return drawing_at(font, font, pixels, stbtt_FindGlyphIndex(&fonts[font], '?'));
    }
    return drawing_at(from + 2, font, pixels, stbtt_FindGlyphIndex(borrowed_at(from), (int)letter));
}

// The design size is the CSS one: em. stb measures from ascender to descender.

/**
 * @brief The size in pixels of a letter at the current scale.
 * @param font typeface
 * @param size size
 * @return the pixels
 */
static int letter_pixels(Font font, float size) {
    return (int)SDL_max(SDL_roundf(size * em_ratio[font] * pixels_per_unit), 4);
}

/** @brief How far the cursor moves after a drawing. What goes over another one does not move it, nor does making it thicker. */
static float advance_of(const Written *one, Font font, int pixels) {
    return one->advance + (one->advance > 0 ? (float)borrowed_bold(one->typeface, font, pixels) : 0);
}

/** @brief Measures a text. */
float text_width(Font font, float size, float spacing, const char *text) {
    if (!fonts[font].data) {
        return 0;
    }
    int pixels = letter_pixels(font, size);
    if (writing_needed(text)) {
        int count;
        const Written *all = writing_find(font, pixels, text, &count);
        float wide = count ? -spacing * pixels_per_unit : 0;
        for (int i = 0; i < count; i++) {
            wide += advance_of(&all[i], font, pixels) + spacing * pixels_per_unit;
        }
        return wide / pixels_per_unit;
    }
    float width = 0, scale = stbtt_ScaleForPixelHeight(&fonts[font], (float)pixels);
    Uint32 before = 0;
    while (*text) {
        Uint32 letter = utf8(&text);
        if (before) {
            width += stbtt_GetCodepointKernAdvance(&fonts[font], (int)before, (int)letter) * scale;
        }
        width += glyph(font, pixels, letter)->advance + (*text ? spacing * pixels_per_unit : 0);
        before = letter;
    }
    return width / pixels_per_unit;
}

void (*text_drawn)(const DrawnText *text);

/** How high what is around the letters is, compared with their size: also what hangs under the line. */
#define AROUND 1.1f

/** @brief Tells that a text is drawn, and where it is seen, whatever has been moved, turned or made bigger. */
static void tell_drawn(const char *text, float x, float center_y, float width, float size, Color color) {
    const Transform *now = transform_now();
    const Vec2 corner[4] = {transform_point((Vec2){x, center_y - size * AROUND / 2}),
        transform_point((Vec2){x + width, center_y - size * AROUND / 2}),
        transform_point((Vec2){x + width, center_y + size * AROUND / 2}),
        transform_point((Vec2){x, center_y + size * AROUND / 2})};
    Vec2 low = corner[0], high = corner[0];
    for (int i = 1; i < 4; i++) {
        low = (Vec2){SDL_min(low.x, corner[i].x), SDL_min(low.y, corner[i].y)};
        high = (Vec2){SDL_max(high.x, corner[i].x), SDL_max(high.y, corner[i].y)};
    }
    float unit = 1 / pixels_per_unit;
    text_drawn(&(DrawnText){.says = text,
        .area = {low.x * unit + view_area.x, low.y * unit + view_area.y, (high.x - low.x) * unit,
            (high.y - low.y) * unit},
        .size = size * transform_size() * unit,
        .color = color,
        .plain = SDL_fabsf(now->b) < .01f && SDL_fabsf(now->c) < .01f && !layers_open()});
}

/** @brief A line that is being drawn. */
typedef struct {
    float x; ///< where it starts
    float base; ///< where its letters stand
    bool straight; ///< neither turned nor made bigger: each letter goes exactly on the pixels
    Vec2 snap; ///< what is missing for that, in pixels
    Color color; ///< its colour
} Line;

/** @brief Puts a letter in its place: so many pixels from where the line starts, and so many over it. */
static void put(const Line *line, const Glyph *made, float right, float up) {
    if (made->w <= 0) {
        return;
    }
    const float unit = 1.f / pixels_per_unit;
    float X = line->straight ? SDL_roundf(right) : right, Y = line->straight ? SDL_roundf(up) : up,
          x0 = line->x + (X + made->offset_x) * unit, y0 = line->base + (made->offset_y - Y) * unit,
          x1 = x0 + made->w * unit, y1 = y0 + made->h * unit;
    Vec2 corner[4] = {transform_point((Vec2){x0, y0}), transform_point((Vec2){x1, y0}), transform_point((Vec2){x1, y1}),
        transform_point((Vec2){x0, y1})};
    float u0 = (float)made->x / ATLAS_W, v0 = (float)made->y / ATLAS_H, u1 = (float)(made->x + made->w) / ATLAS_W,
          v1 = (float)(made->y + made->h) / ATLAS_H;
    float u[4] = {u0, u1, u1, u0}, v[4] = {v0, v0, v1, v1};
    const int ORDER[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        int which = ORDER[i];
        add_corner(&(Vertex){
            corner[which].x + line->snap.x, corner[which].y + line->snap.y, 1, u[which], v[which], 0, 0, line->color});
    }
}

/** @brief Does a text start from the right? */
bool text_from_right(const char *text) {
    return order_from_right(text);
}

/** @brief Writes a text. */
void text_draw(
    Font font, float size, float spacing, float x, float center_y, Align align, Color color, const char *text) {
    if (!color.a || !*text || !fonts[font].data) { // in a test there may be no typefaces
        return;
    }
    int pixels = letter_pixels(font, size);
    float width = align == ALIGN_LEFT ? 0 : text_width(font, size, spacing, text);
    x -= align == ALIGN_CENTER ? width * .5f : align == ALIGN_RIGHT ? width : 0;
    if (text_drawn) {
        tell_drawn(text, x, center_y, width > 0 ? width : text_width(font, size, spacing, text), size, color);
    }
    float scale = stbtt_ScaleForPixelHeight(&fonts[font], (float)pixels), cursor = 0,
          baseline = capital_height[font] * scale * .5f;
    const Transform *now = transform_now();
    Line line = {.x = x,
        .straight = now->b == 0 && now->c == 0 && SDL_fabsf(now->a - pixels_per_unit) < 1e-4f,
        .base = center_y + baseline / pixels_per_unit,
        .color = color};
    if (line.straight) {
        Vec2 o = transform_point((Vec2){x, center_y});
        line.snap = (Vec2){SDL_roundf(o.x) - o.x, SDL_roundf(o.y + baseline) - (o.y + baseline)};
    }
    if (writing_needed(text)) {
        int count;
        const Written *all = writing_find(font, pixels, text, &count);
        for (int i = 0; i < count; i++) {
            put(&line, drawing_at(all[i].typeface, font, pixels, all[i].drawing), cursor + all[i].x, all[i].y);
            cursor += advance_of(&all[i], font, pixels) + spacing * pixels_per_unit;
        }
        return;
    }
    Uint32 before = 0;
    while (*text) {
        Uint32 cp = utf8(&text);
        if (before) {
            cursor += stbtt_GetCodepointKernAdvance(&fonts[font], (int)before, (int)cp) * scale;
        }
        const Glyph *made = glyph(font, pixels, cp);
        put(&line, made, cursor, 0);
        cursor += made->advance + spacing * pixels_per_unit;
        before = cp;
    }
}

/** @brief Gets the typefaces and the texture of the letters ready. */
bool letters_init(const char *const file[2]) {
    atlas_upload = SDL_CreateGPUTransferBuffer(inside.device,
        &(SDL_GPUTransferBufferCreateInfo){SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, ATLAS_W * ATLAS_H * 4, 0});
    inside.letters = SDL_CreateGPUTexture(inside.device, &(SDL_GPUTextureCreateInfo){.type = SDL_GPU_TEXTURETYPE_2D,
                                                             .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                                             .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
                                                             .width = ATLAS_W,
                                                             .height = ATLAS_H,
                                                             .layer_count_or_depth = 1,
                                                             .num_levels = 1});
    atlas = SDL_malloc(ATLAS_W * ATLAS_H);
    if (!atlas_upload || !inside.letters || !atlas) {
        return false;
    }
    for (int i = 0; i < 2; i++) {
        size_t size = 0;
        font_data[i] = file[i] ? asset_load(file[i], &size) : NULL;
        if (!font_data[i] || !stbtt_InitFont(&fonts[i], font_data[i], 0)) {
            return SDL_SetError("Missing font: %s", file[i] ? file[i] : "none");
        }
        writing_own((Font)i, &fonts[i], size);
        int x0, y0, x1, y1;
        stbtt_GetCodepointBox(&fonts[i], 'H', &x0, &y0, &x1, &y1);
        capital_height[i] = (float)y1;
        em_ratio[i] = stbtt_ScaleForMappingEmToPixels(&fonts[i], 1.f) / stbtt_ScaleForPixelHeight(&fonts[i], 1.f);
    }
    return true;
}

/** @brief Before each picture: with another size of window, or with the texture nearly full, it starts again. */
void letters_begin(void) {
    if (pixels_per_unit != glyph_scale || atlas_full) {
        glyph_scale = pixels_per_unit;
        atlas_reset();
    }
}

/** @brief Sends the letters that are new. */
void letters_send(SDL_GPUCopyPass *copy) {
    if (dirty_bottom <= dirty_top) {
        return;
    }
    Uint8 *to = SDL_MapGPUTransferBuffer(inside.device, atlas_upload, true);
    int rows = dirty_bottom - dirty_top;
    for (size_t i = 0, n = (size_t)rows * ATLAS_W; to && i < n; i++) {
        memset(to + i * 4, atlas[dirty_top * ATLAS_W + i], 4);
    }
    SDL_UnmapGPUTransferBuffer(inside.device, atlas_upload);
    SDL_UploadToGPUTexture(copy, &(SDL_GPUTextureTransferInfo){atlas_upload, 0, ATLAS_W, rows},
        &(SDL_GPUTextureRegion){.texture = inside.letters, .y = dirty_top, .w = ATLAS_W, .h = rows, .d = 1}, false);
    dirty_top = ATLAS_H;
    dirty_bottom = 0;
}

/** How far one line is from the next, for each unit of the size of the letters. */
#define LINE_HIGH 1.35f
/** The longest line of a block, in bytes. */
#define LINE_LONG 512

/** @brief How many letters a text has. In UTF-8, the bytes that go on with a letter start by 10. */
int text_letters(const char *text) {
    int count = 0;
    for (; *text; text++) {
        count += ((unsigned char)*text & 0xC0) != 0x80;
    }
    return count;
}

/** @brief Is it a letter of the East, which are written without spaces? A line can end between any two of them. */
static bool is_wide(Uint32 letter) {
    return (letter >= 0x2E80 && letter < 0xA4D0) || (letter >= 0xF900 && letter < 0xFB00) ||
           (letter >= 0xFF00 && letter < 0xFFF0) || (letter >= 0x20000 && letter < 0x40000);
}

/** @brief Can a line end between these two letters? Not before what closes, nor after what opens. */
static bool can_cut(Uint32 before, Uint32 after) {
    static const Uint32 CLOSES[] = {0x3001, 0x3002, 0xFF0C, 0xFF0E, 0xFF01, 0xFF1F, 0xFF1A, 0xFF1B, 0xFF09, 0x300D,
        0x300F, 0x3011, 0x30FC, 0x2026, 0x3083, 0x3085, 0x3087, 0x3063, 0x30E3, 0x30E5, 0x30E7, 0x30C3, '.', ',', '!',
        '?', ')', ':', ';', '"'};
    static const Uint32 OPENS[] = {0xFF08, 0x300C, 0x300E, 0x3010, '('};
    bool thai =
        after >= 0xE40 && after <= 0xE44 && before >= 0xE01 && before <= 0xE5B && !(before >= 0xE40 && before <= 0xE44);
    bool can =
        is_wide(before) || is_wide(after) || before == 0x200B || thai; // in Thai, a syllable begins with one of those
    for (size_t i = 0; i < SDL_arraysize(CLOSES); i++) {
        can = can && after != CLOSES[i];
    }
    for (size_t i = 0; i < SDL_arraysize(OPENS); i++) {
        can = can && before != OPENS[i];
    }
    return can;
}

/** @brief How many bytes of a text go in a line: as many whole words as fit, but one at least. */
static size_t line_fits(Font font, float size, float width, const char *text) {
    char line[LINE_LONG];
    size_t good = 0;
    Uint32 before = 0;
    const char *at = text;
    while ((size_t)(at - text) < LINE_LONG - 5) {
        size_t n = (size_t)(at - text);
        bool ends = !*at || *at == '\n';
        const char *next = at;
        Uint32 letter = ends ? 0 : utf8(&next);
        if (ends || letter == ' ' || (n && can_cut(before, letter))) {
            SDL_memcpy(line, text, n);
            line[n] = 0;
            if (good && text_width(font, size, 0, line) > width) {
                return good;
            }
            good = n;
            if (ends) {
                return n;
            }
        }
        before = letter;
        at = next;
    }
    return good ? good : (size_t)(at - text); // without a place to cut it, where it gets to
}

/** @brief Writes a text in as many lines as it needs. */
float text_block(
    Font font, float size, float x, float y, float width, Align align, Color color, const char *text, int letters) {
    float high = 0;
    while (*text) {
        char line[LINE_LONG];
        size_t n = line_fits(font, size, width, text);
        SDL_utf8strlcpy(line, text, n + 1);
        if (letters && line[0]) {
            bool right = text_from_right(line);
            Align how = right && align == ALIGN_LEFT ? ALIGN_RIGHT : align;
            float at = right && align == ALIGN_LEFT ? x + width : x;
            if (letters > 0 &&
                how !=
                    (right ? ALIGN_RIGHT : ALIGN_LEFT)) { // what comes out little by little does not move while it does
                float wide = text_width(font, size, 0, line);
                at += how == ALIGN_CENTER ? (right ? wide : -wide) / 2 : -wide;
            }
            char *end = line;
            for (int left = letters; letters > 0 && *end && left > 0; left--) {
                do {
                    end++;
                } while (((unsigned char)*end & 0xC0) == 0x80);
            }
            int seen = letters > 0 ? (int)SDL_min(letters, text_letters(line)) : 0;
            if (letters > 0) {
                *end = 0;
            }
            text_draw(font, size, 0, at, y + high + size * LINE_HIGH / 2,
                letters > 0 ? (right ? ALIGN_RIGHT : ALIGN_LEFT) : how, color, line);
            letters -= seen;
        }
        high += size * LINE_HIGH;
        text += n;
        text += *text == ' ' || *text == '\n'; // the space where it is cut is not drawn
    }
    return high;
}
