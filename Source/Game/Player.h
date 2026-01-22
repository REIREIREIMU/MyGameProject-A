#pragma once
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/DirectX/Camera.h"
#include "Source/Game/Gravity.h"
#include <algorithm>

//==================================================
// Player
// 役割：TPS プレイヤーの移動・ジャンプ・接地/壁衝突を安定処理。
// 変更点：
//  - 物理サイズを見た目に合わせて適正化（半径/胴体半長）
//  - Y（上下）と XZ（水平方向）を分離処理
//  - 接地は「押し戻し」ではなく「床上に即座に固定」
//  - 壁は 円（XZ）vs AABB の最近点押し出し（自然にスライド）
//  - 天井は押し下げ＋上向き速度クリア
//==================================================
class Player
{
public:
    void Attach(GameObject* obj) { m_obj = obj; }
    void SetCapsule(float radius, float halfHeight) { m_radius = radius; m_halfHeight = halfHeight; }
    void SetMoveSpeed(float s) { m_moveSpeed = s; }
    void SetJumpSpeed(float v) { m_jumpInitial = v; }
    void Reset() { m_velY = 0.0f; m_onGround = false; }

    // 入力に応じた移動・ジャンプ・物理接地
    void Update(const Input& input,
        const Camera& cam,
        PhysicsWorld& physics,
        double dt);

    DirectX::XMFLOAT3 Position() const;

private:
    GameObject* m_obj = nullptr;
    Gravity     m_gravity;

    // ★見た目に合わせた物理カプセルサイズ（必要なら微調整）
    float m_radius = 0.25f; // 球の半径（プレイヤーの丸い頭部に合わせるイメージ）
    float m_halfHeight = 0.45f; // 胴体の半分の長さ（頭/足の球を除いた高さの半分）

    float m_moveSpeed = 3.5f; // m/s
    float m_jumpInitial = 5.5f; // m/s
    float m_velY = 0.0f;
    bool  m_onGround = false;

    // ---- 内部ヘルパ ----
    // 足元 = 中心Y - (胴半長 + 半径) として床に固定
    void ResolveGround(const PhysicsWorld& physics, DirectX::XMFLOAT3& pos);

    // XZ の円 vs AABB で押し出し（Y の重なりは胴体の範囲で判定）
    void ResolveWall(const PhysicsWorld& physics, DirectX::XMFLOAT3& pos);
};