#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "Shader.h"
#include "Scene.h"
#include "Camera.h"

class LightGizmoRenderer
{
public:
    LightGizmoRenderer() = default;
    ~LightGizmoRenderer();

    void Init(Shader* lightShader);
    void Shutdown();

    void Draw(const Scene& scene, const Camera& camera, Entity selectedEntity);

private:
    void BuildCoreSphere();
    void DrawSphere(const glm::mat4& model,
                    const glm::mat4& view,
                    const glm::mat4& proj,
                    const glm::vec3& color,
                    float alpha);

    void AddCircle(std::vector<glm::vec3>& lines,
                   const glm::vec3& center,
                   const glm::vec3& axisA,
                   const glm::vec3& axisB,
                   float radius,
                   int segments = 32);

    void DrawLines(const std::vector<glm::vec3>& lines,
                   const glm::mat4& view,
                   const glm::mat4& proj,
                   const glm::vec3& color,
                   float alpha);

    Shader*      m_Shader          = nullptr;
    unsigned int m_SphereVAO       = 0;
    unsigned int m_SphereVBO       = 0;
    unsigned int m_SphereEBO       = 0;
    unsigned int m_SphereIdxCount  = 0;

    unsigned int m_LineVAO         = 0;
    unsigned int m_LineVBO         = 0;
    bool         m_Initialized     = false;
};
