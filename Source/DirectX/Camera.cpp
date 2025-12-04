#include "Source/DirectX/Camera.h"
using namespace DirectX;

//==================================================
// Camera 実装
// ・Initialize：アスペクト比や投影パラメータを設定
// ・Update：レガシー互換（入力に応じた位置/向きの更新）
// ・GetView/GetProj：行列取得
//==================================================

// アスペクト比や投影パラメータを設定
bool Camera::Initialize(float aspect, float fovDeg, float nearZ, float farZ)
{
    m_aspect = aspect;
    m_fov = XMConvertToRadians(fovDeg);
    m_nearZ = nearZ;
    m_farZ = farZ;
    // 初期位置は (0,0,-2)、初期向きは原点(0,0,0)を見る想定（yaw=0, pitch=0）
    return true;
}

void Camera::Update(const Input& input, float dt)
{
    // 現在の姿勢から前/右/上ベクトルを算出
    using namespace DirectX;
    XMMATRIX rot   = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR fwd   = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot); // 前
    XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1, 0, 0, 0), rot); // 右
    XMVECTOR up    = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot); // 上
    XMVECTOR pos   = XMLoadFloat3(&m_pos);

    // 平行移動（ローカル軸）
    const float move = m_moveSpeed * dt;
    if (input.IsKey('W')) pos = XMVectorAdd(pos, XMVectorScale(fwd,   move)); // 前進
    if (input.IsKey('S')) pos = XMVectorAdd(pos, XMVectorScale(fwd,  -move)); // 後退
    if (input.IsKey('D')) pos = XMVectorAdd(pos, XMVectorScale(right, move)); // 右
    if (input.IsKey('A')) pos = XMVectorAdd(pos, XMVectorScale(right,-move)); // 左
    if (input.IsKey('E')) pos = XMVectorAdd(pos, XMVectorScale(up,    move)); // 上
    if (input.IsKey('Q')) pos = XMVectorAdd(pos, XMVectorScale(up,   -move)); // 下

    // 角度（ヨー/ピッチ）
    const float rotStep = m_rotateSpeed * dt;
    if (input.IsKey(VK_RIGHT)) m_yaw   += rotStep; // 右へ回転
    if (input.IsKey(VK_LEFT))  m_yaw   -= rotStep; // 左へ回転
    if (input.IsKey(VK_DOWN))  m_pitch += rotStep; // 下を見る
    if (input.IsKey(VK_UP))    m_pitch -= rotStep; // 上を見る

    // ピッチのクランプ（上/下の見過ぎ防止）
    const float kPitchMax = XMConvertToRadians(89.0f);
    if (m_pitch > kPitchMax) m_pitch = kPitchMax;
    if (m_pitch < -kPitchMax) m_pitch = -kPitchMax;

    XMStoreFloat3(&m_pos, pos);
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
