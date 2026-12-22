#pragma once

#include <Glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "ImGuizmo.h"

#include "GameState.h"
#include "Camera.h"
#include "DockspacePanel.h"
#include "ToolbarPanel.h"
#include "HierarchyPanel.h"
#include "InspectorPanel.h"
#include "StatsPanel.h"
#include "OrbitsPanel.h"
#include "BodiesPanel.h"

#include "AssetManager.h"
#include "SceneSerializer.h"

// Thin ImGui + ImGuizmo editor orchestrator. Owns all panels and shared GameState.
class Editor
{
public:
    Editor() = default;

    ~Editor()
    {
        Shutdown();
    }

    void Shutdown()
    {
        if (!m_Initialized) return;
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        m_Initialized = false;
    }

    void init(GLFWwindow* win)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        ImGui::StyleColorsLight();
        ImGui_ImplGlfw_InitForOpenGL(win, true);
        ImGui_ImplOpenGL3_Init("#version 330");
        ImGuizmo::SetImGuiContext(ImGui::GetCurrentContext());
        m_Initialized = true;
    }

    void state(Scene& scene)
    {
        GetGameState().onSave = [this, &scene]() {
            const std::string& path = GetGameState().currentScenePath;
            std::cout << "[Engine] Saving: " << path << "\n";
            if (!SceneSerializer::Save(scene, path))
                std::cout << "[Engine] Save FAILED: " << path << "\n";
        };
        GetGameState().onLoad = [this, &scene]() {
            const std::string& path = GetGameState().currentScenePath;
            std::cout << "[Engine] Loading: " << path << "\n";
            if (!SceneSerializer::Load(scene, path)) {
                std::cout << "[Engine] Load FAILED: " << path << "\n";
                return;
            }
            int sel = GetGameState().selectedObjectID;
            if (sel >= 0 && !scene.transforms.count((Entity)sel))
                GetGameState().selectedObjectID = -1;
        };
        GetGameState().onNew = [this, &scene]() {
            std::cout << "[Engine] New scene\n";
            scene.Clear();
            GetGameState().selectedObjectID = -1;
            AssetManager::Get().Clear();
        };
    }

    void newFrame()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();
    }

    void DrawGizmo(const Camera& camera)
    {
        if (!gameState.scene || gameState.selectedObjectID < 0) return;
        if (gameState.gizmoMode == GizmoMode::None) return;

        Entity e = (Entity)gameState.selectedObjectID;
        if (!gameState.scene->transforms.count(e)) {
            gameState.selectedObjectID = -1;
            return;
        }

        ImGuizmo::OPERATION op = ImGuizmo::TRANSLATE;
        float snapValues[3] = { gameState.snapTranslate, gameState.snapTranslate, gameState.snapTranslate };

        switch (gameState.gizmoMode)
        {
            case GizmoMode::Translate:
                op = ImGuizmo::TRANSLATE;
                snapValues[0] = snapValues[1] = snapValues[2] = gameState.snapTranslate;
                break;
            case GizmoMode::Rotate:
                op = ImGuizmo::ROTATE;
                snapValues[0] = snapValues[1] = snapValues[2] = gameState.snapRotate;
                break;
            case GizmoMode::Scale:
                op = ImGuizmo::SCALE;
                snapValues[0] = snapValues[1] = snapValues[2] = gameState.snapScale;
                break;
            default:
                return;
        }

        ImGuizmo::MODE mode = gameState.gizmoWorldSpace ? ImGuizmo::WORLD : ImGuizmo::LOCAL;
        // Scale gizmo operates cleanly in local space in ImGuizmo
        if (gameState.gizmoMode == GizmoMode::Scale)
            mode = ImGuizmo::LOCAL;

        ImGuiIO& io = ImGui::GetIO();
        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
        ImGuizmo::SetRect(0.0f, 0.0f, io.DisplaySize.x, io.DisplaySize.y);

        auto& tr = gameState.scene->transforms[e];
        glm::mat4 model(1.0f);
        ImGuizmo::RecomposeMatrixFromComponents(
            glm::value_ptr(tr.position),
            glm::value_ptr(tr.rotation),
            glm::value_ptr(tr.scale),
            glm::value_ptr(model)
        );

        const glm::mat4 view = camera.GetViewMatrix();
        const glm::mat4 proj = camera.GetProjection();

        bool changed = ImGuizmo::Manipulate(
            glm::value_ptr(view),
            glm::value_ptr(proj),
            op,
            mode,
            glm::value_ptr(model),
            nullptr,
            gameState.gizmoSnap ? snapValues : nullptr
        );

        if (changed && ImGuizmo::IsUsing())
        {
            glm::vec3 newPos, newRot, newScale;
            ImGuizmo::DecomposeMatrixToComponents(
                glm::value_ptr(model),
                glm::value_ptr(newPos),
                glm::value_ptr(newRot),
                glm::value_ptr(newScale)
            );
            tr.position = newPos;
            tr.rotation = newRot;
            tr.scale    = glm::max(newScale, glm::vec3(0.05f));
        }
    }

    // Tick all editor panels
    void basic()
    {
        dockspace.Show();
        toolbar.Show(&gameState);
        if (hierarchy.show) hierarchy.Show(&gameState);
        if (inspector.show) inspector.Show(&gameState);
        if (stats.show)     stats.Show(&gameState);
        if (bpanel.show)    bpanel.Show(&gameState);
        if (opanel.show)    opanel.Show(&gameState);
    }

    void rendering()
    {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            GLFWwindow* backup = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup);
        }
    }

    // Accessors
    GameState& GetGameState()         { return gameState; }
    bool IsPlaying()            const { return gameState.isPlaying; }
    bool IsPaused()             const { return gameState.isPaused; }
    int  GetSelectedObjectID()  const { return gameState.selectedObjectID; }
    bool IsGizmoUsingOrOver()   const { return ImGuizmo::IsUsing() || ImGuizmo::IsOver(); }
    bool IsGizmoUsing()         const { return ImGuizmo::IsUsing(); }

    void SetSelectedEntity(Entity e) { gameState.selectedObjectID = (int)e; }

private:
    bool           m_Initialized = false;
    GameState      gameState;

    DockspacePanel dockspace;
    ToolbarPanel   toolbar;
    HierarchyPanel hierarchy;
    InspectorPanel inspector;
    StatsPanel     stats;
    BodiesPanel    bpanel;
    OrbitsPanel    opanel;
};
