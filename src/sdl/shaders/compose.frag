#version 450
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D colors;
layout(set = 2, binding = 1) uniform sampler2D normals;
layout(set = 2, binding = 2) uniform sampler2D glow;
layout(set = 2, binding = 3) uniform sampler2D lights;
layout(set = 2, binding = 4) uniform sampler2D shadows;
layout(set = 2, binding = 5) uniform sampler2D rays;
layout(location = 0) out vec4 result;
void main()
{
    vec3 screen = textureLod(colors, uv, 0).rgb, base = ToLinear(screen);
    vec3 shine = textureLod(glow, uv, 0).rgb;
    if (g.atlasSize.z > 0) { result = vec4(base, 1); return; }

    vec3 n = textureLod(normals, uv, 0).xyz;
    vec3 normal = normalize(vec3((0.5 - n.xy) * 2 * g.ambient.w, 0.55));
    vec2 dark = textureLod(shadows, uv, 0).rg;
    float shade = 1 - g.pulse.w * clamp((n.z < 0.6 ? dark.r * 0.6 : 0) + (n.z < 0.8 ? dark.g : 0), 0, 1);
    // White clouds would only show the light, and no clouds
    vec4 near = textureLod(lights, uv, 0) * mix(1.0, 0.45, Luma(base));
    float high = max(screen.r, max(screen.g, screen.b)), low = min(screen.r, min(screen.g, screen.b));
    float metal = smoothstep(0.35, 0.0, high - low) * smoothstep(0.1, 0.6, high);

    vec3 light = g.ambient.rgb + vec3(1, 0.96, 0.88) * g.sun.w * max(dot(normal, g.sun.xyz), 0) * shade + near.rgb;
    float gloss = pow(max(dot(normal, normalize(g.sun.xyz + vec3(0, 0, 1))), 0), 32) * g.sun.w * shade * 0.5 * g.ambient.w;
    if (g.light.w > 0) {
        vec2 d = 1.0 / g.field.xy;
        vec3 seen = textureLod(rays, uv, 0).rgb * 2;
        seen += textureLod(rays, uv + d * vec2(1.5, 0.5), 0).rgb + textureLod(rays, uv + d * vec2(-0.5, 1.5), 0).rgb;
        seen += textureLod(rays, uv + d * vec2(-1.5, -0.5), 0).rgb + textureLod(rays, uv + d * vec2(0.5, -1.5), 0).rgb;
        light += seen / 6 * g.light.w * mix(1.0, 0.5, Luma(base));
    }
    vec3 c = base * light + (gloss + near.a * 0.8) * mix(0.08, 0.7, metal) * mix(vec3(1), base + 0.3, 0.5) + shine;
    // The sides, where the ship cannot go
    float side = max(-(uv.x * g.field.x - g.field.z), uv.x * g.field.x - g.field.z - 256);
    c *= mix(1.0, 0.34, smoothstep(-0.5, 3.0, side));
    result = vec4(min(c, 60.0), 1);
}
