// How a scene is seen. It comes after scene.h, thing.h, and `picture(p)` and `depth(p)`, which read the image of the thing and that of the shadows.
// Light is added up as it is in life, where twice as much is twice as much: colours are squared before, and the root is taken after.

vec3 placed(vec3 at) {
    return vec3(dot(place_x, vec4(at, 1.0)), dot(place_y, vec4(at, 1.0)), dot(place_z, vec4(at, 1.0)));
}

vec3 turned(vec3 out_) {
    return vec3(dot(facing_x.xyz, out_), dot(facing_y.xyz, out_), dot(facing_z.xyz, out_));
}

vec4 on_screen(vec3 at) {
    return vec4(
        dot(seen_x, vec4(at, 1.0)), dot(seen_y, vec4(at, 1.0)), dot(seen_z, vec4(at, 1.0)), dot(seen_w, vec4(at, 1.0)));
}

vec4 from_sun(vec3 at) {
    return vec4(dot(shade_x, vec4(at, 1.0)), dot(shade_y, vec4(at, 1.0)), dot(shade_z.xyz, at) + eye.w, 1.0);
}

#ifdef PIXELS
#ifndef METAL
#ifdef SHADE
#define shade_only 1.0
#else
#define shade_only 0.0
#endif
#endif
// how much of the sun gets to a place, from 0 to 1. It is looked at from a bit outside of the surface, or it would give shadow to itself
float sunny(vec3 at, vec3 out_) {
    float step_ = shade_z.w, light = 1.0;
    vec4 p = from_sun(at + out_ * sun.w);
    float edge = max(abs(p.x), abs(p.y));
    if (step_ > 0.0 && edge < 1.0 && p.z < 1.0) {
        vec2 pixel = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5) / step_ - 0.5, part = fract(pixel),
             first = (floor(pixel) + 0.5) * step_;
        light = 0.0;
        for (int y = -1; y <= 2;
            y++) { // sixteen places, and each one counts as much as it is near: the edge is soft, and without steps
            for (int x = -1; x <= 2; x++) {
                float wide = (x == -1     ? 1.0 - part.x
                                 : x == 2 ? part.x
                                          : 1.0) *
                             (y == -1     ? 1.0 - part.y
                                 : y == 2 ? part.y
                                          : 1.0);
                light += wide * (p.z - 0.0006 <= depth(first + vec2(float(x), float(y)) * step_) ? 1.0 : 0.0);
            }
        }
        light =
            mix(light / 9.0, 1.0, smoothstep(0.85, 1.0, edge)); // where there are no more, they do not end in a line
    }
    return light;
}

// is this place of the thing a hole in its image?
bool hole(vec2 in_image) {
    return finish.z > 0.5 && picture(in_image).a < 0.02 + shade_only * 0.48;
}

vec4 surface(vec3 at, vec3 out_, vec2 in_image, vec4 colour) {
    vec4 own = colour * tint;
    if (finish.z > 0.5) {
        vec4 seen = picture(in_image);
        own = vec4(own.rgb * seen.rgb / max(seen.a, 0.0001), own.a * seen.a);
    }
    vec3 base = own.rgb * own.rgb, n = normalize(out_), look = normalize(eye.xyz - at);
    float bright = max(dot(n, sun.xyz), 0.0);
    if (bright >
        0.0) { // what looks away from the sun does not have to be looked for in its shadows, which is what takes longest
        bright *= sunny(at, n);
    }
    vec3 light = sunlight.rgb * bright + mix(groundlight.rgb, skylight.rgb, n.y * 0.5 + 0.5);
    float polish = finish.x, sharp = 8.0 + polish * polish * 240.0;
    vec3 glint = vec3(0.0, 0.0, 0.0);
    if (polish > 0.0 && bright > 0.0) {
        glint = sunlight.rgb * bright * pow(max(dot(n, normalize(sun.xyz + look)), 0.0), sharp) * polish;
    }
    for (int i = 0; i < 8; i++) {
        vec3 way = lamps[i].xyz - at;
        float far = dot(way, way);
        if (float(i) < rest.y && far < lamps[i].w * lamps[i].w) {
            far = sqrt(far);
            float much = 1.0 - far / lamps[i].w;
            vec3 to = way / max(far, 0.0001);
            much *= much;
            light += lights[i].rgb * much * max(dot(n, to) * 0.85 + 0.15, 0.0) * 2.0;
            if (polish > 0.0) {
                glint += lights[i].rgb * much * pow(max(dot(n, normalize(to + look)), 0.0), sharp) * polish;
            }
        }
    }
    // what is seen from the side reflects the sky a little: it is what makes an edge stand out
    float side = pow(1.0 - max(dot(n, look), 0.0), 4.0);
    vec3 c = base * light + glint + skylight.rgb * side * (0.06 + 0.3 * polish);
    c = mix(c, base * 1.6, finish.y);
    c = c * (1.0 + c * 0.12) / (1.0 + c * 0.28); // what is very bright gets near white, and does not break
    if (rest.x > 0.0) {
        c = mix(c, fog.rgb, smoothstep(fog.w, rest.x, length(eye.xyz - at)));
    }
    return vec4(sqrt(max(c, vec3(0.0, 0.0, 0.0))) * own.a, own.a);
}
#endif
