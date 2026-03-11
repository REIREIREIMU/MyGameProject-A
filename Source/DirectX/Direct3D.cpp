#include "Direct3D.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#include <windows.h>
#include <cfloat> // FLT_MAX

#undef max
#undef min

using namespace DirectX;

bool Direct3D::Initialize(HWND hWnd, int width, int height)
{
    m_hWnd = hWnd;
    m_width = width;
    m_height = height;

    // COM 初期化（WICなど）
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (!CreateDeviceAndSwapChain()) return false;
    if (!CreateRenderTarget())       return false;
    if (!CreateDepthStencil())       return false;
    SetViewport();

    // ランタイム系
    if (!m_states.Initialize(m_device)) return false;
    if (!m_input.Initialize(hWnd))      return false;
    if (!m_game.Initialize())           return false;
    m_hud.Initialize(m_hWnd);

    // エンジン内のオブジェクト初期化（シェーダ/CB/テクスチャ/モデル等）
    if (!InitEngineObjects()) return false;

    return true;
}

void Direct3D::RenderFrame()
{
    // 入力更新
    m_timer.Tick();
    const double dt = m_timer.DeltaSeconds();
    m_input.Update();

    // 終了要求（ESC）
    if (m_input.QuitRequested())
    {
        PostQuitMessage(0);
        return;
    }

    // ゲームシーン更新（入力・時間）
    m_game.Update(m_input, dt);

    // 現在シーンと状態
    GameSceneID cur = m_game.Scene().GetCurrent();
    GameSceneState gst = m_game.Scene().GetState();

    // 背景クリア
    m_context->ClearRenderTargetView(m_rtv, gst.clearColor);
    m_context->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // 不透明描画ステート（3D描く場合に備えて先に適用しておく）
    m_states.BindDefaultOpaque(m_context);

    // Play 以外は3D非表示＋中央文字のみ ---
    if (cur != GameSceneID::Play)
    {
        if (cur == GameSceneID::Select && m_texSelectBG >= 0)
        {
            // フルスクリーン用シェーダ
            m_shaderFSQ.Set(m_context);

            // b0 は無害な恒等行列を入れておく
            XMMATRIX I = XMMatrixIdentity();
            m_cb.Update(m_context, I, I);
            m_cb.BindVS(m_context);

            // 背景テクスチャ
            m_textures.SetActive(m_texSelectBG);
            m_textures.BindPS(m_context, 0);

            // IA はレイアウト nullptr, VB/IB なし、トポロジだけ三角形リスト
            m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            // 不透明ステート（デフォルト）
            m_states.BindDefaultOpaque(m_context);

            // 3頂点だけ描く
            m_context->Draw(3, 0);
        }

        // HUD
        {
            wchar_t buf[256];

            // FPS
            swprintf_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);
            m_hud.AddLine(buf);

            // カメラ座標
            auto camPos = m_camera.GetPosition();
            swprintf_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
            m_hud.AddLine(buf);

            // 現在のシーン
            swprintf_s(buf, L"Scene: %s", m_game.Scene().CurrentName());
            m_hud.AddLine(buf);

            m_hud.Render(); // 左上
        }

        // 画面中央のタイトル表示
        switch (cur)
        {
        case GameSceneID::Title:
            m_hud.RenderCentered(L"START");     // Title
            break;
        case GameSceneID::GameOver:
            m_hud.RenderCentered(L"GAMEOVER");  // GameOver
            break;
        case GameSceneID::Clear:
            m_hud.RenderCentered(L"CLEAR");     // Clear
            break;
        case GameSceneID::Select:
            //m_hud.RenderCentered(L"SELECT");    //Select
            break;
        default:
            break;
        }

        // プレイシーンを再構築
        if (m_prevScene != cur)
        {
            if (cur == GameSceneID::Play && m_playNeedsRespawn) {
                RespawnPlayActors();
                m_playNeedsRespawn = false;
            }
            m_prevScene = cur;
        }

        // 3D は描かない（プレイヤー・オブジェクト更新/描画スキップ）
        m_swapChain->Present(1, 0);
        return;
    }

    // ここから下プレイシーンのみ

    DrawPlayBackground(
        m_context,          // ctx
        m_shaderFSQ,        // Fullscreen シェーダ
        m_cb,               // b0
        m_textures,         // テクスチャ管理
        m_texPlayBG,        // Play 背景の index
        m_dssNoDepth        // 深度無効ステート
    );

    // プレイヤー更新（移動・ジャンプ・接地）
    m_player.Update(m_input, m_camera, m_physics, dt);

    // カメラ更新（TPS Orbit を優先）
    m_camera.UpdateOrbitMouse(m_input, &m_physics, m_player.Position());

    // アイテム更新（回転・取得）
    if (m_items.Update(m_player, dt)) {
        m_pickupToastTimer = 1.0;               // 1秒表示
        m_pickupToastText = L"GET: Coin!";      // アイテム取得表示
    }

    // 敵更新（回転・ダメージ・ノックバック）
    if (m_enemies.Update(m_player, dt)) {
        m_damageToastTimer = 0.7;
        m_damageToastText = L"HIT!";
    }

    // ゴール更新
    m_goals.Tick(dt);

    // ゴール接触判定
    if (Goal::Goal_State* g = m_goals.HitTest(m_player)) {
        // 必要コイン数（個別指定があれば優先、無ければ既定）
        const int need = (g->requiredCoins >= 0) ? g->requiredCoins : m_goalRequiredCoinsDefault;
        const int have = m_inventory.Count(ItemType::Coin);

        if (have >= need) {
            // 条件達成したらクリアへ
            m_game.Scene().SwitchTo(GameSceneID::Clear);
        }
        else {
            // 未達なら通知表示
            wchar_t buf[128];
            swprintf_s(buf, L"Need %d Coin(s)! (%d/%d)", need, have, need);
            m_goalToastText = buf;
            m_goalToastTimer = 1.0;
        }
    }

    // シーン演出（回転/拡大/移動）を全オブジェクトに適用
    for (auto& obj : m_objects)
    {
        Model* mdl = obj.GetModel();
        if (!mdl) continue;

        const std::wstring& tag = obj.GetTag();
        const bool isItem   = !tag.empty() && tag.rfind(L"Item",  0) == 0;
        const bool isEnemy  = !tag.empty() && tag.rfind(L"Enemy", 0) == 0;
        const bool isGoal   = !tag.empty() && tag.rfind(L"Goal",  0) == 0;
        const bool isPlayer = !tag.empty() && tag == L"Player";

        if (isItem || isEnemy || isGoal || isPlayer) {
            // 各 Manager が回転・位置を決めるので上書きしない
            continue;
        }

        TransformAccum& acc = m_objAccum[&obj];

        // 回転
        const float rx = static_cast<float>(gst.rotateSpeed3[0] * dt);
        const float ry = static_cast<float>(gst.rotateSpeed3[1] * dt);
        const float rz = static_cast<float>(gst.rotateSpeed3[2] * dt);
        if (gst.rotateEnable[0]) acc.rotDeg.x += DirectX::XMConvertToDegrees(rx);
        if (gst.rotateEnable[1]) acc.rotDeg.y += DirectX::XMConvertToDegrees(ry);
        if (gst.rotateEnable[2]) acc.rotDeg.z += DirectX::XMConvertToDegrees(rz);

        // 拡大
        if (gst.scaleEnable[0]) acc.scale.x = std::max(kMinScale, acc.scale.x + static_cast<float>(gst.scaleRate3[0] * dt));
        if (gst.scaleEnable[1]) acc.scale.y = std::max(kMinScale, acc.scale.y + static_cast<float>(gst.scaleRate3[1] * dt));
        if (gst.scaleEnable[2]) acc.scale.z = std::max(kMinScale, acc.scale.z + static_cast<float>(gst.scaleRate3[2] * dt));

        // 平行移動
        DirectX::XMFLOAT3 p = mdl->GetPosition();
        if (gst.moveEnable[0]) p.x += static_cast<float>(gst.moveSpeed3[0] * dt);
        if (gst.moveEnable[1]) p.y += static_cast<float>(gst.moveSpeed3[1] * dt);
        if (gst.moveEnable[2]) p.z += static_cast<float>(gst.moveSpeed3[2] * dt);
        mdl->SetPosition(p);

        // 反映
        mdl->SetRotationEuler(acc.rotDeg);
        mdl->SetScale(acc.scale);
    }

    // HUD 左上
    {

        wchar_t buf[256];

        // FPS
        swprintf_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);
        m_hud.AddLine(buf);

        // カメラ座標
        auto camPos = m_camera.GetPosition();
        swprintf_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
        m_hud.AddLine(buf);

        // プレイヤー座標
        auto p = m_player.Position();
        swprintf_s(buf, L"Player: (%.2f, %.2f, %.2f)", p.x, p.y, p.z);
        m_hud.AddLine(buf);

        // 現在のシーン
        swprintf_s(buf, L"Scene: %s", m_game.Scene().CurrentName());
        m_hud.AddLine(buf);

        // HP表示
        std::wstring hpBar = L"HP: ";
        for (int i = 0; i < m_player.HP(); ++i) hpBar += L"■";
        m_hud.AddLine(hpBar);

        // アイテム取得
        swprintf_s(buf, L"Coin: %d", m_inventory.Count(ItemType::Coin));
        m_hud.AddLine(buf);

        m_hud.Render();
    }

    // 3D描画
    for (auto& obj : m_objects)
    {
        // 点滅判定
        const std::wstring& tag = obj.GetTag();
        const bool isPlayer = (!tag.empty() && tag == L"Player");
        if (isPlayer && m_player.IsInvincible())
        {
            // 0.1秒事に点滅
            const float period = 0.10f;
            const float half = period * 0.5f;
            const float t = m_player.InvulnRemaining();
            const float phase = fmodf(t, period);
            const bool  visible = (phase < half);
            if (!visible) {
                // 今フレームは描かない
                continue;
            }
        }

        obj.Update(m_input, static_cast<float>(dt));
        obj.Render(m_context, m_camera);
    }

    if (m_pickupToastTimer > 0.0) {
        m_hud.RenderCentered(m_pickupToastText, 0.08f, true);
        m_pickupToastTimer -= dt;
    }
    if (m_damageToastTimer > 0.0) {
        m_hud.RenderCentered(m_damageToastText, 0.10f, true);
        m_damageToastTimer -= dt;
    }
    if (m_goalToastTimer > 0.0) {
        m_hud.RenderCentered(m_goalToastText, 0.08f, true);
        m_goalToastTimer -= dt;
    }

    // HPが0になったら「GameOver」へ
    if (m_player.HP() <= 0 && cur == GameSceneID::Play) {
        m_game.Scene().SwitchTo(GameSceneID::GameOver);
    }

    // 表示
    m_swapChain->Present(1, 0);

    // 軽量リセット/再スポーン
    GameSceneID now = m_game.Scene().GetCurrent();
    if (m_prevScene != now)
    {
        if (m_prevScene == GameSceneID::Play &&
            (now == GameSceneID::GameOver || now == GameSceneID::Clear))
        {
            BeginPlayResetLight();
            m_playNeedsRespawn = true;
        }
        if (now == GameSceneID::Play && m_playNeedsRespawn) {
            RespawnPlayActors();
            m_playNeedsRespawn = false;
        }
        m_prevScene = now;
    }
}

