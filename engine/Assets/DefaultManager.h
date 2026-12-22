#pragma once

#include "Mesh.h"
#include "Material.h"
#include "Shader.h"

class DefaultManager
{
public:
    static void Init(Mesh* cube, Mesh* sphere, Material* mat, Shader* lightShd = nullptr)
    {
        cubeMesh        = cube;
        sphereMesh      = sphere;
        defaultMaterial = mat;
        lightShader     = lightShd;
    }

    static Mesh*     GetCubeMesh()        { return cubeMesh; }
    static Mesh*     GetSphereMesh()      { return sphereMesh; }
    static Material* GetDefaultMaterial() { return defaultMaterial; }
    static Shader*   GetLightShader()     { return lightShader; }

private:
    static inline Mesh*     cubeMesh        = nullptr;
    static inline Mesh*     sphereMesh      = nullptr;
    static inline Material* defaultMaterial = nullptr;
    static inline Shader*   lightShader     = nullptr;
};
