#include "Engine.h"
#include "AssetManager.h"
#include "SceneSerializer.h"
#include "GameState.h"
#include "EntityFactory.h"
#include "Sphere.h"
#include <iostream>

Engine::Engine(int w, int h, const char* ti)
    : width(w), height(h), title(ti),
      window(new Window(w, h, ti))
{}

Engine::~Engine()
{
    // Shut down ImGui and cached GPU resources while the OpenGL context is still valid
    AssetManager::Get().Clear();
    edit.Shutdown();
    delete window;
}

void Engine::initEverything(Scene& scene)
{
    render.Init();

    edit.init(window->GetNativeWindow());
    edit.GetGameState().scene = &scene;
    edit.state(scene);

    // Init InputSystem AFTER ImGui so scroll/char callbacks chain cleanly
    iS.Init(window->GetNativeWindow());

    camera.Position = glm::vec3(0.0f, 4.2f, 12.0f);
    camera.SetRotation(-90.0f, -15.0f);
    camera.SetProjection(60.0f, (float)width / (float)height, 0.1f, 1000.0f);
    glViewport(0, 0, width, height);

    cubeMesh.Initc(cubeVertices, cubeIndices);

    std::vector<float>        sphereVerts   = GenerateSphereVertices(32, 16, 1.0f);
    std::vector<unsigned int> sphereIndices = GenerateSphereIndices(32, 16);
    defaultSphereMesh.Initc(sphereVerts, sphereIndices);

    shader.Init("Resources/shader.vs", "Resources/shader.fs");
    lshader.Init("Resources/light.vs", "Resources/light.fs");

    material.shader = &shader;

    DefaultManager::Init(&cubeMesh, &defaultSphereMesh, &material, &lshader);

    renderSystem.Init(&lshader);
    assetPanel.Init("Resources", &shader);
}

void Engine::ProcessRequests(GameState& gs)
{
    if (!gs.scene) return;
    for (auto& req : gs.createRequests)
    {
        Entity e = EntityFactory::Create(gs.scene, req);
        gs.selectedObjectID = (int)e;
    }
    gs.createRequests.clear();
}

void Engine::ApplyGameStateLogic()
{
    auto& gs = edit.GetGameState();

    if (gs.isPlaying) {
        // Simulation runs when playing and not paused
    } else {
        gs.isPaused = false;
    }
}

