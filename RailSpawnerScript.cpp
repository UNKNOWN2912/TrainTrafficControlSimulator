#pragma once
#include "Grid.hpp"
#include "Maths/Color.hpp"
#include "Script.hpp"
#include "ShapeRenderer.hpp"

class RailSpawnerScript : public Script
{
public:
    RailSpawnerScript(Camera &camera, Grid2D &grid) : mCamera(camera), mGrid(grid)
    {
    }

    void OnUpdate() override
    {
        if (mEditEndPos != nullptr)
        {
            HideCursor();
        }
    }

    void OnMouseMove(const glm::vec2 &position, const glm::vec2 & /*offset*/) override
    {
        mMouseWorldPos = (position / glm::vec2(GetWindow().GetSize())) * 2.f - 1.f;
        mMouseWorldPos = mCamera.ScreenToWorld(mMouseWorldPos);

        mMouseWorldPos = mGrid.GetClosestPosition(mMouseWorldPos);

        if (mEditEndPos != nullptr)
        {
            *mEditEndPos = mMouseWorldPos;
        }
    }

    void OnMousePress(MouseButton button) override
    {
        if (button == MouseButton::Left)
        {

            Scene &scene = GetScene();
            Entity entity = scene.CreateEntity("RailEntity");
            entity.AddComponent<Transform>();
            Line2D &line = entity.AddComponent<Line2D>();
            line.start = glm::vec2(0);
            line.end = glm::vec2(0);
            line.thickness = 0.05;
            line.color = HexColor4(0xffffffff);

            mEditStartPos = &line.start;
            mEditEndPos = &line.end;

            *mEditStartPos = mMouseWorldPos;
            *mEditEndPos = mMouseWorldPos;
        }
    }

    void OnMouseRelease(MouseButton button) override
    {
        if (button == MouseButton::Left)
        {
            *mEditEndPos = mMouseWorldPos;
            mEditEndPos = nullptr;
            mEditStartPos = nullptr;
        }
    }

    Entity mEditEntity;
    Camera &mCamera;
    Grid2D &mGrid;

    glm::vec2 mMouseWorldPos = glm::vec3(0);
    glm::vec2 *mEditStartPos = nullptr;
    glm::vec2 *mEditEndPos = nullptr;

    NON_COPYABLE_SCRIPT(RailSpawnerScript);
};