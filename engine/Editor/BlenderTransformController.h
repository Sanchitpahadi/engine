#pragma once

#include <glm/glm.hpp>
#include <string>
#include "Scene.h"
#include "Camera.h"
#include "InputSystem.h"
#include "GameState.h"

enum class BlenderMode
{
    None = 0,
    Grab,
    Rotate,
    Scale
};

enum class AxisConstraint
{
    None = 0,
    X,
    Y,
    Z,
    YZ, // Shift+X (exclude X)
    XZ, // Shift+Y (exclude Y)
    XY  // Shift+Z (exclude Z)
};

class BlenderTransformController
{
public:
    // Processes Blender-style modal G/R/S editing plus quick shortcuts (Alt+G/R/S, Shift+D, Delete, F).
    // Returns true if this controller actively owns keyboard/mouse input this frame.
    bool Update(const InputSystem& input,
                Scene& scene,
                GameState& gs,
                Camera& camera,
                int winW,
                int winH,
                bool uiWantsKeyboard,
                bool uiWantsMouse,
                bool rmbHeld);

    // Draws crisp X/Y/Z axis guide lines and a compact status bar overlay when in modal mode.
    void DrawOverlay(const Scene& scene,
                     const Camera& camera,
                     int winW,
                     int winH) const;

    bool        IsActive() const { return m_Mode != BlenderMode::None; }
    BlenderMode GetMode()  const { return m_Mode; }

    // Helper exposed for toolbar buttons / tests
    static Entity DuplicateEntity(Scene& scene, Entity source);

private:
    void Begin(BlenderMode mode, Scene& scene, Entity entity, const glm::vec2& mousePos);
    void Confirm();
    void Cancel(Scene& scene);
    void ToggleAxis(AxisConstraint single, AxisConstraint plane, bool shiftHeld);
    void ProcessNumericInput(const InputSystem& input);
    bool TryParseNumber(float& outVal) const;
    void ApplyTransform(Scene& scene, const Camera& camera, int winW, int winH,
                        bool shiftFine, bool ctrlSnap);

    glm::vec2 ProjectToScreen(const glm::vec3& worldPos,
                              const glm::mat4& viewProj,
                              int winW,
                              int winH,
                              bool& outVisible) const;

    BlenderMode        m_Mode           = BlenderMode::None;
    AxisConstraint     m_Axis           = AxisConstraint::None;
    Entity             m_Target         = (Entity)-1;
    TransformComponent m_StartTransform{};

    glm::vec2   m_AccumMouseDelta{ 0.0f };
    float       m_LastAngleDeg   = 0.0f;
    float       m_DisplayValue   = 0.0f;
    glm::vec3   m_DisplayVec{ 0.0f };
    bool        m_UsingNumeric   = false;
    bool        m_IsSnapping     = false;
    bool        m_IsFine         = false;
    std::string m_NumericBuf;
};
