// MyGameProject-A.cpp : アプリケーションのエントリ ポイントを定義します。
//

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>                    //HLSLコンパイル用
#pragma comment(lib, "d3d11.lib")           //DirectX11のライブラリをリンク
#pragma comment(lib, "d3dcompiler.lib")     //HLSLコンパイラ用ライブラリ

#include<DirectXMath.h>                     //DirectXMath(数学ライブラリ)を使用できるようにする

#include "Source\\DirectX\\Texture.h"       //テクスチャ読み込みクラス
#include "Source\\DirectX\\Quad.h"          //矩形メッシュ
#include "Source\\DirectX\\TexShader.h"     //テクスチャ用 VS/PS と入力レイアウト
#include "Source\\DirectX\\TransformCB.h"   //行列定数バッファ

#include "Input.h"                          //キーボード入力クラス

using namespace DirectX;

//#define MAX_LOADSTRING 100


//定数バッファに送る行列構造体
/*
struct ConstantBuffer
{
    DirectX::XMFLOAT4X4 worldViewProj;  //転置後の行列を float4x4 で保持
};
*/


//グローバル変数:
HWND g_hWnd = nullptr;                      //ウィンドウハンドル
ID3D11Device* g_Device = nullptr;           //デバイス（GPU操作用）
ID3D11DeviceContext* g_Context = nullptr;   //デバイスコンテキスト（描画命令用）
IDXGISwapChain* g_SwapChain = nullptr;      //スワップチェイン（画面の裏表）
ID3D11RenderTargetView* g_RTV = nullptr;    //描画先（バックバッファ）


// 表示オブジェクト
Texture     g_TextureSRV;  //テクスチャ
Quad        g_Quad;        //矩形メッシュ
TexShader   g_TexShader;   //テクスチャ用シェーダ
TransformCB g_CB;          //行列定数バッファ
Input       g_Input;       //入力クラス

//ID3D11Buffer* g_ConstantBuffer = nullptr;

float g_Angle = 0.0f;           //回転角度

float g_Scale = 1.0f;           //テクスチャ矩形のスケール（W/S や ↑/↓ で変更）
float g_RotateSpeed = 0.01f;    //回転速度（←/→ や A/D で微調整）


//三角形表示用の頂点バッファなど（描画に使うもの）
/*
ID3D11Buffer* g_VertexBuffer = nullptr;         //頂点バッファ（頂点データを保持）
ID3D11InputLayout* g_InputLayout = nullptr;     //入力レイアウト（頂点データの構造をGPUに伝える）
ID3D11VertexShader* g_VertexShader = nullptr;   //頂点シェーダー
ID3D11PixelShader* g_PixelShader = nullptr;     //ピクセルシェーダー
*/


//頂点構造体（色三角形）
/*
struct Vertex
{
    float x, y, z;      //頂点の位置(3D座標)
    float R, G, B, A;   //頂点の色（RGBカラー / A透明度）
};
*/

//ウィンドウプロシージャ（メッセージ処理関数）　ここは元からあった物を参照
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);  //アプリ終了要求
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}


//DirectX 11 の初期化
bool InitD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};                      //スワップチェイン設定構造体を初期化
    sd.BufferCount = 1;                                //バッファ数（通常1）
    sd.BufferDesc.Width = 1080;                        //画面幅
    sd.BufferDesc.Height = 720;                        //画面高さ
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; //色形式（RGBカラー / A透明度）
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;  //出力先
    sd.OutputWindow = hWnd;                            //出力ウィンドウ
    sd.SampleDesc.Count = 1;                           //マルチサンプリング（なし）
    sd.Windowed = TRUE;                                //ウィンドウモード

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG; // デバッグレイヤー（原因特定に役立つ）
#endif

    //デバイス・スワップチェイン作成
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,                     //アダプタ（nullptr＝既定）
        D3D_DRIVER_TYPE_HARDWARE,    //GPUを使う
        nullptr,                     //ソフトウェアレンダラなし
        0,                           //フラグ（デバッグ時は D3D11_CREATE_DEVICE_DEBUG）
        nullptr, 0,                  //機能レベル（自動）
        D3D11_SDK_VERSION,           //SDKバージョン
        &sd, &g_SwapChain,           //スワップチェイン
        &g_Device,                   //デバイス
        nullptr,                     //機能レベル返却（今回は不要）
        &g_Context                   //デバイスコンテキスト
    );

    if (FAILED(hr)) return false;

    //バックバッファを取得して描画先を作成
    ID3D11Texture2D* pBackBuffer = nullptr;
    hr = g_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
    if (FAILED(hr)) return false;

    hr = g_Device->CreateRenderTargetView(pBackBuffer, nullptr, &g_RTV);
    pBackBuffer->Release();   //使用後解放
    if (FAILED(hr)) return false;

    //出力ターゲットを設定
    g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);

    //ビューポート（描画範囲）設定
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = 1080.0f;
    vp.Height = 720.0f;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;

    g_Context->RSSetViewports(1, &vp);

    return true;
}


