#pragma once

#include "Component.h"
#include "Mesh.h"
#include "Material.h"

#include "imgui/imgui.h"

#include <memory>

class MeshRenderer : public Component
{
public:
    MeshRenderer(std::shared_ptr<Mesh> mesh, std::shared_ptr<Material> material)
        : m_Mesh(mesh), m_Material(material) {}

    void SetMesh(std::shared_ptr<Mesh> mesh) { m_Mesh = mesh; }
    void SetMaterial(std::shared_ptr<Material> material) { m_Material = material; }

    std::shared_ptr<Mesh> GetMesh() const { return m_Mesh; }
    std::shared_ptr<Material> GetMaterial() const { return m_Material; }

    //参数含义：要使用的shader和renderer，是否启用材质
    void Render(Shader& shader, const Renderer& renderer, bool enableMaterial) const
    {
        if (!m_Mesh || (enableMaterial && !m_Material)) return; 
        
        Transform* transform = GetTransform();
        if (transform) 
        {
            shader.SetUniformMat4f("u_Model", transform->GetModelMatrix());
        }
        
        if (enableMaterial)
            m_Material->Apply(shader); //将材质属性应用到着色器中
        
        m_Mesh->Draw(shader, renderer); //绘制网格   
    }

    void OnRender() override
    {
        
    }


    const char* GetTypeName() const override { return "MeshRenderer"; } 

    void DrawInspectorGUI() override
    {
        //网格信息(只读)
        if (m_Mesh)
        {
            ImGui::TextDisabled("Vertices: %zu", m_Mesh->GetVertexCount()); //%zu:z：长度修饰符（Length modifier），代表 size_t。u：转换说明符（Conversion specifier），代表 无符号十进制整数（unsigned）
            ImGui::TextDisabled("Indices:  %zu", m_Mesh->GetIndexCount());
        }
        else
        {
            ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "No mesh assigned");
        }

        ImGui::Separator();

        //材质
        if (m_Material)
        {
            ImGui::Text("Material: %s", m_Material->GetTypeName());
            ImGui::PushID(m_Material.get());   //同一物体挂了多个材质时防 ID 冲突
            m_Material->DrawInspectorGUI();
            ImGui::PopID();
        }
    }
    
private:
    std::shared_ptr<Mesh> m_Mesh;
    std::shared_ptr<Material> m_Material;
};