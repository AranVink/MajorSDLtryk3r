#version 450
#define SET 1
#include "common.glsl"
struct Sprite {
    vec4 box;           // x, y, width, height
    vec4 from;          // x, y in the atlas; movement while the shutter is open
    vec4 look;          // depth (0 to 1), emission, unlit, blur
    vec4 more;          // opacity, fill (1 black, 2 white), shadow offset x, y
};
layout(set = 0, binding = 0, std430) readonly buffer Sprites { Sprite sprites[]; };
layout(set = 1, binding = 1, std140) uniform Pass { vec4 isShadow; };
layout(location = 0) out vec2 at;
layout(location = 1) flat out vec4 from;
layout(location = 2) flat out vec4 look;
layout(location = 3) flat out vec4 more;
layout(location = 4) flat out vec4 box;
void main()
{
    Sprite s = sprites[gl_InstanceIndex];
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1 & 1);
    vec2 extra = s.more.y > 0 ? vec2(0) : abs(s.from.zw) * 0.5 + s.look.w + (isShadow.x > 0 ? 3.0 : g.atlasSize.z > 0 ? 0.0 : 1.0);
    at = corner * (s.box.zw + 2 * extra) - extra;
    vec2 p = at + s.box.xy + (isShadow.x > 0 ? s.more.zw : vec2(0)) + vec2(g.field.z, 0);
    gl_Position = vec4(p / g.field.xy * vec2(2, -2) + vec2(-1, 1), 0, 1);
    from = s.from; look = s.look; more = s.more; box = s.box;
}
