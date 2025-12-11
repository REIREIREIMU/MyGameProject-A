#pragma once
#include <string>
#include <unordered_map>
#include <vector>

struct FbxAssetDesc {
    std::wstring fbxPath;   // 例: L"Assets\\model.fbx"
    int textureIndex = -1;  // Textureマネージャのインデックス（TexMgr使用時）
};

class FbxAssetRegistry {
public:
    // キー登録（"Player", "Enemy_Goblin", "Block"等）
    void Register(const std::wstring& key, const FbxAssetDesc& desc) {
        m_assets[key] = desc;
        m_order.push_back(key);
    }
    bool Has(const std::wstring& key) const {
        return m_assets.find(key) != m_assets.end();
    }
    const FbxAssetDesc& Get(const std::wstring& key) const {
        return m_assets.at(key);
    }
    const std::vector<std::wstring>& Keys() const { return m_order; }
private:
    std::unordered_map<std::wstring, FbxAssetDesc> m_assets;
    std::vector<std::wstring> m_order;
};
