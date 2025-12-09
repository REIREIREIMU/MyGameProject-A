#pragma once
//==================================================
// GameSceneState
// 役割：現在のシーンがレンダリング／更新へ渡す「表示・変換」パラメータ
// ・clearColor   : 背景色 RGBA
//
// ・rotateEnable : 各軸の回転 ON/OFF       （index 0:X, 1:Y, 2:Z）
// ・rotateSpeed3 : 各軸の回転速度 (rad/s)  （index 0:X, 1:Y, 2:Z）
//
// ・scaleEnable  : 各軸の拡大縮小 ON/OFF   （index 0:X, 1:Y, 2:Z）
// ・scaleRate3   : 各軸のスケール変化率(/s)（正で拡大・負で縮小）
//
// ・moveEnable   : 各軸の移動 ON/OFF       （index 0:X, 1:Y, 2:Z）
// ・moveSpeed3   : 各軸の移動速度 (unit/s) （ワールド座標系の単位/秒）
// 
//==================================================
struct GameSceneState
{
    // 背景色（RGBA）
    float clearColor[4]{ 0.0f, 0.0f, 0.0f, 1.0f };

    // 回転（XYZ）
    bool  rotateEnable[3]{ false, false, false };  // X, Y, Z の順
    float rotateSpeed3[3]{ 0.0f, 0.0f, 0.0f };     // rad/s

    // 拡大縮小（XYZ）
    bool  scaleEnable[3]{ false, false, false };   // X, Y, Z の順
    float scaleRate3[3]{ 0.0f, 0.0f, 0.0f };      // 1.0/秒の増減レート

    // 平行移動（XYZ）
    bool  moveEnable[3]{ false, false, false };   // X, Y, Z の順
    float moveSpeed3[3]{ 0.0f, 0.0f, 0.0f };      // 単位/秒
};
