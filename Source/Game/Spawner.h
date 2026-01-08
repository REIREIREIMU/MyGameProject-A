#pragma once
#include <vector>
#include <memory>
#include "FbxAssetRegistry.h"
#include "ModelFactory.h"
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"

class Spawner {
public:
    Spawner(FbxAssetRegistry* reg, ModelFactory* fac, std::vector<GameObject>* objects)
        : m_registry(reg), m_factory(fac), m_objects(objects) {
    }

    // キーからGameObjectを生成してシーンへ追加
    GameObject* SpawnFBX(const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        int layer = 0, const std::wstring& tag = L"");

    // 障害物スポーン＋AABB登録（軸揃え）
    GameObject* SpawnObstacleFBXAndRegisterAABB(const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& halfExtents,
        PhysicsWorld* physics,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        int layer = 0, const std::wstring& tag = L"Obstacle");

private:
    FbxAssetRegistry* m_registry = nullptr;
    ModelFactory* m_factory = nullptr;
    std::vector<GameObject>* m_objects = nullptr;
    // このクラスが生成するModelの所有リスト（寿命管理）
    std::vector<std::unique_ptr<Model>> m_modelsPool;
};
