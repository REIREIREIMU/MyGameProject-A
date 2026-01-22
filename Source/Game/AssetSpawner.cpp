#include "Source/Game/AssetSpawner.h"
using namespace DirectX;

GameObject* AssetSpawner::SpawnFBX(const std::wstring& key,
    const XMFLOAT3& pos,
    const XMFLOAT3& scale,
    int layer,
    const std::wstring& tag)
{
    if (!m_dev || !m_shader || !m_tcb || !m_objects) return nullptr;
    if (!Has(key)) return nullptr;

    const auto& desc = m_assets.at(key);

    auto mdl = std::make_unique<Model>();
    if (!mdl->Initialize(m_dev, m_shader, m_tcb)) return nullptr;
    if (!mdl->LoadFBX(m_dev, desc.fbxPath.c_str())) return nullptr;
    if (m_texMgr && desc.textureIndex >= 0) mdl->SetTexture(m_texMgr, desc.textureIndex);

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

GameObject* AssetSpawner::SpawnObstacleFBXAndRegisterAABB(const std::wstring& key,
    const XMFLOAT3& pos,
    const XMFLOAT3& halfExtents,
    PhysicsWorld* physics,
    const XMFLOAT3& scale,
    int layer,
    const std::wstring& tag)
{
    if (!physics) return nullptr;
    GameObject* spawned = SpawnFBX(key, pos, scale, layer, tag);
    if (!spawned) return nullptr;

    XMFLOAT3 min = { pos.x - halfExtents.x, pos.y - halfExtents.y, pos.z - halfExtents.z };
    XMFLOAT3 max = { pos.x + halfExtents.x, pos.y + halfExtents.y, pos.z + halfExtents.z };
    physics->AddStaticAABB(min, max);
    return spawned;
}

GameObject* AssetSpawner::SpawnObstacleFromModelBounds(const std::wstring& key,
    const XMFLOAT3& pos,
    PhysicsWorld* physics,
    const XMFLOAT3& scale,
    const XMFLOAT3& rotDeg,
    int layer,
    const std::wstring& tag)
{
    if (!physics) return nullptr;
    if (!m_dev || !m_shader || !m_tcb || !m_objects) return nullptr;
    if (!Has(key)) return nullptr;

    const auto& desc = m_assets.at(key);

    // Model を生成 → 変換（位置/回転/スケール）を適用
    auto mdl = std::make_unique<Model>();
    if (!mdl->Initialize(m_dev, m_shader, m_tcb)) return nullptr;
    if (!mdl->LoadFBX(m_dev, desc.fbxPath.c_str())) return nullptr;
    if (m_texMgr && desc.textureIndex >= 0) mdl->SetTexture(m_texMgr, desc.textureIndex);

    mdl->SetPosition(pos);
    mdl->SetScale(scale);
    mdl->SetRotationEuler(rotDeg);

    // ワールド AABB を算出して物理へ登録（見た目と一致）
    AABB worldBox{};
    mdl->ComputeWorldAABB(worldBox);
    physics->AddStaticAABB(worldBox.min, worldBox.max);

    // 所有＆GameObject へ追加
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
