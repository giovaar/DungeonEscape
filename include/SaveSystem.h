#pragma once
#include "Hero.h"
#include <optional>
#include <string>

struct Checkpoint {
    int level = 0, coins = 0;
    Sanctuary profile{};
    bool active = true;
};

namespace SaveSystem {
std::optional<Checkpoint> load(const std::string& path);
bool save(const std::string& path, Checkpoint data);
}
