/// @file Component.h
/// @brief 组件基类：生命周期钩子 + Inspector 自绘制接口。

#pragma once

#include "Transform.h"

class GameObject; //前向声明

/// @brief 所有组件的抽象基类。
/// @note OnAttach / OnUpdate / OnRender 为生命周期钩子；子类必须实现 DrawInspectorGUI。
class Component{
public:
    virtual ~Component() = default; //等价于直接实现空函数体,但是不会影响编译器自动生成移动构造/赋值等其他特殊函数
    
    /// @brief 被添加到 GameObject 时调用（记录 owner）
    virtual void OnAttach(GameObject* owner)
    {
        m_Owner = owner;
    }
    
    /// @brief 每帧逻辑更新
    virtual void OnUpdate(float deltaTime) {}
    /// @brief 每帧渲染回调
    virtual void OnRender() {}

    /// @brief 获取所属 GameObject
    GameObject* GetOwner() const { return m_Owner; }

    /// @brief 获取所属 GameObject 的 Transform（无 owner 时返回 nullptr）
    Transform* GetTransform() const;

    /// @brief 获取组件类型名（用于 Inspector 折叠标题）
    //获取Component的类型名称
    virtual const char* GetTypeName() const { return "Component"; }
    
    /// @brief 在 Inspector 中绘制本组件的参数（纯虚，子类必须实现）
    //组件自绘制
    virtual void DrawInspectorGUI() = 0;

private:
    GameObject* m_Owner = nullptr; ///< 裸指针，只“观察”不拥有
};
