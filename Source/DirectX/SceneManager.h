#pragma once
#include "Source\\DirectX\\Input.h"
#include <array>

enum class SceneID
{
    Title,  //タイトル風シーン（回転なし、暗めの背景）
    Game    //ゲーム風シーン（回転あり、青緑の背景）
};

// シーンの表示パラメータ
struct SceneState
{
    float clearColor[4]; //背景色 RGBA
    bool  rotate;        //回転するか
    float rotateSpeed;   //回転速度（rotateが有効時のみ使用）
};

class SceneManager
{
public:
    SceneManager() = default;
    ~SceneManager() = default;

    //初期化
    bool Initialize();

    //入力に応じてシーン遷移（Title→Game、Game→Title）
    void Update(const Input& input);

    //現在シーンの表示パラメータを取得
    const SceneState& GetState() const { return m_state[(int)m_current]; }

    //明示的にシーン切り替え
    void SwitchTo(SceneID id) { m_current = id; }

    SceneID GetCurrent() const { return m_current; }

private:
    SceneID m_current = SceneID::Title;  //初期のシーン

    //Title / Game の2シーン分のパラメータ
    std::array<SceneState, 2> m_state{};
};
