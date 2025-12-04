#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>

#include "Source/DirectX/TexShader.h"     //シェーダ（VS/PS と InputLayout）
#include "Source/DirectX/TransformCB.h"   //WVP を VS b0 に送る定数バッファ
#include "Source/DirectX/Texture.h"       //画像読み込み（WIC）と SRV/Sampler 管理
#include "Source/DirectX/Input.h"         //キーボード入力
#include "Source/DirectX/Camera.h"        //View/Proj 行列の計算
#include "Source/DirectX/SceneManager.h"  //背景色と回転速度などのシーン状態
#include "Source/DirectX/Model.h"         //Quad / FBX を包むモデル描画ラッパ
#include "Source/DirectX/GameObject.h"    //モデル参照＋更新＋描画の単位

class Direct3D
{
public:
    Direct3D() = default;
    ~Direct3D() { Clear(); }

    //初期化（デバイス/スワップチェイン/RTV、シェーダ、テクスチャ、カメラ等）
    bool Initialize(HWND hWnd, int width = 1080, int height = 720);

    //毎フレーム描画（入力更新、シーン更新、背景クリア、モデル描画、Present）
    void RenderFrame();

    //後始末（全リソース解放）
    void Clear();

private:
    //D3D11 コア
    HWND                  m_hWnd = nullptr;
    int                   m_width = 1080;
    int                   m_height = 720;
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_rtv = nullptr;
   
    //エンジン構成要素
    Texture       m_textures;
    TexShader     m_texShader;
    TransformCB   m_cb;
    Input         m_input;
    Camera        m_camera;
    SceneManager  m_scene;

    //モデル（Model ラッパ）
    Model         m_modelQuad;
    Model         m_modelFBX;

    //GameObjectの配列
    std::vector<GameObject> m_objects;

    float m_angle = 0.0f;        //シーン用回転角
    int   m_texIdxTitle = 0;     //Title シーンのテクスチャ index
    int   m_texIdxGame = 1;      //Game  シーンのテクスチャ index

    //D3D デバイス作成／RTV 設定／ビューポート
    bool CreateDeviceAndSwapChain();
    bool CreateRenderTarget();
    void SetViewport();

    //シェーダ／CB／テクスチャ／モデルの初期化
    bool InitEngineObjects();

    //ウィンドウサイズを使ったアスペクトを返す
    float Aspect() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }
};
