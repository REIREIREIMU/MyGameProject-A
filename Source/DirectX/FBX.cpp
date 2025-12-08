#include "Source/DirectX/FBX.h"
#include <windows.h>
#include <vector>

//==================================================
// FBX 実装
// ・FBXを読み込み、DirectX向け（左手座標・センチメートル）に変換
// ・三角形化済みのメッシュから頂点配列（pos+uv）とインデックスを生成
// ・D3D11のVB/IBを作成して DrawIndexed 可能に
//==================================================

// 既存TexShaderの入力レイアウトに合わせた頂点型
struct FBXVertex {
    DirectX::XMFLOAT3 pos;     // 位置
    DirectX::XMFLOAT2 uv;      // UV
    DirectX::XMFLOAT3 nrm;     // 法線
    DirectX::XMFLOAT4 tan;     // タンジェント（wは手性）
};

// デバッグ出力
static void DBG(const wchar_t* msg) { OutputDebugStringW(msg); }

// 文字列ユーティリティ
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
    if (!m_manager) {
        DBG(L"[FBX] FbxManager::Create failed.\n");
        return false;
    }
    FbxIOSettings* ios = FbxIOSettings::Create(m_manager, IOSROOT);
    m_manager->SetIOSettings(ios);
    m_scene = FbxScene::Create(m_manager, "Scene");
    if (!m_scene) {
        DBG(L"[FBX] FbxScene::Create failed.\n");
        return false;
    }
    return true;
}

// 最初の Mesh を探す
static FbxMesh* FindFirstMesh(FbxNode* node)
{
    if (!node) return nullptr;
    FbxNodeAttribute* attr = node->GetNodeAttribute();
    if (attr && attr->GetAttributeType() == FbxNodeAttribute::eMesh) {
        return static_cast<FbxMesh*>(attr);
    }
    const int childCount = node->GetChildCount();
    for (int i = 0; i < childCount; ++i) {
        if (auto* m = FindFirstMesh(node->GetChild(i))) return m;
    }
    return nullptr;
}

