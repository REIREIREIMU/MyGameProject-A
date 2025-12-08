#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
//==================================================
// BonesCB
// 役割：b2 にボーン行列パレット（最大64）を送る定数バッファ
//  ・SkinningShader.hlsl の cbuffer Bones に一致
//==================================================
class BonesCB
{
public:
    BonesCB() = default;
    ~BonesCB() { Release(); }

    bool Initialize(ID3D11Device* device, int maxBones = 64);
    void Update(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX* bones, int count);
    void BindVS(ID3D11DeviceContext* ctx);
    void Release();

private:
    int m_capacity = 0;
    ID3D11Buffer* m_cb = nullptr;

    struct CBData
    {
        DirectX::XMFLOAT4X4 palette[64];
    };
};
