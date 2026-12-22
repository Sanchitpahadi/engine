#pragma once

#include <vector>
#include <iostream>
#include <Glad/glad.h>

#include "VertexArray.h"
#include "VertexBuffer.h"
#include "VertexBufferLayout.h"

class Mesh
{
private:
    unsigned int       ebo        = 0;
    unsigned int       indexCount = 0;
    VertexArray        vao;
    VertexBuffer       vbo;
    VertexBufferLayout layout;

public:
    Mesh();
    ~Mesh();

    void Initc(const std::vector<float>& vertices,
               const std::vector<unsigned int>& indices);
    void Inito(const std::vector<float>& vertices,
               const std::vector<unsigned int>& indices);

    void Bind() const;
    void Unbind() const;

    unsigned int GetIndexCount() const { return indexCount; }

    void Draw() const
    {
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    }
};
