#version 430 core
#pragma stage : vert

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec2 a_TexCoord;

layout(location = 0) out vec2 o_TexCoord;
void main()
{
    o_TexCoord = a_TexCoord;
    gl_Position = vec4(a_Position.xy, 0.0, 1.0);
}

#version 450 core
#pragma stage : frag
#include <GTAO.slh>

<<<<<<< HEAD
#define ENABLED_GTAO (__AL_AO_METHOD & AL_AO_METHOD_GTAO)
#define ENABLED_HBAO (__AL_AO_METHOD & AL_AO_METHOD_HBAO)
=======
#define ENABLED_GTAO (__HZ_AO_METHOD & HZ_AO_METHOD_GTAO)
#define ENABLED_HBAO (__HZ_AO_METHOD & HZ_AO_METHOD_HBAO)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#if ENABLED_GTAO
layout(binding = 0) uniform usampler2D u_GTAOTex;
#endif

#if ENABLED_HBAO
layout(binding = 1) uniform sampler2D u_HBAOTex;
#endif

layout(location = 0) out vec4 o_Occlusion;
layout(location = 0) in vec2 vs_TexCoord;



void main()
{
    float occlusion = 1.0f;
#if ENABLED_GTAO
<<<<<<< HEAD
    #if __AL_GTAO_COMPUTE_BENT_NORMALS
=======
    #if __HZ_GTAO_COMPUTE_BENT_NORMALS
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
        float ao = (texture(u_GTAOTex, vs_TexCoord).x >> 24) / 255.f;
    #else
        float ao = texture(u_GTAOTex, vs_TexCoord).x / 255.f;
    #endif
        occlusion = min(ao * XE_GTAO_OCCLUSION_TERM_SCALE, 1.0f);
#endif
#if ENABLED_HBAO
    occlusion *= texture(u_HBAOTex, vs_TexCoord).x;
#endif

    o_Occlusion = occlusion.xxxx;
}

