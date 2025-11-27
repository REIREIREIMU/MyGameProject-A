#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

class TexShader
{
public:
    TexShader() = default;
    ~TexShader() { Release(); }

    //èâä˙âª
    bool Initialize(ID3D11Device* device, const wchar_t* hlslPath);

    //ê›íË
    void Set(ID3D11DeviceContext* ctx);

    //å„énññ
    void Release();

    ID3D11InputLayout* GetInputLayout() const { return m_layout; }

private:
    ID3D11VertexShader* m_vs = nullptr;
    ID3D11PixelShader* m_ps = nullptr;
    ID3D11InputLayout* m_layout = nullptr;
};
