#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <string>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "windowscodecs.lib")

class Texture
{
public:
    Texture() = default;
    ~Texture() { Release(); } //安全のためデストラクタで後始末

    //1枚だけ読む
    bool Initialize(ID3D11Device* device, const wchar_t* path);

    //画像ファイルを読み込み、SRV と Sampler を配列に追加（複数対応）
    bool AddFromFile(ID3D11Device* device, const wchar_t* path);

    //アクティブ画像の切替
    bool SetActive(int index);

    //アクティブ画像の取得
    int  GetActive() const { return m_active; }

    //登録枚数
    int  Count() const { return static_cast<int>(m_srvs.size()); }

    //現在アクティブ SRV／Sampler を取得
    ID3D11ShaderResourceView* GetSRV() const;
    ID3D11SamplerState* GetSampler() const;

    //PS へ現在アクティブの SRV／Sampler をバインド
    void BindPS(ID3D11DeviceContext* ctx, int slot = 0) const;

    //全画像の解放
    void Release();

private:
    //1枚分の読み込み
    bool LoadTextureWIC(ID3D11Device* device,
        const wchar_t* path,
        ID3D11ShaderResourceView** outSrv);

    //1枚分のサンプラ作成
    bool CreateDefaultSampler(ID3D11Device* device,
        ID3D11SamplerState** outSampler);

    //複数枚分の SRV／Sampler を保持
    std::vector<ID3D11ShaderResourceView*> m_srvs;
    std::vector<ID3D11SamplerState*>       m_samplers;

    //現在の表示対象インデックス
    int m_active = 0;
};
