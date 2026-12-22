#pragma once

#include <GLFW/glfw3.h>
#include <algorithm>

class Timer
{
    double last        = 0.0;
    bool   initialized = false;

public:
    float Delta()
    {
        double now = glfwGetTime();
        if (!initialized) {
            last        = now;
            initialized = true;
            return 0.016f;
        }
        float dt = static_cast<float>(now - last);
        last = now;
        return std::clamp(dt, 0.0f, 0.05f);
    }
};
