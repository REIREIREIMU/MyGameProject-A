#pragma once
#include <DirectXMath.h>

// プレイヤーの初期スポーン設定（Game側から自由に調整可能）
struct PlayerSpawnConfig {
    DirectX::XMFLOAT3 position{ 0.0f, 0.0f, 0.5f };
    DirectX::XMFLOAT3 scale{ 1.0f, 1.0f, 1.0f };
    float yawDeg = 0.0f; // モデルの初期Y回転（度）
};
