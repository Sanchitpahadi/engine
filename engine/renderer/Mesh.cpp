#include "Mesh.h"
#include <GLFW/glfw3.h>

Mesh::Mesh() = default;

Mesh::~Mesh()
{
    if (ebo != 0 && glfwGetCurrentContext() != nullptr)
        glDeleteBuffers(1, &ebo);
}

void Mesh::Initc(const std::vector<float>& vertices,
                 const std::vector<unsigned int>& indices)
{
    if (vertices.empty() || indices.empty()) {
        indexCount = 0;
        return;
    }

    indexCount = static_cast<unsigned int>(indices.size());

    vao.Bind();
    vbo.Init(vertices.size() * sizeof(float), vertices.data());

    if (ebo != 0)
        glDeleteBuffers(1, &ebo);
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(),
                 GL_STATIC_DRAW);

    layout.Clear();
    layout.push<float>(3); // position
    layout.push<float>(2); // uv
    layout.push<float>(3); // normal

    vao.AddBuffer(vbo, layout);
    Unbind();
}

void Mesh::Inito(const std::vector<float>& vertices,
                 const std::vector<unsigned int>& indices)
{
    Initc(vertices, indices);
}

void Mesh::Bind() const
{
    vao.Bind();
}

void Mesh::Unbind() const
{
    vao.Unbind();
}
