// A drawing, painted in blue on glazed tiles of 80 units.

vec3 over_white(vec4 c) {
    return c.rgb + vec3(1.0, 1.0, 1.0) * (1.0 - c.a);
}

float lum(vec2 at) {
    return brightness(over_white(picture(at)));
}

// how much the picture changes here: its edges
float edges(vec2 at, float far) {
    vec2 p = vec2(far / SIZE.x, far / SIZE.y);
    float x = lum(at + vec2(p.x, 0.0)) - lum(at - vec2(p.x, 0.0)),
          y = lum(at + vec2(0.0, p.y)) - lum(at - vec2(0.0, p.y));
    return sqrt(x * x + y * y);
}

// painted on glazed tiles, all of it in blue
vec4 tiles(vec2 at) {
    vec2 p = at * SIZE, tile = p / 80.0, cell = floor(tile), f = fract(tile);
    vec2 q = at + (vec2(chance(cell), chance(cell + 9.0)) - 0.5) * 2.6 / SIZE +
             (vec2(cloud(p / 9.0), cloud(p / 9.0 + 5.0)) - 0.5) * 2.2 / SIZE;
    vec3 from = over_white(picture(q));
    float dark = 1.0 - brightness(from), stroke = clamp(edges(q, 1.5) * 1.7, 0.0, 1.0);
    float wash = floor(dark * 5.0 + 0.35 * clouds(p / 20.0)) / 5.0;
    vec3 c = mix(vec3(0.965, 0.965, 0.94), vec3(0.11, 0.24, 0.56), clamp(wash * 0.95 + stroke * 0.5, 0.0, 1.0));
    float warm = clamp((from.r - from.b) * 1.7 - 0.62, 0.0, 1.0) * step(0.45, from.g);
    c = mix(c, vec3(0.95, 0.70, 0.20), warm * 0.85);
    vec2 side = min(f, 1.0 - f) * 80.0;
    float joint = smoothstep(0.6, 1.6, min(side.x, side.y));
    c *= 0.955 + 0.07 * chance(cell + 3.0);
    c += (smoothstep(5.0, 1.5, min(f.x, f.y) * 80.0) * 0.08 -
          smoothstep(5.0, 1.5, min(1.0 - f.x, 1.0 - f.y) * 80.0) * 0.08);
    c += 0.05 * smoothstep(0.55, 0.9, cloud(p / 150.0 + 3.0));
    return vec4(mix(vec3(0.72, 0.69, 0.62), c, joint), 1.0);
}

vec4 own_effect(int which, vec2 at) {
    return tiles(at);
}
