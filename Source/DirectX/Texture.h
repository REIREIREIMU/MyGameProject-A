#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <string>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "windowscodecs.lib")

class Texture
{
public:
	Texture() = default;
	~Texture() { Release(); } //安全のためデストラクタで後始末

	bool Initialize(ID3D11Device* device, const wchar_t* path);

	//SRV(テクスチャ）とサンプラの取得
	ID3D11ShaderResourceView* GetSRV() const { return m_srv; }
	ID3D11SamplerState* GetSampler() const { return m_sampler; }

	//リリース
	void Release();

private:
	bool LoadTextureWIC(ID3D11Device* device, const wchar_t* path); // WICで画像読み込み
	bool CreateDefaultSampler(ID3D11Device* device);                // 線形フィルタ＋WRAP

	ID3D11ShaderResourceView* m_srv = nullptr;
	ID3D11SamplerState* m_sampler = nullptr;
};
