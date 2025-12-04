#include "Direct3D.h"
#include <d3dcompiler.h> // HLSLコンパイル（TexShaderでも使用）
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

bool Direct3D::Initialize(HWND hWnd, int width, int height)
{
    m_hWnd = hWnd;
    m_width = width;
    m_height = height;

    // COM（WICなど）初期化：アプリで1回呼ぶのが推奨
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    // D3D11：デバイス・スワップチェイン生成
    if (!CreateDeviceAndSwapChain()) return false;

    // BackBuffer→RTV作成、OMSetRenderTargets設定
    if (!CreateRenderTarget()) return false;

    if (!CreateDepthStencil())       return false;

    // ビューポート設定（画面全体）
    SetViewport();

    // エンジン要素の初期化：シェーダ/定数バッファ/テクスチャ群/入力/カメラ/シーン/モデル
    if (!InitEngineObjects()) return false;

    return true;
}

void Direct3D::RenderFrame()
{
    // 1) 入力更新（毎フレーム）
    m_timer.Tick();                   // 毎フレームの経過時間を更新
    const double dt = m_timer.DeltaSeconds(); // 秒単位の deltaTime

    m_input.Update();

    // 2) 終了要求（ESC）
    if (m_input.QuitRequested()) {
        PostQuitMessage(0);
        return;
    }

    // 3) シーン更新（Enter→Game、Backspace/B→Title）
    m_scene.Update(m_input);

    // 4) 背景クリア（SceneState）
    const SceneState& st = m_scene.GetState();
    m_context->ClearRenderTargetView(m_rtv, st.clearColor);

    // DSV クリア
    m_context->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0); 

    // 5) カメラ更新
    m_camera.Update(m_input, static_cast<float>(dt));

    // 6) シーン既定でテクスチャ切替（Title/Game）
    if (m_scene.GetCurrent() == SceneID::Title) {
        m_textures.SetActive(m_texIdxTitle);
    }
    else {
        m_textures.SetActive(m_texIdxGame);
    }

    // 7) 数字キーで任意切替（範囲チェックは Texture 内部）
    if (m_input.IsKeyUp('1')) m_textures.SetActive(0);
    if (m_input.IsKeyUp('2')) m_textures.SetActive(1);
    if (m_input.IsKeyUp('3')) m_textures.SetActive(2);
    if (m_input.IsKeyUp('4')) m_textures.SetActive(3);
    if (m_input.IsKeyUp('5')) m_textures.SetActive(4);

    // 8) 回転が有効なら各 GameObject に Z回転を加算
    if (st.rotate) {
        // 既存の rotateSpeed が「毎フレームの増分」なら角速度に読み替えるか、単純に dt を掛ける
        // ここでは「毎フレームの増分」を秒ベースに拡張：radPerFrame → radPerSecond にするなら調整
        m_angle += static_cast<float>(st.rotateSpeed * dt); // 角速度（rad/s）想定
        for (auto& obj : m_objects) {
            obj.AddRotationZRad(static_cast<float>(st.rotateSpeed * dt));
        }
    }
 
    // 9) 描画（GameObject 経由）
    for (auto& obj : m_objects) {
        obj.Update(m_input , dt); // 必要に応じて dt を渡すように拡張
        obj.Render(m_context, m_camera);
    }

    // 10) 表示（Present）
    m_swapChain->Present(1, 0);
}

void Direct3D::Clear()
{
    // Model 後始末
    m_modelQuad.Release();
    m_modelFBX.Release();
    m_objects.clear();

    // 共有リソース後始末
    m_textures.Release();
    m_texShader.Release();
    m_cb.Release();

    // D3D11後始末
    if (m_rtv) { m_rtv->Release();      m_rtv = nullptr; }
    if (m_swapChain) { m_swapChain->Release();m_swapChain = nullptr; }
    if (m_context) { m_context->Release();  m_context = nullptr; }
    if (m_device) { m_device->Release();   m_device = nullptr; }

    // 深度ステンシル（DSV）を作成した場合はここで解放
    if (m_dsv) { m_dsv->Release(); m_dsv = nullptr; }

    CoUninitialize(); // WICなどCOM終了
}

bool Direct3D::CreateDeviceAndSwapChain()
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = m_width;
    sd.BufferDesc.Height = m_height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG; // デバッグレイヤー（原因特定に役立つ）
#endif

    // デバイス・スワップチェイン生成
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0, // デバッグレイヤー有効化したい場合は flags を渡す
        nullptr, 0,
        D3D11_SDK_VERSION,
        &sd, &m_swapChain,
        &m_device,
        nullptr,
        &m_context
    );
    return SUCCEEDED(hr) && m_device && m_context && m_swapChain;
}

