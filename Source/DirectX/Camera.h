#pragma once
#include <DirectXMath.h>
#include "Source\\DirectX\\Input.h"

class Camera
{
public:
    Camera() = default;
    ~Camera() = default;

    //初期化
    bool Initialize(float aspect,
        float fovDeg = 60.0f,
        float nearZ = 0.1f,
        float farZ = 100.0f);

    //毎フレーム更新：入力に応じてカメラの位置/向きを更新
    void Update(const Input& input);

    //行列の取得
    DirectX::XMMATRIX GetView() const;
    DirectX::XMMATRIX GetProj() const;

    //位置の設定/取得（必要なら外部からも操作可能）
    void SetPosition(const DirectX::XMFLOAT3& p) { m_pos = p; }
    DirectX::XMFLOAT3 GetPosition() const { return m_pos; }

private:
    //カメラのオイラー角（ラジアン）：ヨー（Y回り）、ピッチ（X回り）
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;

    //位置（初期：原点の少し手前）
    DirectX::XMFLOAT3 m_pos{ 0.0f, 0.0f, -2.0f };

    //1フレームあたりの移動量/回転量（簡易：フレーム依存）
    float m_moveStep = 0.05f;                                 //移動ステップ
    float m_rotateStep = DirectX::XMConvertToRadians(1.5f);   //回転ステップ

    //投影パラメータ
    float m_aspect = 1.5f;
    float m_fov = DirectX::XMConvertToRadians(60.0f);
    float m_nearZ = 0.1f;
    float m_farZ = 100.0f;
};
