#include "EntityComponentSystem/EntityComponentSystem.hpp"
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

class Grid2D
{
public:
    void SetCellSize(const glm::vec2 &size)
    {
        mCellSize = size;
    }

    const glm::vec2 &GetCellSize()
    {
        return mCellSize;
    }

    glm::vec2 GetClosestPosition(const glm::vec2 &position) const
    {
        float x = glm::round(position.x / mCellSize.x) * mCellSize.x;
        float y = glm::round(position.y / mCellSize.y) * mCellSize.y;

        return {x, y};
    }

    void GetVisibleCellPositions(const Camera &camera, std::vector<glm::vec2> &positions) const
    {
        positions.clear();
        glm::vec2 cornerVertices[] =
            {
                {-1, -1},
                {1, 1},
                {1, -1},
                {-1, -1},
            };

        for (glm::vec2 &vertex : cornerVertices)
        {
            glm::vec4 vert = glm::inverse(camera.GetProjection() * camera.GetView()) * glm::vec4(vertex, 1, 1);
            vertex = glm::vec2(vert / vert.w);
        }

        int32_t startX = int32_t(cornerVertices[1].x / mCellSize.x);
        int32_t endX = int32_t(cornerVertices[0].x / mCellSize.x);

        int32_t startY = int32_t(cornerVertices[1].y / mCellSize.y);
        int32_t endY = int32_t(cornerVertices[0].y / mCellSize.y);

        for (int32_t x = startX; x <= endX; x++)
        {
            for (int32_t y = startY; y <= endY; y++)
            {
                glm::vec2 pos = {float(x) * mCellSize.x, float(y) * mCellSize.y};
                positions.push_back(pos);
            }
        }
    }

private:
    glm::vec2 mCellSize = {0.5, 0.5};
};

class TrainTrafficControl : public Application
{
    Surface mSurface;
    Camera mCamera;

    MeshID mQuadMesh = (MeshID)UINT64_MAX;
    MaterialID mLineMaterial = (MaterialID)UINT64_MAX;
    MaterialID mCircleMaterial = (MaterialID)UINT64_MAX;

    Scene mScene;

    Entity mCircle1;
    Entity mCircle2;
    Entity mLine;

    Grid2D mGrid;

    std::vector<glm::mat4> mCircleModelMatrices;

    void OnInitialize() override
    {
        Renderer::SetResolution({1920, 1080});
        RendererSpecification spec = GetRendererSpecification();
        spec.deviceType = DeviceType::Dedicated;
        SetRendererSpecification(spec);
    }

    void OnStart() override
    {
        GetWindow().Maximize();
        mCamera.SetCameraType(CameraType::Orthographic);
        mSurface = Renderer::CreateSurface(GetWindow());

        // clang-format off

        std::vector<Vertex> vertices =
            {
                {{ 0.5, 0.5, 0}, {1, 1}, {}, {}, {}},
                {{ 0.5,-0.5, 0}, {1, 0}, {}, {}, {}},
                {{-0.5,-0.5, 0}, {0, 0}, {}, {}, {}},
                {{-0.5, 0.5, 0}, {0, 1}, {}, {}, {}},
            };

        std::vector<uint32_t> indices = 
            {
                0,1,2,2,3,0
            };

        // clang-format on

        mQuadMesh = MeshManager::CreateMesh(vertices, indices);
        std::shared_ptr<Material> lineMaterial = std::make_shared<Material>();
        lineMaterial->shader = ShaderManager2::Load("Shaders/bezier.vert.spv", "Shaders/bezier.frag.spv");
        lineMaterial->enableBlending = true;
        lineMaterial->enableDepthTest = true;
        lineMaterial->enableDepthWrite = true;
        lineMaterial->cullMode = CullMode::None;

        std::shared_ptr<Material> circleMaterial = std::make_shared<Material>();
        circleMaterial->shader = ShaderManager2::Load("Shaders/circle.vert.spv", "Shaders/circle.frag.spv");
        circleMaterial->enableBlending = true;
        circleMaterial->enableDepthTest = true;
        circleMaterial->enableDepthWrite = true;
        circleMaterial->cullMode = CullMode::None;

        mLineMaterial = MaterialManager::AddMaterial(lineMaterial);
        mCircleMaterial = MaterialManager::AddMaterial(circleMaterial);

        mGrid.SetCellSize(mGridSize);
    }

    glm::vec2 mGridSize = {0.1, 0.1};

