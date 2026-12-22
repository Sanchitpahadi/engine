#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <glm/glm.hpp>

enum class ModelFormat
{
    Unknown,
    OBJ,
    STL_ASCII,
    STL_Binary,
    GLTF,
    GLB
};

struct ModelImportOptions
{
    bool  normalizeScale  = true;   // Scales model so largest axis matches targetSize
    float targetSize      = 3.0f;   // Desired world-space extent when normalizing
    bool  centerOnGround  = true;   // Centers X/Z on 0 and places bottom face on Y = 0
    bool  convertZUpToYUp = false;  // Rotates -90 deg around X (SolidWorks / CAD Z-up exports)
    bool  autoFocusCamera = true;   // Frame imported entity immediately with camera
    bool  autoSelect      = true;   // Select imported entity so gizmo & G/R/S activate right away
};

struct ModelMetadata
{
    std::string sourcePath;
    ModelFormat format        = ModelFormat::Unknown;
    std::string formatLabel   = "UNKNOWN";
    size_t      vertexCount   = 0;
    size_t      triangleCount = 0;

    // Raw imported bounds (before normalization)
    glm::vec3 rawMin{ 0.0f };
    glm::vec3 rawMax{ 0.0f };

    // Final bounds (after optional Z-up / centering / normalization)
    glm::vec3 minBound{ 0.0f };
    glm::vec3 maxBound{ 0.0f };

    // Optional material info from .mtl or .gltf/.glb
    bool        hasMaterial    = false;
    glm::vec3   diffuseColor   = glm::vec3(0.84f, 0.86f, 0.90f);
    float       specularStr    = 0.5f;
    float       shininess      = 32.0f;
    std::string diffuseTexPath;
    std::vector<unsigned char> embeddedTexData; // Decoded via Texture(mem, size) for GLB
};

struct LoadedModelData
{
    std::vector<float>        vertices; // interleaved: pos.xyz, uv.xy, normal.xyz (8 floats/vert)
    std::vector<unsigned int> indices;
    ModelMetadata             metadata;
};

class ModelLoader
{
public:
    static bool IsSupportedExtension(const std::string& path);
    static std::string FormatToString(ModelFormat fmt);

    static bool Load(const std::string& path,
                     LoadedModelData& outModel,
                     const ModelImportOptions& options = ModelImportOptions{});

    // Helper: transforms raw vertex positions/normals according to options and populates metadata bounds.
    static void ApplyTransformAndBounds(LoadedModelData& model, const ModelImportOptions& options);

private:
    static bool LoadSTL(const std::string& path, LoadedModelData& outModel);
    static bool LoadSTLBinary(const std::vector<unsigned char>& bytes, LoadedModelData& outModel);
    static bool LoadSTLASCII(const std::string& path, LoadedModelData& outModel);
    static bool LoadGLTF(const std::string& path, LoadedModelData& outModel);
};
