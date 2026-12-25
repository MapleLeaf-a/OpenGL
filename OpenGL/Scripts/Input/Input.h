/// @file Input.h
/// @brief 全局输入系统（静态接口，支持按下 / 按下瞬间 / 抬起瞬间）。

#pragma once

#include "KeyCode.h"

#include <array>
#include <glm/glm.hpp>

/// @brief 静态输入管理器
class Input
{
public:
    /// @brief 绑定窗口（初始化时调用一次）
    /// @param window GLFW 窗口
    static void Init(GLFWwindow* window);

    /// @brief 更新输入状态，必须在每帧开始时调用
    //更新Input状态，必须在每帧开始时调用
    static void Update();

    /// @brief 按键是否按住
    static bool GetKey(KeyCode key);
    /// @brief 按键本帧是否刚被按下
    static bool GetKeyDown(KeyCode key);
    /// @brief 按键本帧是否刚被松开
    static bool GetKeyUp(KeyCode key);

    /// @brief 鼠标键是否按住
    static bool GetMouseButton(MouseButton button);
    /// @brief 鼠标键本帧是否刚按下
    static bool GetMouseButtonDown(MouseButton button);
    /// @brief 鼠标键本帧是否刚松开
    static bool GetMouseButtonUp(MouseButton button);

    /// @brief 获取鼠标位置（窗口坐标）
    //获取鼠标位置
    static glm::vec2 GetMousePosition();
    /// @brief 获取本帧鼠标位移量
    //获取鼠标移动的偏移量
    static glm::vec2 GetMouseDelta();
private:
    static GLFWwindow* m_window;   ///< 绑定的 GLFW 窗口
    static std::array<bool, GLFW_KEY_LAST + 1> m_KeysCurr, m_KeysPrev;               ///< 当前 / 上一帧按键状态
    static std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> m_MouseCurr, m_MousePrev;    ///< 当前 / 上一帧鼠标状态

    static glm::vec2 m_MousePos;       ///< 当前鼠标位置
    static glm::vec2 m_MousePrevPos;   ///< 上一帧鼠标位置

};