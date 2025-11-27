#include "Texture.h"
#include <wincodec.h>
#include <vector>
#include <DirectXMath.h>
#include <windows.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

//デバッグ出力
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool Texture::Initialize(ID3D11Device* device, const wchar_t* path)
{
    //アプリ全体でCoInitializeExを1回呼ぶ(推奨)
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (!LoadTextureWIC(device, path)) {
        DBG(L"[Texture] LoadTextureWIC failed.\n");
        return false;
    }
    if (!CreateDefaultSampler(device)) {
        DBG(L"[Texture] CreateDefaultSampler failed.\n");
        return false;
    }
    return true;
}

bool Texture::LoadTextureWIC(ID3D11Device* device, const wchar_t* path)
{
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

    //RGBAに変換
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

    //テクスチャ作成
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = w; td.Height = h;
    td.MipLevels = 1; td.ArraySize = 1;

    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    //td.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    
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

    //SRV作成
    D3D11_SHADER_RESOURCE_VIEW_DESC srvd = {};
    srvd.Format = td.Format;
    srvd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvd.Texture2D.MostDetailedMip = 0;
    srvd.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(tex.Get(), &srvd, &m_srv);
    if (FAILED(hr) || !m_srv) {
        DBG(L"[Texture] CreateShaderResourceView failed.\n");
        return false;
    }
    return true;
}

bool Texture::CreateDefaultSampler(ID3D11Device* device)
{
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;                          //線形フィルタ
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP; //端はリピート
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MinLOD = 0; sd.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = device->CreateSamplerState(&sd, &m_sampler);
    return SUCCEEDED(hr) && (m_sampler != nullptr);
}

void Texture::Release()
{
    if (m_srv) { m_srv->Release();     m_srv = nullptr; }
    if (m_sampler) { m_sampler->Release(); m_sampler = nullptr; }
}
