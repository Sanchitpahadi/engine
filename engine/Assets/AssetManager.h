#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include "Mesh.h"
#include "Material.h"
#include "Shader.h"
#include "Texture.h"
#include "ModelLoader.h"

/*
 * Caches meshes, model metadata, textures, and materials so imported assets
 * (.obj/.mtl, .stl, .gltf, .glb) are loaded once and reused cleanly across
 * entities and SceneSerializer Save/Load.
 */
class AssetManager
{
public:
    static AssetManager& Get();

    // Cached load with default options (used by SceneSerializer & existing callers).
    Mesh* LoadMesh(const std::string& path);

    // Load with explicit Blender/SolidWorks import options.
    // Returns cached mesh unless forceReload == true.
    Mesh* LoadMeshWithOptions(const std::string& path,
                              const ModelImportOptions& options,
                              ModelMetadata* outMeta = nullptr,
                              bool forceReload = false);

    std::string          GetMeshPath(Mesh* mesh) const;
    const ModelMetadata* GetMeshMetadata(Mesh* mesh) const;

    Texture* LoadTexture(const std::string& path, bool flipY = true);
    Texture* LoadTextureFromMemory(const std::string& cacheKey,
                                   const std::vector<unsigned char>& bytes,
                                   bool flipY = false);

    Material* CreateMaterial();
    void      DestroyMaterial(Material* mat);

    void    SetDefaultShader(Shader* shader) { defaultShader = shader; }
    Shader* GetDefaultShader() const { return defaultShader; }

    void Clear();

private:
    AssetManager() = default;

    std::unordered_map<std::string, std::unique_ptr<Mesh>>    meshCache;
    std::unordered_map<Mesh*, std::string>                    meshPathLookup;
    std::unordered_map<Mesh*, ModelMetadata>                  meshMetaLookup;
    std::unordered_map<std::string, std::unique_ptr<Texture>> textureCache;
    std::vector<std::unique_ptr<Material>>                    materials;
    Shader* defaultShader = nullptr;
};
