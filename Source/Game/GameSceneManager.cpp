#include "Source/Game/GameSceneManager.h"
#include "Source/Game/Title_Scene.h"
#include "Source/Game/Select_Scene.h"
#include "Source/Game/Play_Scene.h"
#include "Source/Game/Clear_Scene.h"
#include "Source/Game/GameOver_Scene.h"

bool GameSceneManager::Initialize()
{
    m_scenes.clear();
    m_scenes.emplace(GameSceneID::Title, std::make_unique<Title_Scene>());
    m_scenes.emplace(GameSceneID::Select, std::make_unique<Select_Scene>());
    m_scenes.emplace(GameSceneID::Play, std::make_unique<Play_Scene>());
    m_scenes.emplace(GameSceneID::Clear, std::make_unique<Clear_Scene>());
    m_scenes.emplace(GameSceneID::GameOver, std::make_unique<GameOver_Scene>());
    m_current = GameSceneID::Title;
    if (auto* s = m_scenes[m_current].get()) s->OnEnter();
    return true;
}

void GameSceneManager::Update(const Input& input, double dt)
{
    auto it = m_scenes.find(m_current);
    if (it == m_scenes.end()) return;
    it->second->Update(input, dt);
}

void GameSceneManager::SwitchTo(GameSceneID id)
{
    if (m_current == id) return;
    if (m_scenes.count(m_current)) m_scenes[m_current]->OnExit();
    m_current = id;
    if (m_scenes.count(m_current)) m_scenes[m_current]->OnEnter();
}

GameSceneState GameSceneManager::GetState() const
{
    auto it = m_scenes.find(m_current);
    if (it == m_scenes.end()) return GameSceneState{};
    return it->second->GetState();
}

const wchar_t* GameSceneManager::CurrentName() const
{
    auto it = m_scenes.find(m_current);
    if (it == m_scenes.end()) return L"Unknown";
    return it->second->Name();
}
