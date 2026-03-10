#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include "Source/DirectX/ShaderProgram.h"
#include "Source/DirectX/TransformCB.h"
#include "Source/DirectX/Texture.h"
#include "Source/DirectX/FBX.h"
#include "Source/DirectX/Camera.h"
#include "Source/DirectX/Material.h"
#include "Source/DirectX/PhysicsWorld.h" // AABB 定義を利用

//==================================================
// Model（FBX 専用）
// 変更点：FBX から得たローカル AABB を保持し、
//         BuildWorld を使って 8 コーナーを変換 → ワールド AABB を算出する API を追加。
//==================================================
class Model
{
public:
    Model() = default;
    ~Model() { Release(); }

    bool Initialize(ID3D11Device* device, ShaderProgram* shader, TransformCB* transformCB);
    bool LoadFBX(ID3D11Device* device, const wchar_t* fbxPath);

    void SetTexture(Texture* textureMgr, int activeIndex);
    void SetSRVSampler(ID3D11ShaderResourceView* srv, ID3D11SamplerState* sampler);
    void SetMaterial(const Material& mat) {
        m_srv = mat.srv; m_sampler = mat.sampler; m_texMgr = nullptr; m_texIndex = -1;
    }

    // 変換
    void SetPosition(const DirectX::XMFLOAT3& p);
    void SetRotationEuler(const DirectX::XMFLOAT3& rDegXYZ);
    void SetScale(const DirectX::XMFLOAT3& s);

    // 描画
    void Render(ID3D11DeviceContext* ctx, const Camera& cam);

    // 後始末
    void Release();

    // 位置取得
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }
    DirectX::XMFLOAT3 GetScale()    const { return m_scale; }
    DirectX::XMFLOAT3 GetRotationDeg() const { return m_rotDeg; }

    // ローカルAABB取得（モデル原点基準）
    void GetLocalBounds(DirectX::XMFLOAT3& outMin, DirectX::XMFLOAT3& outMax) const
    {
        outMin = m_localMin;
        outMax = m_localMax;
    }

    void ExtractWorldTriangles(std::vector<WorldTriangle>& out) const;

    // ワールド AABB（回転込みで正確）
    void ComputeWorldAABB(AABB& out) const;

private:
    ShaderProgram* m_shader = nullptr;
    TransformCB* m_cb = nullptr;

    FBX   m_fbx;
    bool  m_fbxLoaded = false;

    // ローカル AABB（FBX 読み込み時にセット）
    DirectX::XMFLOAT3 m_localMin{ 0,0,0 };
    DirectX::XMFLOAT3 m_localMax{ 0,0,0 };

    // テクスチャ
    Texture* m_texMgr = nullptr;
    int                       m_texIndex = -1;
    ID3D11ShaderResourceView* m_srv = nullptr;
    ID3D11SamplerState* m_sampler = nullptr;

    // 変換
    DirectX::XMFLOAT3 m_pos{ 0,0,0 };
    DirectX::XMFLOAT3 m_rotDeg{ 0,0,0 };
    DirectX::XMFLOAT3 m_scale{ 1,1,1 };

    DirectX::XMMATRIX BuildWorld() const;
    void BindTexturePS(ID3D11DeviceContext* ctx) const;
};
