**//Source/Game/AssetSpawner.cpp**

\#include "Source/Game/AssetSpawner.h"

using namespace DirectX;



GameObject\* AssetSpawner::SpawnFBX(const std::wstring\& key,

&nbsp;   const XMFLOAT3\& pos,

&nbsp;   const XMFLOAT3\& scale,

&nbsp;   int layer,

&nbsp;   const std::wstring\& tag)

{

&nbsp;   if (!m\_dev || !m\_shader || !m\_tcb || !m\_objects) return nullptr;

&nbsp;   if (!Has(key)) return nullptr;



&nbsp;   const auto\& desc = m\_assets.at(key);



&nbsp;   auto mdl = std::make\_unique<Model>();

&nbsp;   if (!mdl->Initialize(m\_dev, m\_shader, m\_tcb)) return nullptr;

&nbsp;   if (!mdl->LoadFBX(m\_dev, desc.fbxPath.c\_str())) return nullptr;

&nbsp;   if (m\_texMgr \&\& desc.textureIndex >= 0) mdl->SetTexture(m\_texMgr, desc.textureIndex);



&nbsp;   mdl->SetPosition(pos);

&nbsp;   mdl->SetScale(scale);



&nbsp;   m\_modelsPool.emplace\_back(std::move(mdl));

&nbsp;   Model\* raw = m\_modelsPool.back().get();



&nbsp;   GameObject obj;

&nbsp;   obj.Initialize(raw);

&nbsp;   obj.SetName(key);

&nbsp;   obj.SetEnabled(true);

&nbsp;   obj.SetLayer(layer);

&nbsp;   obj.SetTag(tag);

&nbsp;   obj.SetPosition(pos);

&nbsp;   obj.SetScale(scale);



&nbsp;   m\_objects->emplace\_back(std::move(obj));

&nbsp;   return \&m\_objects->back();

}



GameObject\* AssetSpawner::SpawnObstacleFBXAndRegisterAABB(const std::wstring\& key,

&nbsp;   const XMFLOAT3\& pos,

&nbsp;   const XMFLOAT3\& halfExtents,

&nbsp;   PhysicsWorld\* physics,

&nbsp;   const XMFLOAT3\& scale,

&nbsp;   int layer,

&nbsp;   const std::wstring\& tag)

{

&nbsp;   if (!physics) return nullptr;

&nbsp;   GameObject\* spawned = SpawnFBX(key, pos, scale, layer, tag);

&nbsp;   if (!spawned) return nullptr;



&nbsp;   XMFLOAT3 min = { pos.x - halfExtents.x, pos.y - halfExtents.y, pos.z - halfExtents.z };

&nbsp;   XMFLOAT3 max = { pos.x + halfExtents.x, pos.y + halfExtents.y, pos.z + halfExtents.z };

&nbsp;   physics->AddStaticAABB(min, max);

&nbsp;   return spawned;

}



GameObject\* AssetSpawner::SpawnObstacleFromModelBounds(const std::wstring\& key,

&nbsp;   const XMFLOAT3\& pos,

&nbsp;   PhysicsWorld\* physics,

&nbsp;   const XMFLOAT3\& scale,

&nbsp;   const XMFLOAT3\& rotDeg,

&nbsp;   int layer,

&nbsp;   const std::wstring\& tag)

{

&nbsp;   if (!physics) return nullptr;

&nbsp;   if (!m\_dev || !m\_shader || !m\_tcb || !m\_objects) return nullptr;

&nbsp;   if (!Has(key)) return nullptr;



&nbsp;   const auto\& desc = m\_assets.at(key);



&nbsp;   // Model を生成 → 変換（位置/回転/スケール）を適用

&nbsp;   auto mdl = std::make\_unique<Model>();

&nbsp;   if (!mdl->Initialize(m\_dev, m\_shader, m\_tcb)) return nullptr;

&nbsp;   if (!mdl->LoadFBX(m\_dev, desc.fbxPath.c\_str())) return nullptr;

&nbsp;   if (m\_texMgr \&\& desc.textureIndex >= 0) mdl->SetTexture(m\_texMgr, desc.textureIndex);



&nbsp;   mdl->SetPosition(pos);

&nbsp;   mdl->SetScale(scale);

&nbsp;   mdl->SetRotationEuler(rotDeg);



&nbsp;   // ワールド AABB を算出して物理へ登録（見た目と一致）

&nbsp;   AABB worldBox{};

&nbsp;   mdl->ComputeWorldAABB(worldBox);

&nbsp;   physics->AddStaticAABB(worldBox.min, worldBox.max);



&nbsp;   // 所有＆GameObject へ追加

&nbsp;   m\_modelsPool.emplace\_back(std::move(mdl));

&nbsp;   Model\* raw = m\_modelsPool.back().get();



&nbsp;   GameObject obj;

&nbsp;   obj.Initialize(raw);

&nbsp;   obj.SetName(key);

&nbsp;   obj.SetEnabled(true);

&nbsp;   obj.SetLayer(layer);

&nbsp;   obj.SetTag(tag);

&nbsp;   obj.SetPosition(pos);

&nbsp;   obj.SetScale(scale);



&nbsp;   m\_objects->emplace\_back(std::move(obj));

&nbsp;   return \&m\_objects->back();

}





**//Source/Game/AssetSpawnere.h**

\#pragma once

\#include <memory>

\#include <string>

\#include <unordered\_map>

\#include <vector>

\#include <DirectXMath.h>

\#include "Source/DirectX/Model.h"

\#include "Source/DirectX/PhysicsWorld.h"

\#include "Source/DirectX/GameObject.h"



