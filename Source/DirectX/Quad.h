#pragma once
#include <d3d11.h>
#include <DirectXMath.h>

//==================================================
// Quad
// 役割：テクスチャ付き矩形（2三角形）のVB/IB作成・描画
// ・TexShader（VSTex/PSTex）の入力レイアウトに合わせて頂点を定義（pos+uv）
//==================================================
class Quad
{
public:
    Quad() = default;
    ~Quad() { Release(); }

    // 初期化（VB/IB作成）
    bool Initialize(ID3D11Device* device);

    // バインド（IAステージへVB/IBを設定）
    void Bind(ID3D11DeviceContext* ctx) const;

    // 描画（DrawIndexed）
    void Draw(ID3D11DeviceContext* ctx) const;

    // 後始末
    void Release();

private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos; // 位置
        DirectX::XMFLOAT2 uv;  // UV
    };
    ID3D11Buffer* m_vb = nullptr;
    ID3D11Buffer* m_ib = nullptr;
};
