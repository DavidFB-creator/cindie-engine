/**
 * @file gfx.h
 * @brief Drawing: flat shapes with soft edges, and text. Images are in images.h, and the effects of the whole screen, in screen.h.
 */
#pragma once
#include <SDL3/SDL.h>
#include <math.h>
#include <stdbool.h>
/** Half a turn, in radians. */
#define PI 3.14159265f

/** @brief A point, or a direction. */
typedef struct {
    float x; ///< to the right
    float y; ///< downwards
} Vec2;

/** @brief A colour; with a at 0 it is not seen. */
typedef struct {
    Uint8 r; ///< red
    Uint8 g; ///< green
    Uint8 b; ///< blue
    Uint8 a; ///< 255 covers what is under it, and with 0 it is not seen
} Color;

/** @brief A rectangle, from its top left corner. */
typedef struct {
    float x; ///< its left side
    float y; ///< its top
    float w; ///< its width
    float h; ///< its height
} Rect;

/**
 * @brief An opaque colour.
 * @param c the colour, as 0xRRGGBB
 * @return the colour
 */
static inline Color color_hex(Uint32 c) {
    return (Color){(c >> 16) & 255, (c >> 8) & 255, c & 255, 255};
}

/**
 * @brief The same colour, more transparent.
 * @param c colour
 * @param a from 0, invisible, to 1, as it was
 * @return the colour
 */
static inline Color color_fade(Color c, float a) {
    c.a = (Uint8)(c.a * SDL_clamp(a, 0.f, 1.f));
    return c;
}

/**
 * @brief Mixes two colours.
 * @param a the first one
 * @param b the second one
 * @param t from 0, all of the first, to 1, all of the second
 * @return the mix
 */
static inline Color color_mix(Color a, Color b, float t) {
    t = SDL_clamp(t, 0.f, 1.f);
    return (Color){(Uint8)(a.r + (b.r - a.r) * t), (Uint8)(a.g + (b.g - a.g) * t), (Uint8)(a.b + (b.b - a.b) * t),
        (Uint8)(a.a + (b.a - a.a) * t)};
}

/** Almost black: for letters. */
#define COLOR_INK color_hex(0x131A3A)
/** Almost white: for what is behind. */
#define COLOR_PAPER color_hex(0xF4F6FC)
/** White. */
#define COLOR_WHITE color_hex(0xFFFFFF)
/** A button that does nothing yet. */
#define COLOR_OFF color_hex(0xB9C3E4)
/** What that button says: it has to look off, but be read. */
#define COLOR_OFF_INK color_hex(0x5A648F)
/** Pink. */
#define COLOR_PINK color_hex(0xFF6F9C)
/** Yellow. */
#define COLOR_YELLOW color_hex(0xFFC93C)
/** Blue. */
#define COLOR_BLUE color_hex(0x4B8BF5)
/** Green. */
#define COLOR_GREEN color_hex(0x5FD068)
/** Orange. */
#define COLOR_ORANGE color_hex(0xFF5A4D)

/** @brief The two typefaces of the game; which files they are is said in GfxSetup. */
typedef enum { FONT_REGULAR, FONT_BOLD } Font;

/** @brief Which part of a text is at the x that is given. */
typedef enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT } Align;

/**
 * What can be seen, in design units. The space of the game, 1280 x 720, always fits, centred; a window with another shape shows more at
 * the sides, or above and below, so x can start below 0.
 */
extern Rect view_area;
/**
 * The part of view_area where nothing gets in the way: without the notch of a phone, its round corners or the edges of a television.
 * What is behind goes everywhere; what is read or touched, only here.
 */
extern Rect safe_area;
/** The size that always fits: 1280 x 720 or, on a tall screen and only if GfxSetup.tall is true, 720 x 1280. */
extern Vec2 design_size;
/** Pixels in a design unit. */
extern float pixels_per_unit;

// ---------- where it is drawn: these change whatever is drawn after them, and can be put one inside another

