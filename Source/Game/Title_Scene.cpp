#include "Source/Game/Title_Scene.h"
#include "Source/Game/GameSceneManager.h"
#include <windows.h>

// 入力に応じて遷移（実際の遷移は GameSceneManager 側で行う想定）
// ※ デフォルト実装ではここでは状態のみ返し、
//    遷移フックは外部（GameDirector など）でキーを見て SwitchTo を呼ぶ形にもできます。
void Title_Scene::Update(const Input& input, double /*dt*/)
{
    (void)input; // ここでは状態更新なし（HUD 等で表示のみ）
}

GameSceneState Title_Scene::GetState() const
{
    GameSceneState st{};
    st.clearColor[0] = 0.25f;
    st.clearColor[1] = 0.10f;
    st.clearColor[2] = 0.0f;
    st.clearColor[3] = 1.0f; // 暗め背景

    st.rotate = false; st.rotateSpeed = 0.0f;
    return st;
}
