#include "ModelFactory.h"

std::unique_ptr<Model> ModelFactory::CreateFBX(const std::wstring& fbxPath, int texIndex)
{
    auto mdl = std::make_unique<Model>();
    if (!mdl->Initialize(m_dev, m_shader, m_tcb)) return nullptr;
    if (!mdl->LoadFBX(m_dev, fbxPath.c_str())) return nullptr;
    if (m_texMgr && texIndex >= 0) mdl->SetTexture(m_texMgr, texIndex);
    return mdl;
}
