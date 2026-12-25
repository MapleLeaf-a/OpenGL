/// @file ShadowMap.h
/// @brief 阴影贴图（基于 FrameBuffer 的深度专用 FBO）。

#pragma once

#include <GL/glew.h>

#include "FrameBuffer.h"

/// @brief 阴影贴图：内部持有一个只写深度的 FrameBuffer（默认 4096×4096）。
class ShadowMap
{
public:
    /// @brief 创建阴影贴图
    /// @param width 贴图宽（默认 4096）
    /// @param height 贴图高（默认 4096）
    ShadowMap(int width = 4096, int height = 4096)
    : m_FBO({.Width = width, .Height = height, .HasColor = false
        , .ClampToBorder = true, .LinearFilter = false})
    {}

    /// @brief 切换为写入模式（绑定阴影 FBO 并清屏）
    //渲染深度纹理
    void BindForWriting()
    {
        m_FBO.Bind();    
    }
    /// @brief 结束写入，恢复之前的 FBO / 视口
    //解绑,回到默认帧缓冲(屏幕)
    void UnbindForWriting()
    {
        m_FBO.Unbind();
    }
    /// @brief 将阴影贴图的深度纹理绑定到指定纹理单元供采样
    /// @param textureSlot 纹理单元编号（默认 2）
    //绑定深度纹理供主渲染Pass采样
    void BindForReading(int textureSlot = 2)
    {
        glActiveTexture(GL_TEXTURE0 + textureSlot);
        glBindTexture(GL_TEXTURE_2D, m_FBO.GetDepthTexture());
    }

private:
    FrameBuffer m_FBO;   ///< 深度专用离屏帧缓冲
};