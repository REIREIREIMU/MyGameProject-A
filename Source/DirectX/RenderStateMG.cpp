#include "Source/DirectX/RenderStateMG.h"

//==================================================
// RenderStateMG 実装
// ・各ステートを生成し、簡易APIでバインド
//==================================================
bool RenderStateMG::Initialize(ID3D11Device* device)
{
    if (!device) return false;

    // 深度ステート（深度有効／書き込みあり／LESS）
    {
        D3D11_DEPTH_STENCIL_DESC dsd{};
        dsd.DepthEnable = TRUE;
        dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        dsd.DepthFunc = D3D11_COMPARISON_LESS;
        dsd.StencilEnable = FALSE;
        if (FAILED(device->CreateDepthStencilState(&dsd, &m_dssDefault))) return false;
    }

    // ラスタライザ（裏面カリング／SOLID）
    {
        D3D11_RASTERIZER_DESC rsd{};
        rsd.FillMode = D3D11_FILL_SOLID;
        rsd.CullMode = D3D11_CULL_BACK;
        rsd.DepthClipEnable = TRUE; // クリップ有効
        if (FAILED(device->CreateRasterizerState(&rsd, &m_rsSolidBack))) return false;
    }
    // ワイヤフレーム
    {
        D3D11_RASTERIZER_DESC rsd{};
        rsd.FillMode = D3D11_FILL_WIREFRAME;
        rsd.CullMode = D3D11_CULL_NONE;
        rsd.DepthClipEnable = TRUE;
        if (FAILED(device->CreateRasterizerState(&rsd, &m_rsWireframe))) return false;
    }

    // ブレンド（不透明）
    {
        D3D11_BLEND_DESC bd{};
        bd.AlphaToCoverageEnable = FALSE;
        bd.IndependentBlendEnable = FALSE;
        auto& rt = bd.RenderTarget[0];
        rt.BlendEnable = FALSE;
        rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device->CreateBlendState(&bd, &m_bsOpaque))) return false;
    }
    // ブレンド（アルファ）
    {
        D3D11_BLEND_DESC bd{};
        bd.AlphaToCoverageEnable = FALSE;
        bd.IndependentBlendEnable = FALSE;
        auto& rt = bd.RenderTarget[0];
        rt.BlendEnable = TRUE;
        rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        rt.BlendOp = D3D11_BLEND_OP_ADD;
        rt.SrcBlendAlpha = D3D11_BLEND_ONE;
        rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device->CreateBlendState(&bd, &m_bsAlpha))) return false;
    }

    return true;
}

void RenderStateMG::BindDefaultOpaque(ID3D11DeviceContext* ctx)
{
    if (!ctx) return;
    ctx->OMSetDepthStencilState(m_dssDefault, 0);
    FLOAT blendFactor[4] = { 0,0,0,0 };
    ctx->OMSetBlendState(m_bsOpaque, blendFactor, 0xFFFFFFFF);
    ctx->RSSetState(m_rsSolidBack);
}

void RenderStateMG::BindAlphaBlend(ID3D11DeviceContext* ctx)
{
    if (!ctx) return;
    ctx->OMSetDepthStencilState(m_dssDefault, 0);
    FLOAT blendFactor[4] = { 0,0,0,0 };
    ctx->OMSetBlendState(m_bsAlpha, blendFactor, 0xFFFFFFFF);
    ctx->RSSetState(m_rsSolidBack);
}

void RenderStateMG::BindWireframe(ID3D11DeviceContext* ctx)
{
    if (!ctx) return;
    ctx->OMSetDepthStencilState(m_dssDefault, 0);
    FLOAT blendFactor[4] = { 0,0,0,0 };
    ctx->OMSetBlendState(m_bsOpaque, blendFactor, 0xFFFFFFFF);
    ctx->RSSetState(m_rsWireframe);
}

void RenderStateMG::Release()
{
    if (m_dssDefault) { m_dssDefault->Release(); m_dssDefault = nullptr; }
    if (m_rsSolidBack) { m_rsSolidBack->Release(); m_rsSolidBack = nullptr; }
    if (m_rsWireframe) { m_rsWireframe->Release(); m_rsWireframe = nullptr; }
    if (m_bsOpaque) { m_bsOpaque->Release(); m_bsOpaque = nullptr; }
    if (m_bsAlpha) { m_bsAlpha->Release(); m_bsAlpha = nullptr; }
}
