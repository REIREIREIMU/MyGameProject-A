#pragma once
//==================================================
// ItemManager.h（統合版：ItemType / Inventory 内包）
// 役割：
//  - アイテムのスポーン（CSV/直接）
//  - 視覚効果（回転・縦バウンス）
//  - 取得判定（点 vs 垂直カプセルの3D最近距離）
//  - 在庫（Inventory）への加算
//  - 残数問い合わせ
//==================================================

#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <DirectXMath.h>

#include "Source/DirectX/Model.h"
#include "Source/DirectX/GameObject.h"
#include "Source/Game/Player.h"
#include "Source/Game/StageCSV.h"
#include "Source/Game/AssetSpawner.h"

//--------------------------------------------------
// ItemType（種別）  ※このヘッダに統合
//--------------------------------------------------
enum class ItemType {
    Coin = 0,
    // 今後：Key, Potion, Gem など追加可能
};

inline const wchar_t* ToString(ItemType t) {
    switch (t) {
    case ItemType::Coin: return L"Coin";
    default:             return L"Unknown";
    }
}

// enum class を unordered_map のキーに使うためのハッシュ
struct ItemTypeHash {
    std::size_t operator()(ItemType t) const noexcept {
        return static_cast<std::size_t>(t);
    }
};

//--------------------------------------------------
// Inventory（取得数カウンタ）※このヘッダに統合
//--------------------------------------------------
class Inventory {
public:
    void Add(ItemType t, int n = 1) { m_counts[t] += n; }

    int Count(ItemType t) const {
        auto it = m_counts.find(t);
        return (it == m_counts.end()) ? 0 : it->second;
    }

    void Clear() { m_counts.clear(); }

private:
    std::unordered_map<ItemType, int, ItemTypeHash> m_counts;
};

//--------------------------------------------------
// ItemManager
//--------------------------------------------------
class ItemManager {
public:
    struct Item {
        ItemType type{};
        GameObject* obj = nullptr;                // AssetSpawner が所有、ここは参照ポインタ
        bool collected = false;

        // 視覚効果
        float spinDegPerSec = 90.0f;              // Y 回転速度[deg/s]
        float bobAmp = 0.0f;                // 縦バウンス振幅[m]
        float bobSpeed = 0.0f;                // 縦バウンス角速度[rad/s]
        float bobPhase = 0.0f;                // バウンス位相
        float pickupRadius = 0.6f;                // 取得の余裕半径（カプセル半径に加算）

        DirectX::XMFLOAT3 basePos{ 0,0,0 };       // バウンス適用前の基準位置
        DirectX::XMFLOAT3 initialRot{ 0,0,0 };    // スポーン時の初期回転（見栄えの基準）
    };

    void Initialize(AssetSpawner* spawner, Inventory* inv) {
        m_spawner = spawner;
        m_inventory = inv;
        m_items.clear();
        m_timeAccum = 0.0f;
        m_hasSpawned = false;
    }

    // CSV から "Item" 行のみ抽出してスポーン（collider==true は除外）
    void SpawnFromCSV(const std::vector<StageItem>& rows) {
        if (!m_spawner) return;
        if (m_hasSpawned) return;

        for (const auto& it : rows) {
            // 1) tag が "Item" で始まるものだけ
            if (it.tag.rfind(L"Item", 0) != 0) continue;
            // 2) collider==true は障害物（別経路）なので除外
            if (it.collider) continue;

            // 種別：当面は Coin 固定（"Item:Coin" などの拡張は後で実装可能）
            ItemType type = ItemType::Coin;

            // 3) 重複抑止：同タイプ＆ほぼ同座標ならスキップ（CSV誤重複の自衛）
            if (ExistsNear(type, it.pos, /*eps*/ 1e-3f)) {
                continue;
            }

            // 4) 見た目スポーン（障害物登録しないので SpawnFBX）
            GameObject* go = nullptr;
            if (m_spawner->Has(it.key)) {
                go = m_spawner->SpawnFBX(it.key, it.pos, it.scale, it.layer, it.tag);
            }
            else if (m_spawner->Has(L"Coin")) {
                // 未登録キーでも開発継続できるよう、Coin にフォールバック
                go = m_spawner->SpawnFBX(L"Coin", it.pos, it.scale, it.layer, it.tag);
            }
            if (!go) continue;

            Item item{};
            item.type = type;
            item.obj = go;
            item.basePos = it.pos;
            item.spinDegPerSec = 90.0f;
            item.bobAmp = 0.15f;
            item.bobSpeed = 2.5f;
            item.pickupRadius = 0.6f;

            if (auto* mdl = go->GetModel()) {
                item.initialRot = mdl->GetRotationDeg();
            }

            m_items.emplace_back(item);
        }
        m_hasSpawned = true;
    }

    // 直接スポーン（コード側から任意に追加する場合）
    GameObject* SpawnItem(ItemType type,
        const std::wstring& key,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& scale = { 1,1,1 },
        float spinDegPerSec = 90.0f,
        float pickupRadius = 0.6f,
        float bobAmp = 0.0f,
        float bobSpeed = 0.0f)
    {
        if (!m_spawner || !m_spawner->Has(key)) return nullptr;
        if (ExistsNear(type, pos, 1e-3f)) return nullptr; // 近傍重複を抑止

        auto* go = m_spawner->SpawnFBX(key, pos, scale, /*layer*/0, L"Item");
        if (!go) return nullptr;

        Item item{};
        item.type = type;
        item.obj = go;
        item.basePos = pos;
        item.spinDegPerSec = spinDegPerSec;
        item.bobAmp = 0.0f;
        item.bobSpeed = 0.0f;
        item.pickupRadius = pickupRadius;

        if (auto* mdl = go->GetModel()) {
            item.initialRot = mdl->GetRotationDeg();
        }

        m_items.emplace_back(item);
        return go;
    }

