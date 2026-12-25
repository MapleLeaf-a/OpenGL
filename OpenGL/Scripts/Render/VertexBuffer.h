/// @file VertexBuffer.h
/// @brief 顶点缓冲对象（VBO）的封装。

#pragma once

/// @brief 封装 OpenGL 的 VBO（GL_ARRAY_BUFFER），负责向 GPU 上传顶点数据。
class VertexBuffer
{
private:
	unsigned int m_RendererID;   ///< OpenGL 缓冲对象句柄
public:
	/// @brief 创建 VBO 并上传顶点数据
	/// @param data 顶点数据首地址（可为 nullptr，仅分配显存）
	/// @param size 数据总字节数
	VertexBuffer(const void* data, unsigned int size);
	/// @brief 销毁 VBO
	~VertexBuffer();

	/// @brief 绑定本 VBO 到 GL_ARRAY_BUFFER 目标
	void Bind() const; //const成员函数:不会修改成员变量(可以读取)
	/// @brief 解绑（绑定到 0）
	void Unbind() const;
};

