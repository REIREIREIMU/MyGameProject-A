#pragma once
#include <windows.h>

// フレーム毎の経過秒数（deltaTime）を計測する高精度タイマー
class FrameTimer
{
public:
    FrameTimer();

    // 1フレーム分の更新：前回時刻との差をとって秒に変換
    void Tick();

    // 今フレームのデルタ秒（double, 秒）
    double DeltaSeconds() const { return m_deltaTime; }

private:
    LARGE_INTEGER m_prev{};
    LONGLONG      m_frequency = 1;
    double        m_deltaTime = 0.0;
};
