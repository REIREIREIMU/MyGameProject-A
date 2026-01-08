#pragma once
#include "Source/DirectX/GameObject.h"
#include "Source/DirectX/PhysicsWorld.h"
#include "Source/DirectX/Camera.h"
#include "Source/Game/Gravity.h"

class Player
{
public:
    void Attach(GameObject* obj) { m_obj = obj; }
    void SetCapsule(float radius, float halfHeight) { m_radius = radius; m_halfHeight = halfHeight; }
    void SetMoveSpeed(float s) { m_moveSpeed = s; }
    void SetJumpSpeed(float v) { m_jumpInitial = v; }
    void Reset() { m_velY = 0.0f; m_onGround = false; }

    // 入力に応じた移動・ジャンプ、物理接地
    void Update(const Input& input,
        const Camera& cam,
        PhysicsWorld& physics,
        double dt);

    DirectX::XMFLOAT3 Position() const;
private:
protected:
    GameObject* m_obj = nullptr; // 所有はSpawner（Model）/ Direct3D（GameObject配列）
    Gravity m_gravity;
    float m_radius = 0.3f;
    float m_halfHeight = 0.9f;
    float m_moveSpeed = 3.5f;     // m/s
    float m_jumpInitial = 5.5f;   // 初速度 m/s
    float m_velY = 0.0f;
    bool  m_onGround = false;
};
