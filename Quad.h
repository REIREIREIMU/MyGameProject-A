#pragma once
#include <d3d11.h>
#include "Texture.h"
#include <DirectXMath.h>

using namespace DirectX;

class Quad
{
public:
    Quad();
    ~Quad();

    bool Initialize(ID3D11Device* device);
    void Draw(ID3D11DeviceContext* context);

    void SetTexture(Texture* tex) { m_Texture = tex; }

private:
    ID3D11Buffer* m_VertexBuffer = nullptr;
    ID3D11Buffer* m_IndexBuffer = nullptr;
    Texture* m_Texture = nullptr;
};
