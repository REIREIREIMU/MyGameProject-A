#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>

//==================================================
// SkinShader
// 役割：SkinningShader.hlsl の VS_Skin / PS_Skin をコンパイルし、
//       VS/PS/入力レイアウト（POSITION+NORMAL+TEXCOORD+BLENDINDICES+BLENDWEIGHT）をセット
//==================================================
class SkinShader {
public:
    SkinShader() = default;
    ~SkinShader() { Release(); }

    bool Initialize(ID3D11Device* device, const wchar_t* hlslPath);
    void Set(ID3D11DeviceContext* ctx);
    void Release();

private:
    ID3D11VertexShader* m_vs = nullptr;
    ID3D11PixelShader* m_ps = nullptr;
    ID3D11InputLayout* m_layout = nullptr;
};
