#include "Source/Game/GameOver_Scene.h"

void GameOver_Scene::Update(const Input& input, double /*dt*/)
{
    (void)input;
}

GameSceneState GameOver_Scene::GetState() const
{
    GameSceneState st{};
    st.clearColor[0] = 0.30f;
    st.clearColor[1] = 0.05f;
    st.clearColor[2] = 0.05f;
    st.clearColor[3] = 1.0f; // ê‘ån

    st.rotate = false; st.rotateSpeed = 0.0f;
    return st;
}