bool FBX::LoadMesh(ID3D11Device* device, const wchar_t* fbxPath)
{
    if (!m_manager || !m_scene) {
        DBG(L"[FBX] Manager/Scene not initialized.\n");
        return false;
    }
    if (!device || !fbxPath) {
        DBG(L"[FBX] Invalid device or path.\n");
        return false;
    }

    // Import
    FbxImporter* importer = FbxImporter::Create(m_manager, "");
    std::string pathUtf8 = WideToUtf8(fbxPath);
    if (!importer->Initialize(pathUtf8.c_str(), -1, m_manager->GetIOSettings())) {
        DBG(L"[FBX] Importer Initialize failed.\n");
        importer->Destroy();
        return false;
    }
    if (!importer->Import(m_scene)) {
        DBG(L"[FBX] Importer Import failed.\n");
        importer->Destroy();
        return false;
    }
    importer->Destroy();

    // 軸・単位の DirectX 変換（左手座標・センチメートル）
    FbxAxisSystem::DirectX.ConvertScene(m_scene);
    FbxSystemUnit::cm.ConvertScene(m_scene);

    // 三角形化：描画を簡易化（必須）
    FbxGeometryConverter converter(m_manager);
    if (!converter.Triangulate(m_scene, /*replace*/true)) {
        DBG(L"[FBX] Triangulate failed.\n");
        return false;
    }

    // 先頭 Mesh を取得
    FbxNode* root = m_scene->GetRootNode();
    FbxMesh* mesh = FindFirstMesh(root);
    if (!mesh) {
        DBG(L"[FBX] No mesh found.\n");
        return false;
    }

    // 法線レイヤ確認・生成
    if (!mesh->GetElementNormal())
    {
        if (!mesh->GenerateNormals(/*overwrite=*/true, true)) {
            DBG(L"[FBX] GenerateNormals failed.\n");
            return false;
        }
    }

    // UV セット名（最初の UV を使用）
    FbxString uvSetName;
    {
        FbxStringList uvSets;
        mesh->GetUVSetNames(uvSets);
        if (uvSets.GetCount() > 0) {
            uvSetName = uvSets[0];
        }
    }

    // Diffuse テクスチャの最初のパス（任意）
    m_firstTexturePath.clear();
    {
        const int matCount = mesh->GetNode() ? mesh->GetNode()->GetMaterialCount() : 0;
        for (int m = 0; m < matCount; ++m) {
            FbxSurfaceMaterial* mat = mesh->GetNode()->GetMaterial(m);
            if (!mat) continue;
            FbxProperty prop = mat->FindProperty(FbxSurfaceMaterial::sDiffuse);
            const int texCount = prop.GetSrcObjectCount<FbxFileTexture>();
            for (int t = 0; t < texCount; ++t) {
                FbxFileTexture* tex = prop.GetSrcObject<FbxFileTexture>(t);
                if (!tex) continue;
                const char* file = tex->GetFileName();
                if (file && file[0]) {
                    m_firstTexturePath = Utf8ToWide(file);
                    break;
                }
            }
            if (!m_firstTexturePath.empty()) break;
        }
    }

    // 頂点・インデックス生成（三角形化済み）
    std::vector<FBXVertex>   vertices;
    std::vector<uint32_t>    indices;

    FbxVector4* ctrlPoints = mesh->GetControlPoints();
    const int ctrlCount = mesh->GetControlPointsCount();
    const int polyCount = mesh->GetPolygonCount();

    FbxNode* meshNode = mesh->GetNode();
    FbxAMatrix global = meshNode ? meshNode->EvaluateGlobalTransform() : FbxAMatrix();

    // 法線レイヤ取得
    FbxLayerElementNormal* normals = mesh->GetElementNormal();
    FbxLayerElement::EMappingMode nrmMap = normals ? normals->GetMappingMode() : FbxLayerElement::eByPolygonVertex;
    FbxLayerElement::EReferenceMode nrmRef = normals ? normals->GetReferenceMode() : FbxLayerElement::eDirect;

    for (int p = 0; p < polyCount; ++p)
    {
        const int vertCount = mesh->GetPolygonSize(p); // 三角形化後なら 3
        for (int v = 0; v < vertCount; ++v)
        {
            const int cpIndex = mesh->GetPolygonVertex(p, v);
            if (cpIndex < 0 || cpIndex >= ctrlCount) {
                // DBG(L"[FBX] Invalid control point index.\n");
                continue;
            }

            FbxVector4 pos4 = ctrlPoints[cpIndex];
            pos4 = global.MultT(pos4); // ノードのグローバル変換を適用

            // UV（最初の UV セット）を取得
            FbxVector2 uv{ 0.0, 0.0 };
            bool unmapped = false;
            if (uvSetName.GetLen() > 0) {
                mesh->GetPolygonVertexUV(p, v, uvSetName, uv, unmapped);
            }

            // 法線の取得
            FbxVector4 n{};
            if (normals)
            {
                int nIndex = 0;
                if (nrmMap == FbxLayerElement::eByPolygonVertex)
                {
                    nIndex = mesh->GetPolygonVertexIndex(p) + v;
                }
                else if (nrmMap == FbxLayerElement::eByControlPoint)
                {
                    nIndex = cpIndex;
                }

                if (nrmRef == FbxLayerElement::eDirect)
                {
                    n = normals->GetDirectArray().GetAt(nIndex);
                }
                else // eIndexToDirect
                {
                    int id = normals->GetIndexArray().GetAt(nIndex);
                    n = normals->GetDirectArray().GetAt(id);
                }
            }

            FBXVertex vx;
            vx.pos = DirectX::XMFLOAT3(
                static_cast<float>(pos4[0]),
                static_cast<float>(pos4[1]),
                static_cast<float>(pos4[2]));
            vx.uv = DirectX::XMFLOAT2(
                static_cast<float>(uv[0]),
                1.0f - static_cast<float>(uv[1])); // V反転（必要に応じて）
            vx.nrm = DirectX::XMFLOAT3(
                static_cast<float>(n[0]),
                static_cast<float>(n[1]),
                static_cast<float>(n[2]));
            vx.tan = DirectX::XMFLOAT4(0, 0, 0, 1); // 後で計算

            vertices.push_back(vx);

            // 連番インデックス
            indices.push_back(static_cast<uint32_t>(indices.size()));
        }
    }

    // タンジェント計算（MikkTSpace簡略版ではなく、三角形ごとに累積→正規化）
    // ※ 正確な接空間が必要なら専用ライブラリを使う。ここでは最小実装。
    {
        // 各頂点のタンジェント累積値（後で正規化する）
        std::vector<DirectX::XMFLOAT3> tanSum(vertices.size(), DirectX::XMFLOAT3(0, 0, 0));

        // 全インデックスを三角形単位で処理（i, i+1, i+2 が1つの三角形）
        for (size_t i = 0; i + 2 < indices.size(); i += 3)
        {
            uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
            auto& v0 = vertices[i0]; auto& v1 = vertices[i1]; auto& v2 = vertices[i2];

            using namespace DirectX;
            XMVECTOR p0 = XMLoadFloat3(&v0.pos);
            XMVECTOR p1 = XMLoadFloat3(&v1.pos);
            XMVECTOR p2 = XMLoadFloat3(&v2.pos);

            float u0 = v0.uv.x, v0u = v0.uv.y;
            float u1 = v1.uv.x, v1u = v1.uv.y;
            float u2 = v2.uv.x, v2u = v2.uv.y;

            float x1 = XMVectorGetX(p1) - XMVectorGetX(p0);
            float y1 = XMVectorGetY(p1) - XMVectorGetY(p0);
            float z1 = XMVectorGetZ(p1) - XMVectorGetZ(p0);
            float x2 = XMVectorGetX(p2) - XMVectorGetX(p0);
            float y2 = XMVectorGetY(p2) - XMVectorGetY(p0);
            float z2 = XMVectorGetZ(p2) - XMVectorGetZ(p0);

            float s1 = u1 - u0, t1 = v1u - v0u;
            float s2 = u2 - u0, t2 = v2u - v0u;

            float r = (s1 * t2 - s2 * t1);
            if (fabsf(r) < 1e-8f) r = 1e-8f;     // UVが退化している場合のゼロ割り保護
            r = 1.0f / r;

            // 三角形から導いたタンジェント（未正規化）
            DirectX::XMFLOAT3 tangent{
                (t2 * x1 - t1 * x2) * r,
                (t2 * y1 - t1 * y2) * r,
                (t2 * z1 - t1 * z2) * r
            };

            // 三角形の3頂点に同じタンジェント寄与を加算（累積）
            // ここではラムダ式は使わず、直接加算する。
            // 頂点 i0
            tanSum[i0].x += tangent.x;
            tanSum[i0].y += tangent.y;
            tanSum[i0].z += tangent.z;
            // 頂点 i1
            tanSum[i1].x += tangent.x;
            tanSum[i1].y += tangent.y;
            tanSum[i1].z += tangent.z;
            // 頂点 i2
            tanSum[i2].x += tangent.x;
            tanSum[i2].y += tangent.y;
            tanSum[i2].z += tangent.z;
        }

        // 正規化・手性の設定（ビットタンジェントは割愛）
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            auto& v = vertices[i];
            using namespace DirectX;
            XMVECTOR n = XMLoadFloat3(&v.nrm);
            XMVECTOR t = XMLoadFloat3(&tanSum[i]);

            // Gram-Schmidt 正規直交化：t = normalize(t - n * dot(n, t))
            t = XMVector3Normalize(XMVectorSubtract(t, XMVectorScale(n, XMVectorGetX(XMVector3Dot(n, t)))));

            DirectX::XMFLOAT3 t3;
            XMStoreFloat3(&t3, t);
            v.tan = DirectX::XMFLOAT4(t3.x, t3.y, t3.z, 1.0f); // w=1（手性は簡易処理）
        }
    }

    // D3D11 VB/IB 作成
    // VB
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(FBXVertex));
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{};
        init.pSysMem = vertices.data();
        if (m_vb) { m_vb->Release(); m_vb = nullptr; }
        HRESULT hr = device->CreateBuffer(&bd, &init, &m_vb);

        if (FAILED(hr) || !m_vb) {
            DBG(L"[FBX] CreateBuffer(VB) failed.\n");
            return false;
        }
    }
    // IB
    {
        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint32_t));
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA init{};
        init.pSysMem = indices.data();
        if (m_ib) { m_ib->Release(); m_ib = nullptr; }
        HRESULT hr = device->CreateBuffer(&bd, &init, &m_ib);
        if (FAILED(hr) || !m_ib) {
            DBG(L"[FBX] CreateBuffer(IB) failed.\n");
            return false;
        }
    }

    m_indexCount = static_cast<UINT>(indices.size());
    return true;
}

void FBX::Draw(ID3D11DeviceContext* ctx) const
{
    if (!ctx || !m_vb || !m_ib || m_indexCount == 0) return;
    UINT stride = sizeof(FBXVertex);
    UINT offset = 0;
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
}
