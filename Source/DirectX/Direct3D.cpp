#include "Direct3D.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#include <windows.h>
#include <cfloat> // FLT_MAX
#include "Source/Game/StageCSV.h"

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
    if (!CreateRenderTarget()) return false;
    if (!CreateDepthStencil()) return false;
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

    // 3) ゲームシーン更新（入力・時間）
    m_game.Update(m_input, dt);

    // 現在シーンと状態
    const GameSceneID cur = m_game.Scene().GetCurrent();
    GameSceneState gst = m_game.Scene().GetState();

    // Playシーンをリセット
    if (m_prevScene != cur) {
        // Play から離脱した瞬間（GameOver / Clear など）で Play を再構築
        if (m_prevScene == GameSceneID::Play &&
            (cur == GameSceneID::GameOver || cur == GameSceneID::Clear))
        {
            RebuildPlayWorld(); // リソース再利用でワールドだけ作り直し
        }
        m_prevScene = cur;
    }

    // 4) 背景クリア
    m_context->ClearRenderTargetView(m_rtv, gst.clearColor);
    m_context->ClearDepthStencilView(m_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // 不透明描画ステート（3D描く場合に備えて先に適用しておく）
    m_states.BindDefaultOpaque(m_context);

    // ここから分岐：Play 以外は3D非表示＋中央文字のみ ---
    if (cur != GameSceneID::Play)
    {
        if (cur == GameSceneID::Select && m_texSelectBG >= 0)
        {
            // 1) フルスクリーン専用シェーダ
            m_shaderFSQ.Set(m_context);

            // 2) b0 は使わないが、共通コードとして恒等行列を渡しておく（無害）
            using namespace DirectX;
            XMMATRIX I = XMMatrixIdentity();
            m_cb.Update(m_context, I, I);
            m_cb.BindVS(m_context);

            // 3) 背景テクスチャ（t0/s0）
            m_textures.SetActive(m_texSelectBG);
            m_textures.BindPS(m_context, 0);

            // 4) IA はレイアウト nullptr, VB/IB なし、トポロジだけ三角形リスト
            m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            // 5) 不透明ステート（デフォルト）
            m_states.BindDefaultOpaque(m_context);

            // 6) 3頂点だけ描く
            m_context->Draw(3, 0);
        }

        // HUD: 左上情報（FPSなど）はそのまま（必要なければコメントアウト可）
        {
            wchar_t buf[256];
            swprintf_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);
            m_hud.AddLine(buf);
            auto camPos = m_camera.GetPosition();
            swprintf_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
            m_hud.AddLine(buf);
            swprintf_s(buf, L"Scene: %s", m_game.Scene().CurrentName());
            m_hud.AddLine(buf);
            swprintf_s(buf, L"Coin: %d", m_inventory.Count(ItemType::Coin));
            m_hud.AddLine(buf);
            // 必要なら：残アイテム数
            swprintf_s(buf, L"Coin (remain): %d", m_items.Remaining(ItemType::Coin));
            m_hud.AddLine(buf);

            m_hud.Render(); // 左上
        }

        // 画面中央のタイトル表示（必要なシーンだけ）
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
            // 指定がないため表示なし（必要なら m_hud.RenderCentered(L"SELECT");）
            break;
        default:
            break;
        }

        // 3D は描かない（プレイヤー・オブジェクト更新/描画スキップ）
        m_swapChain->Present(1, 0);
        return;
    }

    // ここからPlayのみ：従来どおりプレイヤー/カメラ更新＋3D描画 ---

    // 5) プレイヤー更新（移動・ジャンプ・接地）
    m_player.Update(m_input, m_camera, m_physics, dt);

    // 6) カメラ更新（TPS Orbit を優先）
    auto playerPos = m_player.Position();
    m_camera.UpdateOrbitMouse(m_input, &m_physics, playerPos);

    // 6.5) アイテム更新（回転・Pickup）
    if (m_items.Update(m_player, dt)) {
        // 取得があったフレーム：トースト表示
        m_pickupToastTimer = 1.0;                   // 1秒表示
        m_pickupToastText = L"GET: Coin!";          // 今は Coin 固定。拡張時は種別名にする
    }

    // 6.6) 敵更新：当たり→ダメージ→無敵
    if (m_enemies.Update(m_player, dt)) {
        // ダメージが入ったフレームだけ
        m_damageToastTimer = 0.7;
        m_damageToastText = L"HIT!";
    }

    // 7') シーン演出（回転/拡大/移動）を全オブジェクトに適用
    for (auto& obj : m_objects)
    {
        Model* mdl = obj.GetModel();
        if (!mdl) continue;

        const std::wstring& tag = obj.GetTag();
        const bool isItem = !tag.empty() && tag.rfind(L"Item", 0) == 0;
        if (isItem) {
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

        // 拡大（下限クランプ）
        if (gst.scaleEnable[0]) acc.scale.x = std::max(kMinScale, acc.scale.x + static_cast<float>(gst.scaleRate3[0] * dt));
        if (gst.scaleEnable[1]) acc.scale.y = std::max(kMinScale, acc.scale.y + static_cast<float>(gst.scaleRate3[1] * dt));
        if (gst.scaleEnable[2]) acc.scale.z = std::max(kMinScale, acc.scale.z + static_cast<float>(gst.scaleRate3[2] * dt));

        // 平行移動（ワールド座標で直接）
        DirectX::XMFLOAT3 p = mdl->GetPosition();
        if (gst.moveEnable[0]) p.x += static_cast<float>(gst.moveSpeed3[0] * dt);
        if (gst.moveEnable[1]) p.y += static_cast<float>(gst.moveSpeed3[1] * dt);
        if (gst.moveEnable[2]) p.z += static_cast<float>(gst.moveSpeed3[2] * dt);
        mdl->SetPosition(p);

        // 累積した回転・スケールを適用
        mdl->SetRotationEuler(acc.rotDeg);
        mdl->SetScale(acc.scale);
    }

    // HUD 左上（FPS等）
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
        swprintf_s(buf, L"Coin: %d", m_inventory.Count(ItemType::Coin));
        m_hud.AddLine(buf);

        // 必要なら：残アイテム数
        swprintf_s(buf, L"Coin (remain): %d", m_items.Remaining(ItemType::Coin));
        m_hud.AddLine(buf);

        // HP 表示
        std::wstring hpBar = L"HP: ";
        for (int i = 0; i < m_player.HP(); ++i) hpBar += L"♥";
        m_hud.AddLine(hpBar);

        m_hud.Render();
    }

    if (m_pickupToastTimer > 0.0) {
        m_hud.RenderCentered(m_pickupToastText, /*scale*/0.08f, /*bold*/true);
        m_pickupToastTimer -= dt;
    }

    if (m_damageToastTimer > 0.0) {
        m_hud.RenderCentered(m_damageToastText, 0.10f, true);
        m_damageToastTimer -= dt;
    }

    if (m_player.HP() <= 0 && cur == GameSceneID::Play) {
        m_game.Scene().SwitchTo(GameSceneID::GameOver);
    }

    // 8) 3D描画
    for (auto& obj : m_objects)
    {
        // 点滅判定
        const std::wstring& tag = obj.GetTag();
        const bool isPlayer = (!tag.empty() && tag == L"Player");
        if (isPlayer && m_player.IsInvincible())
        {
            const float t = m_player.InvulnRemaining();
            const float period = 0.10f;           // 点滅時間0.1秒
            const float half = period * 0.5f;
            const float phase = std::fmod(t, period);
            const bool visible = (phase < half);
            if (!visible) {
                // このフレームは描かない
                continue;
            }
        }

        obj.Update(m_input, static_cast<float>(dt));
        obj.Render(m_context, m_camera);
    }

    // 9) 表示
    m_swapChain->Present(1, 0);
}

