/// @file VertexBufferLayout.h
/// @brief 顶点布局描述：把 C++ 侧的类型/数量转成 glVertexAttribPointer 所需的参数。

#pragma once

#include <vector>
#include <type_traits>
#include "Renderer.h"

/// @brief 单个顶点属性的描述，对应 glVertexAttribPointer 的参数。
struct VertexBufferElement
{
	unsigned int type;         ///< 每个分量的数据类型（GL_FLOAT / GL_UNSIGNED_INT / GL_UNSIGNED_BYTE）
	unsigned int count;        ///< 该属性的分量个数
	unsigned char normalized;  ///< 是否将数据归一化

	/// @brief 根据 GL 类型枚举返回字节数。
	/// @param type GL 类型枚举（如 GL_FLOAT）
	/// @return 单个分量占用的字节数
	static unsigned int GetSizeofType(unsigned int type)  //注意不能直接sizeof(GL_FLOAT)是因为GL_FLOAT 等是 OpenGL 枚举常量，不是 C++ 类型
	{
		switch (type)
		{
		case GL_FLOAT: return 4;
		case GL_UNSIGNED_INT: return 4;
		case GL_UNSIGNED_BYTE: return 1;
		}
		ASSERT(false);
		return 0;
	}
};

/// @brief 顶点缓冲布局：描述“一个顶点由哪些属性组成、各属性什么类型/多少个”。
class VertexBufferLayout
{
private:
	std::vector<VertexBufferElement> m_Elements;  ///< 各属性描述列表
	unsigned int m_Stride;                        ///< 步长（相邻顶点的字节间隔）
public:
	/// @brief 构造空布局，步长为 0。
	VertexBufferLayout() : m_Stride(0) {}

	// 用 if constexpr 分派到具体类型。
	// 类内显式全特化（template<> void Push<float>）是 MSVC 扩展，
	// 标准 C++ 要求全特化必须在命名空间作用域，GCC/Clang 下会报错，
	// 所以这里改成单一模板 + if constexpr，多平台通用。
	//if constexpr 是 C++17 新特性，编译器在编译期就能判断条件是否成立，若不成立则不会实例化 if 语句块内的代码。
	template<typename T>
	void Push(unsigned int count)
	{
		//static_assert(false); //编译期间检查条件
	}

	//全特化模板（Explicit / Full Specialization），是指为模板的某一组特定类型，提供一个完全独立的实现版本
	template<typename T>
		requires std::is_same_v<T, float>
	void Push(unsigned int count)
	{
		m_Elements.push_back({ GL_FLOAT, count, GL_FALSE });
		m_Stride += VertexBufferElement::GetSizeofType(GL_FLOAT) * count;
	}

	template<typename T>
		requires std::is_same_v<T, unsigned int>
	void Push(unsigned int count)
	{
		m_Elements.push_back({ GL_UNSIGNED_INT, count, GL_FALSE });
		m_Stride += VertexBufferElement::GetSizeofType(GL_UNSIGNED_INT) * count;
	}

	template<typename T>
		requires std::is_same_v<T, unsigned char>
	void Push(unsigned int count)
	{
		m_Elements.push_back({ GL_UNSIGNED_BYTE, count, GL_TRUE });
		m_Stride += VertexBufferElement::GetSizeofType(GL_UNSIGNED_BYTE) * count;
	}

	/*
		为什么是 += 而不是 =？
		因为一个顶点布局可能包含多个属性，每个属性都要累加到总步长中。
		cpp
		VertexBufferLayout layout;
		layout.Push<float>(2);  //位置：2 个 float  → stride += 8
		layout.Push<float>(3);  //颜色：3 个 float  → stride += 12
		layout.Push<float>(2);  //纹理坐标：2 个 float → stride += 8
		最终 m_Stride = 8 + 12 + 8 = 28 字节
	*/



	//返回的是常量引用（不能修改返回的对象）(const ... &)
	inline const std::vector<VertexBufferElement>& GetElements() const { return m_Elements; }
	
	inline unsigned int GetStride() const { return m_Stride; }
};