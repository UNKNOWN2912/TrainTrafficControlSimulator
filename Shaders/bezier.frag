#version 450

struct BezierCurve
{
    vec2 start;
    vec2 control;
    vec2 end;
};

layout(set = 1, binding = 0) readonly buffer BezierStorage
{
    BezierCurve curves[];
}
bezier;

layout(location = 0) out vec4 outcolor;

layout(location = 0) in InputData
{
    vec2 uv;
    vec4 forgroundColor;
    vec4 backgroundColor;
    flat uint startIndex;
    flat uint count;
}
indata;

vec2 Bezier(vec2 A, vec2 B, vec2 C, float t)
{
    float a = (1 - t) * (1 - t);
    float b = 2 * t * (1 - t);
    float c = t * t;

    vec2 res = (a * A) + (b * B) + (c * C);

    return res;
}

struct RootValue
{
    float root0;
    float root1;
};

RootValue BezierLineIntersection(float yDistance, vec2 p0, vec2 p1, vec2 p2)
{
    float A = p0.y + (-2 * p1.y) + p2.y;
    float B = 2.0 * (p1.y - p0.y);
    float C = p0.y - yDistance;

    float B2 = B * B;

    float root0 = (-B + sqrt(B2 - (4 * A * C))) / (2 * A);
    float root1 = (-B - sqrt(B2 - (4 * A * C))) / (2 * A);

    RootValue value;
    value.root0 = root0;
    value.root1 = root1;

    return value;
}

float dot2(vec2 a)
{
    return dot(a, a);
}

float sdBezier(in vec2 pos, in vec2 A, in vec2 B, in vec2 C)
{
    vec2 a = B - A;
    vec2 b = A - 2.0 * B + C;
    vec2 c = a * 2.0;
    vec2 d = A - pos;
    float kk = 1.0 / dot(b, b);
    float kx = kk * dot(a, b);
    float ky = kk * (2.0 * dot(a, a) + dot(d, b)) / 3.0;
    float kz = kk * dot(d, a);
    float res = 0.0;
    float p = ky - kx * kx;
    float p3 = p * p * p;
    float q = kx * (2.0 * kx * kx - 3.0 * ky) + kz;
    float h = q * q + 4.0 * p3;
    if (h >= 0.0)
    {
        h = sqrt(h);
        vec2 x = (vec2(h, -h) - q) / 2.0;
        vec2 uv = sign(x) * pow(abs(x), vec2(1.0 / 3.0));
        float t = clamp(uv.x + uv.y - kx, 0.0, 1.0);
        res = dot2(d + (c + b * t) * t);
    }
    else
    {
        float z = sqrt(-p);
        float v = acos(q / (p * z * 2.0)) / 3.0;
        float m = cos(v);
        float n = sin(v) * 1.732050808;
        vec3 t = clamp(vec3(m + m, -n - m, n - m) * z - kx, 0.0, 1.0);
        res = min(dot2(d + (c + b * t.x) * t.x),
                  dot2(d + (c + b * t.y) * t.y));
        // the third root cannot be the closest
        // res = min(res,dot2(d+(c+b*t.z)*t.z));
    }
    return sqrt(res);
}

void main()
{

    uint start = indata.startIndex;
    uint count = indata.count;

    vec2 uv = (indata.uv);

    float d = 3.4e32;

    outcolor = vec4(1);

    uint increments = 10;

    uint hitCount = 0;

    for (uint i = start; i < start + count; i++)
    {
        BezierCurve curve = bezier.curves[i];

        vec2 startPoint = (curve.start);
        vec2 controlPoint = (curve.control + vec2(0.0001));
        vec2 endPoint = (curve.end);

        RootValue rootValue = BezierLineIntersection(uv.y, startPoint, controlPoint, endPoint);

        if (0.000001 < rootValue.root0 && rootValue.root0 < 1.000001)
        {
            vec2 i0Point = Bezier(startPoint, controlPoint, endPoint, rootValue.root0);
            if (uv.x < i0Point.x)
                hitCount++;
        }
        if (0.000001 < rootValue.root1 && rootValue.root1 < 1.000001)
        {
            vec2 i1Point = Bezier(startPoint, controlPoint, endPoint, rootValue.root1);
            if (uv.x < i1Point.x)
                hitCount++;
        }
    }

    bool even = (hitCount % 2) != 0;

    vec4 a = indata.forgroundColor;
    outcolor = mix(vec4(0), a, float(even));
}