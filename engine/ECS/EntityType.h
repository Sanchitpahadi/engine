#pragma once

#include <string>

enum class EntityType
{
    Empty,
    Cube,
    Sphere,
    PointLight,
    DirectionalLight,
    SpotLight
};

struct CreateEntityRequest
{
    EntityType type;
    std::string name;
};
