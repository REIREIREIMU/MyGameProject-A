#include "Direct3D.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
using namespace DirectX;

bool Direct3D::Initialize(HWND hWnd, int width, int height)
{
    m_hWnd = hWnd;
    m_width = width;
    m_height = height;

    // COM 初期化（WIC など）
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (!CreateDeviceAndSwapChain()) return false;
    if (!CreateRenderTarget())       return false;
    if (!CreateDepthStencil())       return false;
    SetViewport();

    if (!InitEngineObjects())        return false;
    if (!m_states.Initialize(m_device)) return false;

    m_hud.Initialize(m_hWnd);
    return true;
}

void Direct3D::RenderFrame()
{
    // 1) 入力更新
    m_timer.Tick();
    const double dt = m_timer.DeltaSeconds();
    m_input.Update();

    // 2) 終了要求（ESC）
    if (m_input.QuitRequested())
    {
        PostQuitMessage(0);
        return;
    }

    // 3) シーン更新（Enter→Game、Backspace/B→Title）
    m_scene.Update(m_input);

    // 4) 背景クリア
    const SceneState& st = m_scene.GetState();
    m_context->ClearRenderTargetView(m_rtv, st.clearColor);
    m_context->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // 不透明描画ステート
    m_states.BindDefaultOpaque(m_context);

    // 5) カメラ更新（統合版）
    // 例：TPS モードを優先。必要なら条件で FreeFly へ切替可。
    auto playerPos = m_modelFBX.GetPosition(); // 例：プレイヤー＝FBX
    m_camCtl.UpdateOrbit(m_input, &m_physics, m_camera, playerPos);
    // ※ FreeFly を使う場合：
    // m_camCtl.UpdateFree(m_input, m_camera);

    // 6) シーン既定でテクスチャ切替
    if (m_scene.GetCurrent() == SceneID::Title) { m_textures.SetActive(m_texIdxTitle); }
    else { m_textures.SetActive(m_texIdxGame); }

    // 任意切替（数字キー）
    if (m_input.IsKeyUp('1')) m_textures.SetActive(0);
    if (m_input.IsKeyUp('2')) m_textures.SetActive(1);
    if (m_input.IsKeyUp('3')) m_textures.SetActive(2);
    if (m_input.IsKeyUp('4')) m_textures.SetActive(3);
    if (m_input.IsKeyUp('5')) m_textures.SetActive(4);

    // 7) 回転（有効なら各オブジェクトへ Z 回転を加算）
    if (st.rotate)
    {
        m_angle += static_cast<float>(st.rotateSpeed * dt);
        for (auto& obj : m_objects)
        {
            obj.AddRotationZRad(static_cast<float>(st.rotateSpeed * dt));
        }
    }

    // HUD テキスト
    {
        wchar_t buf[256];
        swprintf_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);
        m_hud.AddLine(buf);
        m_hud.AddLine(m_scene.GetCurrent() == SceneID::Title ? L"Scene: Title" : L"Scene: Game");
        auto camPos = m_camera.GetPosition();
        swprintf_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
        m_hud.AddLine(buf);
    }

    // 8) 描画（GameObject 経由）
    for (auto& obj : m_objects)
    {
        obj.Update(m_input, static_cast<float>(dt));
        obj.Render(m_context, m_camera);
    }

    // 9) 表示
    m_swapChain->Present(1, 0);

    // 10) HUD（GDI重ね描き）
    m_hud.Render();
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
    m_states.Release();

    // D3D11 後始末
    if (m_rtv) { m_rtv->Release();       m_rtv = nullptr; }
    if (m_swapChain) { m_swapChain->Release(); m_swapChain = nullptr; }
    if (m_context) { m_context->Release();   m_context = nullptr; }
    if (m_device) { m_device->Release();    m_device = nullptr; }

    if (m_dsv) { m_dsv->Release();       m_dsv = nullptr; }
    if (m_depthTex) { m_depthTex->Release();  m_depthTex = nullptr; }

    CoUninitialize(); // COM 終了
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
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE,
        nullptr, flags,
        nullptr, 0,
        D3D11_SDK_VERSION,
        &sd, &m_swapChain, &m_device,
        nullptr, &m_context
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

    // OM セット（RTV のみ。必要なら DSV を追加）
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

    // OMに RTV+DSV をセット
    m_context->OMSetRenderTargets(1, &m_rtv, m_dsv);
    return true;
}

