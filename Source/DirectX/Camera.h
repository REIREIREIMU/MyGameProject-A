#pragma once
#include <DirectXMath.h>

//==================================================
// Camera
// 役割：View/Proj 行列の生成＋カメラ操作（Free / TPS Orbit）を内包。
// 変更点：TPS の注視高さ（m_orbitHeight）を 1.5 → 1.1 に下げる。
//==================================================
class Input;        // 前方宣言
class PhysicsWorld; // 前方宣言

class Camera
{
public:
    Camera() = default;
    ~Camera() = default;

    bool Initialize(float aspect, float fovDeg = 60.0f, float nearZ = 0.1f, float farZ = 100.0f);
    DirectX::XMMATRIX GetView() const;
    DirectX::XMMATRIX GetProj() const;

    void SetPosition(const DirectX::XMFLOAT3& p) { m_pos = p; }
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

    void SetYawPitch(float yawRad, float pitchRad) { m_yaw = yawRad; m_pitch = pitchRad; }

    void SetMoveSpeed(float s) { m_moveSpeed = s; }
    void SetRotateSpeed(float s) { m_rotateSpeed = s; }
    float MoveSpeed()   const { return m_moveSpeed; }
    float RotateSpeed() const { return m_rotateSpeed; }
    float MoveStep()    const { return m_moveStep; }
    float RotateStep()  const { return m_rotateStep; }

    void SetAspect(float a) { m_aspect = a; }

    // 操作
    void UpdateFree(const Input& input);
    void UpdateOrbitMouse(const Input& input, const PhysicsWorld* physics, const DirectX::XMFLOAT3& targetPos);

private:
    // 姿勢
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;
    DirectX::XMFLOAT3 m_pos{ 0.0f, 0.0f, -2.0f };

    // 速度・ステップ
    float m_moveSpeed = 6.0f;
    float m_rotateSpeed = DirectX::XMConvertToRadians(180.0f);
    float m_moveStep = 0.02f;
    float m_rotateStep = DirectX::XMConvertToRadians(1.5f);

    // 投影
    float m_aspect = 1.5f;
    float m_fov = DirectX::XMConvertToRadians(60.0f);
    float m_nearZ = 0.1f;
    float m_farZ = 100.0f;

    // Orbit(TPS)
    float m_orbitDistance = 4.0f;
    float m_orbitMin = 1.0f;
    float m_orbitMax = 6.0f;
    float m_orbitYaw = 0.0f;
    float m_orbitPitch = DirectX::XMConvertToRadians(15.0f);
    float m_orbitPitchMin = DirectX::XMConvertToRadians(-30.0f);
    float m_orbitPitchMax = DirectX::XMConvertToRadians(60.0f);
    float m_orbitHeight = -0.5f; // ★以前の 1.5f から少し低く
};
