#pragma once
#include <DirectXMath.h>
#include "Source/DirectX/Input.h"
#include "Source/DirectX/Camera.h"
#include "Source/DirectX/PhysicsWorld.h"

//==================================================
// CameraController
// 役割：キーボード入力に応じて Camera の位置・向きを更新する統合クラス
//  - FreeFly：W/S/A/D/E/Q 移動、矢印キーで回転
//  - Orbit：TPS 視点（ターゲット追従＋障害物手前寄せ Raycast）
//   ※ 旧 OrbitChaseCamera の機能を本クラスへ統合
//==================================================
class CameraController
{
public:
    CameraController() = default;

    // FreeFly（従来の自由視点）
    void UpdateFree(const Input& input, Camera& cam)
    {
        using namespace DirectX;
        // 現在の姿勢から方向ベクトル
        XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitchFree, m_yawFree, 0.0f);
        XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
        XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1, 0, 0, 0), rot);
        XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);
        XMVECTOR pos = XMLoadFloat3(&m_posFree);

        const float moveStep = cam.MoveStep();
        const float rotStep = cam.RotateStep();

        // 平行移動
        if (input.IsKey('W')) pos = XMVectorAdd(pos, XMVectorScale(fwd, moveStep));
        if (input.IsKey('S')) pos = XMVectorAdd(pos, XMVectorScale(fwd, -moveStep));
        if (input.IsKey('D')) pos = XMVectorAdd(pos, XMVectorScale(right, moveStep));
        if (input.IsKey('A')) pos = XMVectorAdd(pos, XMVectorScale(right, -moveStep));
        if (input.IsKey('E')) pos = XMVectorAdd(pos, XMVectorScale(up, moveStep));
        if (input.IsKey('Q')) pos = XMVectorAdd(pos, XMVectorScale(up, -moveStep));

        // 角度（矢印キー）
        if (input.IsKey(VK_RIGHT)) m_yawFree += rotStep;
        if (input.IsKey(VK_LEFT))  m_yawFree -= rotStep;
        if (input.IsKey(VK_DOWN))  m_pitchFree += rotStep;
        if (input.IsKey(VK_UP))    m_pitchFree -= rotStep;

        // Pitch をクランプ
        const float kPitchMax = DirectX::XMConvertToRadians(89.0f);
        if (m_pitchFree > kPitchMax) m_pitchFree = kPitchMax;
        if (m_pitchFree < -kPitchMax) m_pitchFree = -kPitchMax;

        // Camera へ反映
        DirectX::XMFLOAT3 pf;
        XMStoreFloat3(&pf, pos);
        m_posFree = pf;

        cam.SetPosition(pf);
        cam.SetYawPitch(m_yawFree, m_pitchFree);
    }

    // Orbit（TPS 視点）：ターゲット追従＋Raycast で手前寄せ
    void UpdateOrbitMouse(const Input& input,
                          const PhysicsWorld* physics,
                          Camera& cam,
                          const DirectX::XMFLOAT3& targetPos)
    {
        using namespace DirectX;

        // 入力：ホイールで距離を増減（1ノッチ=120、スケールは適宜調整）
        const int wheel = input.WheelDelta();
        if (wheel != 0)
        {
            // 1ノッチで ±0.2f
            m_distance -= 0.2f * (wheel / 120.0f);

            // （RenderFrame の最後で Input 側の wheel を 0 に戻す運用でもOK）
        }

        // 入力：左クリック＋ドラッグで角度（Yaw/Pitch）
        if (input.IsMouse(Input::MouseButton::Left))
        {
            POINT d = input.MouseDelta();
            const float sensYaw = cam.RotateStep(); // 既存の回転ステップを感度に再利用
            const float sensPitch = cam.RotateStep();

            m_yaw   += sensYaw   * (d.x * 0.2f); // スケールは適宜調整
            m_pitch += sensPitch * (d.y * 0.2f);
        }
        else if(!input.IsMouse(Input::MouseButton::Left))
        {
            m_yaw   += 0.0f; // スケールは適宜調整
            m_pitch += 0.0f;
        }

        // クランプ
        m_distance = (std::max)(m_minDistance, (std::min)(m_maxDistance, m_distance));
        m_pitch    = (std::max)(m_pitchMin,    (std::min)(m_pitchMax,    m_pitch));

        // ターゲット基準の方向ベクトル
        XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
        XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
        XMVECTOR tgt = XMVectorSet(targetPos.x, targetPos.y + m_heightOffset, targetPos.z, 1);

        // 望遠位置（ターゲット背後へ距離分）
        XMVECTOR desiredCamPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m_distance));

        // Raycast（ターゲット→カメラ望遠位置）で手前寄せ
        float hitFraction = 1.0f;
        if (physics)
        {
            RayHit hit = physics->RaycastAABB(tgt, desiredCamPos);
            if (hit.hit) hitFraction = hit.fraction;
        }

        XMVECTOR camPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m_distance * hitFraction));
        XMFLOAT3 camPosF; XMStoreFloat3(&camPosF, camPos);

        cam.SetPosition(camPosF);
        cam.SetYawPitch(m_yaw, m_pitch);
    }

private:
    // FreeFly 管理用（Camera の初期値に準拠）
    DirectX::XMFLOAT3 m_posFree{ 0.0f, 0.0f, -2.0f };
    float m_yawFree = 0.0f;
    float m_pitchFree = 0.0f;

    // Orbit 管理用（旧 OrbitChaseCamera を統合）
    float m_distance = 3.0f;
    float m_minDistance = 1.0f;
    float m_maxDistance = 6.0f;
    float m_yaw = 0.0f;
    float m_pitch = DirectX::XMConvertToRadians(15.0f);
    float m_pitchMin = DirectX::XMConvertToRadians(-30.0f);
    float m_pitchMax = DirectX::XMConvertToRadians(60.0f);
    float m_heightOffset = 1.5f;
};
