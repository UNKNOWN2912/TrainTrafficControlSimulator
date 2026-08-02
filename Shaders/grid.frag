#version 450
#extension GL_EXT_nonuniform_qualifier : require
#define pi 3.141592654

layout(location = 0) out vec4 outputColor;

layout(location = 0) in InputData
{
    vec2 uv;
    flat mat4 pv;
}
indata;

layout(push_constant) uniform PushConstant
{
    vec2 gridSize;
    vec2 resolution;
    vec4 forground;
    vec4 background;
    float thickness;
}
pushConstant;

float wave(float waveLength, float x)
{
    float k = (2 * pi) / waveLength;
    return cos(k * x);
}

void main()
{
    vec2 gridSize = pushConstant.gridSize;
    float thickness = pushConstant.thickness;

    float x = gl_FragCoord.x / pushConstant.resolution.x;
    float y = gl_FragCoord.y / pushConstant.resolution.y;

    x = x * 2.f - 1.f;
    y = y * 2.f - 1.f;

    vec2 pos = vec2(indata.pv * vec4(x, y, 0, 1));

    float s = wave(gridSize.x, pos.x);
    float t = wave(gridSize.y, pos.y);

    float a = step(1 - thickness, min(s, t));

    vec3 forgroundColor = pushConstant.forground.rgb;
    vec3 backgroundColor = pushConstant.background.rgb;

    vec3 color = mix(backgroundColor, forgroundColor, a);

    outputColor = vec4(color, 1);
}