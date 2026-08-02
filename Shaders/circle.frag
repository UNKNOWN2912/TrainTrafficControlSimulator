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
    float d = distance(uv, vec2(0.5));

    vec2 pixelSizeUv = fwidth(uv);

    float k = 1 - step(0.5, d);
    outputColor = mix(vec4(0), Input.color, k);
}
