#pragma once

#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

class Camera
{
public:
    glm::vec3 Position = glm::vec3(0.0f, 0.0f, 3.0f);

    Camera();

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjection() const;

    glm::vec3 GetFront() const { return Front; }
    glm::vec3 GetRight() const;
    glm::vec3 GetUp() const;

    void SetProjection(float fov, float aspect, float nearPlane, float farPlane);
    void SetRotation(float yaw, float pitch);

    void ProcessKeyboard(GLFWwindow* window, float dt);
    void ProcessMouse(float xoffset, float yoffset);
    void Zoom(float scrollDelta);
    void FocusOn(const glm::vec3& target, float distance = 6.0f);

private:
    void UpdateVectors();

    glm::vec3 Front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 Up    = glm::vec3(0.0f, 1.0f,  0.0f);
    float Yaw   = -90.0f;
    float Pitch = 0.0f;

    float speed       = 5.0f;
    float sensitivity = 0.1f;
    float zoomSpeed   = 1.25f;

    glm::mat4 projection = glm::mat4(1.0f);
};
