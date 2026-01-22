#include "Source/DirectX/TransformCB.h"
//==================================================
// TransformCB 実装
// ・Update：HLSL（列メジャー行列）に合わせ、CPU側で転置してから格納
//==================================================
bool TransformCB::Initialize(ID3D11Device* device)
{
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(CBData); // 2 * float4x4 (128 bytes)
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;
    HRESULT hr = device->CreateBuffer(&cbd, nullptr, &m_cb);
    return SUCCEEDED(hr) && (m_cb != nullptr);
}

void TransformCB::Update(ID3D11DeviceContext* ctx,
    const DirectX::XMMATRIX& wvp,
    const DirectX::XMMATRIX& world)
{
    CBData data;
    DirectX::XMStoreFloat4x4(&data.wvp, DirectX::XMMatrixTranspose(wvp));
    DirectX::XMStoreFloat4x4(&data.world, DirectX::XMMatrixTranspose(world));
    ctx->UpdateSubresource(m_cb, 0, nullptr, &data, 0, 0);
}

void TransformCB::BindVS(ID3D11DeviceContext* ctx)
{
    ctx->VSSetConstantBuffers(0, 1, &m_cb); // b0
}

void TransformCB::Release()
{
    if (m_cb) { m_cb->Release(); m_cb = nullptr; }
}
