#pragma once
#include "Grid.hpp"
#include "Script.hpp"
#include "ShapeRenderer.hpp"

class CursorScript : public Script
{
public:
    CursorScript(Grid2D &grid, Camera &camera) : mGrid(grid), mCamera(camera)
    {
    }

    void OnUpdate() override
    {
        Quad2D &quad = GetComponent<Quad2D>();
        quad.position = mGrid.GetClosestPosition(mMouseWorldPos);
        quad.size = glm::vec2(0.03f * mCamera.GetZoom());
        quad.color = glm::vec4(1, 1, 0, 1);
    }

    void OnMouseMove(const glm::vec2 &position, const glm::vec2 & /*offset*/) override
    {
        mMouseWorldPos = position / glm::vec2(GetWindow().GetSize()) * 2.f - 1.f;
        mMouseWorldPos = mCamera.ScreenToWorld(mMouseWorldPos);
    }

private:
    Grid2D &mGrid;
    Camera &mCamera;

    glm::vec2 mMouseWorldPos = glm::vec2(0);

    NON_COPYABLE_SCRIPT(CursorScript);
};