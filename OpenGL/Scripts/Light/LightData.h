/// @file LightData.h
/// @brief 传给 GPU 的光源数据结构（严格 64 字节对齐，用于 UBO）。

#pragma once

#include "glm/glm.hpp"

#define MAXLIGHTS 16 ///< 最大光源数量

/// @brief 单个光源的 GPU 数据（sizeof == 64，std140 友好）
struct LightData
{
    glm::vec4 position;  ///< 世界空间位置（w=1）
    glm::vec4 direction; ///< 方向光方向（w=0）
    glm::vec4 color;     ///< 颜色（RGB，alpha 未用）
    float intensity;     ///< 强度
    int type;            ///< 光源类型，0:方向光，1:点光源
    float padding[2];    ///< 填充至 64 字节，与 GPU 端对齐
};

static_assert(sizeof(LightData) == 64, "LightData size must be 64 bytes,so as to align with GPU");

/// @brief 上传到 UBO 的整块数据（光源数组 + 数量）
struct LightDataBuffer
{
    LightData light[MAXLIGHTS]; ///< 光源数组
    int count;                  ///< 有效光源数量
    float padding[3];           ///< 填充至 16 字节对齐
};

static_assert(sizeof(LightDataBuffer) == 64 * 16 + 16, "LightBufferData size mismatch");