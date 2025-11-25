////==================================================
//// BasicShader.hlsl
//// 頂点シェーダーとピクセルシェーダー
////==================================================

////-----------------------------
//// テクスチャ読み込み
////-----------------------------
//Texture2D tex0 : register(t0);
//SamplerState samp0 : register(s0);

////-----------------------------
//// 行列対応
////-----------------------------
//cbuffer MatrixBuffer : register(b0)
//{
//    float4x4 WorldViewProj; // 変換行列を受け取る
//}
 
////-----------------------------
//// 頂点入力構造体
////-----------------------------
//struct VS_IN
//{
//    float3 pos : POSITION; // 頂点の位置
//    //float4 col : COLOR; // 頂点の色
//    float2 uv : TEXCOORD0;
//};

////-----------------------------
//// 頂点シェーダー → ピクセルシェーダーへ送る構造体
////-----------------------------
//struct PS_IN
//{
//    float4 pos : SV_POSITION; // 座標（クリップ空間）
//    //float4 col : COLOR; // 色
//    float2 uv : TEXCOORD0;
//};

////-----------------------------
//// 頂点シェーダー本体
////-----------------------------
//PS_IN VSMain(VS_IN input)
//{
//    PS_IN output;
//    // 入力位置を行列で変換
//    output.pos = mul(float4(input.pos, 1.0f), WorldViewProj); // 座標変換（今回はそのまま）
//    //output.col = input.col; // 色をそのまま渡す
//    output.uv = input.uv;
//    return output;
//}

////-----------------------------
//// ピクセルシェーダー本体
////-----------------------------
//float4 PSMain(PS_IN input) : SV_Target
//{
//    //return input.col; // 入力された色をそのまま出力
//    return tex0.Sample(samp0, input.uv);
//}


// Shader/BasicShader.hlsl
cbuffer MatrixBuffer : register(b0)
{
    float4x4 WorldViewProj;
}

// 色付き三角形用
struct VS_IN_COLOR
{
    float3 pos : POSITION;
    float4 col : COLOR;
};
struct PS_IN_COLOR
{
    float4 pos : SV_POSITION;
    float4 col : COLOR;
};

PS_IN_COLOR VSMain(VS_IN_COLOR input)
{
    PS_IN_COLOR o;
    o.pos = mul(float4(input.pos, 1.0f), WorldViewProj);
    o.col = input.col;
    return o;
}

float4 PSMain(PS_IN_COLOR input) : SV_Target
{
    return input.col;
}

// テクスチャ用
struct VS_IN_TEX
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD0;
};
struct PS_IN_TEX
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
};

PS_IN_TEX VSTex(VS_IN_TEX input)
{
    PS_IN_TEX o;
    o.pos = mul(float4(input.pos, 1.0f), WorldViewProj);
    o.uv = input.uv;
    return o;
}

Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

float4 PSTex(PS_IN_TEX input) : SV_Target
{
    return g_Texture.Sample(g_Sampler, input.uv);
}
