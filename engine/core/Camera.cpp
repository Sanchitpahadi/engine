#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera()
{
    Yaw   = -90.0f;
    Pitch = 0.0f;
    UpdateVectors();
}

void Camera::UpdateVectors()
{
    glm::vec3 front;
    front.x = std::cos(glm::radians(Yaw)) * std::cos(glm::radians(Pitch));
    front.y = std::sin(glm::radians(Pitch));
    front.z = std::sin(glm::radians(Yaw)) * std::cos(glm::radians(Pitch));
    Front = glm::normalize(front);
}

glm::vec3 Camera::GetRight() const
{
    return glm::normalize(glm::cross(Front, glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 Camera::GetUp() const
{
    return glm::normalize(glm::cross(GetRight(), Front));
}

glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(Position, Position + Front, glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::SetProjection(float fov, float aspect, float nearPlane, float farPlane)
{
    projection = glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}

glm::mat4 Camera::GetProjection() const
{
    return projection;
}

void Camera::SetRotation(float yaw, float pitch)
{
    Yaw   = yaw;
    Pitch = std::clamp(pitch, -89.0f, 89.0f);
    UpdateVectors();
}

void Camera::ProcessKeyboard(GLFWwindow* window, float dt)
{
    float velocity  = speed * dt;
    glm::vec3 right = GetRight();

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        Position += Front * velocity;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        Position -= Front * velocity;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        Position -= right * velocity;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        Position += right * velocity;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        Position += glm::vec3(0.0f, 1.0f, 0.0f) * velocity;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        Position -= glm::vec3(0.0f, 1.0f, 0.0f) * velocity;
}

void Camera::ProcessMouse(float xoffset, float yoffset)
{
    Yaw   += xoffset * sensitivity;
    Pitch += yoffset * sensitivity;
    Pitch = std::clamp(Pitch, -89.0f, 89.0f);
    UpdateVectors();
}

void Camera::Zoom(float scrollDelta)
{
    if (std::abs(scrollDelta) < 1e-5f) return;
    Position += Front * (scrollDelta * zoomSpeed);
}

void Camera::FocusOn(const glm::vec3& target, float distance)
{
    Position = target - Front * std::max(distance, 1.5f);
}
