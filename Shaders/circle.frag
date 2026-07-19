#version 450
#extension GL_EXT_nonuniform_qualifier : require

layout(location = 0) out vec4 outputColor;
layout(set = 0, binding = 0) uniform sampler2D albedoTextures[];

const uint UIntMax = 4294967295U;

const float pi = 3.14159265359;

layout(push_constant) uniform PushConstant
{
    mat4 model;
    uint albedoIndex;
    uint normalIndex;
    uint roughnessIndex;
    uint metallicIndex;
    uint inputInt;
    float roughness;
    float metallic;
    float indexOfRefraction;
    vec4 color;
}
pushConstant;

struct Light
{
    vec3 position;
    float intensity;

    vec3 color;
    float innerAngle;

    vec3 direction;
    float outerAngle;

    float radius;
    int type;
    int shadowMapIndex;
    int castShadow;
};

layout(location = 0) in InputData
{
    vec2 uv;
}
Input;

void main()
{
    vec2 uv = Input.uv;

    float dis = distance(uv, vec2(0.5));

    vec3 color = vec3(1.0);
    color *= 1 - smoothstep(0.48, 0.5, dis);

    outputColor = vec4(color, 1);
}