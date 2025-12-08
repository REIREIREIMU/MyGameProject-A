#pragma once
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
//==================================================
// GameOver_Scene（ゲームオーバー）
// 役割：リトライ選択の仮画面。Enter で Title へ。
// 表示：赤系背景、回転なし。
//==================================================
class GameOver_Scene : public GameSceneBase
{
public:
    const wchar_t* Name() const override { return L"GameOver"; }
    void Update(const Input& input, double /*dt*/) override;
    GameSceneState GetState() const override;
};
