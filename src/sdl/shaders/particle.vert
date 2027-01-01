#version 450
#define SET 1
#include "common.glsl"
struct Particle { vec4 at; vec4 color; vec4 move; };    // x, y, size, seed; colour, opacity; stretch x, y, kind
layout(set = 0, binding = 0, std430) readonly buffer Particles { Particle particles[]; };
layout(location = 0) out vec2 corner;
layout(location = 1) flat out vec4 color;
layout(location = 2) flat out vec2 kind;
void main()
{
    Particle p = particles[gl_InstanceIndex];
    corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1 & 1) * 2 - 1;
    float speed = length(p.move.xy);
    vec2 along = speed > 0.01 ? p.move.xy / speed : vec2(1, 0);
    vec2 at = p.at.xy + along * corner.x * (p.at.z + speed) + vec2(-along.y, along.x) * corner.y * p.at.z;
    gl_Position = vec4((at + vec2(g.field.z, 0)) / g.field.xy * vec2(2, -2) + vec2(-1, 1), 0, 1);
    color = p.color; kind = vec2(p.move.z, p.at.w);
}
