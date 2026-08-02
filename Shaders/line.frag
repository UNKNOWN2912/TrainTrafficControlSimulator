#version 450

layout(location = 0) out vec4 outputColor;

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
}
