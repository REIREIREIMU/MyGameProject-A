#pragma once
#include <string>
#include <vector>
#include <d3d11.h>
#include <DirectXMath.h>
#include "Source/DirectX/Model.h"
#include "Source/DirectX/Camera.h"
#include "Source/DirectX/Input.h"

//==================================================
// GameObject
// 役割：1つの「見た目」を持つ描画単位（Model参照）
// ・Transform（位置/回転/スケール）は Model 側に委譲
// ・Updateで挙動（入力に応じたサイズ変更など）を加え、Renderで描画
// ・Z軸回転の加算 API を用意（Scene の rotateSpeed を渡す用途）
//==================================================
class GameObject
{
public:
    GameObject() = default;
    ~GameObject() = default;

    // 初期化：描画対象モデルの参照を設定
    bool Initialize(Model* model);

    // オブジェクト名
    void SetName(const std::wstring& name) { m_name = name; }
    const std::wstring& GetName() const { return m_name; }

    // タグ文字列
    void SetTag(const std::wstring& tag) { m_tag = tag; }
    const std::wstring& GetTag() const { return m_tag; }

    // レイヤ番号
    void SetLayer(int layer) { m_layer = layer; }
    int  GetLayer() const { return m_layer; }

    // 有効フラグ
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    bool IsEnabled() const { return m_enabled; }


    // Model参照（必要なら直接アクセス）
    Model* GetModel() { return m_model; }

    // 変換ヘルパー（Model へ委譲）
    void SetPosition(const DirectX::XMFLOAT3& p);
    void SetRotationEuler(const DirectX::XMFLOAT3& rDegXYZ);
    void SetScale(const DirectX::XMFLOAT3& s);

    // Z回転の加算（ラジアン/度）
    void AddRotationZRad(float rad); // radをdegへ変換して内部角度に加算
    void AddRotationZDeg(float deg); // 度数法の加算

    // 毎フレームの更新（必要なら入力に応じた挙動を追加）
    void Update(const Input& input, float deltaTime);

    // 描画
    void Render(ID3D11DeviceContext* ctx, const Camera& cam);

private:
    std::wstring m_name;        // オブジェクト名
    std::wstring m_tag;         // タグ文字列（フィルタ用）
    int          m_layer = 0;   // レイヤ番号（描画順等で使用予定）
    bool m_enabled = true;      // 有効/無効

    Model* m_model = nullptr;   // 参照（所有しない）
    float m_angleDegZ = 0.0f;   // Z軸角度の蓄積（度）
};
