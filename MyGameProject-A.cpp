//// MyGameProject-A.cpp : アプリケーションのエントリ ポイントを定義します。
////
//
//#include <windows.h>
//#include <d3d11.h>
//#include <d3dcompiler.h>                //HLSLコンパイル用
//#pragma comment(lib, "d3d11.lib")       //DirectX11のライブラリをリンク
//#pragma comment(lib, "d3dcompiler.lib") //HLSLコンパイラ用ライブラリ
//
//#include<DirectXMath.h>                 //DirectXMath(数学ライブラリ)を使用できるようにする
//
//using namespace DirectX;
//
////#define MAX_LOADSTRING 100
//
//
////定数バッファに送る行列構造体
//struct ConstantBuffer
//{
//    XMMATRIX worldViewProj;
//};
//
//
////グローバル変数:
//HWND g_hWnd = nullptr;                      //ウィンドウハンドル
//ID3D11Device* g_Device = nullptr;           //デバイス（GPU操作用）
//ID3D11DeviceContext* g_Context = nullptr;   //デバイスコンテキスト（描画命令用）
//IDXGISwapChain* g_SwapChain = nullptr;      //スワップチェイン（画面の裏表）
//ID3D11RenderTargetView* g_RTV = nullptr;    //描画先（バックバッファ）
//
//ID3D11Buffer* g_ConstantBuffer = nullptr;
//float g_Angle = 0.0f;   //回転角度
//
////頂点バッファなど（描画に使うもの）
//ID3D11Buffer* g_VertexBuffer = nullptr;         //頂点バッファ（頂点データを保持）
//ID3D11InputLayout* g_InputLayout = nullptr;     //入力レイアウト（頂点データの構造をGPUに伝える）
//ID3D11VertexShader* g_VertexShader = nullptr;   //頂点シェーダー
//ID3D11PixelShader* g_PixelShader = nullptr;     //ピクセルシェーダー
//
//
////頂点構造体
//struct Vertex
//{
//    float x, y, z;      //頂点の位置(3D座標)
//    float R, G, B, A;   //頂点の色（RGBカラー / A透明度）
//};
//
//
////ウィンドウプロシージャ（メッセージ処理関数）　ここは元からあった物を参照
//LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
//{
//    switch (message)
//    {
//    case WM_DESTROY:
//        PostQuitMessage(0);  //アプリ終了要求
//        break;
//    }
//    return DefWindowProc(hWnd, message, wParam, lParam);
//}
//
//
////DirectX 11 の初期化
//bool InitD3D(HWND hWnd)
//{
//    DXGI_SWAP_CHAIN_DESC sd = {};                      //スワップチェイン設定構造体を初期化
//    sd.BufferCount = 1;                                //バッファ数（通常1）
//    sd.BufferDesc.Width = 1080;                        //画面幅
//    sd.BufferDesc.Height = 720;                        //画面高さ
//    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; //色形式（RGBカラー / A透明度）
//    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;  //出力先
//    sd.OutputWindow = hWnd;                            //出力ウィンドウ
//    sd.SampleDesc.Count = 1;                           //マルチサンプリング（なし）
//    sd.Windowed = TRUE;                                //ウィンドウモード
//
//    //デバイス・スワップチェイン作成
//    HRESULT hr = D3D11CreateDeviceAndSwapChain(
//        nullptr,                     //アダプタ（nullptr＝既定）
//        D3D_DRIVER_TYPE_HARDWARE,    //GPUを使う
//        nullptr,                     //ソフトウェアレンダラなし
//        0,                           //フラグ（デバッグ時は D3D11_CREATE_DEVICE_DEBUG）
//        nullptr, 0,                  //機能レベル（自動）
//        D3D11_SDK_VERSION,           //SDKバージョン
//        &sd, &g_SwapChain,           //スワップチェイン
//        &g_Device,                   //デバイス
//        nullptr,                     //機能レベル返却（今回は不要）
//        &g_Context                   //デバイスコンテキスト
//    );
//
//    if (FAILED(hr)) return false;
//
//    //バックバッファを取得して描画先を作成
//    ID3D11Texture2D* pBackBuffer = nullptr;
//    g_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
//    g_Device->CreateRenderTargetView(pBackBuffer, nullptr, &g_RTV);
//
//    pBackBuffer->Release();   //使用後解放
//
//    //出力ターゲットを設定
//    g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);
//
//    //ビューポート（描画範囲）設定
//    D3D11_VIEWPORT vp = {};
//    vp.Width = 1080.0f;
//    vp.Height = 720.0f;
//    vp.MinDepth = 0.0f;
//    vp.MaxDepth = 1.0f;
//    g_Context->RSSetViewports(1, &vp);
//
//    return true;
//}
//
//
////シェーダー作成関数
//bool InitShaders()
//{
//    //BasicShader.hlslを追加するから要らない↓
//    /*
//    //頂点シェーダー（HLSLコード）
//    const char* vsCode =
//        "struct VS_IN { float3 pos : POSITION; float4 col : COLOR; };"
//        "struct PS_IN { float4 pos : SV_POSITION; float4 col : COLOR; };"
//        "PS_IN VSMain(VS_IN input) {"
//        "    PS_IN output;"
//        "    output.pos = float4(input.pos, 1.0);"
//        "    output.col = input.col;"
//        "    return output;"
//        "}";
//
//    //ピクセルシェーダー（HLSLコード）
//    const char* psCode =
//        "struct PS_IN { float4 pos : SV_POSITION; float4 col : COLOR; };"
//        "float4 PSMain(PS_IN input) : SV_Target {"
//        "    return input.col;"
//        "}";
//
//    */
//
//    HRESULT hr;
//
//    //コンパイル結果を格納する変数
//    ID3DBlob* vsBlob = nullptr;
//    ID3DBlob* psBlob = nullptr;
//    ID3DBlob* errorBlob = nullptr;
//
//    //頂点シェーダーをコンパイル
//    hr = D3DCompileFromFile(
//        L"Shader\\BasicShader.hlsl",        //読み込む HLSL ファイル名
//        nullptr,                            //定義マクロなし
//        D3D_COMPILE_STANDARD_FILE_INCLUDE,  //#includeを使えるようにする
//        "VSMain",    //エントリーポイント名（関数名）
//        "vs_5_0",    //シェーダーモデル（DirectX11なら5_0推奨）
//        0, 0,        //フラグなし
//
//        &vsBlob, &errorBlob
//    );
//
//    if (FAILED(hr)) {
//        if (errorBlob)
//        {
//            //エラー内容を出力ウィンドウに表示（デバッグ用）
//            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
//            errorBlob->Release();
//        }
//        MessageBox(nullptr, L"頂点シェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
//        return false;
//    }
//
//    //ピクセルシェーダーをコンパイル
//    hr = D3DCompileFromFile(
//        L"Shader\\BasicShader.hlsl",        //同じファイル内
//        nullptr,                            //定義マクロなし
//        D3D_COMPILE_STANDARD_FILE_INCLUDE,  //#includeを使えるようにする
//
//        "PSMain",    //ピクセルシェーダーのエントリーポイント
//        "ps_5_0",    //シェーダーモデル
//        0, 0,        //フラグなし
//
//        &psBlob, &errorBlob
//    );
//
//    if (FAILED(hr)) {
//        if (errorBlob)
//        {
//            //エラー内容を出力ウィンドウに表示（デバッグ用）
//            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
//            errorBlob->Release();
//        }
//        MessageBox(nullptr, L"ピクセルシェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
//        vsBlob->Release();
//        return false;
//    }
//
//    //シェーダーオブジェクト作成
//    g_Device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_VertexShader);
//    g_Device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_PixelShader);
//
//    //入力レイアウト（頂点構造体の形式をGPUに教える）
//    D3D11_INPUT_ELEMENT_DESC layout[] = {
//        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
//        { "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
//    };
//    g_Device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_InputLayout);
//
//    //定数バッファの作成
//    D3D11_BUFFER_DESC cbd{};
//    cbd.Usage = D3D11_USAGE_DEFAULT;
//    cbd.ByteWidth = sizeof(ConstantBuffer);
//    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
//    cbd.CPUAccessFlags = 0;
//    g_Device->CreateBuffer(&cbd, nullptr, &g_ConstantBuffer);
//
//    vsBlob->Release();
//    psBlob->Release();
//
//    return true;
//}
//
//
////頂点バッファ作成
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
//
//
////描画処理
//void RenderFrame()
//{
//    //背景色（RGBカラー / A透明度）
//    float clearColor[4] = { 0.0f, 0.4f, 0.4f, 1.0f }; //淡い緑色
//    g_Context->ClearRenderTargetView(g_RTV, clearColor);
//
//    //回転角度を少しずつ増やす
//    g_Angle += 0.01f;
//
//    //行列を作成
//    XMMATRIX world = XMMatrixRotationZ(g_Angle);        //Z軸回転
//    XMMATRIX view = XMMatrixIdentity();                 //今回は未使用
//    XMMATRIX proj = XMMatrixOrthographicOffCenterLH(
//        -1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f);          //正射影
//
//    ConstantBuffer cb{};
//    cb.worldViewProj = XMMatrixTranspose(world * view * proj);  //転置してGPUへ
//
//    g_Context->UpdateSubresource(g_ConstantBuffer, 0, nullptr, &cb, 0, 0);
//
//    //入力レイアウト設定
//    g_Context->IASetInputLayout(g_InputLayout);
//
//    //頂点バッファをバインド
//    UINT stride = sizeof(Vertex);
//    UINT offset = 0;
//    g_Context->IASetVertexBuffers(0, 1, &g_VertexBuffer, &stride, &offset);
//
//    //プリミティブの種類（三角形リスト）
//    g_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
//
//    //シェーダーをセット
//    g_Context->VSSetShader(g_VertexShader, nullptr, 0);
//    g_Context->VSSetConstantBuffers(0, 1, &g_ConstantBuffer);
//    g_Context->PSSetShader(g_PixelShader, nullptr, 0);
//
//    //描画実行（3頂点）
//    g_Context->Draw(3, 0);
//
//    //バッファを表面に表示
//    g_SwapChain->Present(1, 0);
//}
//
//
////終了処理
//void Clear()
//{
//    if (g_VertexBuffer) g_VertexBuffer->Release();
//    if (g_InputLayout) g_InputLayout->Release();
//    if (g_VertexShader) g_VertexShader->Release();
//    if (g_PixelShader) g_PixelShader->Release();
//
//    if (g_RTV) g_RTV->Release();
//    if (g_SwapChain) g_SwapChain->Release();
//    if (g_Context) g_Context->Release();
//    if (g_Device) g_Device->Release();
//}
//
//
////エントリーポイント（WinMain）
//int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
//{
//    // 1. ウィンドウクラス設定
//    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc,
//        0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr,
//        L"DX11SampleWindow", nullptr
//    };
//
//    RegisterClassEx(&wc);
//
//    // 2. ウィンドウ作成
//    g_hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
//        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
//        nullptr, nullptr, wc.hInstance, nullptr);
//
//    // 3. DirectX 初期化
//    if (!InitD3D(g_hWnd))return 0;
//    if (!InitShaders())return 0;
//    if (!InitVertexBuffer())return 0;
//
//    ShowWindow(g_hWnd, nCmdShow);
//    UpdateWindow(g_hWnd);
//
//    // 4. メッセージループ
//    MSG msg = {};
//    while (msg.message != WM_QUIT)
//    {
//        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
//        {
//            TranslateMessage(&msg);
//            DispatchMessage(&msg);
//        }
//        else
//        {
//            // 5. 毎フレーム描画
//            RenderFrame();
//        }
//    }
//
//    // 6. 後始末
//    Clear();
//    UnregisterClass(wc.lpszClassName, wc.hInstance);
//    return (int)msg.wParam;
//}


