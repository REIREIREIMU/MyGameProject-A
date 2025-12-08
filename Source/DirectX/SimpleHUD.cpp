#include "Source/DirectX/SimpleHUD.h"

bool SimpleHUD::Initialize(HWND hWnd)
{
    m_hWnd = hWnd;
    m_lines.clear();
    return (m_hWnd != nullptr);
}

void SimpleHUD::Shutdown()
{
    m_lines.clear();
    m_hWnd = nullptr;
}

void SimpleHUD::AddLine(const std::wstring& text)
{
    m_lines.push_back(text);
}

void SimpleHUD::Render()
{
    if (!m_hWnd) return;

    // WM_PAINT とは無関係に即時描画するため GetDC を使用
    HDC hdc = GetDC(m_hWnd);
    if (!hdc) return;

    RECT rc{};
    GetClientRect(m_hWnd, &rc);
    int y = 8;

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(240, 240, 240));

    for (const auto& s : m_lines)
    {
        RECT lineRect{ 8, y, rc.right - 8, y + 20 };
        DrawTextW(hdc, s.c_str(), -1, &lineRect, DT_LEFT | DT_TOP | DT_SINGLELINE);
        y += 20;
    }
    // 即時描画の後は DC を必ず解放
    ReleaseDC(m_hWnd, hdc);

    // 次フレームへ向けて行をクリア
    m_lines.clear();
}
