#include "Texture.h"
#include <DirectXTex.h>   // 追加
using namespace DirectX;

Texture::Texture()
{
}

Texture::~Texture()
{
    if (m_SRV) m_SRV->Release();
}

bool Texture::Load(ID3D11Device* device, const std::string& filePath)
{
    ScratchImage image;
    ScratchImage mipChain;

    // 文字列変換
    std::wstring pathW(filePath.begin(), filePath.end());

    // ----- PNG / JPG / TGA / BMP 読み込み -----
    HRESULT hr = LoadFromWICFile(
        pathW.c_str(),
        WIC_FLAGS_NONE,
        nullptr,
        image
    );
    if (FAILED(hr))
    {
        MessageBoxA(nullptr, "画像の読み込みに失敗しました。", "Error", MB_OK);
        return false;
    }

    // ----- ミップマップ生成 -----
    hr = GenerateMipMaps(
        image.GetImages(),
        image.GetImageCount(),
        image.GetMetadata(),
        TEX_FILTER_DEFAULT,
        0,
        mipChain
    );
    if (FAILED(hr))
    {
        mipChain = std::move(image);
    }

    // ----- シェーダーリソースビュー作成 -----
    hr = CreateShaderResourceView(
        device,
        mipChain.GetImages(),
        mipChain.GetImageCount(),
        mipChain.GetMetadata(),
        &m_SRV
    );

    if (FAILED(hr))
    {
        MessageBoxA(nullptr, "SRV の作成に失敗しました。", "Error", MB_OK);
        return false;
    }

    return true;
}
