#include "SaveSystem.h"
#include <filesystem>
#include <fstream>
#include <limits>

namespace {
bool valid(Checkpoint data) {
    return data.level >= 0 && data.level < 3 && data.coins >= 0 &&
           data.coins <= std::numeric_limits<int>::max() - 1000;
}
}

std::optional<Checkpoint> SaveSystem::load(const std::string& path) {
    std::ifstream file(path);
    int version;
    Checkpoint data{};
    if (!(file >> version >> data.level >> data.coins) || version != 1 || !valid(data))
        return std::nullopt;
    file >> std::ws;
    if (!file.eof() || file.bad()) return std::nullopt;
    return data;
}

bool SaveSystem::save(const std::string& path, Checkpoint data) {
    if (!valid(data)) return false;
    const auto temporary = path + ".tmp";
    std::ofstream file(temporary);
    file << 1 << ' ' << data.level << ' ' << data.coins << '\n';
    file.close();
    if (!file) return false;
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    return !error;
}
