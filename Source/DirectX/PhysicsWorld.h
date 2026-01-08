#pragma once
#include <DirectXMath.h>
#include <vector>

//==================================================
// PhysicsWorld
// 役割：最小限の衝突判定（静的AABB群／レイキャスト／カプセル接地）
// ・TPSカメラの手前寄せ：RaycastAABB で hitFraction を返す
// ・プレイヤー接地判定：Capsule vs AABB（簡易）
//==================================================
struct AABB {
    DirectX::XMFLOAT3 min;
    DirectX::XMFLOAT3 max;
};

struct RayHit {
    bool hit = false;
    float fraction = 1.0f; // 0=始点、1=終点（線分上の最近衝突点）
};

class PhysicsWorld {
public:
    void Initialize() { m_staticAABBs.clear(); }
    void AddStaticAABB(const DirectX::XMFLOAT3& min, const DirectX::XMFLOAT3& max);

    // 線分 Raycast（始点→終点）で最短衝突割合を返す
    RayHit RaycastAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end) const;

    // 球スイープ（水平移動向け）。AABBを半径分だけ膨張して線分交差を流用
    RayHit SweepSphereAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end, float radius) const;

    // カプセル接地（最小）：キャラ位置yを押し上げる簡易処理
    float ResolveCapsuleGround(const DirectX::XMFLOAT3& pos, float radius, float halfHeight) const;

private:
    std::vector<AABB> m_staticAABBs;

};
