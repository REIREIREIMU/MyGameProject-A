
//==================================================
// Texture.cpp
// - WIC を使って PNG/JPEG 等を読み込み、SRV を作成。
// - Sampler は線形フィルタ＆WRAP をデフォルト作成。
// - 複数枚を std::vector で保持して管理。
//==================================================
#include "Texture.h"
#include <wincodec.h>
#include <vector>
#include <DirectXMath.h>
#include <windows.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

// デバッグ出力（Unicode）
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool Texture::Initialize(ID3D11Device* device, const wchar_t* path)
{
    // 後方互換：最初の1枚だけを読み込む（内部は AddFromFile）
    Release();
    return AddFromFile(device, path);
}

bool Texture::AddFromFile(ID3D11Device* device, const wchar_t* path)
{
    // アプリ全体で CoInitializeEx を 1 回呼ぶのが推奨だが、
    // ここで呼んでも重複初期化（S_FALSE）は問題なし。
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    ID3D11ShaderResourceView* srv = nullptr;
    if (!LoadTextureWIC(device, path, &srv) || !srv) {
        DBG(L"[Texture] AddFromFile: LoadTextureWIC failed.\n");
        return false;
    }

    ID3D11SamplerState* smp = nullptr;
    if (!CreateDefaultSampler(device, &smp) || !smp) {
        DBG(L"[Texture] AddFromFile: CreateDefaultSampler failed.\n");
        if (srv) srv->Release();
        return false;
    }

    // 末尾に追加
    m_srvs.push_back(srv);
    m_samplers.push_back(smp);

    // 最初に追加されたときはアクティブを 0 にしておく
    if (m_srvs.size() == 1) {
        m_active = 0;
    }
    return true;
}

bool Texture::SetActive(int index)
{
    if (index < 0 || index >= static_cast<int>(m_srvs.size())) {
        return false; // 範囲外
    }
    m_active = index;
    return true;
}

ID3D11ShaderResourceView* Texture::GetSRV() const
{
    if (m_srvs.empty() || m_active < 0 || m_active >= (int)m_srvs.size())
        return nullptr;
    return m_srvs[m_active];
}

ID3D11SamplerState* Texture::GetSampler() const
{
    if (m_samplers.empty() || m_active < 0 || m_active >= (int)m_samplers.size())
        return nullptr;
    return m_samplers[m_active];
}

void Texture::BindPS(ID3D11DeviceContext* ctx, int slot) const
{
    if (!ctx) return;
    ID3D11ShaderResourceView* srv = GetSRV();
    ID3D11SamplerState* smp = GetSampler();
    if (srv) ctx->PSSetShaderResources(slot, 1, &srv);
    if (smp) ctx->PSSetSamplers(slot, 1, &smp);
}

void Texture::Release()
{
    // 全画像分の SRV／Sampler を解放
    for (auto* p : m_srvs) {
        if (p) p->Release();
    }
    for (auto* p : m_samplers) {
        if (p) p->Release();
    }
    m_srvs.clear();
    m_samplers.clear();
    m_active = 0;
}

bool Texture::LoadTextureWIC(ID3D11Device* device,
    const wchar_t* path,
    ID3D11ShaderResourceView** outSrv)
{
    if (!device || !path || !outSrv) return false;
    *outSrv = nullptr;

    ComPtr<IWICImagingFactory>     factory;
    ComPtr<IWICBitmapDecoder>      decoder;
    ComPtr<IWICBitmapFrameDecode>  frame;
    ComPtr<IWICFormatConverter>    converter;

    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(hr)) {
        DBG(L"[Texture] Create WIC factory failed.\n");
        return false;
    }

    hr = factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,
        decoder.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[Texture] WIC CreateDecoderFromFilename failed.\n");
        return false;
    }

    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[Texture] WIC GetFrame failed.\n");
        return false;
    }

    hr = factory->CreateFormatConverter(converter.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[Texture] WIC CreateFormatConverter failed.\n");
        return false;
    }

    // 32bpp RGBA に変換
    hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone, nullptr, 0.0,
        WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) {
        DBG(L"[Texture] WIC FormatConverter Initialize failed.\n");
        return false;
    }

    UINT w = 0, h = 0;
    hr = converter->GetSize(&w, &h);
    if (FAILED(hr) || w == 0 || h == 0) {
        DBG(L"[Texture] WIC GetSize failed.\n");
        return false;
    }

    std::vector<uint8_t> pixels(w * h * 4);
    const UINT stride = w * 4;
    hr = converter->CopyPixels(nullptr, stride,
        static_cast<UINT>(pixels.size()),
        pixels.data());
    if (FAILED(hr)) {
        DBG(L"[Texture] WIC CopyPixels failed.\n");
        return false;
    }

    // D3D11 テクスチャ 2D 作成
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = w; td.Height = h;
    td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;     // ※必要なら UNORM_SRGB に変更可
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA srd = {};
    srd.pSysMem = pixels.data();
    srd.SysMemPitch = stride;

    ComPtr<ID3D11Texture2D> tex;
    hr = device->CreateTexture2D(&td, &srd, tex.GetAddressOf());
    if (FAILED(hr) || !tex) {
        DBG(L"[Texture] CreateTexture2D failed.\n");
        return false;
    }

    // SRV 作成
    D3D11_SHADER_RESOURCE_VIEW_DESC srvd = {};
    srvd.Format = td.Format;
    srvd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvd.Texture2D.MostDetailedMip = 0;
    srvd.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(tex.Get(), &srvd, outSrv);
    if (FAILED(hr) || !(*outSrv)) {
        DBG(L"[Texture] CreateShaderResourceView failed.\n");
        return false;
    }
    return true;
}

bool Texture::CreateDefaultSampler(ID3D11Device* device,
    ID3D11SamplerState** outSampler)
{
    if (!device || !outSampler) return false;
    *outSampler = nullptr;

    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;              // 線形フィルタ
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP; // 端はリピート
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MinLOD = 0; sd.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = device->CreateSamplerState(&sd, outSampler);
    return SUCCEEDED(hr) && (*outSampler != nullptr);
}
