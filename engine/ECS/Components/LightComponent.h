#pragma once

#include <glm/glm.hpp>

enum class LightType : int
{
    Point       = 0,
    Directional = 1,
    Spot        = 2
};

struct LightComponent
{
    LightType type        = LightType::Point;
    glm::vec3 color       = glm::vec3(1.0f, 1.0f, 1.0f);
    float     intensity   = 4.0f;
    float     range       = 25.0f;  // Attenuation radius for Point / Spot
    float     innerCutoff = 18.0f;  // Inner cone angle in degrees (Spot)
    float     outerCutoff = 30.0f;  // Outer cone angle in degrees (Spot)
    bool      enabled     = true;
    bool      showGizmo   = true;   // Visible light object & wireframe helper in viewport
};
