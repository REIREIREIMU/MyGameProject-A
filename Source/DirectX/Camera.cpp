#include "Source/DirectX/Camera.h"
using namespace DirectX;

//==================================================
// Camera 実装
// ・Initialize：アスペクト比や投影パラメータを設定
// ・GetView/GetProj：行列取得（入力制御は行わない）
//==================================================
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
    // 現在の姿勢から LookAt を構築
    XMMATRIX rot = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR pos = XMLoadFloat3(&m_pos);
    XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);
    XMVECTOR target = XMVectorAdd(pos, fwd);
    XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);
    return XMMatrixLookAtLH(pos, target, up);
}

XMMATRIX Camera::GetProj() const
{
    // 透視投影（FOV, Aspect, Near/Far）
    return XMMatrixPerspectiveFovLH(m_fov, m_aspect, m_nearZ, m_farZ);
}
