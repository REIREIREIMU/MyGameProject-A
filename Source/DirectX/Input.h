#pragma once
#include <windows.h>
#include <array>
//==================================================
// Input
// 役割：キーボード入力（GetKeyboardState）を簡易ラップ
// ・IsKey     ：現在押されている
// ・IsKeyUp   ：今フレームで押された（Pressed）
// ・IsKeyDown ：今フレームで離された（Released）
// ・QuitRequested：ESC で終了要求
//==================================================
class Input
{
public:
    Input() = default;
    ~Input() = default;

    bool Initialize(HWND hwnd);
    void Update();

    bool IsKey(int vk) const;    // 現在押されている
    bool IsKeyUp(int vk) const;  // 今フレームで押された
    bool IsKeyDown(int vk) const;// 今フレームで離された

    bool QuitRequested() const;  // ESC

    // 代表的な操作ラップ（お好みで増やせる）
    bool RotateLeft()  const; // ← または 'A'
    bool RotateRight() const; // → または 'D'
    bool ScaleUp()     const; // ↑ または 'W'
    bool ScaleDown()   const; // ↓ または 'S'

private:
    HWND m_hwnd = nullptr;
    std::array<uint8_t, 256> m_curr{};     // 現在のキー状態（最上位ビット：押下）
    std::array<uint8_t, 256> m_prev{};     // 前フレームのキー状態
    std::array<uint8_t, 256> m_pressed{};  // 今フレームで押された
    std::array<uint8_t, 256> m_released{}; // 今フレームで離された

    void ClearAll();
};
