#include "Quad.h"

struct QuadVertex
{
    XMFLOAT3 pos;  // 位置
    XMFLOAT2 uv;   // UV座標
};

Quad::Quad()
{
}

Quad::~Quad()
{
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_IndexBuffer)  m_IndexBuffer->Release();
}

bool Quad::Initialize(ID3D11Device* device)
{
    // ------------------------
    // 画面中央に表示する四角形
    // ------------------------
    QuadVertex vertices[] =
    {
        { XMFLOAT3(-0.5f,  0.5f, 0.0f), XMFLOAT2(0, 0) }, // 左上
        { XMFLOAT3(0.5f,  0.5f, 0.0f), XMFLOAT2(1, 0) }, // 右上
        { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT2(0, 1) }, // 左下
        { XMFLOAT3(0.5f, -0.5f, 0.0f), XMFLOAT2(1, 1) }, // 右下
    };

    uint32_t indices[] = { 0, 1, 2, 2, 1, 3 };

    // 頂点バッファ作成
    D3D11_BUFFER_DESC vbd{};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vinit{};
    vinit.pSysMem = vertices;

    device->CreateBuffer(&vbd, &vinit, &m_VertexBuffer);

    // インデックスバッファ作成
    D3D11_BUFFER_DESC ibd{};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(indices);
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA iinit{};
    iinit.pSysMem = indices;

    device->CreateBuffer(&ibd, &iinit, &m_IndexBuffer);

    return true;
}

void Quad::Draw(ID3D11DeviceContext* context)
{
    UINT stride = sizeof(QuadVertex);
    UINT offset = 0;

    context->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    context->IASetIndexBuffer(m_IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // シェーダー側で SRV をバインドする
    context->PSSetShaderResources(0, 1, &m_Texture->GetSRV());

    context->DrawIndexed(6, 0, 0);
}
