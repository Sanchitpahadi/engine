#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct TransformComponent
{
    glm::vec3 position{ 0.0f };
    glm::vec3 rotation{ 0.0f }; // degrees (pitch X, yaw Y, roll Z)
    glm::vec3 scale{ 1.0f };

    glm::mat4 GetRotationMatrix() const
    {
        glm::mat4 rot = glm::mat4(1.0f);
        rot = glm::rotate(rot, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        rot = glm::rotate(rot, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        rot = glm::rotate(rot, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        return rot;
    }

    // Default forward points downward-front so newly created Directional/Spot lights illuminate the ground
    glm::vec3 GetForward() const
    {
        glm::vec4 dir = GetRotationMatrix() * glm::vec4(0.0f, -1.0f, 0.0f, 0.0f);
        return glm::normalize(glm::vec3(dir));
    }

    glm::mat4 GetMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, position);
        model *= GetRotationMatrix();
        model = glm::scale(model, scale);
        return model;
    }
};
