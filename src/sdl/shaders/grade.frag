#version 450
// From light to a picture: heat and shock waves, lens, bloom, tone mapping
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D scene;
layout(set = 2, binding = 1) uniform sampler2D bloom;       // half the size
layout(set = 2, binding = 2) uniform sampler2D wide;        // a 16th
layout(location = 0) out vec4 result;

vec3 Scene(vec2 p, vec2 split)
{
    if (split == vec2(0)) return textureLod(scene, p, 0).rgb;
    return vec3(textureLod(scene, p + split, 0).r, textureLod(scene, p, 0).g, textureLod(scene, p - split, 0).b);
}

void main()
{
    vec2 p = uv;
    if (g.atlasSize.z > 0) {
        vec3 c = ToScreen(textureLod(scene, p, 0).rgb) + g.level.z * 0.33333;
        result = vec4(mix(c, vec3(1), g.level.y), 1);
        return;
    }
    vec2 at = uv * g.field.xy - vec2(g.field.z, 0);
    for (int i = 0; i < 8; i++) {
        vec2 d = at - g.waves[i].xy;
        float l = length(d) + 0.001, ring = (l - g.waves[i].z) / 7;
        p += d / l * exp(-ring * ring) * g.waves[i].w / g.field.xy;
    }
    float heat = smoothstep(0.15, 1.5, Luma(textureLod(wide, uv + vec2(0, 0.03), 0).rgb)) * g.lens.w;
    p += vec2(sin(at.y * 0.9 + g.field.w * 17) + sin(at.y * 1.7 - g.field.w * 23), cos(at.x * 1.1 + g.field.w * 13)) * heat / g.field.xy;
    p = clamp(p, g.size.zw, 1 - g.size.zw);

    vec2 middle = uv - 0.5;
    vec3 c = Scene(p, middle * dot(middle, middle) * g.lens.z * 0.02);
    c += textureLod(bloom, p, 0).rgb * g.light.x;

    if (g.lens.x > 0) {
        // Ghosts on the other side of the middle, a halo, and a blue streak
        vec2 back = 1 - uv, to = (0.5 - back) * 0.37;
        vec3 flare = vec3(0);
        for (int i = 1; i < 5; i++) {
            vec2 q = back + to * i;
            flare += textureLod(wide, q, 0).rgb * vec3(0.5 + 0.25 * i, 0.7, 1.5 - 0.25 * i) * max(1 - length(q - 0.5) * 1.6, 0);
        }
        vec3 streak = vec3(0);
        for (int i = -7; i <= 7; i++) streak += textureLod(wide, vec2(uv.x + i * 0.035, uv.y), 0).rgb * (1 - abs(i) / 8.0);
        c += max(flare - 0.1, 0) * 0.22 * g.lens.x + max(streak / 8 - 0.25, 0) * vec3(0.15, 0.35, 1) * 0.5 * g.lens.x;
    }
    if (g.lens.y > 0 && g.flareAt.z > 0) {
        vec2 from = (g.flareAt.xy + vec2(g.field.z, 0)) / g.field.xy, step = (from - uv) / 20;
        vec2 q = uv + step * Hash(gl_FragCoord.xy);
        vec3 beam = vec3(0);
        float fade = 1;
        for (int i = 0; i < 20; i++) { beam += textureLod(bloom, q, 0).rgb * fade; q += step; fade *= 0.93; }
        c += beam / 20 * g.lens.y * g.flareAt.z;
    }

    c *= g.level.x;
    c += g.level.y * vec3(1, 0.95, 0.85) * 0.9 + g.level.z * 0.12;
    c *= 1 - g.film.y * smoothstep(0.25, 0.95, length(middle * vec2(1.05, 0.95)) * 1.25);
    c = mix(vec3(Luma(c)), c, g.level.w);
    if (g.film.w > 0) c = mix(c, pow(vec3(Luma(c)), vec3(0.9, 1.1, 1.5)) * vec3(1.15, 0.8, 0.42), g.film.w);
    // Leave most of the range as it is, and roll off the highlights, towards white
    float high = max(c.r, max(c.g, c.b));
    if (high > 0.7) {
        float rolled = 0.7 + 0.3 * (1 - exp(-(high - 0.7) / 0.6));
        c = mix(c * rolled / high, vec3(rolled), clamp((high - 1) * 0.12, 0, 0.75));
    }
    result = vec4(ToScreen(c), 1);
}
