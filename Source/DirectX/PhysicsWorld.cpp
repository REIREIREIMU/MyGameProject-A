#include "Source/DirectX/PhysicsWorld.h"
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
    float pushUp = 0.0f;
    float footY = pos.y - halfHeight; // 旧式：底面 ≒ 胴の下面（従来コード互換）

    for (const auto& box : m_staticAABBs)
    {
        if (footY < box.max.y &&
            pos.x >= box.min.x && pos.x <= box.max.x &&
            pos.z >= box.min.z && pos.z <= box.max.z)
        {
            pushUp = std::max(pushUp, box.max.y + radius - footY);
        }
    }
    return pushUp;
}

float PhysicsWorld::ResolveCapsuleCeiling(const XMFLOAT3& pos, float radius, float halfHeight) const
{
    float pushDown = 0.0f;
    float headY = pos.y + halfHeight; // 胴の上面（旧式互換）

    for (const auto& box : m_staticAABBs)
    {
        if (headY > box.min.y &&
            pos.x >= box.min.x && pos.x <= box.max.x &&
            pos.z >= box.min.z && pos.z <= box.max.z)
        {
            // 頭が箱の下面を超えている分だけ下げる
            pushDown = std::max(pushDown, headY - (box.min.y - radius));
        }
    }
    return pushDown;
}
