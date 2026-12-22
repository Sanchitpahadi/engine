#include "AssetManager.h"
#include <algorithm>
#include <iostream>

AssetManager& AssetManager::Get()
{
    static AssetManager inst;
    return inst;
}

Mesh* AssetManager::LoadMesh(const std::string& path)
{
    return LoadMeshWithOptions(path, ModelImportOptions{}, nullptr, false);
}

Mesh* AssetManager::LoadMeshWithOptions(const std::string& path,
                                        const ModelImportOptions& options,
                                        ModelMetadata* outMeta,
                                        bool forceReload)
{
    if (!forceReload) {
        auto it = meshCache.find(path);
        if (it != meshCache.end()) {
            Mesh* existing = it->second.get();
            if (outMeta) {
                auto mit = meshMetaLookup.find(existing);
                if (mit != meshMetaLookup.end()) *outMeta = mit->second;
            }
            return existing;
        }
    }

    LoadedModelData loaded;
    if (!ModelLoader::Load(path, loaded, options)) {
        std::cerr << "[AssetManager] Failed to load mesh: " << path << "\n";
        return nullptr;
    }

    auto mesh = std::make_unique<Mesh>();
    mesh->Initc(loaded.vertices, loaded.indices);

    Mesh* raw = mesh.get();
    meshPathLookup[raw] = path;
    meshMetaLookup[raw] = loaded.metadata;

    // Cache under path (replaces previous cached entry on forceReload)
    meshCache[path] = std::move(mesh);

    if (outMeta) *outMeta = loaded.metadata;
    return raw;
}

std::string AssetManager::GetMeshPath(Mesh* mesh) const
{
    auto it = meshPathLookup.find(mesh);
    return it != meshPathLookup.end() ? it->second : std::string();
}

const ModelMetadata* AssetManager::GetMeshMetadata(Mesh* mesh) const
{
    auto it = meshMetaLookup.find(mesh);
    return it != meshMetaLookup.end() ? &it->second : nullptr;
}

Texture* AssetManager::LoadTexture(const std::string& path, bool flipY)
{
    auto it = textureCache.find(path);
    if (it != textureCache.end()) return it->second.get();

    auto tex = std::make_unique<Texture>(path.c_str(), flipY);
    if (!tex->IsValid()) return nullptr;

    Texture* raw = tex.get();
    textureCache[path] = std::move(tex);
    return raw;
}

Texture* AssetManager::LoadTextureFromMemory(const std::string& cacheKey,
                                             const std::vector<unsigned char>& bytes,
                                             bool flipY)
{
    auto it = textureCache.find(cacheKey);
    if (it != textureCache.end()) return it->second.get();

    auto tex = std::make_unique<Texture>(bytes.data(), bytes.size(), flipY);
    if (!tex->IsValid()) return nullptr;

    Texture* raw = tex.get();
    textureCache[cacheKey] = std::move(tex);
    return raw;
}

Material* AssetManager::CreateMaterial()
{
    auto mat = std::make_unique<Material>();
    mat->shader = defaultShader;
    Material* raw = mat.get();
    materials.push_back(std::move(mat));
    return raw;
}

void AssetManager::DestroyMaterial(Material* mat)
{
    materials.erase(std::remove_if(materials.begin(), materials.end(),
        [mat](const std::unique_ptr<Material>& m) { return m.get() == mat; }),
        materials.end());
}

void AssetManager::Clear()
{
    meshCache.clear();
    meshPathLookup.clear();
    meshMetaLookup.clear();
    textureCache.clear();
    materials.clear();
}
