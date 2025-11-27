#pragma once
#include <d3d11.h>
#include <DirectXMath.h>

class Quad
{
public:
    Quad() = default;
    ~Quad() { Release(); }

    //初期化
    bool Initialize(ID3D11Device* device);

    //バインド
    void Bind(ID3D11DeviceContext* ctx) const;

    //描画
    void Draw(ID3D11DeviceContext* ctx) const;

    //後始末
    void Release();

private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos; //位置
        DirectX::XMFLOAT2 uv;  //UV
    };

    ID3D11Buffer* m_vb = nullptr;
    ID3D11Buffer* m_ib = nullptr;
};


