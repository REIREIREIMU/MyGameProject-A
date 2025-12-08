#pragma once
#include <d3d11.h>

//==================================================
// RenderStateMG（Manager）
// 役割：D3D11 の各種ステート（深度・ラスタ・ブレンド）を作成・バインドする
// ・既定の不透明描画／半透明描画／ワイヤフレーム切替を提供
// ・今後、シャドウ用（深度比較）や二面描画などもここに追加予定
//==================================================
class RenderStateMG {
public:
    RenderStateMG() = default;
    ~RenderStateMG() { Release(); }

    bool Initialize(ID3D11Device* device);
    void Release();

    // 既定の不透明描画（深度あり・裏面カリング・ブレンド無効）
    void BindDefaultOpaque(ID3D11DeviceContext* ctx);

    // 半透明用（アルファブレンド有効）
    void BindAlphaBlend(ID3D11DeviceContext* ctx);

    // ワイヤフレーム（デバッグ用）
    void BindWireframe(ID3D11DeviceContext* ctx);

private:
    ID3D11DepthStencilState* m_dssDefault = nullptr;
    ID3D11RasterizerState* m_rsSolidBack = nullptr;
    ID3D11RasterizerState* m_rsWireframe = nullptr;
    ID3D11BlendState* m_bsOpaque = nullptr;
    ID3D11BlendState* m_bsAlpha = nullptr;
};
