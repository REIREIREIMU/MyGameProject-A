// MyGameProject-A.cpp : アプリケーションのエントリ ポイントを定義します。
//

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>                //HLSLコンパイル用
#pragma comment(lib, "d3d11.lib")       //DirectX11のライブラリをリンク
#pragma comment(lib, "d3dcompiler.lib") //HLSLコンパイラ用ライブラリ

#include<DirectXMath.h>                 //DirectXMath(数学ライブラリ)を使用できるようにする

using namespace DirectX;

//#define MAX_LOADSTRING 100


//定数バッファに送る行列構造体
struct ConstantBuffer
{
    XMMATRIX worldViewProj;
};


//グローバル変数:
HWND g_hWnd = nullptr;                      //ウィンドウハンドル
ID3D11Device* g_Device = nullptr;           //デバイス（GPU操作用）
ID3D11DeviceContext* g_Context = nullptr;   //デバイスコンテキスト（描画命令用）
IDXGISwapChain* g_SwapChain = nullptr;      //スワップチェイン（画面の裏表）
ID3D11RenderTargetView* g_RTV = nullptr;    //描画先（バックバッファ）

ID3D11Buffer* g_ConstantBuffer = nullptr;
float g_Angle = 0.0f;   //回転角度

//頂点バッファなど（描画に使うもの）
ID3D11Buffer* g_VertexBuffer = nullptr;         //頂点バッファ（頂点データを保持）
ID3D11InputLayout* g_InputLayout = nullptr;     //入力レイアウト（頂点データの構造をGPUに伝える）
ID3D11VertexShader* g_VertexShader = nullptr;   //頂点シェーダー
ID3D11PixelShader* g_PixelShader = nullptr;     //ピクセルシェーダー


//頂点構造体
struct Vertex
{
    float x, y, z;      //頂点の位置(3D座標)
    float R, G, B, A;   //頂点の色（RGBカラー / A透明度）
};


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
    g_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
    g_Device->CreateRenderTargetView(pBackBuffer, nullptr, &g_RTV);

    pBackBuffer->Release();   //使用後解放

    //出力ターゲットを設定
    g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);

    //ビューポート（描画範囲）設定
    D3D11_VIEWPORT vp = {};
    vp.Width = 1080.0f;
    vp.Height = 720.0f;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    g_Context->RSSetViewports(1, &vp);

    return true;
}


//シェーダー作成関数
bool InitShaders()
{
    //BasicShader.hlslを追加するから要らない↓
    /*
    //頂点シェーダー（HLSLコード）
    const char* vsCode =
        "struct VS_IN { float3 pos : POSITION; float4 col : COLOR; };"
        "struct PS_IN { float4 pos : SV_POSITION; float4 col : COLOR; };"
        "PS_IN VSMain(VS_IN input) {"
        "    PS_IN output;"
        "    output.pos = float4(input.pos, 1.0);"
        "    output.col = input.col;"
        "    return output;"
        "}";

    //ピクセルシェーダー（HLSLコード）
    const char* psCode =
        "struct PS_IN { float4 pos : SV_POSITION; float4 col : COLOR; };"
        "float4 PSMain(PS_IN input) : SV_Target {"
        "    return input.col;"
        "}";

    */

    HRESULT hr;

    //コンパイル結果を格納する変数
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    //頂点シェーダーをコンパイル
    hr = D3DCompileFromFile(
        L"Shader\\BasicShader.hlsl",        //読み込む HLSL ファイル名
        nullptr,                            //定義マクロなし
        D3D_COMPILE_STANDARD_FILE_INCLUDE,  //#includeを使えるようにする
        "VSMain",    //エントリーポイント名（関数名）
        "vs_5_0",    //シェーダーモデル（DirectX11なら5_0推奨）
        0, 0,        //フラグなし

        &vsBlob, &errorBlob
    );

    if (FAILED(hr)) {
        if (errorBlob)
        {
            //エラー内容を出力ウィンドウに表示（デバッグ用）
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        MessageBox(nullptr, L"頂点シェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
        return false;
    }

    //ピクセルシェーダーをコンパイル
    hr = D3DCompileFromFile(
        L"Shader\\BasicShader.hlsl",        //同じファイル内
        nullptr,                            //定義マクロなし
        D3D_COMPILE_STANDARD_FILE_INCLUDE,  //#includeを使えるようにする

        "PSMain",    //ピクセルシェーダーのエントリーポイント
        "ps_5_0",    //シェーダーモデル
        0, 0,        //フラグなし

        &psBlob, &errorBlob
    );

    if (FAILED(hr)) {
        if (errorBlob)
        {
            //エラー内容を出力ウィンドウに表示（デバッグ用）
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        MessageBox(nullptr, L"ピクセルシェーダのコンパイルに失敗しました。", L"Shader Error", MB_OK);
        vsBlob->Release();
        return false;
    }

    //シェーダーオブジェクト作成
    g_Device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_VertexShader);
    g_Device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_PixelShader);

    //入力レイアウト（頂点構造体の形式をGPUに教える）
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    g_Device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_InputLayout);

    //定数バッファの作成
    D3D11_BUFFER_DESC cbd{};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(ConstantBuffer);
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = 0;
    g_Device->CreateBuffer(&cbd, nullptr, &g_ConstantBuffer);

    vsBlob->Release();
    psBlob->Release();

    return true;
}


