#include "Source/DirectX/Model.h"
using namespace DirectX;

bool Model::Initialize(ID3D11Device* device, TexShader* shader, TransformCB* transformCB)
{
    if (!device || !shader || !transformCB) return false;
    m_shader = shader;
    m_cb = transformCB;
    m_type = MeshType::Quad;
    m_pos = { 0,0,0 };
    m_rotDeg = { 0,0,0 };
    m_scale = { 1,1,1 };
    m_texMgr = nullptr;
    m_texIndex = -1;
    m_srv = nullptr;
    m_sampler = nullptr;
    m_fbxLoaded = false;
    return true;
}

bool Model::CreateQuad(ID3D11Device* device)
{
    m_type = MeshType::Quad;
    return m_quad.Initialize(device); // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)
}

bool Model::LoadFBX(ID3D11Device* device, const wchar_t* fbxPath)
{
    m_type = MeshType::FBX;
    if (!m_fbx.Initialize())                 return false; // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)
    if (!m_fbx.LoadMesh(device, fbxPath))    return false; // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)
    m_fbxLoaded = true;
    return true;
}

void Model::SetTexture(Texture* textureMgr, int activeIndex)
{
    m_texMgr = textureMgr;
    m_texIndex = activeIndex;
    m_srv = nullptr;
    m_sampler = nullptr;
}

void Model::SetSRVSampler(ID3D11ShaderResourceView* srv, ID3D11SamplerState* sampler)
{
    m_srv = srv;
    m_sampler = sampler;
    m_texMgr = nullptr;
    m_texIndex = -1;
}

void Model::SetPosition(const XMFLOAT3& p) { m_pos = p; }
void Model::SetRotationEuler(const XMFLOAT3& r) { m_rotDeg = r; }
void Model::SetScale(const XMFLOAT3& s) { m_scale = s; }

XMMATRIX Model::BuildWorld() const
{
    XMMATRIX T = XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
    XMMATRIX Rx = XMMatrixRotationX(XMConvertToRadians(m_rotDeg.x));
    XMMATRIX Ry = XMMatrixRotationY(XMConvertToRadians(m_rotDeg.y));
    XMMATRIX Rz = XMMatrixRotationZ(XMConvertToRadians(m_rotDeg.z));
    XMMATRIX S = XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
    return S * (Rz * Ry * Rx) * T;
}

void Model::BindTexturePS(ID3D11DeviceContext* ctx) const
{
    if (!ctx) return;

    // 個別 SRV/Sampler が設定されていればそれを使う
    if (m_srv || m_sampler)
    {
        ID3D11ShaderResourceView* srv = m_srv;
        ID3D11SamplerState* smp = m_sampler;
        if (srv) ctx->PSSetShaderResources(0, 1, &srv);
        if (smp) ctx->PSSetSamplers(0, 1, &smp);
        return;
    }

    // 外部 Texture 管理を使う場合
    if (m_texMgr && m_texIndex >= 0)
    {
        const_cast<Texture*>(m_texMgr)->SetActive(m_texIndex);
        m_texMgr->BindPS(ctx, 0); // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)
    }
}

void Model::Render(ID3D11DeviceContext* ctx, const Camera& cam)
{
    if (!ctx || !m_shader || !m_cb) return;

    // パイプライン（IA 入力レイアウト、VS/PS）をセット
    m_shader->Set(ctx); // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // WVP + World を更新（b0 へ転送）
    XMMATRIX world = BuildWorld();
    XMMATRIX view = cam.GetView();
    XMMATRIX proj = cam.GetProj();
    XMMATRIX wvp = world * view * proj;
    m_cb->Update(ctx, wvp, world);
    m_cb->BindVS(ctx); // b0 // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // テクスチャを PS へバインド
    BindTexturePS(ctx);

    // メッシュ描画
    switch (m_type)
    {
    case MeshType::Quad:
        m_quad.Bind(ctx);
        m_quad.Draw(ctx);
        break;
    case MeshType::FBX:
        if (m_fbxLoaded) { m_fbx.Draw(ctx); } // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)
        break;
    }
}

void Model::Release()
{
    // メッシュ解放
    m_quad.Release();
    if (m_fbxLoaded) { m_fbx.Release(); m_fbxLoaded = false; }

    // 共有リソースは所有しないので触らない
    m_shader = nullptr;
    m_cb = nullptr;
    m_texMgr = nullptr;
    m_texIndex = -1;
    m_srv = nullptr;
    m_sampler = nullptr;
}
