#pragma once
#include <d3d11.h>
#include <DirectXMath.h>

class TransformCB
{
public:
    TransformCB() = default;
    ~TransformCB() { Release(); }

    //初期化
    bool Initialize(ID3D11Device* device);

    //更新
    void Update(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX& wvp);

    //バインド
    void BindVS(ID3D11DeviceContext* ctx);

    //後始末
    void Release();

private:
    struct CBData
    {
        DirectX::XMFLOAT4X4 wvp; //転置済みの行列
    };

    ID3D11Buffer* m_cb = nullptr;
};
