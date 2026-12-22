#include "Texture.h"
#include <Glad/glad.h>
#include <GLFW/glfw3.h>
#include "stb_image.h"
#include <iostream>

void Texture::UploadImage(unsigned char* data)
{
    if (!data) return;

    GLenum format = GL_RGB;
    if (nrChannels == 1)      format = GL_RED;
    else if (nrChannels == 3) format = GL_RGB;
    else if (nrChannels == 4) format = GL_RGBA;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture::Texture(const char* path, bool flipY)
{
    stbi_set_flip_vertically_on_load(flipY ? 1 : 0);
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data) {
        UploadImage(data);
        stbi_image_free(data);
    } else {
        std::cout << "Failed to load texture: " << path << std::endl;
    }
}

Texture::Texture(const unsigned char* memoryData, size_t byteSize, bool flipY)
{
    if (!memoryData || byteSize == 0) return;

    stbi_set_flip_vertically_on_load(flipY ? 1 : 0);
    unsigned char* data = stbi_load_from_memory(
        memoryData,
        static_cast<int>(byteSize),
        &width, &height, &nrChannels, 0
    );
    if (data) {
        UploadImage(data);
        stbi_image_free(data);
    } else {
        std::cout << "Failed to decode embedded texture from memory" << std::endl;
    }
}

Texture::~Texture()
{
    if (texture != 0 && glfwGetCurrentContext() != nullptr)
        glDeleteTextures(1, &texture);
}

void Texture::Bind(unsigned int slot) const
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void Texture::Unbind() const
{
    glBindTexture(GL_TEXTURE_2D, 0);
}
