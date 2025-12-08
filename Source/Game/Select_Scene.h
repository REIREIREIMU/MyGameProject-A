#pragma once
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
//==================================================
// Select_Scene（セレクト）
// 役割：ステージ/キャラ選択の仮画面。Enter で Play へ、Backspace で Title へ。
// 表示：やや明るい背景、回転あり（ゆっくり）。
//==================================================
class Select_Scene : public GameSceneBase
{
public:
    const wchar_t* Name() const override { return L"Select"; }
    void Update(const Input& input, double /*dt*/) override;
    GameSceneState GetState() const override;
};
