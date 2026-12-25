/// @file Shader.h
/// @brief 图形着色器程序（顶点 + 片元）。

#pragma once

#include <string>

#include "ShaderBase.h"

/// @brief 图形着色器程序：由一个顶点着色器和一个片元着色器链接而成。
class Shader : public ShaderBase
{
public:
	/// @brief 从文件加载并链接顶点 / 片元着色器
	/// @param vertFilePath 顶点着色器路径
	/// @param fragFilePath 片元着色器路径
	Shader(const std::string& vertFilePath, const std::string& fragFilePath);
	/// @brief 析构（program 由 ShaderBase 统一释放）
	~Shader();

	/// @brief 解绑当前程序（glUseProgram(0)）
	void Unbind() const;

private:
	/// @brief 创建并链接 program
	/// @param vertexShader 顶点着色器源码
	/// @param fragmentShader 片元着色器源码
	/// @return program id
	unsigned int CreateShader(const std::string& vertexShader, const std::string& fragmentShader);
};

