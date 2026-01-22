//==================================================
// BasicShader.hlsl
// 頂点シェーダーとピクセルシェーダー
//==================================================


//-----------------------------
// 行列対応
//-----------------------------
cbuffer Transform : register(b0)
{
    float4x4 WorldViewProj; // TransformCB から転送される転置済み WorldViewProj
}

//-----------------------------
// 頂点入力構造体
//-----------------------------
struct VS_In
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD0;
};

//-----------------------------
// 頂点シェーダー → ピクセルシェーダーへ送る構造体
//-----------------------------
struct VS_Out
{
    float4 svpos : SV_POSITION;
    float2 uv : TEXCOORD0;
};

//-----------------------------
// 頂点シェーダー本体
//-----------------------------
VS_Out VSTex(VS_In input)
{
    VS_Out output;
    // 入力位置を行列で変換
    output.svpos = mul(float4(input.pos, 1.0), WorldViewProj);  // 座標変換
    output.uv = input.uv;
    return output;
}

//-----------------------------
// テクスチャ読み込み
//-----------------------------
Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

//-----------------------------
// ピクセルシェーダー本体
//-----------------------------
float4 PSTex(VS_Out input) : SV_TARGET
{
    //return input.col; // 入力された色をそのまま出力
    return g_Texture.Sample(g_Sampler, input.uv);
}
