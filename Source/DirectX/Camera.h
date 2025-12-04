#pragma once
#include <DirectXMath.h>
#include "Source/DirectX/Input.h"

//==================================================
// Camera
// 役割：View/Proj 行列の計算（位置・向き・投影パラメータ）
// ・既存の Update(input) はレガシー互換として残します
// ・今後は Source/Game/CameraController.h を使うと、責務分離で保守が楽です
//==================================================
class Camera
{
public:
    Camera() = default;
    ~Camera() = default;

    // 初期化：FOV/Aspect/Near/Far を設定
    bool Initialize(float aspect,
        float fovDeg = 60.0f,
        float nearZ = 0.1f,
        float farZ = 100.0f);

    // レガシー互換：入力に応じてカメラ更新（W/S/A/D/E/Q移動、←/→/↑/↓回転）
    //  ※今後は CameraController を推奨
    void Update(const Input& input, float deltaTime);

    // 行列取得
    DirectX::XMMATRIX GetView() const;
    DirectX::XMMATRIX GetProj() const;

    // 位置の設定/取得
    void SetPosition(const DirectX::XMFLOAT3& p) { m_pos = p; }
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

    // 姿勢の設定（Yaw/Pitch を外部から直接設定）
    void SetYawPitch(float yawRad, float pitchRad) { m_yaw = yawRad; m_pitch = pitchRad; }

    // 移動/回転ステップ（CameraController が参照）
    float MoveStep()   const { return m_moveStep; }
    float RotateStep() const { return m_rotateStep; }

private:
    // 姿勢（ラジアン）：Yaw(Y軸回り), Pitch(X軸回り)
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;

    // 位置（初期：原点の少し手前）
    DirectX::XMFLOAT3 m_pos{ 0.0f, 0.0f, -2.0f };

    // 速度（秒あたり）
    float m_moveSpeed = 6.0f;                                    // m/s   (2.0f)
    float m_rotateSpeed = DirectX::XMConvertToRadians(180.0f);   // rad/s (90.0f)

    // フレームあたりの移動量/回転量（簡易：フレーム依存）
    float m_moveStep = 0.02f;                                 // 移動ステップ
    float m_rotateStep = DirectX::XMConvertToRadians(1.5f);   // 回転ステップ

    // 透視投影パラメータ
    float m_aspect = 1.5f;
    float m_fov = DirectX::XMConvertToRadians(60.0f);
    float m_nearZ = 0.1f;
    float m_farZ = 100.0f;
};
