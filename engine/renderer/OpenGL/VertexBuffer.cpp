#include "VertexBuffer.h"
#include "Glad/glad.h"
#include <GLFW/glfw3.h>

VertexBuffer::VertexBuffer() = default;

VertexBuffer::~VertexBuffer()
{
    if (m_Renderer != 0 && glfwGetCurrentContext() != nullptr)
        glDeleteBuffers(1, &m_Renderer);
}

void VertexBuffer::Init(size_t size, const void* data)
{
    if (m_Renderer != 0)
        glDeleteBuffers(1, &m_Renderer);
    glGenBuffers(1, &m_Renderer);
    glBindBuffer(GL_ARRAY_BUFFER, m_Renderer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(size), data, GL_STATIC_DRAW);
}

void VertexBuffer::Bind() const
{
    glBindBuffer(GL_ARRAY_BUFFER, m_Renderer);
}

void VertexBuffer::unBind() const
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
