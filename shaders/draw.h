// The effects of an image. They come here after `image_at()` and `image_near()`, which read its texture, and after what look.h says.
// Colours arrive multiplied by how much they cover, and leave in the same way.

// the numbers of Effect, in src/graphics/images.h
#define SHINE 1.0
#define HOLO 2.0
#define FOIL 3.0
#define DISSOLVE 4.0
#define GLOW 5.0
#define OUTLINE 6.0
#define FLASH 7.0
#define GRAY 8.0
#define WAVE 9.0

// how much of the texture goes by while crossing all of the image, in one direction: what changes more from a pixel to the next says it best
float crossed(float u_x, float u_y, float at_x, float at_y) {
    return abs(at_x) > abs(at_y) ? u_x / at_x : u_y / (abs(at_y) > 0.0 ? at_y : 1.0);
}

// Where to read a drawing whose pixels are seen as squares. They are all equally wide at any size: if one ends in the middle of a pixel of the
// screen, that one is a mixture of both. Without this, some would be 4 wide and others 5. And never out of its part of the texture.
vec2 squared(vec2 p, vec2 at) {
    vec2 read = p;
    if (rest.z > 0.5) {
        vec2 right = dFdx(p), down = dFdy(p), at_right = dFdx(at), at_down = dFdy(at);
        vec2 wide = (abs(right) + abs(down)) * rest.zw, all = vec2(crossed(right.x, down.x, at_right.x, at_down.x), crossed(right.y, down.y, at_right.y, at_down.y));
        vec2 from = p - at * all, low = min(from, from + all) * rest.zw + 0.5, high = max(from, from + all) * rest.zw - 0.5;
        vec2 place = p * rest.zw, seam = floor(place + 0.5);
        place = seam + clamp((place - seam) / max(wide, vec2(0.00001, 0.00001)), vec2(-0.5, -0.5), vec2(0.5, 0.5));
        read = clamp(place, low, max(high, low)) / rest.zw;
    }
    return read;
}

// The image at a place. The texture of pixel art is read directly, without mixing its pixels, because GLOW and OUTLINE read it 64 times, and
// without a graphics card that is what takes longest. So here, where two of them can meet, they are mixed by hand.
vec4 image_mixed(vec2 p) {
    vec4 c = image_at(p);
    if (rest.z > 0.5) {
        vec2 place = p * rest.zw - 0.5, first = floor(place), much = place - first;
        vec2 from = (first + 0.5) / rest.zw, to = (first + 1.5) / rest.zw;
        vec4 top = mix(image_near(from), image_near(vec2(to.x, from.y)), much.x), low = mix(image_near(vec2(from.x, to.y)), image_near(to), much.x);
        c = mix(top, low, much.y);
    }
    return c;
}

// the middle of the pixel in which it is, for what moves the image: then nothing is mixed
vec2 whole(vec2 p) { return rest.z < 0.5 ? p : (floor(p * rest.zw) + 0.5) / rest.zw; }

bool is(float effect) { return abs(how.x - effect) < 0.5; }