//==================================================

// AssetSpawner（集約）

// 変更点：メッシュのワールド AABB を用いた障害物登録 API を追加。

//   - SpawnObstacleFromModelBounds(...)

//==================================================

class AssetSpawner

{

public:

&nbsp;   struct FbxAssetDesc {

&nbsp;       std::wstring fbxPath;

&nbsp;       int textureIndex = -1;

&nbsp;   };



&nbsp;   AssetSpawner(ID3D11Device\* dev,

&nbsp;       ShaderProgram\* shader,

&nbsp;       TransformCB\* tcb,

&nbsp;       Texture\* texMgr,

&nbsp;       std::vector<GameObject>\* objects)

&nbsp;       : m\_dev(dev), m\_shader(shader), m\_tcb(tcb), m\_texMgr(texMgr), m\_objects(objects)

&nbsp;   {

&nbsp;   }



&nbsp;   void Register(const std::wstring\& key, const FbxAssetDesc\& desc)

&nbsp;   {

&nbsp;       m\_assets\[key] = desc; m\_order.push\_back(key);

&nbsp;   }



&nbsp;   bool Has(const std::wstring\& key) const

&nbsp;   {

&nbsp;       return (m\_assets.find(key) != m\_assets.end());

&nbsp;   }



&nbsp;   GameObject\* SpawnFBX(const std::wstring\& key,

&nbsp;       const DirectX::XMFLOAT3\& pos,

&nbsp;       const DirectX::XMFLOAT3\& scale = { 1,1,1 },

&nbsp;       int layer = 0,

&nbsp;       const std::wstring\& tag = L"");



&nbsp;   // 既存：指定 HalfExtents で物理登録（必要なら残す）

&nbsp;   GameObject\* SpawnObstacleFBXAndRegisterAABB(const std::wstring\& key,

&nbsp;       const DirectX::XMFLOAT3\& pos,

&nbsp;       const DirectX::XMFLOAT3\& halfExtents,

&nbsp;       PhysicsWorld\* physics,

&nbsp;       const DirectX::XMFLOAT3\& scale = { 1,1,1 },

&nbsp;       int layer = 0,

&nbsp;       const std::wstring\& tag = L"Obstacle");



&nbsp;   // ★ 新規：メッシュのワールド AABB をそのまま物理登録（見た目と完全一致）

&nbsp;   GameObject\* SpawnObstacleFromModelBounds(const std::wstring\& key,

&nbsp;       const DirectX::XMFLOAT3\& pos,

&nbsp;       PhysicsWorld\* physics,

&nbsp;       const DirectX::XMFLOAT3\& scale = { 1,1,1 },

&nbsp;       const DirectX::XMFLOAT3\& rotDeg = { 0,0,0 },

&nbsp;       int layer = 0,

&nbsp;       const std::wstring\& tag = L"Obstacle");



private:

&nbsp;   ID3D11Device\* m\_dev = nullptr;

&nbsp;   ShaderProgram\* m\_shader = nullptr;

&nbsp;   TransformCB\* m\_tcb = nullptr;

&nbsp;   Texture\* m\_texMgr = nullptr;

&nbsp;   std::vector<GameObject>\* m\_objects = nullptr;



&nbsp;   std::unordered\_map<std::wstring, FbxAssetDesc> m\_assets;

&nbsp;   std::vector<std::wstring> m\_order;



&nbsp;   std::vector<std::unique\_ptr<Model>> m\_modelsPool;

};





**//Source/Game/Clear\_Scene.cpp**

\#include "Source/Game/Clear\_Scene.h"



void Clear\_Scene::Update(const Input\& input, double /\*dt\*/)

{

&nbsp;   (void)input;

}



GameSceneState Clear\_Scene::GetState() const

{

&nbsp;   GameSceneState st{};



&nbsp;   // 色( RGB : カラー / A : 透過度)

&nbsp;   st.clearColor\[0] = 0.35f;

&nbsp;   st.clearColor\[1] = 0.25f;

&nbsp;   st.clearColor\[2] = 0.10f;

&nbsp;   st.clearColor\[3] = 1.0f; // 暖色



&nbsp;   // 回転（XYZ）

&nbsp;   st.rotateEnable\[0] = true; // X

&nbsp;   st.rotateEnable\[1] = true; // Y

&nbsp;   st.rotateEnable\[2] = true; // Z

&nbsp;   st.rotateSpeed3\[0] = 0.0f;

&nbsp;   st.rotateSpeed3\[1] = 0.0f;

&nbsp;   st.rotateSpeed3\[2] = 0.0f;



&nbsp;   // 拡大（XYZ）

&nbsp;   st.scaleEnable\[0] = true; // X

&nbsp;   st.scaleEnable\[1] = true; // Y

&nbsp;   st.scaleEnable\[2] = true; // Z

&nbsp;   st.scaleRate3\[0] = 0.0f;

&nbsp;   st.scaleRate3\[1] = 0.0f;

&nbsp;   st.scaleRate3\[2] = 0.0f;



&nbsp;   // 移動（XYZ）

&nbsp;   st.moveEnable\[0] = true; // X

&nbsp;   st.moveEnable\[1] = true; // Y

&nbsp;   st.moveEnable\[2] = true; // Z

&nbsp;   st.moveSpeed3\[0] += 0.0f;

&nbsp;   st.moveSpeed3\[1] += 0.0f;

&nbsp;   st.moveSpeed3\[2] += 0.0f;



&nbsp;   return st;

}





**//Source/Game/Clear\_Scene.h**

\#pragma once

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

//==================================================

// Clear\_Scene（クリア）

