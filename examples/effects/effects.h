// The effects of this example, written once for Direct3D and for Vulkan: see "Effects of your own" in docs/guide.md.

// seen through water: what is behind moves, and light runs over it
vec4 water(vec2 at) {
    float wave = sin(at.y * 22.0 + SECONDS * 3.1) + sin(at.x * 17.0 - SECONDS * 2.3 + at.y * 9.0);
    vec4 c = picture(at + vec2(wave * 0.012, sin(at.x * 14.0 + SECONDS * 2.0) * 0.010) * AMOUNT);
    float light = pow(clouds(at * SIZE / 34.0 + vec2(SECONDS * 0.35, SECONDS * -0.2)), 5.0);
    c.rgb = mix(c.rgb, c.rgb * vec3(0.55, 0.85, 1.0), AMOUNT);
    return c + vec4(0.75, 0.95, 1.0, 0.0) * light * c.a * AMOUNT * 0.8;
}

// a bad signal: strips that slip, with their colours apart
vec4 signal(vec2 at) {
    float moment = floor(SECONDS * 9.0), strip = floor(at.y * 14.0);
    float slips =
        step(0.72, chance(vec2(strip, moment) + SEED)) * (chance(vec2(moment, strip * 3.1)) - 0.5) * 0.3 * AMOUNT;
    vec4 middle = picture(at + vec2(slips, 0.0)), left = picture(at + vec2(slips + 0.025 * AMOUNT, 0.0)),
         right = picture(at + vec2(slips - 0.025 * AMOUNT, 0.0));
    float covers = max(middle.a, max(left.a, right.a));
    vec3 c = vec3(left.r, middle.g, right.b) * (0.86 + 0.14 * sin(at.y * SIZE.y * 1.6));
    return vec4(c, covers);
}

vec4 own_effect(int which, vec2 at) {
    vec4 c = vec4(0.0, 0.0, 0.0, 0.0);
    if (which == 0) {
        c = water(at);
    } else {
        c = signal(at);
    }
    return c;
}
