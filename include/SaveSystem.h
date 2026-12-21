#pragma once
#include <optional>
#include <string>

struct Checkpoint { int level, coins; };

namespace SaveSystem {
std::optional<Checkpoint> load(const std::string& path);
bool save(const std::string& path, Checkpoint data);
}
