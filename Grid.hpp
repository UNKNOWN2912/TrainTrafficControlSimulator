#pragma once
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include "Renderer/Camera.hpp"
#include <glm/glm.hpp>

class Grid2D
{
public:
    void SetCellSize(const glm::vec2 &size);
    const glm::vec2 &GetCellSize();
    glm::vec2 GetClosestPosition(const glm::vec2 &position) const;
    void GetVisibleCellPositions(const Camera &camera, std::vector<glm::vec2> &positions) const;

private:
    glm::vec2 mCellSize = {0.5, 0.5};
};