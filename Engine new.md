**//Source/DirectX/Animator.h**

\#pragma once

\#include <DirectXMath.h>

\#include <vector>

//==================================================

// Animator

// 役割：アニメーション時間管理とボーン行列配列の生成（最小）

// ・実装簡略化：単一クリップ、ループ再生、線形補間

// ・FBX取り込みの詳細は将来拡張（ここでは行列配列を外部から供給でもOK）

//==================================================

class Animator

{

public:

&nbsp;   Animator() = default;



&nbsp;   void Reset(int boneCount) { m\_boneCount = boneCount; m\_time = 0.0f; }

&nbsp;   void Tick(float dt) { m\_time += dt; } // ループ前提なら time をモジュロ処理



&nbsp;   const DirectX::XMMATRIX\* GetBoneMatrices() const { return m\_mats.data(); }

&nbsp;   int  GetBoneCount() const { return m\_boneCount; }



&nbsp;   // 実装時：クリップ/キーフレームから m\_mats を更新

&nbsp;   void SetMatrices(const std::vector<DirectX::XMMATRIX>\& mats)

&nbsp;   {

&nbsp;       m\_mats = mats; m\_boneCount = (int)mats.size();

&nbsp;   }



private:

&nbsp;   float m\_time = 0.0f;

&nbsp;   int   m\_boneCount = 0;

&nbsp;   std::vector<DirectX::XMMATRIX> m\_mats;

};





**//Source/DirectX/Camera.cpp**

\#include "Source/DirectX/Camera.h"

\#include "Source/DirectX/Input.h"

\#include "Source/DirectX/PhysicsWorld.h"

\#include <DirectXMath.h>

using namespace DirectX;



bool Camera::Initialize(float aspect, float fovDeg, float nearZ, float farZ)

{

&nbsp;   m\_aspect = aspect;

&nbsp;   m\_fov = XMConvertToRadians(fovDeg);

&nbsp;   m\_nearZ = nearZ;

&nbsp;   m\_farZ = farZ;

&nbsp;   return true;

}



XMMATRIX Camera::GetView() const

{

&nbsp;   XMMATRIX rot = XMMatrixRotationRollPitchYaw(m\_pitch, m\_yaw, 0.0f);

&nbsp;   XMVECTOR pos = XMLoadFloat3(\&m\_pos);

&nbsp;   XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);

&nbsp;   XMVECTOR target = XMVectorAdd(pos, fwd);

&nbsp;   XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);

&nbsp;   return XMMatrixLookAtLH(pos, target, up);

}



XMMATRIX Camera::GetProj() const

{

&nbsp;   return XMMatrixPerspectiveFovLH(m\_fov, m\_aspect, m\_nearZ, m\_farZ);

}



void Camera::UpdateFree(const Input\& input)

{

&nbsp;   XMMATRIX rot = XMMatrixRotationRollPitchYaw(m\_pitch, m\_yaw, 0.0f);

&nbsp;   XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);

&nbsp;   XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1, 0, 0, 0), rot);

&nbsp;   XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0, 1, 0, 0), rot);

&nbsp;   XMVECTOR pos = XMLoadFloat3(\&m\_pos);



&nbsp;   const float moveStep = MoveStep();

&nbsp;   const float rotStep = RotateStep();



&nbsp;   if (input.IsKey('W')) pos = XMVectorAdd(pos, XMVectorScale(fwd, moveStep));

&nbsp;   if (input.IsKey('S')) pos = XMVectorAdd(pos, XMVectorScale(fwd, -moveStep));

&nbsp;   if (input.IsKey('D')) pos = XMVectorAdd(pos, XMVectorScale(right, moveStep));

&nbsp;   if (input.IsKey('A')) pos = XMVectorAdd(pos, XMVectorScale(right, -moveStep));

&nbsp;   if (input.IsKey('E')) pos = XMVectorAdd(pos, XMVectorScale(up, moveStep));

&nbsp;   if (input.IsKey('Q')) pos = XMVectorAdd(pos, XMVectorScale(up, -moveStep));



&nbsp;   if (input.IsKey(VK\_RIGHT)) m\_yaw += rotStep;

&nbsp;   if (input.IsKey(VK\_LEFT))  m\_yaw -= rotStep;

&nbsp;   if (input.IsKey(VK\_DOWN))  m\_pitch += rotStep;

&nbsp;   if (input.IsKey(VK\_UP))    m\_pitch -= rotStep;



&nbsp;   const float kPitchMax = XMConvertToRadians(89.0f);

&nbsp;   if (m\_pitch > kPitchMax) m\_pitch = kPitchMax;

&nbsp;   if (m\_pitch < -kPitchMax) m\_pitch = -kPitchMax;



&nbsp;   XMStoreFloat3(\&m\_pos, pos);

}



void Camera::UpdateOrbitMouse(const Input\& input, const PhysicsWorld\* physics, const XMFLOAT3\& targetPos)

{

&nbsp;   // ホイールで距離変更

&nbsp;   const int wheel = input.WheelDelta();

&nbsp;   if (wheel != 0)

&nbsp;   {

&nbsp;       m\_orbitDistance -= 0.2f \* (wheel / 120.0f);

&nbsp;   }



&nbsp;   // 左ドラッグで角度

&nbsp;   if (input.IsMouse(Input::MouseButton::Left))

&nbsp;   {

&nbsp;       POINT d = input.MouseDelta();

&nbsp;       const float sensYaw = RotateStep();

&nbsp;       const float sensPitch = RotateStep();

&nbsp;       m\_orbitYaw += sensYaw \* (d.x \* 0.2f);

&nbsp;       m\_orbitPitch += sensPitch \* (d.y \* 0.2f);

&nbsp;   }



&nbsp;   // クランプ

&nbsp;   m\_orbitDistance = (std::max)(m\_orbitMin, (std::min)(m\_orbitMax, m\_orbitDistance));

&nbsp;   m\_orbitPitch = (std::max)(m\_orbitPitchMin, (std::min)(m\_orbitPitchMax, m\_orbitPitch));



&nbsp;   // ターゲット基準の向き

&nbsp;   XMMATRIX rot = XMMatrixRotationRollPitchYaw(m\_orbitPitch, m\_orbitYaw, 0.0f);

&nbsp;   XMVECTOR fwd = XMVector3TransformNormal(XMVectorSet(0, 0, 1, 0), rot);

&nbsp;   XMVECTOR tgt = XMVectorSet(targetPos.x, targetPos.y + m\_orbitHeight, targetPos.z, 1);



&nbsp;   // 望遠位置

&nbsp;   XMVECTOR desiredCamPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m\_orbitDistance));



&nbsp;   // Raycast（障害物手前寄せ）は必要ならここで（現状は省略/既存互換）

&nbsp;   float hitFraction = 1.0f;

&nbsp;   if (physics)

&nbsp;   {

&nbsp;       // 既存の RaycastAABB を使った簡易手前寄せ（必要に応じて有効化）

&nbsp;       // RayHit hit = physics->RaycastAABB(tgt, desiredCamPos);

&nbsp;       // if (hit.hit) hitFraction = hit.fraction;

&nbsp;   }



&nbsp;   XMVECTOR camPos = XMVectorSubtract(tgt, XMVectorScale(fwd, m\_orbitDistance \* hitFraction));

&nbsp;   XMStoreFloat3(\&m\_pos, camPos);



&nbsp;   // 内部角度を同期（View 一貫性）

&nbsp;   m\_yaw = m\_orbitYaw;

&nbsp;   m\_pitch = m\_orbitPitch;

}





**//Source/DirectX/Camera.h**

\#pragma once

\#include <DirectXMath.h>



//==================================================

// Camera

// 役割：View/Proj 行列の生成＋カメラ操作（Free / TPS Orbit）を内包。

// 変更点：TPS の注視高さ（m\_orbitHeight）を 1.5 → 1.1 に下げる。

//==================================================

class Input;        // 前方宣言

class PhysicsWorld; // 前方宣言



class Camera

{

public:

&nbsp;   Camera() = default;

&nbsp;   ~Camera() = default;



&nbsp;   bool Initialize(float aspect, float fovDeg = 60.0f, float nearZ = 0.1f, float farZ = 100.0f);

&nbsp;   DirectX::XMMATRIX GetView() const;

&nbsp;   DirectX::XMMATRIX GetProj() const;



&nbsp;   void SetPosition(const DirectX::XMFLOAT3\& p) { m\_pos = p; }

&nbsp;   DirectX::XMFLOAT3 GetPosition() const { return m\_pos; }



&nbsp;   void SetYawPitch(float yawRad, float pitchRad) { m\_yaw = yawRad; m\_pitch = pitchRad; }



&nbsp;   void SetMoveSpeed(float s) { m\_moveSpeed = s; }

&nbsp;   void SetRotateSpeed(float s) { m\_rotateSpeed = s; }

&nbsp;   float MoveSpeed()   const { return m\_moveSpeed; }

&nbsp;   float RotateSpeed() const { return m\_rotateSpeed; }

&nbsp;   float MoveStep()    const { return m\_moveStep; }

&nbsp;   float RotateStep()  const { return m\_rotateStep; }



&nbsp;   void SetAspect(float a) { m\_aspect = a; }



&nbsp;   // 操作

&nbsp;   void UpdateFree(const Input\& input);

&nbsp;   void UpdateOrbitMouse(const Input\& input, const PhysicsWorld\* physics, const DirectX::XMFLOAT3\& targetPos);



private:

&nbsp;   // 姿勢

&nbsp;   float m\_yaw = 0.0f;

&nbsp;   float m\_pitch = 0.0f;

&nbsp;   DirectX::XMFLOAT3 m\_pos{ 0.0f, 0.0f, -2.0f };



&nbsp;   // 速度・ステップ

&nbsp;   float m\_moveSpeed = 6.0f;

&nbsp;   float m\_rotateSpeed = DirectX::XMConvertToRadians(180.0f);

&nbsp;   float m\_moveStep = 0.02f;

&nbsp;   float m\_rotateStep = DirectX::XMConvertToRadians(1.5f);



&nbsp;   // 投影

&nbsp;   float m\_aspect = 1.5f;

&nbsp;   float m\_fov = DirectX::XMConvertToRadians(60.0f);

&nbsp;   float m\_nearZ = 0.1f;

&nbsp;   float m\_farZ = 100.0f;



&nbsp;   // Orbit(TPS)

&nbsp;   float m\_orbitDistance = 4.0f;

&nbsp;   float m\_orbitMin = 1.0f;

&nbsp;   float m\_orbitMax = 6.0f;

&nbsp;   float m\_orbitYaw = 0.0f;

&nbsp;   float m\_orbitPitch = DirectX::XMConvertToRadians(15.0f);

&nbsp;   float m\_orbitPitchMin = DirectX::XMConvertToRadians(-30.0f);

&nbsp;   float m\_orbitPitchMax = DirectX::XMConvertToRadians(60.0f);

&nbsp;   float m\_orbitHeight = -0.5f; // ★以前の 1.5f から少し低く

};





**//Source/DirectX/Direct3D.cpp**

\#include "Direct3D.h"

\#include <d3dcompiler.h>

\#pragma comment(lib, "d3d11.lib")

\#pragma comment(lib, "d3dcompiler.lib")

\#include <windows.h>

\#undef max

\#undef min

using namespace DirectX;



bool Direct3D::Initialize(HWND hWnd, int width, int height)

{

&nbsp;   m\_hWnd = hWnd;

&nbsp;   m\_width = width;

&nbsp;   m\_height = height;



&nbsp;   // COM 初期化（WICなど）

&nbsp;   CoInitializeEx(nullptr, COINIT\_MULTITHREADED);



&nbsp;   if (!CreateDeviceAndSwapChain()) return false;

&nbsp;   if (!CreateRenderTarget()) return false;

&nbsp;   if (!CreateDepthStencil()) return false;

&nbsp;   SetViewport();



&nbsp;   // ランタイム系

&nbsp;   if (!m\_states.Initialize(m\_device)) return false;

&nbsp;   if (!m\_input.Initialize(hWnd))      return false;

&nbsp;   if (!m\_game.Initialize())           return false;

&nbsp;   m\_hud.Initialize(m\_hWnd);



&nbsp;   // エンジン内のオブジェクト初期化（シェーダ/CB/テクスチャ/モデル等）

&nbsp;   if (!InitEngineObjects()) return false;



&nbsp;   return true;

}



void Direct3D::RenderFrame()

{

&nbsp;   // 1) 入力更新

&nbsp;   m\_timer.Tick();

&nbsp;   const double dt = m\_timer.DeltaSeconds();

&nbsp;   m\_input.Update();



&nbsp;   // 2) 終了要求（ESC）

&nbsp;   if (m\_input.QuitRequested())

&nbsp;   {

&nbsp;       PostQuitMessage(0);

&nbsp;       return;

&nbsp;   }



&nbsp;   // 3) ゲームシーン更新（入力・時間）

&nbsp;   m\_game.Update(m\_input, dt);



&nbsp;   // 現在シーンと状態

&nbsp;   const GameSceneID cur = m\_game.Scene().GetCurrent();

&nbsp;   GameSceneState gst = m\_game.Scene().GetState();



&nbsp;   // 4) 背景クリア

&nbsp;   m\_context->ClearRenderTargetView(m\_rtv, gst.clearColor);

&nbsp;   m\_context->ClearDepthStencilView(m\_dsv, D3D11\_CLEAR\_DEPTH | D3D11\_CLEAR\_STENCIL, 1.0f, 0);



&nbsp;   // 不透明描画ステート（3D描く場合に備えて先に適用しておく）

&nbsp;   m\_states.BindDefaultOpaque(m\_context);



&nbsp;   // 7) シーン既定でテクスチャ切替（サンプル用途、実質影響なし）

&nbsp;   switch (cur)

&nbsp;   {

&nbsp;   case GameSceneID::Title:    m\_textures.SetActive(Image); break;

&nbsp;   case GameSceneID::Select:   m\_textures.SetActive(Image); break;

&nbsp;   case GameSceneID::Play:     m\_textures.SetActive(Image); break;

&nbsp;   case GameSceneID::Clear:    m\_textures.SetActive(Image); break;

&nbsp;   case GameSceneID::GameOver: m\_textures.SetActive(Image); break;

&nbsp;   }



&nbsp;   // --- ★ここから分岐：Play 以外は3D非表示＋中央文字のみ ---

&nbsp;   if (cur != GameSceneID::Play)

&nbsp;   {

&nbsp;       // HUD: 左上情報（FPSなど）はそのまま（必要なければコメントアウト可）

&nbsp;       {

&nbsp;           wchar\_t buf\[256];

&nbsp;           swprintf\_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);

&nbsp;           m\_hud.AddLine(buf);

&nbsp;           auto camPos = m\_camera.GetPosition();

&nbsp;           swprintf\_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);

&nbsp;           m\_hud.AddLine(buf);

&nbsp;           swprintf\_s(buf, L"Scene: %s", m\_game.Scene().CurrentName());

&nbsp;           m\_hud.AddLine(buf);

&nbsp;           m\_hud.Render(); // 左上

&nbsp;       }



&nbsp;       // 画面中央のタイトル表示（必要なシーンだけ）

&nbsp;       switch (cur)

&nbsp;       {

&nbsp;       case GameSceneID::Title:

&nbsp;           m\_hud.RenderCentered(L"START");     // Title

&nbsp;           break;

&nbsp;       case GameSceneID::GameOver:

&nbsp;           m\_hud.RenderCentered(L"GAMEOVER");  // GameOver

&nbsp;           break;

&nbsp;       case GameSceneID::Clear:

&nbsp;           m\_hud.RenderCentered(L"CLEAR");     // Clear

&nbsp;           break;

&nbsp;       case GameSceneID::Select:

&nbsp;           // 指定がないため表示なし（必要なら m\_hud.RenderCentered(L"SELECT");）

&nbsp;           break;

&nbsp;       default:

&nbsp;           break;

&nbsp;       }



&nbsp;       // 3D は描かない（プレイヤー・オブジェクト更新/描画スキップ）

&nbsp;       m\_swapChain->Present(1, 0);

&nbsp;       return;

&nbsp;   }



