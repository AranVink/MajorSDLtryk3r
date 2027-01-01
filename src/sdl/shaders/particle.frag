#version 450
#include "common.glsl"
layout(set = 2, binding = 0) uniform sampler2D glow;
layout(location = 0) in vec2 corner;
layout(location = 1) flat in vec4 color;
layout(location = 2) flat in vec2 kind;
layout(location = 0) out vec4 result;           // alpha 0 adds light, alpha 1 covers
float Noise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3 - 2 * f);
#define R(X) fract(sin(dot(X, vec2(127.1, 311.7))) * 43758.5453)
    return mix(mix(R(i), R(i + vec2(1, 0)), f.x), mix(R(i + vec2(0, 1)), R(i + vec2(1, 1)), f.x), f.y);
}
void main()
{
    float d = length(corner);
    if (d >= 1) discard;
    if (kind.x < 0.5) { float a = (1 - d) * (1 - d); result = vec4(color.rgb * a * color.a, 0); return; }
    // Smoke, but never in front of something bright: those are the bullets
    float n = Noise(corner * 2.5 + kind.y) * 0.65 + Noise(corner * 6 + kind.y * 3) * 0.35;
    float a = smoothstep(1.0, 0.2, d + (n - 0.5) * 0.9) * color.a;
    a *= 1 - min(Luma(textureLod(glow, gl_FragCoord.xy * g.size.zw, 0).rgb) * 3, 1);
    result = vec4(color.rgb * a * (0.6 + n * 0.8), a);
}
