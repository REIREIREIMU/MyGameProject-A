#include "Source/DirectX/TransformCB.h"

//==================================================
// TransformCB 実装
// ・Update：HLSL側（列メジャー行列）に合わせるため転置して送る
//==================================================

bool TransformCB::Initialize(ID3D11Device* device)
{
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(CBData); // 64 バイト
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;

    HRESULT hr = device->CreateBuffer(&cbd, nullptr, &m_cb);
    return SUCCEEDED(hr) && (m_cb != nullptr);
}

void TransformCB::Update(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX& wvp)
{
    CBData data;
    // HLSL（列メジャー）に合わせるため、CPU側で転置してから格納
    DirectX::XMStoreFloat4x4(&data.wvp, DirectX::XMMatrixTranspose(wvp));
    ctx->UpdateSubresource(m_cb, 0, nullptr, &data, 0, 0);
}

void TransformCB::BindVS(ID3D11DeviceContext* ctx)
{
    // VS の b0 にセット
    ctx->VSSetConstantBuffers(0, 1, &m_cb);
}

void TransformCB::Release()
{
    if (m_cb) { m_cb->Release(); m_cb = nullptr; }
}