void transform_push(void); ///< remembers how it is now; each one needs its transform_pop()
void transform_pop(void); ///< goes back to how it was
void transform_move(float x, float y); ///< moves the origin
void transform_scale(float x, float y); ///< makes it bigger or smaller, from the origin; negative turns it over
void transform_rotate(float angle); ///< turns it round the origin, in radians, clockwise
void transform_mirror(float mirror_x); ///< turns it over left to right, with the mirror at this x
/** From here on, only what is inside is seen; not one inside another, and it does not turn. */
void clip_begin(float x, float y, float width, float height);
void clip_end(void); ///< everything is seen again
Vec2 transform_point(Vec2 point); ///< where a point ends up in the window, in pixels
Rect transform_seen(
    void); ///< what can be seen now, in the units of the transform in use: what is out of it does not have to be drawn

// ---------- shapes, with soft edges

/** A rectangle whose corners go in steps of this size, as in pixel art: exactly on the pixels, and it does not turn. */
void draw_pixel_rect(float x, float y, float width, float height, float step, Color color);
/** A rectangle from its top left corner; the radius rounds its corners. */
void draw_rect(float x, float y, float width, float height, float radius, Color color);
/** The same with hard edges, exactly on the pixels; it does not turn. */
void draw_sharp_rect(float x, float y, float width, float height, Color color);
void draw_circle(float x, float y, float radius, Color color); ///< from its centre
void draw_ellipse(float x, float y, float radius_x, float radius_y, Color color); ///< from its centre
/** A circle with nothing inside; thick is the width of its line. */
void draw_ring(float x, float y, float radius, float thick, Color color);
void draw_line(float x0, float y0, float x1, float y1, float thick, Color color); ///< with round ends
void draw_polygon(const Vec2 *points, int count, Color color); ///< a shape with that many corners, without dents
/** The same with its corners rounded, and half of thick bigger all around. */
void draw_round_polygon(const Vec2 *points, int count, float thick, Color color);
/** A line through some points, with round ends. */
void draw_stroke(const Vec2 *points, int count, float thick, Color color);
void draw_hole(float x, float y, float radius, Color color); ///< covers everything except a circle

// ---------- curves, as points for draw_stroke() or draw_polygon(): they write count + 1 points, and return how many

int curve_quadratic(Vec2 *out, Vec2 a, Vec2 b, Vec2 c, int count); ///< from a to c, pulled by b
int curve_cubic(Vec2 *out, Vec2 a, Vec2 b, Vec2 c, Vec2 d, int count); ///< from a to d, pulled by b and by c
/** Part of an ellipse, between two angles in radians. */
int curve_arc(Vec2 *out, float x, float y, float radius_x, float radius_y, float from, float to, int count);

// ---------- letters

/**
 * @brief Writes a line of text.
 * @param font typeface
 * @param size size of the letters, as in CSS
 * @param spacing extra space between letters, or 0
 * @param x where it is, depending on al
 * @param center_y the middle of the capital letters, so that it is easy to centre in a button
 * @param align which part of the text is at x
 * @param color colour
 * @param text the text, in UTF-8
 */
void text_draw(
    Font font, float size, float spacing, float x, float center_y, Align align, Color color, const char *text);
float text_width(Font font, float size, float spacing, const char *text); ///< how wide text_draw() would write it
/**
 * @brief Writes a text in as many lines as it needs, without cutting the words. A line can also be ended with a \n.
 * @param font typeface
 * @param size size of the letters
 * @param x its left side, its middle or its right side, depending on align: with ALIGN_CENTER, the middle and not the left
 * @param y its top
 * @param width how wide it can be
 * @param align which part of each line is at x. What starts from the right, as Arabic, with ALIGN_LEFT goes to the other side
 * @param color colour
 * @param text the text, in UTF-8
 * @param letters how many of its letters are seen, for texts that come out little by little; -1 for all of them
 * @return how high all of it is, also what is not seen yet: with letters at 0, it is only measured
 */
float text_block(
    Font font, float size, float x, float y, float width, Align align, Color color, const char *text, int letters);
bool text_from_right(const char *text); ///< does it start from the right, as in Arabic and in Hebrew?
int text_letters(const char *text); ///< how many letters a text has: for text_block()
/** Can the typeface draw this letter? It says no to emoji and to alphabets that it does not have. */
bool text_has_letter(Uint32 letter);

