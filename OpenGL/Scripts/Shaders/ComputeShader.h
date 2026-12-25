/// @file ComputeShader.h
/// @brief 计算着色器程序

#pragma once

#include <string>

#include "ShaderBase.h"

/// @brief 计算着色器程序：加载 .comp 着色器并链接，可 Dispatch 工作组。
class ComputeShader : public ShaderBase
{
public:
	/// @brief 从 .comp 文件加载并链接计算着色器
	/// @param compFilePath 计算着色器文件路径
	ComputeShader(const std::string& compFilePath);
	/// @brief 析构（program 由 ShaderBase 统一释放）
	~ComputeShader();

	/// @brief 派发 compute workgroup
	/// @param groupsX X 方向工作组数
	/// @param groupsY Y 方向工作组数
	/// @param groupsZ Z 方向工作组数（2D 处理时通常为 1）
	void Dispatch(unsigned int groupsX, unsigned int groupsY, unsigned int groupsZ) const;
};

