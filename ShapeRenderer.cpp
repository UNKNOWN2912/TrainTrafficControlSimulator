#include "ShapeRenderer.hpp"

void ShapeRenderer::Initialize()
{
    std::vector<Vertex> vertices =
        {
            {{0.5, 0.5, 0}, {1, 1}, {}, {}, {}},
            {{0.5, -0.5, 0}, {1, 0}, {}, {}, {}},
            {{-0.5, -0.5, 0}, {0, 0}, {}, {}, {}},
            {{-0.5, 0.5, 0}, {0, 1}, {}, {}, {}},
        };

    std::vector<uint32_t> indices =
        {
            0,
            1,
            2,
            2,
            3,
            0,
        };

    mQuadMesh.SetData(vertices, indices);

    InitializeQuadObjects();
    InitializeCircleObjects();
    InitializeLineObjects();
}

void ShapeRenderer::DrawLine(const Line2D &line)
{
    Transform transform = LineToTransform(line);
    mLineInstanceData.push_back({transform.GetMatrix(), line.color});

    Circle2D circle;
    circle.radius = line.thickness / 2;
    circle.color = line.color;

    circle.position = line.start;
    DrawCircle(circle);
    circle.position = line.end;
    DrawCircle(circle);
}

void ShapeRenderer::DrawCircle(const Circle2D &circle)
{
    Transform transform = CircleToTransform(circle);
    mCircleInstanceData.push_back({transform.GetMatrix(), circle.color});
}

void ShapeRenderer::DrawQuad(const Quad2D &quad)
{
    Transform transform = QuadToTransform(quad);
    mQuadInstanceData.push_back({transform.GetMatrix(), quad.color});
}

