#version 450
#extension GL_EXT_nonuniform_qualifier : require

layout(location = 0) out vec4 outputColor;
layout(set = 0, binding = 0) uniform sampler2D albedoTextures[];

layout(location = 0) in InputData
{
    vec2 uv;
    vec4 color;
}
Input;

void main()
{
    vec2 uv = Input.uv;
    outputColor = vec4(Input.color);
    float d = distance(uv, vec2(0.5));

    if (d > 0.5)
        discard;
}
