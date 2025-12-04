#include "Source/DirectX/Input.h"
#include <cstring> // std::memset

//==================================================
// Input 実装
// ・GetKeyboardState で 256 キーの最上位ビットが押下状態
// ・Pressed/Released を算出し、ラップ関数で利用する
//==================================================

bool Input::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    ClearAll();
    return true;
}

void Input::ClearAll()
{
    m_curr.fill(0);
    m_prev.fill(0);
    m_pressed.fill(0);
    m_released.fill(0);
}

void Input::Update()
{
    // 直前状態を保存
    m_prev = m_curr;

    // Windows の 256 キー配列を取得（最上位ビット=押下）
    BYTE keys[256];
    if (::GetKeyboardState(keys))
    {
        for (int i = 0; i < 256; ++i)
        {
            // 最上位ビットが 1 なら押下状態
            m_curr[i] = (keys[i] & 0x80) ? 1 : 0;
            // ※低位ビット（トグル）は本実装では不使用（CapsLockなど）
        }
    }

    // 押下/離しイベントの更新
    for (int i = 0; i < 256; ++i)
    {
        m_pressed[i] = (m_curr[i] && !m_prev[i]) ? 1 : 0; // IsKeyUp で使用
        m_released[i] = (!m_curr[i] && m_prev[i]) ? 1 : 0; // IsKeyDown で使用
    }

    // （将来）XInput や RawInput もここで取得して統合可能
}

bool Input::IsKey(int vk) const
{
    return m_curr[vk] != 0;
}

bool Input::IsKeyUp(int vk) const
{
    return m_pressed[vk] != 0;
}

bool Input::IsKeyDown(int vk) const
{
    return m_released[vk] != 0;
}

bool Input::QuitRequested() const
{
    // ESC キーで終了
    return IsKeyUp(VK_ESCAPE);
}

bool Input::RotateLeft() const
{
    // 左矢印 or 'A'
    return IsKey(VK_LEFT) || IsKey('A');
}

bool Input::RotateRight() const
{
    // 右矢印 or 'D'
    return IsKey(VK_RIGHT) || IsKey('D');
}

bool Input::ScaleUp() const
{
    // 上矢印 or 'W'
    return IsKey(VK_UP) || IsKey('W');
}

bool Input::ScaleDown() const
{
    // 下矢印 or 'S'
    return IsKey(VK_DOWN) || IsKey('S');
}