// 役割：ステージクリア画面。Enter で Titleへ、'B' で Select へ。

// 表示：暖色系背景、回転なし。

//==================================================

class Clear\_Scene : public GameSceneBase

{

public:

&nbsp;   const wchar\_t\* Name() const override { return L"Clear"; }

&nbsp;   void Update(const Input\& input, double /\*dt\*/) override;

&nbsp;   GameSceneState GetState() const override;

};





**//Source/Game/GameOver\_Scene.cpp**

\#include "Source/Game/GameOver\_Scene.h"



void GameOver\_Scene::Update(const Input\& input, double /\*dt\*/)

{

&nbsp;   (void)input;

}



GameSceneState GameOver\_Scene::GetState() const

{

&nbsp;   GameSceneState st{};



&nbsp;   // 色( RGB : カラー / A : 透過度)

&nbsp;   st.clearColor\[0] = 0.30f;

&nbsp;   st.clearColor\[1] = 0.05f;

&nbsp;   st.clearColor\[2] = 0.05f;

&nbsp;   st.clearColor\[3] = 1.0f; // 赤系



&nbsp;   // 回転（XYZ）

&nbsp;   st.rotateEnable\[0] = true; // X

&nbsp;   st.rotateEnable\[1] = true; // Y

&nbsp;   st.rotateEnable\[2] = true; // Z

&nbsp;   st.rotateSpeed3\[0] = 0.0f;

&nbsp;   st.rotateSpeed3\[1] = 0.0f;

&nbsp;   st.rotateSpeed3\[2] = 0.0f;



&nbsp;   // 拡大（XYZ）

&nbsp;   st.scaleEnable\[0] = true; // X

&nbsp;   st.scaleEnable\[1] = true; // Y

&nbsp;   st.scaleEnable\[2] = true; // Z

&nbsp;   st.scaleRate3\[0] = 0.0f;

&nbsp;   st.scaleRate3\[1] = 0.0f;

&nbsp;   st.scaleRate3\[2] = 0.0f;



&nbsp;   // 移動（XYZ）

&nbsp;   st.moveEnable\[0] = true; // X

&nbsp;   st.moveEnable\[1] = true; // Y

&nbsp;   st.moveEnable\[2] = true; // Z

&nbsp;   st.moveSpeed3\[0] += 0.0f;

&nbsp;   st.moveSpeed3\[1] += 0.0f;

&nbsp;   st.moveSpeed3\[2] += 0.0f;



&nbsp;   return st;

}





**//Source/Game/GameOver\_Scene.h**

\#pragma once

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

//==================================================

// GameOver\_Scene（ゲームオーバー）

// 役割：リトライ選択の仮画面。Enter で Title へ。

// 表示：赤系背景、回転なし。

//==================================================

class GameOver\_Scene : public GameSceneBase

{

public:

&nbsp;   const wchar\_t\* Name() const override { return L"GameOver"; }

&nbsp;   void Update(const Input\& input, double /\*dt\*/) override;

&nbsp;   GameSceneState GetState() const override;

};





**//Source/Game/GameSceneManager.cpp**

\#include "Source/Game/GameSceneManager.h"

\#include "Source/Game/Title\_Scene.h"

\#include "Source/Game/Select\_Scene.h"

\#include "Source/Game/Play\_Scene.h"

\#include "Source/Game/Clear\_Scene.h"

\#include "Source/Game/GameOver\_Scene.h"



bool GameSceneManager::Initialize()

{

&nbsp;   m\_scenes.clear();

&nbsp;   m\_scenes.emplace(GameSceneID::Title, std::make\_unique<Title\_Scene>());

&nbsp;   m\_scenes.emplace(GameSceneID::Select, std::make\_unique<Select\_Scene>());

&nbsp;   m\_scenes.emplace(GameSceneID::Play, std::make\_unique<Play\_Scene>());

&nbsp;   m\_scenes.emplace(GameSceneID::Clear, std::make\_unique<Clear\_Scene>());

&nbsp;   m\_scenes.emplace(GameSceneID::GameOver, std::make\_unique<GameOver\_Scene>());

&nbsp;   m\_current = GameSceneID::Title;

&nbsp;   if (auto\* s = m\_scenes\[m\_current].get()) s->OnEnter();

&nbsp;   return true;

}



void GameSceneManager::Update(const Input\& input, double dt)

{

&nbsp;   auto it = m\_scenes.find(m\_current);

&nbsp;   if (it == m\_scenes.end()) return;

&nbsp;   it->second->Update(input, dt);

}



void GameSceneManager::SwitchTo(GameSceneID id)

{

&nbsp;   if (m\_current == id) return;

&nbsp;   if (m\_scenes.count(m\_current)) m\_scenes\[m\_current]->OnExit();

&nbsp;   m\_current = id;

&nbsp;   if (m\_scenes.count(m\_current)) m\_scenes\[m\_current]->OnEnter();

}



GameSceneState GameSceneManager::GetState() const

{

&nbsp;   auto it = m\_scenes.find(m\_current);

&nbsp;   if (it == m\_scenes.end()) return GameSceneState{};

&nbsp;   return it->second->GetState();

}



const wchar\_t\* GameSceneManager::CurrentName() const

{

&nbsp;   auto it = m\_scenes.find(m\_current);

&nbsp;   if (it == m\_scenes.end()) return L"Unknown";

&nbsp;   return it->second->Name();

}





**//Source/Game/Gravity.h**

\#pragma once