//==================================================
// MyGameProject-A.cpp : アプリケーションのエントリポイント
// - DirectX 11 初期化
// - 色付き三角形（既存の VSMain/PSMain）
// - テクスチャ矩形（TextureRenderer クラス経由：VSTex/PSTex）
//==================================================

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include "TextureRenderer.h"   // ← 追加（テクスチャ描画クラス）

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

//-----------------------------
// 定数バッファ（色三角形用）
//-----------------------------
struct ConstantBuffer
{
    DirectX::XMFLOAT4X4 worldViewProj; // 転置後の行列を float4x4 で保持
};

//-----------------------------
// グローバル
//-----------------------------
HWND g_hWnd = nullptr;
ID3D11Device* g_Device = nullptr;
ID3D11DeviceContext* g_Context = nullptr;
IDXGISwapChain* g_SwapChain = nullptr;
ID3D11RenderTargetView* g_RTV = nullptr;
ID3D11Buffer* g_ConstantBuffer = nullptr;

float g_Angle = 0.0f; // 回転角度

// 三角形表示用
ID3D11Buffer* g_VertexBuffer = nullptr;
ID3D11InputLayout* g_InputLayout = nullptr;
ID3D11VertexShader* g_VertexShader = nullptr; // VSMain
ID3D11PixelShader* g_PixelShader = nullptr; // PSMain

