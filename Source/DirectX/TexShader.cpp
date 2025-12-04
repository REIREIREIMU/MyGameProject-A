#include "Source/DirectX/TexShader.h"
#include <windows.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

//==================================================
// TexShader 実装
// ・D3DCompileFromFile(hlslPath) で VSTex/PSTex をコンパイル
// ・CreateVertexShader / CreatePixelShader で VS/PS を作成
// ・CreateInputLayout で POSITION+TEXCOORD の入力レイアウトを作成
//==================================================

// デバッグ出力
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool TexShader::Initialize(ID3D11Device* device, const wchar_t* hlslPath)
{
    HRESULT hr;
    ComPtr<ID3DBlob> vsBlob, psBlob, errorBlob;

    // 頂点シェーダ（VSTex）
    hr = D3DCompileFromFile(hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VSTex", "vs_5_0", 0, 0,
        vsBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TexShader] VS compile failed.\n");
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        return false;
    }
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr, &m_vs);
    if (FAILED(hr)) {
        DBG(L"[TexShader] CreateVertexShader failed.\n");
        return false;
    }

    // ピクセルシェーダ（PSTex）
    errorBlob.Reset();
    hr = D3DCompileFromFile(hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PSTex", "ps_5_0", 0, 0,
        psBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TexShader] PS compile failed.\n");
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        return false;
    }
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr, &m_ps);
    if (FAILED(hr)) {
        DBG(L"[TexShader] CreatePixelShader failed.\n");
        return false;
    }

    // 入力レイアウト（BasicShader.hlsl の VS_In に一致：POSITION + TEXCOORD）
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
          0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
          12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = device->CreateInputLayout(layout, (UINT)(sizeof(layout) / sizeof(layout[0])),
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        &m_layout);
    if (FAILED(hr) || !m_layout) {
        DBG(L"[TexShader] CreateInputLayout failed.\n");
        return false;
    }
    return true;
}

// IAのレイアウト/VS/PSをセット
void TexShader::Set(ID3D11DeviceContext* ctx)
{
    // IAステージ（入力レイアウト）
    ctx->IASetInputLayout(m_layout);
    // VS/PSセット
    ctx->VSSetShader(m_vs, nullptr, 0);
    ctx->PSSetShader(m_ps, nullptr, 0);
}

void TexShader::Release()
{
    if (m_vs) { m_vs->Release();     m_vs = nullptr; }
    if (m_ps) { m_ps->Release();     m_ps = nullptr; }
    if (m_layout) { m_layout->Release(); m_layout = nullptr; }
}
