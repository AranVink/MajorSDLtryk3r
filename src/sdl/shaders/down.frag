#version 450
// Half the size, for bloom
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D from;
layout(set = 3, binding = 0, std140) uniform Step { vec4 pixel; };  // 1 / size of `from`; threshold
layout(location = 0) out vec4 result;
vec3 At(float x, float y) { return textureLod(from, uv + vec2(x, y) * pixel.xy, 0).rgb; }
void main()
{
    vec3 c = At(0, 0) * 0.125 + (At(-1, -1) + At(1, -1) + At(-1, 1) + At(1, 1)) * 0.125
        + (At(-2, 0) + At(2, 0) + At(0, -2) + At(0, 2)) * 0.0625
        + (At(-2, -2) + At(2, -2) + At(-2, 2) + At(2, 2)) * 0.03125;
    if (pixel.z > 0) {
        float high = max(c.r, max(c.g, c.b));
        c *= smoothstep(pixel.z * 0.6, pixel.z * 1.6, high);
        c = c / (1 + high * 0.08);          // one very bright pixel must not flicker
    }
    result = vec4(c, 1);
}
