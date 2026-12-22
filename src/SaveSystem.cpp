#include "SaveSystem.h"
#include <filesystem>
#include <fstream>
#include <limits>

namespace {
bool valid(Checkpoint data) {
    const auto& p = data.profile;
    return p.bankCoins >= 0 && p.bankCoins <= 1000000000000LL &&
           p.unlocked < (1u << heroes.size()) && p.owns(Hero::Errante) && p.owns(p.selected) &&
           data.level >= 0 && data.level < 3 && data.coins >= 0 &&
           data.coins <= std::numeric_limits<int>::max() - 1000;
}
}

std::optional<Checkpoint> SaveSystem::load(const std::string& path) {
    std::ifstream file(path);
    int version;
    Checkpoint data{};
    if (!(file >> version >> data.level >> data.coins) || (version != 1 && version != 2))
        return std::nullopt;
    if (version == 2) {
        int selected;
        auto& p = data.profile;
        if (!(file >> p.bankCoins >> p.unlocked >> selected >> data.active)) return std::nullopt;
        p.selected = static_cast<Hero>(selected);
    }
    if (!valid(data)) return std::nullopt;
    file >> std::ws;
    if (!file.eof() || file.bad()) return std::nullopt;
    return data;
}

bool SaveSystem::save(const std::string& path, Checkpoint data) {
    if (!valid(data)) return false;
    const auto temporary = path + ".tmp";
    std::ofstream file(temporary);
    file << 2 << ' ' << data.level << ' ' << data.coins << ' ' << data.profile.bankCoins
         << ' ' << data.profile.unlocked << ' ' << int(data.profile.selected) << ' ' << data.active << '\n';
    file.close();
    if (!file) return false;
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    return !error;
}
