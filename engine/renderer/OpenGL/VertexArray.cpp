#include "VertexArray.h"
#include "Glad/glad.h"
#include <GLFW/glfw3.h>

VertexArray::VertexArray()
{
    if (glfwGetCurrentContext() != nullptr) {
        glGenVertexArrays(1, &m_RendererID);
    }
}

VertexArray::~VertexArray()
{
    if (m_RendererID != 0 && glfwGetCurrentContext() != nullptr)
        glDeleteVertexArrays(1, &m_RendererID);
}

void VertexArray::AddBuffer(const VertexBuffer& vb, const VertexBufferLayout& layout)
{
    Bind();
    vb.Bind();
    const auto& elements = layout.GetElementLayout();
    unsigned int offset = 0;

    for (unsigned int i = 0; i < elements.size(); i++) {
        const auto& element = elements[i];
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, element.count, element.type, element.normalized,
                              layout.GetStride(), (const void*)(uintptr_t)offset);
        offset += element.count * ElementLayout::getSizeOfType(element.type);
    }
}

void VertexArray::Bind() const
{
    if (m_RendererID == 0 && glfwGetCurrentContext() != nullptr) {
        glGenVertexArrays(1, const_cast<unsigned int*>(&m_RendererID));
    }
    if (m_RendererID != 0)
        glBindVertexArray(m_RendererID);
}

void VertexArray::Unbind() const
{
    glBindVertexArray(0);
}