class Gravity {

public:

&nbsp;   explicit Gravity(float g = -9.8f) : m\_g(g) {}

&nbsp;   float Step(float velY, float dt) const { return velY + m\_g \* dt; }

&nbsp;   void SetG(float g) { m\_g = g; }

&nbsp;   float G() const { return m\_g; }

private:

&nbsp;   float m\_g;

};





**//Source/Game/Play\_Scene.cpp**

\#include "Source/Game/Play\_Scene.h"



void Play\_Scene::Update(const Input\& input, double dt)

{

&nbsp;   (void)input; // デフォルト：ここでは時間のみ更新（デモ用）

&nbsp;   m\_time += dt;

}



GameSceneState Play\_Scene::GetState() const

{

&nbsp;   GameSceneState st{};



&nbsp;   // 色( RGB : カラー / A : 透過度)

&nbsp;   st.clearColor\[0] = 0.0f;

&nbsp;   st.clearColor\[1] = 0.35f;

&nbsp;   st.clearColor\[2] = 0.25f;

&nbsp;   st.clearColor\[3] = 1.0f; //緑系



&nbsp;   // 回転（XYZ）

&nbsp;   st.rotateEnable\[0] = true; // X

&nbsp;   st.rotateEnable\[1] = true; // Y

&nbsp;   st.rotateEnable\[2] = true; // Z

&nbsp;   st.rotateSpeed3\[0] = 0.0f;

&nbsp;   st.rotateSpeed3\[1] = 0.0f;

&nbsp;   st.rotateSpeed3\[2] = 0.0f;



&nbsp;   // 拡大（XYZ）

&nbsp;   st.scaleEnable\[0] = true; // X

&nbsp;   st.scaleEnable\[1] = true; // Y

&nbsp;   st.scaleEnable\[2] = true; // Z

&nbsp;   st.scaleRate3\[0] = 0.0f;

&nbsp;   st.scaleRate3\[1] = 0.0f;

&nbsp;   st.scaleRate3\[2] = 0.0f;



&nbsp;   // 移動（XYZ）

&nbsp;   st.moveEnable\[0] = true; // X

&nbsp;   st.moveEnable\[1] = true; // Y

&nbsp;   st.moveEnable\[2] = true; // Z

&nbsp;   st.moveSpeed3\[0] += 0.0f;

&nbsp;   st.moveSpeed3\[1] += 0.0f;

&nbsp;   st.moveSpeed3\[2] += 0.0f;



&nbsp;   return st;

}





**//Source/Game/Play\_Scene.h**

\#pragma once

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

//==================================================

// Play\_Scene（プレイ）

// 役割：実際のゲームプレイ。'C' で Clear、'O' で GameOver、'B' で Select。

// 表示：緑系背景、回転あり（中程度）。

//==================================================

class Play\_Scene : public GameSceneBase

{

public:

&nbsp;   const wchar\_t\* Name() const override { return L"Play"; }

&nbsp;   void Update(const Input\& input, double dt) override;

&nbsp;   GameSceneState GetState() const override;

private:

&nbsp;   double m\_time{ 0.0 };

};





**//Source/Game/Player.cpp**

\#include "Source/Game/Player.h"

\#include "Source/DirectX/Input.h"

\#include <DirectXMath.h>

\#include <cmath>

\#undef max

\#undef min

using namespace DirectX;



XMFLOAT3 Player::Position() const

{

&nbsp;   if (!m\_obj || !m\_obj->GetModel()) return { 0,0,0 };

&nbsp;   return m\_obj->GetModel()->GetPosition();

}



//----------------------------------------------

// 足元をブロック上面に固定（埋まり防止の最重要処理）

//----------------------------------------------

void Player::ResolveGround(const PhysicsWorld\& physics, XMFLOAT3\& pos)

{

&nbsp;   // カプセルの「足元高さ」 = 中心Y - (胴半長 + 半径)

&nbsp;   const float footY0 = pos.y - (m\_halfHeight + m\_radius);



&nbsp;   float bestGroundY = -FLT\_MAX;

&nbsp;   bool grounded = false;



&nbsp;   for (const auto\& aabb : physics.StaticAABBs())

&nbsp;   {

&nbsp;       // XZ が箱の上にあるか（円の半径ぶんも加味）

&nbsp;       if (pos.x + m\_radius < aabb.min.x) continue;

&nbsp;       if (pos.x - m\_radius > aabb.max.x) continue;

&nbsp;       if (pos.z + m\_radius < aabb.min.z) continue;

&nbsp;       if (pos.z - m\_radius > aabb.max.z) continue;



&nbsp;       // 足元が箱の上面を下回った/接触したら候補

&nbsp;       if (footY0 <= aabb.max.y)

&nbsp;       {

&nbsp;           bestGroundY = std::max(bestGroundY, aabb.max.y);

&nbsp;           grounded = true;

&nbsp;       }

&nbsp;   }



&nbsp;   if (grounded)

&nbsp;   {

&nbsp;       // 床の見た目どおりにピッタリ乗せる

&nbsp;       pos.y = bestGroundY + (m\_halfHeight + m\_radius);

&nbsp;       m\_velY = 0.0f;

&nbsp;       m\_onGround = true;

&nbsp;   }

&nbsp;   else

&nbsp;   {

&nbsp;       m\_onGround = false;

&nbsp;   }

}



//----------------------------------------------

// XZ の「円 vs AABB」押し出し（自然なスライド）

//----------------------------------------------

void Player::ResolveWall(const PhysicsWorld\& physics, XMFLOAT3\& pos)

