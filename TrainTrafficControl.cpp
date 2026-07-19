#include "EntityComponentSystem/EntityComponentSystem.hpp"
#include "Grid.hpp"
#include "Script.hpp"
#include <Engine.hpp>
#include <thread>

glm::vec4 RandomNDCVector()
{
    return glm::vec4(drand48(), drand48(), drand48(), drand48()) * 2.f - 1.f;
}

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
    glm::vec2 position;
    glm::vec2 size;
    glm::vec4 color = {1, 1, 1, 1};
};

class ShapeRenderer
{
public:
    void Initialize()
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

    void DrawLine(const Line2D &line)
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

    void DrawCircle(const Circle2D &circle)
    {
        Transform transform = CircleToTransform(circle);
        mCircleInstanceData.push_back({transform.GetMatrix(), circle.color});
    }

    void DrawQuad(const Quad2D &quad)
    {
        Transform transform = QuadToTransform(quad);
        mQuadInstanceData.push_back({transform.GetMatrix(), quad.color});
    }

    void Flush()
    {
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
            renderCommand.indexCount = mQuadMesh.GetIndexBuffer().size / sizeof(uint32_t);

            renderCommand.pipelineSettings.cullMode = CullMode::None;
            renderCommand.pipelineSettings.enableDepthTest = true;
            renderCommand.pipelineSettings.enableDepthWrite = true;

            renderCommand.instanceBuffer = &mLineInstanceBuffer;
            renderCommand.instanceCount = mLineInstanceData.size();

            Renderer::Submit(renderCommand);
            LOG("Line: {}", mLineInstanceData.size());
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
            renderCommand.indexCount = mQuadMesh.GetIndexBuffer().size / sizeof(uint32_t);

            renderCommand.pipelineSettings.cullMode = CullMode::None;
            renderCommand.pipelineSettings.enableDepthTest = true;
            renderCommand.pipelineSettings.enableDepthWrite = true;

            renderCommand.instanceBuffer = &mCircleInstanceBuffer;
            renderCommand.instanceCount = mCircleInstanceData.size();

            Renderer::Submit(renderCommand);

            mCircleInstanceData.clear();
        }
    }

private:
    void InitializeCircleObjects()
    {
        mCircleShader = ShaderManager2::Load("Shaders/circle.vert.spv", "Shaders/circle.frag.spv", "", "", false);
        const Shader &shader = ShaderManager2::Get(mCircleShader);

        GraphicsPipeline pipeline;
        pipeline.SetVertexShader(shader.vertex);
        pipeline.SetFragmentShader(shader.fragment);
        pipeline.AddDescriptors(TextureManager::GetDescriptor());
        pipeline.AddDescriptors(Renderer::GetBufferDescriptor());
        pipeline.SetCullMode(CullMode::Back);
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
        pipeline.EnableDepthWrite(true);
        pipeline.EnableDepthTesting(true);
        pipeline.SetMultisampleCount(Renderer::GetSampleCount());
        pipeline.AddColorBlendAttachment(true);
        pipeline.CreatePipeline(Renderer::GetRenderPass(), 0);
        mCirclePipeline = pipeline;
    }

    void InitializeLineObjects()
    {
        mLineShader = ShaderManager2::Load("Shaders/bezier.vert.spv", "Shaders/bezier.frag.spv", "", "", false);
        const Shader &shader = ShaderManager2::Get(mLineShader);

        GraphicsPipeline pipeline;
        pipeline.SetVertexShader(shader.vertex);
        pipeline.SetFragmentShader(shader.fragment);
        pipeline.AddDescriptors(TextureManager::GetDescriptor());
        pipeline.AddDescriptors(Renderer::GetBufferDescriptor());
        pipeline.SetCullMode(CullMode::Back);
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
        pipeline.EnableDepthWrite(true);
        pipeline.EnableDepthTesting(true);
        pipeline.SetMultisampleCount(Renderer::GetSampleCount());
        pipeline.AddColorBlendAttachment(true);
        pipeline.CreatePipeline(Renderer::GetRenderPass(), 0);
        mLinePipeline = pipeline;
    }

    void InitializeQuadObjects()
    {
    }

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

    Transform CircleToTransform(const Circle2D &circle)
    {
        Transform transform;
        transform.position = glm::vec3(circle.position, 0);
        transform.scale = glm::vec3(circle.radius * 2.f, circle.radius * 2.f, 0);
        return transform;
    }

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

    Transform LineToTransform(const Line2D &line)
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

    /////////////////////  Quad  ////////////////////////////
    struct QuadInstanceData
    {
        glm::mat4 model = glm::mat4(1.f);
        glm::vec4 color = glm::vec4(0);
    };
    ShaderID mQuadShader = (ShaderID)UINT64_MAX;
    GraphicsPipeline mQuadPipeline;
    InstanceBuffer mQuadInstanceBuffer;
    std::vector<QuadInstanceData> mQuadInstanceData;

    Transform QuadToTransform(const Quad2D &quad)
    {
        Transform transform;
        transform.position = glm::vec3(quad.position, 0);
        transform.scale = glm::vec3(quad.size, 0);
        transform.rotation.z = quad.rotate;

        return transform;
    }
};

