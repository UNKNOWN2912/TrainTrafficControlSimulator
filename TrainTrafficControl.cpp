#include "EntityComponentSystem/EntityComponentSystem.hpp"
#include "Grid.hpp"
#include "Script.hpp"
#include "ShapeRenderer.hpp"
#include <Engine.hpp>
#include <thread>

glm::vec4 RandomNDCVector()
{
    return glm::vec4(drand48(), drand48(), drand48(), drand48()) * 2.f - 1.f;
}

struct ShapeComponent
{
    std::vector<Line2D> lines;
    std::vector<Circle2D> circles;
    std::vector<Quad2D> quads;
};

class TrainTrafficControl : public Application
{
    ShapeRenderer mShapeRenderer;
    Surface mSurface;
    Grid2D mGrid;
    Camera mCamera;
    Scene mScene;
    Entity mLine;
    Entity mCurrentEntity;

    glm::vec2 mGridSize = {0.1, 0.1};
    glm::vec2 mMousePosition{};
    glm::vec2 mStartPos = glm::vec2(0);
    glm::vec2 mEndPos = glm::vec2(0);
    glm::vec2 *mEditingPos = nullptr;
    glm::vec2 mMouseOffset = glm::vec2(0);
    std::vector<glm::vec2> mGridPositions;

    float mImmediateZoom = 1.f;
    bool mMoveScreen = false;
    bool mPlaceLine = true;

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
        mGrid.SetCellSize(mGridSize);

        mShapeRenderer.Initialize();

        auto &scriptEntities = mScene.GetEntities<Script *>();
        for (auto &[entity, script] : scriptEntities)
        {
            script->OnStart();
        }

        mGrid.SetCellSize({0.5, 0.5});
    }

    glm::vec4 mCorner1 = glm::vec4(0);
    glm::vec4 mCorner2 = glm::vec4(0);

    void OnUpdate() override
    {
        CHROME_ENABLE_TRACING();
        auto &scriptEntities = mScene.GetEntities<Script *>();
        for (auto &[entity, script] : scriptEntities)
        {
            script->OnUpdate();
        }

        mCamera.SetZoom(glm::mix(mCamera.GetZoom(), mImmediateZoom, 0.1));
        mCamera.SetAspectRatio(float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y));
        mCamera.Calculate();

        mCorner1 = mCamera.GetInverseProjectionView() * glm::vec4(-1, -1, 0, 1);
        mCorner2 = mCamera.GetInverseProjectionView() * glm::vec4(1, 1, 0, 1);

        Renderer::BeginFrame(mCamera);

        mGrid.GetVisibleCellPositions(mCamera, mGridPositions);
        for (const auto &position : mGridPositions)
        {
            float length = glm::length(position);

            Circle2D circle;
            circle.position = position;
            circle.color = glm::vec4(1);
            circle.radius = 0.005f * mImmediateZoom;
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

        const auto &shapeEntities = mScene.GetEntities<ShapeComponent>();
        for (const auto &[entity, shapes] : shapeEntities)
        {
            for (const Circle2D &circle : shapes.circles)
            {
                mShapeRenderer.DrawCircle(circle);
            }
            for (const Line2D &line : shapes.lines)
            {
                mShapeRenderer.DrawLine(line);
            }
            for (const Quad2D &quad : shapes.quads)
            {
                mShapeRenderer.DrawQuad(quad);
            }
        }

        mShapeRenderer.Flush();
        Renderer::EndFrame(glm::vec4(0.01, 0.01, 0.01, 1));

        Renderer::Present(mSurface);

        CHROME_DISABLE_TRACING();
    }

    uint8_t GetPointOutCode(const glm::vec2 &point, const glm::vec2 &corner1, const glm::vec2 &corner2)
    {
        CHROME_TRACE_FUNCTION();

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
                line.color = glm::vec4(glm::vec3(0.952, 0.960, 0.207), 1);
                line.thickness = 0.2f;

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

                    if (sDistance < minDistance && sDistance < glm::length(mGrid.GetCellSize() * 0.1f))
                    {
                        minDistance = sDistance;
                        mEditingPos = &line.start;
                    }
                    else if (eDistance < minDistance && eDistance < glm::length(mGrid.GetCellSize() * 0.1f))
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
