#include "ObjLoader.h"
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <filesystem>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace {

struct Key {
    int v, vt, vn;
    bool operator==(const Key& o) const { return v == o.v && vt == o.vt && vn == o.vn; }
};
struct KeyHash {
    size_t operator()(const Key& k) const {
        return std::hash<long long>()(((long long)k.v << 40) ^ ((long long)k.vt << 20) ^ (long long)(unsigned int)k.vn);
    }
};

int SafeParseInt(const std::string& s) {
    try {
        return std::stoi(s);
    } catch (...) {
        return 0;
    }
}

int FixIndex(int idx, size_t count) {
    if (idx > 0) return idx - 1;
    if (idx < 0) return (int)count + idx;
    return -1;
}

std::string PathToUTF8(const std::filesystem::path& path) {
    try {
        const auto utf8 = path.u8string();
        return std::string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
    } catch (...) {
        return "";
    }
}

std::filesystem::path UTF8ToPath(const std::string& text) {
    try {
        return std::filesystem::u8path(text);
    } catch (...) {
        return std::filesystem::path(text);
    }
}

std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

void ParseMTL(const std::filesystem::path& mtlPath,
              const std::string& preferredMaterial,
              ObjMaterialInfo& outMat)
{
    std::ifstream file(mtlPath);
    if (!file.is_open()) return;

    std::string line;
    std::string currentName;
    bool captured = false;

    auto accept = [&]() {
        return preferredMaterial.empty() || currentName == preferredMaterial;
    };

    while (std::getline(file, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;

        std::istringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "newmtl") {
            if (captured && !preferredMaterial.empty() && currentName == preferredMaterial)
                break;
            ss >> currentName;
            if (!outMat.hasMaterial && accept()) {
                outMat.hasMaterial = true;
                captured = true;
            }
        } else if (captured && accept()) {
            if (tag == "Kd") {
                glm::vec3 kd(0.85f);
                if (ss >> kd.x >> kd.y >> kd.z)
                    outMat.diffuseColor = glm::clamp(kd, 0.0f, 1.0f);
            } else if (tag == "Ks") {
                glm::vec3 ks(0.5f);
                if (ss >> ks.x >> ks.y >> ks.z)
                    outMat.specularStr = glm::clamp((ks.x + ks.y + ks.z) / 3.0f, 0.0f, 2.0f);
            } else if (tag == "Ns") {
                float ns = 32.0f;
                if (ss >> ns)
                    outMat.shininess = glm::clamp(ns, 1.0f, 256.0f);
            } else if (tag == "map_Kd") {
                std::string texRest;
                std::getline(ss, texRest);
                texRest = Trim(texRest);
                // Strip simple MTL flags like "-bm 1.0" by taking last token if it exists as a file
                if (!texRest.empty()) {
                    std::filesystem::path candidate = mtlPath.parent_path() / UTF8ToPath(texRest);
                    std::error_code ec;
                    if (std::filesystem::exists(candidate, ec) && !ec) {
                        outMat.diffuseTexPath = PathToUTF8(candidate.lexically_normal());
                    } else {
                        std::istringstream ts(texRest);
                        std::string tok, last;
                        while (ts >> tok) last = tok;
                        if (!last.empty()) {
                            candidate = mtlPath.parent_path() / UTF8ToPath(last);
                            ec.clear();
                            if (std::filesystem::exists(candidate, ec) && !ec)
                                outMat.diffuseTexPath = PathToUTF8(candidate.lexically_normal());
                        }
                    }
                }
            }
        }
    }
}

void GenerateSmoothNormals(std::vector<float>& vertices, const std::vector<unsigned int>& indices)
{
    const size_t vertCount = vertices.size() / 8;
    std::vector<glm::vec3> accum(vertCount, glm::vec3(0.0f));

    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        unsigned int i0 = indices[i];
        unsigned int i1 = indices[i + 1];
        unsigned int i2 = indices[i + 2];
        if (i0 >= vertCount || i1 >= vertCount || i2 >= vertCount) continue;

        glm::vec3 p0(vertices[i0 * 8 + 0], vertices[i0 * 8 + 1], vertices[i0 * 8 + 2]);
        glm::vec3 p1(vertices[i1 * 8 + 0], vertices[i1 * 8 + 1], vertices[i1 * 8 + 2]);
        glm::vec3 p2(vertices[i2 * 8 + 0], vertices[i2 * 8 + 1], vertices[i2 * 8 + 2]);

        glm::vec3 faceN = glm::cross(p1 - p0, p2 - p0);
        accum[i0] += faceN;
        accum[i1] += faceN;
        accum[i2] += faceN;
    }

    for (size_t v = 0; v < vertCount; ++v) {
        float len = glm::length(accum[v]);
        glm::vec3 n = (len > 1e-6f) ? (accum[v] / len) : glm::vec3(0.0f, 1.0f, 0.0f);
        vertices[v * 8 + 5] = n.x;
        vertices[v * 8 + 6] = n.y;
        vertices[v * 8 + 7] = n.z;
    }
}

} // namespace