bool Direct3D::CreateRenderTarget()
{
    ID3D11Texture2D* backBuffer = nullptr;
    HRESULT hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
    if (FAILED(hr) || !backBuffer) return false;

    hr = m_device->CreateRenderTargetView(backBuffer, nullptr, &m_rtv);
    backBuffer->Release();

    if (FAILED(hr) || !m_rtv) return false;

    // 出力ターゲットを設定（RTV のみ。必要なら DSV を追加）
    m_context->OMSetRenderTargets(1, &m_rtv, nullptr);
    return true;
}

void Direct3D::SetViewport()
{
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(m_width);
    vp.Height = static_cast<float>(m_height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);
}

bool Direct3D::CreateDepthStencil()
{
    // DepthStencil テクスチャ
    D3D11_TEXTURE2D_DESC dtd{};
    dtd.Width = m_width;
    dtd.Height = m_height;
    dtd.MipLevels = 1;
    dtd.ArraySize = 1;
    dtd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dtd.SampleDesc.Count = 1;
    dtd.Usage = D3D11_USAGE_DEFAULT;
    dtd.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    HRESULT hr = m_device->CreateTexture2D(&dtd, nullptr, &m_depthTex);
    if (FAILED(hr) || !m_depthTex) return false;

    // DSV
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvd{};
    dsvd.Format = dtd.Format;
    dsvd.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvd.Texture2D.MipSlice = 0;

    hr = m_device->CreateDepthStencilView(m_depthTex, &dsvd, &m_dsv);
    if (FAILED(hr) || !m_dsv) return false;

    // OM に RTV+DSV をセット
    m_context->OMSetRenderTargets(1, &m_rtv, m_dsv);
    return true;
}

bool Direct3D::InitEngineObjects()
{
    // テクスチャ用シェーダ（BasicShader.hlsl の VSTex/PSTex）
    if (!m_texShader.Initialize(m_device, L"Shader\\BasicShader.hlsl")) return false;

    // 行列定数バッファ（b0）
    if (!m_cb.Initialize(m_device)) return false;

    // テクスチャ群の読み込み（Dirt/Stoneなど）
    {
        m_textures.Release(); // 念のため初期化

        // Title 用（1枚目）
        if (!m_textures.Initialize(m_device, L"Assets\\Dirt.png")) return false;
        m_texIdxTitle = 0;

        // Game 用（2枚目）
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_2.png")) return false;
        m_texIdxGame = 1;

        // 追加のサンプル画像（数字キーで切替）
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_1.png")) return false; // idx=2
        if (!m_textures.AddFromFile(m_device, L"Assets\\Water.png"))   return false; // idx=3
        if (!m_textures.AddFromFile(m_device, L"Assets\\Grass.png"))   return false; // idx=4

        // 既定は Title 用にしておく
        m_textures.SetActive(m_texIdxTitle);
    }

    // 入力初期化
    if (!m_input.Initialize(m_hWnd)) return false;

    // カメラ初期化（ウィンドウのアスペクト比）
    if (!m_camera.Initialize(Aspect())) return false;

    // シーン管理初期化（背景色/回転速度など）
    if (!m_scene.Initialize()) return false;

    // Quad モデル（Model 経由）
    if (!m_modelQuad.Initialize(m_device, &m_texShader, &m_cb)) return false;
    if (!m_modelQuad.CreateQuad(m_device)) return false;
    m_modelQuad.SetTexture(&m_textures, m_texIdxTitle);
    m_modelQuad.SetPosition({ 0.0f, 0.0f, 0.0f });
    m_modelQuad.SetScale({ 1.2f, 1.2f, 1.0f });

    // FBX モデル（Model 経由）
    if (!m_modelFBX.Initialize(m_device, &m_texShader, &m_cb)) return false;
    if (!m_modelFBX.LoadFBX(m_device, L"Assets\\model.fbx")) return false;
    m_modelFBX.SetTexture(&m_textures, m_texIdxGame);
    m_modelFBX.SetPosition({ 0.0f, 0.0f, 0.5f });

    // GameObject を生成して Model を紐付け
    {
        GameObject quadObj;
        quadObj.Initialize(&m_modelQuad);
        quadObj.SetName(L"Quad");
        quadObj.SetEnabled(true);
        // 必要ならここで位置・回転・スケールを再指定

        GameObject fbxObj;
        fbxObj.Initialize(&m_modelFBX);
        fbxObj.SetName(L"FBX");
        fbxObj.SetEnabled(true);
        fbxObj.SetPosition({ 0.0f, 0.0f, 0.5f });

        // 例：Quad の描画を有効にする場合は以下を有効化
        //m_objects.emplace_back(std::move(quadObj));
        m_objects.emplace_back(std::move(fbxObj));
    }

    return true;
}