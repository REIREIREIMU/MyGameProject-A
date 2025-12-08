#pragma once
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
//==================================================
// Clear_Scene（クリア）
// 役割：ステージクリア画面。Enter で Titleへ、'B' で Select へ。
// 表示：暖色系背景、回転なし。
//==================================================
class Clear_Scene : public GameSceneBase
{
public:
    const wchar_t* Name() const override { return L"Clear"; }
    void Update(const Input& input, double /*dt*/) override;
    GameSceneState GetState() const override;
};
