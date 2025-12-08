#pragma once
#include <memory>
#include <unordered_map>
#include "Source/Game/GameSceneID.h"
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
#include "Source/DirectX/Input.h"
//==================================================
// GameSceneManager（ゲーム側）
// 役割：Title/Select/Play/Clear/GameOver の管理と遷移
// ・Initialize：各シーンを生成して登録
// ・Update    ：現在シーンを更新（必要なら遷移）
// ・SwitchTo  ：明示的なシーン切替
// ・GetState  ：レンダリングへ渡す表示パラメータ取得
//==================================================
class GameSceneManager
{
public:
    GameSceneManager() = default;
    ~GameSceneManager() = default;
    bool Initialize();
    void Update(const Input& input, double dt);

    void SwitchTo(GameSceneID id);
    GameSceneID GetCurrent() const { return m_current; }
    GameSceneState GetState() const;
    const wchar_t* CurrentName() const;
private:
    GameSceneID m_current{ GameSceneID::Title };
    std::unordered_map<GameSceneID, std::unique_ptr<GameSceneBase>> m_scenes;
};