class TrainTrafficControl : public Application
{
    ShapeRenderer mShapeRenderer;

    Surface mSurface;
    Camera mCamera;

    Scene mScene;

    Entity mLine;

    glm::vec2 mGridSize = {0.1, 0.1};

    Grid2D mGrid;

    glm::vec2 mMousePosition{};

    bool mPlaceLine = true;
    glm::vec2 mStartPos = glm::vec2(0);
    glm::vec2 mEndPos = glm::vec2(0);

    Entity mCurrentEntity;

    glm::vec2 *mEditingPos = nullptr;

    bool mMoveScreen = false;

    float mImmediateZoom = 1.f;
    glm::vec2 mMouseOffset = glm::vec2(0);

    std::vector<glm::vec2> mGridPositions;

    void OnInitialize() override
    {
        Renderer::SetResolution({1920, 1080});
        RendererSpecification spec = GetRendererSpecification();
        spec.deviceType = DeviceType::Integrated;
        SetRendererSpecification(spec);
    }

    void OnStart() override
    {
        GetWindow().Maximize();
        mCamera.SetCameraType(CameraType::Orthographic);
        mSurface = Renderer::CreateSurface(GetWindow());
        mGrid.SetCellSize(mGridSize);

        mShapeRenderer.Initialize();

        auto &scriptEntities = mScene.GetEntities<Script *>();
        for (auto &[entity, script] : scriptEntities)
        {
            script->OnStart();
        }

        // for (int i = 0; i < 10000; i++)
        // {
        //     Entity entity = mScene.CreateEntity("1");
        //     Line2D &line = entity.AddComponent<Line2D>();
        //     line.color = glm::vec4(glm::vec3(RandomNDCVector()), 1);
        //     line.start = RandomNDCVector() * 100.f;
        //     line.end = RandomNDCVector() * 100.f;

        //     mTrackEntities.push_back(entity);
        // }
    }

    glm::vec4 mCorner1 = glm::vec4(0);
    glm::vec4 mCorner2 = glm::vec4(0);

    void OnUpdate() override
    {
        auto &scriptEntities = mScene.GetEntities<Script *>();
        for (auto &[entity, script] : scriptEntities)
        {
            script->OnUpdate();
        }

        mCamera.SetZoom(glm::mix(mCamera.GetZoom(), mImmediateZoom, 0.1));
        mCamera.SetAspectRatio(float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y));
        mCamera.Calculate();

        mCorner1 = glm::inverse(mCamera.GetProjection() * mCamera.GetView()) * glm::vec4(-1, -1, 0, 1);
        mCorner2 = glm::inverse(mCamera.GetProjection() * mCamera.GetView()) * glm::vec4(1, 1, 0, 1);

        mGrid.SetCellSize({0.1 * mImmediateZoom, 0.1 * mImmediateZoom});

        Renderer::BeginFrame(mCamera);

