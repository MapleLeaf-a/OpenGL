/// @file CameraComponent.h
/// @brief 相机组件：提供视图矩阵与投影矩阵（透视 / 正交），并支持 Inspector 编辑。

#pragma once 

#include "Component.h"

#include "imgui/imgui.h"

/// @brief 相机组件：根据所属 Transform 的世界变换生成视图 / 投影矩阵。
class CameraComponent : public Component
{
public:
    CameraComponent() = default;

    /// @brief 设置透视投影参数（同时置脏投影矩阵）
    /// @param fovDegrees 垂直视场角（度）
    /// @param aspectRatio 宽高比
    /// @param nearPlane 近平面
    /// @param farPlane 远平面
    //透视投影参数设置
    void SetPerspective(float fovDegrees, float aspectRatio, float nearPlane, float farPlane) {
        m_Fov = fovDegrees;
        m_AspectRatio = aspectRatio;
        m_NearPlane = nearPlane;
        m_FarPlane = farPlane;
        m_IsPerspective = true;
        m_ProjDirty = true;
    }
    /// @brief 设置正交投影参数（同时置脏投影矩阵）
    //正交投影参数设置
    void SetOrthographic(float left, float right, float bottom, float top, float nearPlane, float farPlane) {
        m_Left = left;
        m_Right = right;
        m_Bottom = bottom;
        m_Top = top;
        m_NearPlane = nearPlane;
        m_FarPlane = farPlane;
        m_IsPerspective = false;
        m_ProjDirty = true;
    }

    /// @brief 获取视图矩阵（由所属 Transform 的世界位置 / 朝向构造）
    glm::mat4 GetViewMatrix() const 
    {
        Transform* transform = GetTransform();
        if (!transform) return glm::mat4(1.0f); //如果没有Transform组件,返回单位矩阵
        
        glm::vec3 pos = transform->GetWorldPosition();
        glm::vec3 forward = transform->GetWorldForward();
        glm::vec3 up = transform->GetWorldUp();

        return glm::lookAt(pos, pos + forward, up);
    }

    /// @brief 获取投影矩阵（徽标记置位时重建）
    glm::mat4 GetProjectionMatrix()
    {
        if (m_ProjDirty)
        {
            UpdateProjectionMatrix();
            m_ProjDirty = false;
        }
        return m_ProjectionMatrix;
    }

    /// @brief 获取视图-投影矩阵（Proj * View）
    glm::mat4 GetViewProjectionMatrix()
    {
        return GetProjectionMatrix() * GetViewMatrix();
    }


    /// @brief 组件类型名（用于 Inspector 折叠标题）
    const char* GetTypeName() const override { return "Camera"; } 

    /// @brief 在 Inspector 中绘制相机参数（投影方式 / FOV / Near-Far 等）
    void DrawInspectorGUI() override
    {
        //投影方式切换
        int projMode = m_IsPerspective ? 0 : 1;
        if (ImGui::Combo("Projection", &projMode, "Perspective\0Orthographic\0")) //combo是下拉栏
        {
            if (projMode == 0) { m_IsPerspective = true; m_ProjDirty = true; }
            else if (projMode == 1) { m_IsPerspective = false; m_ProjDirty = true; }
        }
        
        //参数
        if (m_IsPerspective)
        {
            if (ImGui::DragFloat("FOV", &m_Fov, 0.5f, 1.0f, 179.0f, "%.1f deg"))
                m_ProjDirty = true;

            // Aspect 现在由"Scene 面板尺寸"决定，这里做成只读，
            // 否则你在这里改了，下一帧就被覆盖，看起来像"改了没反应"
            ImGui::BeginDisabled();
            ImGui::DragFloat("Aspect", &m_AspectRatio, 0.01f, 0.1f, 10.0f, "%.3f");
            ImGui::EndDisabled();
        }
        else
        {
            if (ImGui::DragFloat("Left",   &m_Left,   0.1f)) m_ProjDirty = true;
            if (ImGui::DragFloat("Right",  &m_Right,  0.1f)) m_ProjDirty = true;
            if (ImGui::DragFloat("Bottom", &m_Bottom, 0.1f)) m_ProjDirty = true;
            if (ImGui::DragFloat("Top",    &m_Top,    0.1f)) m_ProjDirty = true;
        }

        //near/far用对方的当前值做上下限，避免出现near >= far的非法矩阵
        if (ImGui::DragFloat("Near", &m_NearPlane, 0.01f, 0.001f, m_FarPlane,  "%.3f")) m_ProjDirty = true;
        if (ImGui::DragFloat("Far",  &m_FarPlane,  0.1f,  m_NearPlane, 10000.0f, "%.1f")) m_ProjDirty = true;
    }

    /// @brief 设置宽高比（由 Scene 面板尺寸驱动）
    void SetAspectRatio(float aspect)
    {
        if (aspect <= 0.0f) return;
        m_AspectRatio = aspect;
        m_ProjDirty = true;
    }
    /// @brief 获取当前宽高比
    float GetAspectRatio() const { return m_AspectRatio; }

private:
    /// @brief 根据当前参数重建投影矩阵
    void UpdateProjectionMatrix()
    {
        if (m_IsPerspective)
        {
            m_ProjectionMatrix = glm::perspective(glm::radians(m_Fov), m_AspectRatio, m_NearPlane, m_FarPlane);
        }
        else
        {
            m_ProjectionMatrix = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, m_NearPlane, m_FarPlane);
        }
    }

    glm::mat4 m_ProjectionMatrix = glm::mat4(1.0f);

    //透视投影参数
    float m_Fov = 45.0f;
    float m_AspectRatio = 16.0f / 9.0f;
    
    //正交投影参数
    float m_Left = -10.0f; float m_Right = 10.0f;
    float m_Bottom = -10.0f; float m_Top = 10.0f;
    
    float m_NearPlane = 0.1f;
    float m_FarPlane = 1000.0f;

    //是否是透视投影
    bool m_IsPerspective = true;

    bool m_ProjDirty = true;    
};