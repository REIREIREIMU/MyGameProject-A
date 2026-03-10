#include "Source/DirectX/PhysicsWorld.h"
#include <windows.h>
using namespace DirectX;

void PhysicsWorld::AddStaticAABB(const XMFLOAT3& min, const XMFLOAT3& max)
{
    m_staticAABBs.push_back({ min, max });
}

// 線分 vs AABB（Slab 法の簡易版）
static bool IntersectSegmentAABB(FXMVECTOR p0, FXMVECTOR p1, const AABB& aabb, float& tminOut)
{
    XMVECTOR bmin = XMLoadFloat3(&aabb.min);
    XMVECTOR bmax = XMLoadFloat3(&aabb.max);
    XMVECTOR d = XMVectorSubtract(p1, p0);
    float tmin = 0.0f, tmax = 1.0f;

    for (int axis = 0; axis < 3; ++axis)
    {
        float p0a = XMVectorGetByIndex(p0, axis);
        float da = XMVectorGetByIndex(d, axis);
        float minA = XMVectorGetByIndex(bmin, axis);
        float maxA = XMVectorGetByIndex(bmax, axis);

        if (fabsf(da) < 1e-6f)
        {
            if (p0a < minA || p0a > maxA) return false;
        }
        else
        {
            float ood = 1.0f / da;
            float t1 = (minA - p0a) * ood;
            float t2 = (maxA - p0a) * ood;
            if (t1 > t2) std::swap(t1, t2);
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return false;
        }
    }
    tminOut = tmin;
    return true;
}

RayHit PhysicsWorld::RaycastAABB(FXMVECTOR start, FXMVECTOR end) const
{
    RayHit out{};
    float bestT = 1.0f;
    for (const auto& box : m_staticAABBs)
    {
        float tmin = 0.0f;
        if (IntersectSegmentAABB(start, end, box, tmin))
        {
            if (tmin >= 0.0f && tmin <= bestT)
            {
                bestT = tmin;
                out.hit = true;
            }
        }
    }
    out.fraction = bestT;
    return out;
}

RayHit PhysicsWorld::SweepSphereAABB(FXMVECTOR start, FXMVECTOR end, float radius) const
{
    RayHit out{};
    float bestT = 1.0f;
    for (const auto& box : m_staticAABBs)
    {
        // AABB を半径ぶん膨張
        AABB expanded;
        expanded.min = { box.min.x - radius, box.min.y - radius, box.min.z - radius };
        expanded.max = { box.max.x + radius, box.max.y + radius, box.max.z + radius };

        float tmin = 0.0f;
        if (IntersectSegmentAABB(start, end, expanded, tmin))
        {
            if (tmin >= 0.0f && tmin <= bestT)
            {
                bestT = tmin; out.hit = true;
            }
        }
    }
    out.fraction = bestT;
    return out;
}

float PhysicsWorld::ResolveCapsuleGround(const XMFLOAT3& pos, float radius, float halfHeight) const
{
    const float eps = 1e-4f; // ほんの少しの緩衝
    float pushDown = 0.0f;

    const float headY = pos.y + halfHeight; // カプセル上端

    for (const auto& box : m_staticAABBs)
    {
        // --- 1) 「プレイヤー中心より上」にあるAABB（天井候補）のみ対象 ---
        // 天井面（底面）: box.min.y
        if (!(pos.y + eps < box.min.y && headY > box.min.y)) {
            continue; // 足場や側面などは除外
        }

        // --- 2) 水平位置がAABB内にあるか ---
        if (pos.x < box.min.x || pos.x > box.max.x) continue;
        if (pos.z < box.min.z || pos.z > box.max.z) continue;

        // --- 3) 侵入量 = 頭 - (天井面 - 半径) ---
        const float penetration = headY - (box.min.y - radius);
        if (penetration > pushDown) {
            pushDown = penetration;
        }
    }
    return pushDown;
}