    void OnUpdate() override
    {
        mCamera.SetZoom(glm::mix(mCamera.GetZoom(), mImmediateZoom, 0.1));
        mCamera.SetAspectRatio(float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y));
        mCamera.Calculate();

        mGrid.SetCellSize({0.05 * mImmediateZoom, 0.05 * mImmediateZoom});

        Renderer::BeginFrame(mCamera);

        const auto &lineEntities = mScene.GetEntities<Line2D>();
        for (const auto &[entity, line] : lineEntities)
        {
            std::shared_ptr<Mesh> mesh = MeshManager::GetMesh(mQuadMesh);
            std::shared_ptr<Material> material = MaterialManager::GetMaterial(mLineMaterial);
            Transform transform = CalculateTransformFromLinePoints(line.start, line.end);

            Renderer::Submit(*mesh, *material, transform);
        }

        const auto &circleEntities = mScene.GetEntities<Circle2D>();
        for (const auto &[entity, circle] : circleEntities)
        {
            std::shared_ptr<Mesh> mesh = MeshManager::GetMesh(mQuadMesh);
            std::shared_ptr<Material> material = MaterialManager::GetMaterial(mCircleMaterial);

            Transform transform;
            transform.scale = glm::vec3(0.05);
            transform.position = glm::vec3(circle.position, 0);

            Renderer::Submit(*mesh, *material, transform);
        }

        mGrid.GetVisibleCellPositions(mCamera, mGridPositions);

        for (int i = 0; i < mGridPositions.size(); i++)
        {
            std::shared_ptr<Mesh> mesh = MeshManager::GetMesh(mQuadMesh);
            std::shared_ptr<Material> material = MaterialManager::GetMaterial(mCircleMaterial);

            Transform transform;
            transform.scale = glm::vec3(0.005 * mImmediateZoom);
            transform.position = glm::vec3(mGridPositions[i], 0);

            Renderer::Submit(*mesh, *material, transform);
        }

        Renderer::EndFrame(glm::vec4(0.01, 0.01, 0.01, 1));

        Renderer::Present(mSurface);
    }

    std::vector<glm::vec2> mGridPositions;

    Transform
    CalculateTransformFromLinePoints(const glm::vec2 &start, const glm::vec2 &end, float thickness = 0.1f)
    {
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

    glm::vec2 mMousePosition{};

    bool mPlaceLine = true;
    glm::vec2 mStartPos = glm::vec2(0);
    glm::vec2 mEndPos = glm::vec2(0);

    Entity mCurrentEntity;

    glm::vec2 *mEditingPos = nullptr;

    bool mMoveScreen = false;

    void OnMouseButtonPress(MouseButton button) override
    {
        if (button == MouseButton::Left)
        {
            if (!mCurrentEntity.IsValid())
            {
                mCurrentEntity = mScene.CreateEntity("Line");
                Line2D &line = mCurrentEntity.AddComponent<Line2D>();
                line.start = mGrid.GetClosestPosition(GetWorldMousePos());
                line.end = mGrid.GetClosestPosition(GetWorldMousePos());
            }
        }

        if (button == MouseButton::Right)
        {
            if (mEditingPos == nullptr)
            {
                auto &lineEntities = mScene.GetEntities<Line2D>();
                for (auto &[entity, line] : lineEntities)
                {
                    if (glm::distance(line.start, mGrid.GetClosestPosition(GetWorldMousePos())) < glm::length(mGrid.GetCellSize()))
                    {
                        mEditingPos = &line.start;
                        break;
                    }
                    if (glm::distance(line.end, mGrid.GetClosestPosition(GetWorldMousePos())) < glm::length(mGrid.GetCellSize()))
                    {
                        mEditingPos = &line.end;
                        break;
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

    glm::vec2 mMouseOffset = glm::vec2(0);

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

    glm::vec2 GetWorldMousePos()
    {
        return mMousePosition + glm::vec2(mCamera.GetPosition());
    }

    void OnEnd() override
    {
    }

    void OnScroll(const glm::vec2 &scroll) override
    {
        mImmediateZoom += scroll.y;
        if (mImmediateZoom < 1.f)
        {
            mImmediateZoom = 1.f;
        }
    }

    float mImmediateZoom = 1.f;

    void OnWindowResize(const glm::uvec2 &size) override
    {
        Renderer::ResizeSurface(mSurface);
    }

    void OnKeyPress(Key key) override
    {
        if (key == Key::Escape)
        {
            Close();
        }
    }
};

CREATE_APPLICATION(TrainTrafficControl);