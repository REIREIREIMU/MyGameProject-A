#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <memory>

#include "Source/DirectX/TexShader.h"      // VS/PS/InputLayout
#include "Source/DirectX/TransformCB.h"    // b0: WVP + World 定数バッファ
#include "Source/DirectX/Texture.h"        // 画像読み込み + SRV/Sampler
#include "Source/DirectX/Input.h"          // キーボード入力
#include "Source/DirectX/Camera.h"         // View/Proj 行列
#include "Source/DirectX/Model.h"          // Quad/FBX メッシュ描画ラッパ
#include "Source/DirectX/GameObject.h"     // Model参照＋更新/描画単位
#include "Source/DirectX/FrameTimer.h"     // 高精度タイマー
#include "Source/DirectX/SimpleHUD.h"      // UI HUD
#include "Source/DirectX/RenderStateMG.h"  // 深度/ラスタ/ブレンド
#include "Source/DirectX/PhysicsWorld.h"   // 衝突/物理

#include "Source/DirectX/SkinShader.h"     //
#include "Source/DirectX/BonesCB.h"        //
#include "Source/DirectX/SkinnedModel.h"   //
#include "Source/DirectX/Animator.h"       //

// 入力とカメラ制御の責務分離（統合版）
#include "Source/DirectX/CameraController.h" // Free/Orbit を統合

//　ゲーム側
#include "Source/Game/GameApp.h"
//（Title / Select / Play / Clear / GameOver）
#include "Source/Game/GameSceneID.h"

#include "Source/Game/FbxAssetRegistry.h"
#include "Source/Game/ModelFactory.h"
#include "Source/Game/Spawner.h"
#include "Source/Game/Player.h"
#include "Source/Game/Gravity.h"

//==================================================
// Direct3D
// 役割：D3D11の初期化/フレーム描画/後始末
// ・Initialize：デバイス/スワップチェイン/RTV/DSV/シェーダ/テクスチャ/
//               入力/カメラ/シーン/モデル初期化
// ・RenderFrame：入力→シーン更新→クリア→カメラ更新→描画→Present
// ・Resize：RTV/DSV/Viewport再作成＋カメラのAspect更新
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
    // D3D11 コア
    HWND m_hWnd = nullptr;
    int m_width = 1080;
    int m_height = 720;
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_rtv = nullptr;

    // 深度ステンシル
    ID3D11Texture2D* m_depthTex = nullptr;
    ID3D11DepthStencilView* m_dsv = nullptr;

    // エンジン要素
    Texture     m_textures;
    TexShader   m_texShader;  // BasicShader.hlsl VSTex/PSTex
    TransformCB m_cb;         // b0: WVP+World を送る
    Input       m_input;
    Camera      m_camera;
    FrameTimer  m_timer;
    SimpleHUD   m_hud;
    SkinShader  m_skin;
    BonesCB     m_bones;
    SkinnedModel m_skinned;
    Animator    m_anime;
    PhysicsWorld m_physics;
    RenderStateMG m_states;

    // モデル
    Model m_modelQuad; // Quad（テクスチャ付き）
    Model m_modelFBX;  // FBX（pos+uv）

    // GameObject 群（更新/描画の単位）
    std::vector<GameObject> m_objects;

    // シーン用（既存）
    int Image;

    GameApp m_game;   // ゲーム側シーン管理（Title/Select/Play/Clear/GameOver）

    // カメラ制御（統合）
    CameraController m_camCtl;

    // FBX資産管理/生成/スポーン/プレイヤー
    FbxAssetRegistry                    m_fbxReg;
    std::unique_ptr<ModelFactory>       m_mdlFactory;
    std::unique_ptr<Spawner>            m_spawner;
    Player                              m_player;

    // D3D の初期化補助
    bool CreateDeviceAndSwapChain();
    bool CreateRenderTarget();
    void SetViewport();

    // DSV 作成ヘルパー
    bool CreateDepthStencil();

    // シェーダ/CB/テクスチャ/モデルの初期化
    bool InitEngineObjects();

    // アスペクト比
    float Aspect() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }

    struct TransformAccum {
        DirectX::XMFLOAT3 rotDeg{ 0.0f, 0.0f, 0.0f }; // Euler度
        DirectX::XMFLOAT3 scale{ 1.0f, 1.0f, 1.0f }; // 単純スケール
    };
    std::unordered_map<GameObject*, TransformAccum> m_objAccum;

    static constexpr float kMinScale = 0.001f; // 縮退防止
};
