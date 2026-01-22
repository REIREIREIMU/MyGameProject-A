#include "Source/DirectX/ShaderProgram.h"
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
using namespace DirectX;

// デバッグ出力
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool ShaderProgram::Initialize(ID3D11Device* device, const wchar_t* hlslPath, ShaderType type)
{
    if (!device || !hlslPath) return false;
    m_type = type;

    switch (type)
    {
    case ShaderType::BasicTextured:
        return CreateBasic(device, hlslPath);
    case ShaderType::Skinned:
        if (!CreateSkinned(device, hlslPath)) return false;
        return true;
    case ShaderType::Fullscreen:
        return CreateFullscreen(device, hlslPath);
    default:
        return false;
    }
}

bool ShaderProgram::CreateFullscreen(ID3D11Device* device, const wchar_t* hlslPath)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<ID3DBlob> vsBlob, psBlob, err;

    // VS：VS_Fullscreen（入力要素なし → InputLayout は nullptr）
    HRESULT hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VS_Fullscreen", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        if (err) OutputDebugStringA((char*)err->GetBufferPointer());
        return false;
    }
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
        nullptr, &m_vs);
    if (FAILED(hr)) return false;

    // PS：PS_Fullscreen
    err.Reset();
    hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PS_Fullscreen", "ps_5_0", 0, 0, psBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        if (err) OutputDebugStringA((char*)err->GetBufferPointer());
        return false;
    }
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
        nullptr, &m_ps);
    if (FAILED(hr)) return false;

    // 入力レイアウトは作らない（nullptrのまま）
    m_layout = nullptr;
    return true;
}

// Set() はそのままでOK（IASetInputLayout に nullptr を渡しても問題なし）
void ShaderProgram::Set(ID3D11DeviceContext* ctx)
{
    ctx->IASetInputLayout(m_layout); // Fullscreen の場合は nullptr が入る
    ctx->VSSetShader(m_vs, nullptr, 0);
    ctx->PSSetShader(m_ps, nullptr, 0);
}

bool ShaderProgram::CreateBasic(ID3D11Device* device, const wchar_t* hlslPath)
{
    ComPtr<ID3DBlob> vsBlob, psBlob, err;

    // VS（VSTex）
    HRESULT hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VSTex", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        DBG(L"[ShaderProgram] Basic VS compile failed.\n");
        if (err) OutputDebugStringA((char*)err->GetBufferPointer());
        return false;
    }
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vs);
    if (FAILED(hr)) return false;

    // PS（PSTex）
    err.Reset();
    hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PSTex", "ps_5_0", 0, 0, psBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        DBG(L"[ShaderProgram] Basic PS compile failed.\n");
        if (err) OutputDebugStringA((char*)err->GetBufferPointer());
        return false;
    }
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_ps);
    if (FAILED(hr)) return false;

    // 入力レイアウト（POSITION + TEXCOORD）
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = device->CreateInputLayout(layout, (UINT)_countof(layout),
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_layout);
    if (FAILED(hr) || !m_layout) return false;

    return true;
}

bool ShaderProgram::CreateSkinned(ID3D11Device* device, const wchar_t* hlslPath)
{
    ComPtr<ID3DBlob> vsBlob, psBlob, err;

    // VS（VS_Skin）
    HRESULT hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VS_Skin", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        DBG(L"[ShaderProgram] Skinned VS compile failed.\n");
        return false;
    }
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vs);
    if (FAILED(hr)) return false;

    // PS（PS_Skin）
    err.Reset();
    hr = D3DCompileFromFile(
        hlslPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PS_Skin", "ps_5_0", 0, 0, psBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        DBG(L"[ShaderProgram] Skinned PS compile failed.\n");
        return false;
    }
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_ps);
    if (FAILED(hr)) return false;

    // 入力レイアウト（POSITION/NORMAL/TEXCOORD/BLENDINDICES/BLENDWEIGHT）
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",       0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",     0, DXGI_FORMAT_R32G32_FLOAT,       0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R32G32B32A32_UINT,  0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = device->CreateInputLayout(layout, (UINT)_countof(layout),
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_layout);
    if (FAILED(hr) || !m_layout) return false;

    // Bones CB（b2）
    if (!CreateBonesBuffer(device)) return false;
    return true;
}

bool ShaderProgram::CreateBonesBuffer(ID3D11Device* device)
{
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(BonesCBData);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    HRESULT hr = device->CreateBuffer(&bd, nullptr, &m_cbBones);
    return SUCCEEDED(hr) && (m_cbBones != nullptr);
}

void ShaderProgram::UpdateBones(ID3D11DeviceContext* ctx, const XMMATRIX* bones, int count)
{
    if (m_type != ShaderType::Skinned) return;
    if (!ctx || !bones || !m_cbBones) return;

    BonesCBData data{};
    int n = (count <= m_boneCapacity) ? count : m_boneCapacity;
    for (int i = 0; i < n; ++i)
    {
        XMStoreFloat4x4(&data.palette[i], XMMatrixTranspose(bones[i])); // HLSL（列メジャー）へ転置
    }
    ctx->UpdateSubresource(m_cbBones, 0, nullptr, &data, 0, 0);
}

void ShaderProgram::BindBonesVS(ID3D11DeviceContext* ctx)
{
    if (m_type != ShaderType::Skinned) return;
    if (!ctx || !m_cbBones) return;
    ctx->VSSetConstantBuffers(2, 1, &m_cbBones); // b2
}

void ShaderProgram::Release()
{
    if (m_vs) { m_vs->Release();      m_vs = nullptr; }
    if (m_ps) { m_ps->Release();      m_ps = nullptr; }
    if (m_layout) { m_layout->Release();  m_layout = nullptr; }
    if (m_cbBones) { m_cbBones->Release(); m_cbBones = nullptr; }
}