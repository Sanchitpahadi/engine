#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

struct ObjMaterialInfo
{
    bool        hasMaterial    = false;
    glm::vec3   diffuseColor   = glm::vec3(0.85f, 0.85f, 0.88f);
    float       specularStr    = 0.5f;
    float       shininess      = 32.0f;
    std::string diffuseTexPath;
};

/*
 * Parses a Wavefront .obj into an interleaved vertex buffer:
 *   layout: pos.xyz, uv.xy, normal.xyz -> 8 floats/vertex
 * Handles v/vt/vn, negative indices, n-gon fan triangulation,
 * automatic face-normal generation when `vn` is missing, and
 * optional sidecar .mtl material loading (Kd, Ks, Ns, map_Kd).
 */
bool LoadOBJ(const std::string& path,
             std::vector<float>& outVertices,
             std::vector<unsigned int>& outIndices,
             ObjMaterialInfo* outMaterial = nullptr);
