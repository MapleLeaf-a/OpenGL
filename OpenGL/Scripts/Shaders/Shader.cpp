/// @file Shader.cpp
/// @brief Shader 的实现。

#include <GL/glew.h> //最先include

#include "Shader.h"

#include <fstream>
#include <sstream>
#include <iostream>

#include "Renderer.h"

/// @brief 读取两份着色器源码并链接成 program。
Shader::Shader(const std::string& vertFilePath, const std::string& fragFilePath)
{
    std::string vert = ParseShader(vertFilePath);
    std::string frag = ParseShader(fragFilePath);

    m_ProgramID = CreateShader(vert, frag);
}

/// @brief 析构： program 由 ShaderBase 统一释放。
Shader::~Shader()
{ } //基类会释放，此处不应再glDeleteProgram

/// @brief 解绑当前着色器程序。
void Shader::Unbind() const
{
    GLCall(glUseProgram(0));
}

/// @brief 创建 program，附加 VS/FS 并链接、验证。
unsigned int Shader::CreateShader(const std::string& vertexShader, const std::string& fragmentShader)
{
    unsigned int program = glCreateProgram(); //创建着色器程序对象的函数。它本身不执行着色器代码，而是创建一个"容器"，用来链接和管理多个着色器（顶点着色器、片段着色器等）
    //返回值：一个无符号整数，作为新创建的程序对象的唯一标识符（ID）

    unsigned int vs = CompileShader(GL_VERTEX_SHADER, vertexShader);
    unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

    glAttachShader(program, vs); //将shader附到program上
    glAttachShader(program, fs);

    glLinkProgram(program); //链接

    int result;
    glGetProgramiv(program, GL_LINK_STATUS, &result);
    if (result == GL_FALSE) {
        int length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        char* message = new char[length];
        glGetProgramInfoLog(program, length, nullptr, message);
        std::cout << "Failed to link shader program!" << std::endl;
        std::cout << message << std::endl;
        glDeleteProgram(program);
        delete[] message;
        return 0;
    }

    glValidateProgram(program); // OpenGL 中用于验证程序对象在当前 OpenGL 状态下是否可执行的函数。它检查程序在当前上下文状态下能否正常运行

    int validateResult;
    glGetProgramiv(program, GL_VALIDATE_STATUS, &validateResult);
    if (validateResult == GL_FALSE) {
        int length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        char* message = new char[length];
        glGetProgramInfoLog(program, length, nullptr, message);
        std::cout << "[Shader] Program validation failed!" << std::endl;
        std::cout << message << std::endl;
        delete[] message;
        return 0;
    }

    glDeleteShader(vs); //删除着色器对象,释放其占用的GPU内存资源
    glDeleteShader(fs);

    return program;
}
