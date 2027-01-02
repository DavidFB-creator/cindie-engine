/**
 * @file picture_test.c
 * @brief A game that is only a test of what reaches the screen: images that go away in the middle of a picture, and things that are very
 * small and very far from the corner. It is opened with --shot seen.rgba --size 3840x2160.
 */
#include "check.h"
#include "draw/motion.h"
#include "draw/ui.h"
#include "graphics/images.h"
#include "run/door.h"
#include "run/engine.h"

/** How many small circles there are in each row, and how many rows. */
#define ACROSS 60
#define ROWS 30
/** How far one is from the next, in design units. */
#define APART 14.f
/** Nothing of a circle is farther than this from its middle, in design units. */
#define WIDEST 4.f

static Image image; ///< the one that goes away
static Image stripes; ///< white and black, a pixel each, as pixel art
/** How big each of its pixels is seen: on this screen they are not whole. */
#define STRIPE 3.3f
/** How many there are. */
#define STRIPES 32

static Image kept; ///< a layer of the first picture, which nobody sees, and that is still there in this one

/** @brief An image of only one colour. */
static Image plain(int side, Uint8 light) {
    Uint8 *pixels = SDL_malloc((size_t)(side * side * 4));
    SDL_memset(pixels, light, (size_t)(side * side * 4));
    Image made = image_from_pixels(pixels, side, side, false);
    SDL_free(pixels);
    return made;
}

static float where = 1; ///< from the door, with 0, something is drawn in a place that is no number

/** @brief The first image. */
static void start(void) {
    door_number("where", &where);
    image = plain(64, 255);
    Uint8 rows[STRIPES * 4];
    for (int i = 0; i < STRIPES; i++) {
        SDL_memset(rows + i * 4, i % 2 ? 0 : 255, 3);
        rows[i * 4 + 3] = 255;
    }
    stripes = image_from_pixels(rows, STRIPES, 1, true);
}

/** @brief Where one of the circles is. */
static Vec2 place(int i) {
    return (Vec2){view_area.x + view_area.w - 20 - (float)(i % ACROSS) * APART,
        view_area.y + view_area.h - 20 - (float)(i / ACROSS) * APART};
}

static bool balanced = true; ///< whoever forgets to close what was opened does not break what comes after
static bool measured; ///< a text with more letters than what is put in order is not as if it were not there

/** @brief Is the corner of the design where it was? */
static bool still(Vec2 from) {
    Vec2 now = transform_point((Vec2){0, 0});
    return SDL_fabsf(now.x - from.x) < .1f && SDL_fabsf(now.y - from.y) < .1f;
}

/** @brief Opens far more things than what fits, and closes more than what was opened. */
static void forget_to_close(void) {
    Vec2 from = transform_point((Vec2){0, 0});
    for (int i = 0; i < 100; i++) {
        transform_push();
        transform_move(1, 0);
    }
    for (int i = 0; i < 100; i++) {
        transform_pop();
    }
    balanced = balanced && still(from);
    for (int i = 0; i < 100; i++) {
        transform_pop();
    }
    transform_push();
    transform_move(3, 0);
    balanced = balanced && !still(from);
    transform_pop();
    balanced = balanced && still(from);
    for (int i = 0; i < 30; i++) {
        layer_begin(8, 8);
    }
    for (int i = 0; i < 40; i++) {
        layer_end();
    }
    balanced = balanced && still(from);
    for (int i = 0; i < 30; i++) {
        come_begin(COME_UP, (Rect){0, 0, 9, 9}, 1);
    }
    for (int i = 0; i < 40; i++) {
        come_end();
    }
    balanced = balanced && still(from);
}

/** @brief Letters that do not fit where letters are kept, and a text that is too long. */
static void too_much(void) {
    text_draw(FONT_BOLD, 2500, 0, 640, 360, ALIGN_CENTER, COLOR_WHITE, "W");
    text_draw(FONT_BOLD, 6000, 0, 640, 360, ALIGN_CENTER, COLOR_WHITE, "H");
    static char many[1100 * 2 + 1];
    for (int i = 0; i < 1100; i++) {
        SDL_memcpy(many + i * 2, "א", 2);
    }
    measured = text_width(FONT_BOLD, 20, 0, many) > 1000;
    clip_begin(860, 20, 1e9f, 20); // as wide as anybody wants
    draw_sharp_rect(880, 20, 20, 60, COLOR_WHITE);
    clip_end();
}

