#include "TransformCB.h"

//定数バッファを作成
bool TransformCB::Initialize(ID3D11Device* device)
{
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(CBData);                //64バイト
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;

    HRESULT hr = device->CreateBuffer(&cbd, nullptr, &m_cb);
    return SUCCEEDED(hr) && (m_cb != nullptr);
}

//WVP行列を転置して
void TransformCB::Update(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX& wvp)
{
    CBData data;
    DirectX::XMStoreFloat4x4(&data.wvp, DirectX::XMMatrixTranspose(wvp)); //転置して格納
    ctx->UpdateSubresource(m_cb, 0, nullptr, &data, 0, 0);
}

//VSへ定数バッファをセット（b0）
void TransformCB::BindVS(ID3D11DeviceContext* ctx)
{
    ctx->VSSetConstantBuffers(0, 1, &m_cb); //b0にセット
}

void TransformCB::Release()
{
    if (m_cb) { m_cb->Release(); m_cb = nullptr; }
}
