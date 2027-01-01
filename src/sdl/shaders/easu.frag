#version 450
// AMD FidelityFX Super Resolution 1: scale the picture up (EASU)
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D from;
layout(set = 3, binding = 0, std140) uniform Sizes { vec4 size; };  // of `from`, of the result
layout(location = 0) out vec4 result;
#define A_GPU 1
#define A_GLSL 1
#include "ffx_a.h"
#define FSR_EASU_F 1
AF4 FsrEasuRF(AF2 p) { return textureGather(from, p, 0); }
AF4 FsrEasuGF(AF2 p) { return textureGather(from, p, 1); }
AF4 FsrEasuBF(AF2 p) { return textureGather(from, p, 2); }
#include "ffx_fsr1.h"
void main()
{
    AU4 c0, c1, c2, c3;
    AF3 c;
    FsrEasuCon(c0, c1, c2, c3, size.x, size.y, size.x, size.y, size.z, size.w);
    FsrEasuF(c, AU2(gl_FragCoord.xy), c0, c1, c2, c3);
    result = vec4(c, 1);
}
