#pragma once
#include <d3d11.h>

//==================================================
// Material
// 役割：ピクセルシェーダ（PS）へ渡すテクスチャ（SRV）とサンプラのペア
// ・既存の Texture（WIC読み込み + SRV/Sampler管理）と併用できます
// ・PSへバインドする簡易ラッパ
//==================================================
struct Material {
    ID3D11ShaderResourceView* srv = nullptr; // t0
    ID3D11SamplerState* sampler = nullptr; // s0

    // PSへバインド
    void BindPS(ID3D11DeviceContext* ctx, UINT slot = 0) const {
        if (!ctx) return;
        if (srv)     ctx->PSSetShaderResources(slot, 1, &srv);
        if (sampler) ctx->PSSetSamplers(slot, 1, &sampler);
    }
};
