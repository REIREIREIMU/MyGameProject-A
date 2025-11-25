#pragma once
//==================================================
// TextureRenderer.h
// WIC（Windows Imaging Component）で画像を読み込み、
// D3D11 の頂点/ピクセルシェーダでテクスチャ矩形を描画するクラス。
//==================================================

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl/client.h>    // ComPtr
#include <string>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "windowscodecs.lib") // WIC

using namespace DirectX;
using Microsoft::WRL::ComPtr;

class TextureRenderer
{
public:
    TextureRenderer() = default;
    ~TextureRenderer() { Release(); } // 安全のためデストラクタで後始末

    // 初期化：
    //  - device, context : 既存の D3D11 デバイス／コンテキスト
    //  - texturePath     : 読み込む画像（PNG/JPEG 等）
    //  - shaderPath      : HLSL ファイル（BasicShader.hlsl）※VSTex/PSTex をコンパイル
    bool Initialize(ID3D11Device* device,
        ID3D11DeviceContext* context,
        const wchar_t* texturePath,
        const wchar_t* shaderPath = L"Shader\\BasicShader.hlsl");

    // 描画（ワールド・ビュー・プロジェクション行列を受け取る）
    void Draw(const XMMATRIX& worldViewProj);

    // リソース解放（複数回呼んでも安全）
    void Release();

private:
    // 定数バッファ構造体（16 バイト境界確保）
    struct CBTransform
    {
        XMFLOAT4X4 wvp; // 転置後の行列を float 配列として保持
    };

    // 頂点構造体（位置・UV）
    struct Vertex
    {
        XMFLOAT3 pos;
        XMFLOAT2 uv;
    };

    // 内部ヘルパー
    bool CreateShaders(const wchar_t* shaderPath); // VSTex / PSTex をコンパイル
    bool CreateQuad();                             // 2 三角形の矩形メッシュ
    bool CreateSampler();                          // サンプラーステート
    bool LoadTextureWIC(const wchar_t* path);      // WIC で画像読み込み

    // D3D11 ハンドル類
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;

    ID3D11VertexShader* m_vs = nullptr; // テクスチャ用 VS（VSTex）
    ID3D11PixelShader* m_ps = nullptr; // テクスチャ用 PS（PSTex）
    ID3D11InputLayout* m_layout = nullptr; // POSITION + TEXCOORD

    ID3D11Buffer* m_vb = nullptr; // 頂点バッファ
    ID3D11Buffer* m_ib = nullptr; // インデックスバッファ
    ID3D11Buffer* m_cb = nullptr; // 定数バッファ（行列）

    ID3D11ShaderResourceView* m_srv = nullptr; // テクスチャ SRV
    ID3D11SamplerState* m_sampler = nullptr; // サンプラーステート
};