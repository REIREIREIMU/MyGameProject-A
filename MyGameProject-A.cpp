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

#include "Source\\DirectX\\Input.h"         //キーボード入力クラス
#include "Source\\DirectX\\Camera.h"        //カメラクラス
#include "Source\\DirectX\\SceneManager.h"  //シーン管理

#include "Source\\DirectX\\FBX.h"           //FBXクラス
#include "Source\\DirectX\\Model.h"         //Modelクラス

using namespace DirectX;


//グローバル変数:
HWND g_hWnd = nullptr;                      //ウィンドウハンドル
ID3D11Device* g_Device = nullptr;           //デバイス（GPU操作用）
ID3D11DeviceContext* g_Context = nullptr;   //デバイスコンテキスト（描画命令用）
IDXGISwapChain* g_SwapChain = nullptr;      //スワップチェイン（画面の裏表）
ID3D11RenderTargetView* g_RTV = nullptr;    //描画先（バックバッファ）


// 表示オブジェクト
Texture      g_Textures;    //テクスチャ
Quad         g_Quad;        //矩形メッシュ
TexShader    g_TexShader;   //テクスチャ用シェーダ
TransformCB  g_CB;          //行列定数バッファ
Input        g_Input;       //入力クラス
Camera       g_Camera;      //カメラ（視点移動/回転）
SceneManager g_Scene;       //シーン管理
FBX          g_Model;       //メッシュ保持
Model        g_ModelQuad;   //Modelラッパー（Quad用）
Model        g_ModelFBX;    //Modelラッパー（FBX用）

float g_Angle = 0.0f;           //回転角度

//テクスチャ選択
int g_TexIdxTitle = 0;  //Title 用
int g_TexIdxGame = 1;   //Game  用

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
    flags |= D3D11_CREATE_DEVICE_DEBUG; //デバッグレイヤー（原因特定に役立つ）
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

    //===　エンジン系の初期化はすべてここへ　===
    {
        //テクスチャ用シェーダをロード（BasicShader.hlsl の VSTex / PSTex）
        if (!g_TexShader.Initialize(g_Device, L"Shader\\BasicShader.hlsl")) return false;

        //行列定数バッファ（b0）
        if (!g_CB.Initialize(g_Device)) return false;

        //テクスチャ読み込み（画像パスは任意に変更可）
        {
            g_Textures.Release(); //念のため初期化

            //Title 用（1枚目）
            if (!g_Textures.Initialize(g_Device, L"Assets\\Dirt.png")) return false;
            g_TexIdxTitle = 0;

            //Game 用（2枚目）
            if (!g_Textures.AddFromFile(g_Device, L"Assets\\Stone_2.png")) return false;
            g_TexIdxGame = 1;

            //追加のサンプル画像（数字キーで切替）
            //if (!g_Textures.AddFromFile(g_Device, L"Assets\\Stone_1.png")) return false; // index 2
            //if (!g_Textures.AddFromFile(g_Device, L"Assets\\Water.png")) return false; // index 3
            //if (!g_Textures.AddFromFile(g_Device, L"Assets\\Grass.png")) return false; // index 4

            //既定は Title 用にしておく
            g_Textures.SetActive(g_TexIdxTitle);

        }

        //入力初期化
        if (!g_Input.Initialize(g_hWnd)) return false;

        //カメラ初期化(アスペクト比 = 1080/720)
        if (!g_Camera.Initialize(1080.0f / 720.0f)) return false;

        //シーンマネージャ初期化
        if (!g_Scene.Initialize()) return false;

        //Quadモデル
        if (!g_ModelQuad.Initialize(g_Device, &g_TexShader, &g_CB)) return false;
        if (!g_ModelQuad.CreateQuad(g_Device)) return false;
        
        //Titleシーンで使っているテクスチャをQuadモデルに関連付け
        g_ModelQuad.SetTexture(&g_Textures, g_TexIdxTitle);

        //Quad を画面中央に、少し拡大
        g_ModelQuad.SetPosition({ 0.0f, 0.0f, 0.0f });
        g_ModelQuad.SetScale({ 1.2f, 1.2f, 1.2f });

        //FBXモデル
        if (!g_ModelFBX.Initialize(g_Device, &g_TexShader, &g_CB)) return false;
        if (!g_ModelFBX.LoadFBX(g_Device, L"Assets\\model.fbx")) return false;
        
        //FBXをGame 用のテクスチャで表示
        g_ModelFBX.SetTexture(&g_Textures, g_TexIdxGame);

        //FBXを少し手前に配置
        g_ModelFBX.SetPosition({ 0.0f, 0.0f, 0.5f });

    }
    
    return true;
}


//描画処理（シーンに応じて背景色／回転を制御）
void RenderFrame()
{
    //入力更新（毎フレーム）
    g_Input.Update();

    //終了要求（ESC）
    if (g_Input.QuitRequested())
    {
        PostQuitMessage(0);
        return;
    }

    //シーン遷移
    g_Scene.Update(g_Input);

    //シーン既定で切替
    if (g_Scene.GetCurrent() == SceneID::Title)
        g_Textures.SetActive(g_TexIdxTitle);
    else
        g_Textures.SetActive(g_TexIdxGame);

    //数字キーで任意切替（範囲チェックは SetActive 内部で実施）
    //if (g_Input.IsKeyUp('1')) g_Textures.SetActive(0);
    //if (g_Input.IsKeyUp('2')) g_Textures.SetActive(1);
    //if (g_Input.IsKeyUp('3')) g_Textures.SetActive(2);
    //if (g_Input.IsKeyUp('4')) g_Textures.SetActive(3);
    //if (g_Input.IsKeyUp('5')) g_Textures.SetActive(4);

    //現在シーンの描画パラメータを取得
    const SceneState& st = g_Scene.GetState();

    //背景クリア
    g_Context->ClearRenderTargetView(g_RTV, st.clearColor);

    //カメラ更新（入力に応じて位置/向きを更新）
    g_Camera.Update(g_Input);

    //回転（シーンが回転指定なら進める）
    if (st.rotate) {
        g_Angle += st.rotateSpeed;
    }

    //シーンに応じてModelにテクスチャを関連付け
    if (g_Scene.GetCurrent() == SceneID::Title) {
        g_ModelQuad.SetTexture(&g_Textures, g_TexIdxTitle);
    }
    else {
        g_ModelFBX.SetTexture(&g_Textures, g_TexIdxGame);
    }

    //回転をModel側のワールドに反映
    if (st.rotate) {
        //Z軸回転を反映
        g_ModelQuad.SetRotationEuler({ 0.0f, 0.0f, XMConvertToDegrees(g_Angle) });
        g_ModelFBX.SetRotationEuler({ 0.0f, 0.0f, XMConvertToDegrees(g_Angle) });
    }

    //パイプラインは Model::Render 内で TexShader/CB を使う前提
    //g_ModelQuad.Render(g_Context, g_Camera);
    g_ModelFBX.Render(g_Context, g_Camera);

    //バッファを表面に表示
    g_SwapChain->Present(1, 0);
}


//終了処理
void Clear()
{
    //表示オブジェクトの解放
    g_ModelQuad.Release();
    g_ModelFBX.Release();
    g_Textures.Release();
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
            // 5. 毎フレーム描画（シーンごとに制御）
            RenderFrame();
        }
    }
 
    // 6. 後始末
    Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}