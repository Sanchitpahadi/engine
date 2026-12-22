#pragma once

#include "Scene.h"
#include "GridRenderer.h"
#include "LightGizmoRenderer.h"
#include "Shader.h"
#include <unordered_set>
#include <vector>

class RenderSystem
{
public:
    void Init(Shader* lightShader = nullptr)
    {
        m_Grid.Init();
        m_LightGizmos.Init(lightShader);
    }

    void Update(const Scene& scene, Renderer& renderer, const Camera& camera, Entity selected)
    {
        // Gather all active scene lights once per frame
        std::vector<RenderLight> activeLights;
        activeLights.reserve(scene.lights.size());
        for (const auto& [entity, lc] : scene.lights)
        {
            if (!lc.enabled) continue;
            if (!scene.transforms.count(entity)) continue;
            activeLights.push_back({ lc, scene.transforms.at(entity) });
        }

        // Upload lights once per unique shader program
        std::unordered_set<unsigned int> uploadedShaders;

        for (const auto& [entity, meshRenderer] : scene.meshRenderers)
        {
            if (!meshRenderer.mesh || !meshRenderer.material || !meshRenderer.material->shader)
                continue;
            if (!scene.transforms.count(entity))
                continue;

            const auto& transform = scene.transforms.at(entity);
            Material*   material  = meshRenderer.material;

            unsigned int progID = material->shader->ID;
            if (progID != 0 && uploadedShaders.insert(progID).second)
            {
                material->BindLights(activeLights);
            }

            // Slight bright highlight tint for selected mesh without mutating material state
            glm::vec3 highlightColor = glm::mix(material->color, glm::vec3(1.0f, 0.85f, 1.0f), 0.35f);
            material->Bind(
                transform.GetMatrix(),
                camera,
                (entity == selected) ? &highlightColor : nullptr
            );

            renderer.Draw(*meshRenderer.mesh);
        }

        // Infinite editor grid
        m_Grid.Draw(camera.GetViewMatrix(), camera.GetProjection(), 0.1f, 1000.0f);

        // Visible Light objects & Unity/Unreal-style wireframe gizmos
        m_LightGizmos.Draw(scene, camera, selected);
    }

private:
    GridRenderer       m_Grid;
    LightGizmoRenderer m_LightGizmos;
};
