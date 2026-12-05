//只持有资源，渲染逻辑统一在Renderer里面做

#pragma once

#include "FrameBuffer.h"
#include "Shader.h"

class SSAO
{
public:
    SSAO()
     : m_AOFBO({.Width = 1, .Height = 1, .ColorFormat = GL_RGBA8, .HasColor = true})
    {    }

    //重新设置FBO的大小
    void Resize(int width, int height) { m_AOFBO.Resize(width, height); } 

    //获取颜色附件以显示SSAO的渲染效果
    GLuint GetAOTexture() const { return m_AOFBO.GetColorTexture();}

private:
    FrameBuffer m_AOFBO; //将对屏幕空间的深度的采样结果写入AOFBO
};