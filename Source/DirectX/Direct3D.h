#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include "Source/DirectX/TexShader.h"       // シェーダ（VS/PS/InputLayout）
#include "Source/DirectX/TransformCB.h"     // b0: WVP 定数バッファ
#include "Source/DirectX/Texture.h"         // 画像読み込み（WIC）＋SRV/Sampler管理
#include "Source/DirectX/Input.h"           // キーボード入力（GetKeyboardState）
#include "Source/DirectX/Camera.h"          // View/Proj 行列の計算
#include "Source/DirectX/SceneManager.h"    // 背景色・回転・シーン遷移管理
#include "Source/DirectX/Model.h"           // Quad/FBX メッシュ描画ラッパ
#include "Source/DirectX/GameObject.h"      // Model参照＋更新/描画単位
#include "Source/DirectX/FrameTimer.h"      // 高精度タイマー

// 入力とカメラ制御の責務分離
#include "Source/DirectX/CameraController.h"   // 入力からカメラを更新

//==================================================
// Direct3D
// 役割：D3D11の初期化／フレーム描画／後始末
// ・Initialize：デバイス/スワップチェイン/RTV/シェーダ/テクスチャ/入力/カメラ/モデル初期化
// ・RenderFrame：入力→シーン更新→クリア→カメラ更新→テクスチャ切替→描画→Present
// ・Clear：全リソース解放
//==================================================
class Direct3D
{
public:
    Direct3D() = default;
    ~Direct3D() { Clear(); }

    // 初期化（デバイス/スワップチェイン/RTV、シェーダ、テクスチャ、カメラ 等）
    bool Initialize(HWND hWnd, int width = 1080, int height = 720);

    // 毎フレーム描画
    void RenderFrame();

    // 後始末
    void Clear();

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
    ID3D11Texture2D* m_depthTex = nullptr;      // DepthStencil テクスチャ
    ID3D11DepthStencilView* m_dsv = nullptr;    // DepthStencil View

    // エンジン要素
    Texture      m_textures;    // 複数SRV/Sampler管理＋アクティブ切替
    TexShader    m_texShader;   // BasicShader.hlsl対応（VSTex/PSTex）
    TransformCB  m_cb;          // b0: 転置済みWVPを送る定数バッファ
    Input        m_input;       // キーボード入力
    Camera       m_camera;      // View/Proj 行列
    SceneManager m_scene;       // 背景色・回転・遷移
    FrameTimer   m_timer;       // フレームタイマー

    // モデル
    Model m_modelQuad;          // Quadメッシュ（テクスチャ付き）
    Model m_modelFBX;           // FBXメッシュ（pos+uv）

    // GameObject群（更新/描画の単位）
    std::vector<GameObject> m_objects;

    // シーン用（既存）
    float m_angle = 0.0f;       // シーン回転角（未使用だが保持）
    int   m_texIdxTitle = 0;    // Title用テクスチャ index
    int   m_texIdxGame = 1;    // Game用テクスチャ index

    // CameraController（入力→カメラ更新係）
    CameraController m_camCtl;

    // D3Dの初期化補助
    bool CreateDeviceAndSwapChain();
    bool CreateRenderTarget();
    void SetViewport();

    // DSV 作成ヘルパー
    bool CreateDepthStencil();                       // Depth/Stencil 作成

    // シェーダ／CB／テクスチャ／モデルの初期化
    bool InitEngineObjects();

    // アスペクト比取得
    float Aspect() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }
};
