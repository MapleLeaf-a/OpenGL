/// @file SSAO.h
/// @brief SSAO 资源持有者（AO 纹理 / Blur 纹理 + 可调参数）。
/// @note 只持有资源，渲染逻辑统一在 Renderer 里面做。

#pragma once

#include "FrameBuffer.h"
#include "Shader.h"

/// @brief SSAO 调试视图模式
enum class SSAODebugModeEnum : int
{
    Normal,             ///< 法线贴图
    SSAO,               ///< SSAO 贴图（模糊后）
    Scene_with_SSAO_off,///< 原场景（不加 AO）
    Scene_with_SSAO_on  ///< 原场景 + AO 合成
};

/// @brief SSAO 的资源与参数容器，由 Renderer 的 SSAO / Blur Pass 驱动。
class SSAO
{
public:
    /// @brief 构造：创建两张 1×1 的（待 Resize 的）FBO
    SSAO()
     : m_AOFBO({.Width = 1, .Height = 1, .ColorFormat = GL_RGBA8, .HasColor = true}),
       m_BlurFBO({.Width = 1, .Height = 1, .ColorFormat = GL_RGBA8, .HasColor = true})
    {    }

    /// @brief 同时重设 AO 与 Blur 两张 FBO 的尺寸
    /// @param width 宽
    /// @param height 高
    //重新设置所有FBO的大小
    void Resize(int width, int height) 
    { 
        m_AOFBO.Resize(width, height); 
        m_BlurFBO.Resize(width, height);
    } 
    /// @brief 只重设 AO FBO 尺寸
    //重新设置AO的大小
    void ResizeAO(int width, int height)
    {
        m_AOFBO.Resize(width, height);
    }
    /// @brief 只重设 Blur FBO 尺寸
    //重新设置BlurFBO的大小
    void ResizeBlur(int width, int height)
    {
        m_BlurFBO.Resize(width, height);
    }

    /// @brief 获取原始 AO 纹理（SSAO Pass 的输出）
    //获取颜色附件以显示SSAO的渲染效果
    GLuint GetAOTexture() const { return m_AOFBO.GetColorTexture();}
    
    /// @brief 获取模糊后的 AO 纹理（Blur Pass 的输出）
    GLuint GetBlurTexture() const { return m_BlurFBO.GetColorTexture();}

    // 可调参数
    float Radius      = 0.1f;   ///< 视空间采样半径
    float Bias        = 0.02f;  ///< 深度偏移（抑制自遮挡）
    int   SampleCount = 16;     ///< 半球采样数量
    int   BlurRadius  = 2;      ///< 模糊半径（0 = 不模糊）

    /// 调试模式："Normal"法线贴图, "SSAO"SSAO贴图, "Scene with SSAO off", "Scene with SSAO on"
    SSAODebugModeEnum DebugMode = SSAODebugModeEnum::Scene_with_SSAO_on;

private:
    FrameBuffer m_AOFBO;     ///< 写入原始 AO 的 FBO
    FrameBuffer m_BlurFBO;   ///< 写入模糊 / 合成结果的 FBO
};