#pragma once
#include <windows.h>
#include <array>

//==================================================
// Input
// 役割：キーボード入力（GetKeyboardState）を簡易ラップ
// ・IsKey     ：現在押されている
// ・IsKeyUp   ：今フレームで押された（Pressed）
// ・IsKeyDown ：今フレームで離された（Released）
// ・QuitRequested：ESCで終了要求
//==================================================
// コントローラ入力用（将来拡張）
// #include <Xinput.h>
// #pragma comment(lib, "xinput.lib")

class Input
{
public:
    Input() = default;
    ~Input() = default;

    // 初期化（ウィンドウハンドル保持）
    bool Initialize(HWND hwnd);

    // 毎フレーム更新（押下/離し状態を更新）
    void Update();

    // キー状態問い合わせ
    bool IsKey(int vk) const;    // 現在押されている
    bool IsKeyUp(int vk) const;  // 今フレームで押された
    bool IsKeyDown(int vk) const;// 今フレームで離された

    // 代表的な操作ラップ（お好みで増やせる）
    bool QuitRequested() const;  // ESCで終了
    bool RotateLeft()  const;    // ← または 'A'
    bool RotateRight() const;    // → または 'D'
    bool ScaleUp()     const;    // ↑ または 'W'
    bool ScaleDown()   const;    // ↓ または 'S'

private:
    HWND m_hwnd = nullptr;

    // キーボード全256キーの「現在」「前回」「押下/離しイベント」を保持
    std::array<uint8_t, 256> m_curr{};     // 現在のキー状態（最上位ビット：押下）
    std::array<uint8_t, 256> m_prev{};     // 前フレームのキー状態
    std::array<uint8_t, 256> m_pressed{};  // 今フレームで押された
    std::array<uint8_t, 256> m_released{}; // 今フレームで離された

    // 内部ヘルパー：配列をゼロクリア
    void ClearAll();
};
