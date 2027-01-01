// What each image looks like: the struct Look of src/graphics/inside.h, in the same order.
    vec4 part;        // the part of the texture that it is: left, top, right, bottom
    vec4 tone;        // colour of the effect
    vec4 how;         // which effect, how much, seconds, and a number so that two are not the same
    vec4 shape;       // width and height in design units, and how it is tilted
    vec4 rest;        // is it an image?, how far GLOW and OUTLINE go, and how many pixels its texture has, if they are seen as squares
