#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <string>
#include <fbxsdk.h> // FBX SDK を追加のインクルードに入れないと使えない

//==================================================
// FBX
// 役割：FBXファイルからメッシュ（POSITION + TEXCOORD）を読み込み、D3D11のVB/IBを作成
// ・FbxAxisSystem::DirectX, FbxSystemUnit::cm で DirectX 向けに変換（左手座標・センチメートル）
// ・UV は最初のUVセットを使用
// ・Diffuseテクスチャの最初のパスも取得（任意）
//==================================================
class FBX
{
public:
    FBX() = default;
    ~FBX() { Release(); }

    // 初期化（FbxManager/FbxScene を生成）
    bool Initialize();

    // メッシュ読み込み（FBXを Import → DirectX 変換 → 三角形化 → VB/IB作成）
    bool LoadMesh(ID3D11Device* device, const wchar_t* fbxPath);

    // 描画（IAへVB/IBをセットして DrawIndexed）
    void Draw(ID3D11DeviceContext* ctx) const;

    // 解放
    void Release();

    // モデルから見つかった Diffuse テクスチャの最初のパス
    std::wstring GetFirstDiffuseTexturePath() const { return m_firstTexturePath; }

    // インデックス数
    UINT GetIndexCount() const { return m_indexCount; }

private:
    // 文字列ユーティリティ（FBX SDKはUTF-8ベース）
    static std::string  WideToUtf8(const wchar_t* ws);
    static std::wstring Utf8ToWide(const char* s);

    // FBX のユーティリティ
    FbxManager* m_manager = nullptr;
    FbxScene* m_scene = nullptr;

    // D3D11 リソース
    ID3D11Buffer* m_vb = nullptr; // 頂点バッファ（POSITION + TEXCOORD）
    ID3D11Buffer* m_ib = nullptr; // インデックスバッファ（R32_UINT）
    UINT m_indexCount = 0;

    // 材質の Diffuse テクスチャパス（最初に見つかったもの）
    std::wstring m_firstTexturePath;
};