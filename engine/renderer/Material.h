#pragma once

#include "Shader.h"
#include "Camera.h"
#include "LightComponent.h"
#include "TransformComponent.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct RenderLight
{
    LightComponent component;
    TransformComponent transform;
};

class Material
{
public:
    Shader*      shader      = nullptr;
    glm::vec3    color       = glm::vec3(0.85f, 0.85f, 0.88f);
    unsigned int textureID   = 0;
    bool         useTexture  = false;
    float        shininess   = 32.0f;
    float        specularStr = 0.5f;

    void Bind(const glm::mat4& model,
              const Camera& camera,
              const glm::vec3* colorOverride = nullptr) const
    {
        if (!shader) return;
        shader->use();
        shader->setMat4("model", model);
        shader->setMat4("view", camera.GetViewMatrix());
        shader->setMat4("projection", camera.GetProjection());
        shader->setVec3("objectColor", colorOverride ? *colorOverride : color);
        shader->setVec3("viewPos", camera.Position);
        shader->setFloat("shininess", shininess);
        shader->setFloat("specularStrength", specularStr);

        bool bindTex = useTexture && textureID != 0;
        shader->setBool("useTexture", bindTex);
        if (bindTex) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, textureID);
            shader->setInt("texture1", 0);
        }
    }

    void BindLights(const std::vector<RenderLight>& lights,
                    const glm::vec3& ambientColor = glm::vec3(0.22f, 0.24f, 0.28f)) const
    {
        if (!shader) return;
        shader->use();
        shader->setVec3("ambientColor", ambientColor);

        constexpr int MAX_LIGHTS = 16;
        int count = static_cast<int>(lights.size());
        if (count > MAX_LIGHTS) count = MAX_LIGHTS;
        shader->setInt("lightCount", count);

        for (int i = 0; i < count; ++i)
        {
            const auto& lc = lights[i].component;
            const auto& tr = lights[i].transform;
            std::string prefix = "lights[" + std::to_string(i) + "].";

            shader->setInt(prefix + "type", static_cast<int>(lc.type));
            shader->setVec3(prefix + "position", tr.position);
            shader->setVec3(prefix + "direction", tr.GetForward());
            shader->setVec3(prefix + "color", lc.color);
            shader->setFloat(prefix + "intensity", lc.intensity);
            shader->setFloat(prefix + "range", lc.range);
            shader->setFloat(prefix + "innerCutoff", glm::cos(glm::radians(lc.innerCutoff)));
            shader->setFloat(prefix + "outerCutoff", glm::cos(glm::radians(lc.outerCutoff)));
        }
    }
};
