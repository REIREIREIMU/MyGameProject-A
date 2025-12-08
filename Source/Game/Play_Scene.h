#pragma once
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
//==================================================
// Play_Scene（プレイ）
// 役割：実際のゲームプレイ。'C' で Clear、'O' で GameOver、'B' で Select。
// 表示：緑系背景、回転あり（中程度）。
//==================================================
class Play_Scene : public GameSceneBase
{
public:
    const wchar_t* Name() const override { return L"Play"; }
    void Update(const Input& input, double dt) override;
    GameSceneState GetState() const override;
private:
    double m_time{ 0.0 };
};
