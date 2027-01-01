#version 450
#define SET 1
#include "common.glsl"
struct Light { vec4 at; vec4 color; };          // x, y, height, radius; colour
layout(set = 0, binding = 0, std430) readonly buffer Lights { Light lights[]; };
layout(location = 0) out vec2 at;
layout(location = 1) flat out vec4 where;
layout(location = 2) flat out vec4 color;
void main()
{
    Light l = lights[gl_InstanceIndex];
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1 & 1) * 2 - 1;
    at = l.at.xy + corner * l.at.w;
    gl_Position = vec4((at + vec2(g.field.z, 0)) / g.field.xy * vec2(2, -2) + vec2(-1, 1), 0, 1);
    where = l.at; color = l.color;
}
