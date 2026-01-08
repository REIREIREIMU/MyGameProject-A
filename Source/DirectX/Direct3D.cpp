#include "Direct3D.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

#include <windows.h>    // max と min を使うため使用
#undef max
#undef min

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

    if (!m_input.Initialize(hWnd)) return false;
    if (!m_game.Initialize())      return false;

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

    // 3) ゲーム側シーン更新（入力・時間）
    m_game.Update(m_input, dt);

    // 4) 背景クリア
    GameSceneState gst = m_game.Scene().GetState();
    m_context->ClearRenderTargetView(m_rtv, gst.clearColor);
    m_context->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // 不透明描画ステート
    m_states.BindDefaultOpaque(m_context);

    // 5) プレイヤー更新（移動・ジャンプ・接地）
    m_player.Update(m_input,m_camera, m_physics, dt);
   
    // 5) カメラ更新（統合版）
    // TPS モードを優先。必要なら条件で FreeFly へ切替可。
    auto playerPos = m_player.Position(); // プレイヤー＝FBX
    m_camCtl.UpdateOrbitMouse(m_input, &m_physics, m_camera, playerPos);

    // ※ FreeFly を使う場合：
    // m_camCtl.UpdateFree(m_input, m_camera);

    // 6) シーン既定でテクスチャ切替
    switch (m_game.Scene().GetCurrent())
    {
    case GameSceneID::Title:    m_textures.SetActive(Image); break;
    case GameSceneID::Select:   m_textures.SetActive(Image); break;
    case GameSceneID::Play:     m_textures.SetActive(Image); break;
    case GameSceneID::Clear:    m_textures.SetActive(Image); break;
    case GameSceneID::GameOver: m_textures.SetActive(Image); break;
    }

    // 7) XYZ対応 Transform 加算（回転・拡大・移動）
    for (auto& obj : m_objects)
    {
        Model* mdl = obj.GetModel();
        if (!mdl) continue;

        // 7-1) 累積 Transform の参照（初回なら初期化）
        TransformAccum& acc = m_objAccum[&obj];

        // 7-2) 回転（Euler度）：rad/s * dt を 度へ換算して加算
        {
            const float rx = static_cast<float>(gst.rotateSpeed3[0] * dt);
            const float ry = static_cast<float>(gst.rotateSpeed3[1] * dt);
            const float rz = static_cast<float>(gst.rotateSpeed3[2] * dt);

            if (gst.rotateEnable[0]) acc.rotDeg.x += DirectX::XMConvertToDegrees(rx);
            if (gst.rotateEnable[1]) acc.rotDeg.y += DirectX::XMConvertToDegrees(ry);
            if (gst.rotateEnable[2]) acc.rotDeg.z += DirectX::XMConvertToDegrees(rz);
        }

        // 7-3) 拡大（Scale）：rate/s * dt を加算、下限クランプ
        {
            if (gst.scaleEnable[0]) acc.scale.x = std::max(kMinScale, acc.scale.x + static_cast<float>(gst.scaleRate3[0] * dt));
            if (gst.scaleEnable[1]) acc.scale.y = std::max(kMinScale, acc.scale.y + static_cast<float>(gst.scaleRate3[1] * dt));
            if (gst.scaleEnable[2]) acc.scale.z = std::max(kMinScale, acc.scale.z + static_cast<float>(gst.scaleRate3[2] * dt));
        }

        // 7-4) 平行移動（Position）：speed/s * dt を現在位置に加算（ワールド座標）
        {
            DirectX::XMFLOAT3 p = mdl->GetPosition();
            if (gst.moveEnable[0]) p.x += static_cast<float>(gst.moveSpeed3[0] * dt);
            if (gst.moveEnable[1]) p.y += static_cast<float>(gst.moveSpeed3[1] * dt);
            if (gst.moveEnable[2]) p.z += static_cast<float>(gst.moveSpeed3[2] * dt);
            mdl->SetPosition(p);
        }

        // 7-5) 累積した回転・スケールを Model へ適用
        mdl->SetRotationEuler(acc.rotDeg);
        mdl->SetScale(acc.scale);
    }

    // HUD テキスト
    {
        wchar_t buf[256];
        swprintf_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);
        m_hud.AddLine(buf);
       
        auto camPos = m_camera.GetPosition();
        swprintf_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
        m_hud.AddLine(buf);

        auto p = m_player.Position();
        swprintf_s(buf, L"Player: (%.2f, %.2f, %.2f)", p.x, p.y, p.z);
        m_hud.AddLine(buf);

        swprintf_s(buf, L"Scene: %s", m_game.Scene().CurrentName());
        m_hud.AddLine(buf);

        // HUD 表示
        m_hud.Render();
    }

    // 8) 描画（GameObject 経由）
    for (auto& obj : m_objects)
    {
        obj.Update(m_input, static_cast<float>(dt));
        obj.Render(m_context, m_camera);
    }

    // 9) 表示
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
    m_states.Release();

    // D3D11 後始末
    if (m_rtv) { m_rtv->Release();       m_rtv = nullptr; }
    if (m_swapChain) { m_swapChain->Release(); m_swapChain = nullptr; }
    if (m_context) { m_context->Release();   m_context = nullptr; }
    if (m_device) { m_device->Release();    m_device = nullptr; }

    if (m_dsv) { m_dsv->Release();       m_dsv = nullptr; }
    if (m_depthTex) { m_depthTex->Release();  m_depthTex = nullptr; }

    m_spawner.reset();
    m_mdlFactory.reset();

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
    if (!m_texShader.Initialize(m_device, L"Shader\\BasicShader.hlsl")) return false; 

    // 行列定数バッファ（b0）
    if (!m_cb.Initialize(m_device)) return false; 

    // テクスチャ群の読み込み
    {
        m_textures.Release();

        if (!m_textures.Initialize(m_device, L"Assets\\Dirt.png")) return false;
        //Image = 0;

        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_2.png")) return false;
        //Image = 2;

        // 追加サンプル画像（数字キーで切替）
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_1.png")) return false; // idx=2
        if (!m_textures.AddFromFile(m_device, L"Assets\\Water.png"))   return false; // idx=3
        if (!m_textures.AddFromFile(m_device, L"Assets\\Grass.png"))   return false; // idx=4
        //m_textures.SetActive(Image);
    } 

    // 入力初期化
    if (!m_input.Initialize(m_hWnd)) return false; 

    // カメラ初期化（ウィンドウのアスペクト比）
    if (!m_camera.Initialize(Aspect())) return false;

    // シーン管理初期化（背景色/回転速度など）
    if (!m_game.Initialize()) return false;
    m_hud.Initialize(m_hWnd);

    // Quad モデル（Model 経由）
    if (!m_modelQuad.Initialize(m_device, &m_texShader, &m_cb)) return false; 
    if (!m_modelQuad.CreateQuad(m_device))                      return false;
    m_modelQuad.SetTexture(&m_textures, Image = 0);
    //m_modelQuad.SetPosition({ 0.0f, 0.0f, 0.5f });
    //m_modelQuad.SetScale({ 1.2f, 1.2f, 1.2f });

    // FBX モデル（Model 経由)
    if (!m_modelFBX.Initialize(m_device, &m_texShader, &m_cb)) return false; 
    if (!m_modelFBX.LoadFBX(m_device, L"Assets\\model.fbx"))   return false;
    m_modelFBX.SetTexture(&m_textures, Image = 1);
    //m_modelFBX.SetPosition({ 0.0f, 0.0f, 0.5f });

    // GameObject を生成して Model を紐付け
    {
        GameObject fbxQuad;
        fbxQuad.Initialize(&m_modelQuad);
        fbxQuad.SetName(L"Quad");
        fbxQuad.SetEnabled(true);
        fbxQuad.SetPosition({ 0.0f, 0.5f, -0.5f });
        m_objects.emplace_back(std::move(fbxQuad));

        GameObject fbxObj;
        fbxObj.Initialize(&m_modelFBX);
        fbxObj.SetName(L"FBX");
        fbxObj.SetEnabled(true);
        fbxObj.SetPosition({ 0.0f, -1.5f, 0.5f });
        m_objects.emplace_back(std::move(fbxObj));

    } 

    // 物理の初期化（簡易）：FBX の AABB などを登録想定
    m_physics.Initialize();
    // 例：中心(0,0,0.5)、サイズ(1,1,1) の AABB を追加
    m_physics.AddStaticAABB({ -0.5f, -0.5f, 0.0f }, { 0.5f, 0.5f, 1.0f }); 

    // FBX資産登録 / ファクトリ / スポーナ / プレイヤー
    m_fbxReg.Register(L"Player", FbxAssetDesc{ L"Assets\\player_model.fbx", /*texIndex*/3 });
    m_mdlFactory = std::make_unique<ModelFactory>(m_device, &m_texShader, &m_cb, &m_textures);
    m_spawner = std::make_unique<Spawner>(&m_fbxReg, m_mdlFactory.get(), &m_objects);

    m_fbxReg.Register(L"Crate", FbxAssetDesc{ L"Assets\\model.fbx", /*texIndex*/2 });

    // 例：クレート障害物（1m立方体）をスポーンし、物理へAABB登録
    if (m_spawner) {
        XMFLOAT3 pos = { 1.5f, 0.0f, 0.5f };
        XMFLOAT3 half = { 0.5f, 0.5f, 0.5f };            // 1m立方体
        m_spawner->SpawnObstacleFBXAndRegisterAABB(L"Crate", pos, half, &m_physics, { 1,1,1 }, /*layer*/0, L"Crate");
    }

    // Game側のスポーン設定を取得して反映
    const PlayerSpawnConfig& cfg = m_game.PlayerSpawn();

    // プレイヤーをスポーンして紐付け
    if (auto* pObj = m_spawner->SpawnFBX(L"Player", cfg.position, cfg.scale, /*layer*/0, L"Player"))
    {
        // 初期Y回転（度）を適用
        if (Model* mdl = pObj->GetModel()) {
            mdl->SetRotationEuler({ 0.0f, cfg.yawDeg, 0.0f });
        }
        m_player.Attach(pObj);
        m_player.SetCapsule(0.35f, 0.90f);
        m_player.SetMoveSpeed(4.0f);
        m_player.SetJumpSpeed(6.0f);
    }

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
