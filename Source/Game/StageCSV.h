#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <windows.h>
#include <cstdio>
#include <DirectXMath.h>

//==================================================
// StageCSV
// 役割：CSVからステージ配置データを読み込む
// 対応：
//==================================================

// 1行 = 1配置
struct StageItem
{
    std::wstring key;
    DirectX::XMFLOAT3 pos{ 0,0,0 };
    DirectX::XMFLOAT3 scale{ 1,1,1 };
    DirectX::XMFLOAT3 rotDeg{ 0,0,0 };
    int layer = 0;
    std::wstring tag;
    bool collider = true;
};

// 文字列trim
inline std::string Trim(std::string s)
{
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

inline std::string StripQuotes(std::string s)
{
    s = Trim(s);

    // 行全体/セル全体が "..." なら剥がす
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
        s = s.substr(1, s.size() - 2);

    // 片側だけ残るケースも保険で除去
    if (!s.empty() && s.front() == '"') s.erase(s.begin());
    if (!s.empty() && s.back() == '"') s.pop_back();

    return Trim(s);
}

inline bool IsNumberLike(const std::string& s)
{
    if (s.empty()) return false;
    char c = s[0];
    return (c == '+' || c == '-' || c == '.' || (c >= '0' && c <= '9'));
}

inline bool ParseBoolLike(const std::string& s, bool defaultValue)
{
    std::string t = Trim(s);
    std::transform(t.begin(), t.end(), t.begin(),
        [](unsigned char c) { return (char)std::tolower(c); });

    if (t == "1" || t == "true" || t == "yes" || t == "on")  return true;
    if (t == "0" || t == "false" || t == "no" || t == "off") return false;
    return defaultValue;
}

inline std::wstring ToWide(const std::string& s)
{
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (len <= 1) return L"";
    std::wstring out(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, out.data(), len);
    return out;
}

class StageCSV
{
public:
    // 読み込み：失敗したらfalse
    static bool Load(const std::wstring& path, std::vector<StageItem>& outItems)
    {
        outItems.clear();
    
        // wifstreamで開く（ASCII前提ならこれでOK）
        std::ifstream ifs(std::string(path.begin(), path.end()));
        if (!ifs.is_open()) return false;
    
        std::string line;
        while (std::getline(ifs, line))
        {

            // CRLF対策：末尾\rを除去
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            line = StripQuotes(line);

            // 行内コメントを削除
            auto hashPos = line.find('#');
            if (hashPos != std::string::npos)
                line = line.substr(0, hashPos);

            line = Trim(line);
            if (line.empty()) continue;

            // 先頭の # コメント行は無視
            if (!line.empty() && line[0] == '#')continue;

            std::vector<std::string> cols;
            {
                std::stringstream ss(line);
                std::string cell;
                while (std::getline(ss, cell, ','))
                {
                    cols.push_back(StripQuotes(cell));
                }
            }

            // UTF-8 BOM除去
            if (!cols.empty() && cols[0].size() >= 3 &&
                (unsigned char)cols[0][0] == 0xEF &&
                (unsigned char)cols[0][1] == 0xBB &&
                (unsigned char)cols[0][2] == 0xBF)
            {
                cols[0] = cols[0].substr(3);
            }

            // ヘッダー判定：2列目が数値っぽくなければヘッダー扱いでスキップ
            if (cols.size() >= 2 && !IsNumberLike(cols[1])) continue;

            // 最低限12列
            // key, px,py,pz, sx,sy,sz, rx,ry,rz, layer, tag
            if (cols.size() < 12) continue;
    
            StageItem it;
            it.key = ToWide(cols[0]);
            it.pos = { std::stof(cols[1]), std::stof(cols[2]), std::stof(cols[3]) };
            it.scale = { std::stof(cols[4]), std::stof(cols[5]), std::stof(cols[6]) };
            it.rotDeg = { std::stof(cols[7]), std::stof(cols[8]), std::stof(cols[9]) };
            it.layer = std::stoi(cols[10]);
            it.tag = ToWide(cols[11]);
    
            it.collider = true;
            if (cols.size() >= 13)
            {
                // "1"ならtrue, それ以外はfalse にする簡易版
                it.collider = ParseBoolLike(cols[12], true);
            }
    
            outItems.push_back(it);
        }
        return true;
    }
};