// a number from 0 to 1 that looks like chance, always the same for the same place
float chance(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// the same, but soft from one place to the next
float cloud(vec2 p) {
    vec2 cell = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float top = mix(chance(cell), chance(cell + vec2(1.0, 0.0)), f.x);
    float low = mix(chance(cell + vec2(0.0, 1.0)), chance(cell + vec2(1.0, 1.0)), f.x);
    return mix(top, low, f.y);
}

// clouds with big and small detail. Each size is turned a bit more, so that the squares of cloud() are not noticed
float clouds(vec2 p) {
    vec2 q = vec2(p.x * 0.8 - p.y * 0.6, p.x * 0.6 + p.y * 0.8);
    q += (vec2(cloud(q * 0.9 + 4.7), cloud(q * 0.9 + 19.1)) - 0.5) * 1.6;
    vec2 r = vec2(q.x * 0.5 - q.y * 0.87, q.x * 0.87 + q.y * 0.5);
    float c = cloud(q) * 0.55 + cloud(r * 2.1 + 7.3) * 0.3 + cloud(q * 4.3 + 3.1) * 0.15;
    return clamp((c - 0.5) * 1.8 + 0.5, 0.0, 1.0); // without this, nearly all of them are about the same
}

// a colour of the rainbow, which goes round every time that t grows by 1
vec3 rainbow(float t) { return 0.5 + 0.5 * cos(6.28318 * (t + vec3(0.0, 0.33, 0.67))); }

float brightness(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

// how much of a pixel is inside of the image: its edge fades in one pixel
float edge(vec2 at, vec2 pixel) {
    vec2 far = min(at, 1.0 - at) / max(pixel, vec2(0.00001, 0.00001));
    return clamp(min(far.x, far.y) + 0.5, 0.0, 1.0);
}

// how much the image covers at a place, and nothing outside of it
float covers(vec2 at, vec2 pixel) { return image_near(mix(part.xy, part.zw, at)).a * edge(at, pixel); }

// light or a line that follows the shape of the image: it looks around for it, in circles
vec4 around(vec2 at, vec2 pixel, vec4 image) {
    float most = 0.0, sum = 0.0, weight = 0.0;
    for (int ring = 1; ring <= 4; ring++) {
        float far = float(ring) / 4.0;
        for (int k = 0; k < 16; k++) {
            float angle = (float(k) + 0.5 * float(ring)) * 0.392699;
            float a = covers(at + vec2(cos(angle), sin(angle)) * far * rest.y / shape.xy, pixel);
            most = max(most, a);
            sum += a * (1.25 - far);
            weight += 1.25 - far;
        }
    }
    float light = is(OUTLINE) ? most : pow(max(sum / weight, 0.0), 0.8) * 1.15;
    light = clamp(light * how.y, 0.0, 1.0) * tone.a;
    return image + vec4(tone.rgb * light, light) * (1.0 - image.a);
}

// printed foil: bands of the rainbow that slide when it is tilted, fine lines, and sparks here and there
vec3 holo(vec3 c, vec2 at) {
    float t = how.z * 0.06 + how.w, slide = shape.z * 1.4 + shape.w * 1.0;
    float bend = sin(at.y * 7.0 + how.z * 0.7 + shape.w * 5.0) * 0.05 + cloud(at * 3.0 + how.w) * 0.25;
    float band = at.x * 0.8 + at.y * 0.55 + slide + t + bend;
    vec3 colour = rainbow(band * 1.5);
    float fine = 0.86 + 0.14 * sin((at.x * shape.x + at.y * shape.y) * 0.9);
    float ray = pow(max(0.5 + 0.5 * sin(band * 9.0), 0.0), 6.0);
    vec2 place = at * shape.xy / 13.0, cell = floor(place), f = abs(fract(place) - 0.5);
    float star = max(1.0 - (f.x + f.y) * 3.4, 0.0) + max(0.03 / (f.x * f.y * 60.0 + 0.03) - (f.x + f.y) * 2.2, 0.0);
    float spark = step(0.8, chance(cell + 3.0)) * star * pow(max(0.5 + 0.5 * sin(chance(cell) * 40.0 + slide * 14.0 + how.z * 1.3), 0.0), 6.0);
    vec3 lit = 1.0 - (1.0 - c * 0.86) * (1.0 - colour * (0.34 + 0.22 * brightness(c)) * fine);
    return lit + 0.16 * ray * (0.4 + 0.6 * colour) + 0.9 * spark;
}

// metal: it is dark and bright by bands, like something polished that reflects what is around
vec3 foil(vec3 c, vec2 at) {
    float slide = shape.z * 1.8 + shape.w * 1.3, t = how.z * 0.05 + how.w;
    float band = at.x * 0.7 + at.y * 0.9 + slide + t;
    float shine = 0.5 + 0.3 * sin(band * 6.28318) + 0.2 * sin(band * 15.7 + 1.3);
    shine += 0.05 * (chance(floor(at * shape.xy * vec2(0.25, 2.0))) - 0.5);
    float light = brightness(c);
    vec3 metal = tone.rgb * (0.25 + 0.95 * shine) * (0.35 + 0.8 * light) + pow(max(shine, 0.0), 7.0) * 0.55;
    return metal;
}

// what is left when it has burnt this much, with embers on its edge
vec4 dissolve(vec4 image, vec2 at) {
    float grain = clouds(at * shape.xy / 26.0 + how.w * 9.7);
    float left = grain - (how.y * 1.24 - 0.12);
    float ember = smoothstep(0.13, 0.0, left) * step(0.001, how.y);
    float stays = smoothstep(0.0, 0.012, left);
    vec3 c = mix(image.rgb, tone.rgb * image.a, clamp(ember * 1.2, 0.0, 1.0)) + pow(max(ember, 0.0), 5.0) * image.a * 0.5;
    return vec4(c, image.a) * stays;
}

// a band of light that crosses it
vec3 shine(vec3 c, vec2 at) {
    float centre = mix(-0.45, 1.45, how.y), here = at.x + (at.y - 0.5) * 0.35;
    float band = smoothstep(0.2, 0.0, abs(here - centre)) * 0.55 + smoothstep(0.035, 0.0, abs(here - centre - 0.25)) * 0.3;
    return 1.0 - (1.0 - c) * (1.0 - tone.rgb * band * tone.a);
}

// the effects that only change the colour of each pixel
vec3 painted(vec3 c, vec2 at) {
    if (is(SHINE)) {
        c = shine(c, at);
    } else if (is(HOLO)) {
        c = mix(c, holo(c, at), how.y);
    } else if (is(FOIL)) {
        c = mix(c, foil(c, at), how.y);
    } else if (is(FLASH)) {
        c = mix(c, tone.rgb, clamp(how.y, 0.0, 1.0));
    } else if (is(GRAY)) {
        float light = brightness(c);
        c = mix(c, vec3(light, light, light), clamp(how.y, 0.0, 1.0));
    }
    return c;
}

#ifdef OWN
// The effects of a game, which come in its own file: see "Effects of your own" in docs/guide.md. This is what it can use.
#define AMOUNT how.y
#define SECONDS how.z
#define SEED how.w
#define COLOR tone
#define SIZE shape.xy

// the image at a place, from 0, 0 to 1, 1; out of it there is nothing. Its colours come multiplied by how much they cover
vec4 picture(vec2 at) {
    vec2 inside = step(vec2(0.0, 0.0), at) * step(at, vec2(1.0, 1.0));
    return image_near(mix(part.xy, part.zw, clamp(at, 0.0, 1.0))) * inside.x * inside.y;
}
#include "own_effects.h"
#endif

// an image with its effect. `at` is where: 0, 0 is its top left corner, and 1, 1 the opposite one
vec4 with_effect(vec2 in_texture, vec2 at, vec2 pixel) {
#ifdef OWN
    return own_effect(int(how.x - 99.5), at) * edge(at, pixel);
#else
    vec2 place = squared(in_texture, at);
    if (is(WAVE)) {
        float t = how.z * 3.0 + how.w * 6.0;
        at.y += sin(at.x * 6.0 + t) * 0.045 * how.y * at.x;
        at.x += sin(at.y * 5.0 + t * 0.8) * 0.012 * how.y;
        place = whole(mix(part.xy, part.zw, at));
    }
    vec4 image = image_mixed(place) * edge(at, pixel);
    vec4 result = image;
    if (is(GLOW) || is(OUTLINE)) {
        result = around(at, pixel, image);
    } else if (is(DISSOLVE)) {
        result = dissolve(image, at);
    } else {
        result = vec4(clamp(painted(image.rgb / max(image.a, 0.0001), at), 0.0, 1.0) * image.a, image.a);
    }
    return result;
#endif
}