{

&nbsp;   for (const auto\& aabb : physics.StaticAABBs())

&nbsp;   {

&nbsp;       // 胴体の Y 範囲と AABB の重なり（完全に離れているなら無視）

&nbsp;       if (pos.y - m\_halfHeight > aabb.max.y) continue;

&nbsp;       if (pos.y + m\_halfHeight < aabb.min.y) continue;



&nbsp;       // AABB 上の最近点（XZ）

&nbsp;       float cx = std::clamp(pos.x, aabb.min.x, aabb.max.x);

&nbsp;       float cz = std::clamp(pos.z, aabb.min.z, aabb.max.z);



&nbsp;       float dx = pos.x - cx;

&nbsp;       float dz = pos.z - cz;

&nbsp;       float d2 = dx \* dx + dz \* dz;



&nbsp;       // 円（半径 m\_radius）に食い込んでいれば押し出し

&nbsp;       const float r = m\_radius + 1e-4f;

&nbsp;       if (d2 < r \* r)

&nbsp;       {

&nbsp;           float d = std::sqrt(std::max(d2, 1e-8f));

&nbsp;           float push = r - d;



&nbsp;           // 法線（外向き）で押す

&nbsp;           pos.x += (dx / d) \* push;

&nbsp;           pos.z += (dz / d) \* push;

&nbsp;       }

&nbsp;   }

}



void Player::Update(const Input\& input, const Camera\& cam, PhysicsWorld\& physics, double dt)

{

&nbsp;   if (!m\_obj || !m\_obj->GetModel()) return;



&nbsp;   Model\* mdl = m\_obj->GetModel();

&nbsp;   XMFLOAT3 p = mdl->GetPosition();

&nbsp;   const float dts = static\_cast<float>(dt);



&nbsp;   // --- 1) カメラ基準ベクトル（XZ に射影） ---

&nbsp;   XMMATRIX V = cam.GetView();

&nbsp;   XMMATRIX inv = XMMatrixInverse(nullptr, V);

&nbsp;   XMVECTOR camF = XMVector3Normalize(inv.r\[2]); // +Z

&nbsp;   XMVECTOR camR = XMVector3Normalize(inv.r\[0]); // +X

&nbsp;   camF = XMVectorSet(XMVectorGetX(camF), 0.0f, XMVectorGetZ(camF), 0.0f);

&nbsp;   camR = XMVectorSet(XMVectorGetX(camR), 0.0f, XMVectorGetZ(camR), 0.0f);

&nbsp;   camF = XMVector3Normalize(camF);

&nbsp;   camR = XMVector3Normalize(camR);



&nbsp;   // --- 2) 入力 → 水平移動ベクトル（XZ、1フレームぶんの変位） ---

&nbsp;   XMVECTOR move = XMVectorZero();

&nbsp;   if (input.IsKey('W')) move = XMVectorAdd(move, camF);

&nbsp;   if (input.IsKey('S')) move = XMVectorSubtract(move, camF);

&nbsp;   if (input.IsKey('D')) move = XMVectorAdd(move, camR);

&nbsp;   if (input.IsKey('A')) move = XMVectorSubtract(move, camR);



&nbsp;   float len = XMVectorGetX(XMVector3Length(move));

&nbsp;   if (len > 1e-6f) move = XMVectorScale(move, 1.0f / len);

&nbsp;   move = XMVectorScale(move, m\_moveSpeed \* dts);



&nbsp;   XMFLOAT3 mv; XMStoreFloat3(\&mv, move);



&nbsp;   // --- 3) Y（上下）：重力＋ジャンプ（速度だけ先に更新） ---

&nbsp;   m\_velY = m\_gravity.Step(m\_velY, dts);

&nbsp;   if (input.IsKeyUp(VK\_SPACE) \&\& m\_onGround)

&nbsp;   {

&nbsp;       m\_velY = m\_jumpInitial;

&nbsp;       m\_onGround = false;

&nbsp;   }



&nbsp;   // --- 4) XZ から先に動かす → 壁で押し出し（スライド） ---

&nbsp;   p.x += mv.x;

&nbsp;   ResolveWall(physics, p);



&nbsp;   p.z += mv.z;

&nbsp;   ResolveWall(physics, p);



&nbsp;   // --- 5) Y を動かす → 接地で床に固定（埋まらせない） ---

&nbsp;   p.y += m\_velY \* dts;



&nbsp;   // まず天井

&nbsp;   {

&nbsp;       float pushDown = physics.ResolveCapsuleCeiling(p, m\_radius, m\_halfHeight);

&nbsp;       if (pushDown > 0.0f)

&nbsp;       {

&nbsp;           p.y -= pushDown;

&nbsp;           if (m\_velY > 0.0f) m\_velY = 0.0f;

&nbsp;       }

&nbsp;   }



&nbsp;   // 次に床（最終的にここで位置を確定）

&nbsp;   ResolveGround(physics, p);



&nbsp;   // --- 6) 見た目の向き（Yaw）をカメラ forward に揃える ---

&nbsp;   float yawRad = std::atan2(XMVectorGetX(camF), XMVectorGetZ(camF));

&nbsp;   float yawDeg = DirectX::XMConvertToDegrees(yawRad);



&nbsp;   // 反映

&nbsp;   mdl->SetPosition(p);

&nbsp;   mdl->SetRotationEuler({ 0.0f, yawDeg, 0.0f });

}





**//Source/Game/Player.h**

\#pragma once

\#include "Source/DirectX/GameObject.h"

\#include "Source/DirectX/PhysicsWorld.h"

\#include "Source/DirectX/Camera.h"

\#include "Source/Game/Gravity.h"

\#include <algorithm>



//==================================================

// Player

// 役割：TPS プレイヤーの移動・ジャンプ・接地/壁衝突を安定処理。

