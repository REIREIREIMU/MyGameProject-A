#include "Source/DirectX/SkinShader.h"
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool SkinShader::Initialize(ID3D11Device* device, const wchar_t* hlslPath)
{
    ComPtr<ID3DBlob> vsBlob, psBlob, errBlob;

    // VS
    HRESULT hr = D3DCompileFromFile(hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VS_Skin", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), errBlob.GetAddressOf());
    if (FAILED(hr)) { DBG(L"[SkinShader] VS compile failed.\n"); return false; }

    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vs);
    if (FAILED(hr)) return false;

    // PS
    errBlob.Reset();
    hr = D3DCompileFromFile(hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PS_Skin", "ps_5_0", 0, 0, psBlob.GetAddressOf(), errBlob.GetAddressOf());
    if (FAILED(hr)) { DBG(L"[SkinShader] PS compile failed.\n"); return false; }

    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_ps);
    if (FAILED(hr)) return false;

    // 入力レイアウト
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",       0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",     0, DXGI_FORMAT_R32G32_FLOAT,    0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R32G32B32A32_UINT,0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT,0,48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = device->CreateInputLayout(layout, (UINT)_countof(layout),
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_layout);
    if (FAILED(hr) || !m_layout) return false;

    return true;
}

void SkinShader::Set(ID3D11DeviceContext* ctx)
{
    ctx->IASetInputLayout(m_layout);
    ctx->VSSetShader(m_vs, nullptr, 0);
    ctx->PSSetShader(m_ps, nullptr, 0);
}

void SkinShader::Release()
{
    if (m_vs) { m_vs->Release(); m_vs = nullptr; }
    if (m_ps) { m_ps->Release(); m_ps = nullptr; }
    if (m_layout) { m_layout->Release(); m_layout = nullptr; }
}
