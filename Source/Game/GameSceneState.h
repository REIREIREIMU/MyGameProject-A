#pragma once
//==================================================
// GameSceneState
// 役割：現在のシーンがレンダリングへ渡す表示パラメータ
// ・clearColor: 背景色 RGBA
// ・rotate   : 回転の有無（デモ用）
// ・rotateSpeed: 回転速度（有効時のみ使用）
//==================================================
struct GameSceneState
{
    float clearColor[4]{ 0.0f, 0.0f, 0.0f, 1.0f };
    bool  rotate{ false };
    float rotateSpeed{ 0.0f };
};
