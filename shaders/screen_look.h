// How much there is of each effect: the struct ScreenLook of src/graphics/screen.c, in the same order.
    vec4 job;         // what to do, width and height of what is read, and seconds
    vec4 glass;       // curve, lines, split and bloom
    vec4 film;        // corners, grain, blur, and from how bright there is light
    vec4 moved;       // how far the picture is from its place