// ---------- what follows is only for src/run: a game does not need it

/** How many triangles fit in a picture, if the game does not say it. Each one takes 96 bytes, three times. */
#define DEFAULT_TRIANGLES 120000

/** @brief The effects of a game, compiled. */
typedef struct {
    const void *direct3d; ///< for Direct3D 12
    size_t direct3d_size; ///< how many bytes
    const void *vulkan; ///< for Vulkan
    size_t vulkan_size; ///< how many bytes
    const void *metal; ///< for Metal, on a Mac
    size_t metal_size; ///< how many bytes
} GfxEffects;

/** Those of this game: engine_game() makes it when it has EFFECTS, and it goes in GfxSetup.effects. */
extern const GfxEffects own_effects;

/** @brief What a game needs in order to be drawn. */
typedef struct {
    const char *font[2]; ///< the files of FONT_REGULAR and FONT_BOLD, inside assets
    int triangles; ///< the most in a picture, or 0 for DEFAULT_TRIANGLES
    const GfxEffects *effects; ///< &own_effects, if the game has a file of effects
    bool
        tall; ///< the game also knows how to be seen on a screen higher than wide, such as a phone: then it has 720 x 1280
} GfxSetup;

/** Gets the graphics card and the letters ready; if not, SDL_GetError() says why. */
bool gfx_init(SDL_Window *main, const GfxSetup *setup);
void gfx_wait_letters(bool on); ///< a letter that has to be looked for in the system is always there at once: for tests
void gfx_language(const char *code); ///< the language of the game, to know how the letters of the East are drawn
void gfx_quit(void); ///< gives everything back
bool gfx_set_vsync(bool on); ///< waits for the screen or not; false if it cannot
SDL_GPUDevice *gfx_device(void); ///< the graphics card, for SDL
/** Waits until another picture can be drawn: before reading what the player does, so that it is the latest. */
void gfx_wait(void);
bool gfx_lost(void); ///< the graphics card has stopped answering, and nothing can be drawn any more

/** @brief A text that has just been drawn, for whoever cannot see it. */
typedef struct {
    const char *says; ///< the text
    Rect area; ///< around its letters, in design units
    float size; ///< of its letters, as they are seen
    Color color; ///< its colour
    bool
        plain; ///< there are only letters in it, straight and right on the screen: what is behind them can be looked at
} DrawnText;

/** Called with each text that is drawn; NULL if nobody wants to know. */
extern void (*text_drawn)(const DrawnText *text);
/** What time it is, in seconds, and whether nothing can move on its own: before each picture. */
void gfx_moment(float time, bool calm);
/** Where a point of the window, in pixels, is in design units: also with screen_effects.curve. */
Vec2 gfx_from_window(float x, float y);
/** The same, when all that is known is how far across and down it is, from 0 to 1, as with a finger. */
Vec2 gfx_from_part(float across, float down);
/** How much of the window cannot be used, in pixels: left, top, right and bottom. */
void gfx_safe(int left, int top, int right, int bottom);
/** Starts a picture of this many pixels; false if nothing can be drawn now. */
bool gfx_frame_begin(int width, int height);
/** Shows it over this colour or, if png is not NULL, saves it there as a PNG. False if it could not be shown, or is not in that file. */
bool gfx_frame_end(Color back, const char *png);
/** The same where nobody sees it, and waits for the graphics card: how many milliseconds it has taken, or -1 if it could not. Only for tests. */
float gfx_frame_measure(Color back);
/**
 * @brief The same as gfx_frame_end(), but nobody sees it: for measuring without opening a window. As with one, the graphics card can be one
 * picture behind.
 * @param back the colour behind everything
 * @return false if it could not be drawn
 */
bool gfx_frame_unseen(Color back);
int gfx_pictures(void); ///< how many have been started: for a module that has to know when there is another one
/**
 * For a module that gives the graphics card its own work, such as the one of 3D: it is called just before a picture is sent, with true, so that
 * the module sends what goes in it; or with false when nobody is going to see that picture, so that it is not drawn at all.
 */
void gfx_before_sending(void (*send)(bool seen));
int gfx_vertices(void); ///< how much the last picture had: three for each triangle
