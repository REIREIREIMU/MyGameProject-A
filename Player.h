#pragma once
#include <DirectXMath.h>
#include "Source/DirectX/Input.h"
#include "Source/DirectX/PhysicsWorld.h"

//==================================================
// Player
// 役割：WASD 移動 + Space ジャンプの最小実装（簡易物理）
// ・位置/速度/接地/キャラ形状（Capsule）を管理
// ・Update：入力→速度更新→重力→接地補正→位置更新
//==================================================
class Player
{
public:
    bool Initialize(const DirectX::XMFLOAT3& startPos = { 0,0,0 })
    {
        m_pos = startPos;
        m_vel = { 0,0,0 };
        m_grounded = false;
        return true;
    }

    void Update(const Input& input, const PhysicsWorld& physics, float dt)
    {
        using namespace DirectX;

        // 入力による平行移動（ワールド軸）
        XMFLOAT3 move{ 0,0,0 };
        if (input.IsKey('W')) move.z += +1.0f;
        if (input.IsKey('S')) move.z += -1.0f;
        if (input.IsKey('D')) move.x += +1.0f;
        if (input.IsKey('A')) move.x += -1.0f;

        // 正規化 & 速度反映
        XMVECTOR m = XMVectorSet(move.x, 0.0f, move.z, 0.0f);
        float len = XMVectorGetX(XMVector3Length(m));
        if (len > 1e-6f) m = XMVectorScale(XMVector3Normalize(m), m_moveSpeed);

        // ジャンプ（Space で上向き速度付与；接地時のみ）
        if (input.IsKeyUp(VK_SPACE) && m_grounded)
            m_vel.y = m_jumpSpeed;

        // 重力
        m_vel.y += m_gravity * dt;

        // 移動合成
        XMVECTOR vel = XMVectorSet(XMVectorGetX(m), 0.0f, XMVectorGetZ(m), 0.0f);
        vel = XMVectorAdd(vel, XMVectorSet(0.0f, m_vel.y, 0.0f, 0.0f));
        // 位置更新
        m_pos.x += XMVectorGetX(vel) * dt;
        m_pos.y += XMVectorGetY(vel) * dt;
        m_pos.z += XMVectorGetZ(vel) * dt;

        // 簡易接地補正（PhysicsWorld の AABB 上面に潜らない）
        float pushUp = physics.ResolveCapsuleGround(m_pos, m_capsuleRadius, m_capsuleHalfHeight);
        if (pushUp > 0.0f)
        {
            m_pos.y += pushUp;  // 地面に押し上げ
            m_vel.y = 0.0f;     // 垂直速度クリア
            m_grounded = true;
        }
        else
        {
            m_grounded = false;
        }
    }

    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

private:
    DirectX::XMFLOAT3 m_pos{ 0,0,0 };
    DirectX::XMFLOAT3 m_vel{ 0,0,0 };
    bool m_grounded = false;

    // パラメータ
    float m_moveSpeed = 3.0f;    // m/s
    float m_jumpSpeed = 4.5f;    // m/s
    float m_gravity = -9.8f;     // m/s^2（簡易）

    // カプセル形状（地面接触判定用）
    float m_capsuleRadius = 0.3f;
    float m_capsuleHalfHeight = 0.9f;
};
