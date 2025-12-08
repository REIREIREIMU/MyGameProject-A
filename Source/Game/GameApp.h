#pragma once
#include "GameDirector.h"
#include "Source/Game/GameSceneManager.h"
#include "Source/DirectX/SimpleHUD.h"
//==================================================
// GameApp（ゲーム側最小統合）
// 役割：GameSceneManager + GameDirector + HUD を束ね、
//       毎フレームの遷移と HUD 表示テキストを管理。
//==================================================
class GameApp
{
public:
    bool Initialize() { return m_gsm.Initialize(); }
    void Update(const Input& input, double dt)
    {
        m_gsm.Update(input, dt);
        m_director.ApplyTransitions(input, m_gsm);
    }
    const GameSceneManager& Scene() const { return m_gsm; }
    GameSceneManager& Scene() { return m_gsm; }
private:
    GameSceneManager m_gsm;
    GameDirector     m_director;
};
