// The numbers that every shader gets; the same as Globals in remaster.c.
// Positions are in the game's pixels, from the playfield's top left corner.
#ifndef SET
#define SET 3
#endif
layout(set = SET, binding = 0, std140) uniform Globals {
    vec4 size;          // of the HDR picture in pixels, and 1 / size
    vec4 field;         // width with both sides, height, width of one side, time in seconds
    vec4 atlasSize;     // 1 / size of the atlas in the game's pixels; z: isPlain; w: picture number
    vec4 sun;           // direction to it, strength
    vec4 ambient;       // colour; w: bump mapping
    vec4 pulse;         // the colour that the game changes all the time; w: shadows
    vec4 light;         // bloom, lights, emission, ray tracing
    vec4 lens;          // flares, god rays, chromatic aberration, heat haze
    vec4 film;          // grain, vignette, CRT, brown
    vec4 level;         // exposure, flash, lighter (EGA), saturation
    vec4 shake;         // x, y in game pixels; black bars; split position (0 to 1, < 0: none)
    vec4 flareAt;       // the brightest light: x, y, strength; w: is the picture scaled by FSR?
    vec4 screen;        // the whole picture: size in pixels, size in game pixels
    vec4 cover;         // box that shows the EGA's picture
    vec4 waves[8];      // x, y, radius, strength
} g;

vec3 ToLinear(vec3 c) { return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
vec3 ToScreen(vec3 c) { return max(1.055 * pow(max(c, 0.0), vec3(0.41666667)) - 0.055, 0.0); }
float Luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float Hash(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
