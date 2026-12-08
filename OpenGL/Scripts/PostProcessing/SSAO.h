//只持有资源，渲染逻辑统一在Renderer里面做

#pragma once

#include "FrameBuffer.h"
#include "Shader.h"

enum class SSAODebugModeEnum : int
{
    Normal, //法线贴图
    SSAO, //SSAO贴图
    Scene_with_SSAO_off,
    Scene_with_SSAO_on
};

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

    //可调参数
    //视空间采样半径
    float Radius = 0.1f;
    //深度偏移
    float Bias = 0.02f; 
    //调试模式，"Normal"法线贴图, "SSAO"SSAO贴图, "Scene with SSAO off", "Scene with SSAO on"
    SSAODebugModeEnum DebugMode = SSAODebugModeEnum::Scene_with_SSAO_on;
    //采样点数量
    int SampleCount = 16;
private:
    FrameBuffer m_AOFBO; //将对屏幕空间的深度的采样结果写入AOFBO
};