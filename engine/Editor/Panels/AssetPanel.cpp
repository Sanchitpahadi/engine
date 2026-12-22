#include "AssetPanel.h"
#include "AssetManager.h"
#include "SceneSerializer.h"
#include "Material.h"
#include "Texture.h"
#include "Scene.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace {

std::string PathToUTF8(const std::filesystem::path& path)
{
    try {
        const auto utf8 = path.u8string();
        return std::string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
    } catch (...) {
        return "";
    }
}

std::filesystem::path UTF8ToPath(const std::string& text)
{
    try {
        return std::filesystem::u8path(text);
    } catch (...) {
        return std::filesystem::path(text);
    }
}

bool IsZoneIdentifier(const std::string& utf8Path)
{
    return utf8Path.find("Zone.Identifier") != std::string::npos;
}

bool HasExt(const std::string& path, const std::string& ext)
{
    if (path.size() < ext.size()) return false;
    std::string tail = path.substr(path.size() - ext.size());
    std::transform(tail.begin(), tail.end(), tail.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return tail == ext;
}

bool IsImageExt(const std::string& path)
{
    return HasExt(path, ".png") || HasExt(path, ".jpg") || HasExt(path, ".jpeg");
}

} // namespace

void AssetPanel::Init(const std::string& assetRoot, Shader* defaultShader)
{
    browser.Init(assetRoot);
    AssetManager::Get().SetDefaultShader(defaultShader);

    std::snprintf(rootPathBuf, sizeof(rootPathBuf), "%s", assetRoot.c_str());

    browser.SetOnSelect([this](const std::string& path) {
        pendingPick = path;
    });

    RefreshModelList(assetRoot);
}

void AssetPanel::RefreshModelList(const std::string& rootDir)
{
    discoveredModels.clear();
    std::error_code ec;
    const std::filesystem::path rootPath = UTF8ToPath(rootDir);
    if (!std::filesystem::exists(rootPath, ec) || ec) return;

    try {
        auto iter = std::filesystem::recursive_directory_iterator(
            rootPath,
            std::filesystem::directory_options::skip_permission_denied,
            ec
        );
        for (; !ec && iter != std::filesystem::recursive_directory_iterator(); iter.increment(ec)) {
            std::error_code fileEc;
            if (!iter->is_regular_file(fileEc) || fileEc) continue;

            const std::string p = PathToUTF8(iter->path().lexically_normal());
            if (p.empty() || IsZoneIdentifier(p)) continue;

            if (ModelLoader::IsSupportedExtension(p)) {
                discoveredModels.push_back(p);
            }
        }
    } catch (...) {
        // Ignore unreadable entries or unsupported OS filename encodings
    }
    std::sort(discoveredModels.begin(), discoveredModels.end());
}

void AssetPanel::SpawnModelEntity(Scene& scene,
                                  const std::string& modelPath,
                                  GameState* gs,
                                  Camera* camera,
                                  bool forceReload)
{
    ModelMetadata meta;
    Mesh* mesh = AssetManager::Get().LoadMeshWithOptions(modelPath, importOptions, &meta, forceReload);
    if (!mesh) {
        lastStatusMsg   = "Failed to import: " + PathToUTF8(UTF8ToPath(modelPath).filename());
        lastStatusError = true;
        return;
    }

    std::string entityName = PathToUTF8(UTF8ToPath(modelPath).stem());
    if (entityName.empty()) entityName = "Model";

    Entity e = scene.CreateEntity(entityName);

    Material* mat = AssetManager::Get().CreateMaterial();
    if (meta.hasMaterial) {
        mat->color       = meta.diffuseColor;
        mat->specularStr = meta.specularStr;
        mat->shininess   = meta.shininess;
        if (!meta.diffuseTexPath.empty()) {
            Texture* tex = AssetManager::Get().LoadTexture(meta.diffuseTexPath,
                                                           meta.format == ModelFormat::OBJ);
            if (tex) {
                mat->textureID  = tex->GetID();
                mat->useTexture = true;
            }
        } else if (!meta.embeddedTexData.empty()) {
            std::string key = modelPath + "::embedded_basecolor";
            Texture* tex = AssetManager::Get().LoadTextureFromMemory(key, meta.embeddedTexData, false);
            if (tex) {
                mat->textureID  = tex->GetID();
                mat->useTexture = true;
            }
        }
    } else {
        // Clean neutral metallic-gray for CAD/STL parts so colored lights pop immediately
        mat->color       = glm::vec3(0.84f, 0.86f, 0.90f);
        mat->specularStr = 0.55f;
        mat->shininess   = 36.0f;
    }

    MeshRendererComponent mr;
    mr.mesh     = mesh;
    mr.material = mat;
    scene.meshRenderers[e] = mr;
    scene.colliders[e]     = BoxColliderComponent{ glm::max(meta.maxBound - meta.minBound, glm::vec3(0.2f)) };

    // Auto-select so ImGuizmo and Blender G/R/S controls work immediately
    if (importOptions.autoSelect && gs) {
        gs->selectedObjectID = static_cast<int>(e);
    }

    // Auto-frame the imported object in front of the camera
    if (importOptions.autoFocusCamera && camera) {
        glm::vec3 center = (meta.minBound + meta.maxBound) * 0.5f;
        glm::vec3 size   = meta.maxBound - meta.minBound;
        float radius     = std::max({ size.x, size.y, size.z, 1.0f });
        camera->FocusOn(center, radius * 2.2f + 2.0f);
    }

    lastStatusMsg = "Imported [" + meta.formatLabel + "] " + entityName +
                    " (" + std::to_string(meta.triangleCount) + " tris)";
    lastStatusError = false;
}

