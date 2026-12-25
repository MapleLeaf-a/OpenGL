/// @file ShaderBase.h
/// @brief 着色器程序的公共基类（编译 / 链接 / Uniform）。

#pragma once

#include <string>
#include <unordered_map>

#include "glm/glm.hpp"

/// @brief 着色器程序基类：封装编译、链接、绑定与 uniform 设置。
/// @note 由 Shader（图形程序 VS+FS）与 ComputeShader（计算程序 CS）共同派生。
class ShaderBase
{
private:
	/// uniform 名字 → location 的缓存（避免每帧重复 glGetUniformLocation）
	mutable std::unordered_map<std::string, int> m_UniformlocationCache;
	//声明为mutable,声明“这个成员不算对象的逻辑状态，可以修改”,于是这个成员经过mutable标记以后就可以在const函数中更改了
protected:
    /// OpenGL 着色器程序对象 ID
    unsigned int m_ProgramID;
public:
	/// @brief 构造：程序 ID 初始为 0
	ShaderBase();
	/// @brief 析构：删除 program
	virtual ~ShaderBase();

	/// @brief 绑定此着色器程序（glUseProgram）
	void Bind() const;

	/// @brief 设置 int uniform变量
	/// @param name uniform 名
	/// @param value 整数值
	void SetUniform1i(const std::string& name, int value);
	/// @brief 设置 float uniform变量
	/// @param name uniform 名
	/// @param value 浮点值
	void SetUniform1f(const std::string& name, float value);
	/// @brief 设置 vec4 uniform变量
	void SetUniform4f(const std::string& name, float v0, float v1, float v2, float v3);
	/// @brief 设置 vec3 uniform变量
	void SetUniform3f(const std::string& name, const glm::vec3& vec);
	/// @brief 设置 mat4 uniform变量（列主序，不转置）
	void SetUniformMat4f(const std::string& name, const glm::mat4& matrix);

	/// @brief 从文件读取整个着色器源码
	/// @param filePath 着色器文件路径
	/// @return 文件内容
	std::string ParseShader(const std::string& filePath);
	/// @brief 编译着色器
	/// @param type Shader类型,如GL_VERTEX_SHADER / GL_FRAGMENT_SHADER / GL_COMPUTE_SHADER
	/// @param source 源码字符串
	/// @return 返回着色器对象id（失败返回 0）
	unsigned int CompileShader(unsigned int type, const std::string& source);

private:
	/// @brief 获取 uniform 位置（带缓存）
	int GetUniformLocation(const std::string& name) const;
};

