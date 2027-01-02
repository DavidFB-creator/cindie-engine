/**
 * @file model.c
 * @brief Shapes that come from a file: those in .obj, which is only text.
 *
 * Nothing in the file is believed: a face that asks for a corner that does not exist is left out.
 */
#include "platform/asset.h"
#include "space/inside.h"

/** The most colours in a model. */
#define MAX_COLORS 256
/** The longest name in a file. */
#define NAME 128

/** @brief A list of numbers that grows. */
typedef struct {
    float *all; ///< one after the other
    int count; ///< how many
    int room; ///< for how many there is memory
} Numbers;

/** @brief A colour of the .mtl. */
typedef struct {
    char name[NAME]; ///< what the faces call it
    Color color; ///< which one it is
} Named;

/** @brief All that is read of a model. */
typedef struct {
    Numbers at; ///< places, with its colour: six for each one
    Numbers out; ///< which way they look: three
    Numbers in_image; ///< where they are in the image: two
    Named colors[MAX_COLORS]; ///< those of the .mtl
    int color_count; ///< how many
    Color color; ///< the one in use
    Corners corners; ///< what comes out
} Model;

/** @brief Adds some numbers of a line, or what is usual for those that it does not have. */
static void add_numbers(Numbers *to, const char *line, const float *usual, int count) {
    if (to->count + count > to->room) {
        int room = to->room ? to->room * 2 : 1024;
        float *more = SDL_realloc(to->all, (size_t)room * sizeof *more);
        if (!more) {
            return;
        }
        to->all = more;
        to->room = room;
    }
    for (int i = 0; i < count; i++) {
        char *end;
        float number = (float)SDL_strtod(line, &end);
        bool good = end != line && number > -1e6f && number < 1e6f;
        to->all[to->count++] = good ? number : usual[i];
        line = end;
    }
}

/** @brief Which one a number of a face means: from 1, or backwards from the last one. -1 if there is no such one. */
static int which(long number, const Numbers *of, int each) {
    long count = of->count / each, i = number < 0 ? count + number : number - 1;
    return i >= 0 && i < count ? (int)i : -1;
}

/** @brief A number of a corner, which can be missing: then what comes after the space is another corner, and not it. */
static long number_after(char *from, char **end) {
    *end = from;
    return *from == ' ' || *from == '\t' || *from == '/' ? 0 : SDL_strtol(from, end, 10);
}

/** @brief Reads a corner of a face, such as 3/1/2 or 3//2. False if it is not good. */
static bool read_corner(Model *m, char **line, SpaceCorner *out, bool *looks) {
    char *end;
    int at = which(SDL_strtol(*line, &end, 10), &m->at, 6), in_image = -1, facing = -1;
    if (end == *line) {
        return false;
    }
    if (*end == '/') {
        in_image = which(number_after(end + 1, &end), &m->in_image, 2);
        if (*end == '/') {
            facing = which(number_after(end + 1, &end), &m->out, 3);
        }
    }
    *line = end;
    *out = (SpaceCorner){.color = m->color};
    if (at >= 0) {
        const float *p = &m->at.all[at * 6];
        out->at = (Vec3){p[0], p[1], p[2]};
        out->color.r = (Uint8)((float)out->color.r * SDL_clamp(p[3], 0.f, 1.f));
        out->color.g = (Uint8)((float)out->color.g * SDL_clamp(p[4], 0.f, 1.f));
        out->color.b = (Uint8)((float)out->color.b * SDL_clamp(p[5], 0.f, 1.f));
    }
    if (in_image >= 0) { // there, it is measured from the bottom
        out->in_image = (Vec2){m->in_image.all[in_image * 2], 1 - m->in_image.all[in_image * 2 + 1]};
    }
    if (facing >= 0) {
        const float *p = &m->out.all[facing * 3];
        out->out = (Vec3){p[0], p[1], p[2]};
    }
    if (vec3_length(out->out) < 1e-6f) { // it does not say where it looks, or nowhere
        *looks = false;
    }
    return at >= 0;
}