&nbsp;   // --- ★ここからPlayのみ：従来どおりプレイヤー/カメラ更新＋3D描画 ---



&nbsp;   // 5) プレイヤー更新（移動・ジャンプ・接地）

&nbsp;   m\_player.Update(m\_input, m\_camera, m\_physics, dt);



&nbsp;   // 6) カメラ更新（TPS Orbit を優先）

&nbsp;   auto playerPos = m\_player.Position();

&nbsp;   m\_camera.UpdateOrbitMouse(m\_input, \&m\_physics, playerPos);



&nbsp;   // 7') シーン演出（回転/拡大/移動）を全オブジェクトに適用

&nbsp;   for (auto\& obj : m\_objects)

&nbsp;   {

&nbsp;       Model\* mdl = obj.GetModel();

&nbsp;       if (!mdl) continue;



&nbsp;       TransformAccum\& acc = m\_objAccum\[\&obj];



&nbsp;       // 回転

&nbsp;       const float rx = static\_cast<float>(gst.rotateSpeed3\[0] \* dt);

&nbsp;       const float ry = static\_cast<float>(gst.rotateSpeed3\[1] \* dt);

&nbsp;       const float rz = static\_cast<float>(gst.rotateSpeed3\[2] \* dt);

&nbsp;       if (gst.rotateEnable\[0]) acc.rotDeg.x += DirectX::XMConvertToDegrees(rx);

&nbsp;       if (gst.rotateEnable\[1]) acc.rotDeg.y += DirectX::XMConvertToDegrees(ry);

&nbsp;       if (gst.rotateEnable\[2]) acc.rotDeg.z += DirectX::XMConvertToDegrees(rz);



&nbsp;       // 拡大（下限クランプ）

&nbsp;       if (gst.scaleEnable\[0]) acc.scale.x = std::max(kMinScale, acc.scale.x + static\_cast<float>(gst.scaleRate3\[0] \* dt));

&nbsp;       if (gst.scaleEnable\[1]) acc.scale.y = std::max(kMinScale, acc.scale.y + static\_cast<float>(gst.scaleRate3\[1] \* dt));

&nbsp;       if (gst.scaleEnable\[2]) acc.scale.z = std::max(kMinScale, acc.scale.z + static\_cast<float>(gst.scaleRate3\[2] \* dt));



&nbsp;       // 平行移動（ワールド座標で直接）

&nbsp;       DirectX::XMFLOAT3 p = mdl->GetPosition();

&nbsp;       if (gst.moveEnable\[0]) p.x += static\_cast<float>(gst.moveSpeed3\[0] \* dt);

&nbsp;       if (gst.moveEnable\[1]) p.y += static\_cast<float>(gst.moveSpeed3\[1] \* dt);

&nbsp;       if (gst.moveEnable\[2]) p.z += static\_cast<float>(gst.moveSpeed3\[2] \* dt);

&nbsp;       mdl->SetPosition(p);



&nbsp;       // 累積した回転・スケールを適用

&nbsp;       mdl->SetRotationEuler(acc.rotDeg);

&nbsp;       mdl->SetScale(acc.scale);

&nbsp;   }



&nbsp;   // HUD 左上（FPS等）

&nbsp;   {

&nbsp;       wchar\_t buf\[256];

&nbsp;       swprintf\_s(buf, L"FPS: %.1f", dt > 0.0 ? (1.0 / dt) : 0.0);

&nbsp;       m\_hud.AddLine(buf);

&nbsp;       auto camPos = m\_camera.GetPosition();

&nbsp;       swprintf\_s(buf, L"Camera: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);

&nbsp;       m\_hud.AddLine(buf);

&nbsp;       auto p = m\_player.Position();

&nbsp;       swprintf\_s(buf, L"Player: (%.2f, %.2f, %.2f)", p.x, p.y, p.z);

&nbsp;       m\_hud.AddLine(buf);

&nbsp;       swprintf\_s(buf, L"Scene: %s", m\_game.Scene().CurrentName());

&nbsp;       m\_hud.AddLine(buf);

&nbsp;       m\_hud.Render();

&nbsp;   }



&nbsp;   // 8) 3D描画

&nbsp;   for (auto\& obj : m\_objects)

&nbsp;   {

&nbsp;       obj.Update(m\_input, static\_cast<float>(dt));

&nbsp;       obj.Render(m\_context, m\_camera);

&nbsp;   }



&nbsp;   // 9) 表示

&nbsp;   m\_swapChain->Present(1, 0);

}



void Direct3D::Clear()

{

&nbsp;   // Model 後始末

&nbsp;   m\_modelFBX.Release();

&nbsp;   m\_objects.clear();



&nbsp;   // 共有リソース後始末

&nbsp;   m\_textures.Release();

&nbsp;   m\_shaderBasic.Release();

&nbsp;   m\_cb.Release();

&nbsp;   m\_states.Release();



&nbsp;   // D3D11 後始末

&nbsp;   if (m\_rtv) { m\_rtv->Release();       m\_rtv = nullptr; }

&nbsp;   if (m\_swapChain) { m\_swapChain->Release(); m\_swapChain = nullptr; }

&nbsp;   if (m\_context) { m\_context->Release();   m\_context = nullptr; }

&nbsp;   if (m\_device) { m\_device->Release();    m\_device = nullptr; }

&nbsp;   if (m\_dsv) { m\_dsv->Release();       m\_dsv = nullptr; }

&nbsp;   if (m\_depthTex) { m\_depthTex->Release();  m\_depthTex = nullptr; }



&nbsp;   m\_spawner.reset();



&nbsp;   CoUninitialize(); // COM 終了

}



bool Direct3D::CreateDeviceAndSwapChain()

{

&nbsp;   DXGI\_SWAP\_CHAIN\_DESC sd = {};

&nbsp;   sd.BufferCount = 1;

&nbsp;   sd.BufferDesc.Width = m\_width;

&nbsp;   sd.BufferDesc.Height = m\_height;

&nbsp;   sd.BufferDesc.Format = DXGI\_FORMAT\_R8G8B8A8\_UNORM;

&nbsp;   sd.BufferUsage = DXGI\_USAGE\_RENDER\_TARGET\_OUTPUT;

&nbsp;   sd.OutputWindow = m\_hWnd;

&nbsp;   sd.SampleDesc.Count = 1;

&nbsp;   sd.Windowed = TRUE;

&nbsp;   UINT flags = 0;

\#ifdef \_DEBUG

&nbsp;   flags |= D3D11\_CREATE\_DEVICE\_DEBUG;

\#endif

&nbsp;   HRESULT hr = D3D11CreateDeviceAndSwapChain(

&nbsp;       nullptr, D3D\_DRIVER\_TYPE\_HARDWARE,

&nbsp;       nullptr, flags,

&nbsp;       nullptr, 0,

&nbsp;       D3D11\_SDK\_VERSION,

&nbsp;       \&sd, \&m\_swapChain, \&m\_device,

&nbsp;       nullptr, \&m\_context

&nbsp;   );

&nbsp;   return SUCCEEDED(hr) \&\& m\_device \&\& m\_context \&\& m\_swapChain;

}



bool Direct3D::CreateRenderTarget()

{

&nbsp;   ID3D11Texture2D\* backBuffer = nullptr;

&nbsp;   HRESULT hr = m\_swapChain->GetBuffer(0, \_\_uuidof(ID3D11Texture2D), (void\*\*)\&backBuffer);

&nbsp;   if (FAILED(hr) || !backBuffer) return false;

&nbsp;   hr = m\_device->CreateRenderTargetView(backBuffer, nullptr, \&m\_rtv);

&nbsp;   backBuffer->Release();

&nbsp;   if (FAILED(hr) || !m\_rtv) return false;



&nbsp;   // OM に RTV をセット

&nbsp;   m\_context->OMSetRenderTargets(1, \&m\_rtv, nullptr);

&nbsp;   return true;

}



void Direct3D::SetViewport()

{

&nbsp;   D3D11\_VIEWPORT vp = {};

&nbsp;   vp.TopLeftX = 0.0f; vp.TopLeftY = 0.0f;

&nbsp;   vp.Width = static\_cast<float>(m\_width);

&nbsp;   vp.Height = static\_cast<float>(m\_height);

&nbsp;   vp.MinDepth = 0.0f; vp.MaxDepth = 1.0f;

&nbsp;   m\_context->RSSetViewports(1, \&vp);

}



bool Direct3D::CreateDepthStencil()

{

&nbsp;   // DepthStencil テクスチャ

&nbsp;   D3D11\_TEXTURE2D\_DESC dtd{};

&nbsp;   dtd.Width = m\_width; dtd.Height = m\_height;

&nbsp;   dtd.MipLevels = 1; dtd.ArraySize = 1;

&nbsp;   dtd.Format = DXGI\_FORMAT\_D24\_UNORM\_S8\_UINT;

&nbsp;   dtd.SampleDesc.Count = 1;

&nbsp;   dtd.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;   dtd.BindFlags = D3D11\_BIND\_DEPTH\_STENCIL;

&nbsp;   HRESULT hr = m\_device->CreateTexture2D(\&dtd, nullptr, \&m\_depthTex);

&nbsp;   if (FAILED(hr) || !m\_depthTex) return false;



&nbsp;   // DSV

&nbsp;   D3D11\_DEPTH\_STENCIL\_VIEW\_DESC dsvd{};

&nbsp;   dsvd.Format = dtd.Format;

&nbsp;   dsvd.ViewDimension = D3D11\_DSV\_DIMENSION\_TEXTURE2D;

&nbsp;   dsvd.Texture2D.MipSlice = 0;

&nbsp;   hr = m\_device->CreateDepthStencilView(m\_depthTex, \&dsvd, \&m\_dsv);

&nbsp;   if (FAILED(hr) || !m\_dsv) return false;



&nbsp;   // OM に RTV+DSV をセット

&nbsp;   m\_context->OMSetRenderTargets(1, \&m\_rtv, m\_dsv);

&nbsp;   return true;

}



bool Direct3D::InitEngineObjects()

{



&nbsp;   // シェーダ（BasicShader.hlsl の VSTex/PSTex を ShaderProgram で）

&nbsp;   if (!m\_shaderBasic.Initialize(m\_device, L"Shader\\\\BasicShader.hlsl",

&nbsp;       ShaderProgram::ShaderType::BasicTextured)) return false;



&nbsp;   // b0（WVP + World）

&nbsp;   if (!m\_cb.Initialize(m\_device)) return false;



&nbsp;   // テクスチャ群の読み込み

&nbsp;   {

&nbsp;       m\_textures.Release();

&nbsp;       if (!m\_textures.Initialize(m\_device, L"Assets\\\\Dirt.png"))    return false;

&nbsp;       if (!m\_textures.AddFromFile(m\_device, L"Assets\\\\Stone\_2.png")) return false;

&nbsp;       if (!m\_textures.AddFromFile(m\_device, L"Assets\\\\Stone\_1.png")) return false; // idx=2

&nbsp;       if (!m\_textures.AddFromFile(m\_device, L"Assets\\\\Water.png"))    return false; // idx=3

&nbsp;       if (!m\_textures.AddFromFile(m\_device, L"Assets\\\\Grass.png"))    return false; // idx=4

&nbsp;   }



&nbsp;   // Camera

&nbsp;   if (!m\_camera.Initialize(Aspect())) return false;



&nbsp;   // 物理の初期化

&nbsp;   m\_physics.Initialize();



&nbsp;   // ★ AssetSpawner（登録）

&nbsp;   m\_spawner = std::make\_unique<AssetSpawner>(m\_device, \&m\_shaderBasic, \&m\_cb, \&m\_textures, \&m\_objects);

&nbsp;   m\_spawner->Register(L"Player", AssetSpawner::FbxAssetDesc{ L"Assets\\\\player\_model.fbx", /\*texIndex\*/3 });

&nbsp;   m\_spawner->Register(L"Ground", AssetSpawner::FbxAssetDesc{ L"Assets\\\\model.fbx",        /\*texIndex\*/1 });

&nbsp;   m\_spawner->Register(L"Crate", AssetSpawner::FbxAssetDesc{ L"Assets\\\\model.fbx",         /\*texIndex\*/2 });



&nbsp;   // ★ 地面用ブロック（見た目=当たり）：例として原点付近に 1m 立方体を配置

&nbsp;   //    以前の AddStaticAABB({-0.5,-0.5,0.0},{0.5,0.5,1.0}) は削除！

&nbsp;   //    代わりにメッシュからワールド AABB を自動登録します。

&nbsp;   if (m\_spawner)

&nbsp;   {

&nbsp;      

&nbsp;       // 例：地面ブロック

&nbsp;       m\_spawner->SpawnObstacleFromModelBounds(

&nbsp;           L"Ground",           

&nbsp;           /\*pos\*/ { 0.0f, 0.0f, 0.5f },

&nbsp;           \&m\_physics,

&nbsp;           /\*scale\*/{ 1,1,1 },

&nbsp;           /\*rot\*/{ 0,0,0 },

&nbsp;           /\*layer\*/1,

&nbsp;           /\*tag\*/  L"Ground"

&nbsp;       );



&nbsp;       // 例：白いクレート（障害物）— 見た目通りの当たり

&nbsp;       m\_spawner->SpawnObstacleFromModelBounds(

&nbsp;           L"Crate",

&nbsp;           /\*pos\*/{ 1.0f, 0.0f, 0.5f },

&nbsp;           \&m\_physics,

&nbsp;           /\*scale\*/{ 1,1,1 },

&nbsp;           /\*rot\*/{ 0,0,0 },

&nbsp;           /\*layer\*/0,

&nbsp;           /\*tag\*/  L"Crate"

&nbsp;       );

&nbsp;   }



&nbsp;   // ★ プレイヤーのスポーン（従来どおり）

&nbsp;   const PlayerSpawnConfig\& cfg = m\_game.PlayerSpawn();

&nbsp;   if (auto\* pObj = m\_spawner->SpawnFBX(L"Player", cfg.position, cfg.scale, /\*layer\*/0, L"Player"))

&nbsp;   {

&nbsp;       if (Model\* mdl = pObj->GetModel())

&nbsp;           mdl->SetRotationEuler({ 0.0f, cfg.yawDeg, 0.0f });

&nbsp;       m\_player.Attach(pObj);

&nbsp;       // 見た目により、微調整したければここを変更

&nbsp;       m\_player.SetCapsule(0.25f, 1.75f/\*0.45f\*/);

&nbsp;       m\_player.SetMoveSpeed(4.0f);

&nbsp;       m\_player.SetJumpSpeed(6.0f);

&nbsp;   }



&nbsp;   return true;

}



bool Direct3D::Resize(UINT width, UINT height)

{

&nbsp;   if (!m\_device || !m\_context || !m\_swapChain) return false;

&nbsp;   if (width == 0 || height == 0) return true; // 最小化対応



&nbsp;   // 既存 RTV/DSV を解放

&nbsp;   if (m\_rtv) { m\_rtv->Release();      m\_rtv = nullptr; }

&nbsp;   if (m\_dsv) { m\_dsv->Release();      m\_dsv = nullptr; }

&nbsp;   if (m\_depthTex) { m\_depthTex->Release(); m\_depthTex = nullptr; }



&nbsp;   m\_width = static\_cast<int>(width);

&nbsp;   m\_height = static\_cast<int>(height);



&nbsp;   HRESULT hr = m\_swapChain->ResizeBuffers(0, width, height, DXGI\_FORMAT\_UNKNOWN, 0);

&nbsp;   if (FAILED(hr)) return false;



&nbsp;   if (!CreateRenderTarget()) return false;

&nbsp;   if (!CreateDepthStencil()) return false;

&nbsp;   SetViewport();



&nbsp;   // アスペクトのみ更新

&nbsp;   m\_camera.Initialize(Aspect()); // 透視投影の aspect を更新



&nbsp;   return true;

}





**//Source/DirectX/Direct3D.h**

\#pragma once

\#include <d3d11.h>

\#include <DirectXMath.h>

\#include <wrl/client.h>

\#include <vector>

\#include <string>

\#include <unordered\_map>

\#include <algorithm>

\#include <memory>