//シェーダー作成関数（シェーダ・CB・テクスチャ・矩形）
bool InitShaders()
{

    //COM（WIC 等）の初期化（アプリで 1 回呼ぶのが推奨）
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    //テクスチャ用シェーダをロード（BasicShader.hlsl の VSTex / PSTex）
    if (!g_TexShader.Initialize(g_Device, L"Shader\\BasicShader.hlsl")) return false;

    //行列定数バッファ（b0）
    if (!g_CB.Initialize(g_Device)) return false;

    //テクスチャ読み込み（画像パスは任意に変更可）
    if (!g_TextureSRV.Initialize(g_Device, L"Assets\\sample.png")) return false;

    //矩形メッシュ
    if (!g_Quad.Initialize(g_Device)) return false;


    // ★ 入力初期化
    if (!g_Input.Initialize(g_hWnd)) return false;


    return true;

}


//頂点バッファ作成
//bool InitVertexBuffer()
//{
//    //三角形の頂点3つ（位置と色）
//    Vertex vertices[] =
//    {
//      //{ x座標, y座標, z座標, 　  赤,　 緑,　 青, 透明 }
//        {  0.0f,  0.5f,  0.0f,   1.0f, 0.0f, 0.0f, 1.0f }, //上（赤）
//        {  0.5f, -0.5f,  0.0f,   0.0f, 1.0f, 0.0f, 1.0f }, //右下（緑）
//        { -0.5f, -0.5f,  0.0f,   0.0f, 0.0f, 1.0f, 1.0f }, //左下（青）
//    };
//
//    //頂点バッファ作成情報
//    D3D11_BUFFER_DESC bd = {};
//    bd.Usage = D3D11_USAGE_DEFAULT;             //GPUが読み書きできる通常バッファ
//    bd.ByteWidth = sizeof(vertices);            //バッファサイズ
//    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;    //頂点バッファとして使用
//    bd.CPUAccessFlags = 0;                      //CPUからはアクセスしない
//
//    //初期データ
//    D3D11_SUBRESOURCE_DATA initData = {};
//    initData.pSysMem = vertices;
//
//    //バッファ作成
//    HRESULT hr = g_Device->CreateBuffer(&bd, &initData, &g_VertexBuffer);
//    if (FAILED(hr))return false;
//
//    return true;
//}


//描画処理
void RenderFrame()
{
    //背景色（RGBカラー / A透明度）
    float clearColor[4] = { 0.0f, 0.4f, 0.4f, 1.0f }; //淡い緑色
    g_Context->ClearRenderTargetView(g_RTV, clearColor);

    //入力更新（毎フレーム）
    g_Input.Update();

    //終了要求（ESC）
    if (g_Input.QuitRequested())
    {
        PostQuitMessage(0);
        return;
    }

    //入力に応じて回転速度・スケールを調整
    if (g_Input.RotateLeft())  g_RotateSpeed -= 0.0005f; //速度を遅く
    if (g_Input.RotateRight()) g_RotateSpeed += 0.0005f; //速度を速く

    if (g_Input.ScaleUp())     g_Scale += 0.005f;        //少し拡大
    if (g_Input.ScaleDown())   g_Scale = max(0.1f, g_Scale - 0.005f); //下限を 0.1 に

    //回転角度を少しずつ増やす
    g_Angle += g_RotateSpeed;

    //行列を作成（スケール＋回転）
    XMMATRIX world = XMMatrixScaling(g_Scale, g_Scale, 1.0f) 
                      * XMMatrixRotationZ(g_Angle);     //Z軸回転

    XMMATRIX view = XMMatrixIdentity();                 //今回は未使用

    XMMATRIX proj = XMMatrixOrthographicOffCenterLH(
        -1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f);          //正射影

    XMMATRIX wvp = world * view * proj;

    //定数バッファ更新（転置して送る）
    g_CB.Update(g_Context, wvp);

    //パイプライン構築（テクスチャ用の VS/PS とレイアウトをセット）
    g_TexShader.Set(g_Context);
    g_CB.BindVS(g_Context);

    //テクスチャとサンプラをPSにバインド
    ID3D11ShaderResourceView* srv = g_TextureSRV.GetSRV();
    ID3D11SamplerState* smp = g_TextureSRV.GetSampler();
    g_Context->PSSetShaderResources(0, 1, &srv);
    g_Context->PSSetSamplers(0, 1, &smp);

    //矩形メッシュをIAへセットして描画
    g_Quad.Bind(g_Context);
    g_Quad.Draw(g_Context);

    //バッファを表面に表示
    g_SwapChain->Present(1, 0);
}


//終了処理
void Clear()
{
    //表示オブジェクトの解放
    g_TextureSRV.Release();
    g_Quad.Release();
    g_TexShader.Release();
    g_CB.Release();

    //D3D11の後始末
    if (g_RTV)       { g_RTV->Release();       g_RTV = nullptr; }
    if (g_SwapChain) { g_SwapChain->Release(); g_SwapChain = nullptr; }
    if (g_Context)   { g_Context->Release();   g_Context = nullptr; }
    if (g_Device)    { g_Device->Release();    g_Device = nullptr; }

    CoUninitialize(); //WICなどCOMの終了（アプリ全体で1回）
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
    g_hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    // 3. DirectX 初期化
    if (!InitD3D(g_hWnd))return 0;
    if (!InitShaders())return 0;
    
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
            RenderFrame();
        }
    }
 
    // 6. 後始末
    Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}