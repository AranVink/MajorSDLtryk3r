#version 450
#include "common.glsl"
layout(set = 2, binding = 0) uniform sampler2D colors;
layout(location = 0) in vec2 at;
layout(location = 1) flat in vec4 from;
layout(location = 2) flat in vec4 look;
layout(location = 3) flat in vec4 more;
layout(location = 4) flat in vec4 box;
layout(location = 0) out vec4 result;           // r: of the front layer, g: of what flies
void main()
{
    float a = 0;
    if (more.z == 0 && more.w == 0) discard;
    for (int i = 0; i < 8; i++) {
        float t = i * 2.39996;
        vec2 p = at + vec2(cos(t), sin(t)) * sqrt((i + 0.5) / 8) * (look.x < 0.7 ? 1.2 : 2.2);
        if (all(greaterThan(p, vec2(-1))) && all(lessThan(p, box.zw + 1))) a += textureLod(colors, (from.xy + p) * g.atlasSize.xy, 0).a;
    }
    a *= more.x / 8;
    result = look.x < 0.7 ? vec4(a, 0, 0, 0) : vec4(0, a, 0, 0);
}
