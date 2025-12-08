#pragma once
#include <windows.h>
#include <string>
#include <vector>

// 最小のHUDオーバーレイ（GDIでテキスト表示）
class SimpleHUD
{
public:
    bool Initialize(HWND hWnd);
    void Shutdown();

    // 1フレーム分の文字列を登録
    void AddLine(const std::wstring& text);

    // まとめて描画（バックバッファ上に重ねる）
    void Render();

private:
    HWND m_hWnd = nullptr;
    std::vector<std::wstring> m_lines;
};
