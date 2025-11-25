//==================================================
// TextureRenderer.cpp
// - 例外や /analyze 警告を避けるため、goto を使わず早期 return で記述。
// - COM オブジェクト（WIC や D3DCompile の Blob）は ComPtr で RAII 管理。
//==================================================
#include "TextureRenderer.h"
#include <wincodec.h>            // WIC
#include <vector>

// 可読性のため：デバッグ出力（Unicode）
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

bool TextureRenderer::Initialize(ID3D11Device* device,
    ID3D11DeviceContext* context,
    const wchar_t* texturePath,
    const wchar_t* shaderPath)
{
    m_device = device;
    m_context = context;

    // ※ アプリ全体で 1 度の初期化が推奨。ここで呼んでも重複初期化（S_FALSE）は問題なし。
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (!CreateShaders(shaderPath)) {
        DBG(L"[TextureRenderer] CreateShaders failed.\n");
        return false;
    }
    if (!CreateQuad()) {
        DBG(L"[TextureRenderer] CreateQuad failed.\n");
        return false;
    }
    if (!CreateSampler()) {
        DBG(L"[TextureRenderer] CreateSampler failed.\n");
        return false;
    }
    if (!LoadTextureWIC(texturePath)) {
        DBG(L"[TextureRenderer] LoadTextureWIC failed.\n");
        return false;
    }

    // 定数バッファ（行列用）
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(CBTransform);          // 16 の倍数であること（XMFLOAT4X4 は 64 バイト）
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;

    HRESULT hr = m_device->CreateBuffer(&cbd, nullptr, &m_cb);
    if (FAILED(hr) || !m_cb) {
        DBG(L"[TextureRenderer] CreateBuffer (CB) failed.\n");
        return false;
    }
    return true;
}

bool TextureRenderer::CreateShaders(const wchar_t* shaderPath)
{
    HRESULT hr;
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> err;

    // テクスチャ用 VS（VSTex）
    hr = D3DCompileFromFile(shaderPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VSTex", "vs_5_0", 0, 0,
        vsBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] VS compile failed.\n");
        return false;
    }
    hr = m_device->CreateVertexShader(vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(), nullptr, &m_vs);
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] CreateVertexShader failed.\n");
        return false;
    }

    // テクスチャ用 PS（PSTex）
    err.Reset();
    hr = D3DCompileFromFile(shaderPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PSTex", "ps_5_0", 0, 0,
        psBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] PS compile failed.\n");
        return false;
    }
    hr = m_device->CreatePixelShader(psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(), nullptr, &m_ps);
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] CreatePixelShader failed.\n");
        return false;
    }

    // 入力レイアウト：POSITION (float3), TEXCOORD (float2)
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
          0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0,
          12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    hr = m_device->CreateInputLayout(layout, (UINT)(sizeof(layout) / sizeof(layout[0])),
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        &m_layout);
    if (FAILED(hr) || !m_layout) {
        DBG(L"[TextureRenderer] CreateInputLayout failed.\n");
        return false;
    }
    return true;
}

bool TextureRenderer::CreateQuad()
{
    // 画面中央付近に 1x1 の矩形を描画（座標 -0.5〜+0.5）。必要に応じてサイズ調整してください。
    Vertex vertices[] = {
        { XMFLOAT3(-0.5f,  0.5f, 0.0f), XMFLOAT2(0.0f, 0.0f) }, // 左上
        { XMFLOAT3(0.5f,  0.5f, 0.0f), XMFLOAT2(1.0f, 0.0f) }, // 右上
        { XMFLOAT3(0.5f, -0.5f, 0.0f), XMFLOAT2(1.0f, 1.0f) }, // 右下
        { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT2(0.0f, 1.0f) }, // 左下
    };
    uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };

    // VB
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = { vertices, 0, 0 };

    HRESULT hr = m_device->CreateBuffer(&vbd, &vinit, &m_vb);
    if (FAILED(hr) || !m_vb) {
        DBG(L"[TextureRenderer] CreateBuffer (VB) failed.\n");
        return false;
    }

    // IB
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(indices);
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA iinit = { indices, 0, 0 };

    hr = m_device->CreateBuffer(&ibd, &iinit, &m_ib);
    if (FAILED(hr) || !m_ib) {
        DBG(L"[TextureRenderer] CreateBuffer (IB) failed.\n");
        return false;
    }
    return true;
}

