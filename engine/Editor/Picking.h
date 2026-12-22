#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include "Scene.h"
#include "Camera.h"
#include "AssetManager.h"

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction; // normalised
};

// Unproject a mouse click into a world-space ray
inline Ray ScreenToRay(double mouseX, double mouseY,
                       int screenW, int screenH,
                       const glm::mat4& view,
                       const glm::mat4& proj)
{
    if (screenW <= 0 || screenH <= 0)
        return { glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f) };

    float ndcX =  (2.0f * (float)mouseX / screenW) - 1.0f;
    float ndcY = -((2.0f * (float)mouseY / screenH) - 1.0f);

    glm::vec4 rayClip  = glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 rayEye   = glm::inverse(proj) * rayClip;
    rayEye             = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f);

    glm::vec3 rayWorld = glm::normalize(glm::vec3(glm::inverse(view) * rayEye));
    glm::vec3 origin   = glm::vec3(glm::inverse(view)[3]);

    return { origin, rayWorld };
}

// Slab-method AABB intersection. Returns t (distance) or -1 on miss.
inline float RayAABB(const Ray& ray,
                     glm::vec3 boxMin, glm::vec3 boxMax)
{
    glm::vec3 invDir;
    invDir.x = (std::abs(ray.direction.x) > 1e-6f) ? (1.0f / ray.direction.x) : 1e30f;
    invDir.y = (std::abs(ray.direction.y) > 1e-6f) ? (1.0f / ray.direction.y) : 1e30f;
    invDir.z = (std::abs(ray.direction.z) > 1e-6f) ? (1.0f / ray.direction.z) : 1e30f;

    glm::vec3 t0 = (boxMin - ray.origin) * invDir;
    glm::vec3 t1 = (boxMax - ray.origin) * invDir;
    glm::vec3 tMin = glm::min(t0, t1);
    glm::vec3 tMax = glm::max(t0, t1);
    float tEnter = glm::max(glm::max(tMin.x, tMin.y), tMin.z);
    float tExit  = glm::min(glm::min(tMax.x, tMax.y), tMax.z);
    if (tExit < 0.0f || tEnter > tExit) return -1.0f;
    return tEnter >= 0.0f ? tEnter : tExit;
}

// Transform local AABB corners into a conservative world-space AABB
inline void TransformAABB(const glm::vec3& localMin,
                          const glm::vec3& localMax,
                          const glm::mat4& model,
                          glm::vec3& outMin,
                          glm::vec3& outMax)
{
    outMin = glm::vec3(1e30f);
    outMax = glm::vec3(-1e30f);

    for (int i = 0; i < 8; ++i) {
        glm::vec3 corner(
            (i & 1) ? localMax.x : localMin.x,
            (i & 2) ? localMax.y : localMin.y,
            (i & 4) ? localMax.z : localMin.z
        );
        glm::vec3 w = glm::vec3(model * glm::vec4(corner, 1.0f));
        outMin = glm::min(outMin, w);
        outMax = glm::max(outMax, w);
    }
}

// Test every pickable entity (meshes using real imported bounds, plus visible lights)
inline int PickEntity(const Ray& ray, Scene& scene)
{
    int   closest = -1;
    float bestT   = 1e30f;

    for (Entity e : scene.entities)
    {
        if (!scene.transforms.count(e)) continue;

        bool hasMesh  = scene.meshRenderers.count(e) > 0;
        bool hasLight = scene.lights.count(e) > 0 && scene.lights[e].showGizmo;
        if (!hasMesh && !hasLight) continue;

        auto& tr = scene.transforms[e];
        glm::vec3 boxMin, boxMax;

        if (hasLight && !hasMesh) {
            glm::vec3 half = glm::max(tr.scale * 0.5f, glm::vec3(0.55f));
            boxMin = tr.position - half;
            boxMax = tr.position + half;
        } else {
            const auto& mr = scene.meshRenderers[e];
            const ModelMetadata* meta = mr.mesh ? AssetManager::Get().GetMeshMetadata(mr.mesh) : nullptr;
            if (meta) {
                TransformAABB(meta->minBound, meta->maxBound, tr.GetMatrix(), boxMin, boxMax);
            } else {
                TransformAABB(glm::vec3(-0.5f), glm::vec3(0.5f), tr.GetMatrix(), boxMin, boxMax);
            }
        }

        float t = RayAABB(ray, boxMin, boxMax);
        if (t > 0.0f && t < bestT)
        {
            bestT   = t;
            closest = (int)e;
        }
    }
    return closest;
}
