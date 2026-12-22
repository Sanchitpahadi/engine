#include "InspectorPanel.h"
#include "LightComponent.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

void InspectorPanel::Show(GameState* gs)
{
    ImGui::Begin("Inspector", &show, ImGuiWindowFlags_NoCollapse);

    if (!gs->scene || gs->selectedObjectID == -1) {
        ImGui::TextDisabled("Select an entity to view properties");
        ImGui::End();
        return;
    }

    Entity e = (Entity)gs->selectedObjectID;

    if (!gs->scene->names.count(e) && !gs->scene->transforms.count(e)) {
        gs->selectedObjectID = -1;
        ImGui::TextDisabled("Select an entity to view properties");
        ImGui::End();
        return;
    }

    if (gs->scene->names.count(e)) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s", gs->scene->names[e].c_str());
        if (ImGui::InputText("##ename", buf, sizeof(buf)))
            gs->scene->names[e] = buf;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(#%u)", e);
    ImGui::Separator();

    ShowProperties(e, gs);

    ImGui::End();
}

void InspectorPanel::ShowProperties(Entity e, GameState* gs)
{
    Scene* scene = gs->scene;

    if (scene->transforms.count(e)) {
        auto& t = scene->transforms[e];
        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::DragFloat3("Position", &t.position.x, 0.05f);
            ImGui::DragFloat3("Rotation", &t.rotation.x, 1.0f);
            ImGui::DragFloat3("Scale",    &t.scale.x,    0.02f);
            ImGui::Spacing();
            if (ImGui::SmallButton("Reset##transform")) {
                t.position = glm::vec3(0.0f);
                t.rotation = glm::vec3(0.0f);
                t.scale    = glm::vec3(1.0f);
            }
        }
    }

    if (scene->lights.count(e)) {
        auto& li = scene->lights[e];
        if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Enabled", &li.enabled);
            ImGui::SameLine();
            ImGui::Checkbox("Show Object", &li.showGizmo);

            const char* typeNames[] = { "Point", "Directional", "Spot" };
            int currentType = static_cast<int>(li.type);
            if (ImGui::Combo("Type", &currentType, typeNames, 3)) {
                li.type = static_cast<LightType>(currentType);
            }

            ImGui::ColorEdit3("Color##light", &li.color.x);

            // Quick color presets
            auto ColorPreset = [&](const char* label, const glm::vec3& c) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(c.x, c.y, c.z, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(
                    std::min(c.x + 0.15f, 1.0f),
                    std::min(c.y + 0.15f, 1.0f),
                    std::min(c.z + 0.15f, 1.0f), 1.0f));
                ImGui::PushID(label);
                if (ImGui::Button("  ", ImVec2(24, 18))) {
                    li.color = c;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", label);
                ImGui::PopID();
                ImGui::PopStyleColor(2);
            };

            ImGui::TextDisabled("Presets:");
            ImGui::SameLine(); ColorPreset("Red",    glm::vec3(1.0f, 0.1f, 0.1f));
            ImGui::SameLine(); ColorPreset("Yellow", glm::vec3(1.0f, 0.9f, 0.1f));
            ImGui::SameLine(); ColorPreset("White",  glm::vec3(1.0f, 1.0f, 1.0f));
            ImGui::SameLine(); ColorPreset("Blue",   glm::vec3(0.15f, 0.45f, 1.0f));
            ImGui::SameLine(); ColorPreset("Green",  glm::vec3(0.15f, 1.0f, 0.25f));

            ImGui::DragFloat("Intensity", &li.intensity, 0.05f, 0.0f, 50.0f);

            if (li.type == LightType::Point || li.type == LightType::Spot) {
                ImGui::DragFloat("Range", &li.range, 0.25f, 0.5f, 200.0f);
            }
            if (li.type == LightType::Spot) {
                ImGui::DragFloat("Inner Angle", &li.innerCutoff, 0.5f, 1.0f, 80.0f);
                ImGui::DragFloat("Outer Angle", &li.outerCutoff, 0.5f, li.innerCutoff + 0.5f, 89.0f);
            }

            ImGui::Spacing();
            if (ImGui::SmallButton("Remove Light")) {
                scene->lights.erase(e);
            }
        }
    }

    if (scene->meshRenderers.count(e)) {
        auto& mr = scene->meshRenderers[e];
        if (ImGui::CollapsingHeader("Mesh Renderer", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Mesh:     %s", mr.mesh     ? "Assigned" : "None");
            ImGui::Text("Material: %s", mr.material ? "Assigned" : "None");
            if (mr.material) {
                ImGui::ColorEdit3("Color##mesh", &mr.material->color.x);
                ImGui::DragFloat("Shininess", &mr.material->shininess, 1.0f, 1.0f, 256.0f);
                ImGui::DragFloat("Specular",  &mr.material->specularStr, 0.02f, 0.0f, 2.0f);
            }
        }
    }

    if (scene->physics.count(e)) {
        auto& ph = scene->physics[e];
        if (ImGui::CollapsingHeader("Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::DragFloat3("Velocity", &ph.velocity.x, 0.01f);
            ImGui::Checkbox("Static", &ph.isStatic);
            ImGui::Checkbox("Use Gravity", &ph.useGravity);
        }
    }

    if (!scene->lights.count(e)) {
        ImGui::Separator();
        if (ImGui::Button("+ Add Light Component")) {
            scene->lights[e] = LightComponent{};
        }
    }
}
