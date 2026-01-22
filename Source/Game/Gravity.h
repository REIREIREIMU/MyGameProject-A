#pragma once
class Gravity {
public:
    explicit Gravity(float g = -9.8f) : m_g(g) {}
    float Step(float velY, float dt) const { return velY + m_g * dt; }
    void SetG(float g) { m_g = g; }
    float G() const { return m_g; }
private:
    float m_g;
};