void ShapeRenderer::Flush()
{
    CHROME_TRACE_FUNCTION();

    if (mLineInstanceData.size() != 0)
    {
        mLineInstanceBuffer.SetData(mLineInstanceData.data(), mLineInstanceData.size() * sizeof(LineInstanceData));

        RenderCommand renderCommand = {};
        renderCommand.vertexBuffer = &mQuadMesh.GetVertexBuffer();
        renderCommand.indexBuffer = &mQuadMesh.GetIndexBuffer();
        renderCommand.descriptorCount = 2;
        renderCommand.descriptors[0] = &TextureManager::GetDescriptor();
        renderCommand.descriptors[1] = &Renderer::GetBufferDescriptor();
        renderCommand.pipeline = &mLinePipeline;
        renderCommand.indexCount = mQuadMesh.GetIndexBuffer().capacity / sizeof(uint32_t);

        renderCommand.pipelineSettings.cullMode = CullMode::None;
        renderCommand.pipelineSettings.enableDepthTest = false;
        renderCommand.pipelineSettings.enableDepthWrite = false;

        renderCommand.instanceBuffer = &mLineInstanceBuffer;
        renderCommand.instanceCount = mLineInstanceData.size();

        Renderer::Submit(renderCommand);
        mLineInstanceData.clear();
    }

    if (mCircleInstanceData.size() != 0)
    {
        mCircleInstanceBuffer.SetData(mCircleInstanceData.data(), mCircleInstanceData.size() * sizeof(CircleInstanceData));

        RenderCommand renderCommand = {};
        renderCommand.vertexBuffer = &mQuadMesh.GetVertexBuffer();
        renderCommand.indexBuffer = &mQuadMesh.GetIndexBuffer();
        renderCommand.descriptorCount = 2;
        renderCommand.descriptors[0] = &TextureManager::GetDescriptor();
        renderCommand.descriptors[1] = &Renderer::GetBufferDescriptor();
        renderCommand.pipeline = &mCirclePipeline;
        renderCommand.indexCount = mQuadMesh.GetIndexBuffer().capacity / sizeof(uint32_t);

        renderCommand.pipelineSettings.cullMode = CullMode::None;
        renderCommand.pipelineSettings.enableDepthTest = false;
        renderCommand.pipelineSettings.enableDepthWrite = false;

        renderCommand.instanceBuffer = &mCircleInstanceBuffer;
        renderCommand.instanceCount = mCircleInstanceData.size();

        Renderer::Submit(renderCommand);

        mCircleInstanceData.clear();
    }

    if (mQuadInstanceData.size() != 0)
    {
        mQuadInstanceBuffer.SetData(mQuadInstanceData.data(), mQuadInstanceData.size() * sizeof(QuadInstanceData));

        RenderCommand renderCommand = {};
        renderCommand.vertexBuffer = &mQuadMesh.GetVertexBuffer();
        renderCommand.indexBuffer = &mQuadMesh.GetIndexBuffer();
        renderCommand.descriptorCount = 2;
        renderCommand.descriptors[0] = &TextureManager::GetDescriptor();
        renderCommand.descriptors[1] = &Renderer::GetBufferDescriptor();
        renderCommand.pipeline = &mQuadPipeline;
        renderCommand.indexCount = mQuadMesh.GetIndexBuffer().capacity / sizeof(uint32_t);

        renderCommand.pipelineSettings.cullMode = CullMode::None;
        renderCommand.pipelineSettings.enableDepthTest = false;
        renderCommand.pipelineSettings.enableDepthWrite = false;

        renderCommand.instanceBuffer = &mQuadInstanceBuffer;
        renderCommand.instanceCount = mQuadInstanceData.size();

        Renderer::Submit(renderCommand);

        mQuadInstanceData.clear();
    }
}
void ShapeRenderer::InitializeCircleObjects()
{
    mCircleShader = ShaderManager::Load("Shaders/circle.vert.spv", "Shaders/circle.frag.spv", "", "", false);
    const Shader &shader = ShaderManager::Get(mCircleShader);

    GraphicsPipeline pipeline;
    pipeline.SetVertexShader(shader.vertex);
    pipeline.SetFragmentShader(shader.fragment);
    pipeline.AddDescriptors(TextureManager::GetDescriptor());
    pipeline.AddDescriptors(Renderer::GetBufferDescriptor());
    pipeline.SetCullMode(CullMode::None);
    pipeline.AddBinding(0, sizeof(Vertex), InputRate::Vertex);
    pipeline.AddAttribute(0, 0, ImageFormat::RGB32, offsetof(Vertex, position));
    pipeline.AddAttribute(0, 1, ImageFormat::RG32, offsetof(Vertex, uv));
    pipeline.AddAttribute(0, 2, ImageFormat::RGB32, offsetof(Vertex, normal));
    pipeline.AddAttribute(0, 3, ImageFormat::RGB32, offsetof(Vertex, tangent));
    pipeline.AddAttribute(0, 4, ImageFormat::RGB32, offsetof(Vertex, bitangent));
    pipeline.AddBinding(1, sizeof(CircleInstanceData), InputRate::Instance);
    pipeline.AddAttribute(1, 5, ImageFormat::RGBA32, sizeof(glm::vec4) * 0);
    pipeline.AddAttribute(1, 6, ImageFormat::RGBA32, sizeof(glm::vec4) * 1);
    pipeline.AddAttribute(1, 7, ImageFormat::RGBA32, sizeof(glm::vec4) * 2);
    pipeline.AddAttribute(1, 8, ImageFormat::RGBA32, sizeof(glm::vec4) * 3);
    pipeline.AddAttribute(1, 9, ImageFormat::RGBA32, sizeof(glm::vec4) * 4);
    pipeline.EnableDepthWrite(false);
    pipeline.EnableDepthTesting(false);
    pipeline.EnableBlending(true);
    pipeline.SetMultisampleCount(Renderer::GetSampleCount());
    pipeline.AddColorBlendAttachment(true);
    pipeline.CreatePipeline(Renderer::GetRenderPass(), 0);
    mCirclePipeline = pipeline;
}

void ShapeRenderer::InitializeLineObjects()
{
    mLineShader = ShaderManager::Load("Shaders/line.vert.spv", "Shaders/line.frag.spv", "", "", false);
    const Shader &shader = ShaderManager::Get(mLineShader);

    GraphicsPipeline pipeline;
    pipeline.SetVertexShader(shader.vertex);
    pipeline.SetFragmentShader(shader.fragment);
    pipeline.AddDescriptors(TextureManager::GetDescriptor());
    pipeline.AddDescriptors(Renderer::GetBufferDescriptor());
    pipeline.SetCullMode(CullMode::None);
    pipeline.AddBinding(0, sizeof(Vertex), InputRate::Vertex);
    pipeline.AddAttribute(0, 0, ImageFormat::RGB32, offsetof(Vertex, position));
    pipeline.AddAttribute(0, 1, ImageFormat::RG32, offsetof(Vertex, uv));
    pipeline.AddAttribute(0, 2, ImageFormat::RGB32, offsetof(Vertex, normal));
    pipeline.AddAttribute(0, 3, ImageFormat::RGB32, offsetof(Vertex, tangent));
    pipeline.AddAttribute(0, 4, ImageFormat::RGB32, offsetof(Vertex, bitangent));
    pipeline.AddBinding(1, sizeof(LineInstanceData), InputRate::Instance);
    pipeline.AddAttribute(1, 5, ImageFormat::RGBA32, sizeof(glm::vec4) * 0);
    pipeline.AddAttribute(1, 6, ImageFormat::RGBA32, sizeof(glm::vec4) * 1);
    pipeline.AddAttribute(1, 7, ImageFormat::RGBA32, sizeof(glm::vec4) * 2);
    pipeline.AddAttribute(1, 8, ImageFormat::RGBA32, sizeof(glm::vec4) * 3);
    pipeline.AddAttribute(1, 9, ImageFormat::RGBA32, sizeof(glm::vec4) * 4);
    pipeline.EnableDepthWrite(false);
    pipeline.EnableDepthTesting(false);
    pipeline.SetMultisampleCount(Renderer::GetSampleCount());
    pipeline.AddColorBlendAttachment(true);
    pipeline.CreatePipeline(Renderer::GetRenderPass(), 0);
    mLinePipeline = pipeline;
}

