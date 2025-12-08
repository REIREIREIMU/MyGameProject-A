#include "Source/DirectX/SkinnedModel.h"
#include "Source/DirectX/Texture.h"
#include <wrl/client.h>
using namespace DirectX;

bool SkinnedModel::Initialize(ID3D11Device* device, SkinShader* shader, TransformCB* tcb, BonesCB* bcb)
{
    if (!device || !shader || !tcb || !bcb) return false;
    m_shader = shader; m_tcb = tcb; m_bcb = bcb;
    return true;
}

bool SkinnedModel::LoadSkinnedFBX(ID3D11Device* device, const wchar_t* fbxPath)
{
    // TODO: 実 FBX からスキン頂点を生成
    // 現在はダミー前提のため false を返す
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    if (vertices.empty() || indices.empty()) return false;

    // VB
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = (UINT)(vertices.size() * sizeof(Vertex));
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{ vertices.data(), 0, 0 };
        if (FAILED(device->CreateBuffer(&bd, &init, &m_vb))) return false;
    }
    // IB
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = (UINT)(indices.size() * sizeof(uint32_t));
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{ indices.data(), 0, 0 };
        if (FAILED(device->CreateBuffer(&bd, &init, &m_ib))) return false;
    }
    m_indexCount = (UINT)indices.size();
    return true;
}

void SkinnedModel::SetTexture(Texture* texMgr, int activeIndex)
{
    m_texMgr = texMgr; m_texIndex = activeIndex;
}

void SkinnedModel::SetPosition(const XMFLOAT3& p) { m_pos = p; }

XMMATRIX SkinnedModel::BuildWorld() const
{
    XMMATRIX T = XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
    XMMATRIX Rx = XMMatrixRotationX(XMConvertToRadians(m_rotDeg.x));
    XMMATRIX Ry = XMMatrixRotationY(XMConvertToRadians(m_rotDeg.y));
    XMMATRIX Rz = XMMatrixRotationZ(XMConvertToRadians(m_rotDeg.z));
    XMMATRIX S = XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
    return S * (Rz * Ry * Rx) * T;
}

void SkinnedModel::Render(ID3D11DeviceContext* ctx,
    const XMMATRIX& view,
    const XMMATRIX& proj,
    const XMMATRIX* boneMatrices,
    int boneCount)
{
    if (!ctx || !m_shader || !m_tcb || !m_bcb || !m_vb || !m_ib) return;

    m_shader->Set(ctx); // VS/PS/InputLayout をセット
    // WVP + World
    XMMATRIX world = BuildWorld();
    XMMATRIX wvp = world * view * proj;
    m_tcb->Update(ctx, wvp, world);
    m_tcb->BindVS(ctx); // b0 

    // Bones
    m_bcb->Update(ctx, boneMatrices, boneCount);
    m_bcb->BindVS(ctx); // b2
    // テクスチャ
    if (m_texMgr && m_texIndex >= 0)
    {
        const_cast<Texture*>(m_texMgr)->SetActive(m_texIndex);
        m_texMgr->BindPS(ctx, 0);
    }

    // バインド＆描画
    UINT stride = sizeof(Vertex), offset = 0;
    ctx->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    ctx->IASetIndexBuffer(m_ib, DXGI_FORMAT_R32_UINT, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->DrawIndexed(m_indexCount, 0, 0);
}

void SkinnedModel::Release()
{
    if (m_vb) { m_vb->Release(); m_vb = nullptr; }
    if (m_ib) { m_ib->Release(); m_ib = nullptr; }
    m_indexCount = 0;
    m_shader = nullptr; m_tcb = nullptr; m_bcb = nullptr;
    m_texMgr = nullptr; m_texIndex = -1;
}
