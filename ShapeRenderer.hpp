#pragma once
#include <Engine.hpp>

struct Line2D
{
    glm::vec2 start = glm::vec2(0.5, 0);
    glm::vec2 end = glm::vec2(-0.5, 0);
    float thickness = 0.02;
    glm::vec4 color = {1, 1, 1, 1};
};

struct Circle2D
{
    glm::vec2 position = {};
    glm::vec4 color = {1, 1, 1, 1};
    float radius = 1.f;
};

struct Quad2D
{
    float rotate = 0.f;
    glm::vec2 position = {0, 0};
    glm::vec2 size = {1, 1};
    glm::vec4 color = {1, 1, 1, 1};
};

class ShapeRenderer
{
public:
    void Initialize();
    void DrawLine(const Line2D &line);
    void DrawCircle(const Circle2D &circle);
    void DrawQuad(const Quad2D &quad);
    void Flush();

private:
    void InitializeCircleObjects();
    void InitializeLineObjects();
    void InitializeQuadObjects();

private:
    Mesh mQuadMesh;

    /////////////////////  Circle  ////////////////////////////
    struct CircleInstanceData
    {
        glm::mat4 model = glm::mat4(1.f);
        glm::vec4 color = glm::vec4(0);
    };
    ShaderID mCircleShader = (ShaderID)UINT64_MAX;
    GraphicsPipeline mCirclePipeline;
    InstanceBuffer mCircleInstanceBuffer;
    std::vector<CircleInstanceData> mCircleInstanceData;

    Transform CircleToTransform(const Circle2D &circle);

    /////////////////////  Line  ////////////////////////////
    struct LineInstanceData
    {
        glm::mat4 model = glm::mat4(1.f);
        glm::vec4 color = glm::vec4(0);
    };
    ShaderID mLineShader = (ShaderID)UINT64_MAX;
    GraphicsPipeline mLinePipeline;
    InstanceBuffer mLineInstanceBuffer;
    std::vector<LineInstanceData> mLineInstanceData;

    Transform LineToTransform(const Line2D &line);

    /////////////////////  Quad  ////////////////////////////
    struct QuadInstanceData
    {
        glm::mat4 model = glm::mat4(1.f);
        glm::vec4 color = glm::vec4(1);
    };
    ShaderID mQuadShader = (ShaderID)UINT64_MAX;
    GraphicsPipeline mQuadPipeline;
    InstanceBuffer mQuadInstanceBuffer;
    std::vector<QuadInstanceData> mQuadInstanceData;

    Transform QuadToTransform(const Quad2D &quad);
};
