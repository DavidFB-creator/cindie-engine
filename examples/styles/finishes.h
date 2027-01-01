// What goes over the whole picture in some of the styles: how it was printed, painted or modelled.

vec3 over_white(vec4 c) {
    return c.rgb + vec3(1.0, 1.0, 1.0) * (1.0 - c.a);
}

vec3 drawn(vec2 at) {
    return over_white(picture(at));
}

// how much the picture changes here: its edges
float edges(vec2 at, float far) {
    vec2 p = vec2(far / SIZE.x, far / SIZE.y);
    float x = brightness(drawn(at + vec2(p.x, 0.0))) - brightness(drawn(at - vec2(p.x, 0.0))),
          y = brightness(drawn(at + vec2(0.0, p.y))) - brightness(drawn(at - vec2(0.0, p.y)));
    return sqrt(x * x + y * y);
}

// dots of a printer: the more ink, the bigger
float dots(vec2 p, float angle, float apart, float much) {
    vec2 q = vec2(p.x * cos(angle) - p.y * sin(angle), p.x * sin(angle) + p.y * cos(angle)) / apart;
    return smoothstep(0.06, -0.06, length(fract(q) - 0.5) - 0.72 * sqrt(clamp(much, 0.0, 1.0)));
}

// what moves a point a bit, as a hand that is not sure
vec2 shaky(vec2 p, float wide, float far) {
    return (vec2(cloud(p / wide), cloud(p / wide + 31.0)) - 0.5) * far / SIZE;
}

// two inks and a bit of yellow, that do not quite fit, and the paper under them
vec4 press(vec2 at) {
    vec2 p = at * SIZE;
    vec3 a = drawn(at + vec2(1.6, -1.2) / SIZE), b = drawn(at - vec2(1.4, -1.0) / SIZE);
    float green = clamp((1.0 - b.r) * 1.25 - 0.06, 0.0, 1.0),
          red = clamp((1.0 - a.g - (1.0 - a.r) * 0.85) * 1.55 - 0.13, 0.0, 1.0);
    float rough = 0.86 + 0.14 * clouds(p / 3.0) - 0.10 * step(0.93, chance(floor(p / 1.5)));
    vec3 c = vec3(0.957, 0.89, 0.75), none = vec3(1.0, 1.0, 1.0);
    c *= mix(none, vec3(0.82, 0.22, 0.16), (red > 0.62 ? 1.0 : dots(p, 0.26, 5.0, red)) * rough);
    c *= mix(none, vec3(0.13, 0.34, 0.31), (green > 0.70 ? 1.0 : dots(p, 1.31, 5.0, green * 0.95)) * rough);
    return vec4(c, 1.0);
}

// it runs a bit out of its lines, and dries darker at the edge
vec4 water(vec2 at) {
    vec2 p = at * SIZE, q = at + shaky(p, 34.0, 9.0) + shaky(p, 7.0, 3.0);
    vec3 c = drawn(q);
    c = mix(c, vec3(1.0, 1.0, 1.0), 0.10 + 0.34 * clouds(p / 46.0));
    c -= (1.0 - c) * clamp(edges(q, 2.2) * 1.1, 0.0, 0.55);
    c *= 0.955 + 0.06 * (cloud(p / 1.7) * 0.6 + cloud(p / 3.1) * 0.4);
    vec2 far = abs(at - 0.5) * 2.0;
    float rim = smoothstep(0.97, 0.86, max(far.x, far.y) + (cloud(p / 30.0) - 0.5) * 0.09);
    return vec4(mix(vec3(0.965, 0.937, 0.886), c, rim), 1.0);
}

// painted in blue on glazed tiles of 80 units
vec4 glaze(vec2 at) {
    vec2 p = at * SIZE, tile = p / 80.0, cell = floor(tile), f = fract(tile);
    vec2 q = at + (vec2(chance(cell), chance(cell + 9.0)) - 0.5) * 2.6 / SIZE + shaky(p, 9.0, 2.2);
    vec3 from = drawn(q);
    float wash = floor((1.0 - brightness(from)) * 5.0 + 0.35 * clouds(p / 20.0)) / 5.0;
    float stroke = clamp(edges(q, 1.5) * 1.7, 0.0, 1.0);
    vec3 c = mix(vec3(0.965, 0.965, 0.94), vec3(0.11, 0.24, 0.56), clamp(wash * 0.95 + stroke * 0.5, 0.0, 1.0));
    c = mix(c, vec3(0.95, 0.70, 0.20), clamp((from.r - from.b) * 1.7 - 0.62, 0.0, 1.0) * step(0.45, from.g) * 0.85);
    c *= 0.955 + 0.07 * chance(cell + 3.0);
    vec2 side = min(f, 1.0 - f) * 80.0;
    c += 0.08 * (smoothstep(5.0, 1.5, min(f.x, f.y) * 80.0) - smoothstep(5.0, 1.5, min(1.0 - f.x, 1.0 - f.y) * 80.0));
    return vec4(mix(vec3(0.72, 0.69, 0.62), c, smoothstep(0.6, 1.6, min(side.x, side.y))), 1.0);
}

