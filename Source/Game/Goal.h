#pragma once
#include <vector>
#include <string>
#include <DirectXMath.h>
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/Game/AssetSpawner.h"
#include "Source/Game/StageCSV.h"
#include "Source/Game/Player.h"
//==================================================
// Goal
// 役割：ゴールのスポーン、見栄え（回転）、接触判定（プレイヤー）
//==================================================


class Goal {
public:
    struct Goal_State {
        GameObject* obj = nullptr;
        int  requiredCoins = -1;    // -1なら外部の既定値を使う
        bool active = true;
        float spinDegPerSec = 45.0f;
    };

    void Initialize(AssetSpawner* spawner) {
        m_spawner = spawner;
        m_goals.clear();
        m_hasSpawned = false;
    }

    // CSV: tag="Goal" / "Goal:10" など、collider=0 推奨
    void SpawnFromCSV(const std::vector<StageItem>& rows) {
        if (!m_spawner || m_hasSpawned) return;

        for (const auto& it : rows) {
            if (it.tag.rfind(L"Goal", 0) != 0) continue; // 先頭一致

            GameObject* go = nullptr;
            if (m_spawner->Has(it.key)) {
                go = m_spawner->SpawnFBX(it.key, it.pos, it.scale, it.layer, it.tag);
            }
            else if (m_spawner->Has(L"Goal")) {
                go = m_spawner->SpawnFBX(L"Goal", it.pos, it.scale, it.layer, it.tag);
            }
            if (!go) continue;

            Goal_State g{};
            g.obj = go;
            g.spinDegPerSec = 45.0f;

            // tag="Goal:数字" を簡易パース
            int req = -1;
            const std::wstring& tag = it.tag;
            size_t col = tag.find(L':');
            if (col != std::wstring::npos && col + 1 < tag.size()) {
                try {
                    req = std::stoi(tag.substr(col + 1));
                    if (req < 0) req = -1;
                }
                catch (...) { req = -1; }
            }
            g.requiredCoins = req;

            m_goals.emplace_back(g);
        }
        m_hasSpawned = true;
    }

    void Tick(double dt) {
        const float dts = static_cast<float>(dt);
        for (auto& g : m_goals) {
            if (!g.active || !g.obj) continue;
            auto* mdl = g.obj->GetModel();
            if (!mdl) continue;

            // 回転はなし
            /*
            auto r = mdl->GetRotationDeg();
            r.y += g.spinDegPerSec * dts;
            mdl->SetRotationEuler(r);
            */
        }
    }

    // プレイヤーと接触しているゴールを返す（最初に見つかった1つ）
    Goal_State* HitTest(const Player& player) {
        using namespace DirectX;
        for (auto& g : m_goals) {
            if (!g.active || !g.obj) continue;
            auto* mdl = g.obj->GetModel();
            if (!mdl) continue;

            AABB box{};
            mdl->ComputeWorldAABB(box);
            if (CapsuleIntersectsAABB(player, box)) {
                return &g;
            }
        }
        return nullptr;
    }

    void Clear() {
        m_goals.clear();
        m_hasSpawned = false;
    }

private:
    AssetSpawner* m_spawner = nullptr;
    std::vector<Goal_State> m_goals;
    bool m_hasSpawned = false;

    static bool CapsuleIntersectsAABB(const Player& player, const AABB& aabb) {
        using namespace DirectX;
        const XMFLOAT3 c = player.Position();
        const float r = player.Radius();
        const float hh = player.HalfHeight();

        // 縦（Y）
        const float minY = c.y - hh - r;
        const float maxY = c.y + hh + r;
        if (maxY < aabb.min.y) return false;
        if (minY > aabb.max.y) return false;

        // XZ 円と AABB の最近点
        const float cx = std::clamp(c.x, aabb.min.x, aabb.max.x);
        const float cz = std::clamp(c.z, aabb.min.z, aabb.max.z);
        const float dx = c.x - cx;
        const float dz = c.z - cz;
        return (dx * dx + dz * dz <= (r + 1e-4f) * (r + 1e-4f));
    }
};