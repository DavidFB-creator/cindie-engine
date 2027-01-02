/**
 * @file stage.c
 * @brief The yard, the hero and the dummy. They are in the middle values, neither white nor black, so that both are free for the effects.
 */
#include "stage.h"
#include "graphics/images.h"

/** Lines of the characters. */
#define INK color_hex(0x232A45)

Stage stage;
Spring dummy_lean;

/** @brief Everybody in their place. */
void stage_ready(void) {
    stage = (Stage){.hero_seen = 1, .hero_wide = 1, .dummy_seen = 1};
}

/** @brief A hill, as the top of a wide circle. */
static void hill(float x, float top, float radius, Color color) {
    draw_circle(x, top + radius, radius, color);
}

/** @brief What is behind: in the middle values. */
void stage_behind(void) {
    Rect v = view_area;
    draw_rect(v.x, v.y, v.w, FLOOR - v.y, 0, color_hex(0x5B7395));
    hill(150, 300, 620, color_hex(0x52698C));
    hill(1120, 270, 700, color_hex(0x4B6184));
    hill(640, 372, 1500, color_hex(0x435779));
    for (float x = v.x - SDL_fmodf(v.x, 92) - 92; x < v.x + v.w + 92; x += 92) { // a fence of planks
        draw_rect(x + 8, FLOOR - 74, 76, 80, 9, color_hex(0x3D4F70));
        draw_circle(x + 46, FLOOR - 52, 3, color_hex(0x33435F));
    }
    draw_rect(v.x, FLOOR - 58, v.w, 10, 0, color_hex(0x384A69));
    draw_rect(v.x, FLOOR, v.w, v.y + v.h - FLOOR, 0, color_hex(0x31405C));
    draw_rect(v.x, FLOOR, v.w, 6, 0, color_hex(0x6F88A8));
}

/** @brief The hero around its feet, whole. */
static void draw_hero(Color flat) {
    Color cloak = color_hex(0x2FA8A0), skin = color_hex(0xF2D2B0), hat = color_hex(0x23786F);
    if (flat.a) {
        cloak = skin = hat = flat;
    }
    const Vec2 BODY[] = {{-13, -50}, {13, -50}, {27, -6}, {-27, -6}};
    draw_round_polygon(BODY, 4, 12, cloak);
    draw_circle(0, -62, 20, skin);
    draw_ellipse(0, -72, 33, 7, hat);
    const Vec2 HAT[] = {{-17, -74}, {17, -74}, {-6, -104}};
    draw_round_polygon(HAT, 3, 7, hat);
    if (!flat.a) {
        draw_circle(7, -60, 2.8f, INK);
        draw_circle(15, -60, 2.8f, INK);
    }
}

/** @brief The hero. */
void stage_hero(float x, float y, float opacity, Color flat) {
    transform_push();
    transform_move(x, y);
    transform_scale(stage.hero_wide, 1);
    if (opacity < 1) { // on a layer, so that what is under its hat is not seen through it
        layer_begin(90, 120);
        transform_move(45, 114);
        draw_hero(flat);
        image_draw_as(layer_end(), (Rect){-45, -114, 90, 120}, (ImageStyle){.opacity = opacity});
    } else {
        draw_hero(flat);
    }
    transform_pop();
}

/** @brief The dummy. */
void stage_dummy(void) {
    Color straw = color_mix(color_hex(0xC9A25A), COLOR_WHITE, stage.dummy_white),
          cloth = color_mix(color_hex(0x8C6B45), COLOR_WHITE, stage.dummy_white), line = color_hex(0x5A4430);
    float seen = stage.dummy_seen;
    if (seen <= 0) {
        return;
    }
    transform_push();
    transform_move(DUMMY_X, FLOOR);
    draw_line(0, 0, 0, -26, 9, color_fade(line, seen));
    transform_move(0, -14);
    transform_rotate(dummy_lean.value);
    draw_line(-34, -46, 34, -46, 11, color_fade(line, seen));
    draw_rect(-22, -66, 44, 58, 15, color_fade(straw, seen));
    draw_rect(-22, -38, 44, 8, 3, color_fade(cloth, seen));
    draw_circle(0, -78, 19, color_fade(straw, seen));
    draw_rect(-15, -65, 30, 7, 3, color_fade(cloth, seen));
    for (float side = -1; side <= 1; side += 2) { // two crosses for eyes
        draw_line(side * 7 - 3, -83, side * 7 + 3, -77, 2.4f, color_fade(line, seen));
        draw_line(side * 7 + 3, -83, side * 7 - 3, -77, 2.4f, color_fade(line, seen));
    }
    transform_pop();
}
