#include "Source/DirectX/SceneManager.h"

//==================================================
// SceneManager 実装
// ・背景色/回転有無/回転速度の既定セット
// ・Enter で Title→Game、Backspace or 'B' で Game→Title
// ・Input::IsKeyUp は「今フレームで押された」を意味する点に注意
//==================================================

bool SceneManager::Initialize()
{
    // Title（暗め、回転なし）
    m_state[(int)SceneID::Title] = SceneState{
        { 0.25f, 0.10f, 0.0f, 1.0f }, // 暗めの背景（RGBA）
        false,                        // 回転しない
        0.0f                          // 速度不使用
    };

    // Game（青緑、回転あり）
    m_state[(int)SceneID::Game] = SceneState{
        { 0.0f, 0.25f, 0.35f, 1.0f }, // 既存の青緑背景
        true,                         // 回転あり
        0.01f                         // 回転速度
    };

    m_current = SceneID::Title;
    return true;
}

void SceneManager::Update(const Input& input)
{
    switch (m_current)
    {
    case SceneID::Title:
        // Enter でゲーム画面へ（IsKeyUp は「今フレームで押された」）
        if (input.IsKeyUp(VK_RETURN)) {
            m_current = SceneID::Game;
        }
        break;

    case SceneID::Game:
        // Backspace または 'B' でタイトルへ戻る
        if (input.IsKeyUp(VK_BACK) || input.IsKeyUp('B')) {
            m_current = SceneID::Title;
        }
        break;
    }
}
