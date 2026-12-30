/// @file SSR.h
/// @brief SSR资源持有者
/// @note 只持有资源，渲染逻辑统一在 Renderer 里面做。

#pragma once

#include "FrameBuffer.h"
#include "PostProcessingDebugModeEnum.h"

/// @brief SSR的资源与参数容器，由Renderer的SSR Pass驱动。
class SSR
{
public:
    /// @brief 构造：创建一张 1×1 的（待 Resize 的）FBO
    SSR():
    m_SSRFBO({.Width = 1, .Height = 1, .ColorFormat = GL_RGBA16F, .HasColor = true})
    {}

    /// @brief 重新设置所有FBO的大小
    /// @param width 宽
    /// @param height 高
    void Resize(int width, int height)
    {
        m_SSRFBO.Resize(width, height);
    }

    /// @brief 获取SSRFBO的颜色附件
    GLuint GetSSRTexture() { return m_SSRFBO.GetColorTexture(); }

    //可调参数
    float Step = 0.1f; ///< 每次光线步进的距离
    int StepCount = 40; ///< 光线步进的次数
    float Thickness = 0.2f; ///< 表面向后延伸的厚度
    float Strength = 1.0f; ///< 间接光强度

    /// 调试模式
    PostProcessingDebugModeEnum DebugMode = PostProcessingDebugModeEnum::Scene_with_SSR_on;

private:
    FrameBuffer m_SSRFBO;
};