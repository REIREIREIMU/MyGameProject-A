#pragma once
#include <windows.h>
#include <string>
#include <vector>

// 最小のHUDオーバーレイ（GDIでテキスト表示）
// 変更点：中央に大きい文字を描画する RenderCentered(text) を追加。
//  - フォントは CreateFont を使い、ウィンドウ高さに対して相対サイズで作成。
//  - 1フレームに1回だけ呼べばOK（既存の Render() とは別系統）。
class SimpleHUD
{
public:
    bool Initialize(HWND hWnd);
    void Shutdown();

    // 左上に積み上げ表示（従来どおり）
    void AddLine(const std::wstring& text);

    // 蓄積された行を左上に描画（毎フレーム終端で呼ぶ）
    void Render();

    // ★追加：中央に大きく1行描画（即時描画）
    //   - text : 表示文字列
    //   - scale: 相対フォントサイズ（0.1f = 画面高さの10% 程度）
    //   - bold : 太字にするか
    void RenderCentered(const std::wstring& text, float scale = 0.12f, bool bold = true);

private:
    HWND m_hWnd = nullptr;
    std::vector<std::wstring> m_lines;
};
