#include "Input.h"
#include <cstring> // std::memset

//ウィンドウハンドルを保持
bool Input::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    ClearAll();
    return true;
}

//キーボードの現在状態を取得して保存（押下/離しを更新）
void Input::ClearAll()
{
    m_curr.fill(0);
    m_prev.fill(0);
    m_pressed.fill(0);
    m_released.fill(0);
}

void Input::Update()
{
    //直前状態を保存
    m_prev = m_curr;

    //Windows の 256 キー配列を取得（最下位ビットが押下状態）
    BYTE keys[256];
    if (::GetKeyboardState(keys))
    {
        for (int i = 0; i < 256; ++i)
        {
            //最下位ビットが 1 なら押下
            m_curr[i] = (keys[i] & 0x80) ? 1 : 0;
        }
    }

    //押下/離しイベントの更新
    for (int i = 0; i < 256; ++i)
    {
        m_pressed[i] = (m_curr[i] && !m_prev[i]) ? 1 : 0;
        m_released[i] = (!m_curr[i] && m_prev[i]) ? 1 : 0;
    }

    // （将来）ここで XInput の状態も取得して、ゲームパッドの入力に反映可能
    // 例：
    // XINPUT_STATE state{};
    // if (XInputGetState(0, &state) == ERROR_SUCCESS) { ... }
}

bool Input::IsDown(int vk) const
{
    return m_curr[vk] != 0;
}

bool Input::WasPressed(int vk) const
{
    return m_pressed[vk] != 0;
}

bool Input::WasReleased(int vk) const
{
    return m_released[vk] != 0;
}

bool Input::QuitRequested() const
{
    //ESC キーで終了
    return WasPressed(VK_ESCAPE);
}

bool Input::RotateLeft() const
{
    //左矢印 or 'A'
    return IsDown(VK_LEFT) || IsDown('A');
}

bool Input::RotateRight() const
{
    //右矢印 or 'D'
    return IsDown(VK_RIGHT) || IsDown('D');
}

bool Input::ScaleUp() const
{
    //上矢印 or 'W'
    return IsDown(VK_UP) || IsDown('W');
}

bool Input::ScaleDown() const
{
    //下矢印 or 'S'
    return IsDown(VK_DOWN) || IsDown('S');
}
