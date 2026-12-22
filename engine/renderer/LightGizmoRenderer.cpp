#include "LightGizmoRenderer.h"
#include <Glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <algorithm>

LightGizmoRenderer::~LightGizmoRenderer()
{
    Shutdown();
}

void LightGizmoRenderer::Init(Shader* lightShader)
{
    m_Shader = lightShader;
    if (m_Initialized) return;

    BuildCoreSphere();

    glGenVertexArrays(1, &m_LineVAO);
    glGenBuffers(1, &m_LineVBO);
    glBindVertexArray(m_LineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_LineVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    m_Initialized = true;
}

void LightGizmoRenderer::Shutdown()
{
    if (!m_Initialized) return;
    if (glfwGetCurrentContext() != nullptr) {
        if (m_SphereEBO) glDeleteBuffers(1, &m_SphereEBO);
        if (m_SphereVBO) glDeleteBuffers(1, &m_SphereVBO);
        if (m_SphereVAO) glDeleteVertexArrays(1, &m_SphereVAO);
        if (m_LineVBO)   glDeleteBuffers(1, &m_LineVBO);
        if (m_LineVAO)   glDeleteVertexArrays(1, &m_LineVAO);
    }
    m_SphereEBO = m_SphereVBO = m_SphereVAO = 0;
    m_LineVBO = m_LineVAO = 0;
    m_Initialized = false;
}

void LightGizmoRenderer::BuildCoreSphere()
{
    constexpr int sectors = 20;
    constexpr int stacks  = 12;
    const float pi = glm::pi<float>();

    std::vector<float> verts;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i)
    {
        float stackAngle = pi * 0.5f - i * (pi / stacks);
        float xy = std::cos(stackAngle);
        float y  = std::sin(stackAngle);

        for (int j = 0; j <= sectors; ++j)
        {
            float sectorAngle = j * (2.0f * pi / sectors);
            float x = xy * std::cos(sectorAngle);
            float z = xy * std::sin(sectorAngle);
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);
        }
    }

    for (int i = 0; i < stacks; ++i)
    {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;

        for (int j = 0; j < sectors; ++j, ++k1, ++k2)
        {
            if (i != 0)
            {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            if (i != (stacks - 1))
            {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }

    m_SphereIdxCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &m_SphereVAO);
    glGenBuffers(1, &m_SphereVBO);
    glGenBuffers(1, &m_SphereEBO);

    glBindVertexArray(m_SphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_SphereVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_SphereEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void LightGizmoRenderer::DrawSphere(const glm::mat4& model,
                                    const glm::mat4& view,
                                    const glm::mat4& proj,
                                    const glm::vec3& color,
                                    float alpha)
{
    m_Shader->use();
    m_Shader->setMat4("model", model);
    m_Shader->setMat4("view", view);
    m_Shader->setMat4("projection", proj);
    m_Shader->setVec3("objectColor", color);
    m_Shader->setFloat("alpha", alpha);

    glBindVertexArray(m_SphereVAO);
    glDrawElements(GL_TRIANGLES, m_SphereIdxCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void LightGizmoRenderer::AddCircle(std::vector<glm::vec3>& lines,
                                   const glm::vec3& center,
                                   const glm::vec3& axisA,
                                   const glm::vec3& axisB,
                                   float radius,
                                   int segments)
{
    const float twoPi = glm::two_pi<float>();
    for (int i = 0; i < segments; ++i)
    {
        float a0 = (float)i / segments * twoPi;
        float a1 = (float)(i + 1) / segments * twoPi;
        lines.push_back(center + (axisA * std::cos(a0) + axisB * std::sin(a0)) * radius);
        lines.push_back(center + (axisA * std::cos(a1) + axisB * std::sin(a1)) * radius);
    }
}

void LightGizmoRenderer::DrawLines(const std::vector<glm::vec3>& lines,
                                   const glm::mat4& view,
                                   const glm::mat4& proj,
                                   const glm::vec3& color,
                                   float alpha)
{
    if (lines.empty()) return;

    m_Shader->use();
    m_Shader->setMat4("model", glm::mat4(1.0f));
    m_Shader->setMat4("view", view);
    m_Shader->setMat4("projection", proj);
    m_Shader->setVec3("objectColor", color);
    m_Shader->setFloat("alpha", alpha);

    glBindVertexArray(m_LineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_LineVBO);
    glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(glm::vec3), lines.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lines.size()));
    glBindVertexArray(0);
}

void LightGizmoRenderer::Draw(const Scene& scene, const Camera& camera, Entity selectedEntity)
{
    if (!m_Initialized || !m_Shader || m_Shader->ID == 0) return;

    const glm::mat4 view = camera.GetViewMatrix();
    const glm::mat4 proj = camera.GetProjection();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (const auto& [entity, light] : scene.lights)
    {
        if (!light.showGizmo) continue;
        if (!scene.transforms.count(entity)) continue;

        const auto& tr = scene.transforms.at(entity);
        const bool isSelected = (entity == selectedEntity);

        const glm::vec3 displayColor = light.enabled
            ? light.color
            : glm::vec3(0.32f, 0.32f, 0.35f);

        const glm::vec3 wireColor = isSelected
            ? glm::vec3(1.0f, 1.0f, 1.0f)
            : displayColor;

        // 1. Solid emissive light core (always clearly visible in the exact light color)
        glm::mat4 coreModel = glm::translate(glm::mat4(1.0f), tr.position);
        float coreScale = isSelected ? 0.34f : 0.28f;
        DrawSphere(glm::scale(coreModel, glm::vec3(coreScale)), view, proj, displayColor, 1.0f);

        // 2. Wireframe icon matching Unity/Unreal light types
        std::vector<glm::vec3> lines;

        if (light.type == LightType::Point)
        {
            const float r = 0.52f;
            AddCircle(lines, tr.position, glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), r, 28);
            AddCircle(lines, tr.position, glm::vec3(1, 0, 0), glm::vec3(0, 0, 1), r, 28);
            AddCircle(lines, tr.position, glm::vec3(0, 1, 0), glm::vec3(0, 0, 1), r, 28);

            // Short starburst rays
            const float rayIn  = 0.56f;
            const float rayOut = 0.80f;
            const glm::vec3 dirs[6] = {
                { 1, 0, 0 }, { -1, 0, 0 },
                { 0, 1, 0 }, { 0, -1, 0 },
                { 0, 0, 1 }, { 0, 0, -1 }
            };
            for (const auto& d : dirs)
            {
                lines.push_back(tr.position + d * rayIn);
                lines.push_back(tr.position + d * rayOut);
            }
        }
        else if (light.type == LightType::Directional)
        {
            glm::vec3 fwd = tr.GetForward();
            glm::vec3 ref = (std::abs(fwd.y) < 0.99f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
            glm::vec3 right = glm::normalize(glm::cross(fwd, ref));
            glm::vec3 up    = glm::normalize(glm::cross(right, fwd));

            const float r = 0.50f;
            AddCircle(lines, tr.position, right, up, r, 28);

            const glm::vec3 offsets[5] = {
                glm::vec3(0.0f),
                right * r, -right * r,
                up * r,    -up * r
            };
            for (const auto& off : offsets)
            {
                lines.push_back(tr.position + off);
                lines.push_back(tr.position + off + fwd * 1.6f);
            }
        }
        else if (light.type == LightType::Spot)
        {
            glm::vec3 fwd = tr.GetForward();
            glm::vec3 ref = (std::abs(fwd.y) < 0.99f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
            glm::vec3 right = glm::normalize(glm::cross(fwd, ref));
            glm::vec3 up    = glm::normalize(glm::cross(right, fwd));

            float coneLen = 2.0f;
            float coneRad = coneLen * std::tan(glm::radians(std::clamp(light.outerCutoff, 1.0f, 80.0f)));
            glm::vec3 baseCenter = tr.position + fwd * coneLen;

            AddCircle(lines, baseCenter, right, up, coneRad, 28);
            lines.push_back(tr.position);
            lines.push_back(baseCenter + right * coneRad);
            lines.push_back(tr.position);
            lines.push_back(baseCenter - right * coneRad);
            lines.push_back(tr.position);
            lines.push_back(baseCenter + up * coneRad);
            lines.push_back(tr.position);
            lines.push_back(baseCenter - up * coneRad);
        }

        DrawLines(lines, view, proj, wireColor, isSelected ? 1.0f : 0.85f);

        // 3. Soft translucent halo glow (drawn with depth write off)
        if (light.enabled)
        {
            glDepthMask(GL_FALSE);
            DrawSphere(glm::scale(coreModel, glm::vec3(0.50f)), view, proj, displayColor, 0.25f);

            // When a Point/Spot light is selected, show its attenuation range sphere (Unity style)
            if (isSelected && light.type == LightType::Point)
            {
                std::vector<glm::vec3> rangeLines;
                AddCircle(rangeLines, tr.position, glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), light.range, 48);
                AddCircle(rangeLines, tr.position, glm::vec3(1, 0, 0), glm::vec3(0, 0, 1), light.range, 48);
                AddCircle(rangeLines, tr.position, glm::vec3(0, 1, 0), glm::vec3(0, 0, 1), light.range, 48);
                DrawLines(rangeLines, view, proj, displayColor, 0.35f);
            }
            glDepthMask(GL_TRUE);
        }
    }
}
