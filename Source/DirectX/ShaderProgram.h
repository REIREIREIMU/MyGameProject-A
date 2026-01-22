#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

//==================================================
// ShaderProgram（統合シェーダラッパ）
// 役割：Basic（非スキン）/ Skinned（スキン）いずれの VS/PS/InputLayout を生成・設定。
//      - Initialize(device, hlslPath, ShaderType) で種類を切替
//      - Set(ctx)        : IA/VS/PS を適用
//      - UpdateBones/BindBonesVS : Skinned のみ有効（Basic では no-op）
// 依存：
//   * Basic  : BasicShader.hlsl の "VSTex"/"PSTex"
//   * Skinned: SkinningShader.hlsl の "VS_Skin"/"PS_Skin"
//==================================================
class ShaderProgram
{
public:
    enum class ShaderType { BasicTextured, Skinned, Fullscreen };

    ShaderProgram() = default;
    ~ShaderProgram() { Release(); }

    bool Initialize(ID3D11Device* device, const wchar_t* hlslPath, ShaderType type);
    void Set(ID3D11DeviceContext* ctx);
    void Release();

    // --- Skinned の場合のみ意味を持つ API（Basic では安全に無視される） ---
    void UpdateBones(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX* bones, int count);
    void BindBonesVS(ID3D11DeviceContext* ctx);

    ShaderType Type() const { return m_type; }

private:
    ShaderType          m_type = ShaderType::BasicTextured;
    ID3D11VertexShader* m_vs = nullptr;
    ID3D11PixelShader* m_ps = nullptr;
    ID3D11InputLayout* m_layout = nullptr;

    // b2: Bones パレット（Skinned のときのみ確保）
    struct BonesCBData { DirectX::XMFLOAT4X4 palette[64]; };
    ID3D11Buffer* m_cbBones = nullptr;
    int m_boneCapacity = 64;

    bool CreateBasic(ID3D11Device* device, const wchar_t* hlslPath);
    bool CreateSkinned(ID3D11Device* device, const wchar_t* hlslPath);
    bool CreateFullscreen(ID3D11Device* device, const wchar_t* hlslPath);
    bool CreateBonesBuffer(ID3D11Device* device);
};
