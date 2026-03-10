#include "Source/Game/Player.h"
#include "Source/DirectX/Input.h"
#include <DirectXMath.h>
#include <cmath>
#include <cfloat>   // FLT_MAX
#include <algorithm>

using namespace DirectX;

namespace {
    // 通常の着地許容
    constexpr float kSnapTolerance = 0.12f;

    // フォールバック（強制復帰）の「上面からの帯」サイズ
    constexpr float kAabbForceSnapBandFrac = 0.20f; // ← 例：上 35% を“救済帯”に
   
    // XZ の内側判定に加える微小余白
    constexpr float kXZInsidePadding = 1e-3f;

} 

//--------------------------------------------------
// Attach：ModelのローカルAABBから「原点→足元/中心」オフセットを自動計算
//--------------------------------------------------
void Player::Attach(GameObject* obj)
{
    m_obj = obj;

    // 初期物理位置は「今のモデル位置を一旦カプセル中心とみなす」
    // ※ すぐ SetPhysicsPosition で上書きされる運用を想定
    if (m_obj && m_obj->GetModel())
    {
        Model* mdl = m_obj->GetModel();

        // 先にオフセットを計算（m_radius/m_halfHeight を使う）
        RecalcModelOffsets();

        XMFLOAT3 origin = mdl->GetPosition();
        m_physPos = origin;
        m_physPos.y = origin.y + m_modelCenterYFromOrigin;

        // 描画位置へ反映
        ApplyToModel();
    }

    m_hasPrevPhys = false;
}

void Player::SetCapsule(float radius, float halfHeight)
{
    m_radius = radius;
    m_halfHeight = halfHeight;

    RecalcModelOffsets();
    ApplyToModel();
}

//--------------------------------------------------
// モデルのローカルAABB(min.y)から、原点→足元・原点→カプセル中心を算出
//--------------------------------------------------
void Player::RecalcModelOffsets()
{
    if (!m_obj || !m_obj->GetModel()) return;

    Model* mdl = m_obj->GetModel();

    XMFLOAT3 lmin{}, lmax{};
    mdl->GetLocalBounds(lmin, lmax);

    // スケール（YだけでOK：縦方向補正）
    const float sy = mdl->GetScale().y;

    // 原点→足元（ローカルAABBのmin.y）
    m_modelFootYFromOrigin = lmin.y * sy;

    // 足元→カプセル中心 のオフセット
    const float centerFromFoot = (m_halfHeight + m_radius);

    // 原点→カプセル中心
    m_modelCenterYFromOrigin = m_modelFootYFromOrigin + centerFromFoot;
}

//--------------------------------------------------
// 物理位置（カプセル中心）から、モデル原点の描画位置を決めて反映
//--------------------------------------------------
void Player::ApplyToModel()
{
    if (!m_obj || !m_obj->GetModel()) return;

    Model* mdl = m_obj->GetModel();

    // 物理中心 = 原点 + (原点→中心)
    // よって 原点 = 物理中心 - (原点→中心)
    XMFLOAT3 originPos = m_physPos;
    originPos.y = m_physPos.y - m_modelCenterYFromOrigin;

    mdl->SetPosition(originPos);
}