// 変更点：

//  - 物理サイズを見た目に合わせて適正化（半径/胴体半長）

//  - Y（上下）と XZ（水平方向）を分離処理

//  - 接地は「押し戻し」ではなく「床上に即座に固定」

//  - 壁は 円（XZ）vs AABB の最近点押し出し（自然にスライド）

//  - 天井は押し下げ＋上向き速度クリア

//==================================================

class Player

{

public:

&nbsp;   void Attach(GameObject\* obj) { m\_obj = obj; }

&nbsp;   void SetCapsule(float radius, float halfHeight) { m\_radius = radius; m\_halfHeight = halfHeight; }

&nbsp;   void SetMoveSpeed(float s) { m\_moveSpeed = s; }

&nbsp;   void SetJumpSpeed(float v) { m\_jumpInitial = v; }

&nbsp;   void Reset() { m\_velY = 0.0f; m\_onGround = false; }



&nbsp;   // 入力に応じた移動・ジャンプ・物理接地

&nbsp;   void Update(const Input\& input,

&nbsp;       const Camera\& cam,

&nbsp;       PhysicsWorld\& physics,

&nbsp;       double dt);



&nbsp;   DirectX::XMFLOAT3 Position() const;



private:

&nbsp;   GameObject\* m\_obj = nullptr;

&nbsp;   Gravity     m\_gravity;



&nbsp;   // ★見た目に合わせた物理カプセルサイズ（必要なら微調整）

&nbsp;   float m\_radius = 0.25f; // 球の半径（プレイヤーの丸い頭部に合わせるイメージ）

&nbsp;   float m\_halfHeight = 0.45f; // 胴体の半分の長さ（頭/足の球を除いた高さの半分）



&nbsp;   float m\_moveSpeed = 3.5f; // m/s

&nbsp;   float m\_jumpInitial = 5.5f; // m/s

&nbsp;   float m\_velY = 0.0f;

&nbsp;   bool  m\_onGround = false;



&nbsp;   // ---- 内部ヘルパ ----

&nbsp;   // 足元 = 中心Y - (胴半長 + 半径) として床に固定

&nbsp;   void ResolveGround(const PhysicsWorld\& physics, DirectX::XMFLOAT3\& pos);



&nbsp;   // XZ の円 vs AABB で押し出し（Y の重なりは胴体の範囲で判定）

&nbsp;   void ResolveWall(const PhysicsWorld\& physics, DirectX::XMFLOAT3\& pos);

};





**//Source/Game/Select\_Scene.cpp**

\#include "Source/Game/Select\_Scene.h"

\#include <windows.h>



void Select\_Scene::Update(const Input\& input, double /\*dt\*/)

{

&nbsp;   (void)input; // デフォルト：ここでは状態のみ、遷移は外部で処理

}



GameSceneState Select\_Scene::GetState() const

{

&nbsp;   GameSceneState st{};



&nbsp;   // 色( RGB : カラー / A : 透過度)

&nbsp;   st.clearColor\[0] = 0.15f;

&nbsp;   st.clearColor\[1] = 0.25f;

&nbsp;   st.clearColor\[2] = 0.35f;

&nbsp;   st.clearColor\[3] = 1.0f; // 青寄り



&nbsp;   // 回転（XYZ）

&nbsp;   st.rotateEnable\[0] = true; // X

&nbsp;   st.rotateEnable\[1] = true; // Y

&nbsp;   st.rotateEnable\[2] = true; // Z

&nbsp;   st.rotateSpeed3\[0] = 0.0f;

&nbsp;   st.rotateSpeed3\[1] = 0.0f;

&nbsp;   st.rotateSpeed3\[2] = 0.0f;



&nbsp;   // 拡大（XYZ）

&nbsp;   st.scaleEnable\[0] = true; // X

&nbsp;   st.scaleEnable\[1] = true; // Y

&nbsp;   st.scaleEnable\[2] = true; // Z

&nbsp;   st.scaleRate3\[0] = 0.0f;

&nbsp;   st.scaleRate3\[1] = 0.0f;

&nbsp;   st.scaleRate3\[2] = 0.0f;



&nbsp;   // 移動（XYZ）

&nbsp;   st.moveEnable\[0] = true; // X

&nbsp;   st.moveEnable\[1] = true; // Y

&nbsp;   st.moveEnable\[2] = true; // Z

&nbsp;   st.moveSpeed3\[0] += 0.0f;

&nbsp;   st.moveSpeed3\[1] += 0.0f;

&nbsp;   st.moveSpeed3\[2] += 0.0f;



&nbsp;   return st;

}





**//Source/Game/Select\_Scene.h**

\#pragma once

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

//==================================================

// Select\_Scene（セレクト）

// 役割：ステージ/キャラ選択の仮画面。Enter で Play へ、Backspace で Title へ。

// 表示：やや明るい背景、回転あり（ゆっくり）。

//==================================================

class Select\_Scene : public GameSceneBase

{

public:

&nbsp;   const wchar\_t\* Name() const override { return L"Select"; }

&nbsp;   void Update(const Input\& input, double /\*dt\*/) override;

&nbsp;   GameSceneState GetState() const override;

};





**//Source/Game/Title\_Scene.cpp**

\#include "Source/Game/Title\_Scene.h"

\#include "Source/Game/GameSceneManager.h"

\#include <windows.h>



// 入力に応じて遷移（実際の遷移は GameSceneManager 側で行う想定）

// ※ デフォルト実装ではここでは状態のみ返し、

//    遷移フックは外部（GameDirector など）でキーを見て SwitchTo を呼ぶ形にもできます。

