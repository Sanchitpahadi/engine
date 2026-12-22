#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <array>
#include <string>

class InputSystem
{
public:
    InputSystem() = default;

    // Install GLFW scroll callback while chaining any previously installed callback (e.g. ImGui).
    void Init(GLFWwindow* window);

    // Sample all key/mouse/cursor state once per frame.
    // Call before reading input queries for that frame.
    void Update(GLFWwindow* window, float dt);

    // Call when a modal tool is NOT consuming Escape to allow closing the app.
    void HandleDefaultExit(GLFWwindow* window) const;

    // Keyboard queries
    bool IsKeyDown(int key) const;
    bool IsKeyPressed(int key) const;   // true only on the frame the key went down
    bool IsKeyReleased(int key) const;  // true only on the frame the key went up

    // Mouse button queries
    bool IsMouseDown(int button) const;
    bool IsMousePressed(int button) const;
    bool IsMouseReleased(int button) const;

    // Modifiers
    bool IsShiftDown() const;
    bool IsCtrlDown() const;
    bool IsAltDown() const;

    // Pointer & wheel
    glm::vec2 GetMousePos() const     { return m_MousePos; }
    glm::vec2 GetMouseDelta() const   { return m_MouseDelta; }
    float     GetScrollDelta() const  { return m_ScrollDelta; }

    // Character input buffer collected for the current frame (used for numeric typing in G/R/S)
    const std::string& GetTypedChars() const { return m_TypedChars; }

    // Reset per-frame delta on focus/mode switches to avoid jumps
    void ClearMouseDelta() { m_MouseDelta = glm::vec2(0.0f); }

    static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void CharCallback(GLFWwindow* window, unsigned int codepoint);

private:
    static constexpr int MAX_KEYS    = GLFW_KEY_LAST + 1;
    static constexpr int MAX_BUTTONS = GLFW_MOUSE_BUTTON_LAST + 1;

    std::array<bool, MAX_KEYS>    m_CurrKeys{};
    std::array<bool, MAX_KEYS>    m_PrevKeys{};
    std::array<bool, MAX_BUTTONS> m_CurrMouse{};
    std::array<bool, MAX_BUTTONS> m_PrevMouse{};

    glm::vec2 m_MousePos{ 0.0f };
    glm::vec2 m_PrevMousePos{ 0.0f };
    glm::vec2 m_MouseDelta{ 0.0f };
    bool      m_FirstMouse = true;

    float       m_ScrollAccum = 0.0f;
    float       m_ScrollDelta = 0.0f;
    std::string m_TypedAccum;
    std::string m_TypedChars;

    static inline InputSystem*  s_Instance        = nullptr;
    static inline GLFWscrollfun s_PrevScrollCb    = nullptr;
    static inline GLFWcharfun   s_PrevCharCb      = nullptr;
};
