#include "Source/Game/Select_Scene.h"
#include <windows.h>

void Select_Scene::Update(const Input& input, double /*dt*/)
{
    (void)input; // デフォルト：ここでは状態のみ、遷移は外部で処理
}

GameSceneState Select_Scene::GetState() const
{
    GameSceneState st{};
    st.clearColor[0] = 0.15f; 
    st.clearColor[1] = 0.25f;
    st.clearColor[2] = 0.35f;
    st.clearColor[3] = 1.0f; // 青寄り

    st.rotate = true; st.rotateSpeed = 0.005f;
    return st;
}
