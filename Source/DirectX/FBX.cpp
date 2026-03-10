#include "Source/DirectX/FBX.h"
#include <windows.h>
#include <vector>
#undef max
#undef min
using namespace DirectX;

// デバッグ出力
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

// 頂点型（TexShader 用に合わせる）
struct FBXVertex {
    XMFLOAT3 pos;
    XMFLOAT2 uv;
    XMFLOAT3 nrm;
    XMFLOAT4 tan;
};

std::string FBX::WideToUtf8(const wchar_t* ws)
{
    if (!ws) return {};
    int len = ::WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(len - 1, '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, ws, -1, out.data(), len, nullptr, nullptr);
    return out;
}

std::wstring FBX::Utf8ToWide(const char* s)
{
    if (!s) return {};
    int len = ::MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    if (len <= 1) return {};
    std::wstring out(len - 1, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s, -1, out.data(), len);
    return out;
}

bool FBX::Initialize()
{
    Release();
    m_manager = FbxManager::Create();
    if (!m_manager) { DBG(L"[FBX] FbxManager::Create failed.\n"); return false; }
    FbxIOSettings* ios = FbxIOSettings::Create(m_manager, IOSROOT);
    m_manager->SetIOSettings(ios);
    m_scene = FbxScene::Create(m_manager, "Scene");
    if (!m_scene) { DBG(L"[FBX] FbxScene::Create failed.\n"); return false; }
    return true;
}

// 先頭 Mesh を探す
static FbxMesh* FindFirstMesh(FbxNode* node)
{
    if (!node) return nullptr;
    FbxNodeAttribute* attr = node->GetNodeAttribute();
    if (attr && attr->GetAttributeType() == FbxNodeAttribute::eMesh)
        return static_cast<FbxMesh*>(attr);
    const int childCount = node->GetChildCount();
    for (int i = 0; i < childCount; ++i)
        if (auto* m = FindFirstMesh(node->GetChild(i))) return m;
    return nullptr;
}

bool FBX::LoadMesh(ID3D11Device* device, const wchar_t* fbxPath)
{
    if (!m_manager || !m_scene) { DBG(L"[FBX] Manager/Scene not initialized.\n"); return false; }
    if (!device || !fbxPath) { DBG(L"[FBX] Invalid device or path.\n"); return false; }

    // Import
    FbxImporter* importer = FbxImporter::Create(m_manager, "");
    std::string pathUtf8 = WideToUtf8(fbxPath);
    if (!importer->Initialize(pathUtf8.c_str(), -1, m_manager->GetIOSettings()))
    {
        DBG(L"[FBX] Importer Initialize failed.\n"); importer->Destroy(); return false;
    }
    if (!importer->Import(m_scene))
    {
        DBG(L"[FBX] Import failed.\n"); importer->Destroy(); return false;
    }
    importer->Destroy();

    // DirectX 変換（左手/センチ）、三角形化
    FbxAxisSystem::DirectX.ConvertScene(m_scene);
    FbxSystemUnit::cm.ConvertScene(m_scene);
    FbxGeometryConverter converter(m_manager);
    if (!converter.Triangulate(m_scene, true))
    {
        DBG(L"[FBX] Triangulate failed.\n"); return false;
    }

    // 先頭 Mesh
    FbxNode* root = m_scene->GetRootNode();
    FbxMesh* mesh = FindFirstMesh(root);
    if (!mesh) { DBG(L"[FBX] No mesh found.\n"); return false; }

    // 法線・UV
    if (!mesh->GetElementNormal())
        if (!mesh->GenerateNormals(true, true))
        {
            DBG(L"[FBX] GenerateNormals failed.\n"); return false;
        }

    FbxString uvSetName;
    { FbxStringList uvSets; mesh->GetUVSetNames(uvSets); if (uvSets.GetCount() > 0) uvSetName = uvSets[0]; }

    // Diffuse テクスチャ最初のパス
    m_firstTexturePath.clear();
    {
        const int matCount = mesh->GetNode() ? mesh->GetNode()->GetMaterialCount() : 0;
        for (int m = 0; m < matCount; ++m)
        {
            FbxSurfaceMaterial* mat = mesh->GetNode()->GetMaterial(m);
            if (!mat) continue;
            FbxProperty prop = mat->FindProperty(FbxSurfaceMaterial::sDiffuse);
            const int texCount = prop.GetSrcObjectCount<FbxFileTexture>();
            for (int t = 0; t < texCount; ++t)
            {
                if (auto* tex = prop.GetSrcObject<FbxFileTexture>(t))
                {
                    const char* file = tex->GetFileName();
                    if (file && file[0]) { m_firstTexturePath = Utf8ToWide(file); break; }
                }
            }
            if (!m_firstTexturePath.empty()) break;
        }
    }

    // 頂点/インデックス
    std::vector<FBXVertex> vertices;
    std::vector<uint32_t>  indices;

    FbxVector4* ctrlPoints = mesh->GetControlPoints();
    const int ctrlCount = mesh->GetControlPointsCount();
    const int polyCount = mesh->GetPolygonCount();
    FbxNode* meshNode = mesh->GetNode();
    FbxAMatrix global = meshNode ? meshNode->EvaluateGlobalTransform() : FbxAMatrix();

    FbxLayerElementNormal* normals = mesh->GetElementNormal();
    FbxLayerElement::EMappingMode nrmMap = normals ? normals->GetMappingMode() : FbxLayerElement::eByPolygonVertex;
    FbxLayerElement::EReferenceMode nrmRef = normals ? normals->GetReferenceMode() : FbxLayerElement::eDirect;

    // ローカル AABB 初期化
    XMFLOAT3 bmin{ +FLT_MAX, +FLT_MAX, +FLT_MAX };
    XMFLOAT3 bmax{ -FLT_MAX, -FLT_MAX, -FLT_MAX };

    for (int p = 0; p < polyCount; ++p)
    {
        const int vertCount = mesh->GetPolygonSize(p);
        for (int v = 0; v < vertCount; ++v)
        {
            const int cpIndex = mesh->GetPolygonVertex(p, v);
            if (cpIndex < 0 || cpIndex >= ctrlCount) continue;

            FbxVector4 pos4 = ctrlPoints[cpIndex];
            pos4 = global.MultT(pos4); // ノードのグローバル変換を適用（ローカル空間≒ここでの空間）

            FbxVector2 uv{ 0.0, 0.0 }; bool unmapped = false;
            if (uvSetName.GetLen() > 0) mesh->GetPolygonVertexUV(p, v, uvSetName, uv, unmapped);

            FbxVector4 n{}; // 法線
            if (normals)
            {
                int nIndex = 0;
                if (nrmMap == FbxLayerElement::eByPolygonVertex) nIndex = mesh->GetPolygonVertexIndex(p) + v;
                else if (nrmMap == FbxLayerElement::eByControlPoint) nIndex = cpIndex;
                if (nrmRef == FbxLayerElement::eDirect) n = normals->GetDirectArray().GetAt(nIndex);
                else { int id = normals->GetIndexArray().GetAt(nIndex); n = normals->GetDirectArray().GetAt(id); }
            }

            FBXVertex vx;
            vx.pos = XMFLOAT3((float)pos4[0], (float)pos4[1], (float)pos4[2]);
            vx.uv = XMFLOAT2((float)uv[0], 1.0f - (float)uv[1]);
            vx.nrm = XMFLOAT3((float)n[0], (float)n[1], (float)n[2]);
            vx.tan = XMFLOAT4(0, 0, 0, 1);

            // AABB 更新
            bmin.x = std::min(bmin.x, vx.pos.x);
            bmin.y = std::min(bmin.y, vx.pos.y);
            bmin.z = std::min(bmin.z, vx.pos.z);
            bmax.x = std::max(bmax.x, vx.pos.x);
            bmax.y = std::max(bmax.y, vx.pos.y);
            bmax.z = std::max(bmax.z, vx.pos.z);

            vertices.push_back(vx);
            indices.push_back((uint32_t)indices.size());
        }
    }

    // ローカル AABB を保存
    m_localMin = bmin; m_localMax = bmax;

    // D3D VB/IB
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = (UINT)(vertices.size() * sizeof(FBXVertex));
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{ vertices.data(), 0, 0 };
        if (m_vb) { m_vb->Release(); m_vb = nullptr; }
        HRESULT hr = device->CreateBuffer(&bd, &init, &m_vb);
        if (FAILED(hr) || !m_vb) { DBG(L"[FBX] CreateBuffer(VB) failed.\n"); return false; }
    }
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = (UINT)(indices.size() * sizeof(uint32_t));
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{ indices.data(), 0, 0 };
        if (m_ib) { m_ib->Release(); m_ib = nullptr; }
        HRESULT hr = device->CreateBuffer(&bd, &init, &m_ib);
        if (FAILED(hr) || !m_ib) { DBG(L"[FBX] CreateBuffer(IB) failed.\n"); return false; }
    }

    m_triangles.clear();
    m_triangles.reserve(indices.size() / 3);
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        const auto i0 = indices[i + 0];
        const auto i1 = indices[i + 1];
        const auto i2 = indices[i + 2];
        FBXTriangle tri;
        tri.v0 = vertices[i0].pos;
        tri.v1 = vertices[i1].pos;
        tri.v2 = vertices[i2].pos;
        m_triangles.push_back(tri);
    }

    m_indexCount = (UINT)indices.size();
    return true;
}

void FBX::Draw(ID3D11DeviceContext* ctx) const
{
    if (!ctx || !m_vb || !m_ib || m_indexCount == 0) return;
    UINT stride = sizeof(FBXVertex), offset = 0;
    ctx->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    ctx->IASetIndexBuffer(m_ib, DXGI_FORMAT_R32_UINT, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->DrawIndexed(m_indexCount, 0, 0);
}

void FBX::Release()
{
    if (m_vb) { m_vb->Release(); m_vb = nullptr; }
    if (m_ib) { m_ib->Release(); m_ib = nullptr; }
    m_indexCount = 0;
    if (m_scene) { m_scene->Destroy();   m_scene = nullptr; }
    if (m_manager) { m_manager->Destroy(); m_manager = nullptr; }
    m_firstTexturePath.clear();
    m_localMin = { 0,0,0 };
    m_localMax = { 0,0,0 };
}