float PhysicsWorld::ResolveCapsuleCeiling(const DirectX::XMFLOAT3& pos, float radius, float halfHeight) const
{
    // カプセルの「上端（最高点）」：中心 + 半胴 + 半径
    const float top = pos.y + halfHeight + radius;

    float pushDown = 0.0f;

    for (const auto& box : m_staticAABBs)
    {
        // --- 水平（XZ）でAABB内か ---
        if (pos.x < box.min.x || pos.x > box.max.x) continue;
        if (pos.z < box.min.z || pos.z > box.max.z) continue;

        // 天井面は AABB の底（min.y）
        const float ceilingY = box.min.y;

        // --- 重要：天井判定は「下から天井面に突っ込んでいる」時だけ ---
        // 1) カプセル上端が天井面を超えた（侵入）
        // 2) ただし “床” を避けるため、カプセル中心が天井面より下にいるときだけ
        //    （中心が天井面より上なら、そもそも「下から突っ込んでいる」状況ではない）
        if (top > ceilingY && pos.y < ceilingY)
        {
            float penetration = top - ceilingY;  // 押し下げ量
            if (penetration > pushDown) pushDown = penetration;
        }
    }
    return pushDown;
}

// 地形登録
void PhysicsWorld::AddTerrainTriangles(const std::vector<WorldTriangle>& tris)
{
    // 連続地形なら1回の大量追加でOK。必要に応じて reserve やBVH構築に差し替え可
    m_terrain.insert(m_terrain.end(), tris.begin(), tris.end());
}

// バリセントリックで三角形内判定
static inline bool PointInTriangleBarycentric(
    const DirectX::XMFLOAT3& p,
    const DirectX::XMFLOAT3& a,
    const DirectX::XMFLOAT3& b,
    const DirectX::XMFLOAT3& c,
    float eps = 1e-5f)
{
    using namespace DirectX;
    XMVECTOR P = XMLoadFloat3(&p);
    XMVECTOR A = XMLoadFloat3(&a);
    XMVECTOR B = XMLoadFloat3(&b);
    XMVECTOR C = XMLoadFloat3(&c);

    XMVECTOR v0 = XMVectorSubtract(B, A);
    XMVECTOR v1 = XMVectorSubtract(C, A);
    XMVECTOR v2 = XMVectorSubtract(P, A);

    float d00 = XMVectorGetX(XMVector3Dot(v0, v0));
    float d01 = XMVectorGetX(XMVector3Dot(v0, v1));
    float d11 = XMVectorGetX(XMVector3Dot(v1, v1));
    float d20 = XMVectorGetX(XMVector3Dot(v2, v0));
    float d21 = XMVectorGetX(XMVector3Dot(v2, v1));

    float denom = d00 * d11 - d01 * d01;
    if (fabsf(denom) < eps) return false; // 面がほぼ退化

    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;

    return (u >= -eps && v >= -eps && w >= -eps);
}

// (x,z) 真上or真下の三角形平面と交点を求め、最も高いYを返す
float PhysicsWorld::SampleGroundHeight(float x, float z) const
{
    using namespace DirectX;
    const float NEG_INF = -1e9f;

    float bestY = NEG_INF;

    for (const auto& t : m_terrain)
    {
        // 三角形の法線
        XMVECTOR A = XMLoadFloat3(&t.v0);
        XMVECTOR B = XMLoadFloat3(&t.v1);
        XMVECTOR C = XMLoadFloat3(&t.v2);
        XMVECTOR N = XMVector3Normalize(XMVector3Cross(XMVectorSubtract(B, A), XMVectorSubtract(C, A)));
        float Ny = XMVectorGetY(N);

        // 垂直射影でYを解く： (x,z) を固定、平面方程式 N.(P - A) = 0 より
        // Y = Ay - (Nx*(x - Ax) + Nz*(z - Az)) / Ny
        if (fabsf(Ny) < 1e-5f) continue;

        XMFLOAT3 a; XMStoreFloat3(&a, A);
        XMFLOAT3 n; XMStoreFloat3(&n, N);

        float y = a.y - (n.x * (x - a.x) + n.z * (z - a.z)) / n.y;

        // 得られたP(x,y,z)が三角形内部かチェック（3Dバリセントリック）
        XMFLOAT3 P{ x, y, z };
        if (!PointInTriangleBarycentric(P, t.v0, t.v1, t.v2)) continue;

        // 上向き面だけ採用すると安定（必要に応じてNy>0のみ許可）
        if (Ny <= 0.0f) continue;

        if (y > bestY) bestY = y;
    }

    return bestY;
}
