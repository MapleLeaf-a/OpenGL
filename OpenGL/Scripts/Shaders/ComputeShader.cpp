/// @file ComputeShader.cpp
/// @brief ComputeShader 的实现。

#include <GL/glew.h> //最先include

#include "ComputeShader.h"

#include "Renderer.h"

/// @brief 读取 .comp 源码，编译成 GL_COMPUTE_SHADER 并链接成 program。
ComputeShader::ComputeShader(const std::string& compFilePath)
{
    std::string source = ParseShader(compFilePath);

    unsigned int cs = CompileShader(GL_COMPUTE_SHADER, source);

    m_ProgramID = glCreateProgram();
    glAttachShader(m_ProgramID, cs); //将ComputeShader附到程序对象上
    glLinkProgram(m_ProgramID); //链接

    int validateResult;
    glGetProgramiv(m_ProgramID, GL_VALIDATE_STATUS, &validateResult);
    if (validateResult == GL_FALSE) {
        int length;
        glGetProgramiv(m_ProgramID, GL_INFO_LOG_LENGTH, &length);
        char* message = new char[length];
        glGetProgramInfoLog(m_ProgramID, length, nullptr, message);
        std::cout << "[ComputeShader] Program validation failed!" << std::endl;
        std::cout << message << std::endl;
        delete[] message;
        return;
    }

    glDeleteShader(cs); //删除着色器对象
}

/// @brief 析构： program 由 ShaderBase 统一释放。
ComputeShader::~ComputeShader()
{ }

/// @brief 派发工作组，分别在XYZ上派发，二维Z=1
void ComputeShader::Dispatch(unsigned int groupsX, unsigned int groupsY, unsigned int groupsZ) const
{
    GLCall(glDispatchCompute(groupsX, groupsY, groupsZ));
}