#include "Source/DirectX/Camera.h"
#include "Source/DirectX/Input.h"
#include "Source/DirectX/PhysicsWorld.h"
#include <DirectXMath.h>
using namespace DirectX;

bool Camera::Initialize(float aspect, float fovDeg, float nearZ, float farZ)
{
    m_aspect = aspect;
    m_fov = XMConvertToRadians(fovDeg);
    m_nearZ = nearZ;
    m_farZ = farZ;
    return true;
}

XMMATRIX Camera::GetView() const
{
    XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR pos = XMLoadFloat3(&m_pos);
    XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
    XMVECTOR target = XMVectorAdd(pos, fwd);
    XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);
    return XMMatrixLookAtLH(pos, target, up);
}

XMMATRIX Camera::GetProj() const
{
    return XMMatrixPerspectiveFovLH(m_fov, m_aspect, m_nearZ, m_farZ);
}

void Camera::UpdateFree(const Input& input)
{
    XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
    XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1, 0, 0, 0), rot);
    XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);
    XMVECTOR pos = XMLoadFloat3(&m_pos);

    const float moveStep = MoveStep();
    const float rotStep = RotateStep();

    if (input.IsKey('W')) pos = XMVectorAdd(pos, XMVectorScale(fwd, moveStep));
    if (input.IsKey('S')) pos = XMVectorAdd(pos, XMVectorScale(fwd, -moveStep));
    if (input.IsKey('D')) pos = XMVectorAdd(pos, XMVectorScale(right, moveStep));
    if (input.IsKey('A')) pos = XMVectorAdd(pos, XMVectorScale(right, -moveStep));
    if (input.IsKey('E')) pos = XMVectorAdd(pos, XMVectorScale(up, moveStep));
    if (input.IsKey('Q')) pos = XMVectorAdd(pos, XMVectorScale(up, -moveStep));

    if (input.IsKey(VK_RIGHT)) m_yaw += rotStep;
    if (input.IsKey(VK_LEFT))  m_yaw -= rotStep;
    if (input.IsKey(VK_DOWN))  m_pitch += rotStep;
    if (input.IsKey(VK_UP))    m_pitch -= rotStep;

    const float kPitchMax = XMConvertToRadians(89.0f);
    if (m_pitch > kPitchMax) m_pitch = kPitchMax;
    if (m_pitch < -kPitchMax) m_pitch = -kPitchMax;

    XMStoreFloat3(&m_pos, pos);
}

void Camera::UpdateOrbitMouse(const Input& input, const PhysicsWorld* physics, const XMFLOAT3& targetPos)
{
    // ホイールで距離変更
    const int wheel = input.WheelDelta();
    if (wheel != 0)
    {
        m_orbitDistance -= 0.2f * (wheel / 120.0f);
    }

    // 左ドラッグで角度
    if (input.IsMouse(Input::MouseButton::Left))
    {
        POINT d = input.MouseDelta();
        const float sensYaw = RotateStep();
        const float sensPitch = RotateStep();
        m_orbitYaw += sensYaw * (d.x * 0.2f);
        m_orbitPitch += sensPitch * (d.y * 0.2f);
    }

    // クランプ
    m_orbitDistance = (std::max)(m_orbitMin, (std::min)(m_orbitMax, m_orbitDistance));
    m_orbitPitch = (std::max)(m_orbitPitchMin, (std::min)(m_orbitPitchMax, m_orbitPitch));

    // ターゲット基準の向き
    XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_orbitPitch, m_orbitYaw, 0.0f);
    XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
    XMVECTOR tgt = XMVectorSet(targetPos.x, targetPos.y + m_orbitHeight, targetPos.z, 1);

    // 望遠位置
    XMVECTOR desiredCamPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m_orbitDistance));

    // Raycast（障害物手前寄せ）は必要ならここで（現状は省略/既存互換）
    float hitFraction = 1.0f;
    if (physics)
    {
        // 既存の RaycastAABB を使った簡易手前寄せ（必要に応じて有効化）
        // RayHit hit = physics->RaycastAABB(tgt, desiredCamPos);
        // if (hit.hit) hitFraction = hit.fraction;
    }

    XMVECTOR camPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m_orbitDistance * hitFraction));
    XMStoreFloat3(&m_pos, camPos);

    // 内部角度を同期（View 一貫性）
    m_yaw = m_orbitYaw;
    m_pitch = m_orbitPitch;
}