\#include "Source/DirectX/ShaderProgram.h" // 統合シェーダ

\#include "Source/DirectX/TransformCB.h"   // b0: WVP + World

\#include "Source/DirectX/Texture.h"       // SRV/Sampler 管理

\#include "Source/DirectX/Input.h"         // 入力

\#include "Source/DirectX/Camera.h"        // View/Proj

\#include "Source/DirectX/Model.h"         // FBX モデル

\#include "Source/DirectX/GameObject.h"    // 描画単位

\#include "Source/DirectX/FrameTimer.h"    // 高精度タイマー

\#include "Source/DirectX/SimpleHUD.h"     // GDI HUD

\#include "Source/DirectX/RenderStateMG.h" // ステート群

\#include "Source/DirectX/PhysicsWorld.h"  // 簡易物理

\#include "Source/DirectX/Animator.h"      // 予備（将来スキン再生用）



// Game 側

\#include "Source/Game/GameApp.h"

\#include "Source/Game/GameSceneID.h"

\#include "Source/Game/AssetSpawner.h"     // ★ 新設：三役集約

\#include "Source/Game/Player.h"

\#include "Source/Game/Gravity.h"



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

&nbsp;   Direct3D() = default;

&nbsp;   ~Direct3D() { Clear(); }



&nbsp;   bool Initialize(HWND hWnd, int width = 1080, int height = 720);

&nbsp;   void RenderFrame();

&nbsp;   void Clear();

&nbsp;   bool Resize(UINT width, UINT height);



&nbsp;   void OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam)

&nbsp;   {

&nbsp;       m\_input.OnMouseMessage(msg, wParam, lParam);

&nbsp;   }



&nbsp;   GameApp\& SceneApp() { return m\_game; }



private:

&nbsp;   // --- D3D11 コア ---

&nbsp;   HWND m\_hWnd = nullptr;

&nbsp;   int  m\_width = 1080;

&nbsp;   int  m\_height = 720;

&nbsp;   ID3D11Device\* m\_device = nullptr;

&nbsp;   ID3D11DeviceContext\* m\_context = nullptr;

&nbsp;   IDXGISwapChain\* m\_swapChain = nullptr;

&nbsp;   ID3D11RenderTargetView\* m\_rtv = nullptr;



&nbsp;   // 深度ステンシル

&nbsp;   ID3D11Texture2D\* m\_depthTex = nullptr;

&nbsp;   ID3D11DepthStencilView\* m\_dsv = nullptr;



&nbsp;   // エンジン要素

&nbsp;   Texture       m\_textures;

&nbsp;   ShaderProgram m\_shaderBasic;  // BasicShader.hlsl（VSTex/PSTex）

&nbsp;   TransformCB   m\_cb;           // b0: WVP + World

&nbsp;   Input         m\_input;

&nbsp;   Camera        m\_camera;

&nbsp;   FrameTimer    m\_timer;

&nbsp;   SimpleHUD     m\_hud;

&nbsp;   PhysicsWorld  m\_physics;

&nbsp;   RenderStateMG m\_states;



&nbsp;   // モデル（FBX のみ）

&nbsp;   Model m\_modelFBX;



&nbsp;   // GameObject 群

&nbsp;   std::vector<GameObject> m\_objects;



&nbsp;   // シーン

&nbsp;   int     Image = 0;

&nbsp;   GameApp m\_game;



&nbsp;   // 資産登録・生成（集約）

&nbsp;   std::unique\_ptr<AssetSpawner> m\_spawner;

&nbsp;   Player                        m\_player;



&nbsp;   // D3D 初期化ヘルパ

&nbsp;   bool CreateDeviceAndSwapChain();

&nbsp;   bool CreateRenderTarget();

&nbsp;   void SetViewport();

&nbsp;   bool CreateDepthStencil();



&nbsp;   // シェーダ/CB/テクスチャ/モデル等の初期化

&nbsp;   bool InitEngineObjects();



&nbsp;   // アスペクト比

&nbsp;   float Aspect() const { return static\_cast<float>(m\_width) / static\_cast<float>(m\_height); }



&nbsp;   // 累積 Transform（シーンの演出を全オブジェクトへ）

&nbsp;   struct TransformAccum {

&nbsp;       DirectX::XMFLOAT3 rotDeg{ 0.0f, 0.0f, 0.0f };

&nbsp;       DirectX::XMFLOAT3 scale{ 1.0f, 1.0f, 1.0f };

&nbsp;   };

&nbsp;   std::unordered\_map<GameObject\*, TransformAccum> m\_objAccum;

&nbsp;   static constexpr float kMinScale = 0.001f; // 縮退防止

};





**//Source/DirectX/FBX.cpp**

\#include "Source/DirectX/FBX.h"

\#include <windows.h>

\#include <vector>

\#undef max

\#undef min

using namespace DirectX;



// デバッグ出力

static void DBG(const wchar\_t\* msg) { OutputDebugStringW(msg); }



// 頂点型（TexShader 用に合わせる）

struct FBXVertex {

&nbsp;   XMFLOAT3 pos;

&nbsp;   XMFLOAT2 uv;

&nbsp;   XMFLOAT3 nrm;

&nbsp;   XMFLOAT4 tan;

};



std::string FBX::WideToUtf8(const wchar\_t\* ws)

{

&nbsp;   if (!ws) return {};

&nbsp;   int len = ::WideCharToMultiByte(CP\_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);

&nbsp;   if (len <= 1) return {};

&nbsp;   std::string out(len - 1, '\\0');

&nbsp;   ::WideCharToMultiByte(CP\_UTF8, 0, ws, -1, out.data(), len, nullptr, nullptr);

&nbsp;   return out;

}



std::wstring FBX::Utf8ToWide(const char\* s)

{

&nbsp;   if (!s) return {};

&nbsp;   int len = ::MultiByteToWideChar(CP\_UTF8, 0, s, -1, nullptr, 0);

&nbsp;   if (len <= 1) return {};

&nbsp;   std::wstring out(len - 1, L'\\0');

&nbsp;   ::MultiByteToWideChar(CP\_UTF8, 0, s, -1, out.data(), len);

&nbsp;   return out;

}



bool FBX::Initialize()

{

&nbsp;   Release();

&nbsp;   m\_manager = FbxManager::Create();

&nbsp;   if (!m\_manager) { DBG(L"\[FBX] FbxManager::Create failed.\\n"); return false; }

&nbsp;   FbxIOSettings\* ios = FbxIOSettings::Create(m\_manager, IOSROOT);

&nbsp;   m\_manager->SetIOSettings(ios);

&nbsp;   m\_scene = FbxScene::Create(m\_manager, "Scene");

&nbsp;   if (!m\_scene) { DBG(L"\[FBX] FbxScene::Create failed.\\n"); return false; }

&nbsp;   return true;

}



// 先頭 Mesh を探す

static FbxMesh\* FindFirstMesh(FbxNode\* node)

{

&nbsp;   if (!node) return nullptr;

&nbsp;   FbxNodeAttribute\* attr = node->GetNodeAttribute();

&nbsp;   if (attr \&\& attr->GetAttributeType() == FbxNodeAttribute::eMesh)

&nbsp;       return static\_cast<FbxMesh\*>(attr);

&nbsp;   const int childCount = node->GetChildCount();

&nbsp;   for (int i = 0; i < childCount; ++i)

&nbsp;       if (auto\* m = FindFirstMesh(node->GetChild(i))) return m;

&nbsp;   return nullptr;

}



bool FBX::LoadMesh(ID3D11Device\* device, const wchar\_t\* fbxPath)

{

&nbsp;   if (!m\_manager || !m\_scene) { DBG(L"\[FBX] Manager/Scene not initialized.\\n"); return false; }

&nbsp;   if (!device || !fbxPath) { DBG(L"\[FBX] Invalid device or path.\\n"); return false; }



&nbsp;   // Import

&nbsp;   FbxImporter\* importer = FbxImporter::Create(m\_manager, "");

&nbsp;   std::string pathUtf8 = WideToUtf8(fbxPath);

&nbsp;   if (!importer->Initialize(pathUtf8.c\_str(), -1, m\_manager->GetIOSettings()))

&nbsp;   {

&nbsp;       DBG(L"\[FBX] Importer Initialize failed.\\n"); importer->Destroy(); return false;

&nbsp;   }

&nbsp;   if (!importer->Import(m\_scene))

&nbsp;   {

&nbsp;       DBG(L"\[FBX] Import failed.\\n"); importer->Destroy(); return false;

&nbsp;   }

&nbsp;   importer->Destroy();



&nbsp;   // DirectX 変換（左手/センチ）、三角形化

&nbsp;   FbxAxisSystem::DirectX.ConvertScene(m\_scene);

&nbsp;   FbxSystemUnit::cm.ConvertScene(m\_scene);

&nbsp;   FbxGeometryConverter converter(m\_manager);

&nbsp;   if (!converter.Triangulate(m\_scene, true))

&nbsp;   {

&nbsp;       DBG(L"\[FBX] Triangulate failed.\\n"); return false;

&nbsp;   }



&nbsp;   // 先頭 Mesh

&nbsp;   FbxNode\* root = m\_scene->GetRootNode();

&nbsp;   FbxMesh\* mesh = FindFirstMesh(root);

&nbsp;   if (!mesh) { DBG(L"\[FBX] No mesh found.\\n"); return false; }



&nbsp;   // 法線・UV

&nbsp;   if (!mesh->GetElementNormal())

&nbsp;       if (!mesh->GenerateNormals(true, true))

&nbsp;       {

&nbsp;           DBG(L"\[FBX] GenerateNormals failed.\\n"); return false;

&nbsp;       }



&nbsp;   FbxString uvSetName;

&nbsp;   { FbxStringList uvSets; mesh->GetUVSetNames(uvSets); if (uvSets.GetCount() > 0) uvSetName = uvSets\[0]; }



&nbsp;   // Diffuse テクスチャ最初のパス

&nbsp;   m\_firstTexturePath.clear();

&nbsp;   {

&nbsp;       const int matCount = mesh->GetNode() ? mesh->GetNode()->GetMaterialCount() : 0;

&nbsp;       for (int m = 0; m < matCount; ++m)

&nbsp;       {

&nbsp;           FbxSurfaceMaterial\* mat = mesh->GetNode()->GetMaterial(m);

&nbsp;           if (!mat) continue;

&nbsp;           FbxProperty prop = mat->FindProperty(FbxSurfaceMaterial::sDiffuse);

&nbsp;           const int texCount = prop.GetSrcObjectCount<FbxFileTexture>();

&nbsp;           for (int t = 0; t < texCount; ++t)

&nbsp;           {

&nbsp;               if (auto\* tex = prop.GetSrcObject<FbxFileTexture>(t))

&nbsp;               {

&nbsp;                   const char\* file = tex->GetFileName();

&nbsp;                   if (file \&\& file\[0]) { m\_firstTexturePath = Utf8ToWide(file); break; }

&nbsp;               }

&nbsp;           }

&nbsp;           if (!m\_firstTexturePath.empty()) break;

&nbsp;       }

&nbsp;   }



&nbsp;   // 頂点/インデックス

&nbsp;   std::vector<FBXVertex> vertices;

&nbsp;   std::vector<uint32\_t>  indices;



&nbsp;   FbxVector4\* ctrlPoints = mesh->GetControlPoints();

&nbsp;   const int ctrlCount = mesh->GetControlPointsCount();

&nbsp;   const int polyCount = mesh->GetPolygonCount();

&nbsp;   FbxNode\* meshNode = mesh->GetNode();

&nbsp;   FbxAMatrix global = meshNode ? meshNode->EvaluateGlobalTransform() : FbxAMatrix();



&nbsp;   FbxLayerElementNormal\* normals = mesh->GetElementNormal();

&nbsp;   FbxLayerElement::EMappingMode nrmMap = normals ? normals->GetMappingMode() : FbxLayerElement::eByPolygonVertex;

&nbsp;   FbxLayerElement::EReferenceMode nrmRef = normals ? normals->GetReferenceMode() : FbxLayerElement::eDirect;



&nbsp;   // ★ ローカル AABB 初期化

&nbsp;   XMFLOAT3 bmin{ +FLT\_MAX, +FLT\_MAX, +FLT\_MAX };

&nbsp;   XMFLOAT3 bmax{ -FLT\_MAX, -FLT\_MAX, -FLT\_MAX };



&nbsp;   for (int p = 0; p < polyCount; ++p)

&nbsp;   {

&nbsp;       const int vertCount = mesh->GetPolygonSize(p);

&nbsp;       for (int v = 0; v < vertCount; ++v)

&nbsp;       {

&nbsp;           const int cpIndex = mesh->GetPolygonVertex(p, v);

&nbsp;           if (cpIndex < 0 || cpIndex >= ctrlCount) continue;



&nbsp;           FbxVector4 pos4 = ctrlPoints\[cpIndex];

&nbsp;           pos4 = global.MultT(pos4); // ノードのグローバル変換を適用（ローカル空間≒ここでの空間）



&nbsp;           FbxVector2 uv{ 0.0, 0.0 }; bool unmapped = false;

&nbsp;           if (uvSetName.GetLen() > 0) mesh->GetPolygonVertexUV(p, v, uvSetName, uv, unmapped);



&nbsp;           FbxVector4 n{}; // 法線

&nbsp;           if (normals)

&nbsp;           {

&nbsp;               int nIndex = 0;

&nbsp;               if (nrmMap == FbxLayerElement::eByPolygonVertex) nIndex = mesh->GetPolygonVertexIndex(p) + v;

&nbsp;               else if (nrmMap == FbxLayerElement::eByControlPoint) nIndex = cpIndex;

&nbsp;               if (nrmRef == FbxLayerElement::eDirect) n = normals->GetDirectArray().GetAt(nIndex);

&nbsp;               else { int id = normals->GetIndexArray().GetAt(nIndex); n = normals->GetDirectArray().GetAt(id); }

&nbsp;           }



&nbsp;           FBXVertex vx;

&nbsp;           vx.pos = XMFLOAT3((float)pos4\[0], (float)pos4\[1], (float)pos4\[2]);

&nbsp;           vx.uv = XMFLOAT2((float)uv\[0], 1.0f - (float)uv\[1]);

&nbsp;           vx.nrm = XMFLOAT3((float)n\[0], (float)n\[1], (float)n\[2]);

&nbsp;           vx.tan = XMFLOAT4(0, 0, 0, 1);



&nbsp;           // ★ AABB 更新

&nbsp;           bmin.x = std::min(bmin.x, vx.pos.x);

&nbsp;           bmin.y = std::min(bmin.y, vx.pos.y);

&nbsp;           bmin.z = std::min(bmin.z, vx.pos.z);

&nbsp;           bmax.x = std::max(bmax.x, vx.pos.x);

&nbsp;           bmax.y = std::max(bmax.y, vx.pos.y);

&nbsp;           bmax.z = std::max(bmax.z, vx.pos.z);



&nbsp;           vertices.push\_back(vx);

&nbsp;           indices.push\_back((uint32\_t)indices.size());

&nbsp;       }

&nbsp;   }



&nbsp;   // ★ ローカル AABB を保存

&nbsp;   m\_localMin = bmin; m\_localMax = bmax;



&nbsp;   // 簡易タンジェント（省略：既存実装があれば流用）



&nbsp;   // D3D VB/IB

&nbsp;   {

&nbsp;       D3D11\_BUFFER\_DESC bd{};

&nbsp;       bd.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;       bd.ByteWidth = (UINT)(vertices.size() \* sizeof(FBXVertex));

&nbsp;       bd.BindFlags = D3D11\_BIND\_VERTEX\_BUFFER;

&nbsp;       D3D11\_SUBRESOURCE\_DATA init{ vertices.data(), 0, 0 };

&nbsp;       if (m\_vb) { m\_vb->Release(); m\_vb = nullptr; }

&nbsp;       HRESULT hr = device->CreateBuffer(\&bd, \&init, \&m\_vb);

&nbsp;       if (FAILED(hr) || !m\_vb) { DBG(L"\[FBX] CreateBuffer(VB) failed.\\n"); return false; }

&nbsp;   }

&nbsp;   {

&nbsp;       D3D11\_BUFFER\_DESC bd{};

&nbsp;       bd.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;       bd.ByteWidth = (UINT)(indices.size() \* sizeof(uint32\_t));

&nbsp;       bd.BindFlags = D3D11\_BIND\_INDEX\_BUFFER;

&nbsp;       D3D11\_SUBRESOURCE\_DATA init{ indices.data(), 0, 0 };

&nbsp;       if (m\_ib) { m\_ib->Release(); m\_ib = nullptr; }

&nbsp;       HRESULT hr = device->CreateBuffer(\&bd, \&init, \&m\_ib);

&nbsp;       if (FAILED(hr) || !m\_ib) { DBG(L"\[FBX] CreateBuffer(IB) failed.\\n"); return false; }

&nbsp;   }



&nbsp;   m\_indexCount = (UINT)indices.size();

&nbsp;   return true;

}



