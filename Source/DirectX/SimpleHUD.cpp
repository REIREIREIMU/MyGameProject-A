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

    // 即時描画（WM_PAINT 無視の簡易HUD）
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
        DrawTextW(hdc, s.c_str(), -1, &lineRect,
            DT_LEFT | DT_TOP | DT_SINGLELINE);
        y += 20;
    }

    ReleaseDC(m_hWnd, hdc);
    m_lines.clear();
}

// 画面中央に大きい文字を1行だけ描く（即時描画）
void SimpleHUD::RenderCentered(const std::wstring& text, float scale, bool bold)
{
    if (!m_hWnd || text.empty()) return;

    HDC hdc = GetDC(m_hWnd);
    if (!hdc) return;

    RECT rc{};
    GetClientRect(m_hWnd, &rc);
    const int width = rc.right - rc.left;
    const int height = rc.bottom - rc.top;

    // 文字高さを画面高さに対して相対で決める（標準 12%）
    int fontHeight = static_cast<int>(height * scale);
    if (fontHeight < 12) fontHeight = 12;

    // フォント作成（中央タイトル用）
    HFONT hFont = CreateFontW(
        -fontHeight, 0,            // 高さ（負値で文字高指定）
        0, 0,                       // 角度
        bold ? FW_BOLD : FW_NORMAL, // 太字
        FALSE, FALSE, FALSE,        // 斜体/下線/打消し
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY,        // なめらかに
        DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"                 // 適当なサンセリフ。環境でなければ既定フォントにフォールバック
    );

    HFONT hOld = (HFONT)SelectObject(hdc, hFont);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));

    // 中央寄せで描画
    DrawTextW(hdc, text.c_str(), -1, &rc,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 片付け
    SelectObject(hdc, hOld);
    DeleteObject(hFont);
    ReleaseDC(m_hWnd, hdc);
}
