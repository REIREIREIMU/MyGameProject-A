//==================================================
// SkinningShader.hlsl
// 役割：ボーン行列パレットで頂点スキニング（VS）＋ベースカラー描画（PS）
// ・b0: WorldViewProj / World
// ・b2: Bones[0..MaxBones-1] : 4x4 行列（転置済み）
//==================================================

cbuffer Transform : register(b0)
{
    float4x4 WorldViewProj;
    float4x4 World;
}

cbuffer Bones : register(b2)
{
    float4x4 BonePalette[64]; // 最大64ボーン（必要に応じて拡張）
}

struct VS_In
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float2 uv : TEXCOORD0;
    uint4 bi : BLENDINDICES; // 4ボーンインデックス
    float4 bw : BLENDWEIGHT; // 4ボーンウェイト（合計=1）
};

struct VS_Out
{
    float4 svpos : SV_POSITION;
    float3 nrmW : TEXCOORD1;
    float2 uv : TEXCOORD0;
};

VS_Out VS_Skin(VS_In v)
{
    // スキニング（行列パレットで頂点を合成）
    float4 p = float4(v.pos, 1);
    float4 n = float4(v.nrm, 0);

    float4 skinnedPos = float4(0, 0, 0, 0);
    float4 skinnedNrm = float4(0, 0, 0, 0);

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        uint idx = v.bi[i];
        float w = v.bw[i];
        float4x4 B = BonePalette[idx];
        skinnedPos += mul(p, B) * w;
        skinnedNrm += mul(n, B) * w;
    }

    VS_Out o;
    o.svpos = mul(skinnedPos, WorldViewProj);
    o.nrmW = mul(skinnedNrm, World).xyz; // ワールド空間法線（簡易）
    o.uv = v.uv;
    return o;
}

Texture2D g_Base : register(t0);
SamplerState g_Samp : register(s0);

float4 PS_Skin(VS_Out i) : SV_TARGET
{
    float3 base = g_Base.Sample(g_Samp, i.uv).rgb;
    // 簡易Lambert（ライティング拡張は後段）
    float3 N = normalize(i.nrmW);
    float3 L = normalize(float3(0.3, 0.6, 0.7));
    float3 Ambient = float3(0.2, 0.2, 0.2);
    float3 Diffuse = base * saturate(dot(N, L));
    return float4(Ambient * base + Diffuse, 1);
}
