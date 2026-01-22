#include "Source/Game/Player.h"
#include "Source/DirectX/Input.h"
#include <DirectXMath.h>
#include <cmath>
#undef max
#undef min
using namespace DirectX;

XMFLOAT3 Player::Position() const
{
    if (!m_obj || !m_obj->GetModel()) return { 0,0,0 };
    return m_obj->GetModel()->GetPosition();
}

//----------------------------------------------
// 足元をブロック上面に固定（埋まり防止の最重要処理）
//----------------------------------------------
void Player::ResolveGround(const PhysicsWorld& physics, XMFLOAT3& pos)
{
    // カプセルの「足元高さ」 = 中心Y - (胴半長 + 半径)
    const float footY0 = pos.y - (m_halfHeight + m_radius);

    float bestGroundY = -FLT_MAX;
    bool grounded = false;

    for (const auto& aabb : physics.StaticAABBs())
    {
        // XZ が箱の上にあるか（円の半径ぶんも加味）
        if (pos.x + m_radius < aabb.min.x) continue;
        if (pos.x - m_radius > aabb.max.x) continue;
        if (pos.z + m_radius < aabb.min.z) continue;
        if (pos.z - m_radius > aabb.max.z) continue;

        // 足元が箱の上面を下回った/接触したら候補
        if (footY0 <= aabb.max.y)
        {
            bestGroundY = std::max(bestGroundY, aabb.max.y);
            grounded = true;
        }
    }

    if (grounded)
    {
        // 床の見た目どおりにピッタリ乗せる
        pos.y = bestGroundY + (m_halfHeight + m_radius);
        m_velY = 0.0f;
        m_onGround = true;
    }
    else
    {
        m_onGround = false;
    }
}

//----------------------------------------------
// XZ の「円 vs AABB」押し出し（自然なスライド）
//----------------------------------------------
void Player::ResolveWall(const PhysicsWorld& physics, XMFLOAT3& pos)
{
    for (const auto& aabb : physics.StaticAABBs())
    {
        // 胴体の Y 範囲と AABB の重なり（完全に離れているなら無視）
        if (pos.y - m_halfHeight > aabb.max.y) continue;
        if (pos.y + m_halfHeight < aabb.min.y) continue;

        // AABB 上の最近点（XZ）
        float cx = std::clamp(pos.x, aabb.min.x, aabb.max.x);
        float cz = std::clamp(pos.z, aabb.min.z, aabb.max.z);

        float dx = pos.x - cx;
        float dz = pos.z - cz;
        float d2 = dx * dx + dz * dz;

        // 円（半径 m_radius）に食い込んでいれば押し出し
        const float r = m_radius + 1e-4f;
        if (d2 < r * r)
        {
            float d = std::sqrt(std::max(d2, 1e-8f));
            float push = r - d;

            // 法線（外向き）で押す
            pos.x += (dx / d) * push;
            pos.z += (dz / d) * push;
        }
    }
}

void Player::Update(const Input& input, const Camera& cam, PhysicsWorld& physics, double dt)
{
    if (!m_obj || !m_obj->GetModel()) return;

    Model* mdl = m_obj->GetModel();
    XMFLOAT3 p = mdl->GetPosition();
    const float dts = static_cast<float>(dt);

    // --- 1) カメラ基準ベクトル（XZ に射影） ---
    XMMATRIX V = cam.GetView();
    XMMATRIX inv = XMMatrixInverse(nullptr, V);
    XMVECTOR camF = XMVector3Normalize(inv.r[2]); // +Z
    XMVECTOR camR = XMVector3Normalize(inv.r[0]); // +X
    camF = XMVectorSet(XMVectorGetX(camF), 0.0f, XMVectorGetZ(camF), 0.0f);
    camR = XMVectorSet(XMVectorGetX(camR), 0.0f, XMVectorGetZ(camR), 0.0f);
    camF = XMVector3Normalize(camF);
    camR = XMVector3Normalize(camR);

    // --- 2) 入力 → 水平移動ベクトル（XZ、1フレームぶんの変位） ---
    XMVECTOR move = XMVectorZero();
    if (input.IsKey('W')) move = XMVectorAdd(move, camF);
    if (input.IsKey('S')) move = XMVectorSubtract(move, camF);
    if (input.IsKey('D')) move = XMVectorAdd(move, camR);
    if (input.IsKey('A')) move = XMVectorSubtract(move, camR);

    float len = XMVectorGetX(XMVector3Length(move));
    if (len > 1e-6f) move = XMVectorScale(move, 1.0f / len);
    move = XMVectorScale(move, m_moveSpeed * dts);

    XMFLOAT3 mv; XMStoreFloat3(&mv, move);

    // --- 3) Y（上下）：重力＋ジャンプ（速度だけ先に更新） ---
    m_velY = m_gravity.Step(m_velY, dts);
    if (input.IsKeyUp(VK_SPACE) && m_onGround)
    {
        m_velY = m_jumpInitial;
        m_onGround = false;
    }

    // --- 4) XZ から先に動かす → 壁で押し出し（スライド） ---
    p.x += mv.x;
    ResolveWall(physics, p);

    p.z += mv.z;
    ResolveWall(physics, p);

    // --- 5) Y を動かす → 接地で床に固定（埋まらせない） ---
    p.y += m_velY * dts;

    // まず天井
    {
        float pushDown = physics.ResolveCapsuleCeiling(p, m_radius, m_halfHeight);
        if (pushDown > 0.0f)
        {
            p.y -= pushDown;
            if (m_velY > 0.0f) m_velY = 0.0f;
        }
    }

    // 次に床（最終的にここで位置を確定）
    ResolveGround(physics, p);

    // --- 6) 見た目の向き（Yaw）をカメラ forward に揃える ---
    float yawRad = std::atan2(XMVectorGetX(camF), XMVectorGetZ(camF));
    float yawDeg = DirectX::XMConvertToDegrees(yawRad);

    // 反映
    mdl->SetPosition(p);
    mdl->SetRotationEuler({ 0.0f, yawDeg, 0.0f });
}