        mGrid.GetVisibleCellPositions(mCamera, mGridPositions);
        for (int i = 0; i < mGridPositions.size(); i++)
        {
            Circle2D circle;
            circle.position = mGridPositions[i];
            circle.color = glm::vec4(1);
            circle.radius = 0.005f * mCamera.GetZoom();
            mShapeRenderer.DrawCircle(circle);
        }

        const auto &lineEntities = mScene.GetEntities<Line2D>();
        for (const auto &[entity, line] : lineEntities)
        {

            uint8_t startOutCode = GetPointOutCode(line.start, mCorner1, mCorner2);
            uint8_t endOutCode = GetPointOutCode(line.end, mCorner1, mCorner2);

            if ((startOutCode & endOutCode) != 0)
            {
                continue;
            }

            mShapeRenderer.DrawLine(line);
        }

        const auto &circleEntities = mScene.GetEntities<Circle2D>();
        for (const auto &[entity, circle] : circleEntities)
        {
            mShapeRenderer.DrawCircle(circle);
        }

        // DrawCircles();

        mShapeRenderer.Flush();

        Renderer::EndFrame(glm::vec4(0.01, 0.01, 0.01, 1));

        Renderer::Present(mSurface);
    }

    uint8_t GetPointOutCode(const glm::vec2 &point, const glm::vec2 &corner1, const glm::vec2 &corner2)
    {
        uint8_t outcode = 0b00000000;

        const uint8_t leftCode = 0b00000001;
        const uint8_t rightCode = 0b00000010;
        const uint8_t topCode = 0b00000100;
        const uint8_t bottomCode = 0b00001000;

        if (point.x > corner1.x)
        {
            outcode |= leftCode;
        }

        if (point.x < corner2.x)
        {
            outcode |= rightCode;
        }

        if (point.y > corner1.y)
        {
            outcode |= topCode;
        }

        if (point.y < corner2.y)
        {
            outcode |= bottomCode;
        }

        return outcode;
    }

    uint8_t IsLineOutOfScreen(const Line2D &line, const glm::vec2 &corner1, const glm::vec2 &corner2)
    {
        uint8_t startOutCode = GetPointOutCode(line.start, corner1, corner2);
        uint8_t endOutCode = GetPointOutCode(line.end, corner1, corner2);

        return (startOutCode & endOutCode) != 0;
    }

    void OnMouseButtonPress(MouseButton button) override
    {
        if (mEraseMode)
        {
            return;
        }

        if (button == MouseButton::Left)
        {
            if (!mCurrentEntity.IsValid())
            {
                mCurrentEntity = mScene.CreateEntity("Line");
                Line2D &line = mCurrentEntity.AddComponent<Line2D>();
                line.start = mGrid.GetClosestPosition(GetWorldMousePos());
                line.end = mGrid.GetClosestPosition(GetWorldMousePos());
                line.color = glm::vec4(drand48(), drand48(), drand48(), 1);

                mTrackEntities.push_back(mCurrentEntity);
            }
        }

        if (button == MouseButton::Right)
        {
            if (mEditingPos == nullptr)
            {
                auto &lineEntities = mScene.GetEntities<Line2D>();
                float minDistance = FLT_MAX;

                for (auto &[entity, line] : lineEntities)
                {
                    float sDistance = glm::distance(line.start, GetWorldMousePos());
                    float eDistance = glm::distance(line.end, GetWorldMousePos());

                    if (sDistance < minDistance && sDistance < glm::length(mGrid.GetCellSize()))
                    {
                        minDistance = sDistance;
                        mEditingPos = &line.start;
                    }
                    else if (eDistance < minDistance && eDistance < glm::length(mGrid.GetCellSize()))
                    {
                        minDistance = eDistance;
                        mEditingPos = &line.end;
                    }
                }
            }
        }

        if (button == MouseButton::Middle)
        {
            mMoveScreen = true;
        }
    }

    void OnMouseButtonRelease(MouseButton button) override
    {
        if (mEraseMode)
        {
            return;
        }

        if (button == MouseButton::Left)
        {
            if (mCurrentEntity.IsValid())
            {
                Line2D &line = mCurrentEntity.GetComponent<Line2D>();
                line.end = mGrid.GetClosestPosition(GetWorldMousePos());

                mCurrentEntity = {};
            }
        }

        if (mEditingPos != nullptr)
        {
            *mEditingPos = mGrid.GetClosestPosition(GetWorldMousePos());
            mEditingPos = nullptr;
        }

        if (button == MouseButton::Middle)
        {
            mMoveScreen = false;
        }
    }

    bool IsPointOnLine(glm::vec2 point, const Line2D &line)
    {

        glm::vec2 startToPoint = glm::normalize(point - line.start);
        glm::vec2 endToPoint = glm::normalize(point - line.end);

        float d = glm::dot(startToPoint, endToPoint);

        return (d < -0.995f);
    }

    void OnMouseMove(const glm::vec2 &position, const glm::vec2 &offset) override
    {
        float aspectRatio = float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y);

        glm::vec2 prev = mMousePosition;

        mMousePosition = position / glm::vec2(GetWindow().GetSize());
        mMousePosition.x = (mMousePosition.x * 2.f) - 1.f;
        mMousePosition.y = (mMousePosition.y * 2.f) - 1.f;

        mMousePosition.x *= -aspectRatio * mCamera.GetZoom();
        mMousePosition.y *= -1 * mCamera.GetZoom();

        mMouseOffset = mMousePosition - prev;

        if (!mEraseMode)
        {
            if (mCurrentEntity.IsValid())
            {
                Line2D &line = mCurrentEntity.GetComponent<Line2D>();
                line.end = mGrid.GetClosestPosition(GetWorldMousePos());
            }

            if (mEditingPos != nullptr)
            {
                *mEditingPos = mGrid.GetClosestPosition(GetWorldMousePos());
            }

            if (mMoveScreen)
            {
                mCamera.SetPosition(mCamera.GetPosition() - glm::vec3(mMouseOffset, 0));
            }
        }
        else
        {
            for (int i = 0; i < mTrackEntities.size(); i++)
            {
                Entity entity = mTrackEntities[i];
                const Line2D &line = entity.GetComponent<Line2D>();

                if (IsPointOnLine(GetWorldMousePos(), line))
                {
                    entity.RemoveComponent<Line2D>();
                    mTrackEntities.erase(mTrackEntities.begin() + i);
                }
            }
        }
    }

    glm::vec2 GetWorldMousePos()
    {
        return mMousePosition + glm::vec2(mCamera.GetPosition());
    }

    void OnEnd() override
    {
        auto &scriptEntities = mScene.GetEntities<Script *>();
        for (auto &[entity, script] : scriptEntities)
        {
            script->OnUpdate();
        }
    }

    std::vector<Entity> mTrackEntities;

    void OnScroll(const glm::vec2 &scroll) override
    {
        mImmediateZoom += scroll.y;
        if (mImmediateZoom < 1.f)
        {
            mImmediateZoom = 1.f;
        }
    }

    void OnWindowResize(const glm::uvec2 &size) override
    {
        Renderer::ResizeSurface(mSurface);
    }

    bool mEraseMode = false;

    void OnKeyPress(Key key) override
    {
        if (key == Key::Escape)
        {
            Close();
        }

        if (key == Key::E)
        {
            mEraseMode = true;
        }

        if (key == Key::R)
        {
            mScene.Clear();
            mTrackEntities.clear();
            for (int i = 0; i < 4000; i++)
            {
                Entity entity = mScene.CreateEntity("1");
                Line2D &line = entity.AddComponent<Line2D>();
                line.color = glm::vec4(glm::vec3(RandomNDCVector()), 1);
                line.start = RandomNDCVector() * 100.f;
                line.end = RandomNDCVector() * 100.f;

                line.start = mGrid.GetClosestPosition(line.start);
                line.end = mGrid.GetClosestPosition(line.end);

                mTrackEntities.push_back(entity);
            }
        }
    }

    void OnKeyRelease(Key key) override
    {
        if (key == Key::E)
        {
            mEraseMode = false;
        }
    }
};

CREATE_APPLICATION(TrainTrafficControl);