//--------------------------------------------------
void Player::SetPhysicsPosition(const XMFLOAT3& p)
{
    m_physPos = p;
    ApplyToModel();
    m_hasPrevPhys = false;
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

//--------------------------------------------------
// 修正: std::min の型一致問題と dt 未定義エラーの修正
//--------------------------------------------------
void Player::ResolveGround(const PhysicsWorld& physics, DirectX::XMFLOAT3& pos, const DirectX::XMFLOAT3& prevPos)
{
    using namespace DirectX;

    // 先に三角形地形をサンプル
    const float offset = (m_halfHeight + m_radius);
    const float groundY = physics.SampleGroundHeight(pos.x, pos.z);

    if (groundY > -1e8f) // 見つかった
    {
        const float foot = pos.y - offset;
        const float eps = 1e-4f;

        // 上昇中のときは地面に吸着しない（段差の手前で貼り付くのを防ぐ）
        if (m_velY <= 0.0f) {
            if (foot <= groundY + eps) {
                pos.y = groundY + offset;
                m_velY = 0.0f;
                m_onGround = true;
                return; // 地形で確定
            }
        }
        // 上昇中は地形での着地判定をスキップ（通過のみ）
    }

   // 上昇中に床へ吸われるのを防ぐ（必要なら残す）
   if (m_velY > 0.0f)
   {
       m_onGround = false;
       return;
   }

   const float prevFootY = prevPos.y - offset;
   const float currFootY = pos.y - offset;

   float bestTopY = -FLT_MAX;
   bool grounded = false;

   const float snap = 0.12f; // 着地許容（調整可：0.05～0.2）
   const float eps = 1e-4f;

   for (const auto& aabb : physics.StaticAABBs())
   {
       // XZ 判定（半径込み）
       if (pos.x + m_radius < aabb.min.x) continue;
       if (pos.x - m_radius > aabb.max.x) continue;
       if (pos.z + m_radius < aabb.min.z) continue;
       if (pos.z - m_radius > aabb.max.z) continue;

       const float topY = aabb.max.y;

       // 「前フレームで床より上にいて」→「今フレームで床面に到達/通過」したときだけ着地
       const bool wasAbove = (prevFootY >= topY - eps);
       const bool nowBelowOrNear = (currFootY <= topY + snap);

       if (wasAbove && nowBelowOrNear)
       {
           bestTopY = std::max(bestTopY, topY);
           grounded = true;
       }
   }

   if (grounded)
   {
       // 床上に固定（埋まり防止）
       pos.y = bestTopY + offset;
       m_velY = 0.0f;
       m_onGround = true;
   }
   else
   {
       m_onGround = false;

       // フォールバックスナップ：足元がブロック厚み(min.y..max.y)に入り込んだら上面に強制吸着
       //    - 角/境界ですり抜け判定になったフレームでも、足元がAABB内部に潜れば救う
       const float offset = (m_halfHeight + m_radius);
       const float currFootY = pos.y - offset;

       bool snapped = false;
       float bestTopY = -FLT_MAX;

       for (const auto& aabb : physics.StaticAABBs())
       {
           // XZ: 足元の水平位置が AABB 内（半径ぶん広げ）にあるか
           if (pos.x + m_radius < aabb.min.x - kXZInsidePadding) continue;
           if (pos.x - m_radius > aabb.max.x + kXZInsidePadding) continue;
           if (pos.z + m_radius < aabb.min.z - kXZInsidePadding) continue;
           if (pos.z - m_radius > aabb.max.z + kXZInsidePadding) continue;

           const float topY = aabb.max.y;
           const float botY = aabb.min.y;
           const float h = (topY - botY);
           const float band = std::max(0.0f, h * kAabbForceSnapBandFrac);
           const float bandStartY = topY - band;
           const float epsY = 1e-4f;

           // Y: 足元が AABB の「厚み」(min.y..max.y) の間に入り込んでいないか
           //    → 入っていたら、上面(max.y)に吸着させる
           if (currFootY > bandStartY - epsY && currFootY <= topY + epsY)
           {
               if (topY > bestTopY) { bestTopY = topY;
               snapped = true; }
           }
       }
       if (snapped)
       {
           pos.y = bestTopY + offset; // ブロック上へ強制復帰
           m_velY = 0.0f;
           m_onGround = true;
           return;
       }
   }
}

void Player::Update(const Input& input, const Camera& cam, PhysicsWorld& physics, double dt)
{
    if (!m_obj || !m_obj->GetModel()) return;

    Model* mdl = m_obj->GetModel();

    // 無敵タイマの減衰
    if (m_invulnT > 0.0f) {
        m_invulnT = std::max(0.0f, m_invulnT - static_cast<float>(dt));
    }

    // ノックバック減衰
    const float dts = static_cast<float>(dt);
    float kbx = 0.0f, kbz = 0.0f;
    if (m_knockT > 0.0f) {
        const float t = m_knockT / m_knockDur;      // 1→0
        const float damp = 0.95f;                   // 毎フレ減速（調整可）
        kbx = m_knockVX * dts;
        kbz = m_knockVZ * dts;
        m_knockVX *= damp;
        m_knockVZ *= damp;
        m_knockT -= dts;
        if (m_knockT <= 0.0f) {
            m_knockVX = m_knockVZ = 0.0f;
            m_knockT = 0.0f;
            m_knockDisableInput = false;            // 入力復帰
        }
    }

    // 物理位置（カプセル中心）を基準にする
    XMFLOAT3 p = m_physPos;

    // 前フレーム位置の確保（初回だけ現在位置で初期化）
    if (!m_hasPrevPhys)
    {
        m_prevPhys = p;
        m_hasPrevPhys = true;
    }
    XMFLOAT3 prevP = p;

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
    if(!m_knockDisableInput) {
        if (input.IsKey('W')) move = XMVectorAdd(move, camF);
        if (input.IsKey('S')) move = XMVectorSubtract(move, camF);
        if (input.IsKey('D')) move = XMVectorAdd(move, camR);
        if (input.IsKey('A')) move = XMVectorSubtract(move, camR);
    }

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
    p.x += (mv.x + kbx);
    ResolveWall(physics, p);

    p.z += (mv.z + kbz);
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
    ResolveGround(physics, p, prevP);

    // --- 6) 見た目の向き（Yaw）をカメラ forward に揃える ---
    float yawRad = std::atan2(XMVectorGetX(camF), XMVectorGetZ(camF));
    float yawDeg = DirectX::XMConvertToDegrees(yawRad);

    // 反映
    mdl->SetRotationEuler({ 0.0f, yawDeg, 0.0f });

    // 物理位置確定 → モデルに反映
    m_physPos = p;
    ApplyToModel();

    // prevPos 更新
    m_prevPhys = p;
}

// モデルのローカルAABBからカプセルを自動フィット
void Player::FitCapsuleToModel(float padding, float maxRadius)
{
    if (!m_obj || !m_obj->GetModel()) return;

    Model* mdl = m_obj->GetModel();

    XMFLOAT3 lmin{}, lmax{};
    mdl->GetLocalBounds(lmin, lmax); // ローカルAABB

    const XMFLOAT3 s = mdl->GetScale();

    // ローカルAABB寸法（スケール反映）
    const float widthX = (lmax.x - lmin.x) * s.x;
    const float widthZ = (lmax.z - lmin.z) * s.z;
    const float heightY = (lmax.y - lmin.y) * s.y;

    // 半径：XZの太さから決める（太い方の半分）
    float r = 0.5f * (widthX > widthZ ? widthX : widthZ);
    r = std::min(r, maxRadius);

    // paddingで少し小さめに（くぐりやすくする）
    r = std::max(0.05f, r - padding);

    // カプセル全高 = 2*(halfHeight + radius)
    // halfHeight = height/2 - radius
    float hh = 0.5f * heightY - r;

    // 極端に小さくならないよう下限
    hh = std::max(0.10f, hh - padding);

    m_radius = r;
    m_halfHeight = hh;

    // オフセット再計算 → モデル反映
    RecalcModelOffsets();
    ApplyToModel();

}
