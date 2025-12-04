#pragma once
#include <d3d11.h>
#include <DirectXMath.h>

//==================================================
// TransformCB
// 役割：b0（定数バッファ）に転置済みWVPを送る簡易ラッパ
// ・BasicShader.hlsl の cbuffer Transform : register(b0) と一致
//==================================================
class TransformCB
{
public:
    TransformCB() = default;
    ~TransformCB() { Release(); }

    // 初期化：D3D11の定数バッファを生成（64バイト: float4x4）
    bool Initialize(ID3D11Device* device);

    // 更新：WVP行列を「転置」してから転送（HLSLの行列前提に合わせる）
    void Update(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX& wvp);

    // VSへ定数バッファをバインド（b0）
    void BindVS(ID3D11DeviceContext* ctx);

    // 後始末
    void Release();

private:
    struct CBData
    {
        DirectX::XMFLOAT4X4 wvp; // 転置済み行列
    };
    ID3D11Buffer* m_cb = nullptr;
};