void Engine::loop(Scene& scene)
{
    while (!window->ShouldClose())
    {
        // Keep viewport and projection synced on window resize
        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window->GetNativeWindow(), &fbW, &fbH);
        if (fbW > 0 && fbH > 0 && (fbW != width || fbH != height)) {
            width  = fbW;
            height = fbH;
            glViewport(0, 0, width, height);
            camera.SetProjection(60.0f, (float)width / (float)height, 0.1f, 1000.0f);
        }

        int winW = 0, winH = 0;
        glfwGetWindowSize(window->GetNativeWindow(), &winW, &winH);

        // Dark neutral studio background so colored lights & gizmos stand out cleanly
        render.SetClearColor(0.11f, 0.13f, 0.17f, 1.0f);
        render.Clear();

        float deltaTime = t.Delta();
        totalTime += deltaTime;

        // ── 1. Sample all input once at the start of the frame ───────────────
        iS.Update(window->GetNativeWindow(), deltaTime);

        const bool uiWantsKeyboard = ImGui::GetIO().WantCaptureKeyboard;
        const bool uiWantsMouse    = ImGui::GetIO().WantCaptureMouse;
        const bool rmbHeld         = iS.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT);
        const bool mmbHeld         = iS.IsMouseDown(GLFW_MOUSE_BUTTON_MIDDLE);
        const bool wasBlenderModal = blenderTransform.IsActive();

        // ── 2. Blender-style modal editing (G/R/S, X/Y/Z, numeric, Alt+G/R/S, Shift+D, F, Del) ──
        const bool blenderConsumed = blenderTransform.Update(
            iS,
            scene,
            edit.GetGameState(),
            camera,
            winW,
            winH,
            uiWantsKeyboard,
            uiWantsMouse,
            rmbHeld && !wasBlenderModal
        );

        // Exit app on Escape only when no modal transform is handling it
        if (!wasBlenderModal && !blenderConsumed) {
            iS.HandleDefaultExit(window->GetNativeWindow());
        }

        // ── 3. ImGuizmo mode hotkeys (0=Off, 1=Move, 2=Rotate, 3=Scale) ──────
        if (!uiWantsKeyboard && !blenderTransform.IsActive()) {
            if (iS.IsKeyPressed(GLFW_KEY_0))
                edit.GetGameState().gizmoMode = GizmoMode::None;
            if (iS.IsKeyPressed(GLFW_KEY_1))
                edit.GetGameState().gizmoMode = GizmoMode::Translate;
            if (iS.IsKeyPressed(GLFW_KEY_2))
                edit.GetGameState().gizmoMode = GizmoMode::Rotate;
            if (iS.IsKeyPressed(GLFW_KEY_3))
                edit.GetGameState().gizmoMode = GizmoMode::Scale;
        }

        // ── 4. Camera controls (RMB/MMB look, scroll zoom, WASD fly) ─────────
        const bool camLookActive = (rmbHeld || mmbHeld) && !uiWantsMouse &&
                                   !edit.IsGizmoUsing() && !wasBlenderModal && !blenderTransform.IsActive();
        if (camLookActive) {
            glm::vec2 delta = iS.GetMouseDelta();
            camera.ProcessMouse(delta.x, -delta.y);
        }

        if (!uiWantsMouse && !blenderTransform.IsActive()) {
            camera.Zoom(iS.GetScrollDelta());
        }

        const bool hasSelection = (edit.GetGameState().selectedObjectID >= 0) &&
                                  scene.transforms.count((Entity)edit.GetGameState().selectedObjectID) > 0;
        const bool allowFly = !uiWantsKeyboard && !blenderTransform.IsActive() && !blenderConsumed &&
                              (rmbHeld || (!hasSelection && !iS.IsAltDown() && !iS.IsCtrlDown()));
        if (allowFly) {
            camera.ProcessKeyboard(window->GetNativeWindow(), deltaTime);
        } else if (!uiWantsKeyboard && !blenderTransform.IsActive() && !blenderConsumed &&
                   !iS.IsAltDown() && !iS.IsCtrlDown() && !iS.IsShiftDown()) {
            // Even with a selection, allow W/A/D/Space camera movement without clashing with S (Scale)
            float vel = 5.0f * deltaTime;
            if (iS.IsKeyDown(GLFW_KEY_W))     camera.Position += camera.GetFront() * vel;
            if (iS.IsKeyDown(GLFW_KEY_A))     camera.Position -= camera.GetRight() * vel;
            if (iS.IsKeyDown(GLFW_KEY_D))     camera.Position += camera.GetRight() * vel;
            if (iS.IsKeyDown(GLFW_KEY_SPACE)) camera.Position += glm::vec3(0.0f, 1.0f, 0.0f) * vel;
        }

        // ── 5. Entity creation requests from UI ──────────────────────────────
        ProcessRequests(edit.GetGameState());

        // ── 6. Physics & orbits while playing and not paused ─────────────────
        if (edit.IsPlaying() && !edit.IsPaused())
        {
            physicsSystem.Update(scene, deltaTime);
            orbitSystem.Update(scene, totalTime);
        }

        // ── 7. Left-click viewport picking (logical window coords for DPI) ───
        int selID = edit.GetGameState().selectedObjectID;
        Entity selectedEntity = (selID >= 0) ? (Entity)selID : (Entity)-1;

        const bool blockPicking = uiWantsMouse || edit.IsGizmoUsingOrOver() ||
                                  wasBlenderModal || blenderTransform.IsActive() || blenderConsumed;
        if (iS.IsMousePressed(GLFW_MOUSE_BUTTON_LEFT) && !blockPicking && winW > 0 && winH > 0) {
            glm::vec2 mp = iS.GetMousePos();
            Ray ray = ScreenToRay(mp.x, mp.y, winW, winH, camera.GetViewMatrix(), camera.GetProjection());
            int picked = PickEntity(ray, scene);
            if (picked != -1) {
                edit.GetGameState().selectedObjectID = picked;
                selectedEntity = (Entity)picked;
            }
        }

        // ── 8. Render 3D scene ───────────────────────────────────────────────
        renderSystem.Update(scene, render, camera, selectedEntity);

        // ── 9. ImGui frame + ImGuizmo + Blender overlay + panels ─────────────
        edit.newFrame();
        if (!blenderTransform.IsActive()) {
            edit.DrawGizmo(camera);
        }
        blenderTransform.DrawOverlay(scene, camera, winW, winH);
        edit.basic();
        assetPanel.Render(scene, selectedEntity, &edit.GetGameState(), &camera);
        edit.rendering();

        ApplyGameStateLogic();

        window->SwapBuffers();
        window->PollEvents();
    }
}