void Direct3D::Clear()
{
    // Model 後始末
    m_objects.clear();
    m_objAccum.clear();

    // 共有リソース後始末
    m_textures.Release();
    m_shaderBasic.Release();
    m_shaderFSQ.Release();
    m_cb.Release();
    m_states.Release();

    // D3D11 後始末
    if (m_rtv)        { m_rtv->Release(); m_rtv               = nullptr; }
    if (m_swapChain)  { m_swapChain->Release(); m_swapChain   = nullptr; }
    if (m_context)    { m_context->Release(); m_context       = nullptr; }
    if (m_device)     { m_device->Release(); m_device         = nullptr; }
    if (m_dsv)        { m_dsv->Release(); m_dsv               = nullptr; }
    if (m_depthTex)   { m_depthTex->Release(); m_depthTex     = nullptr; }
    if (m_dssNoDepth) { m_dssNoDepth->Release(); m_dssNoDepth = nullptr; }

    m_spawner.reset();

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

    // OM に RTV をセット
    m_context->OMSetRenderTargets(1, &m_rtv, nullptr);
    return true;
}

void Direct3D::SetViewport()
{
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = 0.0f; vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(m_width);
    vp.Height = static_cast<float>(m_height);
    vp.MinDepth = 0.0f; vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);
}

