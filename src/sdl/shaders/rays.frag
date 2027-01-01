#version 450
// RTX, Ray Traced Xplosions (not NVIDIA's). 2D ray tracing: every pixel looks around, and sees lights unless something is in
// the way. What it sees is also lit by the last picture's result, so light bounces.
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D source;
layout(set = 2, binding = 1) uniform sampler2D before;
layout(set = 2, binding = 2) uniform sampler2D colors;
layout(location = 0) out vec4 result;
const int RAYS = 6, STEPS = 13;
void main()
{
    vec2 p = uv * g.field.xy;
    float noise = fract(Hash(gl_FragCoord.xy) + g.atlasSize.w * 0.61803399), jump = fract(noise * 7.13 + g.atlasSize.w * 0.7548777);
    vec3 sum = vec3(0);
    for (int r = 0; r < RAYS; r++) {
        float angle = (r + noise) * 6.2831853 / RAYS, open = 1, size = 1.5, far = 1 + jump * 1.5;
        vec2 dir = vec2(cos(angle), sin(angle));
        for (int i = 0; i < STEPS; i++) {
            vec2 q = (p + dir * far) / g.field.xy;
            if (any(lessThan(q, vec2(0))) || any(greaterThan(q, vec2(1)))) break;
            vec4 s = textureLod(source, q, 0);
            float stop = 1 - pow(1 - s.a, size);
            vec3 bounce = ToLinear(textureLod(colors, q, 0).rgb) * textureLod(before, q, 0).rgb * stop * 0.8;
            sum += open * (s.rgb * size * 0.35 + bounce);
            open *= 1 - stop;
            if (open < 0.03) break;
            far += size;
            size *= 1.22;
        }
    }
    sum /= RAYS;
    vec3 old = textureLod(before, uv, 0).rgb;
    result = vec4(min(mix(old, sum, 0.14), 8.0), 1);
}