void FBX::Draw(ID3D11DeviceContext\* ctx) const

{

&nbsp;   if (!ctx || !m\_vb || !m\_ib || m\_indexCount == 0) return;

&nbsp;   UINT stride = sizeof(FBXVertex), offset = 0;

&nbsp;   ctx->IASetVertexBuffers(0, 1, \&m\_vb, \&stride, \&offset);

&nbsp;   ctx->IASetIndexBuffer(m\_ib, DXGI\_FORMAT\_R32\_UINT, 0);

&nbsp;   ctx->IASetPrimitiveTopology(D3D11\_PRIMITIVE\_TOPOLOGY\_TRIANGLELIST);

&nbsp;   ctx->DrawIndexed(m\_indexCount, 0, 0);

}



void FBX::Release()

{

&nbsp;   if (m\_vb) { m\_vb->Release(); m\_vb = nullptr; }

&nbsp;   if (m\_ib) { m\_ib->Release(); m\_ib = nullptr; }

&nbsp;   m\_indexCount = 0;

&nbsp;   if (m\_scene) { m\_scene->Destroy();   m\_scene = nullptr; }

&nbsp;   if (m\_manager) { m\_manager->Destroy(); m\_manager = nullptr; }

&nbsp;   m\_firstTexturePath.clear();

&nbsp;   m\_localMin = { 0,0,0 };

&nbsp;   m\_localMax = { 0,0,0 };

}





**//Source/DirectX/FBX.h**

\#pragma once

\#include <d3d11.h>

\#include <DirectXMath.h>

\#include <string>

\#include <fbxsdk.h>



//==================================================

// FBX

// 役割：FBX ファイルからメッシュ（POSITION+TEXCOORD+NORMAL+TANGENT）を読み込み、VB/IB を作成。

// 変更点：読み込み時に「ローカル座標系のバウンディングボックス（min/max）」を記録し、

//         GetLocalBounds で取得できるようにした。

//==================================================

class FBX

{

public:

&nbsp;   FBX() = default;

&nbsp;   ~FBX() { Release(); }



&nbsp;   bool Initialize();

&nbsp;   bool LoadMesh(ID3D11Device\* device, const wchar\_t\* fbxPath);



&nbsp;   void Draw(ID3D11DeviceContext\* ctx) const;

&nbsp;   void Release();



&nbsp;   std::wstring GetFirstDiffuseTexturePath() const { return m\_firstTexturePath; }

&nbsp;   UINT GetIndexCount() const { return m\_indexCount; }



&nbsp;   // ★ 追加：ローカル AABB（メッシュ座標系）の取得

&nbsp;   void GetLocalBounds(DirectX::XMFLOAT3\& outMin, DirectX::XMFLOAT3\& outMax) const

&nbsp;   {

&nbsp;       outMin = m\_localMin; outMax = m\_localMax;

&nbsp;   }



private:

&nbsp;   static std::string  WideToUtf8(const wchar\_t\* ws);

&nbsp;   static std::wstring Utf8ToWide(const char\* s);



&nbsp;   // FBX SDK

&nbsp;   FbxManager\* m\_manager = nullptr;

&nbsp;   FbxScene\* m\_scene = nullptr;



&nbsp;   // D3D リソース

&nbsp;   ID3D11Buffer\* m\_vb = nullptr;

&nbsp;   ID3D11Buffer\* m\_ib = nullptr;

&nbsp;   UINT          m\_indexCount = 0;



&nbsp;   // 最初の Diffuse テクスチャパス

&nbsp;   std::wstring m\_firstTexturePath;



&nbsp;   // ★ 追加：ローカル AABB（LoadMesh 時に頂点を走査して更新）

&nbsp;   DirectX::XMFLOAT3 m\_localMin{ 0,0,0 };

&nbsp;   DirectX::XMFLOAT3 m\_localMax{ 0,0,0 };

};





**//Source/DirectX/FrameTimer.cpp**

\#include "Source/DirectX/FrameTimer.h"

FrameTimer::FrameTimer()

{

&nbsp;   LARGE\_INTEGER freq{};

&nbsp;   QueryPerformanceFrequency(\&freq);

&nbsp;   m\_frequency = freq.QuadPart;

&nbsp;   QueryPerformanceCounter(\&m\_prev);

}

void FrameTimer::Tick()

{

&nbsp;   LARGE\_INTEGER now{};

&nbsp;   QueryPerformanceCounter(\&now);

&nbsp;   const LONGLONG diff = now.QuadPart - m\_prev.QuadPart;

&nbsp;   m\_deltaTime = static\_cast<double>(diff) / static\_cast<double>(m\_frequency);

&nbsp;   m\_prev = now;



&nbsp;   // 異常に長いフレーム（デバッグブレーク等）をキャップ

&nbsp;   const double kMaxStep = 0.25; // 250ms (4FPS相当)

&nbsp;   if (m\_deltaTime > kMaxStep) m\_deltaTime = kMaxStep;

&nbsp;   if (m\_deltaTime < 0.0)      m\_deltaTime = 0.0;

}





**//Source/DirectX/FrameTimer.h**

\#pragma once

\#include <windows.h>



// フレーム毎の経過秒数（deltaTime）を計測する高精度タイマー

class FrameTimer

{

public:

&nbsp;   FrameTimer();



&nbsp;   // 1フレーム分の更新：前回時刻との差をとって秒に変換

&nbsp;   void Tick();



&nbsp;   // 今フレームのデルタ秒（double, 秒）

&nbsp;   double DeltaSeconds() const { return m\_deltaTime; }



private:

&nbsp;   LARGE\_INTEGER m\_prev{};

&nbsp;   LONGLONG      m\_frequency = 1;

&nbsp;   double        m\_deltaTime = 0.0;

};





**//Source/DirectX/GameObject.cpp**

\#include "Source/DirectX/GameObject.h"

using namespace DirectX;



bool GameObject::Initialize(Model\* model)

{

&nbsp;   if (!model) return false;

&nbsp;   m\_model = model;

&nbsp;   m\_enabled = true;

&nbsp;   m\_angleDegZ = 0.0f;

&nbsp;   m\_layer = 0;

&nbsp;   m\_tag.clear();

&nbsp;   return true;

}



void GameObject::SetPosition(const XMFLOAT3\& p)

{

&nbsp;   if (m\_model) m\_model->SetPosition(p);

}



void GameObject::SetRotationEuler(const XMFLOAT3\& rDegXYZ)

{

&nbsp;   if (m\_model) m\_model->SetRotationEuler(rDegXYZ);

&nbsp;   // 角度蓄積も同期（Zのみ）

&nbsp;   m\_angleDegZ = rDegXYZ.z;

}



void GameObject::SetScale(const XMFLOAT3\& s)

{

&nbsp;   if (m\_model) m\_model->SetScale(s);

}



void GameObject::AddRotationZRad(float rad)

{

&nbsp;   m\_angleDegZ += XMConvertToDegrees(rad);

&nbsp;   if (m\_model)

&nbsp;       m\_model->SetRotationEuler({ 0.0f, 0.0f, m\_angleDegZ });

}



void GameObject::AddRotationZDeg(float deg)

{

&nbsp;   m\_angleDegZ += deg;

&nbsp;   if (m\_model)

&nbsp;       m\_model->SetRotationEuler({ 0.0f, 0.0f, m\_angleDegZ });

}



void GameObject::Update(const Input\& /\*input\*/, float /\*deltaTime\*/)

{

&nbsp;   // 必要なら入力に応じた移動/回転/スケール変更などをここに追加

&nbsp;   // 例：キーで位置変更・ボタンで拡大など

}



void GameObject::Render(ID3D11DeviceContext\* ctx, const Camera\& cam)

{

&nbsp;   if (!m\_enabled || !m\_model) return;

&nbsp;   m\_model->Render(ctx, cam);

}





**//Source/DirectX/GameObject.h**

\#pragma once

\#include <string>

\#include <vector>

\#include <d3d11.h>

\#include <DirectXMath.h>

\#include "Source/DirectX/Model.h"

\#include "Source/DirectX/Camera.h"

\#include "Source/DirectX/Input.h"



//==================================================

// GameObject

// 役割：1つの「見た目」を持つ描画単位（Model参照）

// ・Transform（位置/回転/スケール）は Model 側に委譲

// ・Updateで挙動（入力に応じたサイズ変更など）を加え、Renderで描画

// ・Z軸回転の加算 API を用意（Scene の rotateSpeed を渡す用途）

//==================================================

class GameObject

{

public:

&nbsp;   GameObject() = default;

&nbsp;   ~GameObject() = default;



&nbsp;   // 初期化：描画対象モデルの参照を設定

&nbsp;   bool Initialize(Model\* model);



&nbsp;   // オブジェクト名

&nbsp;   void SetName(const std::wstring\& name) { m\_name = name; }

&nbsp;   const std::wstring\& GetName() const { return m\_name; }



&nbsp;   // タグ文字列

&nbsp;   void SetTag(const std::wstring\& tag) { m\_tag = tag; }

&nbsp;   const std::wstring\& GetTag() const { return m\_tag; }



&nbsp;   // レイヤ番号

&nbsp;   void SetLayer(int layer) { m\_layer = layer; }

&nbsp;   int  GetLayer() const { return m\_layer; }



&nbsp;   // 有効フラグ

&nbsp;   void SetEnabled(bool enabled) { m\_enabled = enabled; }

&nbsp;   bool IsEnabled() const { return m\_enabled; }





&nbsp;   // Model参照（必要なら直接アクセス）

&nbsp;   Model\* GetModel() { return m\_model; }



&nbsp;   // 変換ヘルパー（Model へ委譲）

&nbsp;   void SetPosition(const DirectX::XMFLOAT3\& p);

&nbsp;   void SetRotationEuler(const DirectX::XMFLOAT3\& rDegXYZ);

&nbsp;   void SetScale(const DirectX::XMFLOAT3\& s);



&nbsp;   // Z回転の加算（ラジアン/度）

&nbsp;   void AddRotationZRad(float rad); // radをdegへ変換して内部角度に加算

&nbsp;   void AddRotationZDeg(float deg); // 度数法の加算



&nbsp;   // 毎フレームの更新（必要なら入力に応じた挙動を追加）

&nbsp;   void Update(const Input\& input, float deltaTime);



&nbsp;   // 描画

&nbsp;   void Render(ID3D11DeviceContext\* ctx, const Camera\& cam);



private:

&nbsp;   std::wstring m\_name;        // オブジェクト名

&nbsp;   std::wstring m\_tag;         // タグ文字列（フィルタ用）

&nbsp;   int          m\_layer = 0;   // レイヤ番号（描画順等で使用予定）

&nbsp;   bool m\_enabled = true;      // 有効/無効



&nbsp;   Model\* m\_model = nullptr;   // 参照（所有しない）

&nbsp;   float m\_angleDegZ = 0.0f;   // Z軸角度の蓄積（度）

};





**//Source/DirectX/Input.cpp**

\#include "Source/DirectX/Input.h"

\#include <windowsx.h> 

\#include <cstring>



//==================================================

// Input 実装

// ・GetKeyboardState で 256 キーの最上位ビットが押下状態

// ・Pressed/Released を算出し、ラップ関数で利用

//==================================================

bool Input::Initialize(HWND hwnd)

{

&nbsp;   m\_hwnd = hwnd;

&nbsp;   ClearAll();

&nbsp;   return true;

}



void Input::ClearAll()

{

&nbsp;   // キーボード

&nbsp;   m\_curr.fill(0);

&nbsp;   m\_prev.fill(0);

&nbsp;   m\_pressed.fill(0);

&nbsp;   m\_released.fill(0);



&nbsp;   // マウス（ボタン）

&nbsp;   m\_mouseBtnCurr.fill(0);

&nbsp;   m\_mouseBtnPrev.fill(0);

&nbsp;   m\_mouseBtnPressed.fill(0);

&nbsp;   m\_mouseBtnReleased.fill(0);



&nbsp;   // マウス（座標・デルタ）

&nbsp;   m\_mousePos = { 0,0 };

&nbsp;   m\_mousePrev = { 0,0 };

&nbsp;   m\_mouseDelta = { 0,0 };



&nbsp;   // ホイール

&nbsp;   m\_wheelDelta = 0;



}



void Input::Update()

{

&nbsp;   // 直前状態を保存

&nbsp;   m\_prev = m\_curr;



&nbsp;   BYTE keys\[256];

&nbsp;   if (::GetKeyboardState(keys))

&nbsp;   {

&nbsp;       for (int i = 0; i < 256; ++i)

&nbsp;       {

&nbsp;           // 最上位ビットが 1 なら押下状態

&nbsp;           m\_curr\[i] = (keys\[i] \& 0x80) ? 1 : 0;

&nbsp;       }

&nbsp;   }



&nbsp;   // 押し/離しイベントの更新

&nbsp;   for (int i = 0; i < 256; ++i)

&nbsp;   {

&nbsp;       m\_pressed\[i] = (m\_curr\[i] \&\& !m\_prev\[i]) ? 1 : 0; // 今フレームで押された

&nbsp;       m\_released\[i] = (!m\_curr\[i] \&\& m\_prev\[i]) ? 1 : 0; // 今フレームで離された

&nbsp;   }



&nbsp;   // Mouse 更新（押下/離し）

&nbsp;   for (int i = 0; i < 3; ++i)

&nbsp;   {

&nbsp;       m\_mouseBtnPressed\[i] = (m\_mouseBtnCurr\[i] \&\& !m\_mouseBtnPrev\[i]) ? 1 : 0;

&nbsp;       m\_mouseBtnReleased\[i] = (!m\_mouseBtnCurr\[i] \&\& m\_mouseBtnPrev\[i]) ? 1 : 0;

&nbsp;   }

&nbsp;   m\_mouseBtnPrev = m\_mouseBtnCurr;

}



bool Input::IsKey(int vk) const { return m\_curr\[vk] != 0; }

bool Input::IsKeyUp(int vk) const { return m\_pressed\[vk] != 0; }

bool Input::IsKeyDown(int vk) const { return m\_released\[vk] != 0; }

bool Input::QuitRequested() const { return IsKeyUp(VK\_ESCAPE); }



bool Input::RotateLeft()  const { return IsKey(VK\_LEFT) || IsKey('A'); }

bool Input::RotateRight() const { return IsKey(VK\_RIGHT) || IsKey('D'); }

bool Input::ScaleUp()     const { return IsKey(VK\_UP) || IsKey('W'); }

bool Input::ScaleDown()   const { return IsKey(VK\_DOWN) || IsKey('S'); }





//==================================================

// マウスメッセージ受理（WndProc → Direct3D → Input）

//==================================================

void Input::OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam)

