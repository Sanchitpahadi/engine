#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include "ModelLoader.h"
#include "ObjLoader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

std::string PathToUTF8(const std::filesystem::path& path)
{
    try {
        const auto utf8 = path.u8string();
        return std::string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
    } catch (...) {
        return "";
    }
}

std::filesystem::path UTF8ToPath(const std::string& text)
{
    try {
        return std::filesystem::u8path(text);
    } catch (...) {
        return std::filesystem::path(text);
    }
}

std::string ToLowerExt(const std::string& path)
{
    std::string ext = PathToUTF8(UTF8ToPath(path).extension());
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

glm::vec2 ComputeBoxUV(const glm::vec3& pos, const glm::vec3& normal)
{
    glm::vec3 an = glm::abs(normal);
    if (an.x >= an.y && an.x >= an.z) return glm::vec2(pos.z, pos.y);
    if (an.y >= an.x && an.y >= an.z) return glm::vec2(pos.x, pos.z);
    return glm::vec2(pos.x, pos.y);
}

void AppendTriangle(std::vector<float>& outVertices,
                    std::vector<unsigned int>& outIndices,
                    const glm::vec3& v0,
                    const glm::vec3& v1,
                    const glm::vec3& v2,
                    const glm::vec3& storedNormal)
{
    glm::vec3 n = storedNormal;
    if (glm::length(n) < 1e-5f) {
        glm::vec3 calc = glm::cross(v1 - v0, v2 - v0);
        float len = glm::length(calc);
        n = (len > 1e-8f) ? (calc / len) : glm::vec3(0.0f, 1.0f, 0.0f);
    } else {
        n = glm::normalize(n);
    }

    unsigned int base = static_cast<unsigned int>(outVertices.size() / 8);
    const glm::vec3 pts[3] = { v0, v1, v2 };

    for (int i = 0; i < 3; ++i) {
        glm::vec2 uv = ComputeBoxUV(pts[i], n);
        outVertices.push_back(pts[i].x);
        outVertices.push_back(pts[i].y);
        outVertices.push_back(pts[i].z);
        outVertices.push_back(uv.x);
        outVertices.push_back(uv.y);
        outVertices.push_back(n.x);
        outVertices.push_back(n.y);
        outVertices.push_back(n.z);
        outIndices.push_back(base + i);
    }
}

void ComputeBounds(const std::vector<float>& vertices, glm::vec3& outMin, glm::vec3& outMax)
{
    const size_t vertCount = vertices.size() / 8;
    if (vertCount == 0) {
        outMin = outMax = glm::vec3(0.0f);
        return;
    }

    outMin = glm::vec3(1e30f);
    outMax = glm::vec3(-1e30f);

    for (size_t i = 0; i < vertCount; ++i) {
        glm::vec3 p(vertices[i * 8 + 0], vertices[i * 8 + 1], vertices[i * 8 + 2]);
        outMin = glm::min(outMin, p);
        outMax = glm::max(outMax, p);
    }
}

} // namespace

bool ModelLoader::IsSupportedExtension(const std::string& path)
{
    std::string ext = ToLowerExt(path);
    return ext == ".obj" || ext == ".stl" || ext == ".gltf" || ext == ".glb";
}

std::string ModelLoader::FormatToString(ModelFormat fmt)
{
    switch (fmt) {
        case ModelFormat::OBJ:        return "OBJ";
        case ModelFormat::STL_ASCII:  return "STL (ASCII)";
        case ModelFormat::STL_Binary: return "STL (Binary)";
        case ModelFormat::GLTF:       return "glTF";
        case ModelFormat::GLB:        return "GLB";
        default:                      return "UNKNOWN";
    }
}