bool Direct3D::CreateDepthStencil()
{
    // DepthStencil テクスチャ
    D3D11_TEXTURE2D_DESC dtd{};
    dtd.Width = m_width; dtd.Height = m_height;
    dtd.MipLevels = 1; dtd.ArraySize = 1;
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

bool Direct3D::CreateFullScreenQuad()
{
    return true; // いまは不要
}

bool Direct3D::InitEngineObjects()
{
    // シェーダ
    if (!m_shaderBasic.Initialize(m_device, L"Shader\\BasicShader.hlsl",
        ShaderProgram::ShaderType::BasicTextured)) return false;

    // コンスタントバッファ
    if (!m_cb.Initialize(m_device)) return false;

    // テクスチャ群の読み込み
    {
        m_textures.Release();
        if (!m_textures.Initialize (m_device, L"Assets\\Dirt.png"))     return false;
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_2.png"))  return false;
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_1.png"))  return false; // idx=2
        if (!m_textures.AddFromFile(m_device, L"Assets\\Water.png"))    return false; // idx=3
        if (!m_textures.AddFromFile(m_device, L"Assets\\Grass.png"))    return false; // idx=4
        if (!m_textures.AddFromFile(m_device, L"Assets\\10YEN.png"))    return false; // idx=5

        // フルスクリーン用シェーダ
        if (!m_shaderFSQ.Initialize(m_device, L"Shader\\FullscreenBG.hlsl",
            ShaderProgram::ShaderType::Fullscreen)) return false;

        // セレクトシーン専用背景
        if (!m_textures.AddFromFile(m_device, L"Assets\\Default_b.png")) return false;
        m_texSelectBG = m_textures.Count() - 1;

        // プレイシーン専用背景
        if (m_textures.AddFromFile(m_device, L"Assets\\Default_a.png")) {
            m_texPlayBG = m_textures.Count() - 1;
        }
        else {
            m_texPlayBG = -1; // 無ければ -1 のまま（無背景で動作）
        }
    }

    // カメラ
    if (!m_camera.Initialize(Aspect())) return false;

    // 物理
    m_physics.Initialize();

    // オブジェクトのスポーン登録
    m_spawner = std::make_unique<AssetSpawner>(m_device, &m_shaderBasic, &m_cb, &m_textures, &m_objects);
    m_spawner->Register(L"Player" , AssetSpawner::FbxAssetDesc{ L"Assets\\player_model.fbx", /*texIndex*/3 });
    m_spawner->Register(L"Ground" , AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/1 });
    m_spawner->Register(L"Ground2", AssetSpawner::FbxAssetDesc{ L"Assets\\Ground_2.fbx",        /*texIndex*/0 });
    m_spawner->Register(L"Crate"  , AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/2 });
    m_spawner->Register(L"Coin"   , AssetSpawner::FbxAssetDesc{ L"Assets\\10Yen.fbx",        /*texIndex*/5 });
    m_spawner->Register(L"Enemy"  , AssetSpawner::FbxAssetDesc{ L"Assets\\Enemy.fbx",        /*texIndex*/2 });
    m_spawner->Register(L"Rocket" , AssetSpawner::FbxAssetDesc{ L"Assets\\Rocket.fbx",       /*texIndex*/4 });

    // 深度無効ステート
    {
        D3D11_DEPTH_STENCIL_DESC dsd{};
        dsd.DepthEnable = FALSE;
        dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        dsd.DepthFunc = D3D11_COMPARISON_ALWAYS;
        dsd.StencilEnable = FALSE;

        HRESULT hr = m_device->CreateDepthStencilState(&dsd, &m_dssNoDepth);
        if (FAILED(hr) || !m_dssNoDepth) return false;
    }

    // CSVをキャッシュ
    m_stageRows.clear();

    // ステージのCSVを読み込み
    if (StageCSV::Load(L"Assets\\Stage\\stage01.csv", m_stageRows))
    {
        // 当たり判定が有効な物だけは最初にAABB登録
        for (const auto& it : m_stageRows)
        {

            const bool isItem    = (!it.tag.empty() && it.tag.rfind(L"Item", 0)  == 0);
            const bool isEnemy   = (!it.tag.empty() && it.tag.rfind(L"Enemy", 0) == 0);
            const bool isGoal    = (!it.tag.empty() && it.tag.rfind(L"Goal", 0)  == 0);
            const bool isTerrain = (!it.tag.empty() && it.tag == L"Terrain");

            // 1) 初期ロードでは Item/Enemy/Goal を作らない
            if (isItem || isEnemy || isGoal)
            {
                // ここは Play 入場時 (RespawnPlayActors) に各 Manager がスポーンする
                continue;
            }

            // 2) まず見た目（Model+GameObject）を作る
            GameObject* go = nullptr;
            if (m_spawner->Has(it.key)) {
                go = m_spawner->SpawnFBX(it.key, it.pos, it.scale, it.layer, it.tag);
                if (go && go->GetModel()) {
                    // 回転がCSVで必要なら反映（SpawnFBXに rot を足す設計でもOK）
                    go->GetModel()->SetRotationEuler(it.rotDeg);
                }
            }
            if (!go) continue;

            // 3) 物理登録
            if (isTerrain) {
                // Terrain: 三角形をワールド座標で抽出して登録
                std::vector<WorldTriangle> tris;
                go->GetModel()->ExtractWorldTriangles(tris);
                m_physics.AddTerrainTriangles(tris);
            }
            else if (it.collider) {
                // それ以外のコライダは従来通り AABB ボックスでOK
                AABB worldBox{};
                go->GetModel()->ComputeWorldAABB(worldBox);
                m_physics.AddStaticAABB(worldBox.min, worldBox.max);
            }
        }
    }
    else
    {
        // CSVの読み込み失敗時
        OutputDebugStringW(L"[StageCSV] Failed to load Assets\\Stage\\stage01.csv\n");
    }

    // プレイヤーのスポーン（床の上）
    const PlayerSpawnConfig& cfg = m_game.PlayerSpawn();

    // プレイヤーのスポーン位置を高めにしておく
    DirectX::XMFLOAT3 tempSpawn = cfg.position;
    tempSpawn.y = cfg.position.y + 5.0f;
    if (auto* pObj = m_spawner->SpawnFBX(L"Player", tempSpawn, cfg.scale, 0, L"Player"))
    {
        if (Model* mdl = pObj->GetModel())
            mdl->SetRotationEuler({ 0.0f, cfg.yawDeg, 0.0f });

        m_player.Attach(pObj);
        m_player.FitCapsuleToModel(/*padding*/0.06f, /*maxRadius*/0.35f);

        // HP/無敵
        m_player.SetMaxHP(3);
        m_player.SetInvulnDuration(1.5f);
        m_player.Reset();

        // 床上へ補正して配置
        const float r = m_player.Radius();
        const float hh = m_player.HalfHeight();
        DirectX::XMFLOAT3 physSpawn = cfg.position;

        float bestTopY = -FLT_MAX;
        for (const auto& box : m_physics.StaticAABBs())
        {
            if (physSpawn.x + r < box.min.x) continue;
            if (physSpawn.x - r > box.max.x) continue;
            if (physSpawn.z + r < box.min.z) continue;
            if (physSpawn.z - r > box.max.z) continue;
            bestTopY = std::max(bestTopY, box.max.y);
        }
        if (bestTopY > -FLT_MAX / 2.0f)
        {
            physSpawn.y = bestTopY + (hh + r) + 0.05f;
        }
        else
        {
            physSpawn.y = cfg.position.y + 5.0f;
        }

        // 最終確定（自動補正）
        m_player.SetPhysicsPosition(physSpawn);
    }

    // 再スポーン有効
    m_playNeedsRespawn = true;

    return true;
}