bool Direct3D::InitEngineObjects()
{
    // シェーダ（BasicShader.hlsl の VSTex/PSTex）
    if (!m_texShader.Initialize(m_device, L"Shader\\BasicShader.hlsl")) return false; // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // 行列定数バッファ（b0）
    if (!m_cb.Initialize(m_device)) return false; // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // テクスチャ群の読み込み
    {
        m_textures.Release();
        // Title 用（1枚目）
        if (!m_textures.Initialize(m_device, L"Assets\\Dirt.png")) return false;
        m_texIdxTitle = 0;
        // Game 用（2枚目）
        if (!m_textures.AddFromFile(m_device, L"Assets\\Default_bs.png")) return false;
        m_texIdxGame = 1;
        // 追加サンプル画像（数字キーで切替）
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_1.png")) return false; // idx=2
        if (!m_textures.AddFromFile(m_device, L"Assets\\Water.png"))   return false; // idx=3
        if (!m_textures.AddFromFile(m_device, L"Assets\\Grass.png"))   return false; // idx=4
        m_textures.SetActive(m_texIdxTitle);
    } // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)[3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)

    // 入力初期化
    if (!m_input.Initialize(m_hWnd)) return false; // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)

    // カメラ初期化（ウィンドウのアスペクト比）
    if (!m_camera.Initialize(Aspect())) return false; // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)

    // シーン管理初期化（背景色/回転速度など）
    if (!m_scene.Initialize()) return false; // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)[2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // Quad モデル（Model 経由）
    if (!m_modelQuad.Initialize(m_device, &m_texShader, &m_cb)) return false; // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)
    if (!m_modelQuad.CreateQuad(m_device))                      return false; // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)
    m_modelQuad.SetTexture(&m_textures, m_texIdxTitle);
    m_modelQuad.SetPosition({ 0.0f, 0.0f, 0.0f });
    m_modelQuad.SetScale({ 1.2f, 1.2f, 1.0f });

    // FBX モデル（Model 経由）
    if (!m_modelFBX.Initialize(m_device, &m_texShader, &m_cb)) return false; // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)
    if (!m_modelFBX.LoadFBX(m_device, L"Assets\\model.fbx"))   return false; // [1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)
    m_modelFBX.SetTexture(&m_textures, m_texIdxGame);
    m_modelFBX.SetPosition({ 0.0f, 0.0f, 0.5f });

    // GameObject を生成して Model を紐付け
    {
        GameObject fbxObj;
        fbxObj.Initialize(&m_modelFBX);
        fbxObj.SetName(L"FBX");
        fbxObj.SetEnabled(true);
        fbxObj.SetPosition({ 0.0f, 0.0f, 0.5f });
        m_objects.emplace_back(std::move(fbxObj));
    } // [3](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/MyGameProject-A.cpp)[2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)

    // 物理の初期化（簡易）：FBX の AABB などを登録想定
    m_physics.Initialize();
    // 例：中心(0,0,0.5)、サイズ(1,1,1) の AABB を追加
    m_physics.AddStaticAABB({ -0.5f, -0.5f, 0.0f }, { 0.5f, 0.5f, 1.0f }); // [2](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.h)[1](https://jc21-my.sharepoint.com/personal/240255_jc-21_jp/Documents/Microsoft%20Copilot%20Chat%20%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB/TransformCB.cpp)

    return true;
}

bool Direct3D::Resize(UINT width, UINT height)
{
    if (!m_device || !m_context || !m_swapChain) return false;
    if (width == 0 || height == 0) return true; // 最小化対応

    // 既存 RTV/DSV を解放
    if (m_rtv) { m_rtv->Release();      m_rtv = nullptr; }
    if (m_dsv) { m_dsv->Release();      m_dsv = nullptr; }
    if (m_depthTex) { m_depthTex->Release(); m_depthTex = nullptr; }

    m_width = static_cast<int>(width);
    m_height = static_cast<int>(height);

    HRESULT hr = m_swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) return false;

    if (!CreateRenderTarget())  return false;
    if (!CreateDepthStencil())  return false;
    SetViewport();

    // アスペクトのみ更新
    m_camera.Initialize(Aspect()); // 再初期化で aspect のみ変更
    return true;
}