void Direct3D::Clear()
{
    // Model 後始末
    m_modelFBX.Release();
    m_objects.clear();

    // 共有リソース後始末
    m_textures.Release();
    m_shaderBasic.Release();
    m_cb.Release();
    m_states.Release();

    // D3D11 後始末
    if (m_rtv) { m_rtv->Release();       m_rtv = nullptr; }
    if (m_swapChain) { m_swapChain->Release(); m_swapChain = nullptr; }
    if (m_context) { m_context->Release();   m_context = nullptr; }
    if (m_device) { m_device->Release();    m_device = nullptr; }
    if (m_dsv) { m_dsv->Release();       m_dsv = nullptr; }
    if (m_depthTex) { m_depthTex->Release();  m_depthTex = nullptr; }

    if (m_vbFSQ) { m_vbFSQ->Release(); m_vbFSQ = nullptr; }
    if (m_ibFSQ) { m_ibFSQ->Release(); m_ibFSQ = nullptr; }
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

struct FSQVertex { float x, y, z; float u, v; };

bool Direct3D::CreateFullScreenQuad()
{
    // クリップ空間 [-1,+1] の全面、左上(0,0)・右下(1,1)のUV
    FSQVertex verts[4] = {
        { -1.f, -1.f, 0.f, 0.f, 1.f }, // 左下
        { -1.f,  1.f, 0.f, 0.f, 0.f }, // 左上
        {  1.f, -1.f, 0.f, 1.f, 1.f }, // 右下
        {  1.f,  1.f, 0.f, 1.f, 0.f }, // 右上
    };
    uint16_t idx[6] = { 0,1,2, 2,1,3 };

    // VB
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(verts);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit{ verts, 0, 0 };
    if (FAILED(m_device->CreateBuffer(&vbd, &vinit, &m_vbFSQ))) return false;

    // IB
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(idx);
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA iinit{ idx, 0, 0 };
    if (FAILED(m_device->CreateBuffer(&ibd, &iinit, &m_ibFSQ))) return false;

    return true;
}

bool Direct3D::InitEngineObjects()
{
    // シェーダ（BasicShader.hlsl の VSTex/PSTex を ShaderProgram で）
    if (!m_shaderBasic.Initialize(m_device, L"Shader\\BasicShader.hlsl",
        ShaderProgram::ShaderType::BasicTextured)) return false;

    // b0（WVP + World）
    if (!m_cb.Initialize(m_device)) return false;

    // テクスチャ群の読み込み
    {
        m_textures.Release();
        if (!m_textures.Initialize (m_device, L"Assets\\Dirt.png"))      return false;
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_2.png"))  return false;
        if (!m_textures.AddFromFile(m_device, L"Assets\\Stone_1.png"))  return false; // idx=2
        if (!m_textures.AddFromFile(m_device, L"Assets\\Water.png"))    return false; // idx=3
        if (!m_textures.AddFromFile(m_device, L"Assets\\Grass.png"))    return false; // idx=4
        if (!m_textures.AddFromFile(m_device, L"Assets\\10YEN.png"))    return false; // idx=5

        // フルスクリーン用
        if (!m_shaderFSQ.Initialize(m_device, L"Shader\\FullscreenBG.hlsl",
            ShaderProgram::ShaderType::Fullscreen)) return false;

        // 既存のテクスチャ群読込の続きに、Select 背景を追加
        if (!m_textures.AddFromFile(m_device, L"Assets\\Default_b.png")) return false;
        m_texSelectBG = m_textures.Count() - 1;

    }

    // Camera
    if (!m_camera.Initialize(Aspect())) return false;

    // 物理の初期化
    m_physics.Initialize();

    // AssetSpawner（登録）
    m_spawner = std::make_unique<AssetSpawner>(m_device, &m_shaderBasic, &m_cb, &m_textures, &m_objects);
    m_spawner->Register(L"Player", AssetSpawner::FbxAssetDesc{ L"Assets\\player_model.fbx", /*texIndex*/3 });
    m_spawner->Register(L"Ground", AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/1 });
    m_spawner->Register(L"Crate" , AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/2 });
    m_spawner->Register(L"Coin"  , AssetSpawner::FbxAssetDesc{ L"Assets\\10Yen.fbx",        /*texIndex*/5 });
    m_spawner->Register(L"Enemy", AssetSpawner::FbxAssetDesc{ L"Assets\\Enemy.fbx",         /*texIndex*/2 });

    //    地面用ブロック（見た目=当たり）：例として原点付近に 1m 立方体を配置
    //    以前の AddStaticAABB({-0.5,-0.5,0.0},{0.5,0.5,1.0}) は削除！
    //    代わりにメッシュからワールド AABB を自動登録します。
    if (m_spawner)
    {
        // CSVからステージ配置を読み込む
        std::vector<StageItem> items;
        if (StageCSV::Load(L"Assets\\Stage\\stage01.csv", items))
        {
            for (const auto& it : items)
            {
                // 登録済みkeyかどうかは Spawn側でも弾かれるが、ここで弾いてもOK
                // if (!m_spawner->Has(it.key)) continue;
                
                // 障害物としてPhysicsにAABB登録する（見た目一致）
                if (!it.collider) continue;
                m_spawner->SpawnObstacleFromModelBounds(
                    it.key, it.pos, &m_physics, it.scale, it.rotDeg, it.layer, it.tag);
            }
            // アイテム生成
            m_items.Initialize(m_spawner.get(), &m_inventory);
            m_items.SpawnFromCSV(items);

            // 敵生成
            m_enemies.Initialize(m_spawner.get());
            m_enemies.SpawnFromCSV(items);
        }
        else
        {
            // 読めなかった場合のフォールバック（何も置かない or 従来の手置き）
            OutputDebugStringW(L"[StageCSV] Failed to load Assets\\Stage\\stage00.csv\n");
        }

    }

    // ===========================
    // プレイヤーのスポーン（床の上）
    // ===========================
    const PlayerSpawnConfig& cfg = m_game.PlayerSpawn();

    // まずは仮スポーン（Yは高めにしておく）
    DirectX::XMFLOAT3 tempSpawn = cfg.position;
    tempSpawn.y = cfg.position.y + 5.0f;

    if (auto* pObj = m_spawner->SpawnFBX(L"Player", tempSpawn, cfg.scale, 0, L"Player"))
    {
        if (Model* mdl = pObj->GetModel())
            mdl->SetRotationEuler({ 0.0f, cfg.yawDeg, 0.0f });

        m_player.Attach(pObj);

        // 固定値をやめて、モデルのローカルAABBからカプセルを自動設定
        // これで「頭当たり判定が見た目より大きくてくぐれない」問題を潰す
        m_player.FitCapsuleToModel(/*padding*/0.06f, /*maxRadius*/0.35f);

        // 確定したカプセルで床の上に中心を置き直す
        const float r = m_player.Radius();
        const float hh = m_player.HalfHeight();

        DirectX::XMFLOAT3 physSpawn = cfg.position;

        // そのXZ直下で「最も高い床面(topY)」を探す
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
            // カプセル中心を床の上へ（少し余裕）
            physSpawn.y = bestTopY + (hh + r) + 0.05f;
        }
        else
        {
            // 床が見つからない場合は高め
            physSpawn.y = cfg.position.y + 5.0f;
        }

        m_player.SetMaxHP(3);
        m_player.SetInvulnDuration(1.5f);
        m_player.SetMoveSpeed(4.0f);
        m_player.SetJumpSpeed(6.0f);
        m_player.Reset();

        // 最終確定（モデル原点は Player 側が自動補正）
        m_player.SetPhysicsPosition(physSpawn);
    }

    return true;
}

