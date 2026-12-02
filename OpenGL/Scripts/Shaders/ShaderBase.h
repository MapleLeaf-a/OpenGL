#pragma once

#include <string>
#include <unordered_map>

#include "glm/glm.hpp"

class ShaderBase
{
private:
	mutable std::unordered_map<std::string, int> m_UniformlocationCache;
	//声明为mutable,声明“这个成员不算对象的逻辑状态，可以修改”,于是这个成员经过mutable标记以后就可以在const函数中更改了
protected:
    //着色器程序对象的ID
    unsigned int m_ProgramID;
public:
	ShaderBase();
	virtual ~ShaderBase();

	void Bind() const;

	void SetUniform1i(const std::string& name, int value);
	void SetUniform1f(const std::string& name, float value);
	void SetUniform4f(const std::string& name, float v0, float v1, float v2, float v3);
	void SetUniform3f(const std::string& name, const glm::vec3& vec);
	void SetUniformMat4f(const std::string& name, const glm::mat4& matrix);

	//从文件路径解析Shader，返回文件中的所有内容
	std::string ParseShader(const std::string& filePath);
	/// @brief 编译着色器
	/// @param type Shader类型,如GL_VERTEX_SHADER
	/// @param source 
	/// @return 返回着色器对象id
	unsigned int CompileShader(unsigned int type, const std::string& source);

private:
	int GetUniformLocation(const std::string& name) const;
};

