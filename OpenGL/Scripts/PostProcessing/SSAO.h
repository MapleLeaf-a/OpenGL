#pragma once

#include "FrameBuffer.h"
#include "Shader.h"

class SSAO
{
public:
    SSAO(int width = 4096, int height = 4096)
     : m_AOFBO({.Width = width, .Height = height, .ColorFormat = GL_RGBA8, .HasColor = true})
    {

    }

    GLuint GetAOTexture() const { return m_AOFBO.GetColorTexture();}

private:
    FrameBuffer m_AOFBO; //将对屏幕空间的深度的采样结果写入AOFBO
};