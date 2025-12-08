#include "Source/DirectX/GameObject.h"
using namespace DirectX;

bool GameObject::Initialize(Model* model)
{
    if (!model) return false;
    m_model = model;
    m_enabled = true;
    m_angleDegZ = 0.0f;
    m_layer = 0;
    m_tag.clear();
    return true;
}

void GameObject::SetPosition(const XMFLOAT3& p)
{
    if (m_model) m_model->SetPosition(p);
}

void GameObject::SetRotationEuler(const XMFLOAT3& rDegXYZ)
{
    if (m_model) m_model->SetRotationEuler(rDegXYZ);
    // 角度蓄積も同期（Zのみ）
    m_angleDegZ = rDegXYZ.z;
}

void GameObject::SetScale(const XMFLOAT3& s)
{
    if (m_model) m_model->SetScale(s);
}

void GameObject::AddRotationZRad(float rad)
{
    m_angleDegZ += XMConvertToDegrees(rad);
    if (m_model)
        m_model->SetRotationEuler({ 0.0f, 0.0f, m_angleDegZ });
}

void GameObject::AddRotationZDeg(float deg)
{
    m_angleDegZ += deg;
    if (m_model)
        m_model->SetRotationEuler({ 0.0f, 0.0f, m_angleDegZ });
}

void GameObject::Update(const Input& /*input*/, float /*deltaTime*/)
{
    // 必要なら入力に応じた移動/回転/スケール変更などをここに追加
    // 例：キーで位置変更・ボタンで拡大など
}

void GameObject::Render(ID3D11DeviceContext* ctx, const Camera& cam)
{
    if (!m_enabled || !m_model) return;
    m_model->Render(ctx, cam);
}
