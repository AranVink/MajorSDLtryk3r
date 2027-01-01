#version 450
// For ray tracing, one pixel per pixel of the game: what shines, and a: what stops light
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D glow;
layout(set = 2, binding = 1) uniform sampler2D normals;
layout(location = 0) out vec4 result;
void main()
{
    vec2 d = 0.25 / g.field.xy;
    vec3 c = vec3(0);
    for (int i = 0; i < 4; i++) c += textureLod(glow, uv + d * vec2((i & 1) * 2 - 1, (i & 2) - 1), 0).rgb;
    float depth = textureLod(normals, uv, 0).z, shines = Luma(c);
    float stops = depth > 0.8 ? 0.4 : depth > 0.5 ? 0.05 : 0.004;
    result = vec4(c * 0.25, stops * (1 - min(shines * 2, 1)));
}
