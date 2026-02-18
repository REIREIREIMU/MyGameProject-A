#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <memory>

#include "Source/DirectX/ShaderProgram.h" // 統合シェーダ
#include "Source/DirectX/TransformCB.h"   // b0: WVP + World
#include "Source/DirectX/Texture.h"       // SRV/Sampler 管理
#include "Source/DirectX/Input.h"         // 入力
#include "Source/DirectX/Camera.h"        // View/Proj
#include "Source/DirectX/Model.h"         // FBX モデル
#include "Source/DirectX/GameObject.h"    // 描画単位
#include "Source/DirectX/FrameTimer.h"    // 高精度タイマー
#include "Source/DirectX/SimpleHUD.h"     // GDI HUD
#include "Source/DirectX/RenderStateMG.h" // ステート群
#include "Source/DirectX/PhysicsWorld.h"  // 簡易物理
#include "Source/DirectX/Animator.h"      // 予備（将来スキン再生用）

// Game 側
#include "Source/Game/GameApp.h"
#include "Source/Game/GameSceneID.h"
#include "Source/Game/AssetSpawner.h"     // 三役集約
#include "Source/Game/Player.h"
#include "Source/Game/Gravity.h"
#include "Source/Game/ItemManager.h"
#include "Source/Game/Enemy.h" 

//==================================================
// Direct3D
// 役割：D3D11 の初期化/フレーム描画/後始末
// 変更点：
//  - Shader は ShaderProgram に一本化
//  - Model は FBX 専用（SkinnedModel は撤去）
//  - 資産生成は AssetSpawner に集約
//  - 既報：Camera は自前で Orbit/Free を持つ、BonesCB/Quad は撤去済み
//==================================================
class Direct3D
{
public:
    Direct3D() = default;
    ~Direct3D() { Clear(); }

    bool Initialize(HWND hWnd, int width = 1080, int height = 720);
    void RenderFrame();
    void Clear();
    bool Resize(UINT width, UINT height);

    void OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam)
    {
        m_input.OnMouseMessage(msg, wParam, lParam);
    }

    GameApp& SceneApp() { return m_game; }

private:
    // --- D3D11 コア ---
    HWND m_hWnd = nullptr;
    int  m_width = 1080;
    int  m_height = 720;
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_rtv = nullptr;

    ID3D11Buffer* m_vbFSQ = nullptr;
    ID3D11Buffer* m_ibFSQ = nullptr;

    // 深度ステンシル
    ID3D11Texture2D* m_depthTex = nullptr;
    ID3D11DepthStencilView* m_dsv = nullptr;

    // エンジン要素
    Texture       m_textures;
    ShaderProgram m_shaderBasic;  // BasicShader.hlsl（VSTex/PSTex）
    TransformCB   m_cb;           // b0: WVP + World
    Input         m_input;
    Camera        m_camera;
    FrameTimer    m_timer;
    SimpleHUD     m_hud;
    PhysicsWorld  m_physics;
    RenderStateMG m_states;
    ShaderProgram m_shaderFSQ;    // 背景用
    Inventory     m_inventory;
    ItemManager   m_items;
    double        m_pickupToastTimer = 0.0; // 取得トースト表示用
    std::wstring  m_pickupToastText;        // 例: "GET: Coin!"

    // モデル（FBX のみ）
    Model m_modelFBX;

    // GameObject 群
    std::vector<GameObject> m_objects;

    // シーン
    int     Image = 0;
    GameApp m_game;
    GameSceneID m_prevScene{ GameSceneID::Title };

    int m_texSelectBG = -1;

    // 資産登録・生成（集約）
    std::unique_ptr<AssetSpawner> m_spawner;
    Player                        m_player;
    Enemy m_enemies;                   // 敵管理
    double m_damageToastTimer = 0.0;   // ダメージトースト
    std::wstring m_damageToastText;    // "HIT!" など

    // D3D 初期化ヘルパ
    bool CreateDeviceAndSwapChain();
    bool CreateRenderTarget();
    void SetViewport();
    bool CreateDepthStencil();
    bool CreateFullScreenQuad();

    // シェーダ/CB/テクスチャ/モデル等の初期化
    bool InitEngineObjects();

    // アスペクト比
    float Aspect() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }

    // 累積 Transform（シーンの演出を全オブジェクトへ）
    struct TransformAccum {
        DirectX::XMFLOAT3 rotDeg{ 0.0f, 0.0f, 0.0f };
        DirectX::XMFLOAT3 scale{ 1.0f, 1.0f, 1.0f };
    };
    std::unordered_map<GameObject*, TransformAccum> m_objAccum;
    static constexpr float kMinScale = 0.001f; // 縮退防止

    // Play のワールドを作り直す
    bool RebuildPlayWorld();
};
