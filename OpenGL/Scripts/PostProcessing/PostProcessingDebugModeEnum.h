#pragma once

/// @brief 后处理调试视图模式
enum class PostProcessingDebugModeEnum : int
{
    Normal,              ///< 0 法线贴图
    SSAO,                ///< 1 SSAO 贴图（模糊后）
    Scene_without_PostProcessing, ///< 2 不含任何后处理的原场景
    Scene_with_SSAO_on,  ///< 3 原场景+SSAO
    SSDO,                ///< 4 SSDO贴图    
    Scene_with_SSDO_on,  ///< 5 原场景+SSDO
};