// MyGameProject-A.cpp : アプリケーションのエントリ ポイントを定義します。
//

#include <windows.h>
#include <d3d11.h>
#pragma comment(lib, "d3d11.lib") //DirectX11のライブラリをリンク

//#define MAX_LOADSTRING 100
// 
//グローバル変数:
HWND g_hWnd = nullptr;                      //ウィンドウハンドル
ID3D11Device* g_Device = nullptr;           //デバイス（GPU操作用）
ID3D11DeviceContext* g_Context = nullptr;   //デバイスコンテキスト（描画命令用）
IDXGISwapChain* g_SwapChain = nullptr;      //スワップチェイン（画面の裏表）
ID3D11RenderTargetView* g_RTV = nullptr;    //描画先（バックバッファ）


//ウィンドウプロシージャ（メッセージ処理関数）　ここは元からあった物を参照
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);

}


//DirectX 11 の初期化
bool InitD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;                                //バッファ数（通常1）
    sd.BufferDesc.Width = 800;                         //画面幅
    sd.BufferDesc.Height = 600;                        //画面高さ
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; //色形式（RGBカラー / A透明度）
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;  //出力先
    sd.OutputWindow = hWnd;                            //出力ウィンドウ
    sd.SampleDesc.Count = 1;                           //マルチサンプリング（なし）
    sd.Windowed = TRUE;                                //ウィンドウモード

    //デバイス・スワップチェイン作成
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,                                        //アダプタ（nullptr＝既定）
        D3D_DRIVER_TYPE_HARDWARE,                       //GPUを使う
        nullptr,                                        //ソフトウェアレンダラなし
        0,                                              //フラグ（デバッグ時は D3D11_CREATE_DEVICE_DEBUG）
        nullptr, 0,                                     //機能レベル（自動）
        D3D11_SDK_VERSION,
        &sd, &g_SwapChain, &g_Device, nullptr, &g_Context);

    if (FAILED(hr)) return false;

    //バックバッファを取得して描画先を作成
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
    g_Device->CreateRenderTargetView(pBackBuffer, nullptr, &g_RTV);
    pBackBuffer->Release();

    //出力ターゲットを設定
    g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);

    //ビューポート（描画範囲）設定
    D3D11_VIEWPORT vp = {};
    vp.Width = 800.0f;
    vp.Height = 600.0f;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    g_Context->RSSetViewports(1, &vp);

    return true;
}


//描画処理
void Draw()
{
    //背景色（RGBカラー / A透明度）
    float clearColor[4] = { 0.0f, 0.2f, 0.4f, 1.0f }; //青色
    g_Context->ClearRenderTargetView(g_RTV, clearColor);

    //バッファを表面に表示
    g_SwapChain->Present(1, 0);
}


//終了処理
void Clear()
{
    if (g_RTV) g_RTV->Release();
    if (g_SwapChain) g_SwapChain->Release();
    if (g_Context) g_Context->Release();
    if (g_Device) g_Device->Release();
}


//エントリーポイント（WinMain）
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // 1. ウィンドウクラス設定
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc,
        0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr,
        L"DX11SampleWindow", nullptr
    };

    RegisterClassEx(&wc);

    // 2. ウィンドウ作成
    g_hWnd = CreateWindow(wc.lpszClassName, L"DirectX11 Sample",
        WS_OVERLAPPEDWINDOW, 100, 100, 800, 600,
        nullptr, nullptr, wc.hInstance, nullptr);

    // 3. DirectX 初期化
    if (!InitD3D(g_hWnd))
        return 0;

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // 4. メッセージループ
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
            // 5. 毎フレーム描画
            Draw();
        }
    }

    // 6. 後始末
    Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}
