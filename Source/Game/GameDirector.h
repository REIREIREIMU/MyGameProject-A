#pragma once
#include "Source/Game/GameSceneManager.h"
#include "Source/Game/GameSceneID.h"
#include "Source/Game/GameSceneState.h"
#include "Source/DirectX/Input.h"
//==================================================
// GameDirector（遷移制御ヘルパー）
// 役割：キー入力に応じて GameSceneManager::SwitchTo を呼ぶデフォルト実装
// ・Title    : Enter→Select
// ・Select   : Enter→Play, Backspace('B')→Title
// ・Play     : 'C'→Clear, 'O'→GameOver, 'B'→Select
// ・Clear    : Enter→Title, 'B'→Select
// ・GameOver : Enter→Title
//==================================================
class GameDirector
{
public:
    void ApplyTransitions(const Input& input, GameSceneManager& gsm)
    {
        switch (gsm.GetCurrent())
        {
        case GameSceneID::Title:
            if (input.IsKeyUp(VK_RETURN)) gsm.SwitchTo(GameSceneID::Select);
            break;
        case GameSceneID::Select:
            if (input.IsKeyUp(VK_RETURN)) gsm.SwitchTo(GameSceneID::Play);
            if (input.IsKeyUp(VK_BACK) || input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Title);
            break;
        case GameSceneID::Play:
            if (input.IsKeyUp('C')) gsm.SwitchTo(GameSceneID::Clear);
            if (input.IsKeyUp('O')) gsm.SwitchTo(GameSceneID::GameOver);
            if (input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Select);
            break;
        case GameSceneID::Clear:
            if (input.IsKeyUp(VK_RETURN)) gsm.SwitchTo(GameSceneID::Title);
            if (input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Select);
            break;
        case GameSceneID::GameOver:
            if (input.IsKeyUp(VK_RETURN)) gsm.SwitchTo(GameSceneID::Title);
            break;
        }
    }
};
