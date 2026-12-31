// The effects of the whole screen. They come after `first()` and `second()`, which read its two textures, and after screen_look.h.

float chance(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// a copy of half the size: each pixel is the average of what is around, and whatever is not bright gives no light
vec4 smaller(vec2 at) {
    vec2 px = 1.0 / job.yz;
    vec3 c = first(at).rgb * 4.0;
    c += first(at + px * vec2(-1.0, -1.0)).rgb + first(at + px * vec2(1.0, -1.0)).rgb;
    c += first(at + px * vec2(-1.0, 1.0)).rgb + first(at + px * vec2(1.0, 1.0)).rgb;
    c /= 8.0;
    float most = max(c.r, max(c.g, c.b));
    c *= film.w > 0.0 ? smoothstep(film.w, min(film.w + 0.3, 1.01), most) : 1.0;
    return vec4(c, 1.0);
}

// and one of twice the size, softened
vec4 bigger(vec2 at) {
    vec2 px = 1.0 / job.yz;
    vec3 c = first(at + px * vec2(-1.0, 0.0)).rgb + first(at + px * vec2(1.0, 0.0)).rgb;
    c += first(at + px * vec2(0.0, -1.0)).rgb + first(at + px * vec2(0.0, 1.0)).rgb;
    c += 2.0 * (first(at + px * vec2(-0.5, -0.5)).rgb + first(at + px * vec2(0.5, -0.5)).rgb);
    c += 2.0 * (first(at + px * vec2(-0.5, 0.5)).rgb + first(at + px * vec2(0.5, 0.5)).rgb);
    return vec4(c / 12.0 * (film.z > 0.0 ? 1.0 : 0.7), 1.0); // the light is added up: each step gives a little less
}

// what is seen through a curved glass: gfx_from_window(), in src/graphics/screen.c, has to do the same for the mouse
vec2 through_glass(vec2 at) {
    vec2 c = at * 2.0 - 1.0;
    c += c * c.yx * c.yx * vec2(0.035, 0.055) * glass.x;
    return c * 0.5 + 0.5;
}

// the picture, with all the effects
vec4 finish(vec2 at) {
    vec2 p = through_glass(at), from_middle = p - 0.5;
    vec2 q = p + moved.xy, apart = from_middle * glass.z * 0.009;
    vec3 c = vec3(first(q + apart).r, first(q).g, first(q - apart).b);
    if (film.z > 0.0) { // out of focus
        c = mix(c, second(q).rgb, smoothstep(0.0, 0.6, film.z));
    } else if (glass.w > 0.0) {
        vec3 light = clamp(second(q).rgb * glass.w * 0.6, 0.0, 1.0);
        c = 1.0 - (1.0 - c) * (1.0 - light); // it lights up what is dark, and what is bright does not burn
    }
    if (glass.y > 0.0) { // 360 lines, whatever the size of the window
        float line_ = 0.5 + 0.5 * cos(p.y * 360.0 * 6.28318);
        c *= mix(1.0, 0.72 + 0.42 * line_, glass.y);
    }
    float far = length(from_middle * vec2(1.15, 1.0)) * 1.42;
    c *= 1.0 - film.x * smoothstep(0.55, 1.15, far) * 0.75;
    c += (chance(floor(at * job.yz / 1.5) + fract(job.w * 7.0) * 61.0) - 0.5) * film.y * 0.16;
    if (glass.x > 0.0) { // outside of the glass there is nothing
        vec2 border = min(p, 1.0 - p) * job.yz;
        c *= clamp(min(border.x, border.y) * 0.5 + 0.5, 0.0, 1.0);
    }
    return vec4(clamp(c, 0.0, 1.0), 1.0);
}

vec4 screen(vec2 at) {
    vec4 result = vec4(0.0, 0.0, 0.0, 1.0);
    if (job.x > 1.5) {
        result = bigger(at);
    } else if (job.x > 0.5) {
        result = smaller(at);
    } else {
        result = finish(at);
    }
    return result;
}
