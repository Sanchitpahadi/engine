#pragma once

#include <cstddef>

class Texture
{
private:
    unsigned int texture    = 0;
    int          width      = 0;
    int          height     = 0;
    int          nrChannels = 0;

    void UploadImage(unsigned char* data);

public:
    explicit Texture(const char* path, bool flipY = true);
    Texture(const unsigned char* memoryData, size_t byteSize, bool flipY = false);
    ~Texture();

    void Bind(unsigned int slot) const;
    void Unbind() const;

    unsigned int GetID() const { return texture; }
    bool         IsValid() const { return texture != 0; }
};