{

&nbsp;   switch (msg)

&nbsp;   {

&nbsp;   case WM\_LBUTTONDOWN: m\_mouseBtnCurr\[(int)MouseButton::Left] = 1;  break;

&nbsp;   case WM\_LBUTTONUP:   m\_mouseBtnCurr\[(int)MouseButton::Left] = 0;  break;

&nbsp;   case WM\_RBUTTONDOWN: m\_mouseBtnCurr\[(int)MouseButton::Right] = 1; break;

&nbsp;   case WM\_RBUTTONUP:   m\_mouseBtnCurr\[(int)MouseButton::Right] = 0; break;

&nbsp;   case WM\_MBUTTONDOWN: m\_mouseBtnCurr\[(int)MouseButton::Middle] = 1; break;

&nbsp;   case WM\_MBUTTONUP:   m\_mouseBtnCurr\[(int)MouseButton::Middle] = 0; break;



&nbsp;   case WM\_MOUSEMOVE:

&nbsp;   {

&nbsp;       // クライアント座標の x,y を取得

&nbsp;       POINT p{ GET\_X\_LPARAM(lParam), GET\_Y\_LPARAM(lParam) };

&nbsp;       // 移動量 = 今回 - 前回

&nbsp;       m\_mouseDelta.x = p.x - m\_mousePos.x;

&nbsp;       m\_mouseDelta.y = p.y - m\_mousePos.y;

&nbsp;       m\_mousePrev = m\_mousePos;

&nbsp;       m\_mousePos = p;

&nbsp;       break;

&nbsp;   }

&nbsp;   case WM\_MOUSEWHEEL:

&nbsp;   {

&nbsp;       // 120 で 1 ノッチ：積算（フレームの Update でリセットしない運用例）

&nbsp;       const short delta = GET\_WHEEL\_DELTA\_WPARAM(wParam);

&nbsp;       m\_wheelDelta += (int)delta;

&nbsp;       break;

&nbsp;   }

&nbsp;   default: break;

&nbsp;   }

}





**//Source/DirectX/Input.h**

\#pragma once

\#include <windows.h>

\#include <array>



//==================================================

// Input

// 役割：キーボード入力（GetKeyboardState）を簡易ラップ

// ・IsKey     ：現在押されている

// ・IsKeyUp   ：今フレームで押された（Pressed）

// ・IsKeyDown ：今フレームで離された（Released）

// ・Mouse：左/右/中ボタン・カーソル座標・フレーム間の移動量・ホイール

// ・QuitRequested：ESC で終了要求

//==================================================

class Input

{

public:

&nbsp;   Input() = default;

&nbsp;   ~Input() = default;



&nbsp;   bool Initialize(HWND hwnd);

&nbsp;   void Update();



&nbsp;   // - キーボード -

&nbsp;   bool IsKey(int vk) const;      // 現在押されている

&nbsp;   bool IsKeyUp(int vk) const;    // 今フレームで押された（Pressed）

&nbsp;   bool IsKeyDown(int vk) const;  // 今フレームで離された（Released）

&nbsp;   bool QuitRequested() const;    // ESC



&nbsp;   // 代表的な操作ラップ（お好みで増やせる）

&nbsp;   bool RotateLeft()  const; // ← または 'A'

&nbsp;   bool RotateRight() const; // → または 'D'

&nbsp;   bool ScaleUp()     const; // ↑ または 'W'

&nbsp;   bool ScaleDown()   const; // ↓ または 'S'



&nbsp;   // - マウス -

&nbsp;   enum class MouseButton { Left = 0, Right = 1, Middle = 2 };



&nbsp;   // ボタン状態

&nbsp;   bool IsMouse(MouseButton b)     const { return m\_mouseBtnCurr\[(int)b] != 0; }

&nbsp;   bool IsMouseUp(MouseButton b)   const { return m\_mouseBtnPressed\[(int)b] != 0; }

&nbsp;   bool IsMouseDown(MouseButton b) const { return m\_mouseBtnReleased\[(int)b] != 0; }



&nbsp;   // 位置・移動量（クライアント座標）

&nbsp;   POINT MousePos()   const { return m\_mousePos; }

&nbsp;   POINT MouseDelta() const { return m\_mouseDelta; }



&nbsp;   // ホイール（今フレームの合計デルタ：120単位が1ノッチ）

&nbsp;   int   WheelDelta() const { return m\_wheelDelta; }

&nbsp;   void  ClearWheel() { m\_wheelDelta = 0; } // フレーム終端でクリア用



&nbsp;   // WndProc から呼ぶ（マウスメッセージの受け口）

&nbsp;   void OnMouseMessage(UINT msg, WPARAM wParam, LPARAM lParam);



private:

&nbsp;   HWND m\_hwnd = nullptr;



&nbsp;   // - Keyboard -

&nbsp;   std::array<uint8\_t, 256> m\_curr{};     // 現在のキー状態（最上位ビット：押下）

&nbsp;   std::array<uint8\_t, 256> m\_prev{};     // 前フレームのキー状態

&nbsp;   std::array<uint8\_t, 256> m\_pressed{};  // 今フレームで押された

&nbsp;   std::array<uint8\_t, 256> m\_released{}; // 今フレームで離された



&nbsp;   void ClearAll();



&nbsp;   // - Mouse -

&nbsp;   std::array<uint8\_t, 3> m\_mouseBtnCurr{};     // L/R/M

&nbsp;   std::array<uint8\_t, 3> m\_mouseBtnPrev{};

&nbsp;   std::array<uint8\_t, 3> m\_mouseBtnPressed{};

&nbsp;   std::array<uint8\_t, 3> m\_mouseBtnReleased{};



&nbsp;   POINT m\_mousePos{ 0, 0 };

&nbsp;   POINT m\_mousePrev{ 0, 0 };

&nbsp;   POINT m\_mouseDelta{ 0, 0 };



&nbsp;   int   m\_wheelDelta{ 0 };  // 今フレーム合計（複数回の WM\_MOUSEWHEEL を加算）

};





**//Source/DirectX/Material.h**

\#pragma once

\#include <d3d11.h>



//==================================================

// Material

// 役割：ピクセルシェーダ（PS）へ渡すテクスチャ（SRV）とサンプラのペア

// ・既存の Texture（WIC読み込み + SRV/Sampler管理）と併用できます

// ・PSへバインドする簡易ラッパ

//==================================================

struct Material {

&nbsp;   ID3D11ShaderResourceView\* srv = nullptr; // t0

&nbsp;   ID3D11SamplerState\* sampler = nullptr; // s0



&nbsp;   // PSへバインド

&nbsp;   void BindPS(ID3D11DeviceContext\* ctx, UINT slot = 0) const {

&nbsp;       if (!ctx) return;

&nbsp;       if (srv)     ctx->PSSetShaderResources(slot, 1, \&srv);

&nbsp;       if (sampler) ctx->PSSetSamplers(slot, 1, \&sampler);

&nbsp;   }

};





**//Source/DirectX/Model.cpp**

\#include "Source/DirectX/Model.h"

\#undef max

\#undef min

using namespace DirectX;



bool Model::Initialize(ID3D11Device\* device, ShaderProgram\* shader, TransformCB\* transformCB)

{

&nbsp;   if (!device || !shader || !transformCB) return false;

&nbsp;   m\_shader = shader;

&nbsp;   m\_cb = transformCB;

&nbsp;   m\_pos = { 0,0,0 }; m\_rotDeg = { 0,0,0 }; m\_scale = { 1,1,1 };

&nbsp;   m\_texMgr = nullptr; m\_texIndex = -1; m\_srv = nullptr; m\_sampler = nullptr;

&nbsp;   m\_fbxLoaded = false;

&nbsp;   m\_localMin = { 0,0,0 }; m\_localMax = { 0,0,0 };

&nbsp;   return true;

}



bool Model::LoadFBX(ID3D11Device\* device, const wchar\_t\* fbxPath)

{

&nbsp;   m\_fbxLoaded = false;

&nbsp;   if (!m\_fbx.Initialize()) return false;

&nbsp;   if (!m\_fbx.LoadMesh(device, fbxPath)) return false;

&nbsp;   m\_fbx.GetLocalBounds(m\_localMin, m\_localMax); // ★ ローカル AABB を保持

&nbsp;   m\_fbxLoaded = true;

&nbsp;   return true;

}



void Model::SetTexture(Texture\* textureMgr, int activeIndex)

{

&nbsp;   m\_texMgr = textureMgr; m\_texIndex = activeIndex; m\_srv = nullptr; m\_sampler = nullptr;

}



void Model::SetSRVSampler(ID3D11ShaderResourceView\* srv, ID3D11SamplerState\* sampler)

{

&nbsp;   m\_srv = srv; m\_sampler = sampler; m\_texMgr = nullptr; m\_texIndex = -1;

}



void Model::SetPosition(const XMFLOAT3\& p) { m\_pos = p; }

void Model::SetRotationEuler(const XMFLOAT3\& r) { m\_rotDeg = r; }

void Model::SetScale(const XMFLOAT3\& s) { m\_scale = s; }



XMMATRIX Model::BuildWorld() const

{

&nbsp;   XMMATRIX T = XMMatrixTranslation(m\_pos.x, m\_pos.y, m\_pos.z);

&nbsp;   XMMATRIX Rx = XMMatrixRotationX(XMConvertToRadians(m\_rotDeg.x));

&nbsp;   XMMATRIX Ry = XMMatrixRotationY(XMConvertToRadians(m\_rotDeg.y));

&nbsp;   XMMATRIX Rz = XMMatrixRotationZ(XMConvertToRadians(m\_rotDeg.z));

&nbsp;   XMMATRIX S = XMMatrixScaling(m\_scale.x, m\_scale.y, m\_scale.z);

&nbsp;   return S \* (Rz \* Ry \* Rx) \* T;

}



void Model::BindTexturePS(ID3D11DeviceContext\* ctx) const

{

&nbsp;   if (!ctx) return;

&nbsp;   if (m\_srv || m\_sampler)

&nbsp;   {

&nbsp;       ID3D11ShaderResourceView\* srv = m\_srv;

&nbsp;       ID3D11SamplerState\* smp = m\_sampler;

&nbsp;       if (srv) ctx->PSSetShaderResources(0, 1, \&srv);

&nbsp;       if (smp) ctx->PSSetSamplers(0, 1, \&smp);

&nbsp;       return;

&nbsp;   }

&nbsp;   if (m\_texMgr \&\& m\_texIndex >= 0)

&nbsp;   {

&nbsp;       const\_cast<Texture\*>(m\_texMgr)->SetActive(m\_texIndex);

&nbsp;       m\_texMgr->BindPS(ctx, 0);

&nbsp;   }

}



void Model::Render(ID3D11DeviceContext\* ctx, const Camera\& cam)

{

&nbsp;   if (!ctx || !m\_shader || !m\_cb) return;



&nbsp;   m\_shader->Set(ctx);



&nbsp;   XMMATRIX world = BuildWorld();

&nbsp;   XMMATRIX view = cam.GetView();

&nbsp;   XMMATRIX proj = cam.GetProj();

&nbsp;   XMMATRIX wvp = world \* view \* proj;

&nbsp;   m\_cb->Update(ctx, wvp, world);

&nbsp;   m\_cb->BindVS(ctx); // b0



&nbsp;   BindTexturePS(ctx);



&nbsp;   if (m\_fbxLoaded) m\_fbx.Draw(ctx);

}



// ★ 追加：ワールド AABB（回転込み）

void Model::ComputeWorldAABB(AABB\& out) const

{

&nbsp;   // ローカル AABB の 8 コーナーを列挙

&nbsp;   const float xmin = m\_localMin.x, ymin = m\_localMin.y, zmin = m\_localMin.z;

&nbsp;   const float xmax = m\_localMax.x, ymax = m\_localMax.y, zmax = m\_localMax.z;



&nbsp;   const XMVECTOR corners\[8] = {

&nbsp;       XMVectorSet(xmin, ymin, zmin, 1), XMVectorSet(xmax, ymin, zmin, 1),

&nbsp;       XMVectorSet(xmin, ymax, zmin, 1), XMVectorSet(xmax, ymax, zmin, 1),

&nbsp;       XMVectorSet(xmin, ymin, zmax, 1), XMVectorSet(xmax, ymin, zmax, 1),

&nbsp;       XMVectorSet(xmin, ymax, zmax, 1), XMVectorSet(xmax, ymax, zmax, 1),

&nbsp;   };



&nbsp;   XMMATRIX W = BuildWorld();

&nbsp;   XMFLOAT3 bmin{ +FLT\_MAX, +FLT\_MAX, +FLT\_MAX };

&nbsp;   XMFLOAT3 bmax{ -FLT\_MAX, -FLT\_MAX, -FLT\_MAX };



&nbsp;   for (int i = 0; i < 8; ++i)

&nbsp;   {

&nbsp;       XMVECTOR w = XMVector3TransformCoord(corners\[i], W);

&nbsp;       XMFLOAT3 p; XMStoreFloat3(\&p, w);

&nbsp;       bmin.x = std::min(bmin.x, p.x);

&nbsp;       bmin.y = std::min(bmin.y, p.y);

&nbsp;       bmin.z = std::min(bmin.z, p.z);

&nbsp;       bmax.x = std::max(bmax.x, p.x);

&nbsp;       bmax.y = std::max(bmax.y, p.y);

&nbsp;       bmax.z = std::max(bmax.z, p.z);

&nbsp;   }



&nbsp;   out.min = bmin; out.max = bmax;

}



void Model::Release()

{

&nbsp;   if (m\_fbxLoaded) { m\_fbx.Release(); m\_fbxLoaded = false; }

&nbsp;   m\_shader = nullptr; m\_cb = nullptr;

&nbsp;   m\_texMgr = nullptr; m\_texIndex = -1;

&nbsp;   m\_srv = nullptr; m\_sampler = nullptr;

&nbsp;   m\_localMin = { 0,0,0 }; m\_localMax = { 0,0,0 };

}





**//Source/DirectX/Model.h**

\#pragma once

\#include <d3d11.h>

\#include <DirectXMath.h>

\#include <wrl/client.h>

\#include "Source/DirectX/ShaderProgram.h"

\#include "Source/DirectX/TransformCB.h"

\#include "Source/DirectX/Texture.h"

\#include "Source/DirectX/FBX.h"

\#include "Source/DirectX/Camera.h"

\#include "Source/DirectX/Material.h"

\#include "Source/DirectX/PhysicsWorld.h" // AABB 定義を利用



//==================================================

// Model（FBX 専用）

// 変更点：FBX から得たローカル AABB を保持し、

//         BuildWorld を使って 8 コーナーを変換 → ワールド AABB を算出する API を追加。

//==================================================

class Model

{

public:

&nbsp;   Model() = default;

&nbsp;   ~Model() { Release(); }



&nbsp;   bool Initialize(ID3D11Device\* device, ShaderProgram\* shader, TransformCB\* transformCB);

&nbsp;   bool LoadFBX(ID3D11Device\* device, const wchar\_t\* fbxPath);



&nbsp;   void SetTexture(Texture\* textureMgr, int activeIndex);

&nbsp;   void SetSRVSampler(ID3D11ShaderResourceView\* srv, ID3D11SamplerState\* sampler);

&nbsp;   void SetMaterial(const Material\& mat) {

&nbsp;       m\_srv = mat.srv; m\_sampler = mat.sampler; m\_texMgr = nullptr; m\_texIndex = -1;

&nbsp;   }



&nbsp;   // 変換

&nbsp;   void SetPosition(const DirectX::XMFLOAT3\& p);

&nbsp;   void SetRotationEuler(const DirectX::XMFLOAT3\& rDegXYZ);

&nbsp;   void SetScale(const DirectX::XMFLOAT3\& s);



&nbsp;   // 描画

&nbsp;   void Render(ID3D11DeviceContext\* ctx, const Camera\& cam);



&nbsp;   // 後始末

&nbsp;   void Release();



&nbsp;   // 位置取得

&nbsp;   DirectX::XMFLOAT3 GetPosition() const { return m\_pos; }

&nbsp;   DirectX::XMFLOAT3 GetScale()    const { return m\_scale; }

&nbsp;   DirectX::XMFLOAT3 GetRotationDeg() const { return m\_rotDeg; }



&nbsp;   // ★ 追加：ワールド AABB（回転込みで正確）

&nbsp;   void ComputeWorldAABB(AABB\& out) const;



private:

&nbsp;   ShaderProgram\* m\_shader = nullptr;

&nbsp;   TransformCB\* m\_cb = nullptr;



&nbsp;   FBX   m\_fbx;

&nbsp;   bool  m\_fbxLoaded = false;



&nbsp;   // ローカル AABB（FBX 読み込み時にセット）

&nbsp;   DirectX::XMFLOAT3 m\_localMin{ 0,0,0 };

&nbsp;   DirectX::XMFLOAT3 m\_localMax{ 0,0,0 };



&nbsp;   // テクスチャ

&nbsp;   Texture\* m\_texMgr = nullptr;

&nbsp;   int                       m\_texIndex = -1;

&nbsp;   ID3D11ShaderResourceView\* m\_srv = nullptr;

&nbsp;   ID3D11SamplerState\* m\_sampler = nullptr;



&nbsp;   // 変換

&nbsp;   DirectX::XMFLOAT3 m\_pos{ 0,0,0 };

&nbsp;   DirectX::XMFLOAT3 m\_rotDeg{ 0,0,0 };

&nbsp;   DirectX::XMFLOAT3 m\_scale{ 1,1,1 };



&nbsp;   DirectX::XMMATRIX BuildWorld() const;

&nbsp;   void BindTexturePS(ID3D11DeviceContext\* ctx) const;

};