void ModelLoader::ApplyTransformAndBounds(LoadedModelData& model, const ModelImportOptions& options)
{
    const size_t vertCount = model.vertices.size() / 8;
    if (vertCount == 0) return;

    // 1. Optional Z-Up -> Y-Up rotation (-90 deg around X) common for SolidWorks / CAD exports
    if (options.convertZUpToYUp) {
        for (size_t i = 0; i < vertCount; ++i) {
            float& y  = model.vertices[i * 8 + 1];
            float& z  = model.vertices[i * 8 + 2];
            float& ny = model.vertices[i * 8 + 6];
            float& nz = model.vertices[i * 8 + 7];

            float oldY = y, oldZ = z;
            y = oldZ;
            z = -oldY;

            float oldNY = ny, oldNZ = nz;
            ny = oldNZ;
            nz = -oldNY;
        }
    }

    // 2. Capture raw bounds (after optional axis swap)
    ComputeBounds(model.vertices, model.metadata.rawMin, model.metadata.rawMax);

    glm::vec3 rawSize   = model.metadata.rawMax - model.metadata.rawMin;
    float     maxExtent = std::max({ rawSize.x, rawSize.y, rawSize.z });
    float     scale     = 1.0f;

    if (options.normalizeScale && maxExtent > 1e-5f) {
        scale = options.targetSize / maxExtent;
    }

    glm::vec3 shift(0.0f);
    if (options.centerOnGround) {
        glm::vec3 center = (model.metadata.rawMin + model.metadata.rawMax) * 0.5f;
        shift = glm::vec3(-center.x, -model.metadata.rawMin.y, -center.z);
    }

    // 3. Bake pivot shift and normalization into vertex buffer
    if (options.centerOnGround || (options.normalizeScale && maxExtent > 1e-5f)) {
        for (size_t i = 0; i < vertCount; ++i) {
            float& x = model.vertices[i * 8 + 0];
            float& y = model.vertices[i * 8 + 1];
            float& z = model.vertices[i * 8 + 2];
            x = (x + shift.x) * scale;
            y = (y + shift.y) * scale;
            z = (z + shift.z) * scale;
        }
    }

    ComputeBounds(model.vertices, model.metadata.minBound, model.metadata.maxBound);
    model.metadata.vertexCount   = vertCount;
    model.metadata.triangleCount = model.indices.size() / 3;
}

bool ModelLoader::LoadSTLBinary(const std::vector<unsigned char>& bytes, LoadedModelData& outModel)
{
    if (bytes.size() < 84) return false;

    uint32_t triCount = 0;
    std::memcpy(&triCount, bytes.data() + 80, sizeof(uint32_t));

    const size_t expectedSize = 84 + static_cast<size_t>(triCount) * 50;
    if (triCount == 0 || bytes.size() < expectedSize) return false;

    outModel.vertices.reserve(static_cast<size_t>(triCount) * 3 * 8);
    outModel.indices.reserve(static_cast<size_t>(triCount) * 3);

    size_t offset = 84;
    for (uint32_t i = 0; i < triCount; ++i) {
        float data[12];
        std::memcpy(data, bytes.data() + offset, 12 * sizeof(float));
        offset += 50; // 48 bytes floats + 2 bytes attribute byte count

        glm::vec3 n(data[0], data[1], data[2]);
        glm::vec3 v0(data[3], data[4], data[5]);
        glm::vec3 v1(data[6], data[7], data[8]);
        glm::vec3 v2(data[9], data[10], data[11]);

        AppendTriangle(outModel.vertices, outModel.indices, v0, v1, v2, n);
    }

    outModel.metadata.format      = ModelFormat::STL_Binary;
    outModel.metadata.formatLabel = FormatToString(ModelFormat::STL_Binary);
    return !outModel.indices.empty();
}

