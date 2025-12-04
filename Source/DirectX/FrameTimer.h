#pragma once
#include <windows.h>

// フレーム毎の経過秒数（deltaTime）を計測する高精度タイマー
class FrameTimer
{
public:
    FrameTimer()
    {
        LARGE_INTEGER freq{};
        QueryPerformanceFrequency(&freq);
        m_frequency = freq.QuadPart; // 1秒当たりのカウント数
        QueryPerformanceCounter(&m_prev);
    }

    // 1フレーム分の更新：前回時刻との差をとって秒に変換
    void Tick()
    {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        const LONGLONG diff = now.QuadPart - m_prev.QuadPart;
        m_deltaTime = static_cast<double>(diff) / static_cast<double>(m_frequency);
        m_prev = now;

        // 非常に長いフレーム（デバッグブレーク等）をキャップして暴走を抑制
        const double kMaxStep = 0.25; // 250ms (4FPS相当) を上限に
        if (m_deltaTime > kMaxStep) m_deltaTime = kMaxStep;
        if (m_deltaTime < 0.0)      m_deltaTime = 0.0; // 逆走保護
    }

    // 今フレームのデルタ秒（double, 秒）
    double DeltaSeconds() const { return m_deltaTime; }

private:
    LARGE_INTEGER m_prev{};
    LONGLONG      m_frequency = 1;
    double        m_deltaTime = 0.0;
};