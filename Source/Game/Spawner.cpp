#include "Source/Game/Spawner.h"
using namespace DirectX;

GameObject* Spawner::SpawnFBX(const std::wstring& key, const XMFLOAT3& pos, const XMFLOAT3& scale, int layer, const std::wstring& tag)
{
    if (!m_registry || !m_factory || !m_objects) return nullptr;
    if (!m_registry->Has(key)) return nullptr;

    const auto& desc = m_registry->Get(key);
    auto mdl = m_factory->CreateFBX(desc.fbxPath, desc.textureIndex);
    if (!mdl) return nullptr;

    mdl->SetPosition(pos);
    mdl->SetScale(scale);

    m_modelsPool.emplace_back(std::move(mdl));
    Model* raw = m_modelsPool.back().get();

    GameObject obj;
    obj.Initialize(raw);
    obj.SetName(key);
    obj.SetEnabled(true);
    obj.SetLayer(layer);
    obj.SetTag(tag);
    obj.SetPosition(pos);
    obj.SetScale(scale);

    m_objects->emplace_back(std::move(obj));
    return &m_objects->back();
}
