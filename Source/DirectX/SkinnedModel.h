#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <vector>
#include "Source/DirectX/SkinShader.h"
#include "Source/DirectX/TransformCB.h"
#include "Source/DirectX/BonesCB.h"
#include "Source/DirectX/Texture.h"
//==================================================
// SkinnedModel
// 役割：FBX のスキンメッシュを読み込み、ボーン行列を更新して描画
// ・最小構成：1クリップ再生前提、最大64ボーン
// ・Animator からボーン行列を受け取り、b2 へパレット更新
// ・b0 へ WVP + World を送る（SkinningShader.hlsl に準拠）
//==================================================
class Animator; // 前方宣言
class SkinnedModel
{
public:
    SkinnedModel() = default;
    ~SkinnedModel() { Release(); }

    bool Initialize(ID3D11Device* device,
        SkinShader* shader,
        TransformCB* tcb,
        BonesCB* bcb);
    bool LoadSkinnedFBX(ID3D11Device* device, const wchar_t* fbxPath);
    void SetTexture(Texture* texMgr, int activeIndex);
    void SetPosition(const DirectX::XMFLOAT3& p);
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

    // ボーン行列を更新して描画
    void Render(ID3D11DeviceContext* ctx,
        const DirectX::XMMATRIX& view,
        const DirectX::XMMATRIX& proj,
        const DirectX::XMMATRIX* boneMatrices,
        int boneCount);
    void Release();

private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT3 nrm;
        DirectX::XMFLOAT2 uv;
        UINT  bi[4];
        DirectX::XMFLOAT4 bw;
    };

    SkinShader* m_shader = nullptr;
    TransformCB* m_tcb = nullptr;
    BonesCB* m_bcb = nullptr;
    Texture* m_texMgr = nullptr;
    int          m_texIndex = -1;

    ID3D11Buffer* m_vb = nullptr;
    ID3D11Buffer* m_ib = nullptr;
    UINT          m_indexCount = 0;

    DirectX::XMFLOAT3 m_pos{ 0,0,0 };
    DirectX::XMFLOAT3 m_rotDeg{ 0,0,0 };
    DirectX::XMFLOAT3 m_scale{ 1,1,1 };

    DirectX::XMMATRIX BuildWorld() const;
};
