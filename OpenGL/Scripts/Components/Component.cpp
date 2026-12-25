/// @file Component.cpp
/// @brief Component 的实现。

#include "Component.h"
#include "GameObject.h"

/// @brief 从所属 GameObject 上取 Transform（无 owner 时返回 nullptr）。
Transform* Component::GetTransform() const
{
    return m_Owner ? &m_Owner->GetTransform() : nullptr; 
}