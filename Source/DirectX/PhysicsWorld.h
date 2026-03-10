#pragma once
#include <DirectXMath.h>
#include <vector>

//==================================================
// PhysicsWorld
// 役割：最小限の静的 AABB 群に対する衝突ヘルパ。
// 既存APIに加えて：
//  - StaticAABBs() : AABB 配列の const 参照（プレイヤー側の簡易解決で使用）
//  - ResolveCapsuleCeiling(...) : 天井側の押し下げ量を返す
//==================================================
struct AABB {
    DirectX::XMFLOAT3 min;
    DirectX::XMFLOAT3 max;
};

struct RayHit {
    bool  hit = false;
    float fraction = 1.0f; // 0=始点、1=終点
};

struct WorldTriangle { 
    DirectX::XMFLOAT3 v0, v1, v2; 
};

class PhysicsWorld {
public:
    void Initialize() { m_staticAABBs.clear(); m_terrain.clear(); }
    void AddStaticAABB(const DirectX::XMFLOAT3& min, const DirectX::XMFLOAT3& max);

    // 線分 Raycast（最短 t を返す）
    RayHit RaycastAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end) const;

    // 球スイープ（水平移動向けの簡易版）
    RayHit SweepSphereAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end, float radius) const;

    // 接地（カプセル下端の押し上げ量）
    float ResolveCapsuleGround(const DirectX::XMFLOAT3& pos, float radius, float halfHeight) const;

    // 天井（カプセル上端の押し下げ量）
    float ResolveCapsuleCeiling(const DirectX::XMFLOAT3& pos, float radius, float halfHeight) const;

    // AABB 配列の const 参照（円 vs AABB の押し出しに使用）
    const std::vector<AABB>& StaticAABBs() const { return m_staticAABBs; }

    void AddTerrainTriangles(const std::vector<WorldTriangle>& tris);
    float SampleGroundHeight(float x, float z) const; // 垂直線と三角形の交点Yを返す（見つからなければ -INF を推奨）

private:
    std::vector<AABB> m_staticAABBs;
    std::vector<WorldTriangle> m_terrain; // ワールド三角形集合
};
