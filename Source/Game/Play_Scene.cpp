#include "Source/Game/Play_Scene.h"

void Play_Scene::Update(const Input& input, double dt)
{
    (void)input; // デフォルト：ここでは時間のみ更新（デモ用）
    m_time += dt;
}

GameSceneState Play_Scene::GetState() const
{
    GameSceneState st{};
    st.clearColor[0] = 0.0f;
    st.clearColor[1] = 0.35f;
    st.clearColor[2] = 0.25f;
    st.clearColor[3] = 1.0f; // 緑系

    st.rotate = true; st.rotateSpeed = 0.02f;
    return st;
}