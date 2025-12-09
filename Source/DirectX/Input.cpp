#include "Source/DirectX/Input.h"
#include <windowsx.h> 
#include <cstring>

//==================================================
// Input 実装
// ・GetKeyboardState で 256 キーの最上位ビットが押下状態
// ・Pressed/Released を算出し、ラップ関数で利用
//==================================================
bool Input::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    ClearAll();
    return true;
}

void Input::ClearAll()
{
    // キーボード
    m_curr.fill(0);
    m_prev.fill(0);
    m_pressed.fill(0);
    m_released.fill(0);

    // マウス（ボタン）
    m_mouseBtnCurr.fill(0);
    m_mouseBtnPrev.fill(0);
    m_mouseBtnPressed.fill(0);
    m_mouseBtnReleased.fill(0);

    // マウス（座標・デルタ）
    m_mousePos = { 0,0 }; 
    m_mousePrev = { 0,0 };
    m_mouseDelta = { 0,0 };

    // ホイール
    m_wheelDelta = 0;

}

void Input::Update()
{
    // 直前状態を保存
    m_prev = m_curr;

    BYTE keys[256];
    if (::GetKeyboardState(keys))
    {
        for (int i = 0; i < 256; ++i)
        {
            // 最上位ビットが 1 なら押下状態
            m_curr[i] = (keys[i] & 0x80) ? 1 : 0;
        }
    }

    // 押し/離しイベントの更新
    for (int i = 0; i < 256; ++i)
    {
        m_pressed[i] = (m_curr[i] && !m_prev[i]) ? 1 : 0; // 今フレームで押された
        m_released[i] = (!m_curr[i] && m_prev[i]) ? 1 : 0; // 今フレームで離された
    }

    // Mouse 更新（押下/離し）
    for (int i = 0; i < 3; ++i)
    {
        m_mouseBtnPressed[i] = (m_mouseBtnCurr[i] && !m_mouseBtnPrev[i]) ? 1 : 0;
        m_mouseBtnReleased[i] = (!m_mouseBtnCurr[i] && m_mouseBtnPrev[i]) ? 1 : 0;
    }
    m_mouseBtnPrev = m_mouseBtnCurr;
}

bool Input::IsKey(int vk) const     { return m_curr[vk] != 0; }
bool Input::IsKeyUp(int vk) const   { return m_pressed[vk] != 0; }
bool Input::IsKeyDown(int vk) const { return m_released[vk] != 0; }
bool Input::QuitRequested() const   { return IsKeyUp(VK_ESCAPE); }

bool Input::RotateLeft()  const { return IsKey(VK_LEFT) || IsKey('A'); }
bool Input::RotateRight() const { return IsKey(VK_RIGHT)|| IsKey('D'); }
bool Input::ScaleUp()     const { return IsKey(VK_UP)   || IsKey('W'); }
bool Input::ScaleDown()   const { return IsKey(VK_DOWN) || IsKey('S'); }


//==================================================
// マウスメッセージ受理（WndProc → Direct3D → Input）
//==================================================
void Input::OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_LBUTTONDOWN: m_mouseBtnCurr[(int)MouseButton::Left] = 1;  break;
    case WM_LBUTTONUP:   m_mouseBtnCurr[(int)MouseButton::Left] = 0;  break;
    case WM_RBUTTONDOWN: m_mouseBtnCurr[(int)MouseButton::Right] = 1; break;
    case WM_RBUTTONUP:   m_mouseBtnCurr[(int)MouseButton::Right] = 0; break;
    case WM_MBUTTONDOWN: m_mouseBtnCurr[(int)MouseButton::Middle] = 1;break;
    case WM_MBUTTONUP:   m_mouseBtnCurr[(int)MouseButton::Middle] = 0;break;

    case WM_MOUSEMOVE:
    {
        // クライアント座標の x,y を取得
        POINT p{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        // 移動量 = 今回 - 前回
        m_mouseDelta.x = p.x - m_mousePos.x;
        m_mouseDelta.y = p.y - m_mousePos.y;
        m_mousePrev = m_mousePos;
        m_mousePos = p;
        break;
    }
    case WM_MOUSEWHEEL:
    {
        // 120 で 1 ノッチ：積算（フレームの Update でリセットしない運用例）
        const short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        m_wheelDelta += (int)delta;
        break;
    }
    default: break;
    }
}