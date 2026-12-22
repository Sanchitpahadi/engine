#include "HierarchyPanel.h"
#include <vector>
#include <cstdio>
#include <cstring>

void HierarchyPanel::Show(GameState* gs)
{
    ImGui::Begin("Hierarchy", &show, ImGuiWindowFlags_NoCollapse);

    ImGui::Text("Scene: %s", gs->currentScenePath.c_str());
    ImGui::Separator();

    if (!gs->scene) {
        ImGui::TextDisabled("No scene loaded");
        ImGui::End();
        return;
    }

    ImGui::Text("Entities: %d  |  Lights: %d",
                (int)gs->scene->entities.size(),
                (int)gs->scene->lights.size());

    // ── Add entity ─────────────────────────────
    static char newName[64] = "Entity";
    ImGui::InputText("Name", newName, sizeof(newName));

    if (ImGui::Button("+ Empty")) {
        gs->createRequests.push_back({ EntityType::Empty, newName });
        std::snprintf(newName, sizeof(newName), "%s", "Entity");
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Cube")) {
        gs->createRequests.push_back({ EntityType::Cube, "Cube" });
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Sphere")) {
        gs->createRequests.push_back({ EntityType::Sphere, "Sphere" });
    }

    if (ImGui::Button("+ Point Light")) {
        gs->createRequests.push_back({ EntityType::PointLight, "Point Light" });
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Dir Light")) {
        gs->createRequests.push_back({ EntityType::DirectionalLight, "Directional Light" });
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Spot Light")) {
        gs->createRequests.push_back({ EntityType::SpotLight, "Spot Light" });
    }

    ImGui::Separator();

    // ── Entity list ────────────────────────────
    if (ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DefaultOpen)) {
        Entity toDelete = (Entity)-1;

        for (Entity e : gs->scene->entities)
        {
            ImGui::PushID((int)e);

            bool isLight = gs->scene->lights.count(e) > 0;
            if (isLight) {
                const auto& lc = gs->scene->lights[e];
                ImVec4 swatch = lc.enabled
                    ? ImVec4(lc.color.x, lc.color.y, lc.color.z, 1.0f)
                    : ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
                ImGui::ColorButton("##lightdot", swatch,
                    ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop,
                    ImVec2(12, 12));
                ImGui::SameLine();
            }

            const std::string& label = gs->scene->names.count(e)
                ? gs->scene->names[e]
                : "Entity " + std::to_string(e);

            bool selected = (gs->selectedObjectID == (int)e);

            if (ImGui::Selectable(label.c_str(), selected))
                gs->selectedObjectID = (int)e;

            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Delete"))
                    toDelete = e;
                ImGui::EndPopup();
            }

            ImGui::PopID();
        }

        if (toDelete != (Entity)-1) {
            if (gs->selectedObjectID == (int)toDelete)
                gs->selectedObjectID = -1;
            gs->scene->DestroyEntity(toDelete);
        }

        ImGui::TreePop();
    }

    ImGui::End();
}
