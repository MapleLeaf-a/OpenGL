/// @file VertexBuffer.cpp
/// @brief VertexBuffer 的实现。

#include "VertexBuffer.h"

#include "Renderer.h"

/// @brief 创建 VBO：glGenBuffers → glBindBuffer → glBufferData 上传数据。
VertexBuffer::VertexBuffer(const void* data, unsigned int size)
{
	GLCall(glGenBuffers(1, &m_RendererID));
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_RendererID)); //绑定缓冲区(意味着要使用他),第一个参数说明这是一个数组,第二个传入id
	GLCall(glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW));
}

/// @brief 销毁 VBO，释放显存。
VertexBuffer::~VertexBuffer()
{
	GLCall(glDeleteBuffers(1, &m_RendererID));
}

/// @brief 绑定本 VBO。
void VertexBuffer::Bind() const
{
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_RendererID));
}

/// @brief 解绑当前 VBO。
void VertexBuffer::Unbind() const
{
	GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0)); //0意为解绑
}
