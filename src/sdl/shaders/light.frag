#version 450
#include "common.glsl"
layout(set = 2, binding = 0) uniform sampler2D normals;
layout(location = 0) in vec2 at;
layout(location = 1) flat in vec4 where;
layout(location = 2) flat in vec4 color;
layout(location = 0) out vec4 result;           // a: the highlight's strength
void main()
{
    vec3 n = textureLod(normals, (at + vec2(g.field.z, 0)) / g.field.xy, 0).xyz;
    vec3 to = vec3(where.xy - at, where.z + (1 - n.z) * 12);
    float far = length(to.xy) / where.w;
    if (far >= 1) discard;
    vec3 l = normalize(to);
    vec3 normal = normalize(vec3((0.5 - n.xy) * 2 * g.ambient.w, 0.55));
    float fade = (1 - far * far);
    fade = fade * fade / (1 + 6 * far * far);
    vec3 h = normalize(l + vec3(0, 0, 1));
    result = vec4(color.rgb * max(dot(normal, l), 0), pow(max(dot(normal, h), 0), 24) * Luma(color.rgb)) * fade;
}