// テクスチャ矩形
TextureRenderer      g_Texture;        // VSTex / PSTex を用いる

//-----------------------------
// 頂点構造体（色三角形）
//-----------------------------
struct Vertex
{
    float x, y, z;          // 位置
    float R, G, B, A;       // 色（RGBA）
};

//-----------------------------
// WndProc（最小限）
//-----------------------------
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

//-----------------------------
// D3D11 初期化
//-----------------------------
bool InitD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 1080;
    sd.BufferDesc.Height = 720;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG; // デバッグレイヤー（原因特定に役立つ）
#endif

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &g_SwapChain,
        &g_Device, nullptr, &g_Context);
    if (FAILED(hr)) return false;

    // バックバッファから RTV 作成
    ID3D11Texture2D* backBuffer = nullptr;
    hr = g_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
    if (FAILED(hr)) return false;

    hr = g_Device->CreateRenderTargetView(backBuffer, nullptr, &g_RTV);
    backBuffer->Release();
    if (FAILED(hr)) return false;

    g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);

    // ビューポート設定
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = 0.0f; vp.TopLeftY = 0.0f;
    vp.Width = 1080.0f; vp.Height = 720.0f;
    vp.MinDepth = 0.0f; vp.MaxDepth = 1.0f;
    g_Context->RSSetViewports(1, &vp);

    return true;
}

