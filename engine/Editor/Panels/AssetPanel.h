#pragma once

#include <string>
#include <vector>
#include "FileBrowser.h"
#include "Shader.h"
#include "Scene.h"
#include "Camera.h"
#include "GameState.h"
#include "ModelLoader.h"

/*
 * Model Import Studio & Asset Manager:
 * - Imports Blender (.glb, .gltf, .obj+.mtl) and SolidWorks (.stl binary/ASCII, .obj)
 * - Offers presets (Blender Y-Up / SolidWorks Z-Up mm normalization)
 * - Lists discovered models in Resources/ for one-click spawning
 * - Auto-selects imported models for ImGuizmo / Blender G/R/S and optionally frames camera
 * - Keeps texture application, material editing, and JSON scene Save/Load
 */
class AssetPanel
{
public:
    void Init(const std::string& assetRoot, Shader* defaultShader);

    // Full render with GameState + Camera integration (auto-select & auto-focus on import)
    void Render(Scene& scene, Entity selectedEntity, GameState* gs = nullptr, Camera* camera = nullptr);

    bool open = true;

private:
    FileBrowser              browser;
    std::string              pendingPick;
    std::string              lastStatusMsg;
    bool                     lastStatusError = false;
    char                     rootPathBuf[256] = "Resources";
    ModelImportOptions       importOptions;
    std::vector<std::string> discoveredModels;

    void RefreshModelList(const std::string& rootDir);
    void SpawnModelEntity(Scene& scene,
                          const std::string& modelPath,
                          GameState* gs,
                          Camera* camera,
                          bool forceReload = false);
    void ApplyTextureToSelected(Scene& scene, Entity selected, const std::string& texPath);
};
