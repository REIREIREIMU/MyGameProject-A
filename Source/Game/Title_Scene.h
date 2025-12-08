#pragma once
#include "Source/Game/GameSceneBase.h"
#include "Source/Game/GameSceneState.h"
#include "Source/Game/GameSceneID.h"
//==================================================
// Scene_Title（タイトル）
// 役割：最初の画面。Enter で Select へ、ESC で終了（任意）。
// 表示：暗め背景、回転なし。
//==================================================
class Scene_Title : public GameSceneBase
{
public:
    const wchar_t* Name() const override { return L"Title"; }
    void OnEnter() override {}
    void Update(const Input& input, double /*dt*/) override;
    GameSceneState GetState() const override;
};
