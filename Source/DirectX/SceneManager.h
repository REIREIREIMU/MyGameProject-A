#pragma once
#include "Source/DirectX/Input.h"
#include <array>

//==================================================
// SceneManager
// 役割：シーン（Title/Game）の状態（背景色・回転有無・回転速度）の管理と遷移
// ・Title → Enter で Game
// ・Game  → Backspace または 'B' で Title
//==================================================
enum class SceneID
{
    Title, // タイトル風シーン（回転なし、暗めの背景）
    Game   // ゲーム風シーン（回転あり、青緑の背景）
};

// シーンの表示パラメータ
struct SceneState
{
    float clearColor[4]; // 背景色 RGBA
    bool  rotate;        // 回転するか
    float rotateSpeed;   // 回転速度（rotate が有効時のみ使用）
};

class SceneManager
{
public:
    SceneManager() = default;
    ~SceneManager() = default;

    // 初期化：各シーンの既定状態を用意
    bool Initialize();

    // 入力に応じてシーン遷移（Title↔Game）
    void Update(const Input& input);

    // 現在シーンの表示パラメータ取得
    const SceneState& GetState() const { return m_state[(int)m_current]; }

    // 明示的シーン切替
    void SwitchTo(SceneID id) { m_current = id; }
    SceneID GetCurrent() const { return m_current; }

private:
    SceneID m_current = SceneID::Title; // 初期シーン
    // Title / Game の2シーン分のパラメータ
    std::array<SceneState, 2> m_state{};
};