bool Direct3D::Resize(UINT width, UINT height)
{
    if (!m_device || !m_context || !m_swapChain) return false;
    if (width == 0 || height == 0) return true; // 最小化対応

    // 既存 RTV/DSV を解放
    if (m_rtv)      { m_rtv->Release();      m_rtv      = nullptr; }
    if (m_dsv)      { m_dsv->Release();      m_dsv      = nullptr; }
    if (m_depthTex) { m_depthTex->Release(); m_depthTex = nullptr; }

    m_width  = static_cast<int>(width);
    m_height = static_cast<int>(height);

    HRESULT hr = m_swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) return false;

    if (!CreateRenderTarget()) return false;
    if (!CreateDepthStencil()) return false;
    SetViewport();

    // アスペクトのみ更新
    m_camera.Initialize(Aspect());
    return true;
}

void Direct3D::BeginPlayResetLight()
{
    // 「アイテム」/「敵」を削除
    for (auto it = m_objects.begin(); it != m_objects.end(); )
    {
        const std::wstring& tag = it->GetTag();
        const bool isItem  = (!tag.empty() && tag.rfind(L"Item" , 0) == 0);
        const bool isEnemy = (!tag.empty() && tag.rfind(L"Enemy", 0) == 0);
        const bool isGoal  = (!tag.empty() && tag.rfind(L"Goal" , 0) == 0);
        if (isItem || isEnemy || isGoal) {
            m_objAccum.erase(&(*it));
            it = m_objects.erase(it);
        }
        else {
            ++it;
        }
    }

    // オブジェクトの掃除
    m_items.Clear();
    m_enemies.Clear();
    m_goals.Clear();

    // インベントリを掃除
    m_inventory.Clear();
    m_pickupToastTimer = 0.0;
    m_damageToastTimer = 0.0;
    m_goalToastTimer   = 0.0;
    m_pickupToastText.clear();
    m_damageToastText.clear();
    m_goalToastText.clear();

    // 「プレイヤー」を削除
    for (auto& obj : m_objects)
    {
        const std::wstring& tag = obj.GetTag();
        if (!tag.empty() && tag == L"Player")
        {
            m_objAccum[&obj] = TransformAccum{}; // プレイヤー情報累積を完全削除
            break;
        }
    }

    // プレイヤーの状態を完全クリア
    m_player.RestoreFullHP();
    m_player.ClearCombatState();
}