//頂点バッファ作成
bool InitVertexBuffer()
{
    //三角形の頂点3つ（位置と色）
    Vertex vertices[] =
    {
      //{ x座標, y座標, z座標, 　  赤,　 緑,　 青, 透明 }
        {  0.0f,  0.5f,  0.0f,   1.0f, 0.0f, 0.0f, 1.0f }, //上（赤）
        {  0.5f, -0.5f,  0.0f,   0.0f, 1.0f, 0.0f, 1.0f }, //右下（緑）
        { -0.5f, -0.5f,  0.0f,   0.0f, 0.0f, 1.0f, 1.0f }, //左下（青）
    };

    //頂点バッファ作成情報
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;             //GPUが読み書きできる通常バッファ
    bd.ByteWidth = sizeof(vertices);            //バッファサイズ
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;    //頂点バッファとして使用
    bd.CPUAccessFlags = 0;                      //CPUからはアクセスしない

    //初期データ
    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;

    //バッファ作成
    HRESULT hr = g_Device->CreateBuffer(&bd, &initData, &g_VertexBuffer);
    if (FAILED(hr))return false;

    return true;
}


//描画処理
void RenderFrame()
{
    //背景色（RGBカラー / A透明度）
    float clearColor[4] = { 0.0f, 0.4f, 0.4f, 1.0f }; //淡い緑色
    g_Context->ClearRenderTargetView(g_RTV, clearColor);

    //回転角度を少しずつ増やす
    g_Angle += 0.01f;

    //行列を作成
    XMMATRIX world = XMMatrixRotationZ(g_Angle);        //Z軸回転
    XMMATRIX view = XMMatrixIdentity();                 //今回は未使用
    XMMATRIX proj = XMMatrixOrthographicOffCenterLH(
        -1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 1.0f);          //正射影

    ConstantBuffer cb{};
    cb.worldViewProj = XMMatrixTranspose(world * view * proj);  //転置してGPUへ

    g_Context->UpdateSubresource(g_ConstantBuffer, 0, nullptr, &cb, 0, 0);

    //入力レイアウト設定
    g_Context->IASetInputLayout(g_InputLayout);

    //頂点バッファをバインド
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    g_Context->IASetVertexBuffers(0, 1, &g_VertexBuffer, &stride, &offset);

    //プリミティブの種類（三角形リスト）
    g_Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    //シェーダーをセット
    g_Context->VSSetShader(g_VertexShader, nullptr, 0);
    g_Context->VSSetConstantBuffers(0, 1, &g_ConstantBuffer);
    g_Context->PSSetShader(g_PixelShader, nullptr, 0);

    //描画実行（3頂点）
    g_Context->Draw(3, 0);

    //バッファを表面に表示
    g_SwapChain->Present(1, 0);
}


//終了処理
void Clear()
{
    if (g_VertexBuffer) g_VertexBuffer->Release();
    if (g_InputLayout) g_InputLayout->Release();
    if (g_VertexShader) g_VertexShader->Release();
    if (g_PixelShader) g_PixelShader->Release();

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
    g_hWnd = CreateWindow(wc.lpszClassName, L"My Game Title",
        WS_OVERLAPPEDWINDOW, 100, 100, 1080, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    // 3. DirectX 初期化
    if (!InitD3D(g_hWnd))return 0;
    if (!InitShaders())return 0;
    if (!InitVertexBuffer())return 0;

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
