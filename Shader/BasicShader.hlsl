//==================================================
// BasicShader.hlsl
// 頂点シェーダーとピクセルシェーダー
//==================================================

//-----------------------------
// テクスチャ読み込み
//-----------------------------
Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

//-----------------------------
// 行列対応
//-----------------------------
cbuffer MatrixBuffer : register(b0)
{
    float4x4 WorldViewProj; // 変換行列を受け取る
}
 
//=============================
// 色付き三角形用のシェーダー
//=============================

// 頂点入力構造体
struct VS_IN_COLOR
{
    float3 pos : POSITION; // 頂点の位置
    float4 col : COLOR;
};

// 頂点シェーダー → ピクセルシェーダーへ送る構造体
struct PS_IN_COLOR
{
    float4 pos : SV_POSITION; // 座標（クリップ空間）
    float4 col : COLOR;
};

// 頂点シェーダー本体
PS_IN_COLOR VSMain(VS_IN_COLOR input)
{
    PS_IN_COLOR output;
    // 入力位置を行列で変換
    output.pos = mul(float4(input.pos, 1.0f), WorldViewProj); // 座標変換（今回はそのまま）
    output.col = input.col; // 色をそのまま渡す
    return output;
}

// ピクセルシェーダー本体
float4 PSMain(PS_IN_COLOR input) : SV_Target
{
    return input.col;
}

//=============================
// テクスチャ付き短形用のシェーダー
//=============================

// 頂点入力構造体
struct VS_IN_TEX
{
    float3 pos : POSITION; // 頂点の位置
    float2 uv : TEXCOORD0; // 頂点の色
};

// 頂点シェーダー → ピクセルシェーダーへ送る構造体
struct PS_IN_TEX
{
    float4 pos : SV_POSITION; // 座標（クリップ空間）
    //float4 col : COLOR; // 色
    float2 uv : TEXCOORD0;
};

// 頂点シェーダー本体
PS_IN_TEX VSTex(VS_IN_TEX input)
{
    PS_IN_TEX output;
    // 入力位置を行列で変換
    output.pos = mul(float4(input.pos, 1.0f), WorldViewProj); // 座標変換（今回はそのまま）
    //output.col = input.col; // 色をそのまま渡す
    output.uv = input.uv;
    return output;
}

// ピクセルシェーダー本体
float4 PSTex(PS_IN_TEX input) : SV_Target
{
    //return input.col; // 入力された色をそのまま出力
    return g_Texture.Sample(g_Sampler, input.uv);
}