#pragma once
#include <string>
#include <d3d11.h>
#include <DirectXMath.h>
#include "Source/DirectX/Model.h"
#include "Source/DirectX/Camera.h"
#include "Source/DirectX/Input.h"

//GameObjectクラス
class GameObject
{
public:
    GameObject() = default;
    ~GameObject() = default;

    //初期化：描画対象モデルの参照を設定
    bool Initialize(Model* model);

    //名前／有効フラグ
    void SetName(const std::wstring& name) { m_name = name; }
    const std::wstring& GetName() const     { return m_name; }
    void SetEnabled(bool enabled)           { m_enabled = enabled; }
    bool IsEnabled() const                  { return m_enabled; }

    //モデル参照
    Model* GetModel() { return m_model; }

    //変換ヘルパー（Modelの変換を委譲）
    void SetPosition(const DirectX::XMFLOAT3& p);
    void SetRotationEuler(const DirectX::XMFLOAT3& rDegXYZ);
    void SetScale(const DirectX::XMFLOAT3& s);

    //更新：入力などに応じた振る舞い（ここではZ回転の加算を用意）
    void AddRotationZRad(float rad);     //ラジアン加算（SceneのrotateSpeedを渡す用途向け）
    void AddRotationZDeg(float deg);     //度数法加算

    //毎フレームの更新
    void Update(const Input& input);

    //描画
    void Render(ID3D11DeviceContext* ctx, const Camera& cam);

private:
    std::wstring m_name;   //オブジェクト名
    bool m_enabled = true; //有効/無効

    Model* m_model = nullptr;           //参照（所有しない）
    float m_angleDegZ = 0.0f;           //角度の蓄積（Z軸, 度）
};
