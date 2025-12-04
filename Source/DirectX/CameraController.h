#pragma once
#include <DirectXMath.h>
#include "Source/DirectX/Input.h"
#include "Source/DirectX/Camera.h"

//==================================================
// CameraController
// 役割：キーボード入力に応じて Camera の位置・向きを更新する補助クラス
// ・既存の Camera::Update(input) はレガシー互換としてそのまま残していますが、
//   責務分離のため「今後はこちらを使う」方針にすると保守が楽になります。
// ・移動キー: W/S/A/D/E/Q、回転キー: ←/→/↑/↓（既存と同じ）
//==================================================
class CameraController {
public:
    CameraController() = default;

    // 毎フレーム更新：入力に応じて位置・向きを更新し Camera に反映
    void Update(const Input& input, Camera& cam) {
        using namespace DirectX;

        // 現在の姿勢から前/右/上ベクトルを算出
        XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
        XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot); // 前
        XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1, 0, 0, 0), rot); // 右
        XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot); // 上
        XMVECTOR pos = XMLoadFloat3(&m_pos);

        const float moveStep = cam.MoveStep();
        const float rotStep = cam.RotateStep();

        // 平行移動（既存キー割り当てを維持）
        if (input.IsKey('W')) pos = XMVectorAdd(pos, XMVectorScale(fwd, moveStep));
        if (input.IsKey('S')) pos = XMVectorAdd(pos, XMVectorScale(fwd, -moveStep));
        if (input.IsKey('D')) pos = XMVectorAdd(pos, XMVectorScale(right, moveStep));
        if (input.IsKey('A')) pos = XMVectorAdd(pos, XMVectorScale(right, -moveStep));
        if (input.IsKey('E')) pos = XMVectorAdd(pos, XMVectorScale(up, moveStep));
        if (input.IsKey('Q')) pos = XMVectorAdd(pos, XMVectorScale(up, -moveStep));

        // 角度（矢印キー）
        if (input.IsKey(VK_RIGHT)) m_yaw += rotStep;
        if (input.IsKey(VK_LEFT))  m_yaw -= rotStep;
        if (input.IsKey(VK_DOWN))  m_pitch += rotStep;
        if (input.IsKey(VK_UP))    m_pitch -= rotStep;

        // ピッチのクランプ（上向き/下向き過ぎを防ぐ）
        const float kPitchMax = DirectX::XMConvertToRadians(89.0f);
        if (m_pitch > kPitchMax) m_pitch = kPitchMax;
        if (m_pitch < -kPitchMax) m_pitch = -kPitchMax;

        // Cameraへ反映
        XMStoreFloat3(&m_pos, pos);
        cam.SetPosition(m_pos);
        cam.SetYawPitch(m_yaw, m_pitch);
    }

private:
    // 位置・姿勢（初期値は既存Cameraの初期値と同等）
    DirectX::XMFLOAT3 m_pos{ 0.0f, 0.0f, -2.0f };
    float m_yaw{ 0.0f };
    float m_pitch{ 0.0f };
};