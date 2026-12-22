#pragma once

#include "GameState.h"
#include "Scene.h"
#include "DefaultManager.h"
#include "AssetManager.h"
#include "TransformComponent.h"
#include "LightComponent.h"

class EntityFactory
{
public:
    static Entity Create(Scene* scene, const CreateEntityRequest& req)
    {
        Entity e = scene->CreateEntity(req.name);

        switch (req.type)
        {
            case EntityType::Cube:
            {
                auto& mr    = scene->meshRenderers[e];
                mr.mesh     = DefaultManager::GetCubeMesh();
                mr.material = AssetManager::Get().CreateMaterial();
                mr.material->color = glm::vec3(0.8f, 0.8f, 0.8f);
                break;
            }

            case EntityType::Sphere:
            {
                auto& mr    = scene->meshRenderers[e];
                mr.mesh     = DefaultManager::GetSphereMesh();
                mr.material = AssetManager::Get().CreateMaterial();
                mr.material->color = glm::vec3(0.8f, 0.8f, 0.8f);
                break;
            }

            case EntityType::PointLight:
            {
                LightComponent lc;
                lc.type      = LightType::Point;
                lc.color     = glm::vec3(1.0f, 0.9f, 0.2f);
                lc.intensity = 4.0f;
                lc.range     = 25.0f;
                scene->lights[e] = lc;
                scene->transforms[e].position = glm::vec3(0.0f, 4.0f, 0.0f);
                break;
            }

            case EntityType::DirectionalLight:
            {
                LightComponent lc;
                lc.type      = LightType::Directional;
                lc.color     = glm::vec3(1.0f, 0.95f, 0.85f);
                lc.intensity = 1.2f;
                scene->lights[e] = lc;
                scene->transforms[e].position = glm::vec3(0.0f, 8.0f, 0.0f);
                scene->transforms[e].rotation = glm::vec3(-25.0f, 0.0f, 20.0f);
                break;
            }

            case EntityType::SpotLight:
            {
                LightComponent lc;
                lc.type        = LightType::Spot;
                lc.color       = glm::vec3(1.0f, 0.2f, 0.2f);
                lc.intensity   = 6.0f;
                lc.range       = 30.0f;
                lc.innerCutoff = 18.0f;
                lc.outerCutoff = 30.0f;
                scene->lights[e] = lc;
                scene->transforms[e].position = glm::vec3(0.0f, 6.0f, 0.0f);
                break;
            }

            default:
                break;
        }

        return e;
    }

    static Entity CreateLight(Scene* scene,
                              const std::string& name,
                              LightType type,
                              const glm::vec3& position,
                              const glm::vec3& color,
                              float intensity = 4.0f,
                              float range = 25.0f,
                              const glm::vec3& rotation = glm::vec3(0.0f))
    {
        Entity e = scene->CreateEntity(name);
        scene->transforms[e].position = position;
        scene->transforms[e].rotation = rotation;

        LightComponent lc;
        lc.type      = type;
        lc.color     = color;
        lc.intensity = intensity;
        lc.range     = range;
        lc.enabled   = true;
        lc.showGizmo = true;
        scene->lights[e] = lc;
        return e;
    }
};