// a pen: lines for the shade, and only one colour
vec4 ink(vec2 at) {
    vec2 p = at * SIZE, q = at + shaky(p, 14.0, 3.4);
    vec3 from = drawn(q);
    float light = brightness(from), wave = (cloud(p / 24.0) - 0.5) * 0.35;
    float stroke = smoothstep(0.10, 0.34, edges(q, 1.2) * (0.75 + 0.6 * cloud(p / 11.0)));
    float one = smoothstep(0.30, 0.12, abs(fract((p.x + p.y) / 7.0 + wave) - 0.5)) * step(light, 0.60);
    float two = smoothstep(0.30, 0.12, abs(fract((p.x - p.y) / 7.0 + wave) - 0.5)) * step(light, 0.40);
    float black = max(max(stroke, one * 0.85), max(two * 0.9, step(light, 0.20)));
    float red = clamp((from.r - max(from.g, from.b)) * 3.2 - 0.9, 0.0, 1.0);
    vec3 c = mix(vec3(0.953, 0.925, 0.867), vec3(0.784, 0.22, 0.173), red) * (0.97 + 0.04 * cloud(p / 2.0));
    return vec4(mix(c, vec3(0.11, 0.10, 0.13), black * (1.0 - red * 0.65)), 1.0);
}

// where each of four by four points begins to be seen, so that two tones look like one between them
float weave(vec2 cell) {
    vec2 two = floor(fract(cell / 2.0) * 2.0), four = floor(fract(cell / 4.0) * 2.0);
    float small = two.x * 2.0 + two.y * 3.0 - two.x * two.y * 4.0;
    return (small * 4.0 + four.x * 2.0 + four.y * 3.0 - four.x * four.y * 4.0 + 0.5) / 16.0;
}

// big pixels, and few tones
vec4 pixels(vec2 at) {
    vec2 grid = SIZE / 4.0, cell = floor(at * grid);
    vec3 c = drawn((cell + 0.5) / grid);
    return vec4(floor(c * 8.0 + 0.5 + (weave(cell) - 0.5) * 0.3) / 8.0, 1.0);
}

// a cheap comic: the middle tones are dots, and black is black
vec4 comic(vec2 at) {
    vec2 p = at * SIZE;
    vec3 from = drawn(at);
    float light = brightness(from);
    float tone = step(0.30, light) * step(light, 0.74); // only the ones in the middle
    vec3 c = mix(from, mix(from, vec3(0.96, 0.92, 0.82), 0.34), dots(p, 0.785, 8.0, 0.34 * tone));
    return vec4(c * (0.97 + 0.04 * cloud(p / 2.0)), 1.0);
}

// only ink and paper, and one stamp
vec4 one_bit(vec2 at) {
    vec2 grid = SIZE / 3.0, cell = floor(at * grid);
    vec3 from = drawn((cell + 0.5) / grid);
    float light = brightness(from), green = from.g - from.r;
    float level = light > 0.84 ? 1.0 : light < 0.27 ? 0.0 : step(weave(cell), light);
    vec3 c = mix(vec3(0.173, 0.141, 0.251), vec3(0.949, 0.851, 0.827), level);
    return vec4(green > 0.2 ? vec3(0.059, 0.478, 0.353) : c, 1.0);
}

// lumps with thickness, and the marks of the fingers
vec4 clay(vec2 at) {
    vec2 p = at * SIZE, q = at + shaky(p, 26.0, 5.0);
    vec2 up = vec2(-3.0, -4.0) / SIZE;
    float bump = brightness(drawn(q - up)) - brightness(drawn(q + up)),
          soft = brightness(drawn(q - up * 0.5)) - brightness(drawn(q + up * 0.5));
    vec3 c = drawn(q);
    float prints = sin(length(fract(p / 130.0 + cloud(p / 200.0)) - 0.5) * 150.0) *
                   step(length(fract(p / 130.0 + cloud(p / 200.0)) - 0.5), 0.13);
    c *= 1.0 - 0.20 * clamp(abs(bump) * 1.6, 0.0, 1.0) * step(bump, 0.0);
    c += vec3(0.13, 0.12, 0.10) * clamp(soft * 2.0, 0.0, 1.0);
    c *= 0.95 + 0.07 * clouds(p / 16.0) + 0.025 * prints;
    return vec4(c, 1.0);
}

vec4 own_effect(int which, vec2 at) {
    vec4 c = vec4(0.0, 0.0, 0.0, 0.0);
    if (which == 0) {
        c = press(at);
    } else if (which == 1) {
        c = water(at);
    } else if (which == 2) {
        c = glaze(at);
    } else if (which == 3) {
        c = ink(at);
    } else if (which == 4) {
        c = pixels(at);
    } else if (which == 5) {
        c = comic(at);
    } else if (which == 6) {
        c = one_bit(at);
    } else {
        c = clay(at);
    }
    return c;
}