//-----------------------------
// シェーダー作成（色三角形用：BasicShader.hlsl の VSMain/PSMain）
//-----------------------------
bool InitShaders()
{
    HRESULT hr;

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    // 頂点シェーダー（VSMain）
    hr = D3DCompileFromFile(
        L"Shader\\BasicShader.hlsl",
        nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "VSMain", "vs_5_0", 0, 0,
        vsBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        MessageBox(nullptr, L"頂点シェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
        return false;
    }
    hr = g_Device->CreateVertexShader(
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_VertexShader);
    if (FAILED(hr)) return false;

    // ピクセルシェーダー（PSMain）
    errorBlob.Reset();
    hr = D3DCompileFromFile(
        L"Shader\\BasicShader.hlsl",
        nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "PSMain", "ps_5_0", 0, 0,
        psBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        MessageBox(nullptr, L"ピクセルシェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
        return false;
    }
    hr = g_Device->CreatePixelShader(
        psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_PixelShader);
    if (FAILED(hr)) return false;

    // 入力レイアウト（POSITION + COLOR RGBA）
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,     0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT,  0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = g_Device->CreateInputLayout(layout, (UINT)(sizeof(layout) / sizeof(layout[0])),
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
        &g_InputLayout);
    if (FAILED(hr)) return false;

    // 定数バッファ作成（行列用）
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(ConstantBuffer);               // 64 バイト
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;
    hr = g_Device->CreateBuffer(&cbd, nullptr, &g_ConstantBuffer);
    if (FAILED(hr)) return false;

    return true;
}

//-----------------------------
// 三角形の頂点バッファ（色）
//-----------------------------
bool InitVertexBuffer()
{
    Vertex vertices[] = {
        {  0.0f,  0.5f, 0.0f,  1.0f, 0.0f, 0.0f, 1.0f }, // 上：赤
        {  0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f, 1.0f }, // 右下：緑
        { -0.5f, -0.5f, 0.0f,  0.0f, 0.0f, 1.0f, 1.0f }, // 左下：青
    };

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(vertices);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;

    HRESULT hr = g_Device->CreateBuffer(&bd, &initData, &g_VertexBuffer);
    if (FAILED(hr)) return false;
    return true;
}

//-----------------------------
// 毎フレーム描画
//-----------------------------
void RenderFrame()
{
    // 背景色（やや暗い青緑）
    float clearColor[4] = { 0.0f, 0.25f, 0.35f, 1.0f };
    g_Context->ClearRenderTargetView(g_RTV, clearColor);

    // 角度更新
    g_Angle += 0.01f;

    // 行列計算（正射影）
    XMMATRIX worldTri = XMMatrixRotationZ(g_Angle);
    XMMATRIX view = XMMatrixIdentity();
    XMMATRIX proj = XMMatrixOrthographicOffCenterLH(-1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
    XMMATRIX wvpTri = worldTri * view * proj;

    // --- 色三角形の定数バッファ更新（転置して送る）
    ConstantBuffer cbTri;
    XMStoreFloat4x4(&cbTri.worldViewProj, XMMatrixTranspose(wvpTri));
    g_Context->UpdateSubresource(g_ConstantBuffer, 0, nullptr, &cbTri, 0, 0);

    // --- テクスチャ矩形の WVP（ここでは三角形と同じ回転を使う例）
    XMMATRIX worldTex = XMMatrixRotationZ(-g_Angle); // 逆回転にして重なり具合を見やすく
    XMMATRIX wvpTex = worldTex * view * proj;

    // === テクスチャ矩形の描画（VSTex/PSTex） ===
    g_Texture.Draw(wvpTex);

    // === 続けて三角形の描画（VSMain/PSMain） ===
    g_Context->IASetInputLayout(g_InputLayout);
    UINT stride = sizeof(Vertex), offset = 0;
    g_Context->IASetVertexBuffers(0, 1, &g_VertexBuffer, &stride, &offset);
    g_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    g_Context->VSSetShader(g_VertexShader, nullptr, 0);
    g_Context->VSSetConstantBuffers(0, 1, &g_ConstantBuffer);

    g_Context->PSSetShader(g_PixelShader, nullptr, 0);

    g_Context->Draw(3, 0);

    // 表示
    g_SwapChain->Present(1, 0);
}

//-----------------------------
// 後始末
//-----------------------------
void Clear()
{
    g_Texture.Release(); // テクスチャ用クラスの解放

    if (g_VertexBuffer) { g_VertexBuffer->Release();   g_VertexBuffer = nullptr; }
    if (g_InputLayout) { g_InputLayout->Release();    g_InputLayout = nullptr; }
    if (g_VertexShader) { g_VertexShader->Release();   g_VertexShader = nullptr; }
    if (g_PixelShader) { g_PixelShader->Release();    g_PixelShader = nullptr; }
    if (g_ConstantBuffer) { g_ConstantBuffer->Release(); g_ConstantBuffer = nullptr; }

    if (g_RTV) { g_RTV->Release();            g_RTV = nullptr; }
    if (g_SwapChain) { g_SwapChain->Release();      g_SwapChain = nullptr; }
    if (g_Context) { g_Context->Release();        g_Context = nullptr; }
    if (g_Device) { g_Device->Release();         g_Device = nullptr; }

    CoUninitialize(); // WIC など COM の終了（アプリ全体で 1 回）
}

//-----------------------------
// WinMain
//-----------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // ウィンドウクラス登録
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc,
                      0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr,
                      L"DX11SampleWindow", nullptr };
    RegisterClassEx(&wc);

    // ウィンドウ作成
    g_hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    // DirectX 初期化
    if (!InitD3D(g_hWnd))         return 0;
    if (!InitShaders())           return 0;
    if (!InitVertexBuffer())      return 0;

    // COM（WIC 等）の初期化（既に TextureRenderer 内でも呼びますが、ここで 1 回呼ぶのが推奨）
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    // テクスチャ描画クラス初期化（画像パスは任意の PNG/JPEG へ変更可能）
    if (!g_Texture.Initialize(g_Device, g_Context, L"Assets\\sample.png", L"Shader\\BasicShader.hlsl"))
        return 0;

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // メッセージループ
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
            RenderFrame(); // 毎フレーム描画
        }
    }

    // 後始末
    Clear();
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return (int)msg.wParam;
}
