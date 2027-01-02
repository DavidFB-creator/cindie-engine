/**
 * @file writing.c
 * @brief Texts that need to know how an alphabet is written. Each one is cut in pieces that go the same way, in the same alphabet and with the same
 * typeface; HarfBuzz says how each of them is drawn, and they are put in the order in which they are seen.
 */
#include "graphics/writing.h"
#include "graphics/borrowed.h"
#include "graphics/order.h"
#include "hb.h"

/** The most typefaces: the two of the game, and those that are borrowed. */
#define TYPEFACES (2 + BORROWED_MOST)
/** The most drawings in a text. Some letters need more than one. */
#define MOST_WRITTEN (ORDER_MOST * 2)

/** @brief A piece of a text. */
typedef struct {
    int from; ///< its first letter
    int count; ///< how many
    int typeface; ///< see Written
    hb_script_t script; ///< its alphabet
    Uint8 level; ///< if it is odd, it goes from right to left
} Piece;

static Typeface own[2]; ///< those of the game
static hb_font_t
    *fonts[TYPEFACES]; ///< the same and the borrowed ones, as HarfBuzz wants them; they are made when they are needed
static hb_buffer_t *buffer; ///< where it works
static hb_language_t language; ///< that of the game
static Written written[MOST_WRITTEN]; ///< the last text
static int written_count; ///< how many drawings it has
static char last[ORDER_MOST]; ///< which one it was: it is measured and then drawn, and so it is only found once
static Font last_font; ///< with which typeface
static int last_pixels; ///< and at which size
static bool last_good; ///< it can be used again: there was no letter that has to come later

/** @brief Is it one of those texts? It is known by how its letters start in UTF-8. */
bool writing_needed(const char *text) {
    for (const unsigned char *c = (const unsigned char *)text; *c; c++) {
        bool needed =
            *c == 0xCC || (*c == 0xCD && c[1] < 0xB0) || // what goes over another letter
            (*c >= 0xD6 && *c <= 0xDF) || *c == 0xE0 || // from Hebrew to Tibetan
            (*c == 0xE1 && c[1] < 0xB8) || // from Burmese to the islands of the East
            (*c == 0xE2 && c[1] == 0x80 && c[2] >= 0x8B && c[2] <= 0x8F) || // what is not seen, and joins or cuts
            (*c == 0xEA && c[1] >= 0xA0 && c[1] < 0xB0) || // more of India
            (*c == 0xEF && c[1] >= 0xAC && c[1] <= 0xB9 && c[1] != 0xB8); // old ways of writing Hebrew and Arabic
        if (needed) {
            return true;
        }
    }
    return false;
}

/** @brief The typefaces of the game. */
void writing_own(Font font, const stbtt_fontinfo *info, size_t size) {
    own[font] = (Typeface){info, size};
    hb_font_destroy(fonts[font]);
    fonts[font] = NULL;
    last_good = false;
}

/** @brief The language of the game. */
void writing_language(const char *code) {
    order_language(code);
    language = hb_language_from_string(code, -1);
    last_good = false;
}

/** @brief One of the typefaces. */
Typeface writing_typeface(int which) {
    return which < 2 ? own[which] : (Typeface){borrowed_at(which - 2), borrowed_size(which - 2)};
}

/** @brief From its units to pixels. */
float writing_scale(int which, Font font, float pixels) {
    const stbtt_fontinfo *info = writing_typeface(which).info;
    if (which < 2) {
        return stbtt_ScaleForPixelHeight(info, pixels);
    }
    // the same size of letter as that of the game, which measures from the top to the bottom
    return stbtt_ScaleForMappingEmToPixels(info, pixels) * stbtt_ScaleForPixelHeight(own[font].info, 1) /
           stbtt_ScaleForMappingEmToPixels(own[font].info, 1);
}

/** @brief A typeface, as HarfBuzz wants it. Its measures are left in its own units. */
static hb_font_t *font_of(int which) {
    if (!fonts[which]) {
        Typeface from = writing_typeface(which);
        hb_blob_t *blob =
            hb_blob_create((const char *)from.info->data, (unsigned)from.size, HB_MEMORY_MODE_READONLY, NULL, NULL);
        hb_face_t *face = hb_face_create(blob, 0);
        fonts[which] = hb_font_create(face);
        hb_face_destroy(face);
        hb_blob_destroy(blob);
    }
    return fonts[which];
}

