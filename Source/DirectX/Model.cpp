#include "Source/DirectX/Model.h"
#undef max
#undef min
using namespace DirectX;

bool Model::Initialize(ID3D11Device* device, ShaderProgram* shader, TransformCB* transformCB)
{
    if (!device || !shader || !transformCB) return false;
    m_shader = shader;
    m_cb = transformCB;
    m_pos = { 0,0,0 }; m_rotDeg = { 0,0,0 }; m_scale = { 1,1,1 };
    m_texMgr = nullptr; m_texIndex = -1; m_srv = nullptr; m_sampler = nullptr;
    m_fbxLoaded = false;
    m_localMin = { 0,0,0 }; m_localMax = { 0,0,0 };
    return true;
}

bool Model::LoadFBX(ID3D11Device* device, const wchar_t* fbxPath)
{
    m_fbxLoaded = false;
    if (!m_fbx.Initialize()) return false;
    if (!m_fbx.LoadMesh(device, fbxPath)) return false;
    m_fbx.GetLocalBounds(m_localMin, m_localMax); // ★ ローカル AABB を保持
    m_fbxLoaded = true;
    return true;
}

void Model::SetTexture(Texture* textureMgr, int activeIndex)
{
    m_texMgr = textureMgr; m_texIndex = activeIndex; m_srv = nullptr; m_sampler = nullptr;
}

void Model::SetSRVSampler(ID3D11ShaderResourceView* srv, ID3D11SamplerState* sampler)
{
    m_srv = srv; m_sampler = sampler; m_texMgr = nullptr; m_texIndex = -1;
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
    if (m_srv || m_sampler)
    {
        ID3D11ShaderResourceView* srv = m_srv;
        ID3D11SamplerState* smp = m_sampler;
        if (srv) ctx->PSSetShaderResources(0, 1, &srv);
        if (smp) ctx->PSSetSamplers(0, 1, &smp);
        return;
    }
    if (m_texMgr && m_texIndex >= 0)
    {
        const_cast<Texture*>(m_texMgr)->SetActive(m_texIndex);
        m_texMgr->BindPS(ctx, 0);
    }
}

void Model::Render(ID3D11DeviceContext* ctx, const Camera& cam)
{
    if (!ctx || !m_shader || !m_cb) return;

    m_shader->Set(ctx);

    XMMATRIX world = BuildWorld();
    XMMATRIX view = cam.GetView();
    XMMATRIX proj = cam.GetProj();
    XMMATRIX wvp = world * view * proj;
    m_cb->Update(ctx, wvp, world);
    m_cb->BindVS(ctx); // b0

    BindTexturePS(ctx);

    if (m_fbxLoaded) m_fbx.Draw(ctx);
}

void Model::ExtractWorldTriangles(std::vector<WorldTriangle>& out) const
{
    out.clear();
    if (!m_fbxLoaded) return;

    // FBXからローカル三角形を取得
    std::vector<FBXTriangle> locals;
    m_fbx.GetLocalTriangles(locals);

    using namespace DirectX;
    const XMMATRIX W = BuildWorld();

    out.reserve(locals.size());
    for (const auto& t : locals) {
        WorldTriangle wt;
        XMVECTOR p0 = XMVector3TransformCoord(XMLoadFloat3(&t.v0), W);
        XMVECTOR p1 = XMVector3TransformCoord(XMLoadFloat3(&t.v1), W);
        XMVECTOR p2 = XMVector3TransformCoord(XMLoadFloat3(&t.v2), W);
        XMStoreFloat3(&wt.v0, p0);
        XMStoreFloat3(&wt.v1, p1);
        XMStoreFloat3(&wt.v2, p2);
        out.push_back(wt);
    }
}

// ワールド AABB（回転込み）
void Model::ComputeWorldAABB(AABB& out) const
{
    // ローカル AABB の 8 コーナーを列挙
    const float xmin = m_localMin.x, ymin = m_localMin.y, zmin = m_localMin.z;
    const float xmax = m_localMax.x, ymax = m_localMax.y, zmax = m_localMax.z;

    const XMVECTOR corners[8] = {
        XMVectorSet(xmin, ymin, zmin, 1), XMVectorSet(xmax, ymin, zmin, 1),
        XMVectorSet(xmin, ymax, zmin, 1), XMVectorSet(xmax, ymax, zmin, 1),
        XMVectorSet(xmin, ymin, zmax, 1), XMVectorSet(xmax, ymin, zmax, 1),
        XMVectorSet(xmin, ymax, zmax, 1), XMVectorSet(xmax, ymax, zmax, 1),
    };

    XMMATRIX W = BuildWorld();
    XMFLOAT3 bmin{ +FLT_MAX, +FLT_MAX, +FLT_MAX };
    XMFLOAT3 bmax{ -FLT_MAX, -FLT_MAX, -FLT_MAX };

    for (int i = 0; i < 8; ++i)
    {
        XMVECTOR w = XMVector3TransformCoord(corners[i], W);
        XMFLOAT3 p; XMStoreFloat3(&p, w);
        bmin.x = std::min(bmin.x, p.x);
        bmin.y = std::min(bmin.y, p.y);
        bmin.z = std::min(bmin.z, p.z);
        bmax.x = std::max(bmax.x, p.x);
        bmax.y = std::max(bmax.y, p.y);
        bmax.z = std::max(bmax.z, p.z);
    }

    out.min = bmin; out.max = bmax;
}

void Model::Release()
{
    if (m_fbxLoaded) { m_fbx.Release(); m_fbxLoaded = false; }
    m_shader = nullptr; m_cb = nullptr;
    m_texMgr = nullptr; m_texIndex = -1;
    m_srv = nullptr; m_sampler = nullptr;
    m_localMin = { 0,0,0 }; m_localMax = { 0,0,0 };
}
