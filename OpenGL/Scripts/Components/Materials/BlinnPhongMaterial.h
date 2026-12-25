/// @file BlinnPhongMaterial.h
/// @brief Blinn-Phong 材质（Kd / Ks / 高光指数 / 贴图）。

#pragma once

#include "Material.h"

#include "imgui/imgui.h"

/// @brief Blinn-Phong 材质
class BlinnPhongMaterial : public Material
{
public:
    BlinnPhongMaterial() = default;
    /// @brief 用漫反射 / 高光颜色与高光指数构造
    BlinnPhongMaterial(glm::vec3 kd, glm::vec3 ks, int pow)
        : m_Kd(kd), m_Ks(ks), m_KsPow(pow) {}

    /// @brief 设置漫反射颜色
    void SetKd(const glm::vec3& kd) { m_Kd = kd; }
    /// @brief 设置高光颜色
    void SetKs(const glm::vec3& ks) { m_Ks = ks; }
    /// @brief 设置高光指数
    void SetKsPow(int pow) { m_KsPow = pow; }

    /// @brief 上传 Kd / Ks / KsPow 与贴图 uniform
    //将材质属性应用到着色器中
    void Apply(Shader& shader) const override
    {
        shader.SetUniform3f("u_Kd", m_Kd);
        shader.SetUniform3f("u_Ks", m_Ks);
        shader.SetUniform1i("u_KsPow", m_KsPow);

        //绑定贴图
        if (m_Texture)
        {
            m_Texture->Bind(0);
            
            shader.SetUniform1i("u_Texture", 0);
            shader.SetUniform1i("u_HasTexture", 1);
        }
        else
        {
            shader.SetUniform1i("u_HasTexture", 0);
        }
    }

    
    /// @brief 材质类型名
    const char* GetTypeName() const override { return "BlinngPhongMaterial";}
    /// @brief 在 Inspector 中绘制 Kd/Ks/Shininess 滑块
    void DrawInspectorGUI() override
    {
        ImGui::ColorEdit3("Kd (diffuse)",   &m_Kd.x);
        ImGui::ColorEdit3("Ks (specular)",  &m_Ks.x);
        ImGui::DragInt("Shininess", &m_KsPow, 1.0f, 1, 256);
        ImGui::TextDisabled("Texture: %s", m_Texture ? "loaded" : "none");
    }

private:
    glm::vec3 m_Kd;   ///< 漫反射系数
    glm::vec3 m_Ks;   ///< 高光系数
    int m_KsPow;      ///< 高光指数（Shininess）
};