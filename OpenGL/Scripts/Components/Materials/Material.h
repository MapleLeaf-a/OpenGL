/// @file Material.h
/// @brief 材质基类：Apply（上传 uniform）与 Inspector 自绘制。

#pragma once

#include "glm/glm.hpp"
#include "Shader.h"

#include "Texture.h"

/// @brief 材质抽象基类。
class Material
{
public:
    Material() = default;

    /// @brief 将材质属性上传到着色器（子类必须实现）
    //将材质属性应用到着色器中
    virtual void Apply(Shader& shader) const = 0;

    /// @brief 设置漫反射贴图
    //纹理
    void SetDiffuseTexture(std::shared_ptr<Texture> texture) {
        m_Texture = texture;
    }
    /// @brief 获取漫反射贴图
    std::shared_ptr<Texture> GetDiffuseTexture() const { return m_Texture; }

    /// @brief 获取材质类型名（用于 Inspector 展示）
    virtual const char* GetTypeName() const {return "Material";}
    /// @brief 在 Inspector 中绘制材质参数
    virtual void DrawInspectorGUI() = 0;

protected:
    std::shared_ptr<Texture> m_Texture = nullptr;   ///< 漫反射贴图（可为空）
};