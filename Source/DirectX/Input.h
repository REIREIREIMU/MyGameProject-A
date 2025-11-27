#pragma once
#include <windows.h>
#include <array>

//コントローラー入力用
// #include <Xinput.h>
// #pragma comment(lib, "xinput.lib")

class Input
{
public:
    Input() = default;
    ~Input() = default;

    //初期化
    bool Initialize(HWND hwnd);

    //毎フレーム更新
    void Update();

    //キーの状態問い合わせ
    bool IsKey(int vk) const;       //現在押されている
    bool IsKeyUp(int vk) const;     //今フレームで押された
    bool IsKeyDown(int vk) const;   //今フレームで離された

    //代表的な操作をラップ（好みで増やしてください）
    bool QuitRequested() const;       // ESC で終了
    bool RotateLeft() const;          // ← または A
    bool RotateRight() const;         // → または D
    bool ScaleUp() const;             // W（サイズアップ）
    bool ScaleDown() const;           // S（サイズダウン）

    // （将来）コントローラ対応：ここに Gamepad の状態取得/ラップを追加予定
    // 例）bool GamepadA_Pressed() const; など

private:
    HWND m_hwnd = nullptr;

    //キーボード全256キーの「現在」「前回」「押下/離しイベント」を保持
    std::array<uint8_t, 256> m_curr{};      //現在のキー状態（最下位ビット：押下）
    std::array<uint8_t, 256> m_prev{};      //前フレームのキー状態
    std::array<uint8_t, 256> m_pressed{};   //今フレームで押された
    std::array<uint8_t, 256> m_released{};  //今フレームで離された

    //内部ヘルパー：配列をゼロクリア
    void ClearAll();
};
