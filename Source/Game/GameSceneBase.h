#pragma once
#include "Source/DirectX/Input.h" // 入力（エンジン側）

//==================================================
// GameSceneBase
// 役割：ゲーム側シーンの共通インターフェース
// ・OnEnter/OnExit：シーン遷移フック
// ・Update：入力に応じた内部状態更新
// ・GetState：レンダリング用パラメータ（背景色等）の取得
//==================================================
struct GameSceneState;

class GameSceneBase
{
public:
    virtual ~GameSceneBase() = default;
    virtual const wchar_t* Name() const = 0; // シーン名（HUD 等に表示用）
    virtual void OnEnter() {}
    virtual void OnExit() {}
    virtual void Update(const Input& input, double dt) = 0;
    virtual GameSceneState GetState() const = 0;
};
