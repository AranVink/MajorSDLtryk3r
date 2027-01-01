#version 450
// The whole picture: the level, the status panel around it, and the last effects
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D level;
layout(set = 2, binding = 1) uniform sampler2D classic;
layout(location = 0) out vec4 result;

vec3 Classic(vec2 p)        // sharp pixels of any size, without uneven edges
{
    vec2 size = vec2(textureSize(classic, 0)), t = p / g.screen.zw * size, w = max(fwidth(t), 1e-4);
    vec2 i = floor(t - 0.5) + 0.5, f = t - i;
    f = clamp((f - 0.5) / min(w, 1) + 0.5, 0, 1);
    return textureLod(classic, (i + f) / size, 0).rgb;
}

void main()
{
    vec2 at = uv, p;
    bool isOld = uv.x < g.shake.w;
    float crt = g.film.z;
    if (crt > 0 && !isOld) {
        vec2 c = uv * 2 - 1;
        c *= 1 + dot(c.yx, c.yx) * 0.025 * crt;
        at = c * 0.5 + 0.5;
        if (any(lessThan(at, vec2(0))) || any(greaterThan(at, vec2(1)))) { result = vec4(0, 0, 0, 1); return; }
    }
    p = at * g.screen.zw;
    vec3 c = Classic(p);
    vec2 f = p - 16;
    vec2 inner = f - vec2(g.field.z, 0);
    bool isCovered = all(greaterThanEqual(inner, g.cover.xy)) && all(lessThan(inner, g.cover.xy + g.cover.zw));
    if (!isOld && !isCovered && all(greaterThanEqual(f, vec2(0))) && all(lessThan(f, g.field.xy))) {
        vec2 q = (f + g.shake.xy) / g.field.xy;
        c = g.atlasSize.z > 0 ? textureLod(level, q, 0).rgb : textureLod(level, clamp(q, 0.001, 0.999), 0).rgb;
        if (abs(f.y / g.field.y - 0.5) > 0.5 - g.shake.z) c = vec3(0);
    }
    if (!isOld && g.atlasSize.z == 0) {
        if (crt > 0) {
            float line = 0.5 + 0.5 * cos(p.y * 6.2832);
            c *= mix(1, 0.72 + 0.42 * (1 - line), crt);
            c *= mix(vec3(1), vec3[3](vec3(1.15, 0.92, 0.92), vec3(0.92, 1.15, 0.92), vec3(0.92, 0.92, 1.15))[int(gl_FragCoord.x) % 3], crt);
        }
        if (g.film.x > 0) c += (fract(sin(dot(gl_FragCoord.xy + fract(g.field.w * 7.3) * 91.7, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) * g.film.x;
        c += (Hash(gl_FragCoord.xy) - 0.5) / 255;
    }
    if (g.shake.w >= 0 && abs(uv.x - g.shake.w) * g.screen.x < 1.5) c = vec3(0.46, 0.72, 0);
    result = vec4(c, 1);
}
