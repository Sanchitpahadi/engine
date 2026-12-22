#pragma once

#include <cstddef>

class VertexBuffer
{
private:
    unsigned int m_Renderer = 0;

public:
    VertexBuffer();
    ~VertexBuffer();

    void Init(size_t size, const void* data);
    void Bind() const;
    void unBind() const;
};