void Title\_Scene::Update(const Input\& input, double /\*dt\*/)

{

&nbsp;   (void)input; // ここでは状態更新なし（HUD 等で表示のみ）

}



GameSceneState Title\_Scene::GetState() const

{

&nbsp;   GameSceneState st{};



&nbsp;   // 色( RGB : カラー / A : 透過度)

&nbsp;   st.clearColor\[0] = 0.25f;

&nbsp;   st.clearColor\[1] = 0.10f;

&nbsp;   st.clearColor\[2] = 0.0f;

&nbsp;   st.clearColor\[3] = 1.0f; // 暗め背景



&nbsp;   // 回転（XYZ）

&nbsp;   st.rotateEnable\[0] = true; // X

&nbsp;   st.rotateEnable\[1] = true; // Y

&nbsp;   st.rotateEnable\[2] = true; // Z

&nbsp;   st.rotateSpeed3\[0] = 0.0f;

&nbsp;   st.rotateSpeed3\[1] = 0.0f;

&nbsp;   st.rotateSpeed3\[2] = 0.0f;



&nbsp;   // 拡大（XYZ）

&nbsp;   st.scaleEnable\[0] = true; // X

&nbsp;   st.scaleEnable\[1] = true; // Y

&nbsp;   st.scaleEnable\[2] = true; // Z

&nbsp;   st.scaleRate3\[0] = 0.0f;

&nbsp;   st.scaleRate3\[1] = 0.0f;

&nbsp;   st.scaleRate3\[2] = 0.0f;



&nbsp;   // 移動（XYZ）

&nbsp;   st.moveEnable\[0] = true; // X

&nbsp;   st.moveEnable\[1] = true; // Y

&nbsp;   st.moveEnable\[2] = true; // Z

&nbsp;   st.moveSpeed3\[0] += 0.0f;

&nbsp;   st.moveSpeed3\[1] += 0.0f;

&nbsp;   st.moveSpeed3\[2] += 0.0f;



&nbsp;   return st;

}





**//Source/Game/Title\_Scene.h**

\#pragma once

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

\#include "Source/Game/GameSceneID.h"

//==================================================

// Title\_Scene（タイトル）

// 役割：最初の画面。Enter で Select へ、ESC で終了（任意）。

// 表示：暗め背景、回転なし。

//==================================================

class Title\_Scene : public GameSceneBase

{

public:

&nbsp;   const wchar\_t\* Name() const override { return L"Title"; }

&nbsp;   void OnEnter() override {}

&nbsp;   void Update(const Input\& input, double /\*dt\*/) override;

&nbsp;   GameSceneState GetState() const override;

};





**//Source/Game/GameApp.h**

\#pragma once

\#include "GameDirector.h"

\#include "Source/Game/GameSceneManager.h"

\#include "Source/DirectX/SimpleHUD.h"

\#include "Source/Game/SpawnConfig.h"  

//==================================================

// GameApp（ゲーム側最小統合）

// 役割：GameSceneManager + GameDirector + HUD を束ね、

//       毎フレームの遷移と HUD 表示テキストを管理。

//==================================================

class GameApp

{

public:

&nbsp;   bool Initialize() { return m\_gsm.Initialize(); }

&nbsp;   void Update(const Input\& input, double dt)

&nbsp;   {

&nbsp;       m\_gsm.Update(input, dt);

&nbsp;       m\_director.ApplyTransitions(input, m\_gsm);

&nbsp;   }

&nbsp;   const GameSceneManager\& Scene() const { return m\_gsm; }

&nbsp;   GameSceneManager\& Scene() { return m\_gsm; }



&nbsp;   // プレイヤー初期スポーン設定（Game側で適宜呼び出し）

&nbsp;   void SetPlayerSpawn(const PlayerSpawnConfig\& cfg) { m\_playerSpawn = cfg; }

&nbsp;   const PlayerSpawnConfig\& PlayerSpawn() const { return m\_playerSpawn; }



private:

&nbsp;   GameSceneManager m\_gsm;

&nbsp;   GameDirector     m\_director;



&nbsp;   // プレイヤー初期スポーン設定（デフォルト値あり）

&nbsp;   PlayerSpawnConfig m\_playerSpawn;

};





**//Source/Game/GameDirector.h**

\#pragma once

\#include "Source/Game/GameSceneManager.h"

\#include "Source/Game/GameSceneID.h"

\#include "Source/Game/GameSceneState.h"

\#include "Source/DirectX/Input.h"

//==================================================

// GameDirector（遷移制御ヘルパー）

// 役割：キー入力に応じて GameSceneManager::SwitchTo を呼ぶデフォルト実装

// ・Title    : Enter→Select

// ・Select   : Enter→Play, Backspace('B')→Title

// ・Play     : 'C'→Clear, 'O'→GameOver, 'B'→Select

// ・Clear    : Enter→Title, 'B'→Select

// ・GameOver : Enter→Title

//==================================================

class GameDirector