/** @brief Reads a face, and cuts it in triangles. */
static void read_face(Model *m, char *line) {
    SpaceCorner first = {0}, last = {0}, now;
    bool looks = true;
    const int before = m->corners.count;
    for (int i = 0;; i++) {
        while (*line == ' ' || *line == '\t') {
            line++;
        }
        if (!*line) {
            return;
        }
        if (!read_corner(m, &line, &now, &looks)) {
            m->corners.count = before; // with a corner that is not there, all of the face is left out
            return;
        }
        if (i == 0) {
            first = now;
        } else if (i >= 2 && looks) {
            corners_add(&m->corners, first);
            corners_add(&m->corners, last);
            corners_add(&m->corners, now);
        } else if (i >= 2) {
            corners_flat(&m->corners, first, last, now);
        }
        last = now;
    }
}

/** @brief Does the line start with this word? Then, what comes after. */
static char *after(char *line, const char *word) {
    size_t n = SDL_strlen(word);
    if (SDL_strncmp(line, word, n) != 0 || (line[n] != ' ' && line[n] != '\t')) {
        return NULL;
    }
    line += n;
    while (*line == ' ' || *line == '\t') {
        line++;
    }
    return line;
}

/** @brief Reads the colours, which are in another file next to it. */
static void read_colors(Model *m, const char *model, const char *name) {
    char path[NAME * 2];
    const char *folder = SDL_strrchr(model, '/');
    SDL_snprintf(path, sizeof path, "%.*s%s", folder ? (int)(folder + 1 - model) : 0, model, name);
    char *file = asset_load(path, NULL), *rest = file, *line;
    while (file && (line = SDL_strtok_r(rest, "\r\n", &rest))) {
        char *what;
        if ((what = after(line, "newmtl")) && m->color_count == MAX_COLORS) {
            break; // the ones that come are left without their colour, and the ones that there are keep theirs
        }
        if (what) {
            Named *c = &m->colors[m->color_count++];
            SDL_strlcpy(c->name, what, sizeof c->name);
            c->color = COLOR_WHITE;
        } else if ((what = after(line, "Kd")) && m->color_count) {
            Numbers n = {0};
            add_numbers(&n, what, (const float[]){1, 1, 1}, 3);
            if (n.count == 3) { // they are written as light, and here a colour is as it is seen
                m->colors[m->color_count - 1].color = (Color){(Uint8)(SDL_sqrtf(SDL_clamp(n.all[0], 0.f, 1.f)) * 255),
                    (Uint8)(SDL_sqrtf(SDL_clamp(n.all[1], 0.f, 1.f)) * 255),
                    (Uint8)(SDL_sqrtf(SDL_clamp(n.all[2], 0.f, 1.f)) * 255), 255};
            }
            SDL_free(n.all);
        }
    }
    SDL_free(file);
}

/** @brief Changes to the colour that has this name. */
static void use_color(Model *m, const char *name) {
    m->color = COLOR_WHITE;
    for (int i = 0; i < m->color_count; i++) {
        if (SDL_strcmp(m->colors[i].name, name) == 0) {
            m->color = m->colors[i].color;
        }
    }
}

/** @brief A shape of assets. */
Mesh mesh_load(const char *name) {
    char *file = asset_load(name, NULL), *rest = file, *line;
    Model *m = file ? SDL_calloc(1, sizeof *m) : NULL;
    if (!m) {
        SDL_Log("There is no model %s", name);
        SDL_free(file);
        return (Mesh){0};
    }
    m->color = COLOR_WHITE;
    while ((line = SDL_strtok_r(rest, "\r\n", &rest))) {
        char *what;
        while (*line == ' ' || *line == '\t') {
            line++;
        }
        if ((what = after(line, "v"))) {
            add_numbers(&m->at, what, (const float[]){0, 0, 0, 1, 1, 1}, 6);
        } else if ((what = after(line, "vn"))) {
            add_numbers(&m->out, what, (const float[]){0, 1, 0}, 3);
        } else if ((what = after(line, "vt"))) {
            add_numbers(&m->in_image, what, (const float[]){0, 0}, 2);
        } else if ((what = after(line, "f"))) {
            read_face(m, what);
        } else if ((what = after(line, "usemtl"))) {
            use_color(m, what);
        } else if ((what = after(line, "mtllib"))) {
            read_colors(m, name, what);
        }
    }
    if (!m->corners.count) {
        SDL_Log("%s has nothing that can be drawn: it has to be an .obj", name);
    }
    Mesh made = corners_done(&m->corners);
    SDL_free(m->at.all);
    SDL_free(m->out.all);
    SDL_free(m->in_image.all);
    SDL_free(m);
    SDL_free(file);
    return made;
}