    // 1フレーム更新：視覚効果＆取得判定
    // 戻り値：このフレームで1つ以上取得があったか（HUDトースト用）
    bool Update(Player& player, double dt) {
        bool pickedAny = false;
        const float dts = static_cast<float>(dt);

        for (auto& it : m_items) {
            if (!it.obj || it.collected) continue;
            auto* mdl = it.obj->GetModel();
            if (!mdl) continue;

            // ---- 視覚効果：回転（初期角 + 累積角） ----
            {
                auto rot = it.initialRot;
                rot.y += it.spinDegPerSec * m_timeAccum;
                mdl->SetRotationEuler(rot);
            }

            // ---- 視覚効果：縦バウンス ----
          /*  if (it.bobAmp > 0.0f && it.bobSpeed > 0.0f) {
                float yoff = it.bobAmp * std::sinf(it.bobPhase);
                auto p = it.basePos; p.y += yoff;
                mdl->SetPosition(p);
                it.bobPhase += it.bobSpeed * dts;
            }*/

            // ---- 取得判定（点 vs カプセル 3D 最近距離）----
            if (IsPointInsideCapsule3D(player, GetItemWorldPos(*mdl), it.pickupRadius)) {
                it.collected = true;
                it.obj->SetEnabled(false);         // 見た目を消す（描画側は IsEnabled を見る）
                if (m_inventory) m_inventory->Add(it.type, 1);
                pickedAny = true;
            }

            // 位置は常に基準位置を維持（揺らさない）
            mdl->SetPosition(it.basePos);
        }

        m_timeAccum += dts;
        return pickedAny;
    }

    // 未取得の残数
    int Remaining(ItemType t) const {
        int n = 0;
        for (const auto& it : m_items) if (!it.collected && it.type == t) ++n;
        return n;
    }

    void Clear() {
        m_items.clear();
        m_timeAccum = 0.0f;
        m_hasSpawned = false;
    }

private:
    AssetSpawner* m_spawner = nullptr;
    Inventory* m_inventory = nullptr;
    std::vector<Item> m_items;
    float m_timeAccum = 0.0f;
    bool m_hasSpawned = false;

    // 同タイプでほぼ同座標のアイテムが既に存在するか（CSV誤重複の自衛）
    static inline float Sq(float v) { return v * v; }

    bool ExistsNear(ItemType t, const DirectX::XMFLOAT3& pos, float eps) const {
        const float eps2 = eps * eps;
        for (const auto& e : m_items) {
            if (e.type != t || !e.obj) continue;
            const auto& p = e.basePos;
            const float d2 = Sq(p.x - pos.x) + Sq(p.y - pos.y) + Sq(p.z - pos.z);
            if (d2 <= eps2) return true;
        }
        return false;
    }

    static DirectX::XMFLOAT3 GetItemWorldPos(const Model& mdl) {
        // 必要なら「原点」ではなく「メッシュ中心」へ変更可能
        return mdl.GetPosition();
    }

    // 点 vs 垂直カプセルの3D最近距離で取得判定
    static bool IsPointInsideCapsule3D(const Player& player,
        const DirectX::XMFLOAT3& point,
        float pickupRadius)
    {
        using namespace DirectX;

        const XMFLOAT3 c = player.Position(); // カプセル中心（物理）
        const float r = player.Radius();
        const float hh = player.HalfHeight();

        // カプセル軸（上下端）
        const XMFLOAT3 a{ c.x, c.y - hh, c.z };
        const XMFLOAT3 b{ c.x, c.y + hh, c.z };

        // 点Pを線分ABに射影してクランプ → 最近点Q
        const XMVECTOR A = XMLoadFloat3(&a);
        const XMVECTOR B = XMLoadFloat3(&b);
        const XMVECTOR P = XMLoadFloat3(&point);
        const XMVECTOR AB = XMVectorSubtract(B, A);
        const XMVECTOR AP = XMVectorSubtract(P, A);

        const float abLen2 = XMVectorGetX(XMVector3Dot(AB, AB));
        float t = (abLen2 > 1e-8f) ? (XMVectorGetX(XMVector3Dot(AP, AB)) / abLen2) : 0.0f;
        t = (std::max)(0.0f, (std::min)(1.0f, t));

        const XMVECTOR Q = XMVectorAdd(A, XMVectorScale(AB, t));

        // 最近距離 d = |P - Q|
        const float dx = XMVectorGetX(P) - XMVectorGetX(Q);
        const float dy = XMVectorGetY(P) - XMVectorGetY(Q);
        const float dz = XMVectorGetZ(P) - XMVectorGetZ(Q);
        const float d = std::sqrt(dx * dx + dy * dy + dz * dz);

        // カプセル半径 + 取得余裕 以内なら取得
        return (d <= (r + pickupRadius + 1e-4f));
    }
};