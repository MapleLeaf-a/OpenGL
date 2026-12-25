/// @file VertexArray.cpp
/// @brief VertexArray 的实现。

#include "VertexArray.h"
#include "VertexBufferLayout.h"
#include "Renderer.h"

/// @brief 创建一个 VAO。
VertexArray::VertexArray()
{
	GLCall(glGenVertexArrays(1, &m_RendererID));
}

/// @brief 销毁 VAO。
VertexArray::~VertexArray()
{
	GLCall(glDeleteVertexArrays(1, &m_RendererID));
}

/// @brief 绑定顶点缓冲并逐属性调用 glVertexAttribPointer 记录到 VAO。
void VertexArray::AddBuffer(const VertexBuffer& vb, const VertexBufferLayout& layout)
{
	Bind();
	vb.Bind();
	const std::vector<VertexBufferElement>& elements = layout.GetElements();
	unsigned int offset = 0;
	for (unsigned int i = 0; i < elements.size(); i++)
	{
		const auto& element = elements[i];

		GLCall(glEnableVertexAttribArray(i)); /* 启用指定索引i的常规顶点属性 */
		GLCall(glVertexAttribPointer(i, element.count, element.type, element.normalized, layout.GetStride(), reinterpret_cast<const void*>(offset) ));
		offset += element.count * VertexBufferElement::GetSizeofType(element.type);
	}
} 

/// @brief 绑定本 VAO。
void VertexArray::Bind() const
{
	GLCall(glBindVertexArray(m_RendererID));
}

/// @brief 解绑当前 VAO。
void VertexArray::Unbind() const
{
	GLCall(glBindVertexArray(0));
}
