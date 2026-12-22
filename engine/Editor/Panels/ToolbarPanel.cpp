#include "ToolbarPanel.h"

void ToolbarPanel::Show(GameState* gs)
{
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 50));
    ImGui::SetNextWindowBgAlpha(0.95f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoMove     |
        ImGuiWindowFlags_NoResize   |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoDocking  |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::Begin("##Toolbar", nullptr, flags);
    ImGui::SetCursorPosY(7);

    // ── Scene controls ───────────────────────────────────────────────────────
    if (ImGui::Button("Save", ImVec2(64, 35))) gs->SaveScene();
    ImGui::SameLine(0, 6);
    if (ImGui::Button("Load", ImVec2(64, 35))) gs->LoadScene();
    ImGui::SameLine(0, 6);
    if (ImGui::Button("New",  ImVec2(64, 35))) gs->NewScene();

    ImGui::SameLine(0, 20);

    // ── Play controls ────────────────────────────────────────────────────────
    if (ImGui::Button(gs->isPlaying ? "Playing" : "Play", ImVec2(68, 35))) {
        gs->isPlaying = !gs->isPlaying;
        if (gs->isPlaying) gs->isPaused = false;
    }
    ImGui::SameLine(0, 6);
    if (ImGui::Button(gs->isPaused ? "Resume" : "Pause", ImVec2(68, 35)))
        gs->isPaused = !gs->isPaused;
    ImGui::SameLine(0, 6);
    if (ImGui::Button("Stop", ImVec2(64, 35))) {
        gs->isPlaying = false;
        gs->isPaused  = false;
    }

    ImGui::SameLine(0, 24);

    // ── ImGuizmo transform controls ──────────────────────────────────────────
    auto ToggleButton = [&](const char* label, bool active, float w) -> bool {
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.55f, 0.92f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text,   ImVec4(1.00f, 1.00f, 1.00f, 1.0f));
        }
        bool clicked = ImGui::Button(label, ImVec2(w, 35));
        if (active) ImGui::PopStyleColor(2);
        return clicked;
    };

    ImGui::TextDisabled("Gizmo:");
    ImGui::SameLine(0, 6);
    if (ToggleButton("Move [1]",   gs->gizmoMode == GizmoMode::Translate, 78)) gs->gizmoMode = GizmoMode::Translate;
    ImGui::SameLine(0, 4);
    if (ToggleButton("Rotate [2]", gs->gizmoMode == GizmoMode::Rotate,    82)) gs->gizmoMode = GizmoMode::Rotate;
    ImGui::SameLine(0, 4);
    if (ToggleButton("Scale [3]",  gs->gizmoMode == GizmoMode::Scale,     78)) gs->gizmoMode = GizmoMode::Scale;
    ImGui::SameLine(0, 4);
    if (ToggleButton("Off [0]",    gs->gizmoMode == GizmoMode::None,      64)) gs->gizmoMode = GizmoMode::None;

    ImGui::SameLine(0, 14);
    if (ToggleButton(gs->gizmoWorldSpace ? "World" : "Local", gs->gizmoWorldSpace, 64))
        gs->gizmoWorldSpace = !gs->gizmoWorldSpace;
    ImGui::SameLine(0, 4);
    if (ToggleButton("Snap", gs->gizmoSnap, 58))
        gs->gizmoSnap = !gs->gizmoSnap;

    ImGui::SameLine(0, 14);
    ImGui::Button("? Keys", ImVec2(64, 35));
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "Blender-Style Transform (Selected Object)");
        ImGui::Separator();
        ImGui::BulletText("G : Move / Grab");
        ImGui::BulletText("R : Rotate");
        ImGui::BulletText("S : Scale");
        ImGui::BulletText("X / Y / Z : Lock Axis  (Shift+Axis: Lock Plane)");
        ImGui::BulletText("Type number (e.g. 90, -2.5) + Enter");
        ImGui::BulletText("Shift: Fine adjust   |   Ctrl: Snap");
        ImGui::BulletText("LMB / Enter: Confirm | RMB / Esc: Cancel");
        ImGui::BulletText("Alt+G / Alt+R / Alt+S : Reset Transform");
        ImGui::BulletText("Shift+D : Duplicate  |  Del : Delete  |  F : Focus");
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "Camera & Gizmo");
        ImGui::Separator();
        ImGui::BulletText("RMB/MMB Drag: Look  |  Scroll: Zoom");
        ImGui::BulletText("RMB + WASD / Space / Shift: Fly");
        ImGui::BulletText("1/2/3/0: Move / Rotate / Scale / Hide Gizmo");
        ImGui::EndTooltip();
    }

    ImGui::End();
}
