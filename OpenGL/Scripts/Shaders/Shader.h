#pragma once

#include <string>

#include "ShaderBase.h"

class Shader : public ShaderBase
{
public:
	Shader(const std::string& vertFilePath, const std::string& fragFilePath);
	~Shader();

	void Unbind() const;

private:
	//创建着色器程序对象
	unsigned int CreateShader(const std::string& vertexShader, const std::string& fragmentShader);
};

