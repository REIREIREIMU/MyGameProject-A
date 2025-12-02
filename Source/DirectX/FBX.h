#pragma once
#include<d3d11.h>
#include<DirectXMath.h>
#include<string>

#include<fbxsdk.h>  //FBX SDKを追加のインクルードに入れないと使えない

class FBX
{
public:
	FBX() = default;
	~FBX() { Release(); }

	//初期化
	bool Initialize();

	//メッシュ読み込み
    bool LoadMesh(ID3D11Device* device, const wchar_t* fbxPath);

	//描画
	void Draw(ID3D11DeviceContext* ctx) const;

	//解放
	void Release();

	//モデルから見付かった Diffuse テクスチャの最初のパス
    std::wstring GetFirstDiffuseTexturePath() const { return m_firstTexturePath; }

    //頂点数・インデックス数
    UINT GetIndexCount() const { return m_indexCount; }

private:
    //FBX のユーティリティ
    static std::string  WideToUtf8(const wchar_t* ws);
    static std::wstring Utf8ToWide(const char* s);

    FbxManager* m_manager = nullptr;
    FbxScene* m_scene = nullptr;

    //D3D11 リソース
    ID3D11Buffer* m_vb = nullptr;  //頂点バッファ（POSITION + TEXCOORD）
    ID3D11Buffer* m_ib = nullptr;  //インデックスバッファ（R32_UINT）
    UINT             m_indexCount = 0;

    //先頭材料の Diffuse テクスチャパス
    std::wstring     m_firstTexturePath;
};
