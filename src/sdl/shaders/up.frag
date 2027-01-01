#version 450
// Twice the size, added to what is there
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D from;
layout(set = 3, binding = 0, std140) uniform Step { vec4 pixel; };
layout(location = 0) out vec4 result;
vec3 At(float x, float y) { return textureLod(from, uv + vec2(x, y) * pixel.xy, 0).rgb; }
void main()
{
    result = vec4((At(0, 0) * 4 + (At(-1, 0) + At(1, 0) + At(0, -1) + At(0, 1)) * 2
        + At(-1, -1) + At(1, -1) + At(-1, 1) + At(1, 1)) / 16 * pixel.z, 1);
}
