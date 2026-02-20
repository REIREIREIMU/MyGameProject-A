#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <list>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <memory>

#include "Source/DirectX/ShaderProgram.h"   // 統合シェーダ
#include "Source/DirectX/TransformCB.h"     // b0: WVP + World
#include "Source/DirectX/Texture.h"         // SRV/Sampler 管理
#include "Source/DirectX/Input.h"           // 入力
#include "Source/DirectX/Camera.h"          // View/Proj
#include "Source/DirectX/Model.h"           // FBX モデル
#include "Source/DirectX/GameObject.h"      // 描画単位
#include "Source/DirectX/FrameTimer.h"      // 高精度タイマー
#include "Source/DirectX/SimpleHUD.h"       // GDI HUD
#include "Source/DirectX/RenderStateMG.h"   // ステート群
#include "Source/DirectX/PhysicsWorld.h"    // 簡易物理
#include "Source/DirectX/Animator.h"        // 予備（未使用）
#include "Source/DirectX/FBX.h"             // 参照だけ

// Game 側
#include "Source/Game/GameApp.h"
#include "Source/Game/GameSceneID.h"
#include "Source/Game/AssetSpawner.h"     // 三役集約
#include "Source/Game/Player.h"
#include "Source/Game/StageCSV.h"
#include "Source/Game/ItemManager.h"
#include "Source/Game/Enemy.h"
#include "Source/Game/Goal.h"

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

    // 深度ステンシル
    ID3D11Texture2D* m_depthTex = nullptr;
    ID3D11DepthStencilView* m_dsv = nullptr;
    ID3D11DepthStencilState* m_dssNoDepth = nullptr; // 深度無効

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

    // GameObject 群
    std::list<GameObject> m_objects;

    // Scene
    GameApp m_game;
    int     m_texSelectBG = -1;      // Select 背景テクスチャ index
    int     m_texPlayBG   = -1;      // Play   背景テクスチャ index

    // 資産生成
    std::unique_ptr<AssetSpawner> m_spawner;

    // ゲームオブジェクト
    Inventory    m_inventory;        // ItemManager.h 内の統合クラス
    Player       m_player;           // プレイヤー
    ItemManager  m_items;            // アイテム
    Enemy        m_enemies;          // 敵
    Goal         m_goals;            // ゴール

    // クリア条件（CSVになんも指定がなかった時用）
    int m_goalRequiredCoinsDefault = 3;

    // HUD管理
    double       m_pickupToastTimer = 0.0;
    std::wstring m_pickupToastText;
    double       m_damageToastTimer = 0.0;
    std::wstring m_damageToastText;
    double       m_goalToastTimer = 0.0;
    std::wstring m_goalToastText;

    // 軽量リセット用
    std::vector<StageItem> m_stageRows;         // CSV キャッシュ
    bool        m_playNeedsRespawn = false;     // Play再入場時に再スポーンが必要
    GameSceneID m_prevScene{ GameSceneID::Title };

    // D3D 初期化ヘルパ
    bool CreateDeviceAndSwapChain();
    bool CreateRenderTarget();
    void SetViewport();
    bool CreateDepthStencil();
    bool CreateFullScreenQuad();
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

    void BeginPlayResetLight();          // Play 離脱時：ランタイム掃除のみ（再スポーンはしない）
    bool RespawnPlayActors();            // Play 入場時：キャッシュから再スポーン
    void DrawPlayBackground(ID3D11DeviceContext* ctx, ShaderProgram& fsqShader, 
                            TransformCB& cb, Texture& textures, int texIndex, 
                            ID3D11DepthStencilState* dssNoDepth);
};
