#pragma once
#include <windows.h>
#include <array>

//==================================================
// Input
// 役割：キーボード入力（GetKeyboardState）を簡易ラップ
// ・IsKey     ：現在押されている
// ・IsKeyUp   ：今フレームで押された（Pressed）
// ・IsKeyDown ：今フレームで離された（Released）
// ・Mouse：左/右/中ボタン・カーソル座標・フレーム間の移動量・ホイール
// ・QuitRequested：ESC で終了要求
//==================================================
class Input
{
public:
    Input() = default;
    ~Input() = default;

    bool Initialize(HWND hwnd);
    void Update();

    // - キーボード -
    bool IsKey(int vk) const;      // 現在押されている
    bool IsKeyUp(int vk) const;    // 今フレームで押された（Pressed）
    bool IsKeyDown(int vk) const;  // 今フレームで離された（Released）
    bool QuitRequested() const;    // ESC

    // 代表的な操作ラップ（お好みで増やせる）
    bool RotateLeft()  const; // ← または 'A'
    bool RotateRight() const; // → または 'D'
    bool ScaleUp()     const; // ↑ または 'W'
    bool ScaleDown()   const; // ↓ または 'S'

    // - マウス -
    enum class MouseButton { Left = 0, Right = 1, Middle = 2 };

    // ボタン状態
    bool IsMouse(MouseButton b)     const { return m_mouseBtnCurr[(int)b] != 0; }
    bool IsMouseUp(MouseButton b)   const { return m_mouseBtnPressed[(int)b] != 0; }
    bool IsMouseDown(MouseButton b) const { return m_mouseBtnReleased[(int)b] != 0; }

    // 位置・移動量（クライアント座標）
    POINT MousePos()   const { return m_mousePos; }
    POINT MouseDelta() const { return m_mouseDelta; }

    // ホイール（今フレームの合計デルタ：120単位が1ノッチ）
    int   WheelDelta() const { return m_wheelDelta; }
    void  ClearWheel() { m_wheelDelta = 0; } // フレーム終端でクリア用

    // WndProc から呼ぶ（マウスメッセージの受け口）
    void OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam);

private:
    HWND m_hwnd = nullptr;

    // - Keyboard -
    std::array<uint8_t, 256> m_curr{};     // 現在のキー状態（最上位ビット：押下）
    std::array<uint8_t, 256> m_prev{};     // 前フレームのキー状態
    std::array<uint8_t, 256> m_pressed{};  // 今フレームで押された
    std::array<uint8_t, 256> m_released{}; // 今フレームで離された

    void ClearAll();

    // - Mouse -
    std::array<uint8_t, 3> m_mouseBtnCurr{};     // L/R/M
    std::array<uint8_t, 3> m_mouseBtnPrev{};
    std::array<uint8_t, 3> m_mouseBtnPressed{};
    std::array<uint8_t, 3> m_mouseBtnReleased{};

    POINT m_mousePos    { 0, 0 };
    POINT m_mousePrev   { 0, 0 };
    POINT m_mouseDelta  { 0, 0 };

    int   m_wheelDelta{ 0 };  // 今フレーム合計（複数回の WM_MOUSEWHEEL を加算）
};