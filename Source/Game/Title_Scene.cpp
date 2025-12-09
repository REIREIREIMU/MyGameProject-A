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

    // 色( RGB : カラー / A : 透過度)
    st.clearColor[0] = 0.25f;
    st.clearColor[1] = 0.10f;
    st.clearColor[2] = 0.0f;
    st.clearColor[3] = 1.0f; // 暗め背景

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

