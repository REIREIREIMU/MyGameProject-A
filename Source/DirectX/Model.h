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

class Model
{
public:
    enum class MeshType { Quad, FBX };

    Model() = default;
    ~Model() { Release(); }

    //初期化：シェーダ／定数バッファは外部共有を使う（使い回しにより効率化）
    bool Initialize(ID3D11Device* device,
        TexShader* shader,
        TransformCB* transformCB);

    //メッシュを作成（Quad）
    bool CreateQuad(ID3D11Device* device);

    //メッシュを読み込み（FBX）
    bool LoadFBX(ID3D11Device* device, const wchar_t* fbxPath);

    //テクスチャの設定（外部管理の Texture のアクティブを使う or 専用 SRV/Sampler を設定）
    void SetTexture(Texture* textureMgr, int activeIndex);
    void SetSRVSampler(ID3D11ShaderResourceView* srv, ID3D11SamplerState* sampler);

    //ワールド変換の設定
    void SetPosition(const DirectX::XMFLOAT3& p);
    void SetRotationEuler(const DirectX::XMFLOAT3& rDegXYZ); //Z-upでもXYZ採用
    void SetScale(const DirectX::XMFLOAT3& s);

    //描画（Camera の View/Proj を受け取り、WVP を更新して描画）
    void Render(ID3D11DeviceContext* ctx, const Camera& cam);

    //後始末
    void Release();

    //メッシュ種別
    MeshType GetMeshType() const { return m_type; }

private:
    //依存（外部共有）：パイプライン（VS/PS/InputLayout）、TransformCB
    TexShader* m_shader = nullptr;
    TransformCB* m_cb = nullptr;

    //所有：メッシュ（Quad or FBX）
    MeshType     m_type = MeshType::Quad;
    Quad         m_quad;
    FBX          m_fbx;
    bool         m_fbxLoaded = false;

    //テクスチャ
    Texture* m_texMgr = nullptr;  //外部のTexture管理を使う場合
    int m_texIndex = -1;

    ID3D11ShaderResourceView* m_srv = nullptr;      //個別SRV
    ID3D11SamplerState* m_sampler = nullptr;        //個別Sampler

    //ワールド変換（基本値）
    DirectX::XMFLOAT3 m_pos{ 0, 0, 0 };
    DirectX::XMFLOAT3 m_rotDeg{ 0, 0, 0 };
    DirectX::XMFLOAT3 m_scale{ 1, 1, 1 };

    //World 行列を組み立て
    DirectX::XMMATRIX BuildWorld() const;

    //Texture を PS へバインド
    void BindTexturePS(ID3D11DeviceContext* ctx) const;
};
