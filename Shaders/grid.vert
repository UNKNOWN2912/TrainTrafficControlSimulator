#version 450

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUv;

layout(location = 0) out OutputData
{
    vec2 uv;
    flat mat4 pv;
}
outdata;

layout(set = 1, binding = 0) uniform UniformData
{
    mat4 view;
    mat4 projection;
    mat4 directionalMatrix1;
    mat4 directionalMatrix2;
    mat4 directionalMatrix3;
    mat4 directionalMatrix4;
    vec3 cameraPosition;
    int lightCount;
    vec3 cameraFront;
    float time;
}
uniformData;

layout(push_constant) uniform PushConstant
{
    vec2 gridSize;
}
pushConstant;

void main()
{
    outdata.pv = inverse(uniformData.projection * uniformData.view);
    gl_Position = vec4(aPos, 1.0);
}