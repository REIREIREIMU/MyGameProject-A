#include "Source/DirectX/Quad.h"
using namespace DirectX;

//==================================================
// Quad 実装
// ・矩形の4頂点＋インデックス（2つの三角形）
// ・IAステージにVB/IBをセットし、トポロジをTRIANGLELISTで描画
//==================================================

bool Quad::Initialize(ID3D11Device* device)
{
    // 矩形の4頂点
    Vertex vertices[] = {
        { XMFLOAT3(-0.5f,  0.5f, 0.0f), XMFLOAT2(0.0f, 0.0f) }, // 左上
        { XMFLOAT3( 0.5f,  0.5f, 0.0f), XMFLOAT2(1.0f, 0.0f) }, // 右上
        { XMFLOAT3( 0.5f, -0.5f, 0.0f), XMFLOAT2(1.0f, 1.0f) }, // 右下
        { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT2(0.0f, 1.0f) }, // 左下
    };
    uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };

    // 頂点バッファ
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = { vertices, 0, 0 };
    HRESULT hr = device->CreateBuffer(&vbd, &vinit, &m_vb);
    if (FAILED(hr) || !m_vb) return false;

    // インデックスバッファ
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(indices);
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA iinit = { indices, 0, 0 };
    hr = device->CreateBuffer(&ibd, &iinit, &m_ib);
    return SUCCEEDED(hr) && (m_ib != nullptr);
}

void Quad::Bind(ID3D11DeviceContext* ctx) const
{
    // IAステージにVB/IBをセット
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    ctx->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    ctx->IASetIndexBuffer(m_ib, DXGI_FORMAT_R16_UINT, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void Quad::Draw(ID3D11DeviceContext* ctx) const
{
    // 2つの三角形（6インデックス）を描画
    ctx->DrawIndexed(6, 0, 0);
}

void Quad::Release()
{
    if (m_vb) { m_vb->Release(); m_vb = nullptr; }
    if (m_ib) { m_ib->Release(); m_ib = nullptr; }
}
