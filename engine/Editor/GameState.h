#pragma once

#include <string>
#include <functional>
#include <iostream>
#include <vector>

#include "Scene.h"
#include "EntityType.h"

enum class GizmoMode
{
    None = 0,
    Translate = 1,
    Rotate = 2,
    Scale = 3
};

struct GameState {
    Scene* scene = nullptr;

    bool isPlaying        = false;
    bool isPaused         = false;
    int  selectedObjectID = -1;

    GizmoMode gizmoMode       = GizmoMode::Translate;
    bool      gizmoWorldSpace = true;
    bool      gizmoSnap       = false;
    float     snapTranslate   = 0.5f;
    float     snapRotate      = 15.0f;
    float     snapScale       = 0.1f;

    std::string currentScenePath = "Scenes/scene.json";

    std::vector<CreateEntityRequest> createRequests;

    std::function<void()> onSave = nullptr;
    std::function<void()> onLoad = nullptr;
    std::function<void()> onNew  = nullptr;

    void SaveScene() {
        std::cout << "[SAVED] Scene: " << currentScenePath << std::endl;
        if (onSave) onSave();
    }
    void LoadScene() {
        std::cout << "[LOADED] Scene from disk" << std::endl;
        if (onLoad) onLoad();
    }
    void NewScene() {
        selectedObjectID = -1;
        currentScenePath = "Scenes/scene.json";
        if (onNew) onNew();
    }
};