bool ModelLoader::LoadSTLASCII(const std::string& path, LoadedModelData& outModel)
{
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::string line;
    glm::vec3 currentNormal(0.0f);
    glm::vec3 verts[3];
    int vIdx = 0;

    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string tok;
        if (!(ss >> tok)) continue;

        if (tok == "facet") {
            std::string nWord;
            ss >> nWord >> currentNormal.x >> currentNormal.y >> currentNormal.z;
            vIdx = 0;
        } else if (tok == "vertex") {
            if (vIdx < 3) {
                ss >> verts[vIdx].x >> verts[vIdx].y >> verts[vIdx].z;
                ++vIdx;
            }
        } else if (tok == "endfacet") {
            if (vIdx == 3) {
                AppendTriangle(outModel.vertices, outModel.indices,
                               verts[0], verts[1], verts[2], currentNormal);
            }
            vIdx = 0;
        }
    }

    outModel.metadata.format      = ModelFormat::STL_ASCII;
    outModel.metadata.formatLabel = FormatToString(ModelFormat::STL_ASCII);
    return !outModel.indices.empty();
}

bool ModelLoader::LoadSTL(const std::string& path, LoadedModelData& outModel)
{
    std::ifstream binFile(path, std::ios::binary | std::ios::ate);
    if (!binFile.is_open()) {
        std::cerr << "[ModelLoader] Cannot open STL: " << path << "\n";
        return false;
    }

    std::streamsize fileSize = binFile.tellg();
    if (fileSize <= 0) return false;

    binFile.seekg(0, std::ios::beg);
    std::vector<unsigned char> bytes(static_cast<size_t>(fileSize));
    if (!binFile.read(reinterpret_cast<char*>(bytes.data()), fileSize))
        return false;
    binFile.close();

    // Check binary STL signature robustly by verifying exact byte length
    if (bytes.size() >= 84) {
        uint32_t triCount = 0;
        std::memcpy(&triCount, bytes.data() + 80, sizeof(uint32_t));
        const size_t expectedSize = 84 + static_cast<size_t>(triCount) * 50;
        if (triCount > 0 && expectedSize == bytes.size()) {
            return LoadSTLBinary(bytes, outModel);
        }
    }

    // Otherwise parse as ASCII STL
    return LoadSTLASCII(path, outModel);
}

