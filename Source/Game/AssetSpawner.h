#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <list>
#include <DirectXMath.h>
#include "Source/DirectX/Model.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/DirectX/GameObject.h"

//==================================================
// AssetSpawner（集約）
// 変更点：メッシュのワールド AABB を用いた障害物登録 API を追加。
//   - SpawnObstacleFromModelBounds(...)
//==================================================
class AssetSpawner
{
public:
    struct FbxAssetDesc {
        std::wstring fbxPath;
        int textureIndex = -1;
    };

    AssetSpawner(ID3D11Device* dev,
       ShaderProgram* shader,
       TransformCB* tcb,
       Texture* texMgr,
       std::list<GameObject>* objects)
       : m_dev(dev), m_shader(shader), m_tcb(tcb), m_texMgr(texMgr), m_objects(objects)
    {
    }

    void Register(const std::wstring& key, const FbxAssetDesc& desc)
    {
        m_assets[key] = desc; m_order.push_back(key);
    }

    bool Has(const std::wstring& key) const
    {
        return (m_assets.find(key) != m_assets.end());
    }

    GameObject* SpawnFBX(const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        int layer = 0,
        const std::wstring& tag = L"");

    // 既存：指定 HalfExtents で物理登録（必要なら残す）
    GameObject* SpawnObstacleFBXAndRegisterAABB(const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& halfExtents,
        PhysicsWorld* physics,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        int layer = 0,
        const std::wstring& tag = L"Obstacle");

    // メッシュのワールド AABB をそのまま物理登録（見た目と完全一致）
    GameObject* SpawnObstacleFromModelBounds(const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        PhysicsWorld* physics,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        const DirectX::XMFLOAT3& rotDeg = { 0,0,0 },
        int layer = 0,
        const std::wstring& tag = L"Obstacle");

private:
    ID3D11Device* m_dev = nullptr;
    ShaderProgram* m_shader = nullptr;
    TransformCB* m_tcb = nullptr;
    Texture* m_texMgr = nullptr;
    std::list<GameObject>* m_objects = nullptr;

    std::unordered_map<std::wstring, FbxAssetDesc> m_assets;
    std::vector<std::wstring> m_order;

    std::vector<std::unique_ptr<Model>> m_modelsPool;
};