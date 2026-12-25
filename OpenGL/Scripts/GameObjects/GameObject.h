/// @file GameObject.h
/// @brief 游戏物体：内置 Transform + 组件列表。

#pragma once

#include <string>
#include <vector>
#include <concepts>
#include <memory>
#include <algorithm>

#include "Transform.h"
#include "Component.h"

/// @brief 游戏物体：一个名字 + 一个 Transform + 一组由 unique_ptr 持有的组件。
class GameObject
{
public:
    /// @brief 构造一个 GameObject
    /// @param name 物体名
    GameObject(const std::string& name = "GameObject") : m_Name(name), m_Transform(this), m_Components() {}

    /// @brief 设置父物体（转发到 Transform 的层级管理）
    //设置父Transform(转发到Transform执行)
    void SetParent(GameObject* parent)
    {
        m_Transform.SetParent(parent ? &parent->m_Transform : nullptr);
    }

    /// @brief 获取 Transform（非 const 版）
    Transform& GetTransform() { return m_Transform; }
    /// @brief 获取 Transform（const 版）
    const Transform& GetTransform() const { return m_Transform; }

    /// @brief 添加一个组件到本物体（对象由 GameObject 持有）
    /// @tparam T 组件类型，必须派生自 Component
    /// @param args 传给 T 构造函数的参数
    /// @return 指向新组件的裸指针（生命周期与 GameObject 一致）
    //添加组件
    template<typename T, typename... Args>
    requires std::derived_from<T, Component>  //要求T必须派生自Component
    T* AddComponent(Args&&... args)
    {
        std::unique_ptr<T> component = std::make_unique<T>(std::forward<Args>(args)...);
        T* rawPtr = component.get();

        component->OnAttach(this);

        m_Components.push_back(std::move(component));

        return rawPtr;
    }

    /// @brief 获取本物体上第一个指定类型的组件
    /// @tparam T 组件类型
    /// @return 找到则返回指针，否则 nullptr
    //获取第一个匹配类型的组件
    template<typename T>
    requires std::derived_from<T, Component> 
    T* GetComponent()
    {
        for (auto& comp : m_Components)
        {
            T* result = dynamic_cast<T*>(comp.get()); //向下转换Downcasting
            if (result)
            {
                return result;
            } 
        }
        return nullptr;
    }

    /// @brief 逐帧逻辑更新：依次转发给每个组件的 OnUpdate
    void Update(float deltaTime)
    {
        for (auto& comp : m_Components)
        {
            comp->OnUpdate(deltaTime);
        }
    }

    /// @brief 逐帧渲染回调：依次转发给每个组件的 OnRender
    void Render()
    {
        for (auto& comp : m_Components)
        {
            comp->OnRender();
        }
    }

    /// @brief 重命名物体
    void SetName(const std::string& name)
    {
        m_Name = name; //拷贝赋值
    }
    /// @brief 获取物体名
    const std::string& GetName() const { return m_Name; }

    /// @brief 获取所有组件（只读）
    const std::vector<std::unique_ptr<Component>>& GetComponents() const { return m_Components; }

private:
    // GameObject* m_Parent = nullptr; //父物体指针
    Transform m_Transform;   ///< 每个 GO 都必有一个 Transform
    std::string m_Name;      ///< 物体名
    // std::vector<GameObject*> m_Children; //子物体指针
    std::vector<std::unique_ptr<Component>> m_Components; ///< 组件列表（与 GO 同生命周期）
};
