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

    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(m_hWnd, &ps);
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
    EndPaint(m_hWnd, &ps);

    m_lines.clear();
}
