/// @file IndexBuffer.h
/// @brief 索引缓冲（IBO / EBO）的封装。

#pragma once

/// @brief 封装索引缓冲对象（GL_ELEMENT_ARRAY_BUFFER）。
class IndexBuffer
{
private:
	unsigned int m_RendererID;   ///< OpenGL 缓冲对象句柄
	unsigned int m_Count;        ///< 索引元素个数
public:
	/// @brief 创建 IBO 并上传索引数据
	/// @param data 索引数组首地址
	/// @param count 索引个数
	IndexBuffer(const unsigned int* data, unsigned int count);
	/// @brief 销毁 IBO。
	~IndexBuffer();

	/// @brief 绑定本 IBO。
	void Bind() const;
	/// @brief 解绑当前 IBO。
	void Unbind() const;

	/// @brief 获取索引元素个数（即 glDrawElements 的 count）。
	inline unsigned int GetCount() const { return m_Count; };
};

