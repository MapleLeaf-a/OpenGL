#pragma once

#include "Material.h"

#include "imgui/imgui.h"

class BlinnPhongMaterial : public Material
{
public:
    BlinnPhongMaterial() = default;
    BlinnPhongMaterial(glm::vec3 kd, glm::vec3 ks, int pow)
        : m_Kd(kd), m_Ks(ks), m_KsPow(pow) {}

    void SetKd(const glm::vec3& kd) { m_Kd = kd; }
    void SetKs(const glm::vec3& ks) { m_Ks = ks; }
    void SetKsPow(int pow) { m_KsPow = pow; }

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

    
    const char* GetTypeName() const override { return "BlinngPhongMaterial";}
    void DrawInspectorGUI() override
    {
        ImGui::ColorEdit3("Kd (diffuse)",   &m_Kd.x);
        ImGui::ColorEdit3("Ks (specular)",  &m_Ks.x);
        ImGui::DragInt("Shininess", &m_KsPow, 1.0f, 1, 256);
        ImGui::TextDisabled("Texture: %s", m_Texture ? "loaded" : "none");
    }

private:
    glm::vec3 m_Kd;
    glm::vec3 m_Ks;
    int m_KsPow;  
};