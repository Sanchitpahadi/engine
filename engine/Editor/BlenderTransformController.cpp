#include "BlenderTransformController.h"
#include "AssetManager.h"
#include "imgui.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
float SnapFloat(float v, float step)
{
    if (step <= 1e-5f) return v;
    return std::round(v / step) * step;
}

glm::vec3 AxisToVec(AxisConstraint a)
{
    switch (a) {
        case AxisConstraint::X: return glm::vec3(1.0f, 0.0f, 0.0f);
        case AxisConstraint::Y: return glm::vec3(0.0f, 1.0f, 0.0f);
        case AxisConstraint::Z: return glm::vec3(0.0f, 0.0f, 1.0f);
        default:                return glm::vec3(0.0f);
    }
}

const char* AxisLabel(AxisConstraint a)
{
    switch (a) {
        case AxisConstraint::X:  return "X";
        case AxisConstraint::Y:  return "Y";
        case AxisConstraint::Z:  return "Z";
        case AxisConstraint::YZ: return "YZ";
        case AxisConstraint::XZ: return "XZ";
        case AxisConstraint::XY: return "XY";
        default:                 return "Free";
    }
}

const char* ModeLabel(BlenderMode m)
{
    switch (m) {
        case BlenderMode::Grab:   return "MOVE (G)";
        case BlenderMode::Rotate: return "ROTATE (R)";
        case BlenderMode::Scale:  return "SCALE (S)";
        default:                  return "";
    }
}
} // namespace

Entity BlenderTransformController::DuplicateEntity(Scene& scene, Entity source)
{
    if (!scene.transforms.count(source))
        return (Entity)-1;

    std::string baseName = scene.names.count(source) ? scene.names[source] : "Entity";
    Entity copy = scene.CreateEntity(baseName + " Copy");

    scene.transforms[copy] = scene.transforms[source];
    // Slight offset so the duplicate is visibly distinct right away
    scene.transforms[copy].position += glm::vec3(1.2f, 0.0f, 0.0f);

    if (scene.meshRenderers.count(source)) {
        const auto& srcMR = scene.meshRenderers[source];
        MeshRendererComponent copyMR;
        copyMR.mesh = srcMR.mesh;
        if (srcMR.material) {
            Material* mat = AssetManager::Get().CreateMaterial();
            *mat = *srcMR.material;
            copyMR.material = mat;
        }
        scene.meshRenderers[copy] = copyMR;
    }

    if (scene.lights.count(source)) {
        scene.lights[copy] = scene.lights[source];
    }

    if (scene.colliders.count(source)) {
        scene.colliders[copy] = scene.colliders[source];
    }

    if (scene.physics.count(source)) {
        scene.physics[copy] = scene.physics[source];
    }

    if (scene.orbits.count(source)) {
        scene.orbits[copy] = scene.orbits[source];
    }

    return copy;
}

void BlenderTransformController::Begin(BlenderMode mode, Scene& scene, Entity entity, const glm::vec2& /*mousePos*/)
{
    if (!scene.transforms.count(entity)) return;

    m_Mode            = mode;
    m_Axis            = AxisConstraint::None;
    m_Target          = entity;
    m_StartTransform  = scene.transforms[entity];
    m_AccumMouseDelta = glm::vec2(0.0f);
    m_LastAngleDeg    = 0.0f;
    m_DisplayValue    = (mode == BlenderMode::Scale) ? 1.0f : 0.0f;
    m_DisplayVec      = glm::vec3(0.0f);
    m_UsingNumeric    = false;
    m_NumericBuf.clear();
}

void BlenderTransformController::Confirm()
{
    m_Mode         = BlenderMode::None;
    m_Axis         = AxisConstraint::None;
    m_Target       = (Entity)-1;
    m_UsingNumeric = false;
    m_NumericBuf.clear();
}

void BlenderTransformController::Cancel(Scene& scene)
{
    if (m_Target != (Entity)-1 && scene.transforms.count(m_Target)) {
        scene.transforms[m_Target] = m_StartTransform;
    }
    Confirm();
}

void BlenderTransformController::ToggleAxis(AxisConstraint single, AxisConstraint plane, bool shiftHeld)
{
    AxisConstraint desired = shiftHeld ? plane : single;
    if (m_Axis == desired)
        m_Axis = AxisConstraint::None;
    else
        m_Axis = desired;
}

