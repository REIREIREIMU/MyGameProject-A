#include "Source/DirectX/BonesCB.h"
using namespace DirectX;

bool BonesCB::Initialize(ID3D11Device* device, int maxBones)
{
    m_capacity = (maxBones <= 64) ? maxBones : 64;
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(CBData);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(device->CreateBuffer(&bd, nullptr, &m_cb)) && (m_cb != nullptr);
}

void BonesCB::Update(ID3D11DeviceContext* ctx, const XMMATRIX* bones, int count)
{
    CBData data{};
    int n = (count <= m_capacity) ? count : m_capacity;
    for (int i = 0; i < n; ++i)
    {
        XMStoreFloat4x4(&data.palette[i], XMMatrixTranspose(bones[i])); // HLSL —ñƒƒWƒƒ[‚É‡‚í‚¹‚Ä“]’u
    }
    ctx->UpdateSubresource(m_cb, 0, nullptr, &data, 0, 0);
}

void BonesCB::BindVS(ID3D11DeviceContext* ctx)
{
    ctx->VSSetConstantBuffers(2, 1, &m_cb); // b2
}

void BonesCB::Release()
{
    if (m_cb) { m_cb->Release(); m_cb = nullptr; }
}
