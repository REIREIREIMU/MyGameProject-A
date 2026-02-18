#pragma once
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/DirectX/Camera.h"
#include "Source/Game/Gravity.h"
#include <algorithm>
#include <cmath>
#undef max
#undef min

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
    void Attach(GameObject* obj);
    
    void SetCapsule(float radius, float halfHeight);

    void SetMoveSpeed(float s) { m_moveSpeed = s; }
    void SetJumpSpeed(float v) { m_jumpInitial = v; }

    void Reset()
    {
        m_velY = 0.0f;
        m_onGround = false;
        m_hasPrevPhys = false;
    }

    // 物理位置（カプセル中心）を直接セット
    void SetPhysicsPosition(const DirectX::XMFLOAT3& p);

    // 物理位置を返す（カメラ追従などはこれを見る）
    DirectX::XMFLOAT3 Position() const { return m_physPos; }

    // 入力に応じた移動・ジャンプ・物理接地
    void Update(const Input& input, const Camera& cam, PhysicsWorld& physics, double dt);
    
    // モデルのローカルAABBからカプセルを自動設定
    void FitCapsuleToModel(float padding = 0.06f, float maxRadius = 0.35f);
    
    // 現在の物理カプセル値を取得
    float Radius() const { return m_radius; }
    float HalfHeight() const { return m_halfHeight; }

    // HP/無敵
    void SetMaxHP(int hp) { m_maxHP = (hp > 0 ? hp : 1); m_hp = m_maxHP; }
    int  HP() const { return m_hp; }
    void RestoreFullHP() { m_hp = m_maxHP; }
    bool IsInvincible() const { return m_invulnT > 0.0f; }
    float InvulnRemaining() const { return m_invulnT; }      // 無敵中点滅時間
    void SetInvulnDuration(float sec) { m_invulnDur = (sec > 0.0f ? sec : 0.0f); }

    // ノックバック
    void ApplyKnockback(float dirX, float dirZ, float power = 4.5f, float dur = 0.25f) {
        // 方向の正規化（念のため）
        const float len = std::sqrt(dirX * dirX + dirZ * dirZ);
        if (len > 1e-6f) {
            dirX /= len; dirZ /= len;
        }
        m_knockVX = dirX * power;
        m_knockVZ = dirZ * power;
        m_knockT = dur;
        m_knockDur = std::max(1e-4f, dur);
        m_knockDisableInput = true; // ノックバック中は入力移動を抑制
    }

    // ダメージ適用（無敵中ならfalseで何もしない）
    bool TryHit(int damage = 1) {
        if (IsInvincible()) return false;
        m_hp = std::max(0, m_hp - std::max(1, damage));
        m_invulnT = m_invulnDur;
        return true;
    }

    // 無敵・ノックバック・速度などをリセット
    void ClearCombatState()
    {
        m_invulnT = 0.0f;
        m_knockVX = 0.0f;
        m_knockVZ = 0.0f;
        m_knockT = 0.0f;
        m_knockDur = 0.25f;
        m_knockDisableInput = false;
        m_velY = 0.0f;           // Y速度も安全側に
        m_onGround = false;      // 状態は再配置時に確定
    }

private:
    GameObject* m_obj = nullptr;
    Gravity     m_gravity;

    // 見た目に合わせた物理カプセルサイズ（必ずスポーン補正と一致させる）
    float m_radius = 0.25f;         // 球の半径（プレイヤーの丸い頭部に合わせるイメージ）
    float m_halfHeight = 1.75f;     // 胴体の半分の長さ（頭/足の球を除いた高さの半分）

    float m_moveSpeed = 3.5f;    // m/s
    float m_jumpInitial = 5.5f;  // m/s
    float m_velY = 0.0f;
    bool  m_onGround = false;

    // HP/無敵
    int   m_maxHP = 3;
    int   m_hp = 3;
    float m_invulnT = 0.0f;  // 残り無敵秒
    float m_invulnDur = 1.5f;  // 無敵時間（秒）

    // ノックバック用
    float m_knockVX = 0.0f;
    float m_knockVZ = 0.0f;
    float m_knockT = 0.0f;      // 残り時間
    float m_knockDur = 0.25f;   // 総時間
    bool  m_knockDisableInput = false;

    // 物理位置（カプセル中心）
    DirectX::XMFLOAT3 m_physPos{ 0,0,0 };

    // 前フレーム物理位置（床面跨ぎ判定）
    DirectX::XMFLOAT3 m_prevPhys{ 0,0,0 };
    bool m_hasPrevPhys = false;

    // モデル原点→足元のY（スケール込み）
    //   足元が原点より下にあるなら負値（例：minY=-1.0 なら -1.0）
    float m_modelFootYFromOrigin = 0.0f;

    // モデル原点→カプセル中心のY（スケール込み）
    float m_modelCenterYFromOrigin = 0.0f;

    // ---- 内部ヘルパ ----
    void RecalcModelOffsets();
    void ApplyToModel(); // 物理位置から描画位置へ反映

    // 足元 = 中心Y - (胴半長 + 半径) として床に固定
    void ResolveGround(const PhysicsWorld& physics, DirectX::XMFLOAT3& pos, const DirectX::XMFLOAT3& prevPos);

    // XZ の円 vs AABB で押し出し（Y の重なりは胴体の範囲で判定）
    void ResolveWall(const PhysicsWorld& physics, DirectX::XMFLOAT3& pos);
};