void BlenderTransformController::ProcessNumericInput(const InputSystem& input)
{
    const std::string& chars = input.GetTypedChars();
    for (char c : chars) {
        if (c >= '0' && c <= '9') {
            m_NumericBuf.push_back(c);
            m_UsingNumeric = true;
        } else if (c == '.' && m_NumericBuf.find('.') == std::string::npos) {
            m_NumericBuf.push_back(c);
            m_UsingNumeric = true;
        } else if (c == '-') {
            if (!m_NumericBuf.empty() && m_NumericBuf[0] == '-')
                m_NumericBuf.erase(m_NumericBuf.begin());
            else
                m_NumericBuf.insert(m_NumericBuf.begin(), '-');
            m_UsingNumeric = true;
        }
    }

    if (input.IsKeyPressed(GLFW_KEY_BACKSPACE) && !m_NumericBuf.empty()) {
        m_NumericBuf.pop_back();
        if (m_NumericBuf.empty())
            m_UsingNumeric = false;
    }
}

bool BlenderTransformController::TryParseNumber(float& outVal) const
{
    if (m_NumericBuf.empty() || m_NumericBuf == "-" || m_NumericBuf == "." || m_NumericBuf == "-.")
        return false;
    char* endPtr = nullptr;
    float v = std::strtof(m_NumericBuf.c_str(), &endPtr);
    if (endPtr == m_NumericBuf.c_str())
        return false;
    outVal = v;
    return true;
}

void BlenderTransformController::ApplyTransform(Scene& scene,
                                                const Camera& camera,
                                                int winW,
                                                int winH,
                                                bool shiftFine,
                                                bool ctrlSnap)
{
    if (!scene.transforms.count(m_Target)) return;

    auto& tr = scene.transforms[m_Target];
    const float fineScale = shiftFine ? 0.15f : 1.0f;
    m_IsFine     = shiftFine;
    m_IsSnapping = ctrlSnap;

    float typedVal = 0.0f;
    bool hasTyped  = m_UsingNumeric && TryParseNumber(typedVal);

    if (m_Mode == BlenderMode::Grab)
    {
        float dist = glm::length(camera.Position - m_StartTransform.position);
        float worldPerPixel = std::max(dist * 0.0018f, 0.002f) * fineScale;

        glm::vec3 offset(0.0f);
        if (hasTyped) {
            switch (m_Axis) {
                case AxisConstraint::X:  offset = glm::vec3(typedVal, 0.0f, 0.0f); break;
                case AxisConstraint::Y:  offset = glm::vec3(0.0f, typedVal, 0.0f); break;
                case AxisConstraint::Z:  offset = glm::vec3(0.0f, 0.0f, typedVal); break;
                default:                 offset = camera.GetRight() * typedVal;    break;
            }
        } else {
            glm::vec3 camRight = camera.GetRight();
            glm::vec3 camUp    = camera.GetUp();
            glm::vec3 freeMove = (camRight * m_AccumMouseDelta.x - camUp * m_AccumMouseDelta.y) * worldPerPixel;

            switch (m_Axis) {
                case AxisConstraint::X:  offset = glm::vec3(freeMove.x, 0.0f, 0.0f); break;
                case AxisConstraint::Y:  offset = glm::vec3(0.0f, freeMove.y, 0.0f); break;
                case AxisConstraint::Z:  offset = glm::vec3(0.0f, 0.0f, freeMove.z); break;
                case AxisConstraint::YZ: offset = glm::vec3(0.0f, freeMove.y, freeMove.z); break;
                case AxisConstraint::XZ: offset = glm::vec3(freeMove.x, 0.0f, freeMove.z); break;
                case AxisConstraint::XY: offset = glm::vec3(freeMove.x, freeMove.y, 0.0f); break;
                default:                 offset = freeMove; break;
            }

            if (ctrlSnap) {
                constexpr float snapStep = 0.5f;
                offset.x = SnapFloat(offset.x, snapStep);
                offset.y = SnapFloat(offset.y, snapStep);
                offset.z = SnapFloat(offset.z, snapStep);
            }
        }

        tr.position  = m_StartTransform.position + offset;
        m_DisplayVec = offset;
    }
    else if (m_Mode == BlenderMode::Rotate)
    {
        float deg = 0.0f;
        if (hasTyped) {
            deg = typedVal;
        } else {
            deg = m_AccumMouseDelta.x * 0.45f * fineScale;
            if (ctrlSnap)
                deg = SnapFloat(deg, 15.0f);
        }

        glm::vec3 newRot = m_StartTransform.rotation;
        switch (m_Axis) {
            case AxisConstraint::X:  newRot.x += deg; break;
            case AxisConstraint::Y:  newRot.y += deg; break;
            case AxisConstraint::Z:  newRot.z += deg; break;
            case AxisConstraint::YZ: newRot.y += deg; newRot.z += deg; break;
            case AxisConstraint::XZ: newRot.x += deg; newRot.z += deg; break;
            case AxisConstraint::XY: newRot.x += deg; newRot.y += deg; break;
            default:
                // Default free rotation around Y (turntable feel, easiest for placing 3D assets)
                // while respecting vertical mouse drag for pitch
                newRot.y += deg;
                if (!hasTyped) {
                    float pitchDeg = m_AccumMouseDelta.y * 0.30f * fineScale;
                    if (ctrlSnap) pitchDeg = SnapFloat(pitchDeg, 15.0f);
                    newRot.x += pitchDeg;
                }
                break;
        }

        tr.rotation    = newRot;
        m_DisplayValue = deg;
        (void)winW;
        (void)winH;
    }
    else if (m_Mode == BlenderMode::Scale)
    {
        float factor = 1.0f;
        if (hasTyped) {
            factor = std::max(std::abs(typedVal), 0.05f);
        } else {
            float rawDelta = (m_AccumMouseDelta.x - m_AccumMouseDelta.y) * 0.008f * fineScale;
            factor = std::max(1.0f + rawDelta, 0.05f);
            if (ctrlSnap)
                factor = std::max(SnapFloat(factor, 0.1f), 0.1f);
        }

        glm::vec3 newScale = m_StartTransform.scale;
        switch (m_Axis) {
            case AxisConstraint::X:  newScale.x = std::max(m_StartTransform.scale.x * factor, 0.05f); break;
            case AxisConstraint::Y:  newScale.y = std::max(m_StartTransform.scale.y * factor, 0.05f); break;
            case AxisConstraint::Z:  newScale.z = std::max(m_StartTransform.scale.z * factor, 0.05f); break;
            case AxisConstraint::YZ:
                newScale.y = std::max(m_StartTransform.scale.y * factor, 0.05f);
                newScale.z = std::max(m_StartTransform.scale.z * factor, 0.05f);
                break;
            case AxisConstraint::XZ:
                newScale.x = std::max(m_StartTransform.scale.x * factor, 0.05f);
                newScale.z = std::max(m_StartTransform.scale.z * factor, 0.05f);
                break;
            case AxisConstraint::XY:
                newScale.x = std::max(m_StartTransform.scale.x * factor, 0.05f);
                newScale.y = std::max(m_StartTransform.scale.y * factor, 0.05f);
                break;
            default:
                newScale = glm::max(m_StartTransform.scale * factor, glm::vec3(0.05f));
                break;
        }

        tr.scale       = newScale;
        m_DisplayValue = factor;
    }
}

