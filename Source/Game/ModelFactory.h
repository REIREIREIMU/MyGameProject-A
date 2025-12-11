#pragma once
#include <memory>
#include <string>
#include "Source/DirectX/Model.h"
#include "Source/DirectX/TexShader.h"
#include "Source/DirectX/TransformCB.h"
#include "Source/DirectX/Texture.h"

class ModelFactory {
public:
    ModelFactory(ID3D11Device* dev, TexShader* shader, TransformCB* tcb, Texture* texMgr)
        : m_dev(dev), m_shader(shader), m_tcb(tcb), m_texMgr(texMgr) {
    }
    std::unique_ptr<Model> CreateFBX(const std::wstring& fbxPath, int texIndex);

private:
    ID3D11Device* m_dev = nullptr;
    TexShader* m_shader = nullptr;
    TransformCB* m_tcb = nullptr;
    Texture* m_texMgr = nullptr;
};
