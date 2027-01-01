#version 450
// AMD FidelityFX Super Resolution 1: sharpen it (RCAS)
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D from;
layout(location = 0) out vec4 result;
#define A_GPU 1
#define A_GLSL 1
#include "ffx_a.h"
#define FSR_RCAS_F 1
AF4 FsrRcasLoadF(ASU2 p) { return texelFetch(from, clamp(p, ivec2(0), textureSize(from, 0) - 1), 0); }
void FsrRcasInputF(inout AF1 r, inout AF1 g, inout AF1 b) {}
#include "ffx_fsr1.h"
void main()
{
    AU4 con;
    AF3 c;
    FsrRcasCon(con, 0.4);
    FsrRcasF(c.r, c.g, c.b, AU2(gl_FragCoord.xy), con);
    result = vec4(c, 1);
}
