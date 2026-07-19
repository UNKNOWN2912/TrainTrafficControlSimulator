#version 450

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUv;
layout(location = 2) in vec3 aNormal;
layout(location = 3) in vec3 aTangent;
layout(location = 4) in vec3 aBitangent;

layout(location = 5) in mat4 modelMatrices;
layout(location = 9) in vec4 aColor;

layout(location = 0) out OutputData
{
    vec2 uv;
    vec4 color;
}
Output;

layout(set = 1, binding = 0) uniform UniformData
{
    mat4 view;
    mat4 projection;
}
uniformData;

void main()
{
    Output.uv = aUv;
    Output.color = aColor;
    gl_Position = uniformData.projection * uniformData.view * modelMatrices * vec4(aPos, 1.0);
}