bool Direct3D::RebuildPlayWorld()
{
    // 1) まず全ての「ワールド依存」状態を掃除
    m_objects.clear();               // GameObject（描画単位）
    m_objAccum.clear();              // 7') の累積テーブル
    m_physics.Initialize();          // AABB 全消去
    m_items.Clear();                 // アイテム内部クリア（スポーン済みフラグ等も）
    m_enemies.Initialize(m_spawner.get()); // 敵は後で再スポーンするため Initialize のみ

    // AssetSpawner の Model プールを作り直してメモリも解放したい場合は reset→new
    // （テクスチャ/シェーダは再利用）
    m_spawner.reset();
    m_spawner = std::make_unique<AssetSpawner>(m_device, &m_shaderBasic, &m_cb, &m_textures, &m_objects);

    // 2) アセット再登録（Playで使うものだけ。既存と同様）
    m_spawner->Register(L"Player", AssetSpawner::FbxAssetDesc{ L"Assets\\player_model.fbx", /*texIndex*/3 });
    m_spawner->Register(L"Ground", AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/1 });
    m_spawner->Register(L"Crate", AssetSpawner::FbxAssetDesc{ L"Assets\\model.fbx",        /*texIndex*/2 });
    m_spawner->Register(L"Coin", AssetSpawner::FbxAssetDesc{ L"Assets\\Coin.fbx",         /*texIndex*/4 });
    m_spawner->Register(L"Enemy", AssetSpawner::FbxAssetDesc{ L"Assets\\Enemy.fbx",        /*texIndex*/2 });

    // 3) CSV 再読み込み → collider==true のみ障害物／アイテム＆敵は各Managerへ
    std::vector<StageItem> stage;
    if (StageCSV::Load(L"Assets\\Stage\\stage01.csv", stage)) {
        for (const auto& it : stage) {
            if (!it.collider) continue;
            m_spawner->SpawnObstacleFromModelBounds(it.key, it.pos, &m_physics,
                it.scale, it.rotDeg, it.layer, it.tag);
        }
        // アイテム（一本化）
        m_items.Initialize(m_spawner.get(), &m_inventory);
        m_items.SpawnFromCSV(stage);

        // 敵（一本化）
        m_enemies.Initialize(m_spawner.get());
        m_enemies.SpawnFromCSV(stage);
    }
    else {
        OutputDebugStringW(L"[Rebuild] CSV load failed.\n");
        return false;
    }

    // 4) プレイヤーの再スポーン（HP/無敵/ノックバック状態の初期化）
    const PlayerSpawnConfig& cfg = m_game.PlayerSpawn();

    DirectX::XMFLOAT3 tempSpawn = cfg.position;
    tempSpawn.y = cfg.position.y + 5.0f;
    if (auto* pObj = m_spawner->SpawnFBX(L"Player", tempSpawn, cfg.scale, 0, L"Player")) {
        if (Model* mdl = pObj->GetModel())
            mdl->SetRotationEuler({ 0.0f, cfg.yawDeg, 0.0f });

        m_player.Attach(pObj);
        m_player.FitCapsuleToModel(0.06f, 0.35f);

        // HP と無敵・ノックバック を初期化
        m_player.SetMaxHP(3);
        m_player.SetInvulnDuration(1.5f);
        m_player.Reset();                         // 速度・接地判定などの内部状態を初期化
        // ノックバックは Reset() 内にまとめたいなら Player::Reset() でゼロ化しておく

        // 床上へ配置
        const float r = m_player.Radius();
        const float hh = m_player.HalfHeight();
        DirectX::XMFLOAT3 physSpawn = cfg.position;
        float bestTopY = -FLT_MAX;
        for (const auto& box : m_physics.StaticAABBs()) {
            if (physSpawn.x + r < box.min.x) continue;
            if (physSpawn.x - r > box.max.x) continue;
            if (physSpawn.z + r < box.min.z) continue;
            if (physSpawn.z - r > box.max.z) continue;
            bestTopY = std::max(bestTopY, box.max.y);
        }
        physSpawn.y = (bestTopY > -FLT_MAX / 2.0f) ? (bestTopY + (hh + r) + 0.05f) : (cfg.position.y + 5.0f);
        m_player.SetPhysicsPosition(physSpawn);
    }

    // 5) カメラも初期位置に寄せる（任意）
    m_camera.SetPosition({ 0.0f, 1.0f, -4.0f });
    m_camera.SetYawPitch(0.0f, DirectX::XMConvertToRadians(15.0f));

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

    if (!CreateRenderTarget()) return false;
    if (!CreateDepthStencil()) return false;
    SetViewport();

    // アスペクトのみ更新
    m_camera.Initialize(Aspect()); // 透視投影の aspect を更新

    return true;
}
