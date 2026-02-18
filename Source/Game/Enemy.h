#pragma once
#include <vector>
#include <string>
#include <DirectXMath.h>
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/Game/StageCSV.h"
#include "Source/Game/AssetSpawner.h"
#include "Source/Game/Player.h"

//==================================================
// Enemy
// 役割：敵のスポーン、簡単な見栄え（回転）、プレイヤーとの当たり判定（ダメージ）
//==================================================

class Enemy {
public:
    struct Enemy_State {
        GameObject* obj = nullptr;
        float spinDegPerSec = 60.0f;        // 見栄え：Y回転速度
        bool active = true;
    };

    void Initialize(AssetSpawner* spawner) {
        m_spawner = spawner;
        m_enemies.clear();
        m_hasSpawned = false;
    }

    void Clear()
    {
        m_enemies.clear();
        m_hasSpawned = false;
    }

    // CSV から tag="Enemy" 始まりの行をスポーン（collider=false 推奨）
    void SpawnFromCSV(const std::vector<StageItem>& rows) {
        if (!m_spawner || m_hasSpawned) return;

        for (const auto& it : rows) {
            if (it.tag.rfind(L"Enemy", 0) != 0) continue; // "Enemy"で始まる
            // 障害物にしない推奨（必要なら collider=true でもOKだが押し戻されます）
            GameObject* go = nullptr;
            if (m_spawner->Has(it.key)) {
                go = m_spawner->SpawnFBX(it.key, it.pos, it.scale, it.layer, it.tag);
            }
            else if (m_spawner->Has(L"Enemy")) {
                go = m_spawner->SpawnFBX(L"Enemy", it.pos, it.scale, it.layer, it.tag);
            }
            if (!go) continue;

            Enemy_State e{};
            e.obj = go;
            e.spinDegPerSec = 60.0f; // デフォルト速度
            m_enemies.emplace_back(e);
        }
        m_hasSpawned = true;
    }

    // 1フレーム更新：回転＆ダメージ判定
    // 戻り値：このフレームでダメージが入ったか（HUDトースト等に使える）
    bool Update(Player& player, double dt) {
        using namespace DirectX;
        bool damaged = false;
        const float dts = static_cast<float>(dt);

        for (auto& e : m_enemies) {
            if (!e.active || !e.obj) continue;
            auto* mdl = e.obj->GetModel();
            if (!mdl) continue;

            // 見栄え
            auto r = mdl->GetRotationDeg();
            r.y += e.spinDegPerSec * dts;
            mdl->SetRotationEuler(r);

            // 当たり判定
            AABB box{};
            mdl->ComputeWorldAABB(box);

            if (CapsuleIntersectsAABB(player, box)) {
                // Player 側が無敵でなければダメージ
                if (!player.IsInvincible()) {
                    DirectX::XMFLOAT3 center{
                           (box.min.x + box.max.x) * 0.5f,
                           (box.min.y + box.max.y) * 0.5f,
                           (box.min.z + box.max.z) * 0.5f
                    };

                    auto pc = player.Position();
                    float dirX = pc.x - center.x;
                    float dirZ = pc.z - center.z;

                    if (player.TryHit(1)) {
                        // ノックバック適用
                        player.ApplyKnockback(dirX, dirZ, /*power*/4.5f, /*dur*/0.25f);
                    }
                    damaged = true;
                }
            }
        }
        return damaged;
    }

    int Count() const { return static_cast<int>(m_enemies.size()); }

private:
    AssetSpawner* m_spawner = nullptr;
    std::vector<Enemy_State> m_enemies;
    bool m_hasSpawned = false;

    // 簡易カプセル vs AABB：縦方向の重なり && XZ円（半径r）とAABBのめり込み
    static bool CapsuleIntersectsAABB(const Player& player, const AABB& aabb) {
        using namespace DirectX;
        const XMFLOAT3 c = player.Position();
        const float r = player.Radius();
        const float hh = player.HalfHeight();

        // 縦（Y）の重なり：カプセルの最下端/最上端とAABBの範囲
        const float minY = c.y - hh - r;
        const float maxY = c.y + hh + r;
        if (maxY < aabb.min.y) return false;
        if (minY > aabb.max.y) return false;

        // XZ 最近点 → 円半径で判定
        const float cx = std::clamp(c.x, aabb.min.x, aabb.max.x);
        const float cz = std::clamp(c.z, aabb.min.z, aabb.max.z);
        const float dx = c.x - cx;
        const float dz = c.z - cz;
        const float d2 = dx * dx + dz * dz;
        return (d2 <= (r + 1e-4f) * (r + 1e-4f));
    }
};
