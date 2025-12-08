#include "Source/Game/Clear_Scene.h"

void Clear_Scene::Update(const Input& input, double /*dt*/)
{
    (void)input;
}

GameSceneState Clear_Scene::GetState() const
{
    GameSceneState st{};
    st.clearColor[0] = 0.35f;
    st.clearColor[1] = 0.25f;
    st.clearColor[2] = 0.10f;
    st.clearColor[3] = 1.0f; // ígêF

    st.rotate = false; st.rotateSpeed = 0.0f;
    return st;
}
