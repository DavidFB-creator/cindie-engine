/**
 * @file shapes.c
 * @brief Flat shapes, as triangles whose edges fade in one pixel: that is why they look smooth.
 */
#include "graphics/gfx.h"
#include "graphics/inside.h"
#include <string.h>

/** @brief Adds a vertex of a plain colour. */
static inline void add_vertex(Vec2 point, Color color) {
    add_corner(&(Vertex){point.x, point.y, 1, WHITE_U, WHITE_V, 0, 0, color});
}

/**
 * @brief Adds a triangle.
 * @param a vertex
 * @param b vertex
 * @param c vertex
 * @param ca colour of a
 * @param cb colour of b
 * @param cc colour of c
 */
static inline void add_triangle(Vec2 a, Vec2 b, Vec2 c, Color ca, Color cb, Color cc) {
    add_vertex(a, ca);
    add_vertex(b, cb);
    add_vertex(c, cc);
}

/**
 * @brief Adds a quad with one colour on each side, for the soft edges.
 * @param a vertex
 * @param b vertex
 * @param c vertex
 * @param d vertex
 * @param ab colour of a and b
 * @param cd colour of c and d
 */
static inline void add_quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color ab, Color cd) {
    add_triangle(a, b, c, ab, ab, cd);
    add_triangle(a, c, d, ab, cd, cd);
}

/**
 * @brief Fills a convex polygon that is already in pixels and softens its edge.
 * @param points points
 * @param count how many
 * @param color colour
 */
static void fill_pixels(Vec2 *points, int count, Color color) {
    if (count < 3 || !color.a) {
        return;
    }
    float area = 0;
    Vec2 middle = {0, 0};
    for (int i = 0; i < count; i++) {
        // from the first point, and not from the corner of the screen: far from it, a float has nothing left for what is small
        Vec2 before = {points[i].x - points[0].x, points[i].y - points[0].y},
             here = {points[(i + 1) % count].x - points[0].x, points[(i + 1) % count].y - points[0].y};
        float cross = before.x * here.y - here.x * before.y;
        area += cross;
        middle.x += (before.x + here.x) * cross;
        middle.y += (before.y + here.y) * cross;
    }
    if (SDL_fabsf(area) < .3f) {
        return;
    }
    // When it is almost a line, the centre of mass flies off: the average of the points is safer.
    if (SDL_fabsf(area) > 24) {
        middle = (Vec2){points[0].x + middle.x / (3 * area), points[0].y + middle.y / (3 * area)};
    } else {
        middle = (Vec2){0, 0};
        for (int i = 0; i < count; i++) {
            middle.x += points[i].x / count;
            middle.y += points[i].y / count;
        }
    }
    float side = area > 0 ? 1.f : -1.f;
    Color clear = color;
    clear.a = 0;
    static Vec2 inner[1024], outer[1024];
    count = SDL_min(count, 1024);
    for (int i = 0; i < count; i++) {
        Vec2 before = points[(i + count - 1) % count], here = points[i], after = points[(i + 1) % count];
        float x0 = here.x - before.x, y0 = here.y - before.y, x1 = after.x - here.x, y1 = after.y - here.y;
        float length0 = SDL_sqrtf(x0 * x0 + y0 * y0) + 1e-6f, length1 = SDL_sqrtf(x1 * x1 + y1 * y1) + 1e-6f;
        Vec2 normal0 = {y0 / length0 * side, -x0 / length0 * side},
             normal1 = {y1 / length1 * side, -x1 / length1 * side},
             push = {normal0.x + normal1.x, normal0.y + normal1.y};
        float stretch = push.x * normal0.x + push.y * normal0.y;
        stretch = stretch < .35f ? 1.4f : 1.f / stretch;
        stretch = SDL_min(stretch, 2.f);
        push.x *= stretch * .5f;
        push.y *= stretch * .5f;
        inner[i] = (Vec2){here.x - push.x, here.y - push.y};
        outer[i] = (Vec2){here.x + push.x, here.y + push.y};
    }
    for (int i = 0; i < count; i++) {
        int next = (i + 1) % count;
        add_triangle(middle, inner[i], inner[next], color, color, color);
        add_quad(inner[i], inner[next], outer[next], outer[i], color, clear);
    }
}

/** @brief Draws a convex polygon. */
void draw_polygon(const Vec2 *points, int count, Color color) {
    static Vec2 t[1024];
    count = SDL_min(count, 1024);
    for (int i = 0; i < count; i++) {
        t[i] = transform_point(points[i]);
    }
    fill_pixels(t, count, color);
}

/**
 * @brief How many sides a circle needs to look round.
 * @param radius radius in pixels
 * @return the sides
 */
static int circle_segments(float radius) {
    return (int)SDL_clamp(6 + SDL_sqrtf(radius * transform_size()) * 4.6f, 10, 128);
}

/** @brief Draws an ellipse. */
void draw_ellipse(float x, float y, float radius_x, float radius_y, Color color) {
    Vec2 t[128];
    int n = circle_segments(SDL_max(radius_x, radius_y));
    for (int i = 0; i < n; i++) {
        t[i] =
            transform_point((Vec2){x + radius_x * SDL_cosf(2 * PI * i / n), y + radius_y * SDL_sinf(2 * PI * i / n)});
    }
    fill_pixels(t, n, color);
}

/** @brief Draws a circle. */
void draw_circle(float x, float y, float radius, Color color) {
    if (radius > 0) {
        draw_ellipse(x, y, radius, radius, color);
    }
}