bool BlenderTransformController::Update(const InputSystem& input,
                                        Scene& scene,
                                        GameState& gs,
                                        Camera& camera,
                                        int winW,
                                        int winH,
                                        bool uiWantsKeyboard,
                                        bool /*uiWantsMouse*/,
                                        bool rmbHeld)
{
    // If target disappeared while editing, exit safely
    if (IsActive() && !scene.transforms.count(m_Target)) {
        Confirm();
        return false;
    }

    // ── Active Blender modal transform (G / R / S) ───────────────────────────
    if (IsActive())
    {
        // Cancel with Escape or Right Mouse Button
        if (input.IsKeyPressed(GLFW_KEY_ESCAPE) || input.IsMousePressed(GLFW_MOUSE_BUTTON_RIGHT)) {
            Cancel(scene);
            return true;
        }

        // Confirm with Left Mouse Button or Enter
        if (input.IsMousePressed(GLFW_MOUSE_BUTTON_LEFT) ||
            input.IsKeyPressed(GLFW_KEY_ENTER) ||
            input.IsKeyPressed(GLFW_KEY_KP_ENTER)) {
            Confirm();
            return true;
        }

        // Switch mode seamlessly without losing origin (Blender behavior: G -> R -> S)
        if (input.IsKeyPressed(GLFW_KEY_G)) {
            scene.transforms[m_Target] = m_StartTransform;
            Begin(BlenderMode::Grab, scene, m_Target, input.GetMousePos());
        } else if (input.IsKeyPressed(GLFW_KEY_R)) {
            scene.transforms[m_Target] = m_StartTransform;
            Begin(BlenderMode::Rotate, scene, m_Target, input.GetMousePos());
        } else if (input.IsKeyPressed(GLFW_KEY_S)) {
            scene.transforms[m_Target] = m_StartTransform;
            Begin(BlenderMode::Scale, scene, m_Target, input.GetMousePos());
        }

        // Axis locks (X/Y/Z or Shift+X/Y/Z for plane lock)
        bool shift = input.IsShiftDown();
        if (input.IsKeyPressed(GLFW_KEY_X)) ToggleAxis(AxisConstraint::X, AxisConstraint::YZ, shift);
        if (input.IsKeyPressed(GLFW_KEY_Y)) ToggleAxis(AxisConstraint::Y, AxisConstraint::XZ, shift);
        if (input.IsKeyPressed(GLFW_KEY_Z)) ToggleAxis(AxisConstraint::Z, AxisConstraint::XY, shift);

        // Numeric typing
        ProcessNumericInput(input);

        // Accumulate mouse movement (only while not overridden by typed number)
        if (!m_UsingNumeric) {
            m_AccumMouseDelta += input.GetMouseDelta();
        }

        ApplyTransform(scene, camera, winW, winH, shift, input.IsCtrlDown());
        return true;
    }

    // ── Non-modal Blender quick shortcuts ────────────────────────────────────
    if (uiWantsKeyboard || rmbHeld)
        return false;

    Entity sel = (gs.selectedObjectID >= 0) ? (Entity)gs.selectedObjectID : (Entity)-1;
    bool hasSel = (sel != (Entity)-1) && scene.transforms.count(sel) > 0;
    if (!hasSel)
        return false;

    bool alt   = input.IsAltDown();
    bool shift = input.IsShiftDown();
    bool ctrl  = input.IsCtrlDown();

    // Alt+G / Alt+R / Alt+S: Reset Position / Rotation / Scale
    if (alt) {
        if (input.IsKeyPressed(GLFW_KEY_G)) {
            scene.transforms[sel].position = glm::vec3(0.0f);
            return true;
        }
        if (input.IsKeyPressed(GLFW_KEY_R)) {
            scene.transforms[sel].rotation = glm::vec3(0.0f);
            return true;
        }
        if (input.IsKeyPressed(GLFW_KEY_S)) {
            scene.transforms[sel].scale = glm::vec3(1.0f);
            return true;
        }
    }

    // Shift+D: Duplicate selected entity
    if (shift && !ctrl && input.IsKeyPressed(GLFW_KEY_D)) {
        Entity dup = DuplicateEntity(scene, sel);
        if (dup != (Entity)-1) {
            gs.selectedObjectID = (int)dup;
            Begin(BlenderMode::Grab, scene, dup, input.GetMousePos());
        }
        return true;
    }

    // F: Focus / frame camera on selected entity
    if (!ctrl && !alt && input.IsKeyPressed(GLFW_KEY_F)) {
        const auto& tr = scene.transforms[sel];
        float radius = std::max({ tr.scale.x, tr.scale.y, tr.scale.z, 1.0f });
        camera.FocusOn(tr.position, radius * 4.0f + 2.5f);
        return true;
    }

    // Delete: Remove selected entity
    if (input.IsKeyPressed(GLFW_KEY_DELETE)) {
        scene.DestroyEntity(sel);
        gs.selectedObjectID = -1;
        return true;
    }

    // G / R / S: Start Blender modal transform
    if (!ctrl && !alt && !shift) {
        if (input.IsKeyPressed(GLFW_KEY_G)) {
            Begin(BlenderMode::Grab, scene, sel, input.GetMousePos());
            return true;
        }
        if (input.IsKeyPressed(GLFW_KEY_R)) {
            Begin(BlenderMode::Rotate, scene, sel, input.GetMousePos());
            return true;
        }
        if (input.IsKeyPressed(GLFW_KEY_S)) {
            Begin(BlenderMode::Scale, scene, sel, input.GetMousePos());
            return true;
        }
    }

    return false;
}

