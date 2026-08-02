#include "Grid.hpp"
#include "Core/Macro.hpp"

void Grid2D::SetCellSize(const glm::vec2 &size)
{
    mCellSize = size;
}

const glm::vec2 &Grid2D::GetCellSize()
{
    return mCellSize;
}

glm::vec2 Grid2D::GetClosestPosition(const glm::vec2 &position) const
{
    float x = glm::round(position.x / mCellSize.x) * mCellSize.x;
    float y = glm::round(position.y / mCellSize.y) * mCellSize.y;

    return {x, y};
}

void Grid2D::GetVisibleCellPositions(const Camera &camera, std::vector<glm::vec2> &positions) const
{
    CHROME_TRACE_FUNCTION();

    positions.clear();
    glm::vec2 cornerVertices[] =
        {
            {-1, -1},
            {1, 1},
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
