#pragma once
#include <d3d11.h>
#include <string>

class Texture
{
public:
    Texture();
    ~Texture();

    bool Load(ID3D11Device* device, const std::string& filePath);
    ID3D11ShaderResourceView* GetSRV() const { return m_SRV; }

private:
    ID3D11ShaderResourceView* m_SRV = nullptr;
};
