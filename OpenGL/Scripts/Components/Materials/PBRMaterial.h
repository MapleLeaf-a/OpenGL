/// @file PBRMaterial.h
/// @brief PBR 材质（Albedo / Roughness / Metallic）。

#pragma once

#include "Material.h"

#include "imgui/imgui.h"

/// @brief PBR 材质（当前仅存参数并上传 uniform，未实现完整 BRDF）
class PBRMaterial : public Material
{
public:
    PBRMaterial() = default;
    /// @brief 用反照率 / 粗糙度 / 金属度构造
    PBRMaterial(glm::vec3 albedo, float roughness, float metallic)
        : m_Albedo(albedo), m_Roughness(roughness), m_Metallic(metallic) {}

    /// @brief 设置反照率
    void SetAlbedo(const glm::vec3& color) { m_Albedo = color; }
    /// @brief 设置粗糙度
    void SetRoughness(float roughness) { m_Roughness = roughness; }
    /// @brief 设置金属度
    void SetMetallic(float metallic) { m_Metallic = metallic; }

    /// @brief 上传 Albedo / Roughness / Metallic
    //将材质属性应用到着色器中
    void Apply(Shader& shader) const override
    {
        shader.SetUniform4f("u_Albedo", m_Albedo.r, m_Albedo.g, m_Albedo.b, 1.0f);
        shader.SetUniform1f("u_Roughness", m_Roughness);
        shader.SetUniform1f("u_Metallic", m_Metallic);
    }


    /// @brief 材质类型名
    const char* GetTypeName() const override { return "BlinngPhongMaterial";}
    /// @brief 在 Inspector 中绘制 PBR 参数
    void DrawInspectorGUI() override
    {
        ImGui::ColorEdit3("Albedo", &m_Albedo.x);
        ImGui::SliderFloat("Roughness", &m_Roughness, 0.0f, 1.0f);
        ImGui::SliderFloat("Metallic",  &m_Metallic,  0.0f, 1.0f);
    }

private:
    glm::vec3 m_Albedo = glm::vec3(0.5f, 0.5f, 0.5f); ///< 反照率,物体本身的颜色
    float m_Roughness = 0.5f; ///< 粗糙度,影响高光的散射程度,0.0f为镜面反射,1.0f为漫反射
    float m_Metallic = 0.0f;  ///< 金属度,影响物体的反射率和颜色,0.0f为非金属,1.0f为金属
};