**//Source/DirectX/PhysicsWorld.cpp**

\#include "Source/DirectX/PhysicsWorld.h"

using namespace DirectX;



void PhysicsWorld::AddStaticAABB(const XMFLOAT3\& min, const XMFLOAT3\& max)

{

&nbsp;   m\_staticAABBs.push\_back({ min, max });

}



// 線分 vs AABB（Slab 法の簡易版）

static bool IntersectSegmentAABB(FXMVECTOR p0, FXMVECTOR p1, const AABB\& aabb, float\& tminOut)

{

&nbsp;   XMVECTOR bmin = XMLoadFloat3(\&aabb.min);

&nbsp;   XMVECTOR bmax = XMLoadFloat3(\&aabb.max);

&nbsp;   XMVECTOR d = XMVectorSubtract(p1, p0);

&nbsp;   float tmin = 0.0f, tmax = 1.0f;



&nbsp;   for (int axis = 0; axis < 3; ++axis)

&nbsp;   {

&nbsp;       float p0a = XMVectorGetByIndex(p0, axis);

&nbsp;       float da = XMVectorGetByIndex(d, axis);

&nbsp;       float minA = XMVectorGetByIndex(bmin, axis);

&nbsp;       float maxA = XMVectorGetByIndex(bmax, axis);



&nbsp;       if (fabsf(da) < 1e-6f)

&nbsp;       {

&nbsp;           if (p0a < minA || p0a > maxA) return false;

&nbsp;       }

&nbsp;       else

&nbsp;       {

&nbsp;           float ood = 1.0f / da;

&nbsp;           float t1 = (minA - p0a) \* ood;

&nbsp;           float t2 = (maxA - p0a) \* ood;

&nbsp;           if (t1 > t2) std::swap(t1, t2);

&nbsp;           if (t1 > tmin) tmin = t1;

&nbsp;           if (t2 < tmax) tmax = t2;

&nbsp;           if (tmin > tmax) return false;

&nbsp;       }

&nbsp;   }

&nbsp;   tminOut = tmin;

&nbsp;   return true;

}



RayHit PhysicsWorld::RaycastAABB(FXMVECTOR start, FXMVECTOR end) const

{

&nbsp;   RayHit out{};

&nbsp;   float bestT = 1.0f;

&nbsp;   for (const auto\& box : m\_staticAABBs)

&nbsp;   {

&nbsp;       float tmin = 0.0f;

&nbsp;       if (IntersectSegmentAABB(start, end, box, tmin))

&nbsp;       {

&nbsp;           if (tmin >= 0.0f \&\& tmin <= bestT)

&nbsp;           {

&nbsp;               bestT = tmin;

&nbsp;               out.hit = true;

&nbsp;           }

&nbsp;       }

&nbsp;   }

&nbsp;   out.fraction = bestT;

&nbsp;   return out;

}



RayHit PhysicsWorld::SweepSphereAABB(FXMVECTOR start, FXMVECTOR end, float radius) const

{

&nbsp;   RayHit out{};

&nbsp;   float bestT = 1.0f;

&nbsp;   for (const auto\& box : m\_staticAABBs)

&nbsp;   {

&nbsp;       // AABB を半径ぶん膨張

&nbsp;       AABB expanded;

&nbsp;       expanded.min = { box.min.x - radius, box.min.y - radius, box.min.z - radius };

&nbsp;       expanded.max = { box.max.x + radius, box.max.y + radius, box.max.z + radius };



&nbsp;       float tmin = 0.0f;

&nbsp;       if (IntersectSegmentAABB(start, end, expanded, tmin))

&nbsp;       {

&nbsp;           if (tmin >= 0.0f \&\& tmin <= bestT)

&nbsp;           {

&nbsp;               bestT = tmin; out.hit = true;

&nbsp;           }

&nbsp;       }

&nbsp;   }

&nbsp;   out.fraction = bestT;

&nbsp;   return out;

}



float PhysicsWorld::ResolveCapsuleGround(const XMFLOAT3\& pos, float radius, float halfHeight) const

{

&nbsp;   float pushUp = 0.0f;

&nbsp;   float footY = pos.y - halfHeight; // 旧式：底面 ≒ 胴の下面（従来コード互換）



&nbsp;   for (const auto\& box : m\_staticAABBs)

&nbsp;   {

&nbsp;       if (footY < box.max.y \&\&

&nbsp;           pos.x >= box.min.x \&\& pos.x <= box.max.x \&\&

&nbsp;           pos.z >= box.min.z \&\& pos.z <= box.max.z)

&nbsp;       {

&nbsp;           pushUp = std::max(pushUp, box.max.y + radius - footY);

&nbsp;       }

&nbsp;   }

&nbsp;   return pushUp;

}



float PhysicsWorld::ResolveCapsuleCeiling(const XMFLOAT3\& pos, float radius, float halfHeight) const

{

&nbsp;   float pushDown = 0.0f;

&nbsp;   float headY = pos.y + halfHeight; // 胴の上面（旧式互換）



&nbsp;   for (const auto\& box : m\_staticAABBs)

&nbsp;   {

&nbsp;       if (headY > box.min.y \&\&

&nbsp;           pos.x >= box.min.x \&\& pos.x <= box.max.x \&\&

&nbsp;           pos.z >= box.min.z \&\& pos.z <= box.max.z)

&nbsp;       {

&nbsp;           // 頭が箱の下面を超えている分だけ下げる

&nbsp;           pushDown = std::max(pushDown, headY - (box.min.y - radius));

&nbsp;       }

&nbsp;   }

&nbsp;   return pushDown;

}





**//Source/DirectX/PhysicsWorld.h**

\#pragma once

\#include <DirectXMath.h>

\#include <vector>



//==================================================

// PhysicsWorld

// 役割：最小限の静的 AABB 群に対する衝突ヘルパ。

// 既存APIに加えて：

//  - StaticAABBs() : AABB 配列の const 参照（プレイヤー側の簡易解決で使用）

//  - ResolveCapsuleCeiling(...) : 天井側の押し下げ量を返す

//==================================================

struct AABB {

&nbsp;   DirectX::XMFLOAT3 min;

&nbsp;   DirectX::XMFLOAT3 max;

};



struct RayHit {

&nbsp;   bool  hit = false;

&nbsp;   float fraction = 1.0f; // 0=始点、1=終点

};



class PhysicsWorld {

public:

&nbsp;   void Initialize() { m\_staticAABBs.clear(); }

&nbsp;   void AddStaticAABB(const DirectX::XMFLOAT3\& min, const DirectX::XMFLOAT3\& max);



&nbsp;   // 既存：線分 Raycast（最短 t を返す）

&nbsp;   RayHit RaycastAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end) const;



&nbsp;   // 既存：球スイープ（水平移動向けの簡易版）

&nbsp;   RayHit SweepSphereAABB(DirectX::FXMVECTOR start, DirectX::FXMVECTOR end, float radius) const;



&nbsp;   // 既存：接地（カプセル下端の押し上げ量）

&nbsp;   float ResolveCapsuleGround(const DirectX::XMFLOAT3\& pos, float radius, float halfHeight) const;



&nbsp;   // ★追加：天井（カプセル上端の押し下げ量）

&nbsp;   float ResolveCapsuleCeiling(const DirectX::XMFLOAT3\& pos, float radius, float halfHeight) const;



&nbsp;   // ★追加：AABB 配列の const 参照（円 vs AABB の押し出しに使用）

&nbsp;   const std::vector<AABB>\& StaticAABBs() const { return m\_staticAABBs; }



private:

&nbsp;   std::vector<AABB> m\_staticAABBs;

};





**//Source/DirectX/RenderStateMG.cpp**

\#include "Source/DirectX/RenderStateMG.h"



//==================================================

// RenderStateMG 実装

// ・各ステートを生成し、簡易APIでバインド

//==================================================

bool RenderStateMG::Initialize(ID3D11Device\* device)

{

&nbsp;   if (!device) return false;



&nbsp;   // 深度ステート（深度有効／書き込みあり／LESS）

&nbsp;   {

&nbsp;       D3D11\_DEPTH\_STENCIL\_DESC dsd{};

&nbsp;       dsd.DepthEnable = TRUE;

&nbsp;       dsd.DepthWriteMask = D3D11\_DEPTH\_WRITE\_MASK\_ALL;

&nbsp;       dsd.DepthFunc = D3D11\_COMPARISON\_LESS;

&nbsp;       dsd.StencilEnable = FALSE;

&nbsp;       if (FAILED(device->CreateDepthStencilState(\&dsd, \&m\_dssDefault))) return false;

&nbsp;   }



&nbsp;   // ラスタライザ（裏面カリング／SOLID）

&nbsp;   {

&nbsp;       D3D11\_RASTERIZER\_DESC rsd{};

&nbsp;       rsd.FillMode = D3D11\_FILL\_SOLID;

&nbsp;       rsd.CullMode = D3D11\_CULL\_BACK;

&nbsp;       rsd.DepthClipEnable = TRUE; // クリップ有効

&nbsp;       if (FAILED(device->CreateRasterizerState(\&rsd, \&m\_rsSolidBack))) return false;

&nbsp;   }

&nbsp;   // ワイヤフレーム

&nbsp;   {

&nbsp;       D3D11\_RASTERIZER\_DESC rsd{};

&nbsp;       rsd.FillMode = D3D11\_FILL\_WIREFRAME;

&nbsp;       rsd.CullMode = D3D11\_CULL\_NONE;

&nbsp;       rsd.DepthClipEnable = TRUE;

&nbsp;       if (FAILED(device->CreateRasterizerState(\&rsd, \&m\_rsWireframe))) return false;

&nbsp;   }



&nbsp;   // ブレンド（不透明）

&nbsp;   {

&nbsp;       D3D11\_BLEND\_DESC bd{};

&nbsp;       bd.AlphaToCoverageEnable = FALSE;

&nbsp;       bd.IndependentBlendEnable = FALSE;

&nbsp;       auto\& rt = bd.RenderTarget\[0];

&nbsp;       rt.BlendEnable = FALSE;

&nbsp;       rt.RenderTargetWriteMask = D3D11\_COLOR\_WRITE\_ENABLE\_ALL;

&nbsp;       if (FAILED(device->CreateBlendState(\&bd, \&m\_bsOpaque))) return false;

&nbsp;   }

&nbsp;   // ブレンド（アルファ）

&nbsp;   {

&nbsp;       D3D11\_BLEND\_DESC bd{};

&nbsp;       bd.AlphaToCoverageEnable = FALSE;

&nbsp;       bd.IndependentBlendEnable = FALSE;

&nbsp;       auto\& rt = bd.RenderTarget\[0];

&nbsp;       rt.BlendEnable = TRUE;

&nbsp;       rt.SrcBlend = D3D11\_BLEND\_SRC\_ALPHA;

&nbsp;       rt.DestBlend = D3D11\_BLEND\_INV\_SRC\_ALPHA;

&nbsp;       rt.BlendOp = D3D11\_BLEND\_OP\_ADD;

&nbsp;       rt.SrcBlendAlpha = D3D11\_BLEND\_ONE;

&nbsp;       rt.DestBlendAlpha = D3D11\_BLEND\_INV\_SRC\_ALPHA;

&nbsp;       rt.BlendOpAlpha = D3D11\_BLEND\_OP\_ADD;

&nbsp;       rt.RenderTargetWriteMask = D3D11\_COLOR\_WRITE\_ENABLE\_ALL;

&nbsp;       if (FAILED(device->CreateBlendState(\&bd, \&m\_bsAlpha))) return false;

&nbsp;   }



&nbsp;   return true;

}



void RenderStateMG::BindDefaultOpaque(ID3D11DeviceContext\* ctx)

{

&nbsp;   if (!ctx) return;

&nbsp;   ctx->OMSetDepthStencilState(m\_dssDefault, 0);

&nbsp;   FLOAT blendFactor\[4] = { 0,0,0,0 };

&nbsp;   ctx->OMSetBlendState(m\_bsOpaque, blendFactor, 0xFFFFFFFF);

&nbsp;   ctx->RSSetState(m\_rsSolidBack);

}



void RenderStateMG::BindAlphaBlend(ID3D11DeviceContext\* ctx)

{

&nbsp;   if (!ctx) return;

&nbsp;   ctx->OMSetDepthStencilState(m\_dssDefault, 0);

&nbsp;   FLOAT blendFactor\[4] = { 0,0,0,0 };

&nbsp;   ctx->OMSetBlendState(m\_bsAlpha, blendFactor, 0xFFFFFFFF);

&nbsp;   ctx->RSSetState(m\_rsSolidBack);

}



void RenderStateMG::BindWireframe(ID3D11DeviceContext\* ctx)

{

&nbsp;   if (!ctx) return;

&nbsp;   ctx->OMSetDepthStencilState(m\_dssDefault, 0);

&nbsp;   FLOAT blendFactor\[4] = { 0,0,0,0 };

&nbsp;   ctx->OMSetBlendState(m\_bsOpaque, blendFactor, 0xFFFFFFFF);

&nbsp;   ctx->RSSetState(m\_rsWireframe);

}



void RenderStateMG::Release()

{

&nbsp;   if (m\_dssDefault) { m\_dssDefault->Release(); m\_dssDefault = nullptr; }

&nbsp;   if (m\_rsSolidBack) { m\_rsSolidBack->Release(); m\_rsSolidBack = nullptr; }

&nbsp;   if (m\_rsWireframe) { m\_rsWireframe->Release(); m\_rsWireframe = nullptr; }

&nbsp;   if (m\_bsOpaque) { m\_bsOpaque->Release(); m\_bsOpaque = nullptr; }

&nbsp;   if (m\_bsAlpha) { m\_bsAlpha->Release(); m\_bsAlpha = nullptr; }

}





**//Source/DirectX/RenderStateMG.h**

\#pragma once

\#include <d3d11.h>



//==================================================

// RenderStateMG（Manager）

// 役割：D3D11 の各種ステート（深度・ラスタ・ブレンド）を作成・バインドする

// ・既定の不透明描画／半透明描画／ワイヤフレーム切替を提供

// ・今後、シャドウ用（深度比較）や二面描画などもここに追加予定

//==================================================

class RenderStateMG {

public:

&nbsp;   RenderStateMG() = default;

&nbsp;   ~RenderStateMG() { Release(); }



&nbsp;   bool Initialize(ID3D11Device\* device);

&nbsp;   void Release();



&nbsp;   // 既定の不透明描画（深度あり・裏面カリング・ブレンド無効）

&nbsp;   void BindDefaultOpaque(ID3D11DeviceContext\* ctx);



&nbsp;   // 半透明用（アルファブレンド有効）

&nbsp;   void BindAlphaBlend(ID3D11DeviceContext\* ctx);



&nbsp;   // ワイヤフレーム（デバッグ用）

&nbsp;   void BindWireframe(ID3D11DeviceContext\* ctx);



private:

&nbsp;   ID3D11DepthStencilState\* m\_dssDefault = nullptr;

&nbsp;   ID3D11RasterizerState\* m\_rsSolidBack = nullptr;

&nbsp;   ID3D11RasterizerState\* m\_rsWireframe = nullptr;

&nbsp;   ID3D11BlendState\* m\_bsOpaque = nullptr;

&nbsp;   ID3D11BlendState\* m\_bsAlpha = nullptr;

};





