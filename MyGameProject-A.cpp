// MyGameProject-A.cpp : アプリケーションのエントリポイントを定義します.
//
// 変更点（既報）:
// - g_pD3D の二重宣言を解消（extern を削除し、定義のみ残す）
//
#include <windows.h>
#include "Source/DirectX/Direct3D.h"

// グローバルポインタ（WndProc から参照するため）
// ※ 以前はここに "extern Direct3D* g_pD3D;" があり二重定義になっていたため削除。
Direct3D* g_pD3D = nullptr;

//==================================================
// ウィンドウプロシージャ（メッセージ処理関数）
// ・WM_SIZE: スワップチェーンのリサイズ
// ・マウス系: Input へ転送
// ・WM_DESTROY: PostQuitMessage
//==================================================
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_SIZE:
        if (g_pD3D) { g_pD3D->Resize(LOWORD(lParam), HIWORD(lParam)); }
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
    // 1) ウィンドウクラス登録
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc,
        0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr,
        L"DX11SampleWindow", nullptr
    };
    RegisterClassEx(&wc);

    // 2) ウィンドウ作成
    HWND hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    // 3) Direct3D 初期化
    Direct3D d3d;
    g_pD3D = &d3d; // WndProc から参照
    if (!d3d.Initialize(hWnd, 1080, 720)) return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 4) メッセージループ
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
            // 5) 1フレーム描画
            d3d.RenderFrame();
        }
    }

    // 6) 後始末
    d3d.Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}