{

public:

&nbsp;   void ApplyTransitions(const Input\& input, GameSceneManager\& gsm)

&nbsp;   {

&nbsp;       switch (gsm.GetCurrent())

&nbsp;       {

&nbsp;       case GameSceneID::Title:

&nbsp;           if (input.IsKeyUp(VK\_RETURN)) gsm.SwitchTo(GameSceneID::Select);

&nbsp;           break;

&nbsp;       case GameSceneID::Select:

&nbsp;           if (input.IsKeyUp(VK\_RETURN)) gsm.SwitchTo(GameSceneID::Play);

&nbsp;           if (input.IsKeyUp(VK\_BACK) || input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Title);

&nbsp;           break;

&nbsp;       case GameSceneID::Play:

&nbsp;           if (input.IsKeyUp('C')) gsm.SwitchTo(GameSceneID::Clear);

&nbsp;           if (input.IsKeyUp('O')) gsm.SwitchTo(GameSceneID::GameOver);

&nbsp;           if (input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Select);

&nbsp;           break;

&nbsp;       case GameSceneID::Clear:

&nbsp;           if (input.IsKeyUp(VK\_RETURN)) gsm.SwitchTo(GameSceneID::Title);

&nbsp;           if (input.IsKeyUp('B')) gsm.SwitchTo(GameSceneID::Select);

&nbsp;           break;

&nbsp;       case GameSceneID::GameOver:

&nbsp;           if (input.IsKeyUp(VK\_RETURN)) gsm.SwitchTo(GameSceneID::Title);

&nbsp;           break;

&nbsp;       }

&nbsp;   }

};





**//Source/Game/GameSceneBase.h**

\#pragma once

\#include "Source/DirectX/Input.h" // 入力（エンジン側）



//==================================================

// GameSceneBase

// 役割：ゲーム側シーンの共通インターフェース

// ・OnEnter/OnExit：シーン遷移フック

// ・Update：入力に応じた内部状態更新

// ・GetState：レンダリング用パラメータ（背景色等）の取得

//==================================================

struct GameSceneState;



class GameSceneBase

{

public:

&nbsp;   virtual ~GameSceneBase() = default;

&nbsp;   virtual const wchar\_t\* Name() const = 0; // シーン名（HUD 等に表示用）

&nbsp;   virtual void OnEnter() {}

&nbsp;   virtual void OnExit() {}

&nbsp;   virtual void Update(const Input\& input, double dt) = 0;

&nbsp;   virtual GameSceneState GetState() const = 0;

};





**//Source/Game/GameSceneID.h**

\#pragma once

//==================================================

// GameSceneID

// 役割：ゲーム側のシーン識別子（Title/Select/Play/Clear/GameOver）

//==================================================

enum class GameSceneID

{

&nbsp;   Title,

&nbsp;   Select,

&nbsp;   Play,

&nbsp;   Clear,

&nbsp;   GameOver

};





**//Source/Game/GameSceneManager.h**

\#pragma once

\#include <memory>

\#include <unordered\_map>

\#include "Source/Game/GameSceneID.h"

\#include "Source/Game/GameSceneBase.h"

\#include "Source/Game/GameSceneState.h"

\#include "Source/DirectX/Input.h"

//==================================================

// GameSceneManager（ゲーム側）

// 役割：Title/Select/Play/Clear/GameOver の管理と遷移

// ・Initialize：各シーンを生成して登録

// ・Update    ：現在シーンを更新（必要なら遷移）

// ・SwitchTo  ：明示的なシーン切替

// ・GetState  ：レンダリングへ渡す表示パラメータ取得

//==================================================

class GameSceneManager

{

public:

&nbsp;   GameSceneManager() = default;

&nbsp;   ~GameSceneManager() = default;

&nbsp;   bool Initialize();

&nbsp;   void Update(const Input\& input, double dt);



&nbsp;   void SwitchTo(GameSceneID id);

&nbsp;   GameSceneID GetCurrent() const { return m\_current; }

&nbsp;   GameSceneState GetState() const;

&nbsp;   const wchar\_t\* CurrentName() const;

private:

&nbsp;   GameSceneID m\_current{ GameSceneID::Title };

&nbsp;   std::unordered\_map<GameSceneID, std::unique\_ptr<GameSceneBase>> m\_scenes;

};





**//Source/Game/GameSceneState.h**

\#pragma once

//==================================================

// GameSceneState

// 役割：現在のシーンがレンダリング／更新へ渡す「表示・変換」パラメータ

// ・clearColor   : 背景色 RGBA

//

// ・rotateEnable : 各軸の回転 ON/OFF       （index 0:X, 1:Y, 2:Z）

// ・rotateSpeed3 : 各軸の回転速度 (rad/s)  （index 0:X, 1:Y, 2:Z）

//

// ・scaleEnable  : 各軸の拡大縮小 ON/OFF   （index 0:X, 1:Y, 2:Z）

// ・scaleRate3   : 各軸のスケール変化率(/s)（正で拡大・負で縮小）

//

// ・moveEnable   : 各軸の移動 ON/OFF       （index 0:X, 1:Y, 2:Z）

// ・moveSpeed3   : 各軸の移動速度 (unit/s) （ワールド座標系の単位/秒）

// 

//==================================================

struct GameSceneState

{

&nbsp;   // 背景色（RGBA）

&nbsp;   float clearColor\[4]{ 0.0f, 0.0f, 0.0f, 1.0f };



&nbsp;   // 回転（XYZ）

&nbsp;   bool  rotateEnable\[3]{ false, false, false };  // X, Y, Z の順

&nbsp;   float rotateSpeed3\[3]{ 0.0f, 0.0f, 0.0f };     // rad/s



&nbsp;   // 拡大縮小（XYZ）

&nbsp;   bool  scaleEnable\[3]{ false, false, false };   // X, Y, Z の順

&nbsp;   float scaleRate3\[3]{ 0.0f, 0.0f, 0.0f };      // 1.0/秒の増減レート



&nbsp;   // 平行移動（XYZ）

&nbsp;   bool  moveEnable\[3]{ false, false, false };   // X, Y, Z の順

&nbsp;   float moveSpeed3\[3]{ 0.0f, 0.0f, 0.0f };      // 単位/秒

};