**//Source/DirectX/ShaderProgram.cpp**

\#include "Source/DirectX/ShaderProgram.h"

\#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

using namespace DirectX;



// デバッグ出力

static void DBG(const wchar\_t\* msg) { OutputDebugStringW(msg); }



bool ShaderProgram::Initialize(ID3D11Device\* device, const wchar\_t\* hlslPath, ShaderType type)

{

&nbsp;   if (!device || !hlslPath) return false;

&nbsp;   m\_type = type;



&nbsp;   switch (type)

&nbsp;   {

&nbsp;   case ShaderType::BasicTextured:

&nbsp;       return CreateBasic(device, hlslPath);

&nbsp;   case ShaderType::Skinned:

&nbsp;       if (!CreateSkinned(device, hlslPath)) return false;

&nbsp;       return true;

&nbsp;   default:

&nbsp;       return false;

&nbsp;   }

}



bool ShaderProgram::CreateBasic(ID3D11Device\* device, const wchar\_t\* hlslPath)

{

&nbsp;   ComPtr<ID3DBlob> vsBlob, psBlob, err;



&nbsp;   // VS（VSTex）

&nbsp;   HRESULT hr = D3DCompileFromFile(

&nbsp;       hlslPath, nullptr, D3D\_COMPILE\_STANDARD\_FILE\_INCLUDE,

&nbsp;       "VSTex", "vs\_5\_0", 0, 0, vsBlob.GetAddressOf(), err.GetAddressOf());

&nbsp;   if (FAILED(hr))

&nbsp;   {

&nbsp;       DBG(L"\[ShaderProgram] Basic VS compile failed.\\n");

&nbsp;       if (err) OutputDebugStringA((char\*)err->GetBufferPointer());

&nbsp;       return false;

&nbsp;   }

&nbsp;   hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, \&m\_vs);

&nbsp;   if (FAILED(hr)) return false;



&nbsp;   // PS（PSTex）

&nbsp;   err.Reset();

&nbsp;   hr = D3DCompileFromFile(

&nbsp;       hlslPath, nullptr, D3D\_COMPILE\_STANDARD\_FILE\_INCLUDE,

&nbsp;       "PSTex", "ps\_5\_0", 0, 0, psBlob.GetAddressOf(), err.GetAddressOf());

&nbsp;   if (FAILED(hr))

&nbsp;   {

&nbsp;       DBG(L"\[ShaderProgram] Basic PS compile failed.\\n");

&nbsp;       if (err) OutputDebugStringA((char\*)err->GetBufferPointer());

&nbsp;       return false;

&nbsp;   }

&nbsp;   hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, \&m\_ps);

&nbsp;   if (FAILED(hr)) return false;



&nbsp;   // 入力レイアウト（POSITION + TEXCOORD）

&nbsp;   D3D11\_INPUT\_ELEMENT\_DESC layout\[] = {

&nbsp;       { "POSITION", 0, DXGI\_FORMAT\_R32G32B32\_FLOAT, 0,  0, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;       { "TEXCOORD", 0, DXGI\_FORMAT\_R32G32\_FLOAT,    0, 12, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;   };

&nbsp;   hr = device->CreateInputLayout(layout, (UINT)\_countof(layout),

&nbsp;       vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), \&m\_layout);

&nbsp;   if (FAILED(hr) || !m\_layout) return false;



&nbsp;   return true;

}



bool ShaderProgram::CreateSkinned(ID3D11Device\* device, const wchar\_t\* hlslPath)

{

&nbsp;   ComPtr<ID3DBlob> vsBlob, psBlob, err;



&nbsp;   // VS（VS\_Skin）

&nbsp;   HRESULT hr = D3DCompileFromFile(

&nbsp;       hlslPath, nullptr, D3D\_COMPILE\_STANDARD\_FILE\_INCLUDE,

&nbsp;       "VS\_Skin", "vs\_5\_0", 0, 0, vsBlob.GetAddressOf(), err.GetAddressOf());

&nbsp;   if (FAILED(hr))

&nbsp;   {

&nbsp;       DBG(L"\[ShaderProgram] Skinned VS compile failed.\\n");

&nbsp;       return false;

&nbsp;   }

&nbsp;   hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, \&m\_vs);

&nbsp;   if (FAILED(hr)) return false;



&nbsp;   // PS（PS\_Skin）

&nbsp;   err.Reset();

&nbsp;   hr = D3DCompileFromFile(

&nbsp;       hlslPath, nullptr, D3D\_COMPILE\_STANDARD\_FILE\_INCLUDE,

&nbsp;       "PS\_Skin", "ps\_5\_0", 0, 0, psBlob.GetAddressOf(), err.GetAddressOf());

&nbsp;   if (FAILED(hr))

&nbsp;   {

&nbsp;       DBG(L"\[ShaderProgram] Skinned PS compile failed.\\n");

&nbsp;       return false;

&nbsp;   }

&nbsp;   hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, \&m\_ps);

&nbsp;   if (FAILED(hr)) return false;



&nbsp;   // 入力レイアウト（POSITION/NORMAL/TEXCOORD/BLENDINDICES/BLENDWEIGHT）

&nbsp;   D3D11\_INPUT\_ELEMENT\_DESC layout\[] = {

&nbsp;       { "POSITION",     0, DXGI\_FORMAT\_R32G32B32\_FLOAT,    0,  0, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;       { "NORMAL",       0, DXGI\_FORMAT\_R32G32B32\_FLOAT,    0, 12, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;       { "TEXCOORD",     0, DXGI\_FORMAT\_R32G32\_FLOAT,       0, 24, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;       { "BLENDINDICES", 0, DXGI\_FORMAT\_R32G32B32A32\_UINT,  0, 32, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;       { "BLENDWEIGHT",  0, DXGI\_FORMAT\_R32G32B32A32\_FLOAT, 0, 48, D3D11\_INPUT\_PER\_VERTEX\_DATA, 0 },

&nbsp;   };

&nbsp;   hr = device->CreateInputLayout(layout, (UINT)\_countof(layout),

&nbsp;       vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), \&m\_layout);

&nbsp;   if (FAILED(hr) || !m\_layout) return false;



&nbsp;   // Bones CB（b2）

&nbsp;   if (!CreateBonesBuffer(device)) return false;

&nbsp;   return true;

}



bool ShaderProgram::CreateBonesBuffer(ID3D11Device\* device)

{

&nbsp;   D3D11\_BUFFER\_DESC bd{};

&nbsp;   bd.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;   bd.ByteWidth = sizeof(BonesCBData);

&nbsp;   bd.BindFlags = D3D11\_BIND\_CONSTANT\_BUFFER;

&nbsp;   HRESULT hr = device->CreateBuffer(\&bd, nullptr, \&m\_cbBones);

&nbsp;   return SUCCEEDED(hr) \&\& (m\_cbBones != nullptr);

}



void ShaderProgram::Set(ID3D11DeviceContext\* ctx)

{

&nbsp;   ctx->IASetInputLayout(m\_layout);

&nbsp;   ctx->VSSetShader(m\_vs, nullptr, 0);

&nbsp;   ctx->PSSetShader(m\_ps, nullptr, 0);

}



void ShaderProgram::UpdateBones(ID3D11DeviceContext\* ctx, const XMMATRIX\* bones, int count)

{

&nbsp;   if (m\_type != ShaderType::Skinned) return;

&nbsp;   if (!ctx || !bones || !m\_cbBones) return;



&nbsp;   BonesCBData data{};

&nbsp;   int n = (count <= m\_boneCapacity) ? count : m\_boneCapacity;

&nbsp;   for (int i = 0; i < n; ++i)

&nbsp;   {

&nbsp;       XMStoreFloat4x4(\&data.palette\[i], XMMatrixTranspose(bones\[i])); // HLSL（列メジャー）へ転置

&nbsp;   }

&nbsp;   ctx->UpdateSubresource(m\_cbBones, 0, nullptr, \&data, 0, 0);

}



void ShaderProgram::BindBonesVS(ID3D11DeviceContext\* ctx)

{

&nbsp;   if (m\_type != ShaderType::Skinned) return;

&nbsp;   if (!ctx || !m\_cbBones) return;

&nbsp;   ctx->VSSetConstantBuffers(2, 1, \&m\_cbBones); // b2

}



void ShaderProgram::Release()

{

&nbsp;   if (m\_vs) { m\_vs->Release();      m\_vs = nullptr; }

&nbsp;   if (m\_ps) { m\_ps->Release();      m\_ps = nullptr; }

&nbsp;   if (m\_layout) { m\_layout->Release();  m\_layout = nullptr; }

&nbsp;   if (m\_cbBones) { m\_cbBones->Release(); m\_cbBones = nullptr; }

}





**//Source/DirectX/ShaderProgram.h**

\#pragma once

\#include <d3d11.h>

\#include <d3dcompiler.h>

\#include <DirectXMath.h>



//==================================================

// ShaderProgram（統合シェーダラッパ）

// 役割：Basic（非スキン）/ Skinned（スキン）いずれの VS/PS/InputLayout を生成・設定。

//      - Initialize(device, hlslPath, ShaderType) で種類を切替

//      - Set(ctx)        : IA/VS/PS を適用

//      - UpdateBones/BindBonesVS : Skinned のみ有効（Basic では no-op）

// 依存：

//   \* Basic  : BasicShader.hlsl の "VSTex"/"PSTex"

//   \* Skinned: SkinningShader.hlsl の "VS\_Skin"/"PS\_Skin"

//==================================================

class ShaderProgram

{

public:

&nbsp;   enum class ShaderType { BasicTextured, Skinned };



&nbsp;   ShaderProgram() = default;

&nbsp;   ~ShaderProgram() { Release(); }



&nbsp;   bool Initialize(ID3D11Device\* device, const wchar\_t\* hlslPath, ShaderType type);

&nbsp;   void Set(ID3D11DeviceContext\* ctx);

&nbsp;   void Release();



&nbsp;   // --- Skinned の場合のみ意味を持つ API（Basic では安全に無視される） ---

&nbsp;   void UpdateBones(ID3D11DeviceContext\* ctx, const DirectX::XMMATRIX\* bones, int count);

&nbsp;   void BindBonesVS(ID3D11DeviceContext\* ctx);



&nbsp;   ShaderType Type() const { return m\_type; }



private:

&nbsp;   ShaderType          m\_type = ShaderType::BasicTextured;

&nbsp;   ID3D11VertexShader\* m\_vs = nullptr;

&nbsp;   ID3D11PixelShader\* m\_ps = nullptr;

&nbsp;   ID3D11InputLayout\* m\_layout = nullptr;



&nbsp;   // b2: Bones パレット（Skinned のときのみ確保）

&nbsp;   struct BonesCBData { DirectX::XMFLOAT4X4 palette\[64]; };

&nbsp;   ID3D11Buffer\* m\_cbBones = nullptr;

&nbsp;   int m\_boneCapacity = 64;



&nbsp;   bool CreateBasic(ID3D11Device\* device, const wchar\_t\* hlslPath);

&nbsp;   bool CreateSkinned(ID3D11Device\* device, const wchar\_t\* hlslPath);



&nbsp;   bool CreateBonesBuffer(ID3D11Device\* device);

};





**//Source/DirectX/SimpleHUD.cpp**

\#include "Source/DirectX/SimpleHUD.h"



bool SimpleHUD::Initialize(HWND hWnd)

{

&nbsp;   m\_hWnd = hWnd;

&nbsp;   m\_lines.clear();

&nbsp;   return (m\_hWnd != nullptr);

}



void SimpleHUD::Shutdown()

{

&nbsp;   m\_lines.clear();

&nbsp;   m\_hWnd = nullptr;

}



void SimpleHUD::AddLine(const std::wstring\& text)

{

&nbsp;   m\_lines.push\_back(text);

}



void SimpleHUD::Render()

{

&nbsp;   if (!m\_hWnd) return;



&nbsp;   // 即時描画（WM\_PAINT 無視の簡易HUD）

&nbsp;   HDC hdc = GetDC(m\_hWnd);

&nbsp;   if (!hdc) return;



&nbsp;   RECT rc{};

&nbsp;   GetClientRect(m\_hWnd, \&rc);



&nbsp;   int y = 8;

&nbsp;   SetBkMode(hdc, TRANSPARENT);

&nbsp;   SetTextColor(hdc, RGB(240, 240, 240));



&nbsp;   for (const auto\& s : m\_lines)

&nbsp;   {

&nbsp;       RECT lineRect{ 8, y, rc.right - 8, y + 20 };

&nbsp;       DrawTextW(hdc, s.c\_str(), -1, \&lineRect,

&nbsp;           DT\_LEFT | DT\_TOP | DT\_SINGLELINE);

&nbsp;       y += 20;

&nbsp;   }



&nbsp;   ReleaseDC(m\_hWnd, hdc);

&nbsp;   m\_lines.clear();

}



// 画面中央に大きい文字を1行だけ描く（即時描画）

void SimpleHUD::RenderCentered(const std::wstring\& text, float scale, bool bold)

{

&nbsp;   if (!m\_hWnd || text.empty()) return;



&nbsp;   HDC hdc = GetDC(m\_hWnd);

&nbsp;   if (!hdc) return;



&nbsp;   RECT rc{};

&nbsp;   GetClientRect(m\_hWnd, \&rc);

&nbsp;   const int width = rc.right - rc.left;

&nbsp;   const int height = rc.bottom - rc.top;



&nbsp;   // 文字高さを画面高さに対して相対で決める（標準 12%）

&nbsp;   int fontHeight = static\_cast<int>(height \* scale);

&nbsp;   if (fontHeight < 12) fontHeight = 12;



&nbsp;   // フォント作成（中央タイトル用）

&nbsp;   HFONT hFont = CreateFontW(

&nbsp;       -fontHeight, 0,            // 高さ（負値で文字高指定）

&nbsp;       0, 0,                       // 角度

&nbsp;       bold ? FW\_BOLD : FW\_NORMAL, // 太字

&nbsp;       FALSE, FALSE, FALSE,        // 斜体/下線/打消し

&nbsp;       DEFAULT\_CHARSET,

&nbsp;       OUT\_DEFAULT\_PRECIS,

&nbsp;       CLIP\_DEFAULT\_PRECIS,

&nbsp;       ANTIALIASED\_QUALITY,        // なめらかに

&nbsp;       DEFAULT\_PITCH | FF\_DONTCARE,

&nbsp;       L"Segoe UI"                 // 適当なサンセリフ。環境でなければ既定フォントにフォールバック

&nbsp;   );



&nbsp;   HFONT hOld = (HFONT)SelectObject(hdc, hFont);



&nbsp;   SetBkMode(hdc, TRANSPARENT);

&nbsp;   SetTextColor(hdc, RGB(255, 255, 255));



&nbsp;   // 中央寄せで描画

&nbsp;   DrawTextW(hdc, text.c\_str(), -1, \&rc,

&nbsp;       DT\_CENTER | DT\_VCENTER | DT\_SINGLELINE);



&nbsp;   // 片付け

&nbsp;   SelectObject(hdc, hOld);

&nbsp;   DeleteObject(hFont);

&nbsp;   ReleaseDC(m\_hWnd, hdc);

}





**//Source/DirectX/SimpleHUD.h**

\#pragma once

\#include <windows.h>

\#include <string>

\#include <vector>



// 最小のHUDオーバーレイ（GDIでテキスト表示）

// 変更点：中央に大きい文字を描画する RenderCentered(text) を追加。

//  - フォントは CreateFont を使い、ウィンドウ高さに対して相対サイズで作成。

//  - 1フレームに1回だけ呼べばOK（既存の Render() とは別系統）。

class SimpleHUD

{

public:

&nbsp;   bool Initialize(HWND hWnd);

&nbsp;   void Shutdown();



&nbsp;   // 左上に積み上げ表示（従来どおり）

&nbsp;   void AddLine(const std::wstring\& text);



&nbsp;   // 蓄積された行を左上に描画（毎フレーム終端で呼ぶ）

&nbsp;   void Render();



&nbsp;   // ★追加：中央に大きく1行描画（即時描画）

&nbsp;   //   - text : 表示文字列

&nbsp;   //   - scale: 相対フォントサイズ（0.1f = 画面高さの10% 程度）

&nbsp;   //   - bold : 太字にするか

&nbsp;   void RenderCentered(const std::wstring\& text, float scale = 0.12f, bool bold = true);



private:

&nbsp;   HWND m\_hWnd = nullptr;

&nbsp;   std::vector<std::wstring> m\_lines;

};





**//Source/DirectX/Texture.cpp**

\#include "Source/DirectX/Texture.h"

\#include <wincodec.h>       // WIC

\#include <vector>

\#include <DirectXMath.h>

\#include <windows.h>

\#include <wrl/client.h>

using Microsoft::WRL::ComPtr;



//==================================================

// Texture 実装

// ・WIC で画像デコード → GUID\_WICPixelFormat32bppRGBA へ変換

// ・CopyPixels で RGBA メモリを取得

// ・CreateTexture2D → CreateShaderResourceView で SRV作成

// ・CreateSamplerState で線形フィルタ/Wrap のサンプラ作成

//==================================================



static void DBG(const wchar\_t\* msg) { OutputDebugStringW(msg); }



bool Texture::Initialize(ID3D11Device\* device, const wchar\_t\* path)

{

&nbsp;   Release();

&nbsp;   return AddFromFile(device, path);

}



bool Texture::AddFromFile(ID3D11Device\* device, const wchar\_t\* path)

{

&nbsp;   // アプリ全体で1回呼ぶ想定だが、念のため

&nbsp;   (void)CoInitializeEx(nullptr, COINIT\_MULTITHREADED);



&nbsp;   ID3D11ShaderResourceView\* srv = nullptr;

&nbsp;   if (!LoadTextureWIC(device, path, \&srv) || !srv) {

&nbsp;       DBG(L"\[Texture] AddFromFile: LoadTextureWIC failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   ID3D11SamplerState\* smp = nullptr;

&nbsp;   if (!CreateDefaultSampler(device, \&smp) || !smp) {

&nbsp;       DBG(L"\[Texture] AddFromFile: CreateDefaultSampler failed.\\n");

&nbsp;       if (srv) srv->Release();

&nbsp;       return false;

&nbsp;   }



&nbsp;   m\_srvs.push\_back(srv);

&nbsp;   m\_samplers.push\_back(smp);



&nbsp;   // 最初に追加されたときはアクティブを 0

&nbsp;   if (m\_srvs.size() == 1) {

&nbsp;       m\_active = 0;

&nbsp;   }

&nbsp;   return true;

}



bool Texture::SetActive(int index)

{

&nbsp;   if (index < 0 || index >= static\_cast<int>(m\_srvs.size())) {

&nbsp;       return false; // 範囲外

&nbsp;   }

&nbsp;   m\_active = index;

&nbsp;   return true;

}



ID3D11ShaderResourceView\* Texture::GetSRV() const

{

&nbsp;   if (m\_srvs.empty() || m\_active < 0 || m\_active >= (int)m\_srvs.size())

&nbsp;       return nullptr;

&nbsp;   return m\_srvs\[m\_active];

}



ID3D11SamplerState\* Texture::GetSampler() const

{

&nbsp;   if (m\_samplers.empty() || m\_active < 0 || m\_active >= (int)m\_samplers.size())

&nbsp;       return nullptr;

&nbsp;   return m\_samplers\[m\_active];

}



void Texture::BindPS(ID3D11DeviceContext\* ctx, int slot) const

{

&nbsp;   if (!ctx) return;

&nbsp;   ID3D11ShaderResourceView\* srv = GetSRV();

&nbsp;   ID3D11SamplerState\* smp = GetSampler();

&nbsp;   if (srv) ctx->PSSetShaderResources(slot, 1, \&srv);

&nbsp;   if (smp) ctx->PSSetSamplers(slot, 1, \&smp);

}



void Texture::Release()

{

&nbsp;   // 全画像分の解放

&nbsp;   for (auto\* p : m\_srvs) {

&nbsp;       if (p) p->Release();

&nbsp;   }

&nbsp;   for (auto\* p : m\_samplers) {

&nbsp;       if (p) p->Release();

&nbsp;   }

&nbsp;   m\_srvs.clear();

&nbsp;   m\_samplers.clear();

&nbsp;   m\_active = 0;

}



bool Texture::LoadTextureWIC(ID3D11Device\* device,

&nbsp;   const wchar\_t\* path,

&nbsp;   ID3D11ShaderResourceView\*\* outSrv)

{

&nbsp;   if (!device || !path || !outSrv) return false;

&nbsp;   \*outSrv = nullptr;



&nbsp;   ComPtr<IWICImagingFactory>    factory;

&nbsp;   ComPtr<IWICBitmapDecoder>     decoder;

&nbsp;   ComPtr<IWICBitmapFrameDecode> frame;

&nbsp;   ComPtr<IWICFormatConverter>   converter;



&nbsp;   HRESULT hr = CoCreateInstance(CLSID\_WICImagingFactory, nullptr,

&nbsp;       CLSCTX\_INPROC\_SERVER,

&nbsp;       IID\_PPV\_ARGS(factory.GetAddressOf()));

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] Create WIC factory failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   hr = factory->CreateDecoderFromFilename(path, nullptr, GENERIC\_READ,

&nbsp;       WICDecodeMetadataCacheOnDemand,

&nbsp;       decoder.GetAddressOf());

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] WIC CreateDecoderFromFilename failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   hr = decoder->GetFrame(0, frame.GetAddressOf());

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] WIC GetFrame failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   hr = factory->CreateFormatConverter(converter.GetAddressOf());

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] WIC CreateFormatConverter failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   // RGBA（32bpp）に変換

&nbsp;   hr = converter->Initialize(frame.Get(), GUID\_WICPixelFormat32bppRGBA,

&nbsp;       WICBitmapDitherTypeNone, nullptr, 0.0,

&nbsp;       WICBitmapPaletteTypeCustom);

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] WIC FormatConverter Initialize failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   UINT w = 0, h = 0;

