#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <string>
#include <fbxsdk.h>
#include <vector>

//==================================================
// FBX
// 役割：FBX ファイルからメッシュ（POSITION+TEXCOORD+NORMAL+TANGENT）を読み込み、VB/IB を作成。
// 変更点：読み込み時に「ローカル座標系のバウンディングボックス（min/max）」を記録し、
//         GetLocalBounds で取得できるようにした。
//==================================================
struct FBXTriangle {
    DirectX::XMFLOAT3 v0, v1, v2; // ローカル座標（三角形の3頂点）
};

class FBX
{
public:
    FBX() = default;
    ~FBX() { Release(); }

    bool Initialize();
    bool LoadMesh(ID3D11Device* device, const wchar_t* fbxPath);

    void Draw(ID3D11DeviceContext* ctx) const;
    void Release();

    std::wstring GetFirstDiffuseTexturePath() const { return m_firstTexturePath; }
    UINT GetIndexCount() const { return m_indexCount; }

    // ローカル AABB（メッシュ座標系）の取得
    void GetLocalBounds(DirectX::XMFLOAT3& outMin, DirectX::XMFLOAT3& outMax) const
    {
        outMin = m_localMin; outMax = m_localMax;
    }

    void GetLocalTriangles(std::vector<FBXTriangle>& out) const {
        out = m_triangles; // コピーでOK（必要なら参照返しに変更）
    }

private:
    static std::string  WideToUtf8(const wchar_t* ws);
    static std::wstring Utf8ToWide(const char* s);

    // FBX SDK
    FbxManager* m_manager = nullptr;
    FbxScene* m_scene = nullptr;

    // D3D リソース
    ID3D11Buffer* m_vb = nullptr;
    ID3D11Buffer* m_ib = nullptr;
    UINT          m_indexCount = 0;

    // 最初の Diffuse テクスチャパス
    std::wstring m_firstTexturePath;

    // ローカル AABB（LoadMesh 時に頂点を走査して更新）
    DirectX::XMFLOAT3 m_localMin{ 0,0,0 };
    DirectX::XMFLOAT3 m_localMax{ 0,0,0 };

    // ローカル三角形
    std::vector<FBXTriangle> m_triangles; 
};