void AssetPanel::ApplyTextureToSelected(Scene& scene, Entity selected, const std::string& texPath)
{
    if (!scene.meshRenderers.count(selected)) return;
    auto& mr = scene.meshRenderers[selected];
    if (!mr.material) return;

    Texture* tex = AssetManager::Get().LoadTexture(texPath);
    if (!tex) return;

    mr.material->textureID  = tex->GetID();
    mr.material->useTexture = true;
}

void AssetPanel::Render(Scene& scene, Entity selectedEntity, GameState* gs, Camera* camera)
{
    browser.Render();

    ImGui::Begin("Asset Manager", &open);

    // ── Root folder & refresh ────────────────────────────────────────────────
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 106.0f);
    ImGui::InputText("##rootFolder", rootPathBuf, sizeof(rootPathBuf));
    ImGui::SameLine();
    if (ImGui::Button("Go")) {
        browser.Init(rootPathBuf);
        RefreshModelList(rootPathBuf);
    }
    ImGui::SameLine();
    if (ImGui::Button("Scan")) {
        RefreshModelList(rootPathBuf);
    }

    // ── Blender & SolidWorks Import Presets & Options ────────────────────────
    if (ImGui::CollapsingHeader("Blender & SolidWorks Import", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("Formats: .glb  .gltf  .obj (+ .mtl)  .stl (Binary/ASCII)");

        if (ImGui::SmallButton("Blender Preset (.glb / .obj)")) {
            importOptions.normalizeScale  = true;
            importOptions.targetSize      = 3.0f;
            importOptions.centerOnGround  = true;
            importOptions.convertZUpToYUp = false;
            importOptions.autoFocusCamera = true;
            importOptions.autoSelect      = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("SolidWorks Preset (.stl)")) {
            importOptions.normalizeScale  = true;
            importOptions.targetSize      = 3.0f;
            importOptions.centerOnGround  = true;
            importOptions.convertZUpToYUp = true; // CAD parts are usually Z-up & in mm
            importOptions.autoFocusCamera = true;
            importOptions.autoSelect      = true;
        }

        ImGui::Checkbox("Auto-Normalize Size", &importOptions.normalizeScale);
        if (importOptions.normalizeScale) {
            ImGui::SameLine();
            ImGui::SetNextItemWidth(100.0f);
            ImGui::DragFloat("##targetSize", &importOptions.targetSize, 0.1f, 0.25f, 25.0f, "%.1fm");
        }
        ImGui::Checkbox("Center on Ground (Y=0)", &importOptions.centerOnGround);
        ImGui::Checkbox("Z-Up -> Y-Up (SolidWorks / CAD)", &importOptions.convertZUpToYUp);
        ImGui::Checkbox("Auto-Select (Gizmo & G/R/S)", &importOptions.autoSelect);
        ImGui::SameLine();
        ImGui::Checkbox("Auto-Focus Camera", &importOptions.autoFocusCamera);

        if (!lastStatusMsg.empty()) {
            ImVec4 col = lastStatusError
                ? ImVec4(1.0f, 0.35f, 0.35f, 1.0f)
                : ImVec4(0.25f, 0.85f, 0.45f, 1.0f);
            ImGui::TextColored(col, "%s", lastStatusMsg.c_str());
        }
    }

    ImGui::Separator();

    // ── Picked file action ───────────────────────────────────────────────────
    if (!pendingPick.empty()) {
        ImGui::Text("Picked: %s", PathToUTF8(UTF8ToPath(pendingPick).filename()).c_str());

        if (ModelLoader::IsSupportedExtension(pendingPick)) {
            if (ImGui::Button("Import & Spawn")) {
                SpawnModelEntity(scene, pendingPick, gs, camera, false);
                pendingPick.clear();
            }
            ImGui::SameLine();
            if (ImGui::Button("Re-Import (Apply Options)")) {
                SpawnModelEntity(scene, pendingPick, gs, camera, true);
                pendingPick.clear();
            }
        } else if (IsImageExt(pendingPick)) {
            ImGui::BeginDisabled(selectedEntity == (Entity)-1);
            if (ImGui::Button("Apply Texture to Selected")) {
                ApplyTextureToSelected(scene, selectedEntity, pendingPick);
                pendingPick.clear();
            }
            ImGui::EndDisabled();
        } else {
            ImGui::TextDisabled("Unsupported file type (use .glb/.gltf/.obj/.stl/.png/.jpg)");
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear Pick"))
            pendingPick.clear();
    } else {
        ImGui::TextDisabled("Pick a file in File Browser or click a model below:");
    }

    // ── One-click Quick Model Library ────────────────────────────────────────
    if (ImGui::CollapsingHeader("Quick Import Library", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (discoveredModels.empty()) {
            ImGui::TextDisabled("No .obj / .stl / .gltf / .glb files found under %s", rootPathBuf);
        } else {
            ImGui::BeginChild("##quickModels", ImVec2(0, 130), true);
            for (const auto& path : discoveredModels) {
                ImGui::PushID(path.c_str());
                std::string label = PathToUTF8(UTF8ToPath(path).filename());
                std::string ext   = PathToUTF8(UTF8ToPath(path).extension());
                std::transform(ext.begin(), ext.end(), ext.begin(),
                               [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
                std::string btn = ext + "  " + label;
                if (ImGui::Selectable(btn.c_str())) {
                    SpawnModelEntity(scene, path, gs, camera, false);
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Click to import:\n%s", path.c_str());
                ImGui::PopID();
            }
            ImGui::EndChild();
        }
    }

    ImGui::Separator();

    // ── Selected Entity Model Stats & Material Inspector ─────────────────────
    if (selectedEntity != (Entity)-1 && scene.meshRenderers.count(selectedEntity)) {
        const auto& mr = scene.meshRenderers[selectedEntity];
        if (const ModelMetadata* meta = mr.mesh ? AssetManager::Get().GetMeshMetadata(mr.mesh) : nullptr) {
            ImGui::Text("Model: %s  |  %zu verts  |  %zu tris",
                        meta->formatLabel.c_str(), meta->vertexCount, meta->triangleCount);
            glm::vec3 rawSize = meta->rawMax - meta->rawMin;
            ImGui::TextDisabled("Raw size: %.2f x %.2f x %.2f", rawSize.x, rawSize.y, rawSize.z);
        }

        if (Material* mat = mr.material) {
            ImGui::Text("Material");
            ImGui::ColorEdit3("Color", &mat->color.x);
            ImGui::DragFloat("Shininess", &mat->shininess, 1.0f, 1.0f, 256.0f);
            ImGui::DragFloat("Specular",  &mat->specularStr, 0.02f, 0.0f, 2.0f);
            ImGui::Checkbox("Use Texture", &mat->useTexture);
            if (mat->useTexture)
                ImGui::TextDisabled("Texture ID: %u", mat->textureID);
        }
    } else {
        ImGui::TextDisabled("Select a mesh entity to inspect model info & material");
    }

    ImGui::Separator();

    static char scenePathBuf[256] = "Scenes/scene.json";
    ImGui::InputText("Scene Path", scenePathBuf, sizeof(scenePathBuf));

    if (ImGui::Button("Save Scene"))
        SceneSerializer::Save(scene, scenePathBuf);
    ImGui::SameLine();
    if (ImGui::Button("Load Scene"))
        SceneSerializer::Load(scene, scenePathBuf);

    ImGui::End();
}
