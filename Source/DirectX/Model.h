#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include "Source/DirectX/TexShader.h"
#include "Source/DirectX/TransformCB.h"
#include "Source/DirectX/Texture.h"
#include "Source/DirectX/Quad.h"
#include "Source/DirectX/FBX.h"
#include "Source/DirectX/Camera.h"
#include "Source/DirectX/Material.h"
//==================================================
// Model
// 役割：Quad/FBX のメッシュ描画ラッパ
// ・共有シェーダ（TexShader）＋ TransformCB(b0) ＋ Texture 管理
// ・位置/回転/スケールから World 行列を組み立て、WVP+World を更新して描画
//==================================================
class Model
{
public:
    enum class MeshType { Quad, FBX };
    Model() = default;
    ~Model() { Release(); }

    bool Initialize(ID3D11Device* device,
        TexShader* shader,
        TransformCB* transformCB);

    bool CreateQuad(ID3D11Device* device);
    bool LoadFBX(ID3D11Device* device, const wchar_t* fbxPath);

    // テクスチャの設定（Texture 管理のアクティブを使う or 個別 SRV/Sampler を設定）
    void SetTexture(Texture* textureMgr, int activeIndex);
    void SetSRVSampler(ID3D11ShaderResourceView* srv, ID3D11SamplerState* sampler);

    // 追加：Material を直接設定（SRV/Sampler を一括）
    void SetMaterial(const Material& mat)
    {
        m_srv = mat.srv;
        m_sampler = mat.sampler;
        m_texMgr = nullptr;
        m_texIndex = -1;
    }

    // ワールド変換
    void SetPosition(const DirectX::XMFLOAT3& p);
    void SetRotationEuler(const DirectX::XMFLOAT3& rDegXYZ);
    void SetScale(const DirectX::XMFLOAT3& s);

    // 描画（Camera の View/Proj を受け取り、WVP+World を更新して描画）
    void Render(ID3D11DeviceContext* ctx, const Camera& cam);

    // 後始末
    void Release();

    // メッシュ種別
    MeshType GetMeshType() const { return m_type; }

    // 位置取得（例：TPS ターゲット位置）
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

private:
    TexShader* m_shader = nullptr;
    TransformCB* m_cb = nullptr;

    MeshType m_type = MeshType::Quad;
    Quad     m_quad;
    FBX      m_fbx;
    bool     m_fbxLoaded = false;

    // テクスチャ（外部管理 or 個別 SRV/Sampler）
    Texture* m_texMgr = nullptr;
    int      m_texIndex = -1;
    ID3D11ShaderResourceView* m_srv = nullptr;
    ID3D11SamplerState* m_sampler = nullptr;

    // ワールド変換（基本値）
    DirectX::XMFLOAT3 m_pos{ 0, 0, 0 };
    DirectX::XMFLOAT3 m_rotDeg{ 0, 0, 0 };
    DirectX::XMFLOAT3 m_scale{ 1, 1, 1 };

    // World 行列を組み立て
    DirectX::XMMATRIX BuildWorld() const;

    // Texture を PS へバインド
    void BindTexturePS(ID3D11DeviceContext* ctx) const;
};