bool ModelLoader::LoadGLTF(const std::string& path, LoadedModelData& outModel)
{
    cgltf_options options{};
    cgltf_data* data = nullptr;

    cgltf_result res = cgltf_parse_file(&options, path.c_str(), &data);
    if (res != cgltf_result_success || !data) {
        std::cerr << "[ModelLoader] cgltf failed to parse: " << path << "\n";
        return false;
    }

    res = cgltf_load_buffers(&options, data, path.c_str());
    if (res != cgltf_result_success) {
        std::cerr << "[ModelLoader] cgltf failed to load buffers: " << path << "\n";
        cgltf_free(data);
        return false;
    }

    std::string ext = ToLowerExt(path);
    outModel.metadata.format      = (ext == ".glb") ? ModelFormat::GLB : ModelFormat::GLTF;
    outModel.metadata.formatLabel = FormatToString(outModel.metadata.format);

    bool capturedMaterial = false;
    std::filesystem::path baseDir = UTF8ToPath(path).parent_path();

    auto processPrimitive = [&](const cgltf_primitive& prim, const glm::mat4& worldMat) {
        if (prim.type != cgltf_primitive_type_triangles) return;

        const cgltf_accessor* posAcc = nullptr;
        const cgltf_accessor* nrmAcc = nullptr;
        const cgltf_accessor* uvAcc  = nullptr;

        for (cgltf_size a = 0; a < prim.attributes_count; ++a) {
            const auto& attr = prim.attributes[a];
            if (attr.type == cgltf_attribute_type_position) posAcc = attr.data;
            else if (attr.type == cgltf_attribute_type_normal) nrmAcc = attr.data;
            else if (attr.type == cgltf_attribute_type_texcoord && attr.index == 0) uvAcc = attr.data;
        }
        if (!posAcc || posAcc->count == 0) return;

        // Capture first material's base color / texture
        if (!capturedMaterial && prim.material) {
            const cgltf_material* mat = prim.material;
            if (mat->has_pbr_metallic_roughness) {
                const auto& pbr = mat->pbr_metallic_roughness;
                outModel.metadata.hasMaterial  = true;
                outModel.metadata.diffuseColor = glm::vec3(
                    pbr.base_color_factor[0],
                    pbr.base_color_factor[1],
                    pbr.base_color_factor[2]
                );
                float roughness = pbr.roughness_factor;
                float metallic  = pbr.metallic_factor;
                outModel.metadata.shininess   = glm::clamp((1.0f - roughness) * 120.0f + 8.0f, 8.0f, 128.0f);
                outModel.metadata.specularStr = glm::clamp(0.25f + metallic * 0.75f, 0.0f, 1.5f);

                if (pbr.base_color_texture.texture && pbr.base_color_texture.texture->image) {
                    const cgltf_image* img = pbr.base_color_texture.texture->image;
                    if (img->uri && std::strncmp(img->uri, "data:", 5) != 0) {
                        std::filesystem::path texPath = baseDir / UTF8ToPath(img->uri);
                        std::error_code ec;
                        if (std::filesystem::exists(texPath, ec) && !ec) {
                            outModel.metadata.diffuseTexPath = PathToUTF8(texPath.lexically_normal());
                        }
                    } else if (img->buffer_view && img->buffer_view->buffer && img->buffer_view->buffer->data) {
                        const unsigned char* ptr =
                            static_cast<const unsigned char*>(img->buffer_view->buffer->data) +
                            img->buffer_view->offset;
                        outModel.metadata.embeddedTexData.assign(ptr, ptr + img->buffer_view->size);
                    }
                }
                capturedMaterial = true;
            }
        }

        glm::mat3 normalMat = glm::mat3(glm::transpose(glm::inverse(worldMat)));
        unsigned int baseVertex = static_cast<unsigned int>(outModel.vertices.size() / 8);

        for (cgltf_size v = 0; v < posAcc->count; ++v) {
            float p[3] = { 0, 0, 0 };
            cgltf_accessor_read_float(posAcc, v, p, 3);
            glm::vec3 worldPos = glm::vec3(worldMat * glm::vec4(p[0], p[1], p[2], 1.0f));

            glm::vec3 worldN(0.0f, 1.0f, 0.0f);
            if (nrmAcc) {
                float n[3] = { 0, 1, 0 };
                cgltf_accessor_read_float(nrmAcc, v, n, 3);
                glm::vec3 tn = normalMat * glm::vec3(n[0], n[1], n[2]);
                float len = glm::length(tn);
                worldN = (len > 1e-6f) ? (tn / len) : glm::vec3(0.0f, 1.0f, 0.0f);
            }

            glm::vec2 uv(0.0f);
            if (uvAcc) {
                float t[2] = { 0, 0 };
                cgltf_accessor_read_float(uvAcc, v, t, 2);
                uv = glm::vec2(t[0], t[1]);
            }

            outModel.vertices.push_back(worldPos.x);
            outModel.vertices.push_back(worldPos.y);
            outModel.vertices.push_back(worldPos.z);
            outModel.vertices.push_back(uv.x);
            outModel.vertices.push_back(uv.y);
            outModel.vertices.push_back(worldN.x);
            outModel.vertices.push_back(worldN.y);
            outModel.vertices.push_back(worldN.z);
        }

        const size_t idxStart = outModel.indices.size();
        if (prim.indices) {
            for (cgltf_size i = 0; i < prim.indices->count; ++i) {
                outModel.indices.push_back(baseVertex + static_cast<unsigned int>(cgltf_accessor_read_index(prim.indices, i)));
            }
        } else {
            for (cgltf_size i = 0; i < posAcc->count; ++i) {
                outModel.indices.push_back(baseVertex + static_cast<unsigned int>(i));
            }
        }

        // Compute flat/smooth normals if primitive lacked them
        if (!nrmAcc) {
            for (size_t i = idxStart; i + 2 < outModel.indices.size(); i += 3) {
                unsigned int i0 = outModel.indices[i + 0];
                unsigned int i1 = outModel.indices[i + 1];
                unsigned int i2 = outModel.indices[i + 2];
                glm::vec3 p0(outModel.vertices[i0 * 8 + 0], outModel.vertices[i0 * 8 + 1], outModel.vertices[i0 * 8 + 2]);
                glm::vec3 p1(outModel.vertices[i1 * 8 + 0], outModel.vertices[i1 * 8 + 1], outModel.vertices[i1 * 8 + 2]);
                glm::vec3 p2(outModel.vertices[i2 * 8 + 0], outModel.vertices[i2 * 8 + 1], outModel.vertices[i2 * 8 + 2]);
                glm::vec3 faceN = glm::cross(p1 - p0, p2 - p0);
                float len = glm::length(faceN);
                glm::vec3 n = (len > 1e-8f) ? (faceN / len) : glm::vec3(0.0f, 1.0f, 0.0f);
                for (unsigned int idx : { i0, i1, i2 }) {
                    outModel.vertices[idx * 8 + 5] = n.x;
                    outModel.vertices[idx * 8 + 6] = n.y;
                    outModel.vertices[idx * 8 + 7] = n.z;
                }
            }
        }
    };

    // Traverse scene nodes so Blender's object transforms are preserved accurately
    bool processedAnyNode = false;
    if (data->nodes_count > 0) {
        for (cgltf_size n = 0; n < data->nodes_count; ++n) {
            const cgltf_node* node = &data->nodes[n];
            if (!node->mesh) continue;
            float matArr[16];
            cgltf_node_transform_world(node, matArr);
            glm::mat4 worldMat = glm::make_mat4(matArr);
            for (cgltf_size p = 0; p < node->mesh->primitives_count; ++p) {
                processPrimitive(node->mesh->primitives[p], worldMat);
                processedAnyNode = true;
            }
        }
    }

    // Fallback for unreferenced meshes
    if (!processedAnyNode) {
        for (cgltf_size m = 0; m < data->meshes_count; ++m) {
            for (cgltf_size p = 0; p < data->meshes[m].primitives_count; ++p) {
                processPrimitive(data->meshes[m].primitives[p], glm::mat4(1.0f));
            }
        }
    }

    cgltf_free(data);
    return !outModel.vertices.empty() && !outModel.indices.empty();
}

