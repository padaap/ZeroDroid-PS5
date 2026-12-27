#pragma once
#include "boosteroid_api.hpp"
#include "json.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <unordered_map>
#include <sys/stat.h>
#include <openssl/sha.h>

namespace zd {
using Game = ZERODROID::GameItem;

class Library {
    std::vector<Game> games_;
    std::vector<int> stars_, played_;
    std::vector<size_t> view_;
    std::string file_;

    static std::string lower(std::string s) {
        for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }
    void filter() {
        view_.clear();
        const auto term = lower(query);
        std::unordered_map<int, size_t> byId;
        for (size_t i = 0; i < games_.size(); ++i) {
            const auto& g = games_[i];
            if (!term.empty() && lower(g.title).find(term) == std::string::npos) continue;
            if (tab == 2) byId.emplace(g.id, i);
            else if (!tab || starred(g.id)) view_.push_back(i);
        }
        if (tab == 2) {
            for (int id : played_) {
                auto it = byId.find(id);
                if (it != byId.end()) view_.push_back(it->second);
            }
        }
        cursor = std::clamp(cursor, 0, std::max(0, size() - 1));
    }
    bool save() const {
        if (file_.empty()) return false;
        const auto tmp = file_ + ".tmp";
        std::ofstream output(tmp, std::ios::trunc);
        if (!output) return false;
        output << nlohmann::json{{"favorites", stars_}, {"recent", played_}}.dump();
        output.close();
        return !output.fail() && std::rename(tmp.c_str(), file_.c_str()) == 0;
    }
public:
    int tab{}, cursor{};
    std::string query;
    void open(const std::string& user, const std::string& dir) {
        *this = Library();
        if (user.empty()) return;
        mkdir(dir.c_str(), 0700);
        unsigned char digest[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<const unsigned char*>(user.data()), user.size(), digest);
        file_ = dir + "/";
        const std::string hex = "0123456789abcdef";
        for (int i = 0; i < 16; ++i) {
            file_ += hex[digest[i] >> 4];
            file_ += hex[digest[i] & 15];
        }
        file_ += ".json";
        std::ifstream file(file_, std::ios::ate);
        if (!file || file.tellg() > 131072) return;
        file.seekg(0);
        auto data = nlohmann::json::parse(file, nullptr, false);
        auto load = [&](const char* name, std::vector<int>& entries, size_t limit) {
            if (!data.contains(name) || !data[name].is_array()) return;
            for (const auto& entry : data[name]) {
                if (entries.size() >= limit) break;
                if (!entry.is_number_integer()) continue;
                const int id = entry.get<int>();
                if (id > 0 && std::find(entries.begin(), entries.end(), id) == entries.end())
                    entries.push_back(id);
            }
        };
        load("favorites", stars_, 5000);
        load("recent", played_, 30);
    }

    void update(std::vector<Game> games) {
        games_ = std::move(games);
        std::sort(games_.begin(), games_.end(), [](const Game& a, const Game& b) {
            return a.title < b.title;
        });
        filter();
    }
    void change(int next) { tab = (next + 3) % 3; cursor = 0; filter(); }
    void search(std::string term) { query = std::move(term); cursor = 0; filter(); }
    void move(int delta) { cursor = std::clamp(cursor + delta, 0, std::max(0, size() - 1)); }
    int size() const { return static_cast<int>(view_.size()); }
    const Game& at(int i) const { return games_.at(view_.at(i)); }
    const Game& selected() const { return at(cursor); }
    bool starred(int id) const { return std::find(stars_.begin(), stars_.end(), id) != stars_.end(); }
    bool toggle() {
        if (!size()) return false;
        const int id = selected().id;
        if (starred(id)) stars_.erase(std::find(stars_.begin(), stars_.end(), id));
        else stars_.push_back(id);
        filter();
        return save();
    }
    bool played(int id) {
        played_.erase(std::remove(played_.begin(), played_.end(), id), played_.end());
        played_.insert(played_.begin(), id);
        if (played_.size() > 30) played_.resize(30);
        if (tab == 2) cursor = 0;
        filter();
        return save();
    }
};
}
