#pragma once
#include <DirectXMath.h>

//==================================================
// Camera
// 役割：View/Proj 行列の計算（位置・向き・投影パラメータ）
//  - 入力制御は CameraController に完全委譲（ここでは行列と姿勢のみ）
//  - MoveStep/RotateStep はカメラ操作の基本単位（Controller が参照）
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

    // 行列取得
    DirectX::XMMATRIX GetView() const;
    DirectX::XMMATRIX GetProj() const;

    // 姿勢・位置の設定/取得
    void SetPosition(const DirectX::XMFLOAT3& p) { m_pos = p; }
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

    // 外部（Controller）から Yaw/Pitch を設定
    void SetYawPitch(float yawRad, float pitchRad) { m_yaw = yawRad; m_pitch = pitchRad; }

    // カメラ操作のステップ量（Controller が参照）
    float MoveStep()   const { return m_moveStep; }
    float RotateStep() const { return m_rotateStep; }

    // 操作速度（秒あたり）：必要なら Controller から調整可
    void SetMoveSpeed(float s) { m_moveSpeed = s; }
    void SetRotateSpeed(float s) { m_rotateSpeed = s; }
    float MoveSpeed()   const { return m_moveSpeed; }
    float RotateSpeed() const { return m_rotateSpeed; }

    // 投影パラメータ
    void SetAspect(float a) { m_aspect = a; }

private:
    // 姿勢：Yaw(Y軸回り), Pitch(X軸回り)
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;

    // 位置（初期：原点の少し手前）
    DirectX::XMFLOAT3 m_pos{ 0.0f, 0.0f, -2.0f };

    // 速度（秒あたり）
    float m_moveSpeed = 6.0f;                                // m/s
    float m_rotateSpeed = DirectX::XMConvertToRadians(180.0f); // rad/s

    // フレームあたりの移動/回転量（簡易：フレーム依存）
    float m_moveStep = 0.02f;
    float m_rotateStep = DirectX::XMConvertToRadians(1.5f);

    // 透視投影パラメータ
    float m_aspect = 1.5f;
    float m_fov = DirectX::XMConvertToRadians(60.0f);
    float m_nearZ = 0.1f;
    float m_farZ = 100.0f;
};