void ShapeRenderer::InitializeQuadObjects()
{
    mQuadShader = ShaderManager::Load("Shaders/quad.vert.spv", "Shaders/quad.frag.spv", "", "", false);
    const Shader &shader = ShaderManager::Get(mQuadShader);

    GraphicsPipeline pipeline;
    pipeline.SetVertexShader(shader.vertex);
    pipeline.SetFragmentShader(shader.fragment);
    pipeline.AddDescriptors(TextureManager::GetDescriptor());
    pipeline.AddDescriptors(Renderer::GetBufferDescriptor());
    pipeline.SetCullMode(CullMode::None);
    pipeline.AddBinding(0, sizeof(Vertex), InputRate::Vertex);
    pipeline.AddAttribute(0, 0, ImageFormat::RGB32, offsetof(Vertex, position));
    pipeline.AddAttribute(0, 1, ImageFormat::RG32, offsetof(Vertex, uv));
    pipeline.AddAttribute(0, 2, ImageFormat::RGB32, offsetof(Vertex, normal));
    pipeline.AddAttribute(0, 3, ImageFormat::RGB32, offsetof(Vertex, tangent));
    pipeline.AddAttribute(0, 4, ImageFormat::RGB32, offsetof(Vertex, bitangent));
    pipeline.AddBinding(1, sizeof(QuadInstanceData), InputRate::Instance);
    pipeline.AddAttribute(1, 5, ImageFormat::RGBA32, sizeof(glm::vec4) * 0);
    pipeline.AddAttribute(1, 6, ImageFormat::RGBA32, sizeof(glm::vec4) * 1);
    pipeline.AddAttribute(1, 7, ImageFormat::RGBA32, sizeof(glm::vec4) * 2);
    pipeline.AddAttribute(1, 8, ImageFormat::RGBA32, sizeof(glm::vec4) * 3);
    pipeline.AddAttribute(1, 9, ImageFormat::RGBA32, sizeof(glm::vec4) * 4);
    pipeline.EnableDepthWrite(false);
    pipeline.EnableDepthTesting(false);
    pipeline.SetMultisampleCount(Renderer::GetSampleCount());
    pipeline.AddColorBlendAttachment(true);
    pipeline.CreatePipeline(Renderer::GetRenderPass(), 0);
    mQuadPipeline = pipeline;
}

Transform ShapeRenderer::CircleToTransform(const Circle2D &circle)
{
    Transform transform;
    transform.position = glm::vec3(circle.position, 0);
    transform.scale = glm::vec3(circle.radius * 2.f, circle.radius * 2.f, 0);
    return transform;
}

Transform ShapeRenderer::LineToTransform(const Line2D &line)
{
    const glm::vec2 &start = line.start;
    const glm::vec2 &end = line.end;
    const float &thickness = line.thickness;

    glm::vec2 midpoint = glm::mix(start, end, 0.5);
    glm::vec2 difference = end - start;

    float d = glm::dot(glm::normalize(difference), glm::vec2(-1, 0));
    float ad = glm::degrees(glm::acos(d));
    if (end.y > start.y)
    {
        ad *= -1;
    }
    float dis = glm::distance(start, end);

    Transform transform;
    transform.position = glm::vec3(midpoint, 0);
    transform.scale.y = thickness;
    transform.scale.x = dis;
    transform.rotation.z = ad;

    return transform;
}

Transform ShapeRenderer::QuadToTransform(const Quad2D &quad)
{
    Transform transform;
    transform.position = glm::vec3(quad.position, 0);
    transform.scale = glm::vec3(quad.size, 0);
    transform.rotation.z = quad.rotate;

    return transform;
}