glm::vec2 BlenderTransformController::ProjectToScreen(const glm::vec3& worldPos,
                                                      const glm::mat4& viewProj,
                                                      int winW,
                                                      int winH,
                                                      bool& outVisible) const
{
    glm::vec4 clip = viewProj * glm::vec4(worldPos, 1.0f);
    if (clip.w <= 0.001f) {
        outVisible = false;
        return glm::vec2(0.0f);
    }
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    outVisible = true;
    return glm::vec2(
        (ndc.x * 0.5f + 0.5f) * (float)winW,
        (1.0f - (ndc.y * 0.5f + 0.5f)) * (float)winH
    );
}

void BlenderTransformController::DrawOverlay(const Scene& scene,
                                             const Camera& camera,
                                             int winW,
                                             int winH) const
{
    if (!IsActive() || m_Target == (Entity)-1 || !scene.transforms.count(m_Target))
        return;

    ImDrawList* draw = ImGui::GetForegroundDrawList();
    const glm::mat4 vp = camera.GetProjection() * camera.GetViewMatrix();
    const glm::vec3 origin = scene.transforms.at(m_Target).position;

    auto DrawAxisGuide = [&](const glm::vec3& axis, ImU32 color) {
        bool v0 = false, v1 = false;
        glm::vec2 p0 = ProjectToScreen(origin - axis * 200.0f, vp, winW, winH, v0);
        glm::vec2 p1 = ProjectToScreen(origin + axis * 200.0f, vp, winW, winH, v1);
        if (v0 && v1) {
            draw->AddLine(ImVec2(p0.x, p0.y), ImVec2(p1.x, p1.y), color, 1.8f);
        } else {
            // Fallback clipped near origin
            bool vc = false, vp_ok = false;
            glm::vec2 pc = ProjectToScreen(origin, vp, winW, winH, vc);
            glm::vec2 pp = ProjectToScreen(origin + axis * 15.0f, vp, winW, winH, vp_ok);
            if (vc && vp_ok) {
                glm::vec2 d = pp - pc;
                float len = glm::length(d);
                if (len > 0.001f) {
                    d /= len;
                    draw->AddLine(
                        ImVec2(pc.x - d.x * 2000.0f, pc.y - d.y * 2000.0f),
                        ImVec2(pc.x + d.x * 2000.0f, pc.y + d.y * 2000.0f),
                        color, 1.8f
                    );
                }
            }
        }
    };

    if (m_Axis == AxisConstraint::X || m_Axis == AxisConstraint::XY || m_Axis == AxisConstraint::XZ)
        DrawAxisGuide(glm::vec3(1, 0, 0), IM_COL32(245, 70, 70, 220));
    if (m_Axis == AxisConstraint::Y || m_Axis == AxisConstraint::XY || m_Axis == AxisConstraint::YZ)
        DrawAxisGuide(glm::vec3(0, 1, 0), IM_COL32(70, 225, 90, 220));
    if (m_Axis == AxisConstraint::Z || m_Axis == AxisConstraint::XZ || m_Axis == AxisConstraint::YZ)
        DrawAxisGuide(glm::vec3(0, 0, 1), IM_COL32(75, 145, 255, 220));

    // Compact bottom-center HUD badge showing live value & controls
    char valBuf[128];
    if (m_UsingNumeric) {
        std::snprintf(valBuf, sizeof(valBuf), "Input: %s_", m_NumericBuf.c_str());
    } else if (m_Mode == BlenderMode::Grab) {
        std::snprintf(valBuf, sizeof(valBuf), "d(%.2f, %.2f, %.2f)", m_DisplayVec.x, m_DisplayVec.y, m_DisplayVec.z);
    } else if (m_Mode == BlenderMode::Rotate) {
        std::snprintf(valBuf, sizeof(valBuf), "%+.1f deg", m_DisplayValue);
    } else {
        std::snprintf(valBuf, sizeof(valBuf), "%.2fx", m_DisplayValue);
    }

    char hud[256];
    std::snprintf(hud, sizeof(hud), "%s  [%s]   %s%s%s   |  X/Y/Z Lock  |  Enter/LMB Confirm  |  RMB/Esc Cancel",
                  ModeLabel(m_Mode),
                  AxisLabel(m_Axis),
                  valBuf,
                  m_IsFine ? "  [FINE]" : "",
                  m_IsSnapping ? "  [SNAP]" : "");

    ImVec2 textSize = ImGui::CalcTextSize(hud);
    ImVec2 pos((winW - textSize.x) * 0.5f, winH - 46.0f);
    ImVec2 pad(14.0f, 8.0f);
    draw->AddRectFilled(
        ImVec2(pos.x - pad.x, pos.y - pad.y),
        ImVec2(pos.x + textSize.x + pad.x, pos.y + textSize.y + pad.y),
        IM_COL32(20, 24, 32, 230),
        6.0f
    );
    draw->AddRect(
        ImVec2(pos.x - pad.x, pos.y - pad.y),
        ImVec2(pos.x + textSize.x + pad.x, pos.y + textSize.y + pad.y),
        IM_COL32(65, 145, 245, 220),
        6.0f, 0, 1.2f
    );
    draw->AddText(pos, IM_COL32(240, 244, 250, 255), hud);
}