/** @brief Draws a curved line with round ends. */
void draw_stroke(const Vec2 *points, int count, float thick, Color color) {
    if (count < 2 || !color.a) {
        return;
    }
    static Vec2 q[1024];
    count = SDL_min(count, 1024);
    for (int i = 0; i < count; i++) {
        q[i] = transform_point(points[i]);
    }
    float h = thick * transform_size() * .5f;
    Color z = color;
    z.a = 0;
    Vec2 pl[4] = {0};
    for (int i = 0; i < count; i++) {
        Vec2 a = q[SDL_max(i - 1, 0)], b = q[SDL_min(i + 1, count - 1)];
        float dx = b.x - a.x, dy = b.y - a.y, l = SDL_sqrtf(dx * dx + dy * dy) + 1e-6f;
        Vec2 k = {-dy / l, dx / l}, o = q[i];
        Vec2 cu[4] = {{o.x + k.x * (h + .5f), o.y + k.y * (h + .5f)}, {o.x + k.x * (h - .5f), o.y + k.y * (h - .5f)},
            {o.x - k.x * (h - .5f), o.y - k.y * (h - .5f)}, {o.x - k.x * (h + .5f), o.y - k.y * (h + .5f)}};
        if (i) {
            add_quad(pl[0], cu[0], cu[1], pl[1], z, color);
            add_quad(pl[1], cu[1], cu[2], pl[2], color, color);
            add_quad(pl[2], cu[2], cu[3], pl[3], color, z);
        }
        memcpy(pl, cu, sizeof pl);
    }
    if (color.a > 250) {
        draw_circle(points[0].x, points[0].y, thick * .5f, color);
        draw_circle(points[count - 1].x, points[count - 1].y, thick * .5f, color);
    }
}

/** @brief Draws a straight line with round ends. */
void draw_line(float x0, float y0, float x1, float y1, float thick, Color color) {
    Vec2 points[2] = {{x0, y0}, {x1, y1}};
    draw_stroke(points, 2, thick, color);
}

/** @brief Draws a polygon with rounded corners. */
void draw_round_polygon(const Vec2 *points, int count, float thick, Color color) {
    draw_polygon(points, count, color);
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        draw_line(points[i].x, points[i].y, points[j].x, points[j].y, thick, color);
    }
}

/** @brief Draws a ring. */
void draw_ring(float x, float y, float radius, float thick, Color color) {
    Vec2 points[130];
    int count = circle_segments(radius);
    for (int i = 0; i <= count; i++) {
        points[i] = (Vec2){x + radius * SDL_cosf(2 * PI * i / count), y + radius * SDL_sinf(2 * PI * i / count)};
    }
    draw_stroke(points, count + 1, thick, color);
}

/** @brief Draws a rectangle with rounded corners. */
void draw_rect(float x, float y, float width, float height, float radius, Color color) {
    if (width <= 0 || height <= 0) {
        return;
    }
    radius = SDL_min(radius, SDL_min(width, height) * .5f);
    if (radius <= 0) {
        Vec2 p[4] = {{x, y}, {x + width, y}, {x + width, y + height}, {x, y + height}};
        draw_polygon(p, 4, color);
        return;
    }
    Vec2 t[132];
    int k = SDL_clamp(circle_segments(radius) / 4, 3, 32), n = 0;
    const float cx[4] = {x + width - radius, x + radius, x + radius, x + width - radius},
                cy[4] = {y + height - radius, y + height - radius, y + radius, y + radius};
    for (int q = 0; q < 4; q++) {
        for (int i = 0; i <= k; i++) {
            float a = PI * .5f * (q + (float)i / k);
            t[n++] = (Vec2){cx[q] + radius * SDL_cosf(a), cy[q] + radius * SDL_sinf(a)};
        }
    }
    draw_polygon(t, n, color);
}

/** @brief The point that is this far from another one, in a direction, in pixels. */
static Vec2 way_from(float x, float y, Vec2 way, float far) {
    return transform_point((Vec2){x + way.x * far, y + way.y * far});
}

/** @brief Covers the whole screen except a circle. */
void draw_hole(float x, float y, float radius, Color color) {
    const int sides = 96;
    float outside = 4000; // further than any corner of the screen
    Color clear = color;
    clear.a = 0;
    radius = SDL_max(radius, 0);
    float edge = .7f / pixels_per_unit;
    for (int i = 0; i < sides; i++) {
        float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides;
        Vec2 from = {SDL_cosf(a), SDL_sinf(a)}, to = {SDL_cosf(b), SDL_sinf(b)};
        add_quad(way_from(x, y, from, radius + edge), way_from(x, y, to, radius + edge), way_from(x, y, to, outside),
            way_from(x, y, from, outside), color, color);
        add_quad(way_from(x, y, from, radius - edge), way_from(x, y, to, radius - edge),
            way_from(x, y, to, radius + edge), way_from(x, y, from, radius + edge), clear, color);
    }
}

/** @brief Draws a rectangle with hard edges, snapped to the pixel. */
void draw_sharp_rect(float x, float y, float width, float height, Color color) {
    Vec2 a = transform_point((Vec2){x, y}), b = transform_point((Vec2){x + width, y + height});
    a.x = SDL_roundf(a.x);
    a.y = SDL_roundf(a.y);
    b.x = SDL_roundf(b.x);
    b.y = SDL_roundf(b.y);
    add_quad(a, (Vec2){b.x, a.y}, b, (Vec2){a.x, b.y}, color, color);
}

/** @brief Draws a rectangle without its corners: three rectangles that do not touch each other's place. */
void draw_pixel_rect(float x, float y, float width, float height, float step, Color color) {
    draw_sharp_rect(x + step, y, width - 2 * step, step, color);
    draw_sharp_rect(x, y + step, width, height - 2 * step, color);
    draw_sharp_rect(x + step, y + height - step, width - 2 * step, step, color);
}
