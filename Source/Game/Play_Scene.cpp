#include "Source/Game/Play_Scene.h"

void Play_Scene::Update(const Input& input, double dt)
{
    (void)input; // デフォルト：ここでは時間のみ更新（デモ用）
    m_time += dt;
}

GameSceneState Play_Scene::GetState() const
{
    GameSceneState st{};

    // 色( RGB : カラー / A : 透過度)
    st.clearColor[0] = 0.0f;
    st.clearColor[1] = 0.35f;
    st.clearColor[2] = 0.25f;
    st.clearColor[3] = 1.0f; //緑系

    // 回転（XYZ）
    st.rotateEnable[0] = true; // X
    st.rotateEnable[1] = true; // Y
    st.rotateEnable[2] = true; // Z
    st.rotateSpeed3[0] = 0.0f;
    st.rotateSpeed3[1] = 0.0f;
    st.rotateSpeed3[2] = 0.0f;

    // 拡大（XYZ）
    st.scaleEnable[0] = true; // X
    st.scaleEnable[1] = true; // Y
    st.scaleEnable[2] = true; // Z
    st.scaleRate3[0] = 0.0f;
    st.scaleRate3[1] = 0.0f;
    st.scaleRate3[2] = 0.0f;

    // 移動（XYZ）
    st.moveEnable[0] = true; // X
    st.moveEnable[1] = true; // Y
    st.moveEnable[2] = true; // Z
    st.moveSpeed3[0] += 0.0f;
    st.moveSpeed3[1] += 0.0f;
    st.moveSpeed3[2] += 0.0f;

    return st;
}