/** @brief It is drawn, and then it goes away and another one comes, dark, with a lot of memory asked for in between. */
static void frame(void) {
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0x000000));
    forget_to_close();
    too_much();
    text_draw(FONT_BOLD, 20, 0, 100 / where, 650, ALIGN_LEFT, color_hex(0x000000), "nowhere");
    ui_area(7, (Rect){100 / where, 600, 50, 50}, NULL, NULL);
    image_draw(image, (Rect){20, 20, 100, 100});
    image_draw(stripes, (Rect){300, 20, STRIPES * STRIPE, 40});
    if (!kept.texture) {
        layer_begin(60, 60);
        draw_sharp_rect(0, 0, 60, 60, COLOR_WHITE);
        kept = layer_keep(layer_end());
    }
    layer_begin(60, 60); // another one just as big, which would like to have its place
    draw_sharp_rect(0, 0, 60, 60, color_hex(0x202020));
    image_draw(layer_end(), (Rect){520, 20, 60, 60});
    image_draw(kept, (Rect){440, 20, 60, 60});
    transform_push();
    transform_mirror(700);
    clip_begin(640, 20, 20, 60); // in the mirror, from 740 to 760
    draw_sharp_rect(600, 20, 100, 60, COLOR_WHITE);
    clip_end();
    transform_pop();
    transform_push();
    transform_move(0, 200);
    transform_scale(1, -1);
    clip_begin(800, 120, 20, 20); // turned over, from 60 to 80 downwards
    draw_sharp_rect(780, 100, 60, 80, COLOR_WHITE);
    clip_end();
    transform_pop();
    image_free(&image);
    Image dark = plain(64, 40);
    void *more[64];
    for (int i = 0; i < 64; i++) {
        more[i] = SDL_malloc((size_t)16 << (i % 8));
        SDL_memset(more[i], 0xA5, (size_t)16 << (i % 8));
    }
    image_draw(dark, (Rect){140, 20, 100, 100});
    for (int i = 0; i < 64; i++) {
        SDL_free(more[i]);
    }
    image_free(&dark);
    image = plain(64, 255);
    for (int i = 0; i < ACROSS * ROWS; i++) {
        Vec2 at = place(i);
        draw_circle(at.x, at.y, 1 + (float)(i % 6) * .35f, COLOR_WHITE);
    }
}

/** What the engine has to know about this test. */
static const Game TEST = {.name = "Picture test",
    .id = "dev.cindie.picture_test",
    .version = "1",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
    .start = start,
    .frame = frame};

/** @brief How much light there is in a place of the picture, in pixels: from 0 to 255. */
static int light_at(const Uint8 *light, int width, float x, float y) {
    return light[((size_t)y * (size_t)width + (size_t)x) * 4];
}

/** @brief Is there light where it has to be, and nowhere else? */
static void look(void) {
    size_t size;
    Uint8 *file = SDL_LoadFile("seen.rgba", &size);
    const Uint32 *seen = (const Uint32 *)(void *)file;
    int width = file ? (int)seen[0] : 0, height = file ? (int)seen[1] : 0, lost = 0, outside = 0;
    check(width == 3840 && height == 2160, "the picture is there, though images go away while it is drawn");
    if (width != 3840) {
        return;
    }
    const Uint8 *light = file + 8;
    const float unit = (float)height / view_area.h, apart = APART * unit;
    for (int i = 0; i < ACROSS * ROWS; i++) {
        Vec2 at = place(i);
        const float middle_x = (at.x - view_area.x) * unit, middle_y = (at.y - view_area.y) * unit;
        lost += light_at(light, width, middle_x, middle_y) < 200;
        for (float y = -apart / 2; y < apart / 2; y++) { // all that is nearer to this one than to any other
            for (float x = -apart / 2; x < apart / 2; x++) {
                bool away = x * x + y * y > WIDEST * unit * WIDEST * unit;
                outside += away && light_at(light, width, middle_x + x, middle_y + y) > 20;
            }
        }
    }
    float most = 0, least = 1e9f;
    for (int i = 2; i < STRIPES - 2; i += 2) { // how much light each of the white ones has in all
        float from = SDL_roundf((300 - view_area.x) * unit) + (float)i * STRIPE * unit, sum = 0;
        for (float x = from - STRIPE * unit / 2; x < from + STRIPE * unit * 1.5f; x++) {
            sum += (float)light_at(light, width, x, 40 * unit);
        }
        most = SDL_max(most, sum);
        least = SDL_min(least, sum);
    }
    check(least > 0 && most / least < 1.03f,
        "the pixels of a drawing are all equally wide, though they do not fit in those of the screen");
    check(light_at(light, width, (470 - view_area.x) * unit, 50 * unit) > 200 &&
              light_at(light, width, (550 - view_area.x) * unit, 50 * unit) < 60,
        "a layer that is kept is still there, though it was drawn in a picture that nobody saw");
    bool mirrored = true;
    static const float SEEN[][3] = {{750, 50, 1}, {730, 50, 0}, {770, 50, 0}, {810, 70, 1}, {810, 50, 0}, {810, 90, 0},
        {790, 70, 0}, {890, 30, 1}, {890, 60, 0}};
    for (size_t i = 0; i < SDL_arraysize(SEEN); i++) {
        int there = light_at(light, width, (SEEN[i][0] - view_area.x) * unit, SEEN[i][1] * unit);
        mirrored = mirrored && (SEEN[i][2] > 0 ? there > 200 : there < 20);
    }
    check(
        mirrored, "what is cut out in a mirror, upside down, or in an enormous area, is seen there, and nothing else");
    check(balanced, "whoever forgets to close a transform, a layer or something that comes in does not break the rest");
    check(measured, "a text with too many letters is still a text");
    check(!lost, "each small circle is in its place");
    check(!outside, "and none of them grows spikes, though it is far from the corner");
    check(light_at(light, width, (70 - view_area.x) * unit, 70 * unit) > 200 &&
              light_at(light, width, (190 - view_area.x) * unit, 70 * unit) < 60,
        "what is drawn with an image is seen as it was, though it goes away before the picture ends");
    SDL_free(file);
}

/** @brief It is opened as a game, and then its picture is looked at. */
int main(int argc, char **argv) {
    SDL_RemovePath("seen.rgba");
    check(!engine_run(&TEST, argc, argv), "it opens and closes well");
    look();
    SDL_RemovePath("seen.rgba");
    return bad != 0;
}
