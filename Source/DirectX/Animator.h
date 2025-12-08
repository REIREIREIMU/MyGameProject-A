#pragma once
#include <DirectXMath.h>
#include <vector>
//==================================================
// Animator
// 役割：アニメーション時間管理とボーン行列配列の生成（最小）
// ・実装簡略化：単一クリップ、ループ再生、線形補間
// ・FBX取り込みの詳細は将来拡張（ここでは行列配列を外部から供給でもOK）
//==================================================
class Animator
{
public:
    Animator() = default;

    void Reset(int boneCount) { m_boneCount = boneCount; m_time = 0.0f; }
    void Tick(float dt) { m_time += dt; } // ループ前提なら time をモジュロ処理

    const DirectX::XMMATRIX* GetBoneMatrices() const { return m_mats.data(); }
    int  GetBoneCount() const { return m_boneCount; }

    // 実装時：クリップ/キーフレームから m_mats を更新
    void SetMatrices(const std::vector<DirectX::XMMATRIX>& mats)
    {
        m_mats = mats; m_boneCount = (int)mats.size();
    }

private:
    float m_time = 0.0f;
    int   m_boneCount = 0;
    std::vector<DirectX::XMMATRIX> m_mats;
};
