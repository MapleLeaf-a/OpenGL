/// @file Time.h
/// @brief 全局时间管理（DeltaTime / 运行总时长 / 帧数）。

#pragma once

/// @brief 静态时间管理器
class Time
{
public:
    /// @brief 每帧开头调用，刷新 DeltaTime 与累计时间
    static void Update();
    /// @brief 上一帧到当前帧的时间间隔（秒）
    static float DeltaTime() { return m_DeltaTime; }
    /// @brief 程序运行至今的总时长（秒）
    static float TimeSinceStart() { return m_Time; }
    /// @brief 已渲染的帧数
    static int FrameCount() { return m_FrameCount; }
private:
    static float m_DeltaTime;     ///< 上一帧到当前帧的时间间隔
    static float m_Time;          ///< 从程序开始运行到当前帧的时间
    static float m_LastFrameTime; ///< 上一帧的时间
    static int m_FrameCount;      ///< 帧数计数器
};