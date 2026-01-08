// MyGameProject-A.cpp : アプリケーションのエントリ ポイントを定義します.
//
#include <windows.h>
#include "Source/DirectX/Direct3D.h" // 描画関連はDirect3Dクラスへ委譲

Direct3D* g_pD3D = nullptr; // グローバルポインタ（WndProcから呼ぶため）

extern Direct3D* g_pD3D;

//==================================================
// ウィンドウプロシージャ（メッセージ処理関数）
// ・最小限（WM_DESTROYでPostQuitMessage）
//==================================================
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_SIZE:
        if (g_pD3D) {
            if (g_pD3D) g_pD3D->Resize(LOWORD(lParam), HIWORD(lParam));
        }
        break;

    // マウスメッセージを Input へ転送
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MOUSEWHEEL:
        if (g_pD3D) g_pD3D->OnMouseMessage(message, wParam, lParam);
        break;

    case WM_DESTROY:
        PostQuitMessage(0); // アプリ終了要求
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

//==================================================
// エントリーポイント（WinMain）
//==================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // 1. ウィンドウクラス設定
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc,
        0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr,
        L"DX11SampleWindow", nullptr
    };
    RegisterClassEx(&wc);

    // 2. ウィンドウ作成
    HWND hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    // 3. Direct3D 初期化
    Direct3D d3d;
    g_pD3D = &d3d; // WndProcから参照
    if (!d3d.Initialize(hWnd, 1080, 720)) return 0;

    // ここでプレイヤー初期位置を設定（Game側APIを利用）
    PlayerSpawnConfig cfg;
    cfg.position = { 2.0f, 0.0f, -1.5f };  // X,Zで前後左右を調整
    cfg.scale = { 1.2f, 1.2f, 1.2f };      // モデルの拡大率
    cfg.yawDeg = 180.0f;                   // 初期向き（度）
    d3d.SceneApp().SetPlayerSpawn(cfg);    // ← GameAppへのアクセサをDirect3Dに追加済みならこう書けます

    // 4. ウィンドウ表示
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 5. メッセージループ
    MSG msg = {};
    while (msg.message != WM_QUIT)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            // 6. 毎フレーム描画（シーンごとの制御）
            d3d.RenderFrame();
        }
    }

    // 7. 後始末
    d3d.Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}