bool ModelLoader::Load(const std::string& path,
                       LoadedModelData& outModel,
                       const ModelImportOptions& options)
{
    outModel = LoadedModelData{};
    outModel.metadata.sourcePath = path;

    std::string ext = ToLowerExt(path);
    bool ok = false;

    if (ext == ".obj") {
        ObjMaterialInfo mtl;
        ok = LoadOBJ(path, outModel.vertices, outModel.indices, &mtl);
        if (ok) {
            outModel.metadata.format      = ModelFormat::OBJ;
            outModel.metadata.formatLabel = FormatToString(ModelFormat::OBJ);
            if (mtl.hasMaterial) {
                outModel.metadata.hasMaterial    = true;
                outModel.metadata.diffuseColor   = mtl.diffuseColor;
                outModel.metadata.specularStr    = mtl.specularStr;
                outModel.metadata.shininess      = mtl.shininess;
                outModel.metadata.diffuseTexPath = mtl.diffuseTexPath;
            }
        }
    } else if (ext == ".stl") {
        ok = LoadSTL(path, outModel);
    } else if (ext == ".gltf" || ext == ".glb") {
        ok = LoadGLTF(path, outModel);
    } else {
        std::cerr << "[ModelLoader] Unsupported model format: " << path << "\n";
        return false;
    }

    if (!ok) {
        std::cerr << "[ModelLoader] Failed to load model: " << path << "\n";
        return false;
    }

    ApplyTransformAndBounds(outModel, options);
    return true;
}
