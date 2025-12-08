#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
//==================================================
// TransformCB
// 役割：b0（定数バッファ）に転置済み WVP＋World を送る簡易ラッパ
//  - BasicShader.hlsl：WorldViewProj のみ使用
//  - SkinningShader.hlsl：WorldViewProj＋World を使用
//   → 上位互換の共通 CB として両方を送る
//==================================================
class TransformCB
{
public:
    TransformCB() = default;
    ~TransformCB() { Release(); }

    bool Initialize(ID3D11Device* device);

    // 更新：WVP と World を「転置」して送る（HLSL列メジャー前提）
    void Update(ID3D11DeviceContext* ctx,
        const DirectX::XMMATRIX& wvp,
        const DirectX::XMMATRIX& world);

    // VSへ定数バッファをバインド（b0）
    void BindVS(ID3D11DeviceContext* ctx);

    void Release();

private:
    struct CBData
    {
        DirectX::XMFLOAT4X4 wvp;   // 転置済み WVP
        DirectX::XMFLOAT4X4 world; // 転置済み World
    };
    ID3D11Buffer* m_cb = nullptr;
};
