#include "Source/DirectX/PhysicsWorld.h"
using namespace DirectX;

void PhysicsWorld::AddStaticAABB(const XMFLOAT3& min, const XMFLOAT3& max)
{
    m_staticAABBs.push_back({ min, max });
}

// 線分 vs AABB の交差（Slab法の簡易版）
static bool IntersectSegmentAABB(FXMVECTOR p0, FXMVECTOR p1, const AABB& aabb, float& tminOut)
{
    XMVECTOR bmin = XMLoadFloat3(&aabb.min);
    XMVECTOR bmax = XMLoadFloat3(&aabb.max);
    XMVECTOR d = XMVectorSubtract(p1, p0);

    float tmin = 0.0f, tmax = 1.0f;
    for (int axis = 0; axis < 3; ++axis) {
        float p0a = XMVectorGetByIndex(p0, axis);
        float da = XMVectorGetByIndex(d, axis);
        float minA = XMVectorGetByIndex(bmin, axis);
        float maxA = XMVectorGetByIndex(bmax, axis);

        if (fabsf(da) < 1e-6f) {
            if (p0a < minA || p0a > maxA) return false; // 平行＆範囲外
        }
        else {
            float ood = 1.0f / da;
            float t1 = (minA - p0a) * ood;
            float t2 = (maxA - p0a) * ood;
            if (t1 > t2) std::swap(t1, t2);
            tmin = (t1 > tmin) ? t1 : tmin;
            tmax = (t2 < tmax) ? t2 : tmax;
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
    for (const auto& box : m_staticAABBs) {
        float tmin = 0.0f;
        if (IntersectSegmentAABB(start, end, box, tmin)) {
            if (tmin >= 0.0f && tmin <= bestT) {
                bestT = tmin; out.hit = true;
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
        // AABB を球半径分だけ膨張（水平が主用途だが、安全のためXYZとも膨張）
        AABB expanded;
        expanded.min = { box.min.x - radius, box.min.y - radius, box.min.z - radius };
        expanded.max = { box.max.x + radius, box.max.y + radius, box.max.z + radius };

        float tmin = 0.0f;
        if (IntersectSegmentAABB(start, end, expanded, tmin))
        {
            if (tmin >= 0.0f && tmin <= bestT) {
                bestT = tmin;
                out.hit = true;
            }
        }
    }
    out.fraction = bestT;
    return out;

}

// 簡易接地：AABB の上面にカプセル下端が潜らないよう押し上げ量を返す
float PhysicsWorld::ResolveCapsuleGround(const XMFLOAT3& pos, float radius, float halfHeight) const
{
    float pushUp = 0.0f;
    float footY = pos.y - halfHeight; // カプセル下端
    for (const auto& box : m_staticAABBs) {
        // 箱上面が足元より上にある場合は押し上げ
        if (footY < box.max.y && pos.x >= box.min.x && pos.x <= box.max.x
            && pos.z >= box.min.z && pos.z <= box.max.z)
        {
            pushUp = std::max(pushUp, box.max.y + radius - footY);
        }
    }
    return pushUp;
}