&nbsp;   hr = converter->GetSize(\&w, \&h);

&nbsp;   if (FAILED(hr) || w == 0 || h == 0) {

&nbsp;       DBG(L"\[Texture] WIC GetSize failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   std::vector<uint8\_t> pixels(w \* h \* 4);

&nbsp;   const UINT stride = w \* 4; // RGBA → 1ピクセル4バイト

&nbsp;   hr = converter->CopyPixels(nullptr, stride,

&nbsp;       static\_cast<UINT>(pixels.size()),

&nbsp;       pixels.data());

&nbsp;   if (FAILED(hr)) {

&nbsp;       DBG(L"\[Texture] WIC CopyPixels failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   // D3D11 テクスチャ2D作成

&nbsp;   D3D11\_TEXTURE2D\_DESC td = {};

&nbsp;   td.Width = w; td.Height = h;

&nbsp;   td.MipLevels = 1; td.ArraySize = 1;

&nbsp;   td.Format = DXGI\_FORMAT\_R8G8B8A8\_UNORM;

&nbsp;   //td.Format = DXGI\_FORMAT\_R8G8B8A8\_UNORM\_SRGB; // SRGBに変更可能（ガンマ考慮）

&nbsp;   td.SampleDesc.Count = 1;

&nbsp;   td.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;   td.BindFlags = D3D11\_BIND\_SHADER\_RESOURCE;



&nbsp;   D3D11\_SUBRESOURCE\_DATA srd = {};

&nbsp;   srd.pSysMem = pixels.data();

&nbsp;   srd.SysMemPitch = stride;



&nbsp;   ComPtr<ID3D11Texture2D> tex;

&nbsp;   hr = device->CreateTexture2D(\&td, \&srd, tex.GetAddressOf());

&nbsp;   if (FAILED(hr) || !tex) {

&nbsp;       DBG(L"\[Texture] CreateTexture2D failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   // SRV 作成（ミップ1枚）

&nbsp;   D3D11\_SHADER\_RESOURCE\_VIEW\_DESC srvd = {};

&nbsp;   srvd.Format = td.Format;

&nbsp;   srvd.ViewDimension = D3D11\_SRV\_DIMENSION\_TEXTURE2D;

&nbsp;   srvd.Texture2D.MostDetailedMip = 0;

&nbsp;   srvd.Texture2D.MipLevels = 1;

&nbsp;   hr = device->CreateShaderResourceView(tex.Get(), \&srvd, outSrv);

&nbsp;   if (FAILED(hr) || !(\*outSrv)) {

&nbsp;       DBG(L"\[Texture] CreateShaderResourceView failed.\\n");

&nbsp;       return false;

&nbsp;   }



&nbsp;   // ※将来的にミップ生成を使う場合は：

&nbsp;   //    - td.MipLevels = 0（全ミップ生成）

&nbsp;   //    - SRV作成後にコンテキストで GenerateMips を呼ぶ

&nbsp;   //    - テクスチャ作成時に D3D11\_BIND\_SHADER\_RESOURCE | D3D11\_BIND\_RENDER\_TARGET が必要



&nbsp;   return true;

}



bool Texture::CreateDefaultSampler(ID3D11Device\* device,

&nbsp;   ID3D11SamplerState\*\* outSampler)

{

&nbsp;   if (!device || !outSampler) return false;

&nbsp;   \*outSampler = nullptr;



&nbsp;   D3D11\_SAMPLER\_DESC sd = {};

&nbsp;   sd.Filter = D3D11\_FILTER\_MIN\_MAG\_MIP\_LINEAR; // 線形フィルタ

&nbsp;   sd.AddressU = sd.AddressV = sd.AddressW = D3D11\_TEXTURE\_ADDRESS\_WRAP; // 端はリピート

&nbsp;   sd.ComparisonFunc = D3D11\_COMPARISON\_NEVER;

&nbsp;   sd.MinLOD = 0;

&nbsp;   sd.MaxLOD = D3D11\_FLOAT32\_MAX;



&nbsp;   HRESULT hr = device->CreateSamplerState(\&sd, outSampler);

&nbsp;   return SUCCEEDED(hr) \&\& (\*outSampler != nullptr);

}





**//Source/DirectX/Texture.h**

\#pragma once

\#include <d3d11.h>

\#include <wrl/client.h>

\#include <string>

\#include <vector>

\#pragma comment(lib, "d3d11.lib")

\#pragma comment(lib, "windowscodecs.lib")



//==================================================

// Texture

// 役割：画像ファイルからSRVを作成し、Samplerと併せて管理する

// ・Initialize(path)  ：1枚読み込み

// ・AddFromFile(path) ：SRV/Samplerを配列に追加（複数枚対応）

// ・SetActive(index)  ：使用画像の切替

// ・BindPS(ctx,slot)  ：現在アクティブのSRV/SamplerをPSへバインド

//==================================================

class Texture

{

public:

&nbsp;   Texture() = default;

&nbsp;   ~Texture() { Release(); } // デストラクタで後始末



&nbsp;   // 1枚だけ読む

&nbsp;   bool Initialize(ID3D11Device\* device, const wchar\_t\* path);



&nbsp;   // 画像ファイルを読み込み、SRV と Sampler を配列に追加（複数対応）

&nbsp;   bool AddFromFile(ID3D11Device\* device, const wchar\_t\* path);



&nbsp;   // アクティブ画像の切替

&nbsp;   bool SetActive(int index);



&nbsp;   // アクティブ画像の取得

&nbsp;   int GetActive() const { return m\_active; }



&nbsp;   // 登録枚数

&nbsp;   int Count() const { return static\_cast<int>(m\_srvs.size()); }



&nbsp;   // 現在アクティブ SRV/Sampler を取得

&nbsp;   ID3D11ShaderResourceView\* GetSRV() const;

&nbsp;   ID3D11SamplerState\* GetSampler() const;



&nbsp;   // PS へ現在アクティブの SRV/Sampler をバインド

&nbsp;   void BindPS(ID3D11DeviceContext\* ctx, int slot = 0) const;



&nbsp;   // 全画像の解放

&nbsp;   void Release();



private:

&nbsp;   // 1枚分の読み込み（WICを利用）

&nbsp;   bool LoadTextureWIC(ID3D11Device\* device,

&nbsp;       const wchar\_t\* path,

&nbsp;       ID3D11ShaderResourceView\*\* outSrv);



&nbsp;   // 1枚分のサンプラ作成（既定の線形フィルタ）

&nbsp;   bool CreateDefaultSampler(ID3D11Device\* device,

&nbsp;       ID3D11SamplerState\*\* outSampler);



&nbsp;   // 複数枚分の SRV/Sampler を保持

&nbsp;   std::vector<ID3D11ShaderResourceView\*> m\_srvs;

&nbsp;   std::vector<ID3D11SamplerState\*>       m\_samplers;



&nbsp;   // 現在の表示対象 index

&nbsp;   int m\_active = 0;

};





**//Source/DirectX/TransformCB.cpp**

\#include "Source/DirectX/TransformCB.h"

//==================================================

// TransformCB 実装

// ・Update：HLSL（列メジャー行列）に合わせ、CPU側で転置してから格納

//==================================================

bool TransformCB::Initialize(ID3D11Device\* device)

{

&nbsp;   D3D11\_BUFFER\_DESC cbd = {};

&nbsp;   cbd.Usage = D3D11\_USAGE\_DEFAULT;

&nbsp;   cbd.ByteWidth = sizeof(CBData); // 2 \* float4x4 (128 bytes)

&nbsp;   cbd.BindFlags = D3D11\_BIND\_CONSTANT\_BUFFER;

&nbsp;   cbd.CPUAccessFlags = 0;

&nbsp;   HRESULT hr = device->CreateBuffer(\&cbd, nullptr, \&m\_cb);

&nbsp;   return SUCCEEDED(hr) \&\& (m\_cb != nullptr);

}



void TransformCB::Update(ID3D11DeviceContext\* ctx,

&nbsp;   const DirectX::XMMATRIX\& wvp,

&nbsp;   const DirectX::XMMATRIX\& world)

{

&nbsp;   CBData data;

&nbsp;   DirectX::XMStoreFloat4x4(\&data.wvp, DirectX::XMMatrixTranspose(wvp));

&nbsp;   DirectX::XMStoreFloat4x4(\&data.world, DirectX::XMMatrixTranspose(world));

&nbsp;   ctx->UpdateSubresource(m\_cb, 0, nullptr, \&data, 0, 0);

}



void TransformCB::BindVS(ID3D11DeviceContext\* ctx)

{

&nbsp;   ctx->VSSetConstantBuffers(0, 1, \&m\_cb); // b0

}



void TransformCB::Release()

{

&nbsp;   if (m\_cb) { m\_cb->Release(); m\_cb = nullptr; }

}





**//Source/DirectX/TransformCB.h**

\#pragma once

\#include <d3d11.h>

\#include <DirectXMath.h>

//==================================================

// TransformCB

// 役割：b0（定数バッファ）に転置済み WVP＋World を送る簡易ラッパ

//  - BasicShader.hlsl：WorldViewProj のみ使用

//  - SkinningShader.hlsl：WorldViewProj＋World を使用

//   → 上位互換の共通 CB として両方を送る

//==================================================

class TransformCB

{

public:

&nbsp;   TransformCB() = default;

&nbsp;   ~TransformCB() { Release(); }



&nbsp;   bool Initialize(ID3D11Device\* device);



&nbsp;   // 更新：WVP と World を「転置」して送る（HLSL列メジャー前提）

&nbsp;   void Update(ID3D11DeviceContext\* ctx,

&nbsp;       const DirectX::XMMATRIX\& wvp,

&nbsp;       const DirectX::XMMATRIX\& world);



&nbsp;   // VSへ定数バッファをバインド（b0）

&nbsp;   void BindVS(ID3D11DeviceContext\* ctx);



&nbsp;   void Release();



private:

&nbsp;   struct CBData

&nbsp;   {

&nbsp;       DirectX::XMFLOAT4X4 wvp;   // 転置済み WVP

&nbsp;       DirectX::XMFLOAT4X4 world; // 転置済み World

&nbsp;   };

&nbsp;   ID3D11Buffer\* m\_cb = nullptr;

};