bool TextureRenderer::CreateSampler()
{
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP; // 画像を繰り返すなら WRAP
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MinLOD = 0; sd.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = m_device->CreateSamplerState(&sd, &m_sampler);
    if (FAILED(hr) || !m_sampler) {
        DBG(L"[TextureRenderer] CreateSamplerState failed.\n");
        return false;
    }
    return true;
}

bool TextureRenderer::LoadTextureWIC(const wchar_t* path)
{
    // WIC の COM オブジェクトは ComPtr で RAII 管理
    ComPtr<IWICImagingFactory>     factory;
    ComPtr<IWICBitmapDecoder>      decoder;
    ComPtr<IWICBitmapFrameDecode>  frame;
    ComPtr<IWICFormatConverter>    converter;

    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] Create WIC factory failed.\n");
        return false;
    }

    hr = factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,
        decoder.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] WIC CreateDecoderFromFilename failed.\n");
        return false;
    }

    hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] WIC GetFrame failed.\n");
        return false;
    }

    hr = factory->CreateFormatConverter(converter.GetAddressOf());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] WIC CreateFormatConverter failed.\n");
        return false;
    }

    // 32bpp RGBA へ変換
    hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone, nullptr, 0.0,
        WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] WIC FormatConverter Initialize failed.\n");
        return false;
    }

    UINT w = 0, h = 0;
    hr = converter->GetSize(&w, &h);
    if (FAILED(hr) || w == 0 || h == 0) {
        DBG(L"[TextureRenderer] WIC GetSize failed.\n");
        return false;
    }

    std::vector<uint8_t> pixels(w * h * 4);
    const UINT stride = w * 4;
    hr = converter->CopyPixels(nullptr, stride,
        static_cast<UINT>(pixels.size()),
        pixels.data());
    if (FAILED(hr)) {
        DBG(L"[TextureRenderer] WIC CopyPixels failed.\n");
        return false;
    }

    // D3D11 テクスチャ 2D 作成
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = w; td.Height = h;
    td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA srd = {};
    srd.pSysMem = pixels.data();
    srd.SysMemPitch = stride;

    ComPtr<ID3D11Texture2D> tex;
    hr = m_device->CreateTexture2D(&td, &srd, tex.GetAddressOf());
    if (FAILED(hr) || !tex) {
        DBG(L"[TextureRenderer] CreateTexture2D failed.\n");
        return false;
    }

    // SRV 作成
    D3D11_SHADER_RESOURCE_VIEW_DESC srvd = {};
    srvd.Format = td.Format;
    srvd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvd.Texture2D.MostDetailedMip = 0;
    srvd.Texture2D.MipLevels = 1;

    hr = m_device->CreateShaderResourceView(tex.Get(), &srvd, &m_srv);
    if (FAILED(hr) || !m_srv) {
        DBG(L"[TextureRenderer] CreateShaderResourceView failed.\n");
        return false;
    }
    return true;
}

void TextureRenderer::Draw(const XMMATRIX& worldViewProj)
{
    if (!m_context || !m_cb || !m_vb || !m_ib || !m_vs || !m_ps || !m_layout || !m_srv || !m_sampler)
        return;

    // 行列を転置して CB へ（HLSL は column_major 前提）
    CBTransform cb;
    XMStoreFloat4x4(&cb.wvp, XMMatrixTranspose(worldViewProj));
    m_context->UpdateSubresource(m_cb, 0, nullptr, &cb, 0, 0);

    // パイプライン構築
    m_context->IASetInputLayout(m_layout);
    UINT stride = sizeof(Vertex), offset = 0;
    m_context->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    m_context->IASetIndexBuffer(m_ib, DXGI_FORMAT_R16_UINT, 0);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    m_context->VSSetShader(m_vs, nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, &m_cb);

    m_context->PSSetShader(m_ps, nullptr, 0);
    m_context->PSSetShaderResources(0, 1, &m_srv);
    m_context->PSSetSamplers(0, 1, &m_sampler);

    // 描画
    m_context->DrawIndexed(6, 0, 0);
}

void TextureRenderer::Release()
{
    if (m_vs) { m_vs->Release();      m_vs = nullptr; }
    if (m_ps) { m_ps->Release();      m_ps = nullptr; }
    if (m_layout) { m_layout->Release();  m_layout = nullptr; }
    if (m_vb) { m_vb->Release();      m_vb = nullptr; }
    if (m_ib) { m_ib->Release();      m_ib = nullptr; }
    if (m_cb) { m_cb->Release();      m_cb = nullptr; }
    if (m_srv) { m_srv->Release();     m_srv = nullptr; }
    if (m_sampler) { m_sampler->Release(); m_sampler = nullptr; }
}
