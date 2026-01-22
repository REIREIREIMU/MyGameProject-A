//==================================================
// FullscreenBG.hlsl
// 役割：SV_VertexID を使ったフルスクリーントライアングルで
//       t0/s0 のテクスチャをそのまま描く
//==================================================

Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

struct VS_Out
{
    float4 svpos : SV_POSITION;
    float2 uv : TEXCOORD0;
};

VS_Out VS_Fullscreen(uint vid : SV_VertexID)
{
    // 3頂点の巨大三角形でスクリーン全域を覆う
    //  (-1,-1), (-1,3), (3,-1)
    float2 p = float2(
        (vid == 2) ? 3.0 : -1.0,
        (vid == 1) ? 3.0 : -1.0
    );

    VS_Out o;
    o.svpos = float4(p, 0.0, 1.0);

    // NDC(-1..+1) -> UV(0..1), Yは画像上=0 に合わせて反転
    o.uv = float2((p.x * 0.5) + 0.5,
                   1.0 - ((p.y * 0.5) + 0.5));
    return o;
}

float4 PS_Fullscreen(VS_Out i) : SV_TARGET
{
    return g_Texture.Sample(g_Sampler, i.uv);
}