bool LoadOBJ(const std::string& path,
             std::vector<float>& outVertices,
             std::vector<unsigned int>& outIndices,
             ObjMaterialInfo* outMaterial)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[ObjLoader] Cannot open: " << path << "\n";
        return false;
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    std::unordered_map<Key, unsigned int, KeyHash> uniqueVerts;
    outVertices.clear();
    outIndices.clear();

    bool anyMissingNormal = false;
    std::string mtlFileName;
    std::string firstUsemtl;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "v") {
            glm::vec3 p;
            ss >> p.x >> p.y >> p.z;
            positions.push_back(p);
        } else if (tag == "vt") {
            glm::vec2 uv;
            ss >> uv.x >> uv.y;
            uvs.push_back(uv);
        } else if (tag == "vn") {
            glm::vec3 n;
            ss >> n.x >> n.y >> n.z;
            normals.push_back(n);
        } else if (tag == "mtllib") {
            std::string rest;
            std::getline(ss, rest);
            if (mtlFileName.empty())
                mtlFileName = Trim(rest);
        } else if (tag == "usemtl") {
            if (firstUsemtl.empty())
                ss >> firstUsemtl;
        } else if (tag == "f") {
            std::vector<unsigned int> faceIndices;
            std::string vert;
            while (ss >> vert) {
                int vi = 0, ti = 0, ni = 0;
                size_t firstSlash = vert.find('/');
                if (firstSlash == std::string::npos) {
                    vi = SafeParseInt(vert);
                } else {
                    size_t secondSlash = vert.find('/', firstSlash + 1);
                    vi = SafeParseInt(vert.substr(0, firstSlash));
                    if (secondSlash == std::string::npos) {
                        std::string tStr = vert.substr(firstSlash + 1);
                        if (!tStr.empty()) ti = SafeParseInt(tStr);
                    } else {
                        std::string tStr = vert.substr(firstSlash + 1, secondSlash - firstSlash - 1);
                        std::string nStr = vert.substr(secondSlash + 1);
                        if (!tStr.empty()) ti = SafeParseInt(tStr);
                        if (!nStr.empty()) ni = SafeParseInt(nStr);
                    }
                }

                if (ni == 0) anyMissingNormal = true;

                Key key{ FixIndex(vi, positions.size()),
                         ti ? FixIndex(ti, uvs.size()) : -1,
                         ni ? FixIndex(ni, normals.size()) : -1 };

                auto it = uniqueVerts.find(key);
                if (it != uniqueVerts.end()) {
                    faceIndices.push_back(it->second);
                    continue;
                }

                glm::vec3 pos = (key.v  >= 0 && key.v  < (int)positions.size()) ? positions[key.v]  : glm::vec3(0.0f);
                glm::vec2 uv  = (key.vt >= 0 && key.vt < (int)uvs.size())       ? uvs[key.vt]        : glm::vec2(0.0f);
                glm::vec3 nrm = (key.vn >= 0 && key.vn < (int)normals.size())   ? normals[key.vn]    : glm::vec3(0.0f, 1.0f, 0.0f);

                unsigned int newIndex = (unsigned int)(outVertices.size() / 8);
                outVertices.push_back(pos.x); outVertices.push_back(pos.y); outVertices.push_back(pos.z);
                outVertices.push_back(uv.x);  outVertices.push_back(uv.y);
                outVertices.push_back(nrm.x); outVertices.push_back(nrm.y); outVertices.push_back(nrm.z);

                uniqueVerts[key] = newIndex;
                faceIndices.push_back(newIndex);
            }

            // Fan triangulation for n-gon faces
            for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                outIndices.push_back(faceIndices[0]);
                outIndices.push_back(faceIndices[i]);
                outIndices.push_back(faceIndices[i + 1]);
            }
        }
    }

    if (outVertices.empty() || outIndices.empty()) {
        std::cerr << "[ObjLoader] No geometry parsed from: " << path << "\n";
        return false;
    }

    // Automatically compute smooth normals if the OBJ did not supply `vn` data
    if (anyMissingNormal || normals.empty()) {
        GenerateSmoothNormals(outVertices, outIndices);
    }

    // Parse optional sidecar .mtl file
    if (outMaterial && !mtlFileName.empty()) {
        std::filesystem::path objPath = UTF8ToPath(path);
        std::filesystem::path mtlPath = objPath.parent_path() / UTF8ToPath(mtlFileName);
        std::error_code ec;
        if (std::filesystem::exists(mtlPath, ec) && !ec) {
            ParseMTL(mtlPath, firstUsemtl, *outMaterial);
        }
    }

    return true;
}
