/// @file LightComponent.h
/// @brief 光源组件：类型 / 颜色 / 强度，位置与方向跟随所属 Transform。

#pragma once

#include "Component.h"
#include "LightData.h"

#include "imgui/imgui.h"

/// @brief 光源类型
enum class LightType : uint8_t //指定只占1字节
{
    Directional,   ///< 方向光
    Point,         ///< 点光源
    Spot           ///< 聚光灯（预留）
};

/// @brief 光源组件：持有 LightData，并提供阴影所需的视图 / 投影矩阵。
class LightComponent : public Component
{
public:
    /// @brief 构造一个光源组件
    /// @param type 光源类型
    /// @param color 光颜色
    /// @param intensity 强度
    LightComponent(LightType type, glm::vec4 color, float intensity) 
        : lightData{glm::vec4(GetPosition(), 0.0f), glm::vec4(GetDirection(), 0.0f), color, intensity, (int)type} {}

    /// @brief 获取颜色
    glm::vec4 GetColor() const { return lightData.color; }
    /// @brief 获取强度
    float GetIntensity() const { return lightData.intensity; }

    /// @brief 获取世界空间位置
    glm::vec3 GetPosition() const
    {
        Transform* trans = GetTransform();
        return trans ? trans->GetWorldPosition() : glm::vec3(0.0f);  //修改这里为获取worldPosition,以让点光源的Position能继承父物体的变换
    }

    /// @brief 获取世界空间方向（Transform 的 forward）
    glm::vec3 GetDirection() const
    {
        Transform* trans = GetTransform();
        return trans ? trans->GetWorldForward() : glm::vec3(0.0f); //获取Forward作为方向光的方向
    }

    /// @brief 获取 LightData（必要时刷新位置/方向）
    const LightData& GetLightData()
    {
        Transform* trans = GetTransform();
        if (trans->GetDirty())
        {
            lightData.direction = glm::vec4(GetDirection(), 0.0f);
            lightData.position = glm::vec4(GetPosition(), 0.0f);
        }
        return lightData;
    }

    /// @brief 获取光源类型
    LightType GetLightType() const { return (LightType)lightData.type; }

    /// @brief 获取光源的世界模型矩阵
    //获取Model矩阵
    const glm::mat4& GetLightModelMatrix()
    {
        Transform* trans = GetTransform();
        return trans->GetModelMatrix();
    }

    /// @brief 获取光源视图矩阵（用于阴影 Pass）
    //获取View矩阵
    glm::mat4 GetLightViewMatrix()
    {
        Transform* trans = GetTransform();
        
        glm::vec3 pos = trans->GetPosition();
        glm::vec3 forward = trans->GetForward();
        glm::vec3 up = trans->GetUp();

        return glm::lookAt(pos, pos + forward, up);
    }

    /// @brief 获取光源投影矩阵（方向光用正交投影）
    //获取Proj矩阵
    glm::mat4 GetLightProjMatrix(float nearPlane = 0.1f, float farPlane = 100.0f)
    {
        //方向光用正交投影
        float size = 20.0f;
        return glm::ortho(-size, size, -size, size, nearPlane, farPlane);
    }

    /// @brief 获取光源视图-投影矩阵
    glm::mat4 GetLightVPMatrix()
    {
        return GetLightProjMatrix() * GetLightViewMatrix();
    }

    /// @brief 组件类型名
    const char* GetTypeName() const override { return "Light"; } 

    /// @brief 在 Inspector 中绘制光源参数
    void DrawInspectorGUI() override
    {
        //光源类型
        static const char* lightTypeNames[] = {"Directional", "Point", "Spot"};
        ImGui::Combo("Type", &lightData.type, lightTypeNames, IM_ARRAYSIZE(lightTypeNames));

        //颜色
        ImGui::ColorEdit4("Color", &lightData.color.x);

        //强度
        ImGui::DragFloat("Intensity", &lightData.intensity, 0.01f, 0.0f, 100.0f, "%.2f");
    }

private:
    LightData lightData;   ///< 光源数据（位置 / 方向 / 颜色 / 强度 / 类型）
};