/// @file Time.cpp
/// @brief Time 静态成员定义与每帧时间刷新实现。

#include "Time.h"

#include <GLFW/glfw3.h>

float Time::m_DeltaTime = 0.0f;
float Time::m_Time = 0.0f;
float Time::m_LastFrameTime = 0.0f;
int Time::m_FrameCount = 0;

/// @brief 用 glfwGetTime() 刷新 DeltaTime / 累计时间 / 帧计数
void Time::Update()
{
    float now = glfwGetTime();
    m_DeltaTime = now - m_LastFrameTime;
    m_Time = now;
    m_LastFrameTime = now;
    m_FrameCount++;
}