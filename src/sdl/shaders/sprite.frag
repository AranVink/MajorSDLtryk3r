#version 450
#include "common.glsl"
layout(set = 2, binding = 0) uniform sampler2D colors;
layout(set = 2, binding = 1) uniform sampler2D materials;
layout(location = 0) in vec2 at;
layout(location = 1) flat in vec4 from;
layout(location = 2) flat in vec4 look;
layout(location = 3) flat in vec4 more;
layout(location = 4) flat in vec4 box;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormal;        // slope, depth
layout(location = 2) out vec4 outGlow;

vec4 Color(vec2 p)
{
    // Stay half a pixel inside layers, and let sprites fade into the gap around them
    vec2 low = look.x < 0.7 ? vec2(0.125) : vec2(-1), high = look.x < 0.7 ? box.zw - 0.125 : box.zw + 1;
    return textureLod(colors, (from.xy + clamp(p, low, high)) * g.atlasSize.xy, 0);
}

void main()
{
    if (more.y > 0) {
        float white = more.y - 1;
        outColor = vec4(vec3(white), 1);
        outNormal = vec4(0.5, 0.5, 0.1, 1);
        outGlow = vec4(vec3(white) * (g.atlasSize.z > 0 ? 0.0 : 0.3), 1);
        return;
    }

    vec4 c = vec4(0);
    float length2 = dot(from.zw, from.zw);
    if (length2 > 0.02) {
        // This sprite's own movement: no smearing of what is behind it
        float shift = (Hash(gl_FragCoord.xy) - 0.5) / 8;
        for (int i = 0; i < 8; i++) c += Color(at + from.zw * ((i + 0.5) / 8 - 0.5 + shift));
        c /= 8;
    } else if (look.w > 0) {
        float turn = Hash(gl_FragCoord.xy) * 6.2832;
        for (int i = 0; i < 12; i++) {
            float a = i * 2.39996 + turn;
            c += Color(at + vec2(cos(a), sin(a)) * sqrt((i + 0.5) / 12) * look.w);
        }
        c /= 12;
    } else c = Color(at);
    if (c.a < 0.004) discard;

    vec4 m = textureLod(materials, (from.xy + clamp(at, vec2(0.25), box.zw - 0.25)) * g.atlasSize.xy, 0);
    float pulse = m.z;
    vec3 screen = c.rgb / c.a;
    vec3 plain = ToLinear(screen);
    screen = mix(screen, ToScreen(g.pulse.rgb), pulse);

    // What shines: bright and colourful pixels, more so in shots and explosions
    float high = max(screen.r, max(screen.g, screen.b)), low = min(screen.r, min(screen.g, screen.b));
    float bright = smoothstep(0.55, 1.0, high) * mix(0.35, 1.0, clamp((high - low) * 1.6, 0, 1));
    vec3 glow = plain * (bright * 0.9 + 0.1) * look.y * (1 - pulse) + g.pulse.rgb * pulse * (look.z > 0 ? 0.3 : 1.6);

    c *= more.x;
    outColor = vec4(screen * c.a, c.a);
    outNormal = vec4(mix(m.xy, vec2(0.5), look.z) * c.a, look.x * c.a, c.a);
    // The glow's alpha is how much of the picture below is hidden
    outGlow = vec4(glow * g.light.z * c.a, c.a);
}
