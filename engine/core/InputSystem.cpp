#include "InputSystem.h"
#include <string>

void InputSystem::Init(GLFWwindow* window)
{
    s_Instance = this;

    // Chain scroll and char callbacks so Dear ImGui keeps receiving all events
    s_PrevScrollCb = glfwSetScrollCallback(window, ScrollCallback);
    s_PrevCharCb   = glfwSetCharCallback(window, CharCallback);

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    m_MousePos     = glm::vec2((float)mx, (float)my);
    m_PrevMousePos = m_MousePos;
    m_FirstMouse   = false;
}

void InputSystem::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    if (s_PrevScrollCb)
        s_PrevScrollCb(window, xoffset, yoffset);
    if (s_Instance)
        s_Instance->m_ScrollAccum += static_cast<float>(yoffset);
}

void InputSystem::CharCallback(GLFWwindow* window, unsigned int codepoint)
{
    if (s_PrevCharCb)
        s_PrevCharCb(window, codepoint);
    if (s_Instance && codepoint >= 32 && codepoint < 127)
        s_Instance->m_TypedAccum.push_back(static_cast<char>(codepoint));
}

void InputSystem::Update(GLFWwindow* window, float /*dt*/)
{
    m_PrevKeys  = m_CurrKeys;
    m_PrevMouse = m_CurrMouse;

    for (int k = GLFW_KEY_SPACE; k <= GLFW_KEY_LAST; ++k)
        m_CurrKeys[k] = (glfwGetKey(window, k) == GLFW_PRESS);

    for (int b = 0; b <= GLFW_MOUSE_BUTTON_LAST; ++b)
        m_CurrMouse[b] = (glfwGetMouseButton(window, b) == GLFW_PRESS);

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    m_MousePos = glm::vec2((float)mx, (float)my);

    if (m_FirstMouse) {
        m_PrevMousePos = m_MousePos;
        m_FirstMouse   = false;
    }

    m_MouseDelta   = m_MousePos - m_PrevMousePos;
    m_PrevMousePos = m_MousePos;

    m_ScrollDelta = m_ScrollAccum;
    m_ScrollAccum = 0.0f;

    m_TypedChars.swap(m_TypedAccum);
    m_TypedAccum.clear();
}

void InputSystem::HandleDefaultExit(GLFWwindow* window) const
{
    if (IsKeyPressed(GLFW_KEY_ESCAPE))
        glfwSetWindowShouldClose(window, true);
}

bool InputSystem::IsKeyDown(int key) const
{
    return key >= 0 && key < MAX_KEYS && m_CurrKeys[key];
}

bool InputSystem::IsKeyPressed(int key) const
{
    return key >= 0 && key < MAX_KEYS && m_CurrKeys[key] && !m_PrevKeys[key];
}

bool InputSystem::IsKeyReleased(int key) const
{
    return key >= 0 && key < MAX_KEYS && !m_CurrKeys[key] && m_PrevKeys[key];
}

bool InputSystem::IsMouseDown(int button) const
{
    return button >= 0 && button < MAX_BUTTONS && m_CurrMouse[button];
}

bool InputSystem::IsMousePressed(int button) const
{
    return button >= 0 && button < MAX_BUTTONS && m_CurrMouse[button] && !m_PrevMouse[button];
}

bool InputSystem::IsMouseReleased(int button) const
{
    return button >= 0 && button < MAX_BUTTONS && !m_CurrMouse[button] && m_PrevMouse[button];
}

bool InputSystem::IsShiftDown() const
{
    return IsKeyDown(GLFW_KEY_LEFT_SHIFT) || IsKeyDown(GLFW_KEY_RIGHT_SHIFT);
}

bool InputSystem::IsCtrlDown() const
{
    return IsKeyDown(GLFW_KEY_LEFT_CONTROL) || IsKeyDown(GLFW_KEY_RIGHT_CONTROL);
}

bool InputSystem::IsAltDown() const
{
    return IsKeyDown(GLFW_KEY_LEFT_ALT) || IsKeyDown(GLFW_KEY_RIGHT_ALT);
}
