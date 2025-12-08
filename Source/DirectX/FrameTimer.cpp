#include "Source/DirectX/FrameTimer.h"
FrameTimer::FrameTimer()
{
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    m_frequency = freq.QuadPart;
    QueryPerformanceCounter(&m_prev);
}
void FrameTimer::Tick()
{
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const LONGLONG diff = now.QuadPart - m_prev.QuadPart;
    m_deltaTime = static_cast<double>(diff) / static_cast<double>(m_frequency);
    m_prev = now;

    // 異常に長いフレーム（デバッグブレーク等）をキャップ
    const double kMaxStep = 0.25; // 250ms (4FPS相当)
    if (m_deltaTime > kMaxStep) m_deltaTime = kMaxStep;
    if (m_deltaTime < 0.0)      m_deltaTime = 0.0;
}