bool Direct3D::RespawnPlayActors()
{
    // 念のため初期化
    m_items.Initialize(m_spawner.get(), &m_inventory);
    m_enemies.Initialize(m_spawner.get());
    m_goals.Initialize(m_spawner.get());

    // 「アイテム」/「敵」をキャッシュから再スポーン
    if (!m_stageRows.empty()) {
        m_items.SpawnFromCSV(m_stageRows);
        m_enemies.SpawnFromCSV(m_stageRows);
        m_goals.SpawnFromCSV(m_stageRows);
    }

    // プレイヤー再配置（状態リセット済み）
    const PlayerSpawnConfig& cfg = m_game.PlayerSpawn();
    m_player.RestoreFullHP();
    m_player.ClearCombatState();

    // 床上へ補正して配置
    const float r = m_player.Radius();
    const float hh = m_player.HalfHeight();
    DirectX::XMFLOAT3 physSpawn = cfg.position;

    float bestTopY = -FLT_MAX;
    for (const auto& box : m_physics.StaticAABBs())
    {
        if (physSpawn.x + r < box.min.x) continue;
        if (physSpawn.x - r > box.max.x) continue;
        if (physSpawn.z + r < box.min.z) continue;
        if (physSpawn.z - r > box.max.z) continue;
        bestTopY = std::max(bestTopY, box.max.y);
    }
    if (bestTopY > -FLT_MAX / 2.0f) {
        physSpawn.y = bestTopY + (hh + r) + 0.05f;
    }
    else {
        physSpawn.y = cfg.position.y + 5.0f;
    }
    m_player.SetPhysicsPosition(physSpawn);

    // カメラ初期位置
    m_camera.SetPosition({ 0.0f, 1.0f, -4.0f });
    m_camera.SetYawPitch(0.0f, DirectX::XMConvertToRadians(15.0f));

    return true;
}

void Direct3D::DrawPlayBackground(ID3D11DeviceContext* ctx, ShaderProgram& fsqShader,
    TransformCB& cb, Texture& textures, int texIndex, ID3D11DepthStencilState* dssNoDepth)
{
    if (texIndex < 0 || !ctx) return;
    ID3D11DepthStencilState* prevDSS = nullptr;
    UINT prevRef = 0;
    ctx->OMGetDepthStencilState(&prevDSS, &prevRef);

    // 背景シェーダ
    fsqShader.Set(ctx);

    DirectX::XMMATRIX I = DirectX::XMMatrixIdentity();
    cb.Update(ctx, I, I);
    cb.BindVS(ctx);

    // 背景テクスチャ
    textures.SetActive(texIndex);
    textures.BindPS(ctx, 0);

    // 書き込みを一時的に無効化
    ctx->OMSetDepthStencilState(dssNoDepth, 0);

    // IAは頂点レイアウト不要
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 描画
    ctx->Draw(3, 0);

    ctx->OMSetDepthStencilState(prevDSS, prevRef);
    if (prevDSS) prevDSS->Release();
}
