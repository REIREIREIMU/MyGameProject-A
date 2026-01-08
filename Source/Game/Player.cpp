#include "Source/Game/Player.h"
#include "Source/DirectX/Input.h"
#include <DirectXMath.h>
#include <cmath>

using namespace DirectX;

XMFLOAT3 Player::Position() const {
    if (!m_obj || !m_obj->GetModel()) return { 0,0,0 };
    return m_obj->GetModel()->GetPosition();
}

void Player::Update(const Input& input, const Camera& cam, PhysicsWorld& physics, double dt)
{
    if (!m_obj || !m_obj->GetModel()) return;
    Model* mdl = m_obj->GetModel();
    XMFLOAT3 p = mdl->GetPosition();  // 現在位置 

    // --- カメラのワールド空間基底（forward/right）を取得 ---
     // View の逆行列 = カメラのワールド変換。r[2] が +Z（forward）、r[0] が +X（right）
    XMMATRIX V = cam.GetView();
    XMMATRIX inv = XMMatrixInverse(nullptr, V);
    XMVECTOR camF = XMVector3Normalize(inv.r[2]);  // forward（ワールド）
    XMVECTOR camR = XMVector3Normalize(inv.r[0]);  // right（ワールド）

    // Pitchの影響で forward にYが入ると坂に沿って浮き/沈みやすいのでXZ平面へ射影
    camF = XMVectorSet(XMVectorGetX(camF), 0.0f, XMVectorGetZ(camF), 0.0f);
    camR = XMVectorSet(XMVectorGetX(camR), 0.0f, XMVectorGetZ(camR), 0.0f);
    // 射影後に正規化
    camF = XMVector3Normalize(camF);
    camR = XMVector3Normalize(camR);

    // --- 水平移動（WASD）
    
    //float dx = 0.f, dz = 0.f;
    //if (input.IsKey('W')) dz += 1.f;
    //if (input.IsKey('S')) dz -= 1.f;
    //if (input.IsKey('D')) dx += 1.f;
    //if (input.IsKey('A')) dx -= 1.f;

    XMVECTOR move = XMVectorZero();
    if (input.IsKey('W')) move = XMVectorAdd(move, camF);
    if (input.IsKey('S')) move = XMVectorSubtract(move, camF);
    if (input.IsKey('D')) move = XMVectorAdd(move, camR);
    if (input.IsKey('A')) move = XMVectorSubtract(move, camR);

    // 正規化 & スピード
    /*float len = std::sqrt(dx * dx + dz * dz);
    if (len > 1e-6f) { dx /= len; dz /= len; }
    dx *= m_moveSpeed * static_cast<float>(dt);
    dz *= m_moveSpeed * static_cast<float>(dt);*/

    // 長さ（XZ平面）を算出して正規化＋速度反映
    float len = XMVectorGetX(XMVector3Length(move));
    if (len > 1e-6f) move = XMVectorScale(move, 1.0f / len);
    move = XMVectorScale(move, m_moveSpeed * static_cast<float>(dt));

    // --- 垂直（重力）
    m_velY = m_gravity.Step(m_velY, static_cast<float>(dt));   // v += g*dt
    if (input.IsKeyUp(VK_SPACE) && m_onGround) {               // ジャンプ開始
        m_velY = m_jumpInitial;
        m_onGround = false;
    }

    // 地面押し上げ量（接地判定）
    float pushUp = physics.ResolveCapsuleGround(p, m_radius, m_halfHeight);
    if (pushUp > 0.0f) {           // 接地
        //p.y += pushUp;
        if (m_velY < 0.f) m_velY = 0.f;
        m_onGround = true;
    }
    else {
        m_onGround = false;
    }

    // 垂直位置更新
    p.y += m_velY * static_cast<float>(dt);

    // --- 水平当たり判定（簡易）：球スイープ（半径 = capsule radius）
    // ここでは最小限のPoC：移動先にAABBがある場合は押し戻し（将来Capsuleスイープへ拡張）
    XMFLOAT3 mv; XMStoreFloat3(&mv, move);
    XMVECTOR start = XMVectorSet(p.x, p.y, p.z, 1);
    //XMVECTOR end = XMVectorSet(p.x + dx, p.y, p.z + dz, 1);
    XMVECTOR end = XMVectorSet(p.x + mv.x, p.y, p.z + mv.z, 1);

    // （簡易）線分スイープで近接判定 → 交差が近ければ縮退
    RayHit hit = physics.RaycastAABB(start, end);  // fraction∈[0,1]
    float f = hit.hit ? hit.fraction : 1.0f;

    // 近接なら減衰して止める（0.95はマージン）
    p.x += mv.x * f * 0.95f;
    p.z += mv.z * f * 0.95f;

    //p.x += dx * f * 0.95f; // 少し減衰をかけて壁近傍停止
    //p.z += dz * f * 0.95f;

    mdl->SetPosition(p);  // 更新 
}