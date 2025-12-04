#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

//==================================================
// TexShader
// 役割：BasicShader.hlsl の VSTex/PSTex をコンパイルして
//       VS/PS/InputLayout を作成・セットするシェーダラッパ
// ・入力レイアウトは POSITION(float3) + TEXCOORD(float2) 固定
//==================================================
class TexShader
{
public:
    TexShader() = default;
    ~TexShader() { Release(); }

    // 初期化（HLSLファイルから VSTex/PSTex をコンパイルし、VS/PS/InputLayout を作成）
    bool Initialize(ID3D11Device* device, const wchar_t* hlslPath);

    // セット（IAの入力レイアウト、VS、PSをコンテキストに設定）
    void Set(ID3D11DeviceContext* ctx);

    // 後始末
    void Release();

    ID3D11InputLayout* GetInputLayout() const { return m_layout; }

private:
    ID3D11VertexShader* m_vs = nullptr;
    ID3D11PixelShader* m_ps = nullptr;
    ID3D11InputLayout* m_layout = nullptr;
};