/** @brief Which typeface has a letter, or -1 if none has it. */
static int typeface_for(Font font, Uint32 letter, int before) {
    hb_unicode_funcs_t *known = hb_unicode_funcs_get_default();
    hb_unicode_general_category_t what = hb_unicode_general_category(known, letter);
    bool follows = what == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK ||
                   what == HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK || what == HB_UNICODE_GENERAL_CATEGORY_FORMAT;
    bool any = hb_unicode_script(known, letter) == HB_SCRIPT_COMMON;
    if (before >= 0 && (follows || (any && stbtt_FindGlyphIndex(writing_typeface(before).info, (int)letter)))) {
        return before; // what goes over a letter, with it; and the numbers and the spaces, as what they have next to them
    }
    if (stbtt_FindGlyphIndex(own[font].info, (int)letter)) {
        return font;
    }
    bool later;
    int found = borrowed_which(letter, &later);
    last_good = last_good && !later;
    return found < 0 ? -1 : found + 2;
}

/** @brief Cuts a text in pieces. How many. */
static int cut(Font font, Uint32 *letters, const Uint8 *levels, int count, Piece *pieces) {
    hb_unicode_funcs_t *known = hb_unicode_funcs_get_default();
    int pieces_count = 0, before = -1;
    for (int i = 0; i < count; i++) {
        int typeface = typeface_for(font, letters[i], before);
        if (typeface < 0) {
            letters[i] = '?';
            typeface = font;
        }
        before = typeface;
        hb_script_t script = hb_unicode_script(known, letters[i]);
        bool any = script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED || script == HB_SCRIPT_UNKNOWN;
        Piece *p = pieces_count ? &pieces[pieces_count - 1] : NULL;
        if (p && p->level == levels[i] && p->typeface == typeface &&
            (any || p->script == script || p->script == HB_SCRIPT_COMMON)) {
            p->script = any ? p->script : script;
            p->count++;
        } else {
            pieces[pieces_count++] = (Piece){i, 1, typeface, any ? HB_SCRIPT_COMMON : script, levels[i]};
        }
    }
    return pieces_count;
}

/** @brief Adds the drawings of a piece. */
static void write_piece(const Piece *p, const Uint32 *letters, int count, Font font, int pixels) {
    hb_buffer_clear_contents(buffer);
    hb_buffer_add_utf32(
        buffer, letters, count, (unsigned)p->from, p->count); // with what it has around, because it can join it
    hb_buffer_set_direction(buffer, p->level & 1 ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
    hb_buffer_set_script(buffer, p->script);
    hb_buffer_set_language(buffer, language ? language : hb_language_get_default());
    hb_shape(font_of(p->typeface), buffer, NULL, 0);
    unsigned n = 0;
    const hb_glyph_info_t *info = hb_buffer_get_glyph_infos(buffer, &n);
    const hb_glyph_position_t *at = hb_buffer_get_glyph_positions(buffer, &n);
    float scale = writing_scale(p->typeface, font, (float)pixels);
    for (unsigned i = 0; i < n && written_count < MOST_WRITTEN; i++) {
        written[written_count++] = (Written){p->typeface, (int)info[i].codepoint, (float)at[i].x_offset * scale,
            (float)at[i].y_offset * scale, (float)at[i].x_advance * scale};
    }
}

/** @brief Finds the drawings of a text. */
const Written *writing_find(Font font, int pixels, const char *text, int *count) {
    if (last_good && last_font == font && last_pixels == pixels && !SDL_strcmp(last, text)) {
        *count = written_count;
        return written;
    }
    static Uint32 letters[ORDER_MOST];
    static Piece pieces[ORDER_MOST];
    Uint8 levels[ORDER_MOST];
    Uint16 place[ORDER_MOST];
    buffer = buffer ? buffer : hb_buffer_create();
    written_count = 0;
    last_good = SDL_strlen(text) < sizeof last;
    int n = order_find(text, letters, levels);
    if (!n && *text) { // too long to be put in order: what fits, as it comes
        const char *at = text;
        for (; n < ORDER_MOST; n++) {
            letters[n] = SDL_StepUTF8(&at, NULL);
            levels[n] = 0;
        }
    }
    int pieces_count = cut(font, letters, levels, n, pieces);
    for (int i = 0; i < pieces_count; i++) {
        levels[i] = pieces[i].level;
    }
    order_turn(levels, pieces_count, place);
    for (int i = 0; i < pieces_count; i++) {
        write_piece(&pieces[place[i]], letters, n, font, pixels);
    }
    SDL_strlcpy(last, text, sizeof last);
    last_font = font;
    last_pixels = pixels;
    *count = written_count;
    return written;
}
