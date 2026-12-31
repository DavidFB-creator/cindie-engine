// What is the same for all of a scene: the struct Scene of modules/space/space.c, in the same order.
vec4 seen_x; // each row, by a place, gives where it is seen
vec4 seen_y;
vec4 seen_z;
vec4 seen_w;
vec4 shade_x; // the same, from the sun
vec4 shade_y;
vec4 shade_z; // and in w, how much of the picture of the shadows a pixel of it is; 0 if there are none
vec4 eye; // where one looks from
vec4 sun; // which way its light comes from
vec4 sunlight; // its colour
vec4 skylight; // the light from above
vec4 groundlight; // and from the ground
vec4 fog; // its colour, and in w, where it starts
vec4 rest; // where the fog ends, and how many lamps
vec4 lamps[8]; // where each one is, and in w, how far it gets
vec4 lights[8]